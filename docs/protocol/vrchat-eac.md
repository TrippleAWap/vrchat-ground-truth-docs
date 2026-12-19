# VRChat EAC / EOS Anti-Cheat — transport (reverse-engineered 2026-12-05)

**Status: CONFIRMED by live capture** of the retail `VRChat.exe` running against the
`donor-host` EAC donor, via Frida hooks on the EOS AntiCheat exports, `ws2_32`
sockets, and the Photon encryptor (`PhotonEncryptorPlugin.dll` `egencrypt2`/`egdecrypt2`).
Captures: `docs/protocol/captures/eac-photon-plaintext.txt`.

This supersedes the earlier assumption (that the EAC token goes in a Photon room
property, or that a single pre-join attestation blob exists). **It does not. EAC is a
continuous, bidirectional, server-driven message exchange carried as Photon events on
the game-server connection.**

## The donor architecture (how the retail client is wired here)

The retail `VRChat.exe` install has its EOS AntiCheat SDK **replaced by the
vrc-eac-emulator**:
- `VRChat_Data/Plugins/x86_64/EOSSDK-Win64-Shipping.real.dll` (≈830 KB) is the
  **emulator**: it implements the `EOS_AntiCheatClient_*` API and relays to the donor.
  (The 19 MB real EOS SDK still loads from the VRChat root dir for non-anticheat EOS.)
- `config.json` next to it points at the donor: `{"ip":"donor-host","ports":{"tcp":7801,"http":7802}}`.
- The donor (`eacd` session manager on `donor-host:9999`) spins a real VRChat-under-Proton
  slot whose genuine EAC does the crypto; the emulator relays blobs to/from it over
  `:7801` (ws) / `:7802` (http).

So **the real client already joins live instances using this donor** — proving the
relay produces valid, server-accepted attestation. OpenVRC must drive the same exchange.

## The EAC handshake (captured live)

Order of EOS calls (emulator exports, `EOSSDK-Win64-Shipping.real.dll`):
```
EOS_Platform_Create
EOS_Connect_Login            (+ EOS_Connect_CreateUser if the account has no product user — see eac-donor-proton)
EOS_Platform_GetAntiCheatClientInterface
EOS_AntiCheatClient_AddNotifyMessageToServer   (register outbound callback)
EOS_AntiCheatClient_AddNotifyClientIntegrityViolated
EOS_AntiCheatClient_BeginSession               (Mode = ClientServer)
  ... then a CONTINUOUS loop, server-driven ...
EOS_AntiCheatClient_ReceiveMessageFromServer   (server -> client, many)
  -> each triggers the AddNotifyMessageToServer callback:
EOS_AntiCheatClient_<MessageToServer>          (client -> server, many)
```
Observed ~69 `ReceiveMessageFromServer` ↔ ~70 `MessageToServer` over the first ~15 s in
an instance, then ongoing. Blobs are small (24–512 B), start with `0200`, and carry a
per-session tag (e.g. `4e73`, `827b`, `4122`, `da0d`) + an incrementing counter. These
are the exact bytes written to `VRChat_Data/Plugins/x86_64/eac-blobs.txt`.

## The transport = Photon game server (NOT a room property, NOT a webhook)

One cycle, from the interleaved socket + EOS capture:
```
RECVFROM  len≈1200  from game server (Photon UDP)   <- server sends EAC data in a Photon event
EOS_AntiCheatClient_ReceiveMessageFromServer size=N <- client feeds that blob to EAC
SEND  donor-host:7801  len=N+28                      -> emulator relays the server blob to the donor
RECV  donor-host:7801                                <- donor returns the EAC reply
*** MessageToServer size=M                           <- EAC produces the reply blob
SEND  <gameserver>:27002  len≈M+62 (Photon-framed)   -> client sends the reply to the game server (Photon UDP)
```
- **Game server**: Photon UDP, port **27002** (e.g. `86.105.169.31:27002`). Per-region
  clusters (`gcsc*`/`gcash*`/… on `:27001` master, `:27002` game).
- **Donor**: `donor-host:7801` (ws) does the EAC crypto; `:9999` is the session manager.

### Photon encoding (from `egencrypt2`/`egdecrypt2` plaintext — the wire is AES-256)
- **Outgoing** (client→server, a `MessageToServer`): a Photon **OperationRequest**,
  opcode `0xFD` = **253 (OpRaiseEvent)**. Params: `0xF4`(**244 = Code**) = event code
  **`0x42` = 66**; `0xF5`(**245 = Data**) = the EAC byte-array blob.
  Sample: `…f3 02 fd 02 f4 03 42 f5 43 18 [02004700da0d…blob]`
- **Incoming** (server→client, a `ReceiveMessageFromServer`): a Photon **Event**
  (`f3 04`), event **code `0x42` = 66**, same byte-array blob.
  Sample: `…f3 04 42 02 f5 43 18 [02000b00da0d…blob]`

So **EAC messages are Photon events with code 66 (0x42)**, blob in parameter 245. (Exact
GpBinary param value types — the `43 18` markers — should be confirmed by running the
saved plaintext samples through `photon-proto`'s decoder; openvrc already has
protocol16/18.)

## What this means for OpenVRC (implementation plan)

OpenVRC's `eac_proxy` already has the donor half: `receive_message()` (relay a server
blob to the donor, packet 6) and `MessageToServer` polling. It has NEVER been fed server
messages, and its "put one blob in room property 2" approach is wrong. The real
integration, in `photon-realtime`/`vrc-net`:
1. Join the Photon **game server** (reach op 226 success — openvrc currently fails op 226
   at `ConnectedToMaster`; determine whether that is EAC-gated or a token/auth bug first,
   since the retail client joins the game server and THEN runs EAC continuously).
2. In `on_event`, when an **event code 66** arrives: take its byte-array (param 245),
   call `eac_proxy.receive_message(blob)` (donor ingests via `EOS_AntiCheatClient_ReceiveMessageFromServer`).
3. Poll the donor's resulting `MessageToServer` blob and send it back with
   `raise_event(66, <blob as byte[] param 245>, reliable)`.
4. Keep the loop alive for the whole session (EAC times out and kicks if the client stops
   responding). BeginSession/login/CreateUser on the donor are already wired and verified.

Donor must be running (`eacd` on donor-host) with the CreateUser-patched `version.dll`
(see `[[eac-donor-proton-progress]]` memory for the build recipe).

## op226 gate + op231 custom-auth (confirmed 2026-12-05)

- **op226 = the EAC gate.** Photon `BeforeJoin` plugin rejects a join whose server-side
  AuthCookie is not stamped EAC-attestation-valid → retCode **32752** (`PLUGIN_REPORTED_ERROR`,
  empty debug message = `Fail("")`). openvrc fails here at `state=ConnectedToMaster` (op226 #1
  at the Master). The AuthCookie is server-side state; the client cannot set or send it.
- **The AuthCookie is stamped at custom-auth (op231 `AuthenticateOnce`), by VRChat's webhook.**
  op231 params (param 216 query, live capture 2026-12-07):
  `token=authcookie_<uuid>&user=usr_<id>&hwid=<40hex>&platform=standalonewindows&unityVersion=6000.0.67f1-DWR`
  — **NO EAC field.** So the webhook decides EAC validity from server-side account/EAC-session
  state, not from anything the client sends in op231. (op231 goes over **WSS/TLS** to the Photon
  name server — NOT the UDP game-server encryptor — so it can't be captured via `egencrypt2`;
  and the VRChat API is cert-pinned, so the webhook round-trip isn't MITM-able.)
- **op226 request wire shape (captured, game-server op226 #2):** `f3 02 e2` (OperationRequest,
  opcode 226), param `ff`(255)=RoomName = the **full location string** verbatim
  (`wrld_…:<n>~<tags>~region(..)`), plus param `d7`(215) and param 248 (the join token /
  room-property JWE). Matches client-behavior.md {191,215,232,241,248,249,250,255}.

### The real remaining frontier (server-side, not yet cracked)
The retail client passes op226 because VRChat's backend considers **its account's EAC session
valid** at custom-auth time. How that session becomes known to the backend *before* op226 is the
open question: the EAC message exchange itself runs over the Photon **game server** (event 66),
which is reached only *after* op226 — a chicken-and-egg the retail client resolves (likely because
it is a genuine EAC-protected process whose EOS AntiCheat session is registered with Epic/VRChat's
anti-cheat backend under the account's EOS ProductUserId, independent of the per-instance Photon
join). openvrc does `BeginSession` on the donor (verified) but its session is evidently not
recognized as the account's by the webhook. Resolving this needs either (a) the donor's EAC
session to register with VRChat's backend under the account identity before openvrc's custom-auth,
or (b) deeper RE of the webhook's EAC-status source. This is the last gap; everything up to it
(donor attestation, transport, encoding, op-param shapes) is now mapped.

## 2026-12-05 — PROVEN (ruling out the easy hypotheses; the gate is server-side & unobservable)

Everything below was tested, not inferred:
- **AppVersion is NOT the bug.** Memory-scanned the live retail client's heap: Photon
  `AppVersion` = `Release_1936_2.5`, EXACTLY what openvrc sends. Ruled out.
- **Account + join-token are NOT the bug.** Ran openvrc's join as `donor-account`
  (`usr_<redacted>`, the retail client's own EAC-established account) — it got a REAL 1425-byte
  JWE travel token (`eyJhbGci…`, version 2) from `POST /travel/{loc}/request` → `GET
  /travel/{loc}/token`, custom-auth returned a Token, AppVersion correct — and op226 STILL
  failed `32752` at `ConnectedToMaster`. So it is NOT the account, NOT the travel token, NOT
  the AppVersion. (The openvrc REST/travel/token path is fully working for a real account.)
- **It is the CLIENT, not the account.** Same account `donor-account`: the retail VRChat client
  passes op226; openvrc fails op226. The only difference is the retail client maintains an
  active, validated EAC session (it runs the continuous event-66 exchange via the donor);
  openvrc's donor BeginSession stays silent because nothing feeds it `ReceiveMessageFromServer`
  (no game-server reach — op226-gated). Chicken-and-egg confirmed.
- **Bootstrap timing (retail, captured via egdecrypt2):** `OP231_RESP retCode=0` (custom-auth
  OK) → `OP226_REQ` → first `EVENT66` (EAC) only ~3.9s LATER on the game server. So op226 at
  the Master succeeds BEFORE any event-66 exchange this session → the account was already
  EAC-valid at custom-auth time, from a prior/persistent attestation. The webhook stamps the
  AuthCookie EAC-valid at op231 from SERVER-SIDE account/EAC state, not from anything in the
  (identical) op231 params.
- **MITM/hooking is BLOCKED (the real reason the cert-pin dead-end is a dead-end).** VRChat's
  `GameAssembly.dll` STRIPS the il2cpp exports (only `il2cpp_free`,
  `il2cpp_gchandle_get_target`, `il2cpp_native_stack_trace` remain) — frida-il2cpp-bridge
  cannot initialize (`couldn't resolve export il2cpp_get_corlib`), so the managed cert verifier
  (`ApiCertificateVerifier.ValidateCertificate/IsValid/TestPublicKey`), the HTTP layer
  (`SendRequestInternal`), and the Photon custom-auth cannot be hooked. A hosts-redirect +
  mitmproxy reverse pipeline works (proven with curl: client→127.0.0.1→mitmproxy→real API,
  http 200) but VRChat's cert PIN rejects mitmproxy's cert and the pin can't be bypassed
  without il2cpp hooking. Native hooks (ws2_32, PhotonEncryptorPlugin) work; the HTTPS
  plaintext and the custom-auth decision are behind the hardened il2cpp barrier. The webhook's
  EAC-status source is Photon-server→VRChat-backend (not client-visible), so it is not
  observable from this side at all.

**Bottom line (proven):** openvrc cannot pass op226 as a standalone client. The gate needs an
active validated EAC session the account can only get from a genuine EAC-protected process
completing the event-66 exchange (the retail client does this via the donor). No client-side
field (account, token, hwid, AppVersion) changes the verdict; the server-side decision is not
observable (MITM blocked by il2cpp stripping). The only paths left are non-standalone (keep a
real EAC client/relay attesting the account) or a bootstrap trick that gets op226 allowed
"pending" for a first join — which the retail client gets and openvrc does not, for a reason
that lives in server-side webhook logic we cannot see from the client.

## Capture method (reproducible)
`VRChat.exe` uses the emulator → donor and runs **without the real EAC kernel driver**
(launched directly, not via `start_protected_game.exe`), so Frida attaches. Script:
`scratchpad/eac_transport.js` (hook `EOSSDK-Win64-Shipping.real.dll` AntiCheat exports +
`ws2_32` send/recv + `PhotonEncryptorPlugin.dll` `egencrypt2`/`egdecrypt2`). Launch
`VRChat.exe --no-vr` directly (needs Steam running + a `steam_appid.txt` of `438100`;
remove it after). Note: whether the launch lands in an EAC instance (triggering the
handshake) is ~50/50 per run depending on the auto-joined world.

---

## 2026-12-05 (later) — END-TO-END JOIN PROVEN via a REMOTE donor; op226 IS passable

**This section supersedes the pessimistic "cannot pass op226 / unobservable" bottom line above.**
A bare retail `VRChat.exe` — launched directly (no `start_protected_game.exe`, no real EAC
kernel driver), with **only** the emulator stub as its EAC — **passed op226 and fully joined a
live online instance** through a *remote* donor over Tailscale. Full chain, captured both ends:

```
AntiCheat Session Begin: Success → OnCustomAuthenticationResponse (op231)
→ Connected to master in usw → Joining wrld_505f4d19…MoonLit Wanderings (op226)
→ I am MASTER → Finished entering world → OnPlayerJoined <account> → dwell 60s
```
Donor session showed `"connected": true` throughout. Account = <account>
(EOS PUID `<puid-redacted>`). Capture: `captures/donor-join-proven-2026-12-05.log`.

**What this means:** the donor's genuine EAC session, established under the account's EOS PUID,
makes the account EAC-valid at VRChat's backend, so the op231 webhook stamps the AuthCookie valid
and **op226 passes**. The earlier "chicken-and-egg, server-side, unobservable, standalone can't
pass" conclusion was wrong: the donor IS the account's EAC-protected process, and logging into it
with the account's identity is what the backend recognizes. No real EAC driver was involved in
this join — the stub + donor alone sufficed.

### Corrected transport (exact, both ends)

The emulator stub (`EOSSDK-Win64-Shipping.dll`, 830976 B, md5 `bbbeae5af4c7f353180c6f73d3102c80`
— NOT the 19 MB real SDK) uses **two channels on the donor**:

1. **`ws://<donor>:<tcp>` (7801)** — `GET /` upgraded to WebSocket (`101 Switching Protocols`).
   Carries the EOS-call packet stream. Each packet is JSON `{"name": "...", "id": N, ...}`:
   `handshake`(timestamp) → `initialize_eos` → `create_platform`(product_id, client_id) →
   `notify_message_to_server` (AddNotify bind) → `begin_session` → then `receive_message`
   (id=6) streaming for the whole session.
2. **`http://<donor>:<http>` (7802) `POST /task`** — request/response side channel for
   `login`, `id2string`, and task status. **It binds only AFTER the websocket connects**
   (that is why `:7802` reads "closed" when the session is idle — do not probe it before the ws
   handshake). Responses: login → `{"continuance_token":0,"id":3,"local_user_id":<n>,"result_code":0}`;
   id2string → `{"buffer":"<puid-hex>","buffer_size":33,"id":1,"result":0}`; task → `{"id":5,"status":2}`.

Donor-side handler order (authoritative, from `eac-emulator-linux.log`):
`handshake(timestamp)` → `eos::initialize(productName=VRChat)` →
`create_platform(product_id=a4a57ff548934dbeba0cc7c62cdf9f34, client_id=xyza78910ITit2HAPSDOzpe9gf8y9lAY)` →
`AntiCheatClient_AddNotifyMessageToServer bound` →
`login(Credentials ApiVersion=1, Type=9, Token=<VRChat EOS JWT>)` → `login successful: <local_user_id>` →
`id2string → <puid hex>` → `begin_session → AntiCheat session successfully began`.

- **Login credential Type = 9**, Token = a **VRChat-minted EOS JWT** (`aud/iss = VrcEosProvider`,
  ~60 s lifetime) for the join account. The donor's EOS performs the Connect login and the
  resulting PUID is the account's real PUID — this association is what registers the account.

### What OpenVRC must change (concrete, against current code)

`crates/eac-client/src/emulator.rs`:
- `load_eos_token()` returns a **static** token from config. That cannot work: the EOS JWT lives
  ~60 s. OpenVRC must **mint a fresh EOS token from VRChat's API per donor login** (the same
  `VrcEosProvider` token the retail client fetches), for the account it is joining as.
- Port handling is right (ws=`tcp`, side=`http`, manager=9999, `POST /v1/sessions`). Note the
  side channel (`http`, 7802) is **lazily bound after the ws connects** — connect ws first.

`crates/vrc-net/src/eac_proxy.rs` already has the donor half (handshake/init/create_platform/
login/bind/BeginSession + `receive_message` + `poll_message_to_server`). The remaining work:
1. **Establish + keep the donor session alive BEFORE op231/op226**, logged in as the join account
   with a FRESH EOS JWT. This is what makes op226 pass (proven). Do NOT tear it down.
2. Do the normal Photon join (op231 custom-auth → op226). With the donor session live for the
   account, op226 should pass (it did for the real client on this exact donor).
3. Once on the game server, relay the continuous **event-66** loop: on event code 66, feed the
   blob (param 245) to `receive_message`; poll the donor's `MessageToServer` and
   `raise_event(66, blob)` back. Keep it alive for the whole session.

**Open item to verify on OpenVRC's side:** confirm its prior op226 failures used a *fresh* EOS
token for the *same* account, and that the donor session stayed alive across op226. The capture
proves the donor path works; the most likely OpenVRC bug is a stale/wrong-account EOS login token
to the donor (static token in config vs. the 60 s `VrcEosProvider` JWT).

### Working client recipe that produced this join (for re-capture / regression)
Stub `bbbeae5a` → `VRChat_Data/Plugins/x86_64/EOSSDK-Win64-Shipping.dll`; `config.json`
(`{"ip":"<donor>","ports":{"http":7802,"tcp":7801},"logger":true}`) next to `VRChat.exe`;
`steam_appid.txt`=438100 next to it; Steam client running; create a donor session
(`POST http://<donor>:9999/v1/sessions`, s1 binds 7801); launch **bare `VRChat.exe`** under Proton
(not launch.exe). Donor `GET /v1/sessions` flips `"connected": true` when the stub attaches.
