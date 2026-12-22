# Photon UDP transport (eNet)

Photon's reliable-UDP layer, a modified eNet. It carries every Photon message
between a client and the Photon NameServer, Master and Game servers. This page covers
the datagram header (plain, CRC, encrypted), the 12-byte command header, every
command body, fragmentation, channel and sequence rules, the 2-byte `F3` message
header inside Send* payloads, the Init/InitResponse handshake, CRC, the two
datagram-encryption envelopes (CBC+HMAC, GCM), payload encryption, and the
Diffie-Hellman ExchangeKeys parameters.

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

[photon-transport.hpp](photon-transport.hpp) (namespace `photon_transport`) is the source of
truth: every enum and struct for this layer is defined there, with offsets, encodings,
provenance and status beside the fields, and it compiles as plain C++20. It is shown in full
under [Definitions](#definitions).

- Byte order: every multi-byte integer is **big-endian**, and every such member is marked
  `BE`. Fixed-size structs hold the raw wire bytes (byte-swap `BE` members on a little-endian
  host); structs with `std::vector`/`std::optional` members hold decoded values, in wire order.
- Command struct offsets count from the start of the command, so the common 12-byte
  `PhotonCommandHeader` is always 0x00..0x0B.
- Status markers: unmarked = confirmed; `[uncertain] <why>`; `TODO <what is missing>`;
  `[seen:N]` = observed in N captures; `NOT <hypothesis>: <how it was ruled out>`.

## Overview

```
UDP datagram
├─ plain   (flags 0x00):  PhotonPacketHeader(12) · Command × command_count
├─ CRC     (flags 0xCC):  PhotonPacketHeader(12 + 4-byte crc) · Command × command_count
└─ encrypted (flags 0x01): PhotonEncryptedDatagramHeader(7) · cipher envelope
                            └─ decrypts to PhotonEncryptedDatagramInner:
                               command_count · sent_time · Command × command_count
Command = PhotonCommandHeader(12) · type-specific extra header · payload
Send* payload (types 6, 7, 11, 14, or a reassembled 8/15 message)
  = PhotonMessageHeader(2: F3, type|0x80) · body   ← body: photon-messages.md
```

### Handshake sequence

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server
    C->>S: CONNECT<br/>peerId −1 · ch FF · flags 1 · seq 1 · ConnectParams (32 B)
    S->>C: ACK(seq 1) + VERIFYCONNECT<br/>ch FF · peerId N · echoed params
    C->>S: ACK(VerifyConnect) + SENDRELIABLE<br/>ch 0 · seq 1 · Init "F3 00 …"
    Note over C: randomized sequence numbers, if enabled,<br/>are applied after the Init is queued
    S->>C: ACK + SENDRELIABLE<br/>ch 0 · "F3 01 …" InitResponse
    Note over C,S: session established
    C->>S: ACK + SERVERTIME (ch FF)
    Note over C,S: then optional ExchangeKeys (F3 06, op 0), Authenticate, …<br/>datagram encryption: the client switches only<br/>after the server's first 0x01 datagram
```

### Channels and sequencing

- Channel ids `0..channel_count-1` (default 2) are application channels; `0xFF` is the
  control channel used by Connect, Disconnect, Ping and ServerTime.
- Each channel has its own reliable, reliable-unsequenced and unreliable counters; the
  unsequenced group number (type 11) is **per peer**. Which counter each command uses is on
  the `reliable_seq` / extra-header members of the `Cmd*` structs.
- Receive order: reliable sequenced messages strictly in order; unreliable sequenced messages
  once the reliable stream has caught up with them; reliable-unsequenced and unsequenced
  messages on arrival, with duplicate filtering.
- Every incoming command with the reliable flag set is acked, including duplicates, echoing
  the `sent_time` of the datagram that carried it. Acks go first in the next outgoing
  datagram, then resends, then a Ping if one is due, then each channel's queues.
- Randomized sequence numbers (EncryptionMode 11, and 12/13 when enabled) shift the
  counters after VerifyConnect; the rule is on `TransportEncryptionMode`.

API delivery classes and the commands they produce:

| Delivery | Command type (fits) | Command type (needs fragmenting) | Flags |
|----------|--------------------|----------------------------------|------:|
| Reliable | 6 SendReliable | 8 SendFragment | 1 |
| Unreliable | 7 SendUnreliable | 8 SendFragment (sent **reliably**) | 0 (1 if fragmented) |
| Unsequenced | 11 SendUnsequenced | 15 SendFragmentUnsequenced (reliable) | 2 (3 if fragmented) |
| ReliableUnsequenced | 14 SendReliableUnsequenced | 15 SendFragmentUnsequenced | 3 |

### Fragmentation and reassembly

A message longer than the fragment length is split into slices; each slice is its own
reliable command with its own reliable seq, and carries a `PhotonFragmentHeader` that says
where it belongs. The receiver validates each fragment, collects all slices into a buffer
of the message's total length, then delivers it: type 8 in reliable order, type 15 as soon
as it is complete. Fragment lengths per cipher and the exact validation rules are on
`PhotonFragmentHeader`.

### CRC and encryption

CRC (`flags == 0xCC`, off by default) is a 4-byte field at datagram offset 12; the algorithm
with all parameters and its check value is on `PhotonPacketHeader::crc`. Payload encryption
(per message, after a Diffie-Hellman ExchangeKeys) and datagram encryption (whole datagram,
CBC+HMAC or GCM, selected by `TransportEncryptionMode`) are described on
`PhotonPayloadEncryptedMessage`, `PhotonExchangeKeysRequest`, `PhotonCbcHmacEnvelope` and
`PhotonGcmEnvelope`.

### WebSocket (WSS) transport

According to `docs/protocol/photon-transport.md` §10.2 (decompiled client), each WS
binary message carries one bare `F3 <type> body` message. On WS
there are no eNet datagram or command headers, no CRC, no datagram encryption, and
no Init unless a token is used. Status: uncertain.

## Definitions

```cpp
--8<-- "docs/formats/photon-transport.hpp"
```

## Open questions

1. **GCM key, AAD and nonce are not confirmed against a VRChat capture.** The header
   follows `docs/protocol/client-behavior.md` §5.2: raw `secret1`, AAD = header‖nonce,
   and a session counter. `docs/protocol/photon-transport.md` §9.3 still lists the layout as TODO.
   `docs/protocol/photon-deep-transport.md` §6.2 says the nonce is "built from the channel +
   sequence counters", which contradicts `client-behavior.md` §5.2.
2. `photon-deep-transport.md` §6.2 says `Secret1`/`Secret2` are "AES-GCM keys for the two
   directions". The header treats `secret1` as the single AES key (both directions) and
   `secret2` only as the CBC-mode HMAC key.
3. `photon-deep-transport.md` §6.1 calls ExchangeKeys "op 250". The header gives it as
   InternalOperationRequest op **0**, which agrees with `photon-transport.md` §8.1.
4. Command types 17/18/19 (Ack2 family) and the feature flags appear only in
   `photon-deep-transport.md` §4.1. The header treats them as unknown commands. If a VRChat
   server negotiated Ack2, a client that ignores these acks would see its reliable commands
   time out. `TODO`: capture.
5. Meaning of message magic `0xFD` is `TODO`.
6. Randomized sequence numbers: `photon-transport.md` §9.3 says `highestReceivedAck` is
   adjusted too; the header does not cover that (SPEC-GAP). Whether VRChat's Photon 5.1.17
   applies randomization at all is uncertain.
7. EncryptionMode 12 is assumed to behave like 13, but there is no confirmed constant for
   it, and Photon Realtime has it commented out.
8. The fragment validation on `PhotonFragmentHeader` is stricter than the decompile: number
   `>=` count is rejected (`photon-transport.md` §3 says `>`). It also requires
   `start + number == reliable_seq` and `count ≤ total_length`. Fine for spec-following
   servers; not checked against VRChat traffic.
9. InitResponse body layout: `TODO` (the client ignores it).
10. Command type 13 (`SendUnreliableProcessed`) semantics: `TODO`.
11. InitV3 (`0xF5` magic, `InitV3Flags`) and the HTTP-style token Init are not specified on
    this page (SPEC-GAP). Layouts are only in `docs/protocol/photon-transport.md` §6.
12. WebSocket/WSS framing is not specified on this page. VRChat's NameServer/Master legs
    reportedly use WSS (`photon-deep-transport.md` §7). `TODO`: confirm that VRChat's
    servers accept UDP for those legs.
13. The legacy Init (`PhotonInitMessage`) has no real example bytes: the only vector
    (`photon-transport.md` §11 V7) is constructed, so the header has no example for it.
    `TODO`: a captured Init. The same holds for `CmdConnect` (V5) and the CRC datagram (V6).
