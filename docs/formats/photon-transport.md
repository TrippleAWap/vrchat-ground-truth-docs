# Photon UDP transport (eNet)

Photon's reliable-UDP layer, a modified eNet. It carries every Photon message
between OpenVRC and the Photon NameServer, Master and Game servers. This page covers
the datagram header (plain, CRC, encrypted), the 12-byte command header, every
command body, fragmentation, channel and sequence rules, the 2-byte `F3` message
header inside Send* payloads, the Init/InitResponse handshake, CRC, the two
datagram-encryption envelopes (CBC+HMAC, GCM), payload encryption, and the
Diffie-Hellman ExchangeKeys parameters. Implemented in `crates/photon-transport/`
and `crates/photon-realtime/src/encryption.rs`.

Out of scope, documented elsewhere:
- The value encoding of message bodies (GpBinary Protocol16/18):
  [photon-serialization.md](photon-serialization.md).
- OperationRequest/OperationResponse/Event/DisconnectReason bodies and all Photon code
  enums (operation, parameter, event, return codes, `ConnectionProtocol`):
  [photon-messages.md](photon-messages.md).
- VRChat event payloads: [vrchat-events.md](vrchat-events.md) and
  [vrchat-movement.md](vrchat-movement.md).
- EasyAntiCheat/EOS internals.

Narrative and decompile notes: `docs/protocol/photon-transport.md`,
`docs/protocol/photon-deep-transport.md`, `docs/protocol/client-behavior.md` §5.

## Conventions

All multi-byte integers are **big-endian** (`be16`/`be32` unsigned, `bei16`/`bei32`
two's-complement signed). There is no alignment or padding: commands follow each other
back to back, and each command's `length` gives its size. The only strings are the Init
AppId (one byte per UTF-16 code unit, low byte kept) and the token Init (ASCII). Bit 0 is
the least significant bit.

Enums and structs below are C++ definitions compiled against
[include/format_prelude.hpp](include/format_prelude.hpp): `enum class` with its wire
underlying type; packed structs whose member comments start with the hex offset
(checked by `static_assert`), `// size: N` on fixed-size structs, and `VAR(type, name,
count-or-condition)` for variable or conditional parts (members after a `VAR` give wire
order only). Command struct offsets are from the start of the command, so the common
12-byte `PhotonCommandHeader` is always offsets 0x00..0x0B. Unmarked values are
confirmed; `[uncertain]` and `TODO` are marked inline.

## Overview

```
UDP datagram
├─ plain   (flags 0x00):  PhotonPacketHeader(12) · Command × commandCount
├─ CRC     (flags 0xCC):  PhotonPacketHeader(12) · crc u32 · Command × commandCount
└─ encrypted (flags 0x01): PhotonEncryptedDatagramHeader(7) · cipher envelope
                            └─ decrypts to PhotonEncryptedDatagramInner:
                               commandCount u8 · sentTime i32 · Command × commandCount
Command = PhotonCommandHeader(12) · type-specific extra header · payload
Send* payload (types 6, 7, 11, 14, or a reassembled 8/15 message)
  = PhotonMessageHeader(2: F3, type|0x80) · body   ← body: photon-messages.md
```

### Handshake sequence

```
C→S  peerId=-1  CONNECT        ch FF, flags 1, seq 1, ConnectParams (32 B)
S→C             ACK(seq 1) + VERIFYCONNECT(ch FF, peerId N, echoed params)
C→S  peerId=N   ACK(VerifyConnect) + SENDRELIABLE(ch 0, seq 1, Init "F3 00 …")
                (randomized sequence numbers, if enabled, are applied after the Init is queued)
S→C             ACK + SENDRELIABLE(ch 0, "F3 01 …" InitResponse)  → session established
C→S             ACK + SERVERTIME(ch FF)
… optional ExchangeKeys (F3 06, op 0), then Authenticate etc.
… datagram encryption: client switches only after the server's first 0x01 datagram
```

Source: `crates/photon-transport/src/engine.rs:895` (VerifyConnect handling),
`crates/photon-transport/src/engine.rs:1074` (InitResponse detection),
`crates/photon-transport/src/engine.rs:806` (switch to encryption).

### Channels and sequencing

- Channel ids `0..channel_count-1` (default 2) are application channels; `0xFF` is the
  control channel used by Connect, Disconnect, Ping and ServerTime. A command on any
  other channel is dropped (`UnknownChannel`), but it is still acked if reliable.
- Each channel has its own counters: outgoing reliable seq (types 2, 4, 5, 6, 8, 12;
  pre-incremented, first value 1), outgoing reliable-unsequenced seq (types 14, 15;
  separate counter), outgoing unreliable seq (type 7). The unsequenced group number
  (type 11) is **per peer**, not per channel.
- SendUnreliable writes the channel's *current* outgoing reliable seq in the header
  `reliable_seq` (not incremented). SendUnsequenced writes `reliable_seq = 0`.
- Receive: reliable sequenced messages are delivered strictly in order
  (`in_reliable_seq + 1`). Unreliable sequenced messages wait until the reliable stream
  reaches their header `reliable_seq`, and are dropped if older than the last delivered
  unreliable seq. Reliable-unsequenced messages are delivered on arrival, with
  duplicates filtered by a "completely received" counter plus a set. Unsequenced (type
  11) uses a 128-slot window (4 × u32 bitmap, `slot = group mod 128`).
- Every incoming command with the reliable flag set is acked, including duplicates. The
  ack echoes the `sentTime` from the header of the datagram that carried the command.
  Acks go first in the next outgoing datagram, then resends, then a Ping if one is due,
  then each channel's reliable queue and unreliable queue (app channels first, then
  0xFF). At most 255 commands per datagram.
- Send window: a reliable sequenced command on an app channel is held while
  `reliable_seq >= lowest_unacked + send_window_size` (default 50). The control channel
  and unsequenced commands are exempt.
- Randomized sequence numbers (EncryptionMode 11, and 12/13 when enabled): after
  VerifyConnect, for channel index `i` (app channels 0..n-1, then control last),
  `r = secret1[i % len]`. Mode 11 **sets** the channel's incoming reliable, outgoing
  reliable and outgoing reliable-unsequenced counters to `r`. Modes 12/13 **add** `r`.

Source: `crates/photon-transport/src/engine.rs:446` (send side),
`crates/photon-transport/src/engine.rs:1008` (unsequenced window),
`crates/photon-transport/src/engine.rs:1025` (randomization),
`crates/photon-transport/src/config.rs:9` (`RandomizeMode`).

API delivery classes and the commands they produce (`enum Delivery`,
`crates/photon-transport/src/engine.rs:21`):

| Delivery | Command type (fits) | Command type (needs fragmenting) | Flags |
|----------|--------------------|----------------------------------|------:|
| Reliable | 6 SendReliable | 8 SendFragment | 1 |
| Unreliable | 7 SendUnreliable | 8 SendFragment (sent **reliably**) | 0 (1 if fragmented) |
| Unsequenced | 11 SendUnsequenced | 15 SendFragmentUnsequenced (reliable) | 2 (3 if fragmented) |
| ReliableUnsequenced | 14 SendReliableUnsequenced | 15 SendFragmentUnsequenced | 3 |

### Fragmentation and reassembly

A message longer than the fragment length is split into
`fragment_count = ceil(len / fragment_length)` slices. Each slice is its own reliable
command with its own reliable seq. `start_sequence_number` is the seq of slice 0, so
slice `n` has `reliable_seq = start + n`. Fragment length by cipher, MTU 1200:

| Cipher | Formula | MTU 1200 | Source |
|--------|---------|---------:|--------|
| none (plain or CRC) | `mtu − 12 − 36` | 1152 | `crates/photon-transport/src/engine.rs:417` |
| CBC+HMAC (modes 10/11) | `n = mtu/16·16; n −= 48 − (mtu − n); n − 56` | 1096 | `crates/photon-transport/src/crypto/datagram.rs:105` |
| `GcmCipher` (transport default) | `(mtu − 35) − 5 − 36` | 1124 | `crates/photon-transport/src/crypto/datagram.rs:26` |
| `SessionGcmCipher` (realtime, mode 12/13) | `mtu − 12 − 20 − 35 − 5` | 1128 | `crates/photon-realtime/src/encryption.rs:272` |

When a cipher is installed the encrypted fragment length is used from the start,
even before encryption turns on, so the fragments still fit after the switch.

The receiver rejects a fragment (error, nothing stored) unless all of these hold:
`fragment_count ≥ 1`, `0 ≤ fragment_number < fragment_count`,
`0 ≤ total_length ≤ max_message_size` (16 MiB), `0 ≤ fragment_offset < total_length`,
`fragment_offset + slice_len ≤ total_length`, `fragment_count ≤ total_length`,
`start_sequence_number + fragment_number == reliable_seq`. A later fragment whose
count or total disagrees with the first one is rejected too. When all `fragment_count`
slices have arrived, their byte total must equal `total_length`. Each slice is then copied
to `fragment_offset` in a buffer of `total_length` bytes. Type 8 messages are delivered
in reliable order at `start_sequence_number` and use up `fragment_count` sequence
numbers. Type 15 messages are delivered as soon as they are complete. Source:
`crates/photon-transport/src/engine.rs:1179`, `crates/photon-transport/src/engine.rs:1205`.

### CRC

When `flags == 0xCC` a CRC is written at datagram offset 12. Algorithm: reflected CRC-32,
polynomial `0xEDB88320`, init `0xFFFFFFFF`, **no final XOR** (= bitwise NOT of
CRC-32/IEEE). It covers the whole datagram with bytes 12..16 zeroed. Check value
`photon_crc("123456789") = 0x340BC6D9`. CRC is off by default (`crc_enabled`). Source:
`crates/photon-transport/src/crc.rs:27`, `crates/photon-transport/src/datagram.rs:64`.

### WebSocket (WSS) transport

**Not implemented in OpenVRC.** `photon-transport` is UDP only, and `photon-realtime`
asks for `ExpectedProtocol = UDP` (`crates/photon-realtime/src/config.rs:282`). According to
`docs/protocol/photon-transport.md` §10.2 (decompiled client, not checked against
OpenVRC code), each WS binary message carries one bare `F3 <type> body` message. On WS
there are no eNet datagram or command headers, no CRC, no datagram encryption, and
no Init unless a token is used. Status: uncertain.

## Enums

### enum PhotonDatagramFlags
Source: `crates/photon-transport/src/datagram.rs:10`.

```cpp
// Datagram header byte 2. Any other value is rejected (UnknownDatagramFlags).
enum class PhotonDatagramFlags : u8 {
    Plain     = 0x00, // 12-byte header, commands at offset 12
    Encrypted = 0x01, // 7-byte cleartext header + cipher envelope; struct PhotonEncryptedDatagramHeader
    Crc       = 0xCC, // 12-byte header + u32 CRC, commands at offset 16
};
```

### enum PhotonCommandType
Source: `crates/photon-transport/src/command.rs:24`.

```cpp
// Command header byte 0. Header size by type (header_size_for, command.rs:240):
// 16 for 7 and 11, 32 for 8 and 15, 12 for all others. A command whose `length`
// is below its header size, or past the end of the datagram, is a decode error.
enum class PhotonCommandType : u8 {
    None                    = 0,  // CT_NONE. Unused; decoded as struct CmdUnknown
    Ack                     = 1,  // acknowledges a reliable sequenced command; struct CmdAck
    Connect                 = 2,  // opens the connection; struct CmdConnect
    VerifyConnect           = 3,  // server accepts, assigns peer id; struct CmdVerifyConnect
    Disconnect              = 4,  // ends the connection; reason in `reserved`; struct CmdDisconnect
    Ping                    = 5,  // empty reliable keep-alive / RTT probe; struct CmdPing
    SendReliable            = 6,  // reliable sequenced message; struct CmdSendReliable
    SendUnreliable          = 7,  // unreliable sequenced message; struct CmdSendUnreliable
    SendFragment            = 8,  // one slice of a reliable sequenced message; struct CmdSendFragment
    Unknown9                = 9,  // TODO name. [uncertain] named only by a third-party dissector; not produced by the Photon client; decoded as struct CmdUnknown
    Unknown10               = 10, // TODO name. [uncertain] named only by a third-party dissector; decoded as struct CmdUnknown
    SendUnsequenced         = 11, // unreliable unsequenced message; struct CmdSendUnsequenced
    ServerTime              = 12, // CT_EG_SERVERTIME. Empty reliable request; its ack gives the server clock; struct CmdServerTime
    SendUnreliableProcessed = 13, // CT_EG_SEND_UNRELIABLE_PROCESSED. TODO: constant exists, no known sender; decoded as struct CmdUnknown and ignored
    SendReliableUnsequenced = 14, // CT_EG_SEND_RELIABLE_UNSEQUENCED. Reliable, delivered on arrival; struct CmdSendReliableUnsequenced
    SendFragmentUnsequenced = 15, // CT_EG_SEND_FRAGMENT_UNSEQUENCED. Slice of a reliable-unsequenced message; struct CmdSendFragmentUnsequenced
    AckUnsequenced          = 16, // CT_EG_ACK_UNSEQUENCED. Acknowledges a reliable unsequenced command; struct CmdAckUnsequenced
    Ack2                    = 17, // CT_EG_ACK_2. [uncertain] listed in photon-deep-transport.md §4.1 only; OpenVRC decodes it as struct CmdUnknown
    Ack2Unsequenced         = 18, // CT_EG_ACK_2_UNSEQUENCED. [uncertain] same as 17
    Ack2Null                = 19, // CT_EG_ACK_2_NULL. [uncertain] same as 17
};
```

### enum PhotonCommandFlags
Source: `crates/photon-transport/src/command.rs:19`.

```cpp
// Flags (bitmask), command header byte 2.
// Combinations in use: 0 unreliable (7, Ack 1/16), 1 reliable (2, 4, 5, 6, 8, 12),
// 2 unreliable unsequenced (11, and Disconnect when not connected or on timeout),
// 3 reliable unsequenced (14, 15).
enum class PhotonCommandFlags : u8 {
    Reliable    = 0x01, // must be acked; resent until acked
    Unsequenced = 0x02, // not ordered; uses the unsequenced counter/window. Selects Ack type 16 vs 1 when acking
};
```

### enum PhotonDisconnectReason
Source: `crates/photon-transport/src/engine.rs:53`.

```cpp
// The `reserved` byte of a Disconnect command. Any other value from the server
// maps to ServerUnknown(b).
enum class PhotonDisconnectReason : u8 {
    ServerLogic     = 1, // server: disconnect by server logic
    ServerTimeout   = 2, // server: timeout. The client also writes 2 when it disconnects after a reliable command times out (engine.rs:620)
    ServerUserLimit = 3, // server: user limit reached
    ClientDefault   = 4, // the client's default reserved byte (CLIENT_RESERVED_BYTE), written on a normal client Disconnect
};
```

### enum PhotonMessageMagic
Source: `crates/photon-transport/src/message.rs:7`.

```cpp
// Byte 0 of a Send* payload. The legacy-InitV3 magic 0xF5 is not implemented
// (see Open questions).
enum class PhotonMessageMagic : u8 {
    F3 = 0xF3, // normal Photon message; always written by OpenVRC
    FD = 0xFD, // [uncertain] accepted on receive by photon-transport only; meaning unknown. photon-proto's Envelope::parse rejects it
};
```

### enum PhotonMessageType
Source: `crates/photon-transport/src/message.rs:16`.

```cpp
// EgMessageType: bits 0..6 of message byte 1. Bit 7 (0x80, ENCRYPTED_BIT,
// message.rs:11) marks a payload-encrypted body; see struct PhotonPayloadEncryptedMessage.
// Bodies are specified in photon-messages.md.
enum class PhotonMessageType : u8 {
    Init                      = 0, // client → server, first reliable message on ch 0; struct PhotonInitMessage
    InitResponse              = 1, // server → client; body ignored; completes the session; struct PhotonInitResponse
    Operation                 = 2, // OperationRequest, client → server
    OperationResponse         = 3, // server → client
    Event                     = 4, // server → client
    DisconnectReason          = 5, // server → client, before a disconnect
    InternalOperationRequest  = 6, // ExchangeKeys (op 0); struct PhotonExchangeKeysRequest
    InternalOperationResponse = 7, // ExchangeKeys reply; struct PhotonExchangeKeysResponse
    Message                   = 8, // server → client, one serialized object
    RawMessage                = 9, // server → client, raw bytes
};
```

### enum InitSerializationProtocol
Source: `crates/photon-transport/src/message.rs:72`.

```cpp
// Init byte 3 (minor protocol version; byte 2 is always 1).
enum class InitSerializationProtocol : u8 {
    GpBinaryV16 = 6, // Protocol16 (1.6)
    GpBinaryV18 = 8, // Protocol18 (1.8), OpenVRC default
};
```

### enum TransportEncryptionMode
Source: `crates/photon-realtime/src/encryption.rs:169`.

```cpp
// EncryptionData[0] (param 192). The code values live in photon-messages.md
// (constants crates/photon-proto/src/codes.rs:330); this enum gives what each mode
// does to the transport. Any other value is a setup error.
enum class TransportEncryptionMode : u8 {
    PayloadEncryption                   = 0,  // no datagram cipher. secret1 is used directly as the payload AES key; struct PhotonPayloadEncryptedMessage
    DatagramEncryption                  = 10, // struct PhotonCbcHmacEnvelope (secret1 AES, secret2 HMAC); no sequence randomization
    DatagramEncryptionRandomSequence    = 11, // struct PhotonCbcHmacEnvelope; sequence counters SET to secret1[i % len]
    DatagramEncryptionGCMRandomSequence = 12, // [uncertain] handled like 13 by OpenVRC; no constant in photon-proto
    DatagramEncryptionGCM               = 13, // [uncertain] struct PhotonGcmEnvelope (secret1 raw AES-256 key); sequence counters INCREMENTED by secret1[i % len] when randomization is enabled
};
```

## Structures

### struct PhotonPacketHeader
Source: `crates/photon-transport/src/datagram.rs:26`.

```cpp
// Plain datagram: 12 bytes, or 16 when flags == 0xCC, then the commands.
struct PhotonPacketHeader {
    bei16 peer_id;             // 0x00  client sends -1 (FFFF) before VerifyConnect (-2 with enable_server_tracing), then the assigned id. The client does not check this field on incoming datagrams (servers send 0)
    PhotonDatagramFlags flags; // 0x02
    u8    command_count;       // 0x03  number of commands. 0 or > 100 is logged, then parsed anyway
    bei32 sent_time;           // 0x04  sender's ms clock, wrapping. Echoed in acks
    bei32 challenge;           // 0x08  random per connection, 0..2^31. The server echoes it; on mismatch the datagram is rejected (ChallengeMismatch)
    VAR(be32, crc, "present only if flags == 0xCC"); // offset 12; see Overview → CRC
    VAR(u8, commands, "command_count commands, each starting with PhotonCommandHeader"); // offset 12/16. Trailing bytes after the last command are ignored
};
```

### struct PhotonEncryptedDatagramHeader
Source: `crates/photon-transport/src/datagram.rs:73`.

```cpp
// Cleartext header of an encrypted datagram. Once the first encrypted datagram has
// arrived, a plain datagram is a protocol error (engine.rs:802) and every outgoing
// datagram is encrypted.
struct PhotonEncryptedDatagramHeader { // size: 7
    bei16 peer_id;             // 0x00  as in struct PhotonPacketHeader
    PhotonDatagramFlags flags; // 0x02  always 0x01 (Encrypted)
    bei32 challenge;           // 0x03  checked BEFORE decryption
    // followed by the envelope: struct PhotonCbcHmacEnvelope or struct PhotonGcmEnvelope,
    // which decrypts to struct PhotonEncryptedDatagramInner
};
```

### struct PhotonEncryptedDatagramInner
Source: `crates/photon-transport/src/datagram.rs:82`.

```cpp
// Plaintext inside the envelope: 5 bytes + commands.
struct PhotonEncryptedDatagramInner {
    u8    command_count; // 0x00  as in struct PhotonPacketHeader
    bei32 sent_time;     // 0x01  as in struct PhotonPacketHeader
    VAR(u8, commands, "command_count commands"); // same encoding as in plain datagrams
};
```

### struct PhotonCommandHeader
Source: `crates/photon-transport/src/command.rs:251`.

```cpp
struct PhotonCommandHeader { // size: 12
    PhotonCommandType command_type; // 0x00
    u8    channel_id;   // 0x01  app channel 0..n-1, or 0xFF = control
    u8    flags;        // 0x02  PhotonCommandFlags bitmask
    u8    reserved;     // 0x03  client writes 4 on every command; servers send 0. On Disconnect: PhotonDisconnectReason
    bei32 length;       // 0x04  whole command length including this header and any extra header
    bei32 reliable_seq; // 0x08  per-channel reliable sequence number; meaning per type (see Overview → Channels and sequencing)
};
```

### struct CmdAck
Source: `crates/photon-transport/src/command.rs:152`.

```cpp
// Type 1.
struct CmdAck { // size: 20
    PhotonCommandHeader header; // 0x00  type 1; channel = channel of the acked command; flags 0; reserved 4 (client) / 0 (server seen); length 20; reliable_seq 0
    bei32 acked_seq;            // 0x0C  reliable_seq of the acked command
    bei32 acked_sent_time;      // 0x10  sent_time of the datagram that carried the acked command. The sender uses it as an RTT sample
};
```

### struct CmdAckUnsequenced
Source: `crates/photon-transport/src/command.rs:159`.

```cpp
// Type 16. Used when the acked command had the Unsequenced flag.
struct CmdAckUnsequenced { // size: 20
    PhotonCommandHeader header; // 0x00  type 16; otherwise as struct CmdAck
    bei32 acked_seq;            // 0x0C  reliable-unsequenced number of the acked command
    bei32 acked_sent_time;      // 0x10  as struct CmdAck
};
```

### struct CmdConnect
Source: `crates/photon-transport/src/command.rs:59`.

```cpp
// Type 2, channel 0xFF, flags 1, reliable_seq 1 on a fresh connection.
struct CmdConnect { // size: 44
    PhotonCommandHeader header; // 0x00  length 44
    u8    zero[2];               // 0x0C  00 00 (where VerifyConnect puts the peer id); ignored on decode
    be16  mtu;                   // 0x0E  default 1200 (04 B0)
    be32  window_size;           // 0x10  32768 (0x8000)
    be32  channel_count;         // 0x14  app channels (default 2); the control channel is not counted
    be32  incoming_bandwidth;    // 0x18  0
    be32  outgoing_bandwidth;    // 0x1C  0
    be32  throttle_interval;     // 0x20  5000 ms
    be32  throttle_acceleration; // 0x24  2
    be32  throttle_deceleration; // 0x28  2
};
```

### struct CmdVerifyConnect
Source: `crates/photon-transport/src/command.rs:168`.

```cpp
// Type 3, server → client, channel 0xFF. 12 + 2 + n bytes (n = 30 seen, giving 44).
struct CmdVerifyConnect {
    PhotonCommandHeader header; // 0x00  server sent flags 1, reliable_seq 0 in V1; the client acks it
    bei16 peer_id;              // 0x0C  assigned peer id. Adopted only while the local id is -1 or -2
    VAR(u8, params, length - 14); // echo of struct CmdConnect offsets 14..43. Kept but not interpreted. The VRChat capture in client-behavior.md §5.3 shows window 229376 here
};
```

### struct CmdDisconnect
Source: `crates/photon-transport/src/command.rs:175`.

```cpp
// Type 4, channel 0xFF.
struct CmdDisconnect { // size: 12
    PhotonCommandHeader header; // 0x00  reserved = PhotonDisconnectReason. Client: flags 1 with the next control reliable seq when connected, otherwise flags 2 and seq 0. On a local timeout: flags 2, reserved 2
};
```

### struct CmdPing
Source: `crates/photon-transport/src/command.rs:177`.

```cpp
// Type 5, channel 0xFF, flags 1.
struct CmdPing { // size: 12
    PhotonCommandHeader header; // 0x00  no body. Sent when connected, nothing is in flight, and no ack has arrived for ping_interval_ms (default 1000)
};
```

### struct CmdServerTime
Source: `crates/photon-transport/src/command.rs:197`.

```cpp
// Type 12, channel 0xFF, flags 1.
struct CmdServerTime { // size: 12
    PhotonCommandHeader header; // 0x00  no body. Sent once after InitResponse. When it is acked with RTT sample s ≤ rtt: server_time_offset = serverSentTime + s/2 − now, where serverSentTime is the header sent_time of the datagram that carried the ack. Otherwise it is requested again (engine.rs:864)
};
```

### struct CmdSendReliable
Source: `crates/photon-transport/src/command.rs:179`.

```cpp
// Type 6, flags 1. 12 + n bytes.
struct CmdSendReliable {
    PhotonCommandHeader header; // 0x00  reliable_seq = next outgoing reliable seq of the channel
    VAR(u8, payload, length - 12); // one message; starts with struct PhotonMessageHeader
};
```

### struct CmdSendUnreliable
Source: `crates/photon-transport/src/command.rs:181`.

```cpp
// Type 7, flags 0. 16 + n bytes.
struct CmdSendUnreliable {
    PhotonCommandHeader header; // 0x00  reliable_seq = channel's current outgoing reliable seq (not incremented)
    bei32 unreliable_seq;       // 0x0C  per-channel, pre-incremented
    VAR(u8, payload, length - 16); // one message; struct PhotonMessageHeader
};
```

### struct CmdSendUnsequenced
Source: `crates/photon-transport/src/command.rs:190`.

```cpp
// Type 11, flags 2. 16 + n bytes.
struct CmdSendUnsequenced {
    PhotonCommandHeader header; // 0x00  reliable_seq 0
    bei32 group;                // 0x0C  per-PEER unsequenced group number, pre-incremented, wrapping
    VAR(u8, payload, length - 16); // one message; struct PhotonMessageHeader
};
```

### struct CmdSendReliableUnsequenced
Source: `crates/photon-transport/src/command.rs:199`.

```cpp
// Type 14, flags 3. 12 + n bytes.
struct CmdSendReliableUnsequenced {
    PhotonCommandHeader header; // 0x00  reliable_seq = next outgoing reliable-unsequenced number of the channel
    VAR(u8, payload, length - 12); // one message; struct PhotonMessageHeader
};
```

### struct PhotonFragmentHeader
Source: `crates/photon-transport/src/command.rs:133`.

```cpp
// At command offset 12 of types 8 and 15.
struct PhotonFragmentHeader { // size: 20
    bei32 start_sequence_number; // 0x00  reliable_seq of fragment 0
    bei32 fragment_count;        // 0x04  total number of fragments (not "remaining")
    bei32 fragment_number;       // 0x08  0-based index; must equal reliable_seq − start_sequence_number
    bei32 total_length;          // 0x0C  length of the reassembled message
    bei32 fragment_offset;       // 0x10  byte offset of this slice in the message (fragment_number × fragment_length on send)
};
```

### struct CmdSendFragment
Source: `crates/photon-transport/src/command.rs:188`.

```cpp
// Type 8, flags 1. 32 + n bytes.
struct CmdSendFragment {
    PhotonCommandHeader  header;   // 0x00  reliable_seq = start_sequence_number + fragment_number (sequenced counter)
    PhotonFragmentHeader fragment; // 0x0C
    VAR(u8, data, length - 32);    // slice of the message
};
```

### struct CmdSendFragmentUnsequenced
Source: `crates/photon-transport/src/command.rs:201`.

```cpp
// Type 15, flags 3. 32 + n bytes.
struct CmdSendFragmentUnsequenced {
    PhotonCommandHeader  header;   // 0x00  reliable_seq from the reliable-unsequenced counter (separate number space from type 8)
    PhotonFragmentHeader fragment; // 0x0C
    VAR(u8, data, length - 32);    // slice of the message
};
```

### struct CmdUnknown
Source: `crates/photon-transport/src/command.rs:203`.

```cpp
// Types 0, 9, 10, 13, 17+. `length` bytes.
struct CmdUnknown {
    PhotonCommandHeader header; // 0x00  any unhandled command_type
    VAR(u8, data, length - 12); // kept raw and skipped by length; the engine ignores it (still acked if the reliable flag is set)
};
```

### struct PhotonMessageHeader
Source: `crates/photon-transport/src/message.rs:41`.

```cpp
// First bytes of every Send* payload or reassembled message.
struct PhotonMessageHeader { // size: 2
    PhotonMessageMagic magic; // 0x00  0xF3
    u8 type;                  // 0x01  bits 0..6 = PhotonMessageType; bit 7 (0x80) = body payload-encrypted
    // followed by body: serialized message (photon-messages.md), or ciphertext if bit 7 is set
};
```

### struct PhotonInitMessage
Source: `crates/photon-transport/src/message.rs:105`.

```cpp
// Legacy Init, sent as SendReliable on channel 0 (fragmented if needed).
// PeerConfig.custom_init (crates/photon-transport/src/config.rs:36) sends
// caller-provided bytes in place of this message, e.g. the HTTP-style token Init.
// OpenVRC does not build that Init itself; its layout is in
// docs/protocol/photon-transport.md §6.1.
struct PhotonInitMessage { // size: 41
    PhotonMessageMagic magic;                 // 0x00  0xF3
    PhotonMessageType  type;                  // 0x01  0x00 (Init)
    u8 protocol_major;                        // 0x02  1
    InitSerializationProtocol protocol_minor; // 0x03
    u8 client_sdk_id_shifted;                 // 0x04  ClientSdkId << 1; default id 15 → 0x1E
    u8 version_hi;                            // 0x05  ((v0 << 4) | (v1 & 0x0F)) & 0x7F; bit 7 = IPv6 server address
    u8 version_2;                             // 0x06  v2
    u8 version_3;                             // 0x07  v3
    u8 zero;                                  // 0x08  0
    u8 app_id[32];                            // 0x09  low byte of each UTF-16 unit, zero padded / truncated to 32. Empty → "LoadBalancing"
};
```

### struct PhotonInitResponse
Source: `crates/photon-transport/src/engine.rs:1077`.

```cpp
// Server → client, the first message the client dispatches after the Init.
struct PhotonInitResponse {
    PhotonMessageMagic magic; // 0x00  0xF3
    PhotonMessageType  type;  // 0x01  0x01. Never decrypted. Seeing it marks the session established and queues ServerTime
    VAR(u8, body, "rest of message"); // TODO: layout unknown; the client ignores it. [uncertain]
};
```

### struct PhotonPayloadEncryptedMessage
Source: `crates/photon-transport/src/crypto/mod.rs:20`.

```cpp
// 2 + 16·k bytes. Payload encryption is skipped once datagram encryption is active.
struct PhotonPayloadEncryptedMessage {
    PhotonMessageMagic magic; // 0x00  0xF3
    u8 type;                  // 0x01  PhotonMessageType | 0x80
    VAR(u8, ciphertext, "16·k"); // AES-CBC, IV = 16 zero bytes, PKCS7, over the body WITHOUT the 2-byte header. Key = SHA-256(DH shared secret) after ExchangeKeys, or secret1 used directly for EncryptionMode 0 (16/24/32 bytes)
};
```

### struct PhotonExchangeKeysRequest
Source: `crates/photon-realtime/src/ops.rs:148`.

```cpp
// Message type 6 (InternalOperationRequest), op code 0, reliable, ch 0, not encrypted.
struct PhotonExchangeKeysRequest {
    PhotonMessageHeader header; // 0x00  F3 06
    VAR(u8, request, "OperationRequest (photon-messages.md)"); // op code 0; parameter 1 = byte[] client DH public key
};
```

Diffie-Hellman parameters (`crates/photon-transport/src/crypto/dh.rs:11`):
- Prime: RFC 2409 First Oakley Group, 768-bit, 96 bytes big-endian (`FFFFFFFF FFFFFFFF C90FDAA2 … A63A3620 FFFFFFFF FFFFFFFF`).
- Generator **22** (`dh.rs:21`).
- Secret: 160 random bits from a CSPRNG, not zero.
- Public key `g^x mod p` and shared secret `y^x mod p` are encoded big-endian with no leading zero bytes.
- A server key `y` is rejected unless `1 < y < p−1`.
- Payload AES key = `SHA-256(shared)` (32 bytes) (`dh.rs:81`).

### struct PhotonExchangeKeysResponse
Source: `crates/photon-realtime/src/client.rs:932`.

```cpp
// Message type 7 (InternalOperationResponse), op code 0.
struct PhotonExchangeKeysResponse {
    PhotonMessageHeader header; // 0x00  F3 07
    VAR(u8, response, "OperationResponse (photon-messages.md)"); // op code 0; return code must be 0; parameter 1 = byte[] server DH public key (non-empty), else setup error
};
```

### struct TransportEncryptionData
Source: `crates/photon-realtime/src/encryption.rs:19`.

```cpp
// Not a byte layout: a Dictionary<byte,object> or Hashtable, param 192 of the
// Authenticate response. Members are dictionary entries, by key.
struct TransportEncryptionData {
    VAR(u8, mode, "key 0");    // TransportEncryptionMode
    VAR(u8, secret1, "key 1"); // byte[], required. AES key (32 bytes for GCM); also the seed for randomized sequence numbers
    VAR(u8, secret2, "key 2"); // byte[], optional. HMAC-SHA256 key for modes 10/11; unused for GCM
};
```

### struct PhotonCbcHmacEnvelope
Source: `crates/photon-transport/src/crypto/datagram.rs:39`.

```cpp
// EncryptionMode 10/11. 7 + 16 + 16·k + 32 bytes (minimum body 64).
// Confirmed by implementation; no capture. Max inner plaintext at MTU 1200: 1135 bytes.
struct PhotonCbcHmacEnvelope {
    PhotonEncryptedDatagramHeader header; // 0x00  cleartext
    u8 iv[16];                            // 0x07  fresh random IV per datagram
    VAR(u8, ciphertext, "16·k"); // AES-CBC (key = secret1, 16/24/32 bytes), PKCS7, over struct PhotonEncryptedDatagramInner
    VAR(u8, hmac, 32);           // HMAC-SHA256(key = secret2) over bytes [0 .. end−32) (header + IV + ciphertext). Checked before decryption
};
```

### struct PhotonGcmEnvelope
Source: `crates/photon-realtime/src/encryption.rs:205`.

```cpp
// [uncertain] key and AAD not confirmed against a VRChat capture.
// EncryptionMode 12/13. 7 + 12 + n + 16 bytes (overhead 35).
// Max inner plaintext at MTU 1200: 1165 bytes.
struct PhotonGcmEnvelope {
    PhotonEncryptedDatagramHeader header; // 0x00  cleartext; authenticated
    u8 nonce[12];                         // 0x07  cleartext. Client: one 96-bit big-endian counter per auth session, CSPRNG start, +1 per datagram, NOT reset across Master/Game connections (GcmNonceCounter, encryption.rs:83). Receivers use the nonce from the wire
    VAR(u8, ciphertext, "n");  // AES-256-GCM over struct PhotonEncryptedDatagramInner. Key = the 32 raw secret1 bytes
    VAR(u8, tag, 16);          // GCM tag. AAD = header(7) ‖ nonce(12) (SessionGcmCipher, default GcmAadMode::HeaderAndNonce)
};
```

Variants that are only configurable: `GcmAadMode::HeaderOnly`
(`crates/photon-realtime/src/encryption.rs:147`) uses AAD = header(7). The lower-level
`photon_transport::crypto::GcmCipher` (`crates/photon-transport/src/crypto/datagram.rs:164`)
defaults to key = `secret1`, a random nonce per datagram and AAD = header. It can be
switched to `SHA-256(secret1)` (`GcmKeyDerivation::Sha256`) or to no AAD (`GcmAad::None`).

## Worked example

Vector V1 from `docs/protocol/photon-transport.md` §11: a **real capture**
(Albion Online server → client, published as `payload1` in AutoDruid/photon-parser
`internal/session/session_test.go`). It is decoded and re-encoded byte for byte by the test
`v1_ack_verify_connect` in `crates/photon-transport/src/datagram.rs:191`. One datagram
carries an Ack and a VerifyConnect.

```
00 00                     peer_id        0 (server side; not checked)
00                        flags          0x00 plain, no CRC
02                        command_count  2
16 28 80 6b               sent_time      0x1628806B
48 74 8c 42               challenge      0x48748C42 (must equal the client's)
-- command 1: Ack (struct CmdAck) --
01                        command_type   1 Ack
ff                        channel_id     0xFF control
00                        flags          0
00                        reserved       0 (server)
00 00 00 14               length         20
00 00 00 00               reliable_seq   0
00 00 00 01               acked_seq      1 (the client's Connect)
00 00 00 2e               acked_sent_time 46 (client sent_time of the Connect datagram)
-- command 2: VerifyConnect (struct CmdVerifyConnect) --
03                        command_type   3 VerifyConnect
ff                        channel_id     0xFF
01                        flags          1 reliable → client acks seq 0
00                        reserved       0
00 00 00 2c               length         44
00 00 00 00               reliable_seq   0
d7 a1                     peer_id        0xD7A1 (adopted; written in later headers)
04 b0                     mtu            1200
00 00 80 00               window_size    32768
00 00 00 02               channel_count  2
00 00 00 00               incoming_bw    0
00 00 00 00               outgoing_bw    0
00 00 13 88               throttle_int   5000
00 00 00 02               throttle_acc   2
00 00 00 02               throttle_dec   2
```

Second vector, also from a real capture (V4, AutoDruid `TestParseSessionv16`). The
test `v4_encrypted_event_header` (`crates/photon-transport/src/datagram.rs:276`) checks
only the command and message headers:

```
06 00 01 00 00 00 00 5e 00 00 00 12   SendReliable ch0 flags1 reserved0 length 94 seq 18
f3 84                                 PhotonMessageHeader: magic F3, type 0x84 = Event(4) | encrypted
f5 26 3e 06 …                         80-byte AES-CBC ciphertext (5 blocks) = 94 − 12 − 2
```

The Init bytes come from the **constructed** (not captured) vector V7, test
`v7_legacy_init` (`crates/photon-transport/src/message.rs:142`):
`f3 00 01 08 1e 41 08 0e 00` + `"LoadBalancing"` zero-padded to 32 bytes: magic, Init,
protocol 1.8, SDK 15<<1, lib 4.1.8.14.

## Implementation map

| Item | Location |
|------|----------|
| enum PhotonDatagramFlags | `crates/photon-transport/src/datagram.rs:10` |
| enum PhotonCommandType | `crates/photon-transport/src/command.rs:24` |
| enum PhotonCommandFlags | `crates/photon-transport/src/command.rs:19` |
| enum PhotonDisconnectReason | `crates/photon-transport/src/engine.rs:34` |
| enum PhotonMessageMagic | `crates/photon-transport/src/message.rs:7` |
| enum PhotonMessageType | `crates/photon-transport/src/message.rs:16` (also `crates/photon-proto/src/message.rs:218`) |
| enum InitSerializationProtocol | `crates/photon-transport/src/message.rs:72` |
| enum TransportEncryptionMode | `crates/photon-proto/src/codes.rs:330`, dispatch `crates/photon-realtime/src/encryption.rs:169` |
| struct PhotonPacketHeader | `crates/photon-transport/src/datagram.rs:26`; encode `:51`, decode `:104` |
| struct PhotonEncryptedDatagramHeader / PhotonEncryptedDatagramInner | `crates/photon-transport/src/datagram.rs:73` |
| struct PhotonCommandHeader | `crates/photon-transport/src/command.rs:251` |
| Command bodies (all types, struct Cmd*) | `crates/photon-transport/src/command.rs:150` (`CommandKind`); encode `:341`, decode `:387` |
| struct CmdConnect params | `crates/photon-transport/src/command.rs:59` |
| struct PhotonFragmentHeader | `crates/photon-transport/src/command.rs:133` |
| Fragment validation / reassembly | `crates/photon-transport/src/engine.rs:1179`, `:1205` |
| Sequencing, windows, dispatch | `crates/photon-transport/src/engine.rs:446`, `:1008`, `:1049` |
| Randomized sequence numbers | `crates/photon-transport/src/engine.rs:1025`, `crates/photon-transport/src/config.rs:18` |
| CRC | `crates/photon-transport/src/crc.rs:27` |
| struct PhotonMessageHeader | `crates/photon-transport/src/message.rs:41` |
| struct PhotonInitMessage | `crates/photon-transport/src/message.rs:105` |
| struct PhotonPayloadEncryptedMessage | `crates/photon-transport/src/crypto/mod.rs:20` |
| Diffie-Hellman | `crates/photon-transport/src/crypto/dh.rs:27` |
| struct PhotonExchangeKeysRequest / PhotonExchangeKeysResponse | `crates/photon-realtime/src/ops.rs:148`, `crates/photon-realtime/src/client.rs:925` |
| struct TransportEncryptionData | `crates/photon-realtime/src/encryption.rs:19` |
| struct PhotonCbcHmacEnvelope | `crates/photon-transport/src/crypto/datagram.rs:39` |
| struct PhotonGcmEnvelope | `crates/photon-realtime/src/encryption.rs:205`; alt `crates/photon-transport/src/crypto/datagram.rs:164` |
| Peer defaults (MTU, channels, timeouts) | `crates/photon-transport/src/config.rs:86` |

## Open questions

1. **GCM key, AAD and nonce are not confirmed against a VRChat capture.** OpenVRC
   follows `docs/protocol/client-behavior.md` §5.2: raw `secret1`, AAD = header‖nonce,
   and a session counter. `docs/protocol/photon-transport.md` §9.3 still lists the layout as TODO.
   `docs/protocol/photon-deep-transport.md` §6.2 says the nonce is "built from the channel +
   sequence counters", which contradicts the code (`crates/photon-realtime/src/encryption.rs:111`).
   Code wins.
2. `photon-deep-transport.md` §6.2 says `Secret1`/`Secret2` are "AES-GCM keys for the two
   directions". The code uses `secret1` as the single AES key (both directions) and
   `secret2` only as the CBC-mode HMAC key (`crates/photon-realtime/src/encryption.rs:171`).
3. `photon-deep-transport.md` §6.1 calls ExchangeKeys "op 250". The code sends it as
   InternalOperationRequest op **0** (`crates/photon-realtime/src/ops.rs:148`), which agrees with
   `photon-transport.md` §8.1.
4. Command types 17/18/19 (Ack2 family) and the feature flags appear only in
   `photon-deep-transport.md` §4.1. The code treats them as unknown commands
   (`crates/photon-transport/src/command.rs:446`). If a VRChat server negotiated Ack2, its
   acks would be ignored and reliable commands would time out. `TODO`: capture.
5. Code inconsistency: `photon-transport` accepts message magic `0xFD`
   (`crates/photon-transport/src/message.rs:63`), but `photon-proto`'s `Envelope::parse` rejects it
   (`crates/photon-proto/src/message.rs:286`). Meaning of `0xFD` is `TODO`.
6. Two different GCM defaults in code: `photon_transport::crypto::GcmCipher` uses AAD =
   header only and random nonces. `SessionGcmCipher` uses AAD = header‖nonce and a
   counter. Only the second is wired up by default. Its fragment length (1128) also
   differs from the trait default (1124). `TODO`: settle against a capture.
7. Randomized sequence numbers: `photon-transport.md` §9.3 says `highestReceivedAck` is
   adjusted too. The code does not track it (SPEC-GAP at `crates/photon-transport/src/engine.rs:1030`).
   Whether VRChat's Photon 5.1.17 applies randomization at all is uncertain.
8. EncryptionMode 12 is handled like 13 (`crates/photon-realtime/src/encryption.rs:177`), but
   `photon-proto` has no constant for it, and Realtime has it commented out.
9. Code is stricter than the decompile on fragment validation: number `>=` count is
   rejected (`photon-transport.md` §3 says `>`). It also requires
   `start + number == reliable_seq` and `count ≤ total_length`. Fine for spec-following
   servers; not checked against VRChat traffic.
10. InitResponse body layout: `TODO` (the client ignores it).
11. Command type 13 (`SendUnreliableProcessed`) semantics: `TODO`.
12. InitV3 (`0xF5` magic, `InitV3Flags`) and the HTTP-style token Init are not built by
    OpenVRC (`crates/photon-transport/src/message.rs:103` SPEC-GAP). Layouts are only in
    `docs/protocol/photon-transport.md` §6.
13. WebSocket/WSS framing is not implemented. VRChat's NameServer/Master legs reportedly use
    WSS (`photon-deep-transport.md` §7), while OpenVRC connects over UDP. `TODO`: confirm
    that VRChat's servers accept UDP for those legs.
14. Possible code bug: `Engine::fragment_length` and `Engine::budget` compute
    `mtu − 48` / `mtu − 12|16` with unchecked `usize` subtraction
    (`crates/photon-transport/src/engine.rs:421`, `:652`). A configured `mtu` below 48 would
    panic in debug builds and wrap in release builds. `PeerConfig.mtu` is not validated.
15. `photon-deep-transport.md` §2 cites `crates/photon-proto/src/codec.rs` for the `0xF3`
    magic. It is defined at `crates/photon-proto/src/message.rs:261`.
