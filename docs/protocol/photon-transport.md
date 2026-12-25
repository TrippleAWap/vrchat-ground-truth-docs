# Photon UDP transport ("eNet") — byte-level spec

Status: research notes. Covers the reliable-UDP layer used by the Photon .NET client
(`Photon3Unity3D.dll`: `EnetPeer`, `EnetChannel`, `NCommand`, `PeerBase`, `TPeer`), the 2-byte
message header inside command payloads, the Init message, and both encryption layers.
Serialization of operation/event bodies (GpBinaryV16 / V18) is **out of scope**; see
`photon-serialization.md`.

All sources are public. No traffic was sent to any VRChat or Photon server.

## Conventions

- Every multi-byte integer is **big-endian (network order)**, signed two's complement unless noted.
  `Protocol.Serialize(int/short)` writes big-endian. [confirmed: L/NCommand.cs, M/NCommand.cs]
- Source shorthands used in tags (full URLs are in **Sources**):
  - `L/<file>` = legacy decompile of Photon3Unity3D, client version 4.1.1.6:
    `https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/<file>`
    (crypto files live in sibling folders, see Sources)
  - `M/<file>` = modern decompile of Photon3Unity3D, client version 4.1.8.14:
    `https://github.com/TheMrEvil/ScrollTemplate/blob/master/game/Photon3Unity3D/ExitGames/Client/Photon/<file>`
  - `AD/<file>` = AutoDruid/photon-parser (Go, Albion Online parser, has real captured vectors):
    `https://github.com/AutoDruid/photon-parser/blob/main/<file>`
- `[confirmed: X]` means read directly in source X. `[uncertain]` means inferred, conflicting, or
  from a single non-authoritative source. `TODO` marks a gap.
- "Client" means the Photon client library; "server" means a Photon server. Where L and M
  differ, both are given.
- VRChat 2026.4.1 ships Photon client **5.1.17.0** with Realtime 5, not PUN2
  `[disasm 2026.4.1: Version static constructor @0xA4024E0]`. Where 5.1.17.0 was checked and
  differs from M, section 13 has the difference and wins. The checked build is the iOS one; the
  desktop client can differ in build options but uses the same library version family [uncertain].
- `[disasm 2026.4.1: Class.Method @0xRVA]` means read in the machine code of that build.

---

## 1. Datagram layout

One UDP datagram = one packet header + `commandCount` commands, back to back. No padding between
commands; each command's own `length` field gives its size.

### 1.1 Plain packet header (12 or 16 bytes)

| Off | Size | Type | Field | Notes |
|----:|----:|------|-------|-------|
| 0 | 2 | i16 | `peerId` | Server-assigned. Client sends `-1` (`0xFFFF`) until VerifyConnect; M sends `-2` (`0xFFFE`) instead when `EnableServerTracing` is on. [confirmed: M/EnetPeer.cs `Reset`, `PeerIdForConnect = -1`, `PeerIdForConnectTrace = -2`] |
| 2 | 1 | u8 | `flags` | `0x00` = plain, no CRC. `0xCC` (204) = plain + CRC32 at offset 12. `0x01` = datagram-encrypted (different layout, section 9). [confirmed: L/EnetPeer.cs `SendData`, `ReceiveIncomingCommands`; M/EnetPeer.cs same] |
| 3 | 1 | u8 | `commandCount` | Number of commands following. Receiver warns if `> commandBufferSize (100)` or `<= 0` but still parses. [confirmed: M/EnetPeer.cs `ReceiveIncomingCommands`] |
| 4 | 4 | i32 | `sentTime` | Sender's clock, ms since its connection time base (`timeInt = TickCount - timeBase`). [confirmed: L/EnetPeer.cs `SendData`] |
| 8 | 4 | i32 | `challenge` | Random i32 chosen by client per connection (`ThreadSafeRandom.Next()`, so 0..2^31-1). Server echoes it in every datagram; client **drops** incoming datagrams whose challenge differs. [confirmed: M/EnetPeer.cs `Reset`, `ReceiveIncomingCommands`] |
| 12 | 4 | u32 | `crc` | Present only when `flags == 0xCC`. See 1.2. [confirmed: L/EnetPeer.cs `SendData`] |

Commands start at offset 12 (no CRC) or 16 (CRC). [confirmed: M/EnetPeer.cs `CalculateInitialOffset`]

Packets from the server observed with `peerId = 0x0000` in the header. [confirmed vector: AD/internal/session/session_test.go `payload1`; meaning uncertain]
The client reads the header `peerId` of incoming datagrams but never uses it (no check, no
assignment); the peer id is taken only from the VerifyConnect body. [confirmed: M/EnetPeer.cs
`ReceiveIncomingCommands`, local `num2` is unused]

Note: novelhawk's C dissector places the CRC *between* `flags` and `commandCount`; that is wrong
relative to the client code (CRC is at offset 12). 0blu's PhotonPackageParser reads the CRC from
offset 0, also wrong. Follow the client code. [confirmed: L/EnetPeer.cs; dissector at
https://github.com/novelhawk/PhotonDissector/blob/master/packet-photon.c]

### 1.2 CRC algorithm

- Reflected CRC-32, polynomial `0xEDB88320` (written as `3988292384u`), initial value `0xFFFFFFFF`,
  **no final XOR** (i.e. bitwise NOT of standard CRC-32/IEEE). [confirmed: L/SupportClass.cs
  `CalculateCrc`; M/SupportClass.cs uses a cached table with same poly/init and no final XOR]
- Computed over the **whole datagram** (`length` bytes, header included) with the 4 CRC bytes at
  offset 12 set to zero first; result written big-endian at offset 12 (as `(int)crc`).
  Receiver reads the i32 at 12, zeroes it, recomputes, compares. [confirmed: L/EnetPeer.cs
  `SendData`, `ReceiveIncomingCommands`]
- CRC is off by default (`PhotonPeer.CrcEnabled`), settable only while disconnected.
  [confirmed: L/PhotonPeer.cs; changelog "Optional per package CRC checksums"]

Check value: CRC of ASCII `"123456789"` with this algorithm = `0x340BC6D9`
(= `~0xCBF43926`). [computed locally from the algorithm above, not from a source vector]

### 1.3 Command header (12 bytes, common)

| Off | Size | Type | Field | Notes |
|----:|----:|------|-------|-------|
| 0 | 1 | u8 | `commandType` | Section 2. |
| 1 | 1 | u8 | `channelId` | 0..`ChannelCount-1` for app data; `0xFF` = control channel (Connect, Disconnect, Ping, ServerTime). [confirmed: M/EnetPeer.cs `ControlChannelNumber = 255`] |
| 2 | 1 | u8 | `commandFlags` | bit0 `0x01` = reliable, bit1 `0x02` = unsequenced. Values used: `0` unreliable, `1` reliable, `2` unreliable-unsequenced, `3` reliable-unsequenced. [confirmed: M/NCommand.cs `FV_*`, `IsFlaggedReliable`] |
| 3 | 1 | u8 | `reservedByte` | Client default **`4`** on every command it builds; on Disconnect it carries the reason (section 2.4). [confirmed: L/NCommand.cs `reservedByte = 4`, M/NCommand.cs `Reset`]. Server-sent commands observed with `0`. [confirmed vector: AD/internal/session/session_test.go] |
| 4 | 4 | i32 | `length` | Size of the **whole command** including this header and any extra header. [confirmed: L/NCommand.cs `Size`] |
| 8 | 4 | i32 | `reliableSequenceNumber` | Per channel; see section 4. |

Extra header fields directly follow at offset 12, depending on type:

| Type | Extra header | Total header size |
|------|--------------|------------------:|
| 7 SendUnreliable | i32 `unreliableSequenceNumber` | 16 |
| 11 SendUnsequenced | i32 `unsequencedGroupNumber` | 16 |
| 8 SendFragment, 15 SendFragmentUnsequenced | i32 `startSequenceNumber`, i32 `fragmentCount`, i32 `fragmentNumber`, i32 `totalLength`, i32 `fragmentOffset` | 32 |
| all others | none | 12 |

[confirmed: M/NCommand.cs `SerializeHeader`, `Initialize(EnetPeer, byte[], ref int)`]

Payload bytes = `length - headerSize`. For unknown command types the receiver skips
`length - 12` bytes. [confirmed: M/NCommand.cs]

---

## 2. Command types

| Code | Name (decompiled const) | Flags (client) | Channel | Body after 12-byte header | Total size |
|---:|---|---|---|---|---:|
| 0 | CT_NONE | – | – | – | – |
| 1 | CT_ACK | 0 | channel of acked cmd | i32 ackedReliableSeq, i32 ackedSentTime | 20 |
| 2 | CT_CONNECT | 1 | 0xFF | 32-byte connect params (2.1) | 44 |
| 3 | CT_VERIFYCONNECT | (server) | 0xFF | 32 bytes: i16 assigned peerId + 30 bytes params (2.2) | 44 |
| 4 | CT_DISCONNECT | 1 or 2 | 0xFF | none; reason in `reservedByte` | 12 |
| 5 | CT_PING | 1 | 0xFF | none | 12 |
| 6 | CT_SENDRELIABLE | 1 | app | message (section 5) | 12 + n |
| 7 | CT_SENDUNRELIABLE | 0 | app | i32 unreliableSeq + message | 16 + n |
| 8 | CT_SENDFRAGMENT | 1 | app | 20-byte fragment header + slice | 32 + n |
| 9 | (ENet "unsequenced" name in dissector only) | | | not in the client; ignored on receive (13.2) | |
| 10 | (dissector: "configure bandwidth limit") | | | not in the client; ignored on receive (13.2) | |
| 11 | CT_SENDUNSEQUENCED | 2 | app | i32 unsequencedGroup + message | 16 + n |
| 12 | CT_EG_SERVERTIME | 1 | 0xFF | none | 12 |
| 13 | CT_EG_SEND_UNRELIABLE_PROCESSED | – | – | constant only: never sent, ignored on receive (13.2) | – |
| 14 | CT_EG_SEND_RELIABLE_UNSEQUENCED | 3 | app | message | 12 + n |
| 15 | CT_EG_SEND_FRAGMENT_UNSEQUENCED | 3 | app | 20-byte fragment header + slice | 32 + n |
| 16 | CT_EG_ACK_UNSEQUENCED | 0 | channel of acked cmd | same as ACK | 20 |
| 17 | Ack2 sequenced (5.x) | gap block index | channel of acked cmds | 13.3 | 20 |
| 18 | Ack2 unsequenced (5.x) | gap block index | channel of acked cmds | 13.3 | 20 |
| 19 | Ack2Null (5.x) | – | – | constant only: never sent, ignored on receive | – |

[confirmed: M/NCommand.cs constants and `Initialize`; L/NCommand.cs for 0..8 and 12; codes
9/10 named only in https://github.com/novelhawk/PhotonDissector/blob/master/packet-photon.c
[uncertain] — novelhawk also calls 11 "Configure throttling", which conflicts with the client
code; trust the client code]

Note: Reld7's Lua dissector maps `0x11` (17) to "Ack". That is right for 5.x clients, where 17 and
18 are the Ack2 commands; M has no type 17. Type 16 (`0x10`) is AckUnsequenced in both.
[confirmed: M/NCommand.cs `CT_EG_ACK_UNSEQUENCED = 16`; decomp 2026.4.1: PhotonClient/Photon/Client/NCommand.cs]

### 2.1 Connect (type 2) payload — 32 bytes

Built by the client; byte positions are exactly as the decompiled code sets them, the rest are 0.
The layout matches ENet's connect fields (each u32 BE) minus ENet's peer/session/connectID
fields. Field names in the right column are ENet/AutoDruid names. This table is for L and M;
5.1.17.0 also fills bytes 5 and 12-13, see 13.4. [confirmed: L/NCommand.cs,
M/NCommand.cs `case 2`; names: AD/internal/types/command.go `Connect`]

| Off | Size | Value set by client | Meaning |
|---:|---:|---|---|
| 0 | 2 | `00 00` | (VerifyConnect: assigned peerId) |
| 2 | 2 | i16 `mtu` (default 1200 = `04 B0`) | MTU (low half of a u32 `00 00 04 B0` if read as u32 from off 0) |
| 4 | 4 | `00 00 80 00` = 32768 | window size |
| 8 | 4 | `00 00 00 <ChannelCount>` (default 2) | channel count (count of app channels; control channel 0xFF not counted) |
| 12 | 4 | `00 00 00 00` | incoming bandwidth |
| 16 | 4 | `00 00 00 00` | outgoing bandwidth |
| 20 | 4 | `00 00 13 88` = 5000 | packet throttle interval (ms) |
| 24 | 4 | `00 00 00 02` | packet throttle acceleration |
| 28 | 4 | `00 00 00 02` | packet throttle deceleration |

The Connect command itself is queued as reliable on channel 0xFF, so its `reliableSequenceNumber`
is 1 on a fresh connection. [confirmed: M/EnetPeer.cs `OnConnect` → `QueueOutgoingReliableCommand`]

### 2.2 VerifyConnect (type 3) payload — 32 bytes

Client M reads i16 `peerId` at payload offset 0 and skips the next 30 bytes; 5.1.17.0 reads two more fields (13.4). It adopts the peerId
only if its current peerId is -1 (or -2 in M). [confirmed: M/NCommand.cs `case 3`]

A real server VerifyConnect echoes the connect parameters with bytes 0-1 replaced by the
assigned peer id (see vector V1: peerId `0xD7A1`, mtu 1200, window 0x8000, channels 2,
throttle 5000/2/2). [confirmed vector: AD/internal/session/session_test.go]

On receiving VerifyConnect while `Connecting`, the client immediately (a) builds the Init
message (section 6) and enqueues it as **SendReliable on channel 0**, (b) applies randomized
sequence numbers if enabled (section 9.3), (c) sets state `Connected`. The session is
"application-initialized" only after the InitResponse (section 5.2). [confirmed: M/EnetPeer.cs
`ExecuteCommand case 3`]

### 2.3 Ack (type 1) and AckUnsequenced (type 16)

Modern client writes each ack as a fixed 20-byte record:
`[type=1|16][channelId of acked cmd][flags=0][reserved=4][i32 length=20][i32 reliableSeq=0][i32 ackedReliableSeq][i32 ackedSentTime]`.
Type 16 is used when the acked command was flagged unsequenced. [confirmed: M/NCommand.cs `CreateAck`]
The legacy client builds the ack through the normal constructor, so it also writes header
reliableSeq = 0 and reservedByte = 4. [confirmed: L/NCommand.cs `CreateAck`; `reliableSequenceNumber` defaults to 0]

- `ackedSentTime` = the `sentTime` from the **header of the datagram that carried the acked
  command** (the receiver stores `serverSentTime` from each incoming header and echoes it).
  [confirmed: M/EnetPeer.cs `QueueOutgoingAcknowledgement(ncommand, this.serverSentTime)`]
- Every incoming command with the reliable bit set is acked, including duplicates and
  commands that end up discarded. Acks are sent before any other command in the next
  outgoing datagram. [confirmed: M/EnetPeer.cs `ReceiveIncomingCommands`, `SendOutgoingCommands`]
- Ack commands are executed immediately on the receive thread; other commands are queued for
  dispatch. [confirmed: M/EnetPeer.cs]

### 2.4 Disconnect (type 4)

- Client sending: channel 0xFF. If state is `Connected`: flags 1 (reliable), reserved 4.
  Otherwise flags 2 (unsequenced) and reserved `2` if state is Zombie (timeout) else `4`.
  Client sends it then closes locally. [confirmed: M/NCommand.cs `case 4`, L/EnetPeer.cs `Disconnect`]
- Received from server: `reservedByte` = reason. `1` → DisconnectByServerLogic,
  `2` → DisconnectByServerTimeout, `3` → DisconnectByServerUserLimit, anything else →
  DisconnectByServerReasonUnknown. [confirmed: M/EnetPeer.cs `ExecuteCommand case 4`]
- Separately, a server can send a message of type 5 `DisconnectReason` (section 5) with a
  code/debug message/params before disconnecting. [confirmed: M/PeerBase.cs `case 5`]

### 2.5 Ping (type 5) and ServerTime (type 12)

- Ping: empty reliable command on channel 0xFF, queued when connected, `TimePingInterval > 0`
  (default 1000 ms), no reliable commands awaiting ack, and `now - timeLastAckReceive >
  TimePingInterval`, and it fits in the datagram. Its only purpose is to elicit an ack (keep-alive
  + RTT sample). [confirmed: M/EnetPeer.cs `SendOutgoingCommands`]
- ServerTime: empty reliable command on channel 0xFF, sent automatically once after InitResponse
  (`InitCallback` → `FetchServerTimestamp`). When its ack arrives: if `lastRTT <= roundTripTime`,
  `serverTimeOffset = serverSentTime + lastRTT/2 - now` (where `serverSentTime` is the header
  `sentTime` of the datagram carrying that ack); otherwise it re-requests. ServerTime acks do not
  update RTT. [confirmed: M/EnetPeer.cs `ExecuteCommand case 1`, M/PeerBase.cs `InitCallback`]
- A server only needs to ack Ping and ServerTime. [confirmed: OnlineFix enet.md (server emulator notes)]

---

## 3. Fragmentation (types 8 / 15)

Sender (client) side [confirmed: M/EnetPeer.cs `CreateAndEnqueueCommand`, `GetFragmentLength`]:

- Max unfragmented payload ("fragment length") = `mtu - 12 - 36` = **1152** for MTU 1200
  (12 = packet header, 36 = `CmdSizeMaxHeader`). With datagram encryption the encryptor provides
  its own value via `IPhotonEncryptor.CalculateFragmentLength()`: **1128** (`mtu - 72`) for GCM,
  used once the client itself sends encrypted (13.6). Legacy L
  formula with datagram encryption: `n = floor(mtu/16)*16; n -= 48 - (mtu - n); n -= 7;
  n -= 32 + 16; n -= 1` = **1096** for MTU 1200. [confirmed: L/EnetPeer.cs `GetFragmentLength`,
  `HMAC_SIZE = 32`, `IV_SIZE = 16`, `BLOCK_SIZE = 16`]
- If message length `> fragmentLength`: split into `fragmentCount = ceil(len / fragmentLength)`
  slices. Every fragment is a reliable command (type 8, or 15 when the original was type 11 or 14)
  and consumes its own reliable sequence number. Note: an *unreliable* message (type 7) that
  needs fragmenting is sent **reliably** as type 8. [confirmed: code only switches to 15 for 11/14]
- Fragment header fields:
  - `startSequenceNumber` = reliable seq the first fragment will get (= channel's
    `outgoingReliableSequenceNumber + 1`, or `outgoingReliableUnsequencedNumber + 1` for 15).
  - `fragmentCount` = total number of fragments (not "remaining"; novelhawk's label is wrong).
  - `fragmentNumber` = 0-based index.
  - `totalLength` = full message length.
  - `fragmentOffset` = byte offset of this slice in the full message.

Receiver side [confirmed: M/EnetPeer.cs `ExecuteCommand case 8/15`]:

- Reject fragment if `fragmentNumber > fragmentCount`, `fragmentOffset >= totalLength`, or
  `fragmentOffset + sliceLen > totalLength`.
- Store fragments by reliable seq; track `fragmentsRemaining` on the start fragment.
  When 0, copy each slice to `fragmentOffset` in a `totalLength` buffer; the assembled message is
  dispatched in reliable order at position `startSequenceNumber` (type 8) or via the unsequenced
  queue (type 15). Legacy L then advanced `incomingReliableSequenceNumber` to
  `start + count - 1`. [confirmed: L/EnetPeer.cs `DispatchIncomingCommands`]
- Fragments can arrive in any order. Sequenced and unsequenced fragments have separate
  sequence spaces. [confirmed: OnlineFix enet.md; consistent with M/EnetChannel.cs `TryGetFragment`]
- The Init message itself is fragmented if needed. [confirmed: changelog-library line "Photon-init request is now created by the factory method CreateAndEnqueueCommand"]

---

## 4. Sequencing, delivery, windows

Per channel (`EnetChannel`), including control channel 0xFF [confirmed: M/EnetPeer.cs, M/EnetChannel.cs]:

| Counter | Used by | Rule |
|---|---|---|
| `outgoingReliableSequenceNumber` | 6, 8, 2, 4, 5, 12 | pre-increment; first value **1** |
| `outgoingReliableUnsequencedNumber` | 14, 15 | separate counter, pre-increment from 0 |
| `outgoingUnreliableSequenceNumber` | 7 | pre-increment; header `reliableSequenceNumber` = channel's **current** outgoing reliable seq (not incremented) |
| `outgoingUnsequencedGroupNumber` | 11 | **per peer** (not per channel), pre-increment; header reliableSeq = 0 |

Incoming rules (client) [confirmed: M/EnetPeer.cs `QueueIncomingCommand`, `DispatchIncomingCommands`]:

- Reliable sequenced (flags 1): drop if `seq <= incomingReliableSequenceNumber` or already
  buffered; else buffer. Dispatch strictly in order: next dispatched is `incomingReliable + 1`.
- Reliable unsequenced (flags 3): `EnetChannel.QueueIncomingReliableUnsequenced`: drop if
  `seq <= completelyReceived` or `seq` is already in the `received` set. If `seq ==
  completelyReceived + 1` increment `completelyReceived`, else add `seq` to the set; then while
  `completelyReceived + 1` is in the set, increment and remove it. Type 15 goes to the
  unsequenced-fragment map, type 14 straight to the unsequenced dispatch queue (delivered on
  arrival, no ordering). `completelyReceived` starts at 0 and is **not** touched by
  `ApplyRandomizedSequenceNumbers`. [confirmed: M/EnetChannel.cs]
- Unreliable sequenced (flags 0): drop if header reliableSeq `< incomingReliableSequenceNumber`,
  or `unreliableSeq <= incomingUnreliableSequenceNumber`, or duplicate. It is held until the
  reliable stream has reached its reliableSeq; dispatched lowest unreliableSeq first. Optional
  `LimitOfUnreliableCommands` drops excess.
- Unreliable unsequenced (flags 2): 128-slot sliding window over `unsequencedGroupNumber`,
  stored as 4 × u32 bitset. `slot = group % 128`. If `group >= incomingGroup + 128`:
  `incomingGroup = group - slot`, clear bitset. Else if `group < incomingGroup` or bit set: drop.
  Set bit, enqueue. (Same algorithm as ENet's unsequenced window.)

Send window (M only) [confirmed: M/EnetPeer.cs `SendOutgoingCommands`, `UpdateSendWindow`,
`SerializeToBuffer`]: `SendWindowSize` default **50**. For reliable commands on app channels,
sending on that channel stops for this datagram when `reliableSeq >=
lowestUnacknowledgedSequenceNumber + SendWindowSize`. Control channel and unsequenced are
exempt. It also delays unreliable commands queued behind on the same channel.

Datagram assembly order (M): acks (20 bytes each) → resends of timed-out reliable commands →
Ping if due → for each channel (0..n-1 then 0xFF) outgoing reliable queue, then outgoing
unreliable queue. A command is added only if it fits within `mtu` (after encryption overhead).
If no command was written, nothing is sent. [confirmed: M/EnetPeer.cs]
If `PhotonPeer.SendInCreationOrder` is set, unreliable commands are put into the channel's
reliable outgoing queue so they keep creation order. [confirmed: M/EnetPeer.cs
`QueueOutgoingUnreliableCommand`]

---

## 5. Message header inside payloads (types 6/7/11/14 and reassembled fragments)

```
byte 0: magic   0xF3 (0xFD is accepted on receive and treated exactly the same)
byte 1: bit7 = payload encrypted (0x80); bits0-6 = EgMessageType
byte 2..: body (serialized by GpBinaryV16/V18), or ciphertext if bit7 set
```
[confirmed: M/PeerBase.cs `DeserializeMessageAndCallback`; L/EnetPeer.cs `udpHeader0xF3 = {243, 2}`]

`EgMessageType` [confirmed: M/EgMessageType.cs]:

| Value | Name | Direction / handling |
|---:|---|---|
| 0 | Init | client → server (section 6, legacy 41-byte form) |
| 1 | InitResponse | server → client; client does **not** parse the body, just marks initialized, sends ServerTime, raises `StatusCode.Connect` [confirmed: M/PeerBase.cs `case 1`] `[disasm 2026.4.1: OnInitResponse @0xA3DB8B4]`. The two-byte message `F3 01` is enough for a client; what real servers append is not known. |
| 2 | Operation (request) | client → server |
| 3 | OperationResponse | server → client |
| 4 | Event | server → client |
| 5 | DisconnectReason | server → client (M only; L enum skips 5) |
| 6 | InternalOperationRequest | client → server (ExchangeKeys op 0, Ping op 1 on WebSocket) |
| 7 | InternalOperationResponse | server → client; op 0 → DeriveSharedKey, op 1 → ping result |
| 8 | Message | server → client; body deserialized as one object with `SerializationProtocol.DeserializeMessage` [confirmed: M/PeerBase.cs `case 8`] |
| 9 | RawMessage | server → client; remaining bytes taken raw (`ToArrayFromPos`) [confirmed: M/PeerBase.cs `case 9`] |

For every type except 1 (InitResponse), if bit7 is set the receiver decrypts bytes `[2..end)`
with the payload `CryptoProvider`; InitResponse is never decrypted. [confirmed: M/PeerBase.cs
`DeserializeMessageAndCallback`]

Sending: client writes `F3 02`, serializes the operation, then overwrites byte 1 with the
message type if not Operation, then ORs `0x80` if encrypted. [confirmed: L/EnetPeer.cs
`SerializeOperationToMessage`; M/PeerBase.cs same] M nuance: the `0x80` bit is set when the body
was actually payload-encrypted **or** when `encrypt && PhotonPeer.EnableEncryptedFlag` (so on a
datagram-encrypted connection the bit can be set on a plaintext body). [confirmed: M/PeerBase.cs
`SerializeOperationToMessage`, `flag5 = flag || (encrypt && EnableEncryptedFlag)`]

Albion-oriented parsers label type 7 "OperationResponse" and 3 "otherOperationResponse"
(AutoDruid, bennesp, Reld7); in the client 3 is the normal response and 7 the internal one.
[confirmed: M/PeerBase.cs]

Payload encryption (bit7) is skipped when the whole datagram is already encrypted
(`encrypt && !datagramEncryptedConnection`). [confirmed: L/EnetPeer.cs]

---

## 6. Init message (first SendReliable on channel 0)

### 6.1 Legacy/default init — 41 bytes (used when `UseInitV3 == false`, the default; `UseInitV3` is an internal field defaulting to false) [confirmed: M/PeerBase.cs `WriteInitRequest`, M/PhotonPeer.cs]

| Off | Size | Value |
|---:|---:|---|
| 0 | 1 | `0xF3` |
| 1 | 1 | `0x00` (EgMessageType.Init) |
| 2 | 1 | protocol version major: `0x01` |
| 3 | 1 | protocol version minor: `0x06` (GpBinaryV16) or `0x08` (GpBinaryV18) [confirmed: L/Protocol16.cs `versionBytes {1,6}`; M/Protocol18.cs `{1,8}`] |
| 4 | 1 | `ClientSdkIdShifted` = `ClientSdkId << 1 | 0`; default ClientSdkId = 15 → `0x1E` [confirmed: M/PhotonPeer.cs]. In 5.1.17.0 the low bit is set, so 15 → `0x1F`; see 13.5. |
| 5 | 1 | `(v[0] << 4) | v[1]` of client lib version, with bit7 = IPv6 flag (set if server address resolved as IPv6, else cleared) |
| 6 | 1 | `v[2]` |
| 7 | 1 | `v[3]` |
| 8 | 1 | `0x00` |
| 9 | 32 | AppId, one byte per char (`(byte)char`), zero padded / truncated to 32. Empty AppId → `"LoadBalancing"` |

Client lib version `v`: L = `4.1.1.6`, M = `4.1.8.14` (`{4,1,8,14,0}`) → bytes 5..7 = `41 08 0E`.
VRChat 2026.4.1 = `5.1.17.0` → `51 11 00`.
[confirmed: L/Version.cs, M/Version.cs]

If a `PhotonToken` is set (non-InitV3), the init is instead an ASCII HTTP-like request:
`POST /?init&app=<AppId>&clientversion=<ver>&protocol=GpBinaryV16|GpBinaryV18&sid=<sdkIdShifted>[&IPv6] HTTP/1.1\r\nHost: <serverAddress>\r\nContent-Length: <n>\r\n\r\n`
followed by `n` bytes = the token serialized with the active protocol.
[confirmed: M/PeerBase.cs `WriteInitRequest`]. Query encoding (`GetHttpKeyValueString`): each
pair written as `key=value&` with no URL-escaping, in insertion order; `init` has a null value,
so the query is literally `init=&app=<AppId>&clientversion=<ver>&protocol=<GpBinaryV16|GpBinaryV18>&sid=<n>&`
(trailing `&`), and IPv6 appends `&IPv6` giving `...&&IPv6`. `sid` is the decimal of
`ClientSdkIdShifted`. `Content-Length` is the serialized token length. [confirmed: M/PeerBase.cs
`GetHttpKeyValueString`]

### 6.2 InitV3 (M, only when `UseInitV3`) [confirmed: M/PeerBase.cs `WriteInitV3`]

```
u8   0xF5
u16  InitV3Flags (BE): 0x0001 Encryption, 0x0002 IPv6, 0x0004 ReleaseSdk
u8   protocol: 16 or 18
u8[4] client version v[0..3]
u8   ClientSdkIdShifted
u8   0x00
u8   appIdLen (<=255), then appId UTF-8 (empty AppId -> "Master", unlike legacy "LoadBalancing")
u16  tokenLen (BE), then token bytes (0 if no byte[] token)
...  Dictionary<byte,object> serialized with type code (key 0 = CustomInitData if any)
```
"InitV3 with encryption is not implemented yet" (throws). [confirmed]
Note: this message starts with `0xF5`, not `0xF3`; how it is framed in the reliable command is
the same (payload of the first SendReliable). [uncertain: whether servers expect this inside
type 6 exactly like the legacy init — code path is the same `WriteInitRequest` call]

### 6.3 Connection sequence (UDP)

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server
    C->>S: [hdr peerId=FFFF] CONNECT<br/>ch FF · seq 1 · 32 B params
    S->>C: [hdr peerId=0?] ACK(seq 1) + VERIFYCONNECT<br/>ch FF · peerId=N · params
    C->>S: [hdr peerId=N] ACK(VerifyConnect seq)<br/>+ SENDRELIABLE (ch 0 · seq 1 · Init)
    S->>C: ACK + SENDRELIABLE (InitResponse F3 01 …)
    C->>S: ACK + SERVERTIME (ch FF)
    Note over C,S: application: optional ExchangeKeys<br/>(InternalOperationRequest op 0),<br/>then Authenticate (op 230) etc.
```
[confirmed: M/EnetPeer.cs, M/PeerBase.cs; vector V1 shows server ACK+VerifyConnect in one datagram]

---

## 7. Reliability: RTT, resend, timeouts

Defaults (M unless noted; 5.1.17.0 and VRChat values are in 13.7) [confirmed: M/PhotonPeer.cs, M/PeerBase.cs, L/PeerBase.cs]:

| Setting | Default |
|---|---|
| `MaximumTransferUnit` | 1200 |
| `ChannelCount` | 2 |
| `DisconnectTimeout` | 10000 ms |
| `SentCountAllowance` | 7 |
| `QuickResendAttempts` | 0 (max 4) |
| `InitialResendTimeMax` | 400 ms (M only) |
| `TimePingInterval` | 1000 ms |
| `SendWindowSize` | 50 (M only) |
| `commandBufferSize` / `warningSize` | 100 / 100 |
| initial `roundTripTime` / variance | M: 200 / 5; L: 300 / 0 |

RTT sample on ACK: `lastRTT = now - ackedSentTime`. M: if `< 0` or `> 10000`, use
`roundTripTime * 4`. For every acked command except ServerTime, the update below runs first;
then, if the acked command was Connect and `lastRTT >= 0`, RTT is overwritten: `roundTripTime =
lastRTT`, or (M) if `lastRTT <= 15` then RTT 15 and variance 5 (otherwise the variance from the
update is kept). (Corrected by verifier: earlier text implied Connect skips the update.)
[confirmed: M/EnetPeer.cs `ExecuteCommand case 1`; M/PeerBase.cs `UpdateRoundTripTimeAndVariance`]:

```
if sample < 0: return
var -= var / 4                      // C# integer division (truncates toward zero)
if sample >= rtt:                   // compared BEFORE rtt is updated
    rtt += (sample - rtt) / 8
    var += (sample - rtt) / 4       // uses the UPDATED rtt
else:
    rtt += (sample - rtt) / 8
    var -= (sample - rtt) / 4       // uses the UPDATED rtt
```

Resend (M) [confirmed: M/EnetPeer.cs `QueueSentCommand`, `SendOutgoingCommands`]:

- First send: `roundTripTimeout = min(rtt + 4*var, InitialResendTimeMax)` (L: no min),
  `timeoutTime = now + DisconnectTimeout`.
- On each resend: if `sentCount <= QuickResendAttempts` and fewer than 25 commands in flight,
  keep timeout; else `roundTripTimeout *= 2`. `sentCount++`.
- A command is due when `now > sentTime + roundTripTimeout`. If due and
  `sentCount > SentCountAllowance` or `now > timeoutTime` → state Zombie,
  `StatusCode.TimeoutDisconnect`, send Disconnect (unsequenced, reserved 2).
- Resends stop early in a datagram if `mtu - bufferIndex < 80`.
- Removal on ack matches `(reliableSeq, channel, isUnsequenced)`.

---

## 8. Payload encryption ("on demand", DH key exchange)

### 8.1 ExchangeKeys handshake [confirmed: L/PeerBase.cs `ExchangeKeysForEncryption`, `DeriveSharedKey`; L/PhotonCodes.cs]

- Request: EgMessageType **6** (InternalOperationRequest), opCode **0** (`InitEncryption`),
  reliable, channel 0, not encrypted. Parameters: `{1 (ClientKey): byte[] clientPublicKey}`.
  (`PhotonCodes.ModeKey = 2` exists; not sent by this code path.)
- Response: EgMessageType **7**, opCode 0, returnCode 0 = OK, parameters
  `{1 (ServerKey): byte[] serverPublicKey}`. Non-zero return code or empty key →
  `EncryptionFailedToEstablish`.

### 8.2 Diffie-Hellman constants [confirmed: L crypto `OakleyGroups.cs`, `DiffieHellmanCryptoProvider.cs`; independently https://github.com/Coronitaa/ReFix/blob/main/src/photon/pn_crypto.cpp]

- Group: RFC 2409 "First Oakley Group", 768-bit MODP prime (96 bytes, BE):
  ```
  FFFFFFFF FFFFFFFF C90FDAA2 2168C234 C4C6628B 80DC1CD1 29024E08 8A67CC74
  020BBEA6 3B139B22 514A0879 8E3404DD EF9519B3 CD3A431B 302B0A6D F25F1437
  4FE1356D 6D51C245 E485B576 625E7EC6 F44C42E9 A63A3620 FFFFFFFF FFFFFFFF
  ```
- Generator **g = 22** (not 2). [confirmed: `OakleyGroups.Generator = 22`]
- Client secret: random 160-bit integer `x` with `0 < x < p-1` (original uses
  non-cryptographic `System.Random`; use a CSPRNG).
- Public key `= g^x mod p`, encoded **big-endian, minimal length** (no leading zero bytes; zero →
  single `00`). Shared `= serverPub^x mod p`, same encoding. Peer key bytes are parsed as an
  unsigned big-endian integer. [confirmed: L `BigInteger.GetBytes`, `BigInteger(byte[])`]
- AES key = `SHA-256(sharedSecretMinimalBE)` → 32 bytes.
- Cipher: Rijndael/AES-256, **CBC**, IV = 16 zero bytes for every message, **PKCS7** padding.
  [confirmed: `DiffieHellmanCryptoProvider.DeriveSharedKey`; ReFix "One-shot AES-256-CBC with a
  zero IV and PKCS7 padding"]
- Alternative: if the app supplies a secret via `InitPayloadEncryption(secret)` (Realtime
  `EncryptionMode.PayloadEncryption`, secret1 from the auth response), that secret is used
  **directly** as the AES key (no DH, no hashing), same CBC/zero-IV/PKCS7. [confirmed:
  L `DiffieHellmanCryptoProvider(byte[] sharedSecretHash)`, M/EnetPeer.cs `Reset` →
  `InitEncryption(PayloadEncryptionSecret)`]

### 8.3 Encrypted message format [confirmed: L/EnetPeer.cs `SerializeOperationToMessage`, M/PeerBase.cs `DeserializeMessageAndCallback`]

```
F3  (type | 0x80)  AES-CBC(key, IV=0, PKCS7( serialized body WITHOUT the 2-byte header ))
```
Receiver decrypts bytes `[2..end)` and parses the plaintext from offset 0 as the body.
Ciphertext length is a multiple of 16 (see vector V4: 80 bytes).

---

## 9. Datagram encryption (whole-UDP-payload)

Enabled by the LoadBalancing layer after authenticating on the NameServer with an
encryption mode; the server returns `EncryptionData` (param **192**) = `{0: mode (byte),
1: secret1 (byte[]), 2: secret2 (byte[])}`; request param `EncryptionMode` = **193**.
[confirmed: Realtime Enums.cs `ParameterCode.EncryptionData = 192`, `EncryptionMode = 193`,
`EncryptionDataParameters` at https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/Enums.cs]

`EncryptionMode` values: `0` PayloadEncryption, `10` DatagramEncryption (commented out in recent
Realtime), `11` DatagramEncryptionRandomSequence (commented out), `12`
DatagramEncryptionGCMRandomSequence (commented out), `13` DatagramEncryptionGCM.
[confirmed: same Enums.cs]. PUN2 handles mode 13 with
`InitDatagramEncryption(secret1, null, randomizedSequenceNumbers: true, chainingModeGCM: true)`.
[confirmed: https://github.com/Zhes-20/EnJoyTheVR/blob/main/Assets/Photon/PhotonRealtime/Code/LoadBalancingClient.cs `SetupEncryption`]

The client starts sending encrypted datagrams only after the **first encrypted datagram
arrives** from the server (`datagramEncryptedConnection = true` on receipt of `flags == 1`);
afterwards it drops any plain datagram. [confirmed: M/EnetPeer.cs `ReceiveIncomingCommands`;
changelog "How Datagram Encryption is enabled, when the first encrypted datagram arrives"]

### 9.1 Encrypted datagram outer layout (both modes)

```
off 0  i16  peerId
off 2  u8   0x01
off 3  i32  challenge            (checked against local challenge before decrypting, M)
off 7  ...  encryptor output over the inner plaintext
```
Inner plaintext (built in the normal udpBuffer starting at offset 0; commands begin at offset 5):
```
u8  commandCount
i32 sentTime
... commands
```
[confirmed: M/EnetPeer.cs `SendDataEncrypted`, `CalculateInitialOffset` (5), `ReceiveIncomingCommands`]

### 9.2 Legacy managed CBC+HMAC (modes 10/11) [confirmed: L/EnetPeer.cs, L EncryptorManaged/*.cs]

```
off 7          16 bytes  IV (fresh random IV per datagram)
off 23         AES-CBC(key=secret1, IV, PKCS7(inner plaintext))
end-32         32 bytes  HMAC-SHA256(key=secret2, bytes [0 .. end-32))   // covers 7-byte header + IV + ciphertext
```
Receiver checks HMAC first (drops on mismatch), then decrypts. AES key size = len(secret1).
IV detail: `CryptoBase.Init` calls `GenerateIV()` once; each `Encrypt` writes the **current**
IV, encrypts with it, then calls `GenerateIV()` for the next datagram (AesManaged defaults:
CBC, PKCS7). [confirmed: L EncryptorManaged/CryptoBase.cs, Encryptor.cs; L/EnetPeer.cs
`SendDataEncrypted`]

### 9.3 GCM (mode 13) — the mode current Realtime/PUN2 uses

- Implemented in a **native plugin** (`EncryptorNative`, "native encryptor API v2 ... allows GCM /
  Mode 13"); the managed `EncryptorNet` in the read decompile is a stub. [confirmed: M
  Encryption/EncryptorNet.cs throws NotImplemented; Photon changelog-library.txt]
- `Init(secret1, hmacSecret=null, iv=null, chainingModeGCM=true, mtu)`. [confirmed: M/PhotonPeer.cs `InitDatagramEncryption`]
- Wire layout after the 7-byte header: the encryptor adds exactly 28 bytes to the plaintext,
  12 (IV) + 16 (tag), with no padding
  `[disasm 2026.4.1: calculateEncryptedSize @0xEEBF588]`. One community dissector asserts the
  order `12-byte nonce | ciphertext | 16-byte tag`, which fits that size
  [uncertain: https://github.com/Reld7/photon-dissector-wireshark/blob/main/photon_dissector.lua].
  The encryptor interface is `Encrypt2(data, len, header, output, outOffset, ref outSize)` /
  `Decrypt2(data, offset, len, header, out outLen)`; the caller passes the buffer holding the
  7-byte plaintext header as `header` (send) and the whole received datagram (receive), which
  suggests the header is authenticated (AAD) [uncertain: inferred from signature only;
  confirmed signature: M Encryption/IPhotonEncryptor.cs, M/EnetPeer.cs `SendDataEncrypted`].
  Key derivation from secret1, nonce construction, and whether the 7-byte header is AAD are
  not covered in public sources and are not documented here.
- Randomized sequence numbers (enabled by PUN2 for mode 13): after VerifyConnect and after
  the Init command is queued, for each channel index `i` (app channels 0..n-1 then control
  channel last) let `r = secret1[i % len(secret1)]` (byte 0..255). GCM: **add** `r` to the
  channel's incomingReliableSeq, outgoingReliableSeq, highestReceivedAck and
  outgoingReliableUnsequencedNumber. Non-GCM (mode 11): **set** them to `r`. 5.1.17.0 always adds,
  and also shifts the unsequenced receive counters (13.6).
  [confirmed: M/EnetPeer.cs `ApplyRandomizedSequenceNumbers`, `ExecuteCommand case 3`;
  M/PhotonPeer.cs `RandomizedSequenceNumbers = encryptionSecret`]

A client that connects to Game/Master servers after a NameServer auth
with mode 13 must implement the native GCM framing to be compatible. This is the largest gap.

---

## 10. TCP and WebSocket framing (brief)

### 10.1 TCP (`ConnectionProtocol.Tcp = 1`, `DoFraming = true`) [confirmed: L/TPeer.cs, L/SocketTcp.cs; M/TPeer.cs]

Each message:
```
off 0  u8   0xFB
off 1  i32  total length including this 7-byte header (BE)
off 5  u8   channelId
off 6  u8   delivery mode: L 1 reliable / 0 unreliable; M 0 Unreliable, 1 Reliable, 2 UnreliableUnsequenced, 3 ReliableUnsequenced
off 7  ...  message: F3 <type> body   (same as section 5)
```
Init is wrapped the same way with header `FB <len> 00 01`. Ping: client sends 5 bytes
`F0 <i32 clientTime>`; server reply `F0 <i32 serverTime> <i32 clientTimeEcho>` (receiver reads
9 bytes; a leading `F0` means ping). RTT = now - echo; server time offset from first result.
Receiver: L accepts message magic `F3` or `F4` (meaning of F4 TODO); M accepts only `F3`
(and `F0` ping). M handles an incoming `F3 07 01 ...` (InternalOperationResponse Ping)
immediately instead of queueing it. [confirmed: L/TPeer.cs `ReceiveIncomingCommands`,
M/TPeer.cs `ReceiveIncomingCommands`] No fragmentation over TCP.
Init over TCP is sent when `DoFraming` (raw TCP) or a PhotonToken is set. [confirmed: M/TPeer.cs `OnConnect`]

### 10.2 WebSocket (`WebSocket = 4`, `WebSocketSecure = 5`, `DoFraming = false`) [confirmed: M/TPeer.cs, M/PhotonPeer.cs, M/PeerBase.cs `PrepareWebSocketUrl`, M/PhotonClientWebSocket.cs]

- URL (M): `<serverAddress>/?libversion=<ver>&sid=<sdkIdShifted>[&app=<AppId>][&IPv6][&xInit=]`.
  5.1.17.0 adds `peerId` and shortens the AppId, see 13.8.
  Subprotocol = `GpBinaryV16` or `GpBinaryV18`.
- Each binary WS message = one bare `F3 <type> body` message, no 7-byte frame.
- Init is only sent if a PhotonToken is set (`&xInit=` then token as first message);
  otherwise none. Ping = InternalOperationRequest op 1 with `{1: i32 clientTime}`; response
  op 1 has `{1: clientTimeEcho, 2: serverTime}`. On WS, the first ping response during
  `Connecting` counts as the init completion (`PingUsedAsInit`).

Default ports (Photon Cloud): NameServer UDP 5058 (alt 27000), TCP 4533, WS 80, WSS 443
(`ProtocolToNameServerPort`) or 19093. [confirmed: LoadBalancingClient.cs in the EnJoyTheVR URL above]
Master/Game ports conflict within that file: `PhotonPortDefinition` doc comments say Master =
UDP 5056/27002, TCP 4530, WSS 19090 and Game = UDP 5055/27001, TCP 4531, WSS 19091, while
`AlternativeUdpPorts` sets Master 27001, Game 27002 and the self-hosted default Master port is
5055. [uncertain which is right; in practice Master/Game addresses arrive in NameServer/Master
responses, so a client should not hard-code them]

---

## 11. Test vectors

### V1 — server → client: ACK + VerifyConnect (real capture, Albion Online)
Source: AD/internal/session/session_test.go (`payload1`)
```
00 00 00 02 16 28 80 6b 48 74 8c 42                 hdr: peerId 0, flags 0, 2 cmds, sentTime 0x1628806b, challenge 0x48748c42
01 ff 00 00 00 00 00 14 00 00 00 00                 ACK ch FF, flags 0, reserved 0, len 20, relSeq 0
00 00 00 01 00 00 00 2e                             acked seq 1, acked sentTime 46
03 ff 01 00 00 00 00 2c 00 00 00 00                 VERIFYCONNECT ch FF, flags 1, len 44, relSeq 0
d7 a1 04 b0 00 00 80 00 00 00 00 02 00 00 00 00     peerId 0xD7A1, mtu 1200, window 32768, channels 2, inBW 0
00 00 00 00 00 00 13 88 00 00 00 02 00 00 00 02     outBW 0, throttle 5000, accel 2, decel 2
```
(VerifyConnect has relSeq 0 and flags 1 here. The client acks every incoming command whose
reliable bit is set, so it acks this VerifyConnect with `ackedReliableSeq = 0`. [confirmed:
M/EnetPeer.cs `ReceiveIncomingCommands`; how real servers treat that ack is not observed])

### V2 — client → server: ACK + Ping (real capture)
Source: AD/internal/session/session_test.go (`payload2`)
```
79 9e 00 02 00 00 49 1e 7c 11 66 bd                 hdr: peerId 0x799E, 2 cmds, sentTime 0x0000491e, challenge 0x7c1166bd
01 ff 00 04 00 00 00 14 00 00 00 00 00 00 00 08 ad b8 d9 60    ACK (reserved 4) for seq 8, echoed sentTime 0xadb8d960
05 ff 01 04 00 00 00 0c 00 00 00 09                 PING ch FF, reliable, seq 9
```

### V3 — SendReliable commands (real capture; bodies are GpBinary)
Source: AD/internal/command/command_test.go
```
06 00 01 04 00 00 00 17 00 00 00 06  f3 02 01 02 00 47 00 fd 04 ff 01
   SendReliable ch0 flags1 res4 len 23 seq 6 | F3 02 = Operation request, opCode 0x01, then V18 params
06 00 01 04 00 00 00 41 00 00 00 1b  f3 02 01 06 00 0a ... (len 65, seq 27)
06 00 01 00 00 00 01 5e 00 00 00 0e  f3 04 01 00 29 00 69 ...
   server Event (type 4), event code 1, then V16 params (count 0x0029) — reserved byte 0 from server
```

### V4 — payload-encrypted Event (real capture)
Source: AD/internal/session/session_test.go (`TestParseSessionv16` hex string); the same bytes also occur in AD/internal/command/command_test.go
```
06 00 01 00 00 00 00 5e 00 00 00 12  f3 84 f5 26 3e 06 6f 00 dd 1c b9 23 ...
   len 94 = 12 + 2 + 80; F3 84 = Event (4) | encrypted (0x80); 80-byte AES-CBC ciphertext (5 blocks)
```

### V5 — client Connect datagram (constructed from M/NCommand.cs, not captured)
```
ff ff 00 01 00 00 00 10 48 74 8c 42
02 ff 01 04 00 00 00 2c 00 00 00 01
00 00 04 b0 00 00 80 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00 13 88 00 00 00 02 00 00 00 02
```
(56 bytes; sentTime 0x10 and challenge are arbitrary.)

### V6 — CRC-enabled Ping datagram (constructed; CRC computed with section 1.2)
```
79 9e cc 01 00 00 10 00 11 22 33 44 84 6b 06 73 05 ff 01 04 00 00 00 0c 00 00 00 09
                                    ^^^^^^^^^^^ crc = 0x846B0673 (computed over packet with these 4 bytes zeroed)
```

### V7 — legacy Init, GpBinaryV18, lib 4.1.8.14, SDK 15, AppId "LoadBalancing" (constructed)
```
f3 00 01 08 1e 41 08 0e 00 4c 6f 61 64 42 61 6c 61 6e 63 69 6e 67 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```

---

## 12. Gaps / TODO

1. **Mode 13 framing inside the encrypted part.** Sizes are known (9.3). The order of nonce and
   tag rests on one community dissector. Key and nonce handling are deliberately not
   documented here.
2. What a real server writes after `F3 01` in InitResponse. The client never reads it, so only a
   capture can tell.
3. Meaning of magic `0xFD` (client treats it as `0xF3`) and `0xF4` (TCP, legacy only). No sender of
   either was found in the client. Server source or a capture would settle it.
4. Command types 13 and 19 have constants but no sender and no receive handler. If a server uses
   them, only the server side knows what they mean.
5. Server-side behaviour: what the server puts in header `peerId`, server reserved byte (0 seen).
6. The value of `max queueable reliable commands` that VRChat's servers send (13.4). The feature
   flags themselves are known to be 3.

What VRChat configures (transport, auth mode, encryption mode, protocol version) is in
[photon-deep-transport.md](photon-deep-transport.md).

---

## 13. Photon client 5.1.17.0 (VRChat 2026.4.1)

Read by disassembly of the iOS build. Only differences from sections 1 to 10, and points those
sections leave open, are listed. Everything checked and not listed here matched.

### 13.1 Receive checks

| Check | Result | Source |
|---|---|---|
| `flags == 0xCC` | CRC at offset 12, field zeroed, computed over the whole datagram. Mismatch: datagram dropped, `packetLossByCrc` +1 | `[disasm 2026.4.1: EnetPeer receive @0xA3D6428, SendData @0xA3D4F74]` |
| Encrypted datagram | Never carries a CRC. Decrypted length below 5 is dropped | `[disasm 2026.4.1: @0xA3D6428]` |
| Plain datagram after the first valid encrypted one | Dropped, logged "Connection requires Datagram Encryption" | `[disasm 2026.4.1: @0xA3D6428]` |
| Command `length` below 12, or past the end of the datagram | Rest of the datagram ignored | `[disasm 2026.4.1: @0xA3D6428]` |
| Fragment with number > count, offset >= total, or offset + size > total | Fragment dropped, logged "Received fragment has bad size" | `[disasm 2026.4.1: ExecuteCommand @0xA3D0130]` |

The fragment number test is `>`, so `fragmentNumber == fragmentCount` passes it. A server or
parser should use `>=`.

### 13.2 Command types on receive

| Types | Handling |
|---|---|
| 1, 16 | Ack |
| 17, 18 | Ack2 (13.3) |
| 3 | VerifyConnect |
| 4 | Disconnect |
| 6, 7, 11, 14 | Queued for dispatch |
| 8, 15 | Fragment |
| 0, 2, 5, 9, 10, 12, 13, 19 | Released without any action |

`[disasm 2026.4.1: ExecuteCommand @0xA3D0130]`

A command with the reliable flag and a type of 16 or lower is acknowledged before it is executed,
so an unknown type 9, 10 or 13 with that flag is acked and then ignored. Types 17 to 19 are never
acked `[disasm 2026.4.1: @0xA3D6A1C]`. An unknown type is skipped by its `length` field.

### 13.3 Ack2 (types 17 and 18)

One Ack2 command acknowledges a whole channel instead of one command. 17 covers sequenced
reliable commands, 18 unsequenced ones. Total size 20
`[disasm 2026.4.1: CreateAck2 @0xA3D5560]`:

| Off | Size | Type | Field |
|---:|---:|---|---|
| 0 | 1 | u8 | 17 or 18 |
| 1 | 1 | u8 | channelId |
| 2 | 1 | u8 | gap block index `b`, 0..3 (the flags byte of a normal command) |
| 3 | 1 | u8 | reserved, 4 |
| 4 | 4 | i32 | length = 20 |
| 8 | 4 | u32 | gap bitmap of block `b` (the sequence slot of a normal command) |
| 12 | 4 | i32 | `completeSequence`: every number up to and including this one was received |
| 16 | 4 | i32 | sentTime of the datagram being acknowledged |

- Bit `i` of block `b` set means `completeSequence + 1 + 32 * b + i` was received.
- Block 0 is always sent. Blocks 1 to 3 are sent only when they are not zero. So one channel can
  report 128 numbers past the last complete one.
- An Ack2 is sent only when a reliable command arrived on that channel since the last one
  `[disasm 2026.4.1: EnetChannel.GetGapBlock @0xA3CCCA0]`.
- On receive, every sent command on that channel with a number at or below `completeSequence`, or
  with its bit set, is removed from the resend list. 18 does the same for the unsequenced list
  `[disasm 2026.4.1: @0xA3D0130]`.
- Ack2 replaces types 1 and 16 for outgoing acks only when `PhotonPeer.UseAck2` is on and the
  server set feature bit 0 in VerifyConnect `[disasm 2026.4.1: @0xA3D6050, @0xA3D31D8]`. The
  library default is off; VRChat turns it on unless its remote config `clientUseAck2` says no
  `[disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4]`.

### 13.4 Connect and VerifyConnect parameters

Payload offsets as in 2.1. Bytes not listed are unchanged
`[disasm 2026.4.1: NCommand.Initialize @0xA3CE9E4, @0xA3D7058]`.

| Off | Size | Connect (client writes) | VerifyConnect (client reads) |
|---:|---:|---|---|
| 0 | 2 | `00 00` | i16 peer id, taken only while the current id is 0xFFFF or 0xFFFE |
| 2 | 2 | MTU | ignored |
| 4 | 2 | `00 03`, client feature flags: 1 = Ack2, 2 = reliable send window | u16 server feature flags, same bits |
| 6 | 2 | `80 00` | ignored |
| 8 | 4 | channel count | ignored |
| 12 | 2 | `FF FF`, the client's own limit for queued reliable commands [uncertain: inferred from the field the client reads back] | u16 server's maximum of queueable reliable commands. If bit 2 is set and the value is not 0, it replaces `SendWindowSize` |
| 14 | 18 | as in 2.1 | ignored |

So the "window size 32768" of older notes is the low half of a field whose high half now carries
feature flags. A server that answers `00 00` at offset 4 gets the old behaviour.

A public capture of a VRChat handshake reports "window 229376" in VerifyConnect
([client-behavior.md](client-behavior.md), section 5.3). 229376 is `00 03 80 00`, so that server set
both feature flags. Ack2 is therefore in use between VRChat clients and servers.

After VerifyConnect the client queues Init on channel 0, applies the randomized sequence numbers if
they are on, and enters state Connected, in that order `[disasm 2026.4.1: @0xA3D0130]`.

### 13.5 Init

- Library version bytes are `51 11 00`.
- The SDK byte is `ClientSdkId << 1 | 1`, so the default 15 gives `0x1F`
  `[disasm 2026.4.1: WriteInitRequest @0xA3D81B0]`.
- An empty AppId is written as `Realtime`, no longer `LoadBalancing`.
- Which form is used depends on the token. The Realtime client passes the token from the
  NameServer to every Master and GameServer connection and refuses to connect without one, unless
  the auth mode is 0 `[disasm 2026.4.1: @0x13234D0]`. So on those connections the Init is the
  HTTP-like token form of 6.1, usually split into fragments, and not the 41-byte form.
- `UseInitV3` is false by default. No code that turns it on was found in the peer constructor or in
  VRChat's network setup. InitV3 still throws "not implemented" when an encryptor is set, and also
  when the AppId is longer than 255 bytes `[disasm 2026.4.1: WriteInitV3 @0xA3DABD4]`.

### 13.6 Datagram encryption

- `InitDatagramEncryption(encryptionSecret, hmacSecret)` always selects GCM with no fixed IV and
  always turns the randomized sequence numbers on. On failure the client raises status 1049
  `[disasm 2026.4.1: @0xA3E1C7C]`.
- The Realtime client accepts mode 0 (payload encryption) and mode 13. Any other mode throws
  `[disasm 2026.4.1: @0x1323914]`.
- Randomized sequence numbers: `r = secret1[i % len(secret1)]` is **added** to these counters of
  channel index `i`: incoming reliable, outgoing reliable, highest received ack, outgoing reliable
  unsequenced, and the "completely received" counters of both the sequenced and the unsequenced
  receive trackers. There is no "set" variant
  `[disasm 2026.4.1: ApplyRandomizedSequenceNumbers @0xA3CE6A4, ApplySequenceNumberModifier @0xA3CCA1C]`.
- Fragment length: 1152 (`mtu - 48`) on a plain connection. Once the first encrypted datagram has
  arrived, the value comes from the encryptor: `mtu - 72` = **1128** for GCM, or 1097 for the
  native CBC + HMAC variant `[disasm 2026.4.1: GetFragmentLength @0xA3D1F14,
  Encryptor::calculateFragmentLength @0xEEBDA90]`. The Init message is sent before that point and
  therefore uses 1152.
- On iOS the native plugin (`PhotonEncryptorPlugin`) is linked into the game binary. The managed
  encryptor class only forwards to it.

### 13.7 Timing and limits

Library defaults `[disasm 2026.4.1: PhotonPeer constructor @0xA3E0804]`, and what VRChat changes
`[disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4]`:

| Setting | 5.1.17.0 default | VRChat |
|---|---|---|
| `MaxResends` (was `SentCountAllowance`) | 15 | remote config `clientSentCountAllowance` |
| `QuickResendAttempts` | 2 | remote config `clientQR`, clamped to 1..4 |
| `DisconnectTimeout` | 10000 ms | remote config `clientDisconnectTimeout` |
| `InitialResendTimeMax` | 400 ms | unchanged |
| `PingInterval` | 1000 ms | unchanged |
| `SendWindowSize` | 50 | unchanged; the server can replace it (13.4) |
| `SendInCreationOrder` | true | unchanged |
| `UseAck2` | false | true unless `clientUseAck2` is off |
| `ReuseEventInstance` | true | false |
| MTU, channel count, CRC | 1200, 2, off | unchanged |

- Variance used in timeouts is clamped to 4..100: first timeout = `min(rtt + 4 * clamp(var), 400)`
  `[disasm 2026.4.1: QueueSentCommand @0xA3D58F8]`.
- On resend the timeout is kept while `sentCount < QuickResendAttempts` and fewer than
  `SendWindowSize` commands are in flight. Otherwise it doubles, up to
  `2 * InitialResendTimeMax` = 800 ms `[disasm 2026.4.1: @0xA3D58F8, @0xA3D217C]`.
- The connection is closed with status 1040 (TimeoutDisconnect) when a command was sent more than
  `MaxResends` times or is older than `DisconnectTimeout`.
- An RTT sample below 0 or above 10000 ms is replaced by `rtt + 4 * clamp(var)`, not `rtt * 4`.

### 13.8 WebSocket URL

`<serverAddress>/?libversion=<ver>&sid=<sdk>&peerId=<peerId>_<n>[&app=<first 8 characters of AppId>][&IPv6][&xInit=]`
`[disasm 2026.4.1: PrepareWebSocketUrl @0xA3DB4E4]`.

`<n>` counts how often the peer has built a URL. `app` is left out when the AppId is shorter than 8
characters or `RemoveAppIdFromWebSocketPath` is set.

---

## Sources

Decompiled Photon client (public GitHub repos):
- Legacy 4.1.1.6 (full bodies): https://github.com/moto2002/mobahero_src/tree/master/ExitGames.Client.Photon
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/EnetPeer.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/NCommand.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/PeerBase.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/TPeer.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/SocketTcp.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/SupportClass.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/PhotonPeer.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/PhotonCodes.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/Version.cs
  - https://github.com/moto2002/mobahero_src/blob/master/ExitGames.Client.Photon/Protocol16.cs
  - https://github.com/moto2002/mobahero_src/blob/master/Photon.SocketServer.Security/DiffieHellmanCryptoProvider.cs
  - https://github.com/moto2002/mobahero_src/blob/master/Photon.SocketServer.Security/OakleyGroups.cs
  - https://github.com/moto2002/mobahero_src/blob/master/Photon.SocketServer.Numeric/BigInteger.cs
  - https://github.com/moto2002/mobahero_src/tree/master/ExitGames.Client.Photon.EncryptorManaged (CryptoBase.cs, Encryptor.cs, Decryptor.cs)
- Modern 4.1.8.14 (full bodies): https://github.com/TheMrEvil/ScrollTemplate/tree/master/game/Photon3Unity3D/ExitGames/Client/Photon
  (EnetPeer.cs, NCommand.cs, PeerBase.cs, PhotonPeer.cs, EnetChannel.cs, TPeer.cs, EgMessageType.cs,
  InitV3Flags.cs, Version.cs, Protocol16.cs, Protocol18.cs, SupportClass.cs, ConnectionProtocol.cs,
  PhotonClientWebSocket.cs, Encryption/EncryptorNet.cs, Encryption/IPhotonEncryptor.cs)
- Stub-only decompiles used for constant cross-checks: https://github.com/C0mputery/ContentWarningUnityTemplate/tree/main/Assets/Scripts/Photon3Unity3D/ExitGames/Client/Photon

Photon Realtime (shipped as source with PUN2):
- https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/Enums.cs
- https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/RealtimeClient.cs
- https://github.com/Zhes-20/EnJoyTheVR/blob/main/Assets/Photon/PhotonRealtime/Code/LoadBalancingClient.cs
- Official library changelog: https://github.com/getbraincloud/examples-unity/blob/master/BCKart-Photon/Assets/Photon/PhotonLibs/changes-library.txt

Parsers / dissectors / reimplementations:
- https://github.com/AutoDruid/photon-parser (internal/command/*.go, internal/types/command.go, internal/session/session_test.go, internal/command/command_test.go)
- https://github.com/0blu/PhotonPackageParser/blob/master/PhotonPackageParser/PhotonParser.cs
- https://github.com/novelhawk/PhotonDissector/blob/master/packet-photon.c
- https://github.com/bennesp/photon-dissector/blob/master/photon_dissector.lua
- https://github.com/Reld7/photon-dissector-wireshark/blob/main/photon_dissector.lua
- https://github.com/Coronitaa/ReFix/blob/main/src/photon/pn_crypto.cpp (independent DH/AES reimplementation)
- https://github.com/Ran-Mewo/OnlineFix/blob/main/research/photon/enet.md (server-emulator notes)
- https://github.com/Krilliac/Blackice-Server/blob/master/docs/protocol/05-transport.md (server-emulator notes)

---

## Verification notes

Independent verification pass (2026-11-21). Re-read the cited source files directly
(M = TheMrEvil/ScrollTemplate Photon3Unity3D 4.1.8.14, L = moto2002/mobahero_src 4.1.1.6,
AutoDruid test files, Realtime Enums.cs / LoadBalancingClient.cs, novelhawk / Reld7 / 0blu parsers).

Re-checked and found correct (no change): packet header layout and `0xCC`/`0x01` flags,
`PeerIdForConnect = -1` / `-2`, challenge from `ThreadSafeRandom.Next()`, CRC algorithm
(poly `0xEDB88320`, init `0xFFFFFFFF`, no final XOR, L bitwise and M table versions) and CRC
position at offset 12; command header and all extra-header sizes; every command type constant
0..16; Connect payload bytes (mtu at 2..3, `80 00`, channel count at 11, `13 88`, `02`, `02`);
VerifyConnect parsing (i16 + skip 30); ack layout `[1|16][ch][0][4][20][0][seq][sentTime]`;
Disconnect flags/reserved and reason codes 1/2/3; fragment header fields, `mtu - 12 - 36`,
`ceil` fragment count, start sequence = counter + 1, type 15 only for 11/14; sequence
counters and unsequenced 128-slot window; send window 50; resend timing
(`min(rtt+4var, 400)`, quick-resend limit 25, x2 backoff, `< 80` bytes cut-off); defaults
(MTU 1200, ChannelCount 2, DisconnectTimeout 10000, SentCountAllowance 7, QuickResendAttempts
max 4, TimePingInterval 1000, ClientSdkId 15, initial RTT 200/5 M and 300/0 L);
`UpdateRoundTripTimeAndVariance` formula; EgMessageType enum 0..9; `F3`/`FD` accepted;
legacy 41-byte Init layout and version bytes `41 08 0E`; InitV3 layout and flags; DH prime
(96 bytes, byte-for-byte equal to the RFC 2409 768-bit MODP prime), generator 22, 160-bit
secret, minimal big-endian `BigInteger.GetBytes`, SHA-256 key, AES CBC zero IV PKCS7; PhotonCodes
(ClientKey 1, ModeKey 2, ServerKey 1, InitEncryption 0, Ping 1); ParameterCode 192/193 and
EncryptionMode values; PUN `InitDatagramEncryption(secret1, null, true, true)` for mode 13;
`ApplyRandomizedSequenceNumbers` add-vs-set behaviour and its call after the Init is queued;
encrypted outer header `peerId | 01 | challenge` and inner `commandCount | sentTime`, initial
offset 5; legacy CBC+HMAC layout; TCP `FB` frame / `F0` ping / init header `FB len 00 01`;
WebSocket URL parameters including `&xInit=`. Test vectors V1, V2, V3 match AutoDruid bytes;
V4 bytes match; CRC check value `0x340BC6D9` and V6 CRC `0x846B0673` recomputed locally
(Python, `~zlib.crc32`). Third-party parser criticisms (novelhawk CRC position and labels,
0blu reading CRC from offset 0, Reld7 `0x11` = Ack and GCM nonce/tag layout) confirmed as
stated in those files.

Changed:
1. Section 7: RTT update on Connect ack was wrong. `UpdateRoundTripTimeAndVariance` runs for
   every acked command except ServerTime, including Connect; the Connect branch then
   overwrites `roundTripTime` (and variance only in the `<= 15` case).
2. Section 1.1: added that the client ignores the header peerId of incoming datagrams.
3. Section 3: filled the legacy datagram-encryption fragment length formula (1096 at MTU 1200).
4. Section 4: filled `QueueIncomingReliableUnsequenced` logic (was TODO); added `SendInCreationOrder`.
5. Section 5: filled EgMessageType 8 (Message) / 9 (RawMessage) handling; InitResponse is never
   decrypted; M sets `0x80` also when `EnableEncryptedFlag` is on.
6. Section 6.1: filled the HTTP-style init query encoding (`init=&app=...&sid=N&`, trailing `&`).
7. Section 6.2: InitV3 empty AppId defaults to `"Master"`.
8. Section 9.2: IV generation detail. Section 9.3: `Encrypt2`/`Decrypt2` take the header
   (AAD inferred, kept [uncertain]).
9. Section 10.1: TCP byte 6 is a 0..3 delivery mode in M; `F4` accepted only by L.
10. Section 10.2 ports: Master/Game port assignment is contradictory inside
    LoadBalancingClient.cs; downgraded to [uncertain]. NameServer WS 80 / WSS 443 added.
11. V1 note and gap 6: resolved (client acks VerifyConnect, ackedReliableSeq 0).
12. V4 source path corrected to session_test.go (`TestParseSessionv16`).
13. Gaps 5 and 9 marked resolved; gap 3 narrowed.

Later pass (2026-12-24): sections 1 to 10 were checked against Photon client 5.1.17.0 by
disassembly. Results are in section 13, open points in section 12. The changelog, OnlineFix and
Blackice notes were not re-opened; claims tagged only with them rest on the original reading.
