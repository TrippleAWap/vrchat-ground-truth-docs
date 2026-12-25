# Official VRChat client behaviour

Status: research notes, compiled 2026-11-21 from public sources only. No traffic was sent
to VRChat or Photon servers while writing this, and no credentials were used.

This doc covers *behaviour*: what the official client does, in what order, and how often.
Wire formats are in the sibling docs and are referenced, not repeated:

- [vrchat-api.md](vrchat-api.md): HTTP API, auth, `/config`, pipeline WebSocket.
- [photon-transport.md](photon-transport.md): eNet commands, init, reliability, encryption framing.
- [photon-serialization.md](photon-serialization.md): Protocol18, LoadBalancing op/param codes.
- [vrchat-photon.md](vrchat-photon.md): VRChat room names, properties, event codes and payloads.

Tags: `[confirmed: <url>]` means a public source states or shows it (code, a capture write-up,
or an official doc). It has not been checked against live traffic by us.
`[uncertain]` marks an inference, a single unverified claim, an emulator's guess, or
historical (2021–22, "HIST") behaviour that may have changed.

---

## 1. Startup: API call sequence and headers

### 1.1 Headers the VRChat client stack sends

The official VRChat SDK (the same `VRC.Core` API layer that the game uses) sets these
default headers on every API request:

```
User-Agent:       VRC.Core.BestHTTP
X-MacAddress:     <API.DeviceID>          (the hwid)
X-SDK-Version:    <sdk version>           (SDK only)
X-Platform:       <platform>              e.g. standalonewindows
X-Unity-Version:  <Application.unityVersion>
Accept:           application/json
Cookie:           auth=…; twoFactorAuth=…  (only for host api.vrchat.cloud)
```
[confirmed: https://github.com/Tree-Roots/VRChatPackages/blob/HEAD/Packages/com.vrchat.base/Editor/VRCSDK/Dependencies/VRChat/API/VRCApi.cs
(mirror of the official `com.vrchat.base` package, `static VRCApi()` and `GetCookies`)].
JSON bodies use camelCase property names and drop nulls [confirmed: same file, `JsonSerializerSettings`].

A 2022 headless bot copied the *game* client's headers as: `X-Requested-With: XMLHttpRequest`,
`X-MacAddress`, `X-Client-Version: <client version>`, `X-Platform: standalonewindows`,
`Origin: vrchat.com`, `Connection: Keep-Alive, TE`, `TE: identity`,
`User-Agent: VRC.Core.BestHTTP`, plus the legacy `?apiKey=…&organization=vrchat` query
[uncertain/HIST: https://github.com/d4ne/XanotyPhoton/blob/HEAD/Modules/VRChat/VRBot/VRBot.cs,
`SetupClient`]. Whether the 2026 client still sends `X-Requested-With`/`Origin`/`apiKey` is unknown.

SPEC-GAP: exact 2026 game header set.

### 1.2 Call sequence

No public source gives a full ordered trace of the 2026 game client's startup. What is known:

| Step | Call | Source |
|---|---|---|
| 1 | `GET /config` (no auth). `ClientConfig::FetchConfig` exists in the client | [confirmed: https://github.com/dwgx/Romantic/blob/HEAD/research/API-MAP-FULL.md (§5 row 11–18)]; order [uncertain] |
| 2 | `GET /auth/user` with cookies (Basic auth only on fresh login; 2FA if required) | [confirmed: vrchat-api.md §2]; `APIUser::Login` [confirmed: Romantic API-MAP.md §4.7] |
| 3 | Session data the client fetched during a 2026 session (seen as real `GET … HTTP/1.1` request lines in client memory): `/auth/user/moderations`, `/auth/user/avatarmoderations`, `/auth/user/playermoderations`, `/economy/licenses/active`, `/economy/purchases?buyerId=…`, `/user/{usr}/economy/balance`, `/users/{usr}/groups/permissions`, `/users/{usr}/groups/requested`, `/inventory`, `/inventory?holderId=…&equipSlot=companion\|portal`, `/infoPush?include=…`, `/user/{usr}/cosmetics?type=nameplateEffect`, `/avatars/{avtr}`, `/avatars/favorites?…`, plus `/auth/user/friends`, `/auth/user/notifications`, `/favorites` | [confirmed: https://github.com/dwgx/Romantic/blob/HEAD/research/API-MAP.md §4.4, §4.7]. The order and timing are [uncertain] |
| 4 | Photon: `Using nameserver host: ns.photonengine.io`, then `Locating best region` (pings regions), `Got best network region: <region>`, `Selected network region: <region>` | [confirmed: log lines quoted in https://github.com/dwgx/Romantic/blob/HEAD/research/S3-FIRST-CAPTURE.md §2.6] |
| 5 | Pipeline WebSocket connect | [confirmed: vrchat-api.md §5]. Timing relative to Photon is [uncertain] |
| 6 | Join home world (§2) | [uncertain: inference] |

HIST: in 2021–22, while in a world, the bot sent `PUT /visits` with `{"userId","worldId":<location>}`
every 30 s. Before each join it sent `PUT /joins` with the same body [uncertain/HIST: XanotyPhoton
VRBot.cs, `VisitPing` timer 30000 ms and `JoinRoom`]. Neither path is in the community spec.

RESOLVED (decomp): the 2026 client does **not** call `/visits` or `/joins` — neither path literal exists in the
iOS 2026.4.1 binary. The equivalent keep-alive is now the `/travel` family: before join it posts
`POST travel/{location}/request`, and while in the world a coroutine posts `POST travel/{location}/refresh`
every 30 s (the same 30 s cadence the old bot used for `/visits`), with exponential backoff 1→32 s on failure and a
reset to 30 s on success [disasm 2026.4.1: travel refresh coroutine @0x1902B74; backoff @0x18A51EC, reset
@0x18A5354]. See vrchat-api.md §4 for the request/token/refresh sub-routes.

---

## 2. Instance join, end to end

### 2.1 Overview (one join, current client)

```mermaid
sequenceDiagram
    participant C as Client
    participant API as VRChat API
    participant NS as NameServer
    participant MS as Master
    participant GS as GameServer
    C->>API: GET /instances/{worldId}:{instanceId}<br/>instance info, photonRegion, capacity
    Note right of API: [uncertain order]
    C->>API: GET /worlds/{worldId}<br/>→ download bundle (vrchat-api.md §3.3)
    C->>NS: WSS connect ns.photonengine.io:443<br/>only once per session or region
    C->>NS: op 231 AuthenticateOnce<br/>(protected by TLS, no ExchangeKeys)
    NS-->>C: 230 master address, 221 token,<br/>192 EncryptionData {0:13, 1:secret1, 2:secret2}
    C-xNS: disconnect
    C->>MS: UDP connect {master}:27001<br/>Init carries the token
    MS-->>C: server enables GCM, sends the first<br/>encrypted datagram (client follows)
    MS-->>C: Authenticate response<br/>(no client auth op is sent)
    C->>MS: op 226 JoinGame #35;1 {255: location, 215: 1}
    MS-->>C: 230 game server address
    C-xMS: disconnect
    C->>API: fetch instance join token (JWE), §2.4
    C->>GS: UDP connect {game}:27002<br/>Init carries the token, GCM as above
    GS-->>C: Authenticate response
    C->>GS: op 226 JoinGame #35;2<br/>{191, 215, 232, 241, 248 (+JWE), 249, 250, 255}
    GS-->>C: 254 own actorNr, 249 actor props,<br/>252 actor list, 248 room props
    C->>GS: raise {244:34}, 202 instantiate,<br/>sync requests, … (§2.6)
```

Each step and its sources follow below.

### 2.2 NameServer and AuthenticateOnce

- The client uses Photon `AuthMode` 2 (`AuthOnceWss`): the NameServer connection is WSS on port 443, and Master
  and Game are UDP [disasm 2026.4.1: @0x282C7C4, @0x13234D0; NameServer capture:
  [runtime-capture-2026-12-04.md](runtime-capture-2026-12-04.md)]. Op 231 carries `193 EncryptionMode = 13`
  and `195 ExpectedProtocol = 0` (UDP, for the later legs) [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/HEAD/Operations.md;
  param list in vrchat-photon.md §2.2].
- TLS already protects this leg, so the client sends no `ExchangeKeys` and no payload encryption is set up
  [disasm 2026.4.1: `OnStatusChanged` @0x1323B08]. The generic Photon code does a DH exchange here only when the
  NameServer is on UDP or TCP. The classes for it (`DiffieHellmanCryptoProvider`, `OakleyGroups`) are in the binary but
  unused on this path.
- NameServer host: `ns.photonengine.io` [confirmed: client log line, Romantic S3-FIRST-CAPTURE.md §2.6].
  `/config.photonNameserverOverrides` may replace it [uncertain].
- Ports: NameServer WSS 443, then Photon's *alternative* UDP ports 27001 (Master) and 27002 (Game).
  Captured Master/Game traffic was on 27001/27002, e.g. `gctok1018.exitgames.com:27001`
  [confirmed: Romantic S3-FIRST-CAPTURE.md §2.1, §2.4]. Port table [confirmed:
  https://doc.photonengine.com/realtime/current/connection-and-authentication/tcp-and-udp-port-numbers].
  PUN-style `UseAlternativeUdpPorts` rewrites the master address 5055→27001, 5056→27002, 5058→27000
  [confirmed: LoadBalancingClient.cs above, NameServer auth branch].
- Op 231 is sent once per session. A world switch (`254` then `226`, `226`) does not repeat it
  [confirmed: Harmonyasha Operations.md]. One capture had two 231s in one session
  [confirmed: https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md §5]. A region change
  (`Switching to network region …` log line, [confirmed as a log line: https://github.com/Modbot/Modbot/blob/HEAD/src/Modbot.Companion/LogReading/BehaviourEventParser.cs])
  probably needs a new NameServer auth, because the region is a 231 parameter [uncertain].
- The response handling in LoadBalancingClient [confirmed: LoadBalancingClient.cs `OnOperationResponse`]:
  - It stores `221` as `AuthValues.Token`. Any response carrying `221` updates the token, and so does event 223.
  - If `192 EncryptionData` is present on the NameServer or Master response, it calls `SetupEncryption` (§5).
  - It reads `230` as the master address, then `DisconnectToReconnect()`.
  - On a non-zero return code it maps the code to a DisconnectCause (`InvalidAuthentication 32767`,
    `CustomAuthenticationFailed 32755`, `InvalidRegion`, `MaxCcuReached`,
    `AuthenticationTicketExpired 32753`) and disconnects without retrying.

### 2.3 MasterServer and JoinGame #1

- With AuthOnce, the client connects to Master and Game with `TokenForInit` (= `AuthValues.Token`). It
  sends **no** auth op there. The server answers the init with an Authenticate response
  [confirmed: LoadBalancingClient.cs `TokenForInit`, `OnStatusChanged` "auth AuthOnce, no explicit authentication is needed on Master Server and Game Server"].
- On the wire, the init is the HTTP-like form from photon-transport.md §6.1:
  `POST /?init=&app=<AppId>&clientversion=5.1.17.0&protocol=GpBinaryV18&sid=31& HTTP/1.1\r\nHost: <host:port>\r\nContent-Length: 5679\r\n\r\n<body>`,
  split into 6 fragments (command type 8) [confirmed: Romantic S3-FIRST-CAPTURE.md §2.4(b)].
  - The body starts with `07 ac 2c`. That is the Protocol18 String type `0x07` plus varuint length 5676, followed
    by 5676 bytes of base64 text (decodes to 4257 high-entropy bytes). So the body is the AuthOnce token as a P18 string
    [confirmed bytes: same §; the decoding as P18 String is our arithmetic against photon-serialization.md §3.3].
  - The Photon client library reports `5.1.17.0`. `sid=31` is ClientSdkIdShifted, and 31 = 15<<1 | 1, so
    the low bit is set, not 0 as in photon-transport.md §6.1 [uncertain: meaning of bit 0, perhaps a "release SDK" flag].
  - Photon Server 5 notes: "GameServer and MasterServer send token as string or as byte[] depending on client",
    "PeerBase sets up encryption using encryption data from InitRequest" [confirmed:
    https://doc.photonengine.com/server/v5/version-history/photon-5-0-release].
- JoinGame #1 on Master: `{255: location, 215: 1 (CreateIfNotExists)}` and nothing else
  [confirmed: Harmonyasha Operations.md]. This is exactly what `OpJoinRoom` emits when `OnGameServer == false`.
  Properties and room options are added only on the GameServer
  [confirmed: https://github.com/rucesocial/Photon-Ready-System-Create-Join/blob/HEAD/Assets/Photon/PhotonRealtime/Code/LoadbalancingPeer.cs `OpJoinRoom`].
  So "JoinGame #1" is the Master-server matchmaking call, and its response carries `230` (game server address).
  This resolves the open question in vrchat-photon.md §2.1 [uncertain: strong inference; it matches the
  capture timing, where the Master session lasted 0.88 s with 12/13 frames before the Game connect,
  Romantic S3-FIRST-CAPTURE.md §2.1].

### 2.4 Instance join token (the JWE in room property 2)

- What the token is: a JWE compact string with protected header `{"alg":"dir","enc":"A256GCM"}`. The
  `eyJhbGciOiJkaXIiLCJlbmMiOiJBMjU2R0NNIn0` prefix decodes to that, and the value is opaque to the client.
  It is fresh on every join ("minted for that instance and that session") [confirmed:
  Harmonyasha Operations.md; header seen on other VRChat JWEs in https://github.com/Harmonyasha/VRChat-Event-Codes/blob/HEAD/OpRaise.md].
- Where it goes: op 226 #2, param 248 (room properties) key `(byte)2` [confirmed: Harmonyasha Operations.md;
  server-side extraction `parameters[248][(byte)2]` in https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/KumoPlugin.cs
  `ExtractJoinToken` [uncertain: fan-made server plugin]].
- When it is fetched: between JoinGame #1 and #2, "a couple of hundred milliseconds apart" [confirmed: Harmonyasha Operations.md].
- **Endpoint (RESOLVED 2026-12-04):** two calls, not one. `POST /api/1/travel/{location}/request` (empty JSON
  body) registers the travel, then `GET /api/1/travel/{location}/token` returns
  `{"token": "<JWE>", "canModerateInstance": bool, "version": 2}`. The JWE header is
  `{"alg":"dir","enc":"A256GCM"}` as described above, so this is the property-2 token. `/instances/{loc}/join`
  does **not** exist on live (404); the old path was emulator-only.
  - `POST .../request` requires `X-Platform: standalonewindows`, `X-Client-Version: <release>-<build>`
    (e.g. `2026.4.2-1936`) and `X-GameServer-Version: <build>`; without them it answers
    `400 Invalid platform`, then `403 Your client version is too old`. The build is compared against
    `/config.minSupportedClientBuildNumber.PC` (1936 today) and matches `Instance.gameServerVersion`.
    `GET .../token` without a preceding request answers `403 Must request travel first`.
  - Other travel sub-routes seen in the client: `/refresh`. [confirmed: captured from the retail client's
    memory as managed strings, then replayed by hand; both calls answer 200 and the token is accepted as a
    normal JWE]
- HIST/emulator shape for comparison: `GET /api/1/instances/{worldId}:{instanceId}/join` →
  `{"token": "<jwt/jwe>", "version": 1, "canModerateInstance": false}`.
  - HIST client imitation: `Get("instances/" + location + "/join")["token"]`, then
    `CustomRoomProperties = {(byte)3: 1, (byte)2: token}` [confirmed as 2022 bot behaviour:
    https://github.com/d4ne/XanotyPhoton/blob/HEAD/Modules/VRChat/VRBot/VRBot.cs `JoinRoom`].
  - The 2022–23 API emulator registers `GET /instances/:instanceId/join` and returns the three fields. Its comment
    says the official API always returns `canModerateInstance: false` [uncertain: emulator,
    https://github.com/CyberFlameGO/shoya-go/blob/HEAD/services/api/instance_routes.go].
  - Not in vrchatapi/specification at HEAD (instances.yaml has no `/join`). No spec issue or PR mentions it
    (searched "join token", "photon" on 2026-11-21) [confirmed: https://github.com/vrchatapi/specification/blob/HEAD/openapi/components/paths/instances.yaml].
    The 2026 memory request-line sample (§1.2) did not include it either [uncertain: the sample was partial].
  - RESOLVED: the 2026 path and method are confirmed (see the "RESOLVED 2026-12-04" block above and
    vrchat-api.md §4): `POST /travel/{location}/request` then `GET /travel/{location}/token`, with an optional
    `?shortName=` query on both [disasm 2026.4.1: @0x1906300, @0x18B0AB4]. `GET .../token` reads back
    `version`, `token` and `shortName`. The response key `version` and the room key `3` agree across eras: the HIST
    bot sent `3: 1` and the 2026 client sends `3: 2` [confirmed: Harmonyasha Operations.md]. That suggests key 3 =
    token/protocol version [uncertain].
- Server side (emulators): the Photon plugin validates the JWT against the room
  (`/photon/validateJoin?jwt=&roomId=[&onCreate=true]`). It rejects with "Invalid join token." if the token is invalid,
  "Game is full." at `actors >= capacity*2` (staff, world author and instance creator are exempt),
  "User is already in this room.", and a max-accounts-per-IP limit (default 5)
  [uncertain: https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/KumoPlugin.cs `OnJoin`].
  The `capacity*2` hard cap matches the HIST bot's `MaxPlayers = cap*2` [uncertain].

### 2.5 GameServer and JoinGame #2

- Connect the Game server with the init token. Wait for the Authenticate response. Then send `OpJoinRoom` with
  `OnGameServer = true`, `PlayerProperties = LocalPlayer.CustomProperties` (+ `255` nick if set)
  [confirmed: LoadBalancingClient.cs, GameServer branch of the Authenticate response].
- Parameters and values: vrchat-photon.md §2.3 / §4.1. Timing facts:
  - `avatarEyeHeight`/`avatarHipHeight` are absent on the first join of a session (6 player props) and present on
    every later join (8), because the avatar must have loaded once [confirmed: Harmonyasha Operations.md].
  - `inVRMode` is set here, before any event 42 [confirmed: same].
  - `191 = 35`, i.e. the room flags. A fan-made server forces `RoomFlags = 35` on create and rejects
    `SuppressRoomEvents`/`SuppressPlayerInfo` rooms [uncertain: Kumo `OnCreateGame`].
- The server strips or overrides client-set player properties. It forces `inVRMode`, `showSocialRank`,
  `isInvisible=false` and `canModerateInstance`, and rejects a non-matching `user.displayName`, `modTag` or `isInvisible`
  from non-privileged users ("Can't set …") [uncertain: Kumo PropertyService.cs]. Clients see server-filled
  `user`/`avatarDict` records (vrchat-photon.md §4.2).
- Log lines around a join, in order: `Destination set: <location>`, `Joining <location>`,
  `Joining or Creating Room: <world name>`, `Successfully joined room`, `Spent <s> entering world.`,
  `OnPlayerJoined <name> (<usr>)` …
  [confirmed: log lines in Modbot BehaviourEventParser.cs; Romantic S3-FIRST-CAPTURE.md §2.6;
  https://feedback.vrchat.com/bug-reports/p/instance-join-failures-regardless-of-instance-population (2021)].

### 2.6 First things sent and received after join

Best reconstruction (vrchat-photon.md §6.11 has the payload details):

1. Server → joiner: the JoinGame response, then event 255 Join for self.
2. Client raises `{244: 34}` with no payload, once, "right after the join completes". The server answers with event 34
   (rate-limit table). Nothing else requests it [confirmed: Harmonyasha Operations.md]. A fan server also pushes
   34 unasked on join, as `{0: table, 2: ratelimiterActive}` [uncertain: Kumo RateLimitService.cs].
3. Client raises 202 Instantiate (`VRCPlayer`). A fan server requires prefab `VRCPlayer`,
   `viewIds ⊆ {A·100000+1 … A·100000+4}` with main `= A·100000+1`. It allows only one instantiate per actor,
   adds it to the room cache, and strips keys 1/2 (pos/rot) [uncertain: https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/Services/InstantiationService.cs].
4. Client raises empty event 3 aimed at one actor already in the instance (`{244:3, 252:[actor]}`).
   Event 5 has the same shape [confirmed: Harmonyasha Operations.md].
5. Server → joiner: event 33 sub-type 20 (`RequestPlayerModerations`) listing the other users. The joiner replies with
   33/20 carrying `string[2][]` (blocked, muted), and the server answers 33/21 per pair. Every existing actor
   gets a 33/20 naming the new user [uncertain: Kumo ModerationService.cs `RequestExistingForActor`,
   `RequestNewActorFromOthers`; HIST client side in vrchat-photon.md §6.7].
6. Server → joiner: event 24 snapshot chunks, event 20 with the owner of every object as `[viewId, owner]` pairs [disasm 2026.4.1: @0x28C4364], maybe event 51 [confirmed: vrchat-photon.md §6.10, §6.0].
7. Steady state: event 60 PhysBones permissions, 8 interest, 12 movement, 13 avatar params, 1 voice, and 42 on
   user-state change [confirmed: event presence in VoxTrace PHOTON.md §5 sample; ordering uncertain].

### 2.7 Leaving and world change

- Op 254 Leave with **no parameters** (no `233 IsInactive`). The client "drops the connection, then starts a new
  226 pair" [confirmed: Harmonyasha Operations.md].
- In a 2026 capture, the log said `Destination set: wrld_…` at 20:26:47. The old Game session's last frame was at 20:26:48.518,
  the Master connect at 20:26:48.541 (23 ms later), and the Master session lasted 0.882 s. The new Game `Connect` came at
  20:26:49.427, which matches `Successfully joined room` at 20:26:49 [confirmed: Romantic S3-FIRST-CAPTURE.md §2.1, §2.6].
  So a world switch is Game → Master → Game, with no NameServer hop and no op 231.
- After Leave on a GameServer, LoadBalancingClient reconnects to the Master [confirmed: photon-serialization.md §6.2 step 6].
- A pre-join long-lived UDP flow to a non-Photon endpoint on port 27017 (`VS01` magic) persisted across world changes
  [confirmed: Romantic S3-FIRST-CAPTURE.md §2.7]. Its owner is unknown (likely a Steam service) [uncertain].

---

## 3. Send rates and periodic traffic

| Traffic | Rate / interval | Source |
|---|---|---|
| Photon transport ping (when idle) | every `TimePingInterval` = 1000 ms (lib default) | [confirmed: photon-transport.md §7] |
| Photon disconnect timeout | lib default 10000 ms. VRChat `/config.clientDisconnectTimeout` default 30000 and `clientSentCountAllowance` 15 (lib default 15 in 5.1.17, `PhotonPeer` ctor @0xA3E0804). The client **does** apply these to `PhotonPeer.DisconnectTimeout` (field +0x54) and `SentCountAllowance`/`MaxResends` (+0x4C); `clientQR`→`QuickResendAttempts` (+0x48, clamped 1..4) | values [confirmed: APIConfig.yaml]; mapping [disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4, setter @0xA3E01F0] |
| Outgoing bandwidth cap | ~18 KB/s total, including overhead ("in practice … 8–10 KB/s" for Udon). `/config.clientBPSCeiling` 18432 B/s, or the client's built-in 24576 when absent (clamped [2048, 65536]), `clientReservedPlayerBPS` 7168 (clamped [0, ceiling]) | [confirmed: events.md "Parameter size limits"; APIConfig.yaml]; clamps [disasm 2026.4.1: NetworkUpdateRates static ctor] |
| Udon network events (event 18) | default 5/s per event, configurable 1–100/s. Queued locally (never dropped by the sender). Events > 1024 B of params are split into 1 KB parts, each counting toward the limit. 16 KB max | [confirmed: creator-docs events.md "Rate Limiting"] |
| Udon continuous sync | ≤ ~200 B per serialization | [confirmed: creator-docs network-details.md] |
| Udon manual sync | ≤ 280,496 B per serialization, "rate limited as a factor of the data size" | [confirmed: same] |
| Serialization tick (`updateRateMs*`) | `/config` fields feed `VRC.Core.Networking.NetworkUpdateRates` (fields `Minimum`, `Maximum`, `Normal`, `Desktop`, `Mobile`, `VR`, `UdonManual`). iOS 2026.4.1 static defaults: `Minimum = 50`, `Maximum = 2000` ms, rate fields `{50, 200, 200, 200, 50}`. The client passes `1000 / UpdateRateMSMinimum` to `PhotonNetwork.SendRate`/`SerializationRate`, so the **default serialization rate is 20 Hz** | fields [confirmed: APIConfig.yaml]; defaults + mapping [disasm 2026.4.1: @0x214FC64, static ctor @0xB56A18C, SendRate @0x2FFC808/@0x2FFC92C]. See vrchat-api.md §3.7 |
| Event 13 avatar parameters | at most ~20 Hz: this view uses the fast interval `updateRateMsMinimum` = 50 ms | [confirmed: VoxTrace PHOTON.md §4; disasm 2026.4.1: @0x1689A90] |
| Event 12 movement/IK | at most every 200 ms on desktop and mobile (`updateRateMsDesktop`, `updateRateMsMobile`), every 50 ms in VR (`updateRateMsVR`), and every 100 ms on desktop with face tracking. These are built-in values; `/config` or event 34 can change them | [disasm 2026.4.1: @0x1689A90]; see [vrchat-movement.md](vrchat-movement-avatars.md). Desktop timing not compared with a capture [uncertain] |
| Voice (event 1) | one event every 62.5 ms while transmitting, about three 20 ms Opus frames at 48 kHz mono, on channel 1 (HIST: 2–3 frames per event) | [disasm 2026.4.1: interval @0x26069E8, raise @0x224C960]; see [voice audio](../content/voice-audio.md) |
| Event 35 (server → client) | ~1 Hz, no payload | [confirmed: vrchat-photon.md §6.8]; fan server timer 1000 ms [uncertain: Kumo RateLimitService.cs] |
| Event 42 user-state | on change only (replaces SetProperties) | [confirmed: vrchat-photon.md §6.9] |
| Pipeline WebSocket | receive-only. The **game client sends no application heartbeat** — it monitors server→client pings (`PingIntervalSeconds 15`, `MissedPingAllowance 3`, stale = `max(30, 3×observed)`, else 45 s) and reconnects on silence. The C# SDK sends a 30 s `heartbeat` frame; VRCX sends nothing | [confirmed: vrchat-api.md §5.1; disasm 2026.4.1: @0xECDDCBC, @0x2921B84] |
| `POST travel/{loc}/refresh` | every 30 s while in a world (replaces the HIST `PUT /visits`); backoff 1→32 s on failure | [disasm 2026.4.1: @0x1902B74] (see §2.4, vrchat-api.md §4) |

Idle 2025/26 session counts, for shape-checking a capture (received + sent):
`13 ×6946, 11 ×514, 35 ×496, 10 ×26, 24 ×12, 8 ×7, 60 ×7, 74 ×7, 6 ×5, 22 ×5, 253 ×3, 34 ×2, …`, with
`op 253 ×471, 226 ×3, 231 ×2, 254 ×1` [confirmed: VoxTrace PHOTON.md §5]. If event 35 is 1 Hz, the sample covers about 8 minutes [uncertain].

---

## 4. Reaction to server events

| Server event | Official behaviour | Source |
|---|---|---|
| 255 Join | Add the actor using the properties in the event. A remote player counts as "ready" once their 202 arrives | [confirmed: VRCX photon.js case 202, via vrchat-photon.md §6.11] |
| 254 Leave | Remove the actor. Param 203 carries the new `MasterClientId` when the master left. The new master is chosen server-side *before* `OnPlayerLeft` fires | [confirmed: vrchat-photon.md §6.12; https://github.com/vrchat-community/creator-docs/blob/HEAD/Docs/docs/worlds/udon/networking/ownership.md] |
| 253 PropertiesChanged | Merge the props (actor props when `253` target actor ≠ 0, otherwise room props; room key 248 = master) | [confirmed: photon-serialization.md §6.8; VRCX] |
| 42 user record | Merge the changed props for `Parameters[254]` | [confirmed: vrchat-photon.md §6.9] |
| 34 rate-limit table | Apply per-event cooldowns locally. Queue, do not drop | [confirmed: vrchat-photon.md §6.8; creator-docs events.md] |
| 33/21 block/mute state | Hide or mute self for that viewer | [confirmed: vrchat-photon.md §6.7] |
| 33/20 request mods | Reply with 33/20 `string[2][]` (blocked, muted short ids) | [uncertain: Kumo ModerationService.cs] |
| 33 Kick/Warn/MicOff | Server-authoritative. A kick reaches the target as event 2 (ExecutiveMessage, reason text), then the server removes the actor; a warn is 33/2 with heading+message; mic-off is a separate 33 | [uncertain: Kumo ModerationService.cs; HIST OptoCloud via vrchat-photon.md §6.7] |
| 2 ExecutiveMessage | Show the text. Expect a disconnect | [confirmed: vrchat-photon.md §6.0, §6.7] |
| 22 take ownership | Last writer wins, no ack. The owner's Udon `OnOwnershipRequest` may veto: event 21 asks, and only a yes is answered with event 22 (see [Udon runtime](../content/udon-runtime.md#8-ownership)) | [confirmed: vrchat-photon.md §6.12] |
| Owner leaves | "VRChat automatically assigns a new owner", the master by default | [confirmed: creator-docs ownership.md] |
| 223 AuthEvent | Replace the stored token (`221`) | [confirmed: LoadBalancingClient.cs `OnOperationResponse`/`OnEvent`] |
| Late join | Receive the latest synced variables (OnDeserialization). Missed events are *not* replayed | [confirmed: https://github.com/vrchat-community/creator-docs/blob/HEAD/Docs/docs/worlds/udon/networking/late-joiners.md] |

---

## 5. Datagram encryption mode 13 (GCM)

Framing basics are in photon-transport.md §9 / §9.3. This section fills that doc's "largest gap".

### 5.1 Key source

- `AuthenticateOnce` with `EncryptionMode = 13` → the NameServer response carries `192 EncryptionData =
  {0: (byte)mode, 1: byte[] secret1, 2: byte[] secret2}`. For GCM, LoadBalancingClient calls
  `InitDatagramEncryption(secret1, null, randomizedSequenceNumbers: true, chainingModeGCM: true)`.
  `secret2` (the HMAC key) is unused [confirmed: LoadBalancingClient.cs `SetupEncryption`; Enums in photon-transport.md §9].
  The value 13 replaced an earlier 12 "because … we have to do some changes that break compatibility"
  [confirmed: Photon Server docs, as quoted in search results for https://doc-api.photonengine.com/en/server/current/class_photon_1_1_socket_server_1_1_security_1_1_encryption_data.html].
- Cipher: **AES-256-GCM, 32-byte key**. A working public decryptor takes a 64-hex-char key and decrypts
  VRChat Photon v5 datagrams [confirmed: https://github.com/Leetfs/VoxTrace/blob/HEAD/voxtrace/crypto.py `load_key`, `decrypt_datagram`].
- The key is the same for every connection in a game session (NS → Master → Game, across world changes).
  It changes per game launch [confirmed: VoxTrace PHOTON.md §1 "密钥每次游戏启动生成，跨世界不变"; PROTOCOL.md §1].
  That fits secret1 being issued once by the NameServer AuthOnce and carried server-side inside the token
  that every init presents ("PeerBase sets up encryption using encryption data from InitRequest",
  "DecryptAuthToken to decrypt token in InitV3 request": Photon Server 5 notes, §2.3).
- Conflict: VoxTrace PROTOCOL.md says "the client randomly generates" the key per session. Photon's LoadBalancingClient
  takes it from `192` (`EncryptionData[1]`)
  [uncertain which is right for VRChat's Photon 5.1.17 build].
- Key derivation from secret1: none observed. The decryptor uses the 32 raw key bytes directly with AES-GCM [confirmed: crypto.py].
  Whether those bytes equal secret1 byte-for-byte has not been checked publicly [uncertain].

### 5.2 Datagram layout, nonce and AAD

```
off 0   u16 BE  peerId
off 2   u8      0x01                    (encrypted-datagram flag; plain = 0x00 CRC flag byte)
off 3   u32 BE  challenge
off 7   [12]    nonce                   (sent in clear)
off 19  [N]     ciphertext              (N = plaintext length)
end-16  [16]    GCM tag
overhead = 7 + 12 + 16 = 35 bytes; plaintext + 28 after the header
AAD  = bytes[0..7] || nonce            (the 7-byte header followed by the 12-byte nonce)
```
[confirmed: crypto.py, which calls `gcm.update(header + nonce)` before `decrypt_and_verify(ciphertext, tag)`;
PROTOCOL.md §1 "AAD：前 7 字节头 + nonce"; layout also in the Romantic capture, S3-FIRST-CAPTURE.md §2.3,
for 13,273 frames, ciphertext 17–7165 B]. Minimum datagram size in the decryptor: 40 bytes [confirmed: crypto.py].

Plaintext = `u8 commandCount | u32 sentTime | commands…`, the same as photon-transport.md §9.1 [confirmed:
VoxTrace PROTOCOL.md §2]. Command length/sequence fields are 4-byte BE [confirmed: same].

**Nonce construction (client → server):**
- 12 bytes from `BCryptGenRandom` once, when the encryptor is constructed. Then, for each datagram, the whole 12-byte
  buffer is incremented as a big-endian integer by 1 [confirmed as static analysis of `PhotonEncryptorPlugin.dll`
  (`egencrypt2`): https://github.com/dwgx/Romantic/blob/HEAD/research/S3-STATIC-PRESTEPS.md (L269 note); uses bcrypt AES with `ChainingModeGCM`].
- Observed: a constant 8-byte prefix (`41ab0a4be08db198` in one run) plus a 32-bit BE counter that went up by exactly +1
  across 5,012 client datagrams with no exception. It **did not reset** across three server connections (Game → Master
  → Game: `…cf164777` → `…cf164778` → `…cf16477c`). So there is one nonce counter per process, not per connection
  [confirmed: Romantic S3-FIRST-CAPTURE.md §2.5]. This is required for safety, because the key is shared across
  connections (§5.1).
- The server→client nonce is the server's own random prefix plus a counter with gaps (shared across clients)
  [confirmed: same §2.5]. Receivers must not assume contiguity. Use the nonce from the datagram.
- The server reads the nonce from the wire, so the initial prefix/counter split is not significant to it [uncertain].

### 5.3 When encryption turns on

- The client sends plain (`flag 0x00`) commands until the **first encrypted datagram arrives** from the server. After that it
  sends only encrypted datagrams and drops plain ones [confirmed: photon-transport.md §9; Photon changelog
  "How Datagram Encryption is enabled, when the first encrypted datagram arrives",
  https://github.com/Zhes-20/EnJoyTheVR/blob/HEAD/Assets/Photon/PhotonLibs/changes-library.txt].
- In the 2026 binary the state bit is set only on the receive path (`EnetPeer.ReceiveIncomingCommands`), never by the client
  on its own. `Disconnect` clears it [confirmed: Romantic S3-STATIC-PRESTEPS.md §1.3].
- Capture: the handshake (`Connect`, `VerifyConnect` with MTU 1200, feature flags `00 03` and window 32768 (bytes `00 03 80 00`, which the source prints as one number, 229376), ACKs, the fragmented init) was plain.
  The first server-encrypted datagram followed it, and the first client-encrypted datagram came 9.76 ms later
  [confirmed: Romantic S3-FIRST-CAPTURE.md §2.4(a), G14 row].
- Photon 5.1.17: "Connections with Datagram Encryption now skip over corrupted incoming datagrams" (no disconnect).
  5.1.15 fixed "DatagramEncryptedConnection bool could flip mid-datagram-assembly" [confirmed:
  https://doc.photonengine.com/realtime/v5/getting-started/release-notes]. So on a tag failure the datagram is
  dropped and the connection is kept.
- Fragment size shrinks when encryption is on (`fragmentLengthDatagramEncrypt`) [confirmed: Romantic S3-STATIC-PRESTEPS.md §1.2;
  changelog "Fragment length for Datagram Encryption gets recalculated when the encryption gets enabled"].
  The value is `mtu − 72` = 1128 at MTU 1200 [disasm 2026.4.1: @0xEEBDA90].
- Randomized initial sequence numbers: with PUN-style `InitDatagramEncryption(…, true, true)`, add `secret1[i % len]`
  to each channel's sequence counters [confirmed for Photon 4.x: photon-transport.md §9.3]. The Server 5 notes list
  "Encrypted Enet: support random initial sequence numbers" [confirmed: Server 5 release notes]. VRChat's
  5.1.17 build always applies it with `InitDatagramEncryption`, by addition [disasm 2026.4.1: @0xA3E1C7C, @0xA3CCA1C].

### 5.4 NameServer leg

The NameServer connection is WSS, so TLS protects op 231 and there is no DH handshake (§2.2).
The GCM datagram layer applies to Master/Game after AuthOnce. The NameServer leg was not in the
narrow capture [confirmed: Romantic S3-FIRST-CAPTURE.md §2.6, log at 20:22:08 before capture start].

---

## 6. Retry, backoff, reconnect

| Situation | Official behaviour | Source |
|---|---|---|
| API GET failure (SDK) | up to 5 attempts. Delay before the next = `((i+1) × 1 s)^2` → 1, 4, 9, 16, 25 s, only when `allowRetry`. Default request timeout 30 s | [confirmed: VRCApi.cs `Get<T>`, `DEFAULT_RETRY_*`] |
| API in the game client | RESOLVED (decomp): the game's `VRC.Core` API layer uses `MAX_RETRY_COUNT = 2` (so **2 attempts total**), `RETRY_DELAY_SECONDS = 0.25`, connect timeout 20 s, request timeout 60 s. 2xx/304 succeed; **4xx (including 429) are abandoned immediately, no retry**; only 5xx, timeouts, connection errors and unparseable 2xx are retried. The one retry waits `0.25 × 2^(…)+1 ≈ 1.0 s`, then abandons. Identical in-flight GETs are piggy-backed; successful responses cache for 3600 s. This differs from the creator-SDK `VRCApi.cs` policy in the row above (that is the Unity SDK, not the game) | [disasm 2026.4.1: VRC/Core/API.cs — SendRequestInternal @0xE9FF920, HandleResponse @0xEA93890/@0xEA95CB0, RetryRequest @0xEA92590] |
| Photon reliable resend | RTT-based, doubling `roundTripTimeout`. Disconnect after `SentCountAllowance` resends or `DisconnectTimeout` | [confirmed: photon-transport.md §7] |
| Photon client timeout | LBC sets `DisconnectCause.ClientTimeout` (StatusCode.TimeoutDisconnect); `ServerTimeout` on DisconnectByServerTimeout. No automatic reconnect inside LBC; the app decides | [confirmed: LoadBalancingClient.cs `OnStatusChanged`] |
| Auth failure (`32767`, `32755`, `32753` expired) | disconnect, no retry; surface it to the user | [confirmed: LoadBalancingClient.cs] |
| Room join failure | 2021 log: `OnJoinRoomFailed` → `Resetting game flow because "Failed to join room: ": [SkipLogin, TryAlternateInstance]`, i.e. reset the flow without re-login and try another instance | [confirmed: https://feedback.vrchat.com/bug-reports/p/instance-join-failures-regardless-of-instance-population (2021 log)]; current behaviour [uncertain] |
| Reconnect primitives | Photon `ReconnectToMaster()` (needs a token) and `ReconnectAndRejoin()` (needs a previous game server and room and a token). Whether VRChat uses rejoin is unknown. Its rooms use `PlayerTtl` 0 (no inactive actors), so rejoin is unlikely | API [confirmed: LoadBalancingClient.cs]; VRChat use [uncertain] |
| Token refresh | event 223 / any `221` replaces the token. An expired token (`32753`) needs a new NameServer AuthOnce | [confirmed: LoadBalancingClient.cs] |
| Pipeline WebSocket | VRCX reconnects 5 s after close. The `/config` websocket values are in **seconds** (RESOLVED). Game client: initial-connect timeout 10 s, backoff `min(prevDelay + attempt×1000, 100000)` ms; on reconnect wait random `0..max(1000, websocketReconnectMaxDelay×1000)` ms (default 2 s); `websocketQuickReconnectTime` (default 5 s) is a window in which friends data is not refetched; `websocketMaxFriendsRefreshDelay` default 300 s | [confirmed: vrchat-api.md §5.1; disasm 2026.4.1: @0x29523FC, @0x1DAB9AC] |

---

## 7. Behaviour checklist

| # | Behaviour | Expected | Source |
|---|---|---|---|
| F1 | API default headers | `User-Agent` (default `VRC.Core.BestHTTP`), `X-Platform` (default `standalonewindows`), `X-Unity-Version`, `Accept: application/json` as sent by the official client; `X-MacAddress` carries the hwid (`API.DeviceID`) | §1.1, VRCApi.cs |
| F2 | Cookie scoping | `auth`/`twoFactorAuth` cookies only to host `api.vrchat.cloud` | VRCApi.cs `GetCookies` |
| F3 | API GET retry | Creator SDK: ≤5 attempts, delays 1/4/9/16/25 s. **Game client differs**: 2 attempts, one ~1 s retry, 4xx/429 not retried (§6) | VRCApi.cs; disasm 2026.4.1 |
| F4 | AuthenticateOnce once | exactly one op 231 per session (per region); none on world switch | Harmonyasha Operations.md |
| F5 | Op 231 params | `{193:13, 195:0, 210:region, 216:query, 217:0, 220:AppVersion, 224:AppId}`, sent over WSS, without DH | vrchat-photon.md §2.2; LBC |
| F6 | Ports | NameServer WSS 443, Master UDP 27001, Game UDP 27002 (address rewrite 5055/5056/5058) | §2.2 |
| F7 | Init with token | Master/Game init = `POST /?init=&app=…&clientversion=…&protocol=GpBinaryV18&sid=…&` + P18 String token body, fragmented if > MTU | §2.3 |
| F8 | No auth op on Master/Game | wait for the server's Authenticate response after init, then act | LBC |
| F9 | JoinGame #1 | on Master: exactly `{255: location, 215: 1}` | Harmonyasha; LBP `OpJoinRoom` |
| F10 | Join token | fetched after #1 and before #2; placed at `248[(byte)2]`; never reused across joins | §2.4 |
| F11 | JoinGame #2 | on Game: `{191:35, 215:1, 232:true, 241:true, 248:{253:true, 254:false, 250:[], 2:jwe, 3:i32, 4..7}, 249:{6 or 8 keys}, 250:true, 255:location}` | vrchat-photon.md §2.3 |
| F12 | Height props | `avatarEyeHeight`/`avatarHipHeight` omitted on the first join of a session, present after | Harmonyasha |
| F13 | Post-join request | exactly one raise `{244:34}` with no 245, right after join | Harmonyasha |
| F14 | Instantiate | one 202 per join, prefab `VRCPlayer`, view ids `A·100000+1..4`, main +1 | vrchat-photon.md §6.11; Kumo [uncertain] |
| F15 | Leave | op 254 with zero params, then Game → Master → Game reconnect, no NameServer hop | §2.7 |
| F16 | GCM cipher | AES-256-GCM, 32-byte key = `EncryptionData[1]` | §5.1 |
| F17 | GCM layout | `hdr(7) | nonce(12) | ct | tag(16)`, `hdr[2] = 0x01` | §5.2 |
| F18 | GCM AAD | AAD = `hdr(7) || nonce(12)`; a 1-bit flip in hdr fails tag verification | crypto.py |
| F19 | Nonce uniqueness | one 96-bit BE counter per session, +1 per datagram, **not reset** across Master/Game reconnects | Romantic §2.5 |
| F20 | Encryption latch | send plain until the first valid encrypted datagram arrives; then encrypted only; drop plain incoming | photon-transport.md §9 |
| F21 | Bad tag | drop the datagram, keep the connection | Realtime 5.1.17 notes |
| F22 | Rate-limit table | honour event 34 cooldowns by queuing outgoing events, never by dropping them | creator-docs events.md |
| F23 | Udon event limits | default 5/s, split > 1024 B, ≤ 16 KB total params | creator-docs events.md |
| F24 | Bandwidth | outgoing ≤ `clientBPSCeiling` (default 18432 B/s, clamped [2048, 65536]); `clientReservedPlayerBPS` clamped [0, ceiling] | APIConfig.yaml; events.md; disasm 2026.4.1 |
| F25 | Avatar params | event 13 at ≤ 20 Hz, only while changing [uncertain: the second part] | VoxTrace; disasm 2026.4.1 |
| F26 | Transport ping | Photon ping when idle every 1000 ms; `clientDisconnectTimeout` (default 30000 ms) **is** written to `PhotonPeer.DisconnectTimeout` (mapping confirmed) | §3; disasm 2026.4.1 |
| F27 | Master change | on 254 with param 203 (or room prop 248), update the master before raising player-left | creator-docs ownership.md |
| F28 | Token update | event 223 / any response `221` replaces the stored token | LBC |
| F29 | Auth errors | 32767/32755/32753 → disconnect, no retry | LBC |
| F30 | Join failure | on JoinGame failure, return to the "pick instance" state without re-login | 2021 log |

---

## 8. SPEC-GAPs left by this doc

1. ~~2026 path, method and query for the instance join token.~~ **RESOLVED**: `POST /travel/{location}/request` then
   `GET /travel/{location}/token` (optional `?shortName=`), not `/instances/{loc}/join`. See §2.4 and vrchat-api.md §4.
2. Whether `EncryptionData[1]` is used byte-for-byte as the AES-256 key (VoxTrace's "client generated" claim conflicts).
3. ~~Randomized initial sequence numbers and the encrypted fragment length.~~ **RESOLVED** (§5.3).
4. The 2026 game client's full `X-*` header set and startup call order. **Partly resolved**: `/visits` and `/joins`
   are **not** called by the 2026 build — the `/travel/{loc}/refresh` loop (every 30 s) replaces them (§1.2, §3).
5. ~~Event 12 send cadence.~~ **RESOLVED** (§3; voice too). The mapping of `updateRateMs*` and `clientDisconnectTimeout` onto
   engine settings is **RESOLVED** (§3: serialization/send rate `1000/UpdateRateMSMinimum` = 20 Hz default,
   `clientDisconnectTimeout` → `PhotonPeer.DisconnectTimeout`; see vrchat-api.md §3.7).
6. Meaning of init `sid` bit 0 (31 vs 30). Of the room keys only 5 and 7 are still unexplained: the client
   stores them and never uses them (see [vrchat-events.md](vrchat-photon.md)).

## Sources

- Client binary (primary for the `[disasm 2026.4.1]` facts): VRChat iOS **2026.4.1** (bundle `2026.4.10100`, arm64 IL2CPP). Method bodies read with a disassembler; type/offset/const facts from IL2CPP metadata. Used to resolve §1.2, §2.4, §3 (disconnect-timeout/bandwidth/update-rate/pipeline rows), §6 (game-client retry, pipeline reconnect) and the §7/§8 items marked RESOLVED. No traffic was sent; the game was not launched. A desktop build may differ.
- Harmonyasha/VRChat-Event-Codes: https://github.com/Harmonyasha/VRChat-Event-Codes (Operations.md, OpRaise.md, OnEvent.md, Both.md)
- dwgx/Romantic research notes (capture and static analysis; used only for protocol facts): https://github.com/dwgx/Romantic/blob/HEAD/research/S3-FIRST-CAPTURE.md, https://github.com/dwgx/Romantic/blob/HEAD/research/S3-STATIC-PRESTEPS.md, https://github.com/dwgx/Romantic/blob/HEAD/research/API-MAP.md, https://github.com/dwgx/Romantic/blob/HEAD/research/API-MAP-FULL.md, https://github.com/dwgx/Romantic/blob/HEAD/research/SLICE-NET.md
- Leetfs/VoxTrace (only crypto framing and counts used): https://github.com/Leetfs/VoxTrace/blob/HEAD/voxtrace/crypto.py, https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PROTOCOL.md, https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md
- Photon PUN2/Realtime 4.x source: https://github.com/rucesocial/Photon-Ready-System-Create-Join/blob/HEAD/Assets/Photon/PhotonRealtime/Code/LoadBalancingClient.cs, https://github.com/rucesocial/Photon-Ready-System-Create-Join/blob/HEAD/Assets/Photon/PhotonRealtime/Code/LoadbalancingPeer.cs
- Photon changelogs: https://github.com/Zhes-20/EnJoyTheVR/blob/HEAD/Assets/Photon/PhotonLibs/changes-library.txt, https://doc.photonengine.com/realtime/v5/getting-started/release-notes, https://doc.photonengine.com/server/v5/version-history/photon-5-0-release
- Photon ports: https://doc.photonengine.com/realtime/current/connection-and-authentication/tcp-and-udp-port-numbers
- VRChat SDK API client (mirror): https://github.com/Tree-Roots/VRChatPackages/blob/HEAD/Packages/com.vrchat.base/Editor/VRCSDK/Dependencies/VRChat/API/VRCApi.cs
- VRChat creator docs: https://github.com/vrchat-community/creator-docs/tree/main/Docs/docs/worlds/udon/networking (events.md, network-details.md, ownership.md, late-joiners.md)
- vrchatapi spec: https://github.com/vrchatapi/specification (instances.yaml, APIConfig.yaml)
- Historical bot (2022): https://github.com/d4ne/XanotyPhoton/blob/HEAD/Modules/VRChat/VRBot/VRBot.cs
- Emulators: https://github.com/CyberFlameGO/shoya-go (instance_routes.go, config/config.go), https://github.com/ehkogh/Kumo (KumoPlugin.cs, Services/*.cs)
- Log formats: https://github.com/Modbot/Modbot/blob/HEAD/src/Modbot.Companion/LogReading/BehaviourEventParser.cs, https://feedback.vrchat.com/bug-reports/p/instance-join-failures-regardless-of-instance-population
- RE class names: https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Networking.cs
