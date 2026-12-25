# VRChat join / auth state machine — end to end

The complete sequence a VRChat client runs to go from *launched* to *in a world*, as one
narrative spec: every REST call and Photon operation, the parameters they carry (by code),
the responses and return codes, timing where it's known, and exactly where the EAC gate
sits. This is the "what happens, in order" doc; the companions hold the byte formats and
code tables:

- **`photon-codes-reference.md`** — flat lookup for every op / param / event / return code / enum.
- **`photon-deep-events.md`** — byte-level layout of each event and operation payload (with decoded real frames).
- **`photon-deep-transport.md`** — the Photon transport stack (Init handshake, eNet reliability, encryption).
- **`vrchat-photon.md`** §2 — the confirmed auth/connection sequence this doc expands.
- **`vrchat-api.md`** — REST surface (login, instances, travel token, eos token).
- **`vrchat-eac.md`** — the server-side EAC gate and everything proven about op226 `32752`.

Confidence tags: `[confirmed]` = in a cited source doc; `[capture]` = observed live this
project; `SPEC-GAP:` = unverified.

---

## 0. The whole thing at a glance

<div class="joinflow" markdown="0">
<script type="application/json" class="jf-data">
{
  "start": "P4",
  "phases": [
    {
      "id": "P0", "name": "REST login",
      "desc": "HTTPS to api.vrchat.cloud. Password or Steam ticket, optional 2FA, then the EOS identity the webhook later reads.",
      "seq": [
        ["client","api","POST /auth/user"],
        ["api","client","auth cookie (+ 2FA)",1],
        ["client","api","GET /auth/user/eos/token"],
        ["api","client","VrcEosProvider JWT",1],
        ["client","eos","EOS_Connect_Login + BeginSession"]
      ],
      "req": { "op": "HTTP", "title": "Login", "code": "GET /api/1/auth/user\nAuthorization: Basic <user:pass>\nX-Platform: standalonewindows\nX-MacAddress: <hwid>" },
      "res": { "title": "Response", "tabs": [
        { "label": "200 · user", "kind": "ok", "code": "{\n  \"id\": \"usr_...\",\n  \"displayName\": \"...\",\n  \"...\"\n}" },
        { "label": "200 · 2FA", "kind": "plain", "code": "{\n  \"requiresTwoFactorAuth\": [\"totp\", \"otp\"]\n}\n// POST /auth/twofactorauth/{method}/verify" }
      ] }
    },
    {
      "id": "P1", "name": "Instance + token",
      "desc": "Resolve the destination, read its ~region(..), then fetch the travel token (a JWE) that becomes Photon room property key 2.",
      "seq": [
        ["client","api","GET /instances/{loc}"],
        ["client","api","POST /travel/{loc}/request"],
        ["client","api","GET /travel/{loc}/token"],
        ["api","client","{ token (JWE), ... }",1]
      ],
      "req": { "op": "HTTP", "title": "Instance", "code": "GET /api/1/instances/wrld_...:12345~region(eu)" },
      "res": { "title": "Travel token", "tabs": [
        { "label": "200", "kind": "ok", "code": "{\n  \"token\": \"<instance JWE>\",\n  \"canModerateInstance\": false\n}" }
      ] }
    },
    {
      "id": "P2", "name": "NameServer auth",
      "desc": "op231 AuthenticateOnce over WSS. Photon forwards the auth query to VRChat's custom-auth webhook, which stamps the session AuthCookie server-side.",
      "seq": [
        ["client","photon","op231 AuthenticateOnce"],
        ["photon","api","custom-auth webhook",1],
        ["photon","client","resp {230 master, 221 secret}",1]
      ],
      "note": "The webhook writes the AuthCookie EAC/validity bit from the account's EOS/EAC state. Nothing about it is returned to the client.",
      "req": { "op": "OP 231", "title": "Auth query (param 216)", "code": "token=authcookie_<uuid>\n&user=usr_<id>\n&hwid=<40 hex>\n&platform=standalonewindows\n&unityVersion=6000.0.67f1-DWR" },
      "res": { "title": "Response", "tabs": [
        { "label": "retCode 0", "kind": "ok", "code": "{\n  230: <master address>,\n  221: <session secret>,\n  225: <userId>,\n  192: { encryption data }\n}" }
      ] }
    },
    {
      "id": "P3", "name": "Matchmaking",
      "desc": "Connect to the Master with the token shortcut, then JoinGame #1 to get redirected to a GameServer. Region switch recycles the EAC session.",
      "seq": [
        ["client","photon","op226 JoinGame #1 {255 loc, 215:1}"],
        ["photon","client","resp {230 gameserver addr}",1]
      ],
      "req": { "op": "OP 226", "title": "JoinGame #1 (matchmake)", "code": "{\n  255: \"wrld_...:12345~region(eu)\",\n  215: 1   // JoinMode\n}" },
      "res": { "title": "Response", "tabs": [
        { "label": "retCode 0", "kind": "ok", "code": "{\n  230: <gameserver address>\n}" }
      ] }
    },
    {
      "id": "P4", "name": "GameServer join", "gate": { "ok": { "code": "0", "text": " joined — 254 ActorNr, plugin \"Network\"" }, "bad": { "code": "32752", "text": " rejected — AuthCookie EAC bit not set (Phase 2)" } },
      "desc": "GameServer over UDP. Re-auth with the token, then the real join. The \"Network\" plugin's BeforeJoin reads the AuthCookie EAC bit here.",
      "seq": [
        ["client","gameserver","op231 AuthenticateOnce (token)"],
        ["client","gameserver","op226 JoinGame #2"],
        ["gameserver","client","retCode 0 | 32752",1]
      ],
      "req": { "op": "OP 226", "title": "JoinGame #2 — request", "code": "{\n  255: \"wrld_...:12345~region(eu)\",\n  215: 1,          // JoinMode\n  248: { 2: \"<instance JWE>\", ... },\n  249: { ...player props... },\n  232: true, 241: true, 250: true,\n  191: 0x23        // RoomOptionFlags\n}" },
      "res": { "title": "Response — the gate", "tabs": [
        { "label": "0 · joined", "kind": "ok", "code": "{\n  254: 1,            // ActorNr\n  248: { ...room props... },\n  201: \"Network\",     // plugin\n  200: \"1\"\n}" },
        { "label": "32752 · rejected", "kind": "bad", "code": "// OperationResponse 226\n// returnCode 32752 (PluginReportedError)\n// debugMessage \"\"" }
      ] }
    },
    {
      "id": "P5", "name": "In-world",
      "desc": "PhotonEncryptorPlugin loads and the event loop runs. The EAC event-66 loop starts ~3.9 s after join; event 223 refreshes the session token.",
      "seq": [
        ["gameserver","client","event 66 {245: EOS blob}",1],
        ["client","gameserver","op253 RaiseEvent {244:66, 245: blob}"],
        ["gameserver","client","event 223 token refresh {221}",1]
      ],
      "req": { "op": "EVENT 66", "title": "EAC transport loop", "code": "server -> client: Event 66 { 245: byte[] }\nclient -> server: op253    { 244: 66, 245: byte[] }\n// continuous; stopping replies disconnects you" },
      "res": { "title": "Token refresh", "tabs": [
        { "label": "Event 223", "kind": "plain", "code": "// PhotonAuthEvent\n{ 221: <new session token> }\n// client replaces its stored token" }
      ] }
    }
  ]
}
</script>
<div class="jf-fallback">
<pre>
P0  REST login     client <-> api : /auth/user (+2FA), /auth/user/eos/token -> EOS BeginSession
P1  Instance+token client  -> api : GET /instances/{loc}, /travel/{loc}/request, /travel/{loc}/token (JWE)
P2  NameServer     client  -> photon : op231 AuthenticateOnce (WSS); webhook stamps AuthCookie EAC bit
P3  Matchmaking    client  -> photon : op226 JoinGame #1 -> gameserver address
P4  GameServer     client  -> photon : op226 JoinGame #2 (UDP) -> retCode 0  OR  32752
P5  In-world       EAC event-66 loop; event 223 token refresh
</pre>
</div>
</div>

A valid session gets return code `0` at Phase 4; an invalid one gets `32752`
(`PluginReportedError`, empty `debugMessage`). The gate is the server-side
`AuthCookie` EAC bit, stamped during Phase 2 — nothing the client sends in
Phase 4 changes it.
---

## Phase 0 — REST authentication (get the `auth` cookie)

**Trigger:** client launch / login. **Transport:** HTTPS to `api.vrchat.cloud`, BestHTTP +
BouncyCastle with a pinned server key (so a MITM is refused; see `vrchat-mitm-2026-12-06.md`).

Every request carries the build-identity headers (constant per build): `X-Platform`,
`X-Client-Version`, `X-GameServer-Version`, `X-Unity-Version` (`6000.0.67f1-DWR`), `X-Store`,
`X-VRC-Client-Framework`, plus the per-install `X-MacAddress` (hwid) and a `User-Agent`
[capture 2026-12-06; `vrchat-api.md` §1].

Two login provenances exist:

| Path | Request |
|---|---|
| **Web** (username+password) | `GET/POST /auth/user` with HTTP Basic |
| **Steam** (session ticket) | `POST /auth/steam` with the hex Steam auth ticket |

If the account has 2FA, login returns `{"requiresTwoFactorAuth":[...]}` instead of a user;
the client then `POST /auth/twofactorauth/{method}/verify` with the code, where method ∈
`totp` | `otp` | `emailotp` [confirmed: capture]. On success the server sets
the **`auth` cookie** (`authcookie_<uuid>`) — this cookie, *not a JWT*, is what later rides
in the Photon op231 auth query [capture 2026-12-07; `vrchat-photon.md` §2.2].

**EAC/EOS side-channel (desktop only).** Independently of the join, the client mints its EOS
identity: `GET /auth/user/eos/token` → a `VrcEosProvider` JWT (~60 s lifetime), feeds it to
`EOS_Connect_Login` (Type 9) → then `EOS_AntiCheatClient_BeginSession`. On retail this is
driven by the EAC-protected launcher. **This is done at login time, before any Photon
traffic** — and that ordering matters: VRChat's webhook (Phase 2) reads EOS/EAC state that
must already be established [capture; `vrchat-eac.md`].

SPEC-GAP: hwid derivation (40 hex, format known, algorithm not). A random-but-stable value
is accepted; proven not to be the op226 gate (real hwid tried).

---

## Phase 1 — resolve the instance and fetch the join token

**Trigger:** user picks a destination `wrld_<id>:<instanceId>~<tags>`.

1. **`GET /api/1/instances/{worldId}:{instanceId}~<tags>`** — the full location descriptor is
   the path, tags included [capture 2026-12-04; `vrchat-api.md` §3]. Returns the world,
   capacity, and crucially the **`~region(<r>)`** that decides which Photon region to use.
   The `~region(<r>)` is extracted before anything hits Photon.
2. **Travel token (two-step, 2026):**
   - `POST /travel/{loc}/request` — registers the travel.
   - `GET /travel/{loc}/token` — returns `{ token, canModerateInstance }`, the token being a
     **JWE** that becomes Photon room property **key 2** at JoinGame #2.
   The older `POST /instances/{loc}/join` and the `/shortName`→`secureName` routes are
   superseded [capture].

SPEC-GAP: the exact sub-path spelling (`/request` + `/token` vs a single `GET /travel/{loc}`)
is assembled from encrypted literals and not caught on the wire; successful GETs aren't logged
[`runtime-capture-2026-12-04.md` §"Still open" item 1].

---

## Phase 2 — NameServer AuthenticateOnce (op231) and the webhook

**Trigger:** need a Photon session for the target region. **Transport:** WSS to the Photon
NameServer (`wss://ns.photonengine.io` / regional `ns-<r>.photonengine.io`, :443,
`websocket-sharp`), **not UDP** [capture 2026-12-04]. Photon library `5.1.17.0`.

The client sends **op231 AuthenticateOnce** — VRChat uses AuthenticateOnce (231), not
Authenticate (230), so the custom-auth runs once per session rather than per server
[`vrchat-photon.md` §2.1].

**op231 request params** [confirmed: `vrchat-photon.md` §2.2; capture 2026-12-07]:

| Param | Name | Value |
|---:|---|---|
| 193 | EncryptionMode | `13` (DatagramEncryptionGCM) |
| 195 | ExpectedProtocol | `0` |
| 210 | Region | e.g. `eu`, `usw` |
| 217 | ClientAuthenticationType | `0` = Custom |
| 220 | AppVersion | `Release_<n>_<m>` (SPEC-GAP: exact current string) |
| 224 | ApplicationId | `bf0942f7-9935-4192-b359-f092fa85bef1` (never rotated) |
| 216 | ClientAuthenticationParams | URL query (below) |

Param-216 query, live [capture 2026-12-07]:
```
token=authcookie_<uuid>&user=usr_<id>&hwid=<40hex>&platform=standalonewindows&unityVersion=6000.0.67f1-DWR
```
Five fields, this order. The `token` is the Phase-0 `auth` cookie [capture]. There
is **no** param 214 (it's a GET-style query, not a POST form), and no EAC/EOS/nonce field.

**The webhook (the actual gate).** Photon forwards the custom-auth params to VRChat's
server-side custom-auth webhook. The webhook validates the cookie **and** writes an
`AuthCookie` (a `Dictionary<string,object>` on the Photon session) that encodes the account's
EAC/validity status, derived from the EOS/EAC session established in Phase 0. This decision is
entirely server-side and **not reflected in anything the client receives** — proven because
a reimplemented client that reads every returned key still reaches ConnectedToMaster, yet
op226 later fails [capture; `vrchat-eac.md` §2026-12-05]. The managed hook
`OnCustomAuthenticationResponse(Dictionary<string,object>)` fires here on success.

**op231 response** (OperationResponse 231, retCode 0) — NameServer form
[confirmed: capture]:

| Param | Name | Meaning |
|---:|---|---|
| 230 | Address | Master server address to connect to next |
| 221 | Secret/Token | session token for the Master token-shortcut |
| 225 | UserId | user id assigned/confirmed |
| 192 | EncryptionData | sub-dict {0 Mode, 1 Secret1, 2 Secret2} for datagram GCM |
| 202 | NickName | |
| 196 | Cluster | |
| 245 | Data | custom data |

There is **no client-visible AuthCookie key** — the EAC bit never leaves the server
[capture]. Token 221 is stored for reuse on the Master token-shortcut.

---

## Phase 3 — Master connect + JoinGame #1 (matchmaking) + region switch

**Trigger:** op231 returned a Master address (230) and token (221).

The client connects to the Master over UDP (`:27001`) and re-authenticates using the **token-shortcut**
(present the 221 secret instead of re-running custom auth). Then:

- **op226 JoinGame #1** — params `{255 RoomName (location), 215 JoinMode:1}` [`vrchat-photon.md`
  §2.1]. This is the matchmaking/redirect probe; the Master answers
  with the **GameServer address (230)** to connect to. SPEC-GAP: the source doesn't state
  JoinGame #1's exact response shape; treated as a redirect [`vrchat-photon.md` §2.1].

- **Region switch.** If the instance's `~region(<r>)` differs from the region the client's
  Master is on, the client drops the connection and re-authenticates on the target region.
  This recycles the EAC anti-cheat session: **AntiCheat EndSession → BeginSession**
  [capture 2026-12-04, `runtime-capture-2026-12-04.md` §"join state machine order"]. A fresh
  NameServer AuthenticateOnce runs when the region differs.

Client log order here [capture 2026-12-04]: `OnConnectedToMaster` → `Requesting join token`
→ (`Switching to network region <r>` + EAC cycle) → `OnCustomAuthenticationResponse` →
`OnConnectedToMaster (target)` → `Entering Room`.

---

## Phase 4 — GameServer connect + JoinGame #2 (the real join, and the gate)

**Trigger:** matchmaking gave a GameServer address. **Transport:** the GameServer is **UDP**
(`:27002`, GpBinary/eNet), like the Master (`:27001`); only the NameServer is WSS [capture 2026-12-04].
See `photon-deep-transport.md` for the eNet/encryption handshake on this socket.

1. **op231 AuthenticateOnce (per server)** on the GameServer, via the token-shortcut (221), to
   bind the authenticated session to this server [capture: op231 response seen inbound on the
   gameserver channel]. `PhotonEncryptorPlugin` key exchange rides here.

2. **op226 JoinGame #2** — the actual room join. Request params [confirmed: `vrchat-photon.md`
   §2.3; capture, decoded in `photon-deep-events.md`]:

   | Param | Name | Value |
   |---:|---|---|
   | 255 | RoomName | full location `wrld_<id>:<inst>~<tags>` |
   | 215 | JoinMode | `1` = CreateIfNotExists |
   | 232 | CheckUserOnJoin | true |
   | 241 | CleanupCacheOnLeave | true |
   | 250 | Broadcast | true |
   | 191 | RoomOptionFlags | `0x23` (CheckUserOnJoin\|DeleteCacheOnLeave\|BroadcastPropsChangeToAll) |
   | 249 | PlayerProperties | string-keyed Hashtable: `faceTrackingVersion`, `modTag`, `isInvisible`, `inVRMode`, `showSocialRank`, `showGroupBadgeToOthers`, `groupOnNameplate`, `useImpostorAsFallback` [capture, decoded] |
   | 248 | GameProperties | byte-keyed: 253 IsOpen=true, 254 IsVisible=false, 250 PropsListedInLobby → **key 2 = the Phase-1 instance JWE token** |

   This JoinGame #2 is byte-aligned to a passing retail client [capture].

3. **Server-side BeforeJoin.** A Photon server plugin named **"Network" (version "1")** runs its
   `BeforeJoin` hook, reads the session's `AuthCookie` EAC bit (set in Phase 2), and decides:

   **op226 JoinGame #2 response** (OperationResponse 226):

   | Outcome | returnCode | Body |
   |---|---|---|
   | **Success** | `0` | `254 ActorNr` (ours, e.g. 1), `248 GameProperties` (254 IsVisible, 253 IsOpen, 248 MasterClientId, 246 PlayerTtl, 245 EmptyRoomTtl, 243 MaxPlayersInt, 255 MaxPlayers…), `191 RoomOptionFlags` (0x73), `201 PluginName="Network"`, `200 PluginVersion="1"` [capture, decoded] |
   | **EAC reject** | **`32752`** (PluginReportedError) | empty `debugMessage` — the plugin's `Fail("")` |

   The success body's plugin identity (`201"Network"/200"1"`) is the very plugin that made the
   reject decision.

**What is proven about the 32752 branch** [capture]:
- Every client-observable input to this op226 — params, op231 params, hwid, the travel token,
  REST headers, the EAC message exchange — can be byte-matched to a *passing* retail client on
  the same account and machine, and it still fails. So the gate is **not** anything the
  client sends.
- It is **per-connection**, not per-account: retail in-world on the same account does not help
  a separate Photon connection.
- It fires **before** any EAC message loop (Phase 5 event 66 is post-join), so the event-66
  loop is not the gate.
- Conclusion: the gate is the server-side AuthCookie EAC bit, bound to the genuine client's
  own in-process EOS/EAC session; a standalone relay client cannot set it. Viable path =
  co-process/ride-along.

---

## Phase 5 — in-world

On a `0` response the client is in the room. What starts:

1. **PhotonEncryptorPlugin.dll loads** (its `egencrypt2`/`egdecrypt2` appear) — a reliable
   "reached the game server / op226 passed" signal [capture].
2. **Post-join raises** [capture]: `op253 {244:34}` (rate-limit table),
   `op253 {244:202}` instantiate (`{0:"VRCPlayer", 4:viewIds, 6:serverTime, 7:instId}`), and an
   event 3 (sync request) to the master [capture, decoded in `photon-deep-events.md`].
3. **EAC event-66 loop** begins ~3.9 s after join and runs continuously: server → client
   **Event 66** `{245: byte[] EOS blob}`; client → server **op253 RaiseEvent** `{244:Byte(66),
   245: byte[] blob}`. EAC disconnects you if you stop replying. Fully decoded both directions
   in `photon-deep-events.md` / `photon-wire-reference-2026-12-06.md`. The loop is not
   required to reach op226 but is required to stay in-world long-term.
4. **Token refresh — Event 223 (PhotonAuthEvent).** Mid-session the server pushes a new token
   in param 221; the client replaces its stored token (`EventCode::AUTH_EVENT` = 223).

From here the normal gameplay event stream flows (voice 1, movement 12, object sync 16,
Udon 10/11/18, etc.) — see `photon-deep-events.md`.

---

## Failure-branch quick reference

| Symptom | returnCode | Where | Meaning |
|---|---:|---|---|
| op231 custom auth rejected | 32755 CustomAuthenticationFailed | NameServer | bad/expired authcookie or webhook reject at the auth step |
| op231 ticket expired | 32753 | any | session token stale → re-run NameServer AuthOnce |
| **op226 EAC reject** | **32752 PluginReportedError** | GameServer BeforeJoin | **the live-join blocker** — AuthCookie EAC bit invalid; `debugMessage` empty |
| op226 plugin mismatch | 32751 | GameServer | server plugin version mismatch |
| op226 join races | 32746–32750 | GameServer | already-joined / inactive / excluded / active joiner |

Full return-code table: `photon-codes-reference.md` §7.

---

## iOS join flow (differences from desktop)

Everything above is the **desktop (standalone Windows)** flow. iOS runs the same
VRChat `Assembly-CSharp` and the **same Photon application layer** — identical op231 /
op226 / op253 opcodes, the same event codes, the same `VRCFlowNetworkManager` state
machine — so Phases 1–4 are structurally the same. Only the platform identity and the
attestation half of the gate differ. iOS is a first-class platform in the client:
`VRC.Core.ApiUserPlatforms` exposes `SupportsStandaloneWindows` / `SupportsAndroid` /
`SupportsiOS` (`ApiModel.SupportedPlatforms`), and the iOS build ships as
`com.vrchat` (`VRChat.app/Info.plist`, `LSRequiresIPhoneOS`).

Source note: the readable decompile this doc draws on **is** the iOS build
(`com.vrchat.mobile_v2026.4.10100` `.ipa`, `Sentry.Unity.iOS`, `iOSInfo` assembly), but
Cpp2IL recovered structure only (empty method bodies) and the iOS attestation is
implemented in native Objective-C/Swift outside il2cpp — so the Apple-specific pieces
below are marked `SPEC-GAP` where they can't be read from managed code.

**Phase 0 — REST auth.** No Steam. `POST /auth/steam` is desktop-only; iOS signs in with
username/password (+2FA) over the same REST API, or Sign in with Apple. The identity
headers change platform: `X-Platform` and the op231 param-216 `platform=` field become
the iOS value (`SupportedPlatforms.iOS`). `SPEC-GAP:` the exact literal — only
`"standalonewindows"` and `"android"` surface as string constants in the decompile; the
iOS value is near-certainly `"ios"` but not confirmed from a capture. `SPEC-GAP:` whether
the op231 `unityVersion` carries the `-DWR` suffix on iOS (that suffix is a desktop
observation).

**Phase 1–4 — token + Photon join.** Same `/travel` token fetch, same NameServer op231,
same Master/GameServer op226. One **content gate** matters more on iOS than desktop: a
world or avatar with no iOS build cannot be entered — `getInstance`/travel surfaces *"The
world you are trying to travel to is not available on your platform"* (desktop string
`0xE086208`), enforced against the content's `SupportedPlatforms`.

**The attestation half of the op226 gate is NOT EAC on iOS.** Desktop satisfies the
server-side AuthCookie integrity bit via EasyAntiCheat + EOS AntiCheat (the
`NativeAppAPI.RequestIntegrityToken` challenge minted by the EAC launcher, plus the
in-world **event-66** EOS message loop, plus `GET /auth/user/eos/token`). **None of that
exists on iOS:**

- No EasyAntiCheat, no EOS AntiCheat SDK, no `start_protected_game` launcher, and
  **no in-world event-66 loop** (event 66 is an EOS-AntiCheat transport; absent on iOS).
- No `GET /auth/user/eos/token` (that provider is EOS/desktop-specific).
- The cross-platform `NativeAppAPI.RequestIntegrityToken(requestHash) → ReceiveIntegrityToken(token)`
  bridge still exists (same managed signatures as desktop; see
  `vrchat-il2cpp-dumps`), but on iOS the token is minted by
  **native Apple device attestation**, bridged in from Objective-C. `SPEC-GAP:` the exact
  Apple API is not in the managed decompile — most likely **App Attest**
  (`DCAppAttestService`) and/or **DeviceCheck**, but this is inference, not evidence (the
  only managed integrity symbols present are Oculus's `ovr_DeviceApplicationIntegrity_*`,
  which is Quest, not iOS).

So on iOS the op226 **BeforeJoin gate is the same mechanism** — the server's "Network"
plugin reads the AuthCookie integrity bit and returns `32752` `Fail("")` if it's not set —
but the bit is established by Apple attestation instead of EAC. This means the iOS path is
**not** a shortcut for a reimplemented client: it trades an EAC gate for an Apple App-Attest
gate (hardware-backed, per-device key in the Secure Enclave), which is harder to forge than
EAC, not easier. `SPEC-GAP:` where iOS submits its
integrity token (REST endpoint vs a Photon param) is uncaptured.

**Not join-relevant but platform context:** in-app purchases use
`UnityEngine.Purchasing.Apple` (StoreKit) instead of Steam; crash/telemetry via
`Sentry.Unity.iOS`.
