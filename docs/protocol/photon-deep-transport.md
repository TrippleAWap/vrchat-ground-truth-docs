# Photon transport / connection / encryption — VRChat deep dive

**Scope.** How VRChat actually uses the Photon **transport** stack: the three-server
topology, the Realtime-5 `Photon.Client` command set and state machines, the Init
handshake, the eNet/UDP reliability layer, Diffie-Hellman payload encryption, the
`DatagramEncryptionGCM` whole-payload cipher VRChat runs on the Master and game server, and
the WebSocket transport the NameServer uses.

This is the **application-facing companion** to `photon-transport.md`, which is the
exhaustive *byte-level* spec (datagram layout, CRC, command headers, fragmentation,
test vectors). Where a raw byte layout is needed, this doc points there instead of
restating it. Enum values and command types here are confirmed from the readable
`Photon.Client` library (`…/PhotonClient/Photon/Client/*.cs` in the de-obfuscated mobile
decompile). Anything not grounded is marked `SPEC-GAP:`.

Related: [`photon-transport.md`](photon-transport.md) (byte-level),
[`photon-serialization.md`](photon-serialization.md) (GpBinary values),
[`photon-deep-events.md`](photon-deep-events.md) (events/ops payloads),
[`vrchat-join-sequence.md`](vrchat-join-sequence.md) (end-to-end join),
[`photon-codes-reference.md`](photon-codes-reference.md) (flat code tables).

---

## 1. Connection topology

VRChat talks to **three** Photon endpoints in sequence, and they do **not** all use the
same transport:

```mermaid
flowchart TB
    C["<b>VRChat client</b>"]
    NS["<b>NameServer</b><br/>ns.photonengine.io<br/>op231 AuthenticateOnce<br/>→ region Master address"]
    MS["<b>Master</b><br/>op225/226 matchmaking<br/>→ GameServer address"]
    GS["<b>GameServer</b><br/>op226 JoinGame #2<br/>→ in-world"]
    C -- "WSS :443<br/>WebSocketSecure(5)" --> NS
    C -- "UDP :27001<br/>Udp(0)" --> MS
    C -- "UDP :27002<br/>Udp(0)" --> GS
    NS -. "Master address, token,<br/>EncryptionData" .-> MS
    MS -. "game server address" .-> GS
```

- **NameServer** — `wss://ns.photonengine.io` (and regional `ns-usw.photonengine.io`),
  port 443, `websocket-sharp/1.0`, query `?libversion=5.1.17.0&app=bf0942f7…&…`. The
  client authenticates here with **op231 AuthenticateOnce** (custom auth); the response
  carries the region Master address (param 230) and the session **secret/token**
  (param 221) plus **EncryptionData** (param 192). `[runtime-capture-2026-12-04.md]`
- **Master** — region load-balancer, **UDP** `:27001`. Matchmaking / `op226` #1 happens
  here; it returns the **game-server** address. The token from op231 (221) travels in the
  Init message, so the client does not re-run the full custom-auth exchange.
- **GameServer** — **UDP** `:27002` with the Photon eNet reliability layer and
  GpBinary payloads. op226 #2 (the real JoinGame) runs here; success puts the client
  in-world and starts the gameplay RaiseEvent traffic. `[runtime-capture-2026-12-04.md]`

Photon client **library version** reported on the wire is `5.1.17.0` (Realtime 5 /
`Photon.Client`), AppId `bf0942f7-9935-4192-b359-f092fa85bef1` (never rotated since
2020).

**Which transport each leg uses.** VRChat sets the Realtime auth mode to 2, AuthOnceWss
`[disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4]`. In that mode the client forces
WebSocketSecure for the NameServer, then takes the transport of the Master and GameServer
connections from `AppSettings.Protocol` `[disasm 2026.4.1: Realtime connect @0x13234D0]`. That
field defaults to `Udp`, and captures show Master traffic on UDP 27001
([client-behavior.md](client-behavior.md) §2.2). Protocol fallback to WSS after a failed UDP
connect is switched off (`EnableProtocolFallback = false`). The remote config flag
`clientUseLegacyNetFormat` (default false) skips this setup; what the client does then depends
on the settings asset, which was not read `[uncertain]`. An earlier version of this page put the
Master on WSS; no capture shows that.

**Why the split matters for encryption:** the WSS leg is already TLS-encrypted by the
socket, so Photon runs it in the clear at the GpBinary layer. The UDP legs are **not** TLS, so
Photon applies its own `DatagramEncryptionGCM` there (§6), through `PhotonEncryptorPlugin`
(`egencrypt2`/`egdecrypt2`). op231 (NameServer) never passes through that plugin.

## 2. Message framing — `EgMessageType`

Every Photon application message is `F3 <msgType> <body>` (`MAGIC = 0xF3`). The high bit of the type byte flags an encrypted
body. `EgMessageType` (`EgMessageType.cs`):

| val | type | val | type |
|----:|------|----:|------|
| 0 | Init | 5 | DisconnectReason |
| 1 | InitResponse | 6 | InternalOperationRequest |
| 2 | Operation (OperationRequest) | 7 | InternalOperationResponse |
| 3 | OperationResponse | 8 | Message |
| 4 | Event | 9 | RawMessage |

Bodies: see [`photon-deep-events.md`](photon-deep-events.md) §2 for OperationRequest /
OperationResponse / EventData, and [`photon-serialization.md`](photon-serialization.md)
for the GpBinary value grammar. The transport layer below carries these `F3…` messages
as command **payloads**; on UDP they may be fragmented across several commands.

## 3. The Init handshake

The **first** reliable message on channel 0, sent right after the transport connects, is
the **Init** (`EgMessageType.Init = 0`). It declares the serialization protocol, client
library, and AppId so the server can route and negotiate. The serialization-protocol
version bytes are `01 06` (Protocol16) / `01 08` (Protocol18); VRChat uses **Protocol18**
→ `01 08`.

Two Init encodings exist (full byte layouts in
[`photon-transport.md`](photon-transport.md) §6):

- **Legacy/default Init** — used when the internal `UseInitV3` flag is false (the default, and
  nothing in the VRChat network setup changes it). Without a token it is 41 bytes with protocol
  version, client-SDK id and AppId. With a token, which is the case on the Master and GameServer
  connections, it is an HTTP-like `POST /?init=…` request followed by the serialized token
  `[disasm 2026.4.1: WriteInitRequest @0xA3D81B0]`.
- **InitV3** — used only when `UseInitV3`. Its flags are `InitV3Flags` (`InitV3Flags.cs`):

  | flag | value | meaning |
  |------|------:|---------|
  | NoFlags | 0 | — |
  | EncryptionFlag | 1 | payload encryption requested |
  | IPv6Flag | 2 | client on IPv6 |
  | ReleaseSdkFlag | 4 | release (non-debug) SDK build |

On the **WSS** leg (NameServer) the libversion and the first 8 characters of the AppId are in the
WebSocket URL query (`?libversion=5.1.17.0&…&app=bf0942f7`), and no Init message is sent; on **UDP** the Init rides inside the first reliable command after
the eNet Connect/VerifyConnect handshake completes (§4, §5). The server replies with
`InitResponse (1)`.

## 4. eNet / UDP reliability layer

On the game-server UDP leg Photon runs a custom reliability protocol ("eNet-like"). A
UDP datagram is a 12-byte (or 16-byte, CRC-enabled) packet header followed by one or more
**commands**, each with a 12-byte common command header. Exact bit layouts, the CRC
algorithm, Connect/VerifyConnect 32-byte payloads, and fragmentation math are in
[`photon-transport.md`](photon-transport.md) §1–§3. The shared constants:

```
CONTROL_CHANNEL      = 0xFF   COMMAND_HEADER_SIZE   = 12   ACK_SIZE = 20
MAX_COMMAND_HEADER   = 36     FRAGMENT_HEADER_SIZE  = 20   CLIENT_RESERVED_BYTE = 4
FLAG_RELIABLE = 0x01   FLAG_UNSEQUENCED = 0x02
```

### 4.1 Command types (`NCommand.CT_*`, `NCommand.cs`)

| code | name | purpose |
|----:|------|---------|
| 0 | CT_NONE | unused slot |
| 1 | CT_ACK | acknowledge a reliable command |
| 2 | CT_CONNECT | open the eNet connection (32-byte payload) |
| 3 | CT_VERIFYCONNECT | server accepts, assigns peer id (32-byte payload) |
| 4 | CT_DISCONNECT | tear down the connection |
| 5 | CT_PING | keep-alive / RTT probe |
| 6 | CT_SENDRELIABLE | reliable, sequenced application message (carries `F3…`) |
| 7 | CT_SENDUNRELIABLE | unreliable, sequenced message |
| 8 | CT_SENDFRAGMENT | one fragment of a reliable message > MTU |
| 11 | CT_SENDUNSEQUENCED | unreliable, unsequenced (flag `0x02`) |
| 12 | CT_EG_SERVERTIME | ExitGames server-time sync |
| 13 | CT_EG_SEND_UNRELIABLE_PROCESSED | constant only: the client neither sends nor handles it |
| 14 | CT_EG_SEND_RELIABLE_UNSEQUENCED | reliable but unsequenced |
| 15 | CT_EG_SEND_FRAGMENT_UNSEQUENCED | fragment of a reliable-unsequenced message |
| 16 | CT_EG_ACK_UNSEQUENCED | ack for an unsequenced reliable command |
| 17 | CT_EG_ACK_2 | Ack2: acknowledges a whole channel (highest complete number + bitmap) |
| 18 | CT_EG_ACK_2_UNSEQUENCED | Ack2 for unsequenced reliable commands |
| 19 | CT_EG_ACK_2_NULL | constant only: the client neither sends nor handles it |

Layout and rules of Ack2: byte-level doc §13.3. Feature flags negotiated in the handshake:
`Ack2FeatureFlag=1`, `ReliableSendWindowFeatureFlag=2`, `FeatureFlagsLow=3`. The client offers 3
in Connect and the server answers with its own flags in VerifyConnect. VRChat's server was
seen answering 3 (byte-level doc §13.4), so both sides use Ack2. Sizes: `HEADER_UDP_PACK_LENGTH=12`,
`CmdSizeMinimum=12`, `CmdSizeAck=20`. The `FV_*` family (`FV_UNRELIABLE=0`,
`FV_RELIABLE=1`, `FV_UNRELIABLE_UNSEQUENCED=2`, `FV_RELIBALE_UNSEQUENCED=3`) tags a
command's delivery class. These map to `Photon.Client.DeliveryMode` (§4.2).

### 4.2 Channels, sequencing, delivery

Each application **channel** keeps independent reliable/unreliable sequence numbers
(`EnetChannel.cs`: `incomingReliableSequenceNumber`, `outgoingReliableSequenceNumber`,
`reliableSequencedNumbersHighestReceived`, ACK2 tracking sets, etc.). VRChat uses
the Photon default of **2 application channels** (`ChannelCount = 2`)
`[disasm 2026.4.1: PhotonPeer constructor @0xA3E0804]`, plus the control channel `0xFF`.

- **Reliable** commands are retransmitted until ACKed; delivery is ordered per channel.
- **Unreliable** commands are sequenced but dropped if late (used for high-rate movement /
  voice).
- **Unsequenced** commands (flag `0x02`) bypass ordering.
- **Fragments** (types 8/15) split a message larger than the MTU; reassembled by sequence
  number. Fragment math: [`photon-transport.md`](photon-transport.md) §3.

`DeliveryMode` (`DeliveryMode.cs`) as the app sees it: `Unreliable=0`, `Reliable=1`,
`UnreliableUnsequenced=2`, `ReliableUnsequenced=3`. A `SendOptions` struct
(`SendOptions.cs`) bundles `{DeliveryMode, bool Encrypt, byte Channel}` with the
convenience `Reliability` accessor.

### 4.3 Ping, server time, timeouts

- **CT_PING (5)** — keep-alive and RTT probe; ping interval 1000 ms, and only when no reliable command is waiting for an ack.
- **CT_EG_SERVERTIME (12)** — the client syncs Photon server time (used to stamp gameplay
  events; see event timestamps in [`photon-deep-events.md`](photon-deep-events.md) and
  `vrchat-photon.md` §7).
- Reliability defaults: disconnect timeout 10 000 ms, initial RTT 200 ms, initial RTT variance
  5 ms, send window 50, at most 15 resends, 2 quick resends
  `[disasm 2026.4.1: PhotonPeer constructor @0xA3E0804, PeerBase reset @0xA3CE2CC]`. VRChat can
  override the timeout, the resend count and the quick resends by remote config (byte-level doc
  §13.7). CRC is off by default; when on, the packet header grows to 16 bytes (§1.1 of the
  byte-level doc).

## 5. Connection and peer state machines

Two enums track state. **Transport/connection** level `ConnectionStateValue.cs`:

| state | value | state | value |
|-------|------:|-------|------:|
| Disconnected | 0 | Disconnecting | 4 |
| Connecting | 1 | AcknowledgingDisconnect | 5 |
| Connected | 3 | Zombie | 6 |
| | | ConnectingHandleVerifyConnect | 7 |

**Application/peer** level `PeerStateValue.cs`: `Disconnected=0`, `Connecting=1`,
`Connected=3`, `Disconnecting=4`, `InitializingApplication=10`. The low-level socket adds
`PhotonSocketState` (`Disconnected/Connecting/Connected/Disconnecting`).

UDP connection sequence: socket open → **CT_CONNECT (2)** →
`ConnectingHandleVerifyConnect (7)` → server **CT_VERIFYCONNECT (3)** (assigns peer id)
→ `Connected (3)` → Init/InitResponse → `InitializingApplication (10)` while op231/op226
run → fully connected. Byte layouts of Connect/VerifyConnect: byte-level doc §2.1/§2.2.

## 6. Encryption

Photon has **two** encryption schemes; VRChat uses the second, on the UDP connections.

### 6.1 Payload encryption (per-message, Diffie-Hellman)

Negotiated "on demand" via `ExchangeKeysForEncryption`, an InternalOperationRequest (message
type 6) with operation code **0** `[disasm 2026.4.1: ExchangeKeysForEncryption @0xA3DCC3C]`, using
**Diffie-Hellman** over the **RFC 2409 First Oakley Group** 768-bit MODP prime with
Photon's non-standard **generator 22** (not 2). The AES key is `SHA-256(sharedSecret)`.
Confirmed in the lib's `Encryption/DiffieHellmanCryptoProvider.cs` + `OakleyGroups.cs`
(768-bit Oakley prime, generator 22, shared key = SHA-256 of `serverPub^x mod p`). Only the message
**body** after `F3 <type>` is encrypted; the high bit of the type byte marks it. Full
handshake + encrypted-message format: byte-level doc §8.

**VRChat does not use it in the default setup.** After a UDP connect the Realtime client starts
the key exchange only if the server is the NameServer or the auth mode is 0. VRChat's NameServer
leg is WSS and its auth mode is 2, so no ExchangeKeys is sent on any leg
`[disasm 2026.4.1: RealtimeClient.OnStatusChanged @0x1323B08]`.

### 6.2 Datagram encryption — `DatagramEncryptionGCM` (mode 13), the one VRChat uses

Instead of per-message DH, Realtime 5 / PUN2 encrypt the **whole UDP payload** with AES
keys delivered **in-band** by the auth response. The relevant codes:

- `EncryptionMode` (param 193): `PayloadEncryption=0`, `DatagramEncryption=10` (R4),
  **`DatagramEncryptionGCM=13`** (R5, VRChat). (`photon-codes-reference.md` §9.)
- `EncryptionData` (param 192) is a sub-dictionary `{0: Mode, 1: Secret1, 2: Secret2}`
  returned in the **op231 AuthenticateOnce response**. The client passes them on as
  "encryption secret" and "HMAC secret" (`InitDatagramEncryption`); `Secret2` matters only for
  the older CBC + HMAC scheme. (This is the only client-visible crypto material from
  op231 — there is **no** AuthCookie in the response; see
  [`vrchat-join-sequence.md`](vrchat-join-sequence.md).)

GCM specifics (byte-level doc §9.3 and §13.6): a 12-byte IV and a 16-byte tag per datagram,
and **randomized sequence numbers**: the client adds `r = secret1[i % len]` to the counters of
channel index `i`. This is always on with mode 13. The Realtime client accepts only modes 0
and 13 `[disasm 2026.4.1: @0x1323914]`.

### 6.3 `PhotonEncryptorPlugin` (egencrypt2 / egdecrypt2)

This native plugin **is** the mode-13 datagram cipher. The managed side is only an
`IPhotonEncryptor` class that forwards each call to it: `egconstructEncryptor2`, `egencrypt2`,
`egdecrypt2`, `egcalculateEncryptedSize`, `eggetFragmentLength` and `egdestructEncryptor2`.
VRChat's network setup installs that class as the peer's encryptor type together with encryption
mode 13 `[disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4; wrapper methods @0x1337188 to @0x1337578]`.
On desktop it ships as `PhotonEncryptorPlugin.dll`; on iOS it is linked into the game binary.

It never touches NameServer traffic. A desktop observation puts the first load of the DLL at
the world connection. By the code above it is also needed for a Master connection over UDP, so
do not use the loaded DLL alone as an "is in-world" signal `[uncertain]`.

## 7. WebSocket transport (NameServer)

`ConnectionProtocol` (`ConnectionProtocol.cs` / param 195): `Udp=0`, `Tcp=1`,
`WebSocket=4`, `WebSocketSecure=5`. VRChat's NameServer connection uses
**WebSocketSecure (5)** on port 443. Because the WS frame already delimits messages, the
eNet reliability layer and CRC are **not** used there (`DoFraming = false` for WS); each
WS binary frame carries one `F3…` Photon message directly. Standard WS upgrade headers
seen on the wire: `Upgrade: websocket`, `Sec-WebSocket-Version: 13`, `Sec-WebSocket-Key`,
`Sec-WebSocket-Protocol`, with client id `websocket-sharp/1.0`. The TLS is the Mono/
BouncyCastle stack (not SChannel), which is why native SChannel hooks capture nothing on
this leg (`vrchat-eac.md`). Byte-level WS/TCP framing: byte-level doc §10.

## 8. Disconnect handling + StatusCode

A server-initiated teardown arrives as `EgMessageType.DisconnectReason (5)`, parsed into
`DisconnectMessage { short Code, string DebugMessage, ParameterDictionary Parameters }`
(`DisconnectMessage.cs`). The client surfaces transport status as `StatusCode`
(`StatusCode.cs`):

| code | meaning | code | meaning |
|----:|---------|----:|---------|
| 1024 | Connect | 1041 | DisconnectByServerTimeout |
| 1025 | Disconnect | 1042 | DisconnectByServerUserLimit |
| 1026 | Exception | 1043 | DisconnectByServerLogic |
| 1023 | ExceptionOnConnect | 1044 | DisconnectByServerReasonUnknown |
| 1022 | SecurityExceptionOnConnect | 1048 | EncryptionEstablished |
| 1050 | ServerAddressInvalid | 1049 | EncryptionFailedToEstablish |
| 1051 | DnsExceptionOnConnect | 1030 | SendError |
| 1039 | ExceptionOnReceive | 1040 | TimeoutDisconnect |

`EncryptionEstablished (1048)` / `EncryptionFailedToEstablish (1049)` bracket the key
exchange; the `DisconnectByServer*` family distinguishes user-limit vs logic vs timeout
teardowns.

## 9. Gaps

- `SPEC-GAP:` the transport in the shipped `AppSettings` asset. The code default is UDP and
  captures agree, but the asset value itself was not read. It would also show what a client with
  `clientUseLegacyNetFormat` set does.
- `SPEC-GAP:` whether desktop differs. The code facts above are from the iOS build; the DLL
  load time on desktop (§6.3) was not re-observed.
- Send cadence is driven by the game: with `clientNetDispatchThread` on, a separate thread
  services the peer. Its interval was not read.
