# Photon transport / connection / encryption — VRChat deep dive

**Scope.** How VRChat actually uses the Photon **transport** stack: the three-server
topology, the Realtime-5 `Photon.Client` command set and state machines, the Init
handshake, the eNet/UDP reliability layer, Diffie-Hellman payload encryption, the
`DatagramEncryptionGCM` whole-payload cipher VRChat runs on the game server, and the
WebSocket transport the NameServer/Master use.

This is the **application-facing companion** to `photon-transport.md`, which is the
exhaustive *byte-level* spec (datagram layout, CRC, command headers, fragmentation,
test vectors). Where a raw byte layout is needed, this doc points there instead of
restating it. Enum values and command types here are confirmed from the readable
`Photon.Client` library (`…/PhotonClient/Photon/Client/*.cs` in the de-obfuscated mobile
decompile) and cross-checked against openvrc's `crates/photon-transport` and
`crates/photon-proto`. Anything not grounded is marked `SPEC-GAP:`.

Related: [`photon-transport.md`](photon-transport.md) (byte-level),
[`photon-serialization.md`](photon-serialization.md) (GpBinary values),
[`photon-deep-events.md`](photon-deep-events.md) (events/ops payloads),
[`vrchat-join-sequence.md`](vrchat-join-sequence.md) (end-to-end join),
[`photon-codes-reference.md`](photon-codes-reference.md) (flat code tables).

---

## 1. Connection topology

VRChat talks to **three** Photon endpoints in sequence, and they do **not** all use the
same transport:

```
                 WSS :443                      WSS :443                    UDP :27001/:27002
  VRChat client ───────────▶ NameServer ──────────────▶ Master ─────────────────▶ GameServer
  (ns.photonengine.io)      op231 AuthOnce            op225/226 matchmake        op226 JoinGame #2
                            → region address          → game-server address      → in-world
   ConnectionProtocol=        WebSocketSecure(5)        WebSocketSecure(5)          Udp(0)
```

- **NameServer** — `wss://ns.photonengine.io` (and regional `ns-usw.photonengine.io`),
  port 443, `websocket-sharp/1.0`, query `?libversion=5.1.17.0&app=bf0942f7…&…`. The
  client authenticates here with **op231 AuthenticateOnce** (custom auth); the response
  carries the region Master address (param 230) and the session **secret/token**
  (param 221) plus **EncryptionData** (param 192). `[runtime-capture-2026-12-04.md]`
- **Master** — region load-balancer, also WSS :443. Matchmaking / `op226` #1 happens
  here; it returns the **game-server** address. The op231 secret (221) short-cuts auth
  so the client does not re-run the full custom-auth exchange.
- **GameServer** — `:27001`/`:27002`, **UDP** with the Photon eNet reliability layer and
  GpBinary payloads. op226 #2 (the real JoinGame) runs here; success puts the client
  in-world and starts the gameplay RaiseEvent traffic. `[runtime-capture-2026-12-04.md]`

Photon client **library version** reported on the wire is `5.1.17.0` (Realtime 5 /
`Photon.Client`), AppId `bf0942f7-9935-4192-b359-f092fa85bef1` (never rotated since
2020). openvrc mirrors the topology in `crates/vrc-net` (session drives NameServer →
Master → GameServer); the transport engine is protocol-agnostic in
`crates/photon-transport`.

**Why the split matters for encryption:** the WSS legs are already TLS-encrypted by the
socket, so Photon runs them in the clear at the GpBinary layer. The UDP game-server leg
is **not** TLS, so Photon applies its own `DatagramEncryptionGCM` there (§6), and VRChat
loads `PhotonEncryptorPlugin.dll` (`egencrypt2`/`egdecrypt2`) **only on that
connection** — it is absent on NameServer/Master. This is why a native hook on the
encryptor sees game-server traffic only, and op231 (NameServer) stays in managed memory.

## 2. Message framing — `EgMessageType`

Every Photon application message is `F3 <msgType> <body>` (`MAGIC = 0xF3`,
`crates/photon-proto/src/codec.rs`). The high bit of the type byte flags an encrypted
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
→ `01 08` (`crates/photon-proto/src/codec.rs:24`, `version_bytes`).

Two Init encodings exist (full byte layouts in
[`photon-transport.md`](photon-transport.md) §6):

- **Legacy/default Init** (~41 bytes) — used when the internal `UseInitV3` flag is false
  (the default). Carries protocol version, client-SDK id, AppId.
- **InitV3** — used only when `UseInitV3`. Its flags are `InitV3Flags` (`InitV3Flags.cs`):

  | flag | value | meaning |
  |------|------:|---------|
  | NoFlags | 0 | — |
  | EncryptionFlag | 1 | payload encryption requested |
  | IPv6Flag | 2 | client on IPv6 |
  | ReleaseSdkFlag | 4 | release (non-debug) SDK build |

On the **WSS** legs (NameServer/Master) the AppId/libversion also appear in the
WebSocket URL query (`?libversion=5.1.17.0&app=bf0942f7…`), so the Init there is mostly
a protocol handshake; on **UDP** the Init rides inside the first reliable command after
the eNet Connect/VerifyConnect handshake completes (§4, §5). The server replies with
`InitResponse (1)`.

## 4. eNet / UDP reliability layer

On the game-server UDP leg Photon runs a custom reliability protocol ("eNet-like"). A
UDP datagram is a 12-byte (or 16-byte, CRC-enabled) packet header followed by one or more
**commands**, each with a 12-byte common command header. Exact bit layouts, the CRC
algorithm, Connect/VerifyConnect 32-byte payloads, and fragmentation math are in
[`photon-transport.md`](photon-transport.md) §1–§3. openvrc implements all of it in
`crates/photon-transport` (`datagram.rs`, `command.rs`, `engine.rs`); the shared
constants:

```
CONTROL_CHANNEL      = 0xFF   COMMAND_HEADER_SIZE   = 12   ACK_SIZE = 20
MAX_COMMAND_HEADER   = 36     FRAGMENT_HEADER_SIZE  = 20   CLIENT_RESERVED_BYTE = 4
FLAG_RELIABLE = 0x01   FLAG_UNSEQUENCED = 0x02
```
(`crates/photon-transport/src/command.rs:6`)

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
| 13 | CT_EG_SEND_UNRELIABLE_PROCESSED | unreliable w/ processed-ack semantics |
| 14 | CT_EG_SEND_RELIABLE_UNSEQUENCED | reliable but unsequenced |
| 15 | CT_EG_SEND_FRAGMENT_UNSEQUENCED | fragment of a reliable-unsequenced message |
| 16 | CT_EG_ACK_UNSEQUENCED | ack for an unsequenced reliable command |
| 17 | CT_EG_ACK_2 | ACK2 (window-advancing ack, feature-flagged) |
| 18 | CT_EG_ACK_2_UNSEQUENCED | ACK2 for unsequenced |
| 19 | CT_EG_ACK_2_NULL | empty ACK2 |

Feature flags negotiated in the handshake: `Ack2FeatureFlag=1`,
`ReliableSendWindowFeatureFlag=2`, `FeatureFlagsLow=3`. Sizes: `HEADER_UDP_PACK_LENGTH=12`,
`CmdSizeMinimum=12`, `CmdSizeAck=20`. The `FV_*` family (`FV_UNRELIABLE=0`,
`FV_RELIABLE=1`, `FV_UNRELIABLE_UNSEQUENCED=2`, `FV_RELIBALE_UNSEQUENCED=3`) tags a
command's delivery class. These map to `Photon.Client.DeliveryMode` (§4.3) and openvrc's
`command::ct` and `Delivery`.

### 4.2 Channels, sequencing, delivery

Each application **channel** keeps independent reliable/unreliable sequence numbers
(`EnetChannel.cs`: `incomingReliableSequenceNumber`, `outgoingReliableSequenceNumber`,
`reliableSequencedNumbersHighestReceived`, ACK2 tracking sets, etc.). VRChat uses
**2 application channels** by default (`channel_count: 2`,
`crates/photon-transport/src/config.rs`), plus the control channel `0xFF`.

- **Reliable** commands are retransmitted until ACKed; delivery is ordered per channel.
- **Unreliable** commands are sequenced but dropped if late (used for high-rate movement /
  voice).
- **Unsequenced** commands (flag `0x02`) bypass ordering.
- **Fragments** (types 8/15) split a message larger than the MTU; reassembled by sequence
  number. Fragment math: [`photon-transport.md`](photon-transport.md) §3.

`DeliveryMode` (`DeliveryMode.cs`) as the app sees it: `Unreliable=0`, `Reliable=1`,
`UnreliableUnsequenced=2`, `ReliableUnsequenced=3`. A `SendOptions` struct
(`SendOptions.cs`) bundles `{DeliveryMode, bool Encrypt, byte Channel}` with the
convenience `Reliability` accessor; openvrc's equivalent is `Peer::send(channel, payload,
Delivery)` (`crates/photon-transport/src/peer.rs:135`).

### 4.3 Ping, server time, timeouts

- **CT_PING (5)** — keep-alive and RTT probe; openvrc default `ping_interval_ms: 1000`
  (`config.rs`).
- **CT_EG_SERVERTIME (12)** — the client syncs Photon server time (used to stamp gameplay
  events; see event timestamps in [`photon-deep-events.md`](photon-deep-events.md) and
  `vrchat-photon.md` §7). openvrc requests it (`fetch_server_time: true`).
- Reliability defaults (`config.rs`): `disconnect_timeout_ms: 10_000`,
  `initial_rtt_ms: 200`, `initial_rtt_variance_ms: 5`, `send_window_size: 50`,
  `service_interval: 50 ms`. CRC is off by default (`crc_enabled: false`); when on, the
  packet header grows to 16 bytes (§1.1 of the byte-level doc).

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

Photon has **two** encryption schemes; VRChat uses the second on the game server.

### 6.1 Payload encryption (per-message, Diffie-Hellman)

Negotiated "on demand" via an `ExchangeKeysForEncryption` (op 250, R4) handshake using
**Diffie-Hellman** over the **RFC 2409 First Oakley Group** 768-bit MODP prime with
Photon's non-standard **generator 22** (not 2). The AES key is `SHA-256(sharedSecret)`.
Confirmed in openvrc `crates/photon-transport/src/crypto/dh.rs` (`OAKLEY_768_PRIME`,
`OAKLEY_GENERATOR = 22`, `derive_shared_key` = SHA-256 of `serverPub^x mod p`) and the
lib's `Encryption/DiffieHellmanCryptoProvider.cs` + `OakleyGroups.cs`. Only the message
**body** after `F3 <type>` is encrypted; the high bit of the type byte marks it. Full
handshake + encrypted-message format: byte-level doc §8.

### 6.2 Datagram encryption — `DatagramEncryptionGCM` (mode 13), the one VRChat uses

Instead of per-message DH, Realtime 5 / PUN2 encrypt the **whole UDP payload** with AES
keys delivered **in-band** by the auth response. The relevant codes:

- `EncryptionMode` (param 193): `PayloadEncryption=0`, `DatagramEncryption=10` (R4),
  **`DatagramEncryptionGCM=13`** (R5, VRChat). (`photon-codes-reference.md` §9.)
- `EncryptionData` (param 192) is a sub-dictionary `{0: Mode, 1: Secret1, 2: Secret2}`
  returned in the **op231 AuthenticateOnce response**. `Secret1`/`Secret2` are the AES-GCM
  keys for the two directions. (This is the only client-visible crypto material from
  op231 — there is **no** AuthCookie in the response; see
  [`vrchat-join-sequence.md`](vrchat-join-sequence.md).)

GCM specifics (byte-level doc §9.3): AES-GCM with a per-packet nonce built from the
channel + sequence counters, a 16-byte tag, and **randomized sequence numbers** — PUN2
adds a per-channel random `r = secret1[i % len]` to the counters for mode 13
(`RandomizeMode::Add`), vs *setting* them for legacy mode 11 (`RandomizeMode::Set`).
openvrc models this as `RandomizedSequence { secret, mode }`
(`crates/photon-transport/src/config.rs:18`) and implements the cipher in
`crates/photon-transport/src/crypto/datagram.rs`.

### 6.3 `PhotonEncryptorPlugin.dll` (egencrypt2 / egdecrypt2)

VRChat's native payload encryptor ships as `PhotonEncryptorPlugin.dll` exporting
`egencrypt2`/`egdecrypt2`. It is **loaded only on the game-server/world connection** —
i.e. after op226 passes — so it is a reliable "is in-world" signal and it never touches
NameServer/Master traffic. `SPEC-GAP:` the exact relationship between this native
encryptor and the managed `DatagramEncryptionGCM` path (whether it replaces or wraps it)
is not fully reversed; captures of its plaintext (`.analysis/retail_*.jsonl` via
`egencrypt2`/`egdecrypt2` hooks) are game-server GpBinary, consistent with it being the
mode-13 datagram cipher.

## 7. WebSocket transport (NameServer / Master)

`ConnectionProtocol` (`ConnectionProtocol.cs` / param 195): `Udp=0`, `Tcp=1`,
`WebSocket=4`, `WebSocketSecure=5`. VRChat's NameServer and Master use
**WebSocketSecure (5)** on port 443. Because the WS frame already delimits messages, the
eNet reliability layer and CRC are **not** used there (`DoFraming = false` for WS); each
WS binary frame carries one `F3…` Photon message directly. Standard WS upgrade headers
seen on the wire: `Upgrade: websocket`, `Sec-WebSocket-Version: 13`, `Sec-WebSocket-Key`,
`Sec-WebSocket-Protocol`, with client id `websocket-sharp/1.0`. The TLS is the Mono/
BouncyCastle stack (not SChannel), which is why native SChannel hooks capture nothing on
these legs (`vrchat-eac.md`, pt7). Byte-level WS/TCP framing: byte-level doc §10.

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

## 9. How openvrc maps onto this

| layer | openvrc |
|-------|---------|
| F3 framing + GpBinary | `crates/photon-proto` (`codec.rs`, `protocol18.rs`) |
| eNet datagrams/commands | `crates/photon-transport/{datagram,command}.rs` |
| reliability engine + state machine | `crates/photon-transport/engine.rs`, `peer.rs` |
| DH payload cipher | `crates/photon-transport/crypto/dh.rs` |
| GCM datagram cipher | `crates/photon-transport/crypto/datagram.rs`, `cbc.rs` |
| peer defaults (ports, timeouts, channels) | `crates/photon-transport/config.rs` |
| NameServer→Master→GameServer orchestration | `crates/vrc-net` (session) |

## 10. Gaps

- `SPEC-GAP:` native `PhotonEncryptorPlugin` ↔ managed GCM relationship (§6.3).
- `SPEC-GAP:` whether VRChat ever sets `UseInitV3`/`EncryptionFlag` on any leg, or always
  relies on `DatagramEncryptionGCM` material from op231 (§3, §6.2). Current evidence:
  game-server uses mode 13 from the op231 EncryptionData; no ExchangeKeys (op250) seen.
- Send cadence is application-driven; the byte-level doc notes the exact service loop is
  not pinned (`photon-transport.md` §7 SPEC-GAP), mirrored by openvrc's
  `service_interval` default.
