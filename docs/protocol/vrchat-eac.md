# VRChat EAC / EOS Anti-Cheat — transport (reverse-engineered 2026-12-05)

**Status: CONFIRMED by live capture** of the retail `VRChat.exe`, via Frida hooks on the
EOS AntiCheat exports, `ws2_32` sockets, and the Photon encryptor
(`PhotonEncryptorPlugin.dll` `egencrypt2`/`egdecrypt2`).
Captures: `docs/protocol/captures/eac-photon-plaintext.txt`.

This supersedes the earlier assumption (that the EAC token goes in a Photon room
property, or that a single pre-join attestation blob exists). **It does not. EAC is a
continuous, bidirectional, server-driven message exchange carried as Photon events on
the game-server connection.**

## The EAC handshake (captured live)

Order of EOS AntiCheat calls (EOS SDK exports):
```
EOS_Platform_Create
EOS_Connect_Login            (+ EOS_Connect_CreateUser if the account has no product user)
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
per-session tag (e.g. `4e73`, `827b`, `4122`, `da0d`) + an incrementing counter.

## The transport = Photon game server (NOT a room property, NOT a webhook)

One cycle, from the interleaved socket + EOS capture:
```
RECVFROM  len≈1200  from game server (Photon UDP)   <- server sends EAC data in a Photon event
EOS_AntiCheatClient_ReceiveMessageFromServer size=N <- client feeds that blob to EAC
*** MessageToServer size=M                           <- EAC produces the reply blob
SEND  <gameserver>:27002  len≈M+62 (Photon-framed)   -> client sends the reply to the game server (Photon UDP)
```
- **Game server**: Photon UDP, port **27002** (e.g. `86.105.169.31:27002`). Per-region
  clusters (`gcsc*`/`gcash*`/… on `:27001` master, `:27002` game).

### Photon encoding (from `egencrypt2`/`egdecrypt2` plaintext — the wire is AES-256)
- **Outgoing** (client→server, a `MessageToServer`): a Photon **OperationRequest**,
  opcode `0xFD` = **253 (OpRaiseEvent)**. Params: `0xF4`(**244 = Code**) = event code
  **`0x42` = 66**; `0xF5`(**245 = Data**) = the EAC byte-array blob.
  Sample: `…f3 02 fd 02 f4 03 42 f5 43 18 [02004700da0d…blob]`
- **Incoming** (server→client, a `ReceiveMessageFromServer`): a Photon **Event**
  (`f3 04`), event **code `0x42` = 66**, same byte-array blob.
  Sample: `…f3 04 42 02 f5 43 18 [02000b00da0d…blob]`

So **EAC messages are Photon events with code 66 (0x42)**, blob in parameter 245. (Exact
GpBinary param value types — the `43 18` markers — should be confirmed by decoding the
saved plaintext samples with a Protocol16/18 decoder.)

## op226 gate + op231 custom-auth (confirmed 2026-12-05)

- **op226 = the EAC gate.** Photon `BeforeJoin` plugin rejects a join whose server-side
  AuthCookie is not stamped EAC-attestation-valid → retCode **32752** (`PLUGIN_REPORTED_ERROR`,
  empty debug message = `Fail("")`). The AuthCookie is server-side state; the client cannot
  set or send it.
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
  room-property JWE). Matches `client-behavior.md` {191,215,232,241,248,249,250,255}.

### The backend frontier (server-side)
The retail client passes op226 because VRChat's backend considers **its account's EAC session
valid** at custom-auth time. How that session becomes known to the backend *before* op226 is the
open question: the EAC message exchange itself runs over the Photon **game server** (event 66),
which is reached only *after* op226 — a chicken-and-egg the retail client resolves (likely because
it is a genuine EAC-protected process whose EOS AntiCheat session is registered with Epic/VRChat's
anti-cheat backend under the account's EOS ProductUserId, independent of the per-instance Photon
join). The remaining unknown is the webhook's EAC-status source. Everything up to it (attestation
call flow, transport, encoding, op-param shapes) is now mapped.

## 2026-12-05 — PROVEN (ruling out the easy hypotheses; the gate is server-side & unobservable)

Everything below was tested, not inferred:
- **AppVersion is NOT the gate.** Memory-scanned the live retail client's heap: Photon
  `AppVersion` = `Release_1936_2.5`. A reimplemented client sending the identical string still
  fails, so this is ruled out.
- **Account + join-token are NOT the gate.** A join run on the retail client's own
  EAC-established account obtained a REAL 1425-byte JWE travel token (`eyJhbGci…`, version 2)
  from `POST /travel/{loc}/request` → `GET /travel/{loc}/token`, custom-auth returned a Token,
  AppVersion correct — and op226 STILL failed `32752`. So it is NOT the account, NOT the travel
  token, NOT the AppVersion. (The REST/travel/token path works fully for a real account.)
- **It is the CLIENT, not the account.** Same account: the retail VRChat client passes op226
  where a reimplemented client fails. The difference is the retail client maintains an active,
  validated EAC session (it runs the continuous event-66 exchange); without a game-server reach
  (op226-gated) nothing feeds `ReceiveMessageFromServer`. Chicken-and-egg confirmed.
- **Bootstrap timing (retail, captured via egdecrypt2):** `OP231_RESP retCode=0` (custom-auth
  OK) → `OP226_REQ` → first `EVENT66` (EAC) only ~3.9 s LATER on the game server. So op226 at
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

**Bottom line (proven):** a standalone reimplemented client cannot pass op226. The gate needs an
active validated EAC session the account can only get from a genuine EAC-protected process
completing the event-66 exchange. No client-side field (account, token, hwid, AppVersion) changes
the verdict; the server-side decision is not observable (MITM blocked by il2cpp stripping).

## Capture method (reproducible)
`VRChat.exe` can run **without the real EAC kernel driver** (launched directly, not via
`start_protected_game.exe`), so Frida attaches. Hook `EOSSDK-Win64-Shipping` AntiCheat exports +
`ws2_32` send/recv + `PhotonEncryptorPlugin.dll` `egencrypt2`/`egdecrypt2`. Launch
`VRChat.exe --no-vr` directly (needs Steam running + a `steam_appid.txt` of `438100`;
remove it after). Note: whether the launch lands in an EAC instance (triggering the
handshake) is ~50/50 per run depending on the auto-joined world.

---

## 2026-12-05 (later) — END-TO-END JOIN PROVEN; op226 IS passable

A bare retail `VRChat.exe` — launched directly (no `start_protected_game.exe`, no real EAC
kernel driver) — **passed op226 and fully joined a live online instance**. Full chain, captured:

```
AntiCheat Session Begin: Success → OnCustomAuthenticationResponse (op231)
→ Connected to master in usw → Joining wrld_505f4d19…MoonLit Wanderings (op226)
→ I am MASTER → Finished entering world → OnPlayerJoined <account> → dwell 60s
```

**What this means:** a genuine EAC session, established under the account's EOS PUID, makes the
account EAC-valid at VRChat's backend, so the op231 webhook stamps the AuthCookie valid and
**op226 passes**. The earlier "chicken-and-egg, server-side, unobservable, standalone can't pass"
conclusion was too pessimistic: logging an EAC-protected process in with the account's identity is
what the backend recognizes. No real EAC kernel driver was involved in this join.

### EOS AntiCheat call flow (exact, both ends)

The EOS AntiCheat login/session packet stream (EOS-call JSON packets, `{"name": "...", "id": N, ...}`):
`handshake`(timestamp) → `initialize_eos` (`productName=VRChat`) →
`create_platform`(`product_id=a4a57ff548934dbeba0cc7c62cdf9f34`,
`client_id=xyza78910ITit2HAPSDOzpe9gf8y9lAY`) →
`AntiCheatClient_AddNotifyMessageToServer` (bind) →
`begin_session` → then `receive_message` streaming for the whole session.

- **Login credential Type = 9**, Token = a **VRChat-minted EOS JWT** (`aud/iss = VrcEosProvider`,
  ~60 s lifetime) for the join account. The Connect login resolves the account's real EOS
  ProductUserId — this association is what registers the account as EAC-valid. Because the EOS
  JWT lives only ~60 s, it must be freshly minted from VRChat's API (`GET /auth/user/eos/token`)
  per login, for the account being joined as.

### In-world event-66 loop (required to stay joined)
Once on the game server, the client relays the continuous **event-66** loop: on event code 66,
feed the blob (param 245) to `EOS_AntiCheatClient_ReceiveMessageFromServer`; the resulting
`MessageToServer` blob is sent back as `op253 RaiseEvent {244: Byte(66), 245: byte[] blob}`
(reliable). EAC disconnects the client if it stops responding.

---

## 2026-12-23 — EOS AntiCheat API surface (retail GameAssembly.dll) + the two attestation tiers

Grepped the retail Steam `GameAssembly.dll` (sha256 `5dd5f237…`, build 1936 era) string table
for the EOS AntiCheat P/Invoke names. The il2cpp metadata is encrypted (Il2CppDumper: "Metadata
file not found or encrypted"; header `0e a3 5d 5b…`, not the `AF 1B B1 FA` magic), so managed
method names/RVAs are not available — but the `EOS_AntiCheat*` symbol strings are plaintext.

VRChat links the **full EOS AntiCheat topology**, not just the client token path:

* **Client** (`EOS_AntiCheatClient_*`): `BeginSession`/`EndSession`, `AddNotifyMessageToServer`,
  `ReceiveMessageFromServer` (the event-66 loop), `AddNotifyClientIntegrityViolated`, `PollStatus`,
  `ProtectMessage`/`UnprotectMessage`/`GetProtectMessageOutputLength`, `GetModuleBuildId`,
  `GetSystemRequirementStatus`, `AddExternalIntegrityCatalog`, and a **peer** mesh
  (`RegisterPeer`/`UnregisterPeer`, `AddNotifyMessageToPeer`/`ReceiveMessageFromPeer`,
  `AddNotifyPeerActionRequired`, `AddNotifyPeerAuthStatusChanged`).
* **Server** (`EOS_AntiCheatServer_*`): `BeginSession`/`EndSession`, `RegisterClient`/`UnregisterClient`,
  `SetClientDetails`/`SetClientNetworkState`/`SetGameSessionId`, `AddNotifyMessageToClient`,
  `ReceiveMessageFromClient`, `AddNotifyClientActionRequired`, `AddNotifyClientAuthStatusChanged`,
  plus `RegisterEvent`/`LogEvent`/`LogGameRound*`/`LogPlayer*` telemetry.

This explains the emulator/openvrc observation (attested token, but not "fully attested"): there
are **two tiers**. Tier 1 (join) is the op 231 webhook stamping the cookie join-valid from
server-side EOS-PUID state — any genuine EAC process under the account (incl. an EAC emulator's
real VRChat host) satisfies it, so op 226 passes. Tier 2 (continuous) is the live `ProtectMessage`
event-66 loop whose `ClientAuthStatusChanged` validates the **client's own process** against Epic's
backend; a reimplemented/proxied client's process is not EAC-protected, so relayed blobs attest the
host, its auth status never completes, and `ClientActionRequired`/disconnect follows. Recorded in
`docs/formats/vrchat-eac.hpp` (`EacApiCall` + the two-tier comment).

### 2026-12-23 correction — the op 226 join tier is PER-CONNECTION, not per-account

The earlier two-tier note said tier 1 was satisfied by server-side account/EOS-PUID state, so "any
genuine EAC process under the account (even an emulator's) makes the account join-valid." Controlled
experiments in the `TrippleAWap/openvrc` reimplementation (`docs/EAC_NEXT_STEPS.md`, pt4–pt9, live
donor runs 2026-12-04..07) **refute that**:

* **pt8 concurrent test (decisive):** with genuine retail **in-world** on account Claude223 through the
  same external EAC donor (so the account's PUID is provably op 226-valid right now), running the
  standalone client (`openvrc join`) concurrently — **same account, same donor, same IP** — still gets
  **32752**. Account-level EAC recognition is therefore eliminated: EAC validity is bound to the
  **specific client connection/session**, not the account.
* The op 231 webhook stamps the AuthCookie EAC bit from something the genuine client's own process
  produces per session — its **in-process** EOS/EAC session correlated to that same process's
  Photon/login connection. A standalone process relaying EAC to an external donor over a socket cannot
  provide that correlation, so the bit is never set and op 226 returns 32752 at `BeforeJoin`.
* The EAC-emulator case that *does* pass op 226 is a genuine `VRChat.exe` whose `EOSSDK-Win64-Shipping.dll`
  is a wrapper emulator (plus `.real.dll`) loaded **in-process**, while that same process makes the join —
  the same-process binding still holds; the emulator only swaps the SDK.
* **Event 66 is post-join:** openvrc logged exactly one incoming event (op 226, bounced ~176 ms in) and
  **zero** event 66 — the GameServer rejects op 226 before opening the EAC channel. So the donor relay
  fails at **tier 1 (join)**, not tier 2; driving the event-66 loop cannot help a client rejected at the gate.

Consequence: a fully standalone reimplemented client passing op 226 via an external donor relay is not
supported by any evidence; the only path the data allows is **co-process / ride-along** (a genuine
VRChat process owns the joining connection). Recorded in `docs/formats/vrchat-eac.hpp` and
`docs/formats/vrchat-auth.hpp`.
