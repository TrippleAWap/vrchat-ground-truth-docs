# Photon wire reference — 2026-12-06

Authoritative Photon transport/serialization structure, extracted from the **readable
`PhotonClient` assembly** in the de-obfuscated mobile decompile
(`…/com.vrchat.mobile_v2026.4.10100-decrypted/decompiled/src/PhotonClient/Photon/Client/`),
plus an **empirical in-world op/event inventory** from decrypted retail game-server
captures (`.analysis/retail_photon*.jsonl`, `retail_raw.jsonl`, `retail_gs_seq_*.jsonl`
— taps on `egencrypt2`/`egdecrypt2`, which only load on the game-server connection).

VRChat ships the modern **`Photon.Client`** library (not classic
`ExitGames.Client.Photon` + `Photon.Realtime`). The transport/serialization layer is
readable; VRChat's own op/event/param **code numbers are inlined byte literals in
BeeByte-obfuscated code** (no named `EventCode`/`OperationCode`/`ParameterCode`
classes exist in this build), so those numbers come from RE, not from the dump.

## Message framing

`F3 <msgType> <body>` (MAGIC = `0xF3`). `msgType` is `EgMessageType`:

| val | EgMessageType            | val | EgMessageType              |
|----:|--------------------------|----:|----------------------------|
| 0   | Init                     | 5   | DisconnectReason           |
| 1   | InitResponse             | 6   | InternalOperationRequest   |
| 2   | Operation (OpRequest)    | 7   | InternalOperationResponse  |
| 3   | OperationResponse        | 8   | Message                    |
| 4   | Event                    | 9   | RawMessage                 |

(openvrc uses 2/3/4 — matches.)

## Message structures (`Photon.Client`)

- **OperationRequest**: `byte OperationCode`, `ParameterDictionary Parameters`.
- **OperationResponse**: `byte OperationCode`, `short ReturnCode`, `string DebugMessage`,
  `ParameterDictionary Parameters`. (ReturnCode is the BE int16 — e.g. the `32752`
  op226 reject rides here, with DebugMessage = `""`.)
- **EventData**: `byte Code`, `ParameterDictionary Parameters`, `byte SenderKey`,
  `byte CustomDataKey`. (Sender actor-nr and custom data ride as params keyed by
  SenderKey/CustomDataKey.)

## Protocol18 `GpType` (serialization type codes)

```
Unknown=0  Boolean=2  Byte=3  Short=4  Float=5  Double=6  String=7  Null=8
CompressedInt=9  CompressedLong=10  Int1=11  Int1_=12  Int2=13  Int2_=14
L1=15  L1_=16  L2=17  L2_=18  Custom=19  Dictionary=20  Hashtable=21
ObjectArray=23  OperationRequest=24  OperationResponse=25  EventData=26
BooleanFalse=27  BooleanTrue=28  ShortZero=29  IntZero=30  LongZero=31
FloatZero=32  DoubleZero=33  ByteZero=34  CustomTypeSlim=128
```
Array variants use the `0x40` array-bit convention (BooleanArray `0x42`, ByteArray
`0x43`, … CustomTypeArray `0x53`, DictionaryArray `0x54`, HashtableArray `0x55`).
**openvrc `crates/photon-proto/src/protocol18.rs` matches this table exactly** — the
scalar, zero-optimized, compressed-varint, and array codes are all present.

## Other transport enums

- **ConnectionProtocol**: Udp=0, Tcp=1, WebSocket=4, WebSocketSecure=5.
  (VRChat: NameServer+Master = WebSocketSecure/443; GameServer = Udp/27001-2.)
- **DeliveryMode**: Unreliable=0, Reliable=1, UnreliableUnsequenced=2, ReliableUnsequenced=3.
- **StatusCode**: Connect=1024, Disconnect=1025, …, EncryptionEstablished=1048,
  EncryptionFailedToEstablish=1049 (full list in `StatusCode.cs`).
- **PhotonCodes** (Init sub-keys): ClientKey, ModeKey, ServerKey, InitEncryption, Ping.

## Empirical in-world inventory (real retail capture, game-server channel)

Decrypted frames observed (counts aggregated across captures):

| msgType           | code | dir | count | meaning (openvrc name)                         |
|-------------------|-----:|-----|------:|------------------------------------------------|
| OperationRequest  | 226  | OUT | 4     | JoinGame (`OperationCode::JOIN_GAME`)          |
| OperationRequest  | 253  | OUT | 810   | RaiseEvent (`OperationCode::RAISE_EVENT`) — bulk real-time sync |
| OperationResponse | 226  | IN  | 4     | JoinGame response                              |
| OperationResponse | 231  | IN  | 4     | AuthenticateOnce response (per-server token handshake) |
| Event             | 24   | IN  | 1     | SnapshotIn                                     |
| Event             | 33   | IN  | 2     | Moderation                                     |
| Event             | 35   | IN  | 295   | RateLimitUpdate                                |
| Event             | 42   | IN  | 1     | UserState                                      |
| Event             | 60   | IN  | 1     | PhysBonesPermissions                           |
| Event             | 66   | IN  | 168   | **AntiCheat** (in-world only — see EAC_NEXT_STEPS pt8#2) |
| Event             | 73   | IN  | 1     | PrivateAvatarToken                             |
| Event             | 226  | IN  | 2     | (actor join broadcast)                         |
| Event             | 253  | IN  | 4     | (raised-event echo / properties)               |

**openvrc `crates/vrc-net/src/events.rs` recognizes every observed event code** (and a
fuller map: VOICE, RPC, UDON scene/player sync, MOVEMENT, AVATAR_PARAMETERS, PICKUP,
CHATBOX, etc.), and `codes.rs` defines all observed ops. No blind spots in the observed
set. The VRChat-specific **inner** event layer (the second byte inside op253 RaiseEvent
payloads: VOICE=1, RPC=6, UDON_PLAYER_SYNC=11, MOVEMENT=12, …) is in `events.rs` too.

## Takeaway

The Photon wire contract (framing, types, message shapes, transport enums) is fully
pinned and openvrc already implements it faithfully. The only parts not expressible as a
"dump" are VRChat's inlined code numbers, which are RE-sourced in `codes.rs`/`events.rs`
and validate cleanly against real traffic here. Nothing on this layer is the op226
blocker — see `docs/EAC_NEXT_STEPS.md` for the EAC/AuthCookie gate.

## Event 66 — the EAC anti-cheat message loop (decoded both directions)

Decoded from `.analysis` game-server captures with openvrc's own Protocol18 decoder
(`cargo run -p photon-proto --example decode226 -- <hex>`). This is the in-world
EOS AntiCheat `ReceiveMessageFromServer` / `MessageToServer` loop, transported as
Photon messages. It is **post-join** (only flows once in a room) — not the op226 gate
(see EAC_NEXT_STEPS pt8#2) — but this is the exact wire format a future in-world
ride-along would have to relay.

- **Server → client (`ReceiveMessageFromServer`)** = **Event, code 66**:
  ```
  F3 04 42 <nparam> | 245(0xF5): byte[N] | <2nd param>
  ```
  `nparam`=2 observed. Param **245** (DATA/CustomEventContent) = opaque EOS AntiCheat
  blob, length a Protocol18 varuint (observed N = 24, 48, 512). The 2nd param is
  truncated in the capture (all event-66 IN snips are capped at 24 bytes — see caveat).

- **Client → server (`MessageToServer`)** = **OperationRequest op253 (RaiseEvent)**:
  ```
  F3 02 FD 02 | 244(0xF4): Byte(66) | 245(0xF5): byte[N]
  ```
  i.e. `RaiseEvent(EventCode=66, Data=byte[])`, default receiver (server). Param 244 =
  RaiseEvent's event-code key, 245 = the message blob. Fully captured (OUT op253 snips
  are 320 / 8000 bytes). Frame length = 34 bytes for a 24-byte blob; paramCount is
  authoritatively 2 (any trailing bytes in the window are the next buffered frame — one
  such tail is a base64url token, not part of this frame).

- **Inner EOS AntiCheat envelope** (first bytes of the param-245 blob, both directions):
  ```
  02 00 <len> 00 19 58 00 00 00 00 00 00  <8-byte nonce/MAC> ...
  ```
  `02 00` = version, `<len>` varies (0x03/07/0b/13/23/47…), `19 58` = constant magic,
  then six zero bytes and an 8-byte counter/MAC. Full semantics need the EOS AntiCheat
  message spec; treat the blob as opaque and relay verbatim.

**openvrc status:** drops this loop — `crates/vrc-net/src/events.rs:393` maps event 66 to
`Ignored (payload discarded)`, and `eac_proxy` never pumps MessageToServer. Harmless for
reaching op226 (post-join), but required for staying in a room long-term.

### Capture caveat / how to get the rest
The event-66 **IN** frames are truncated at a 24-byte tap window, so the full
`ReceiveMessageFromServer` blob and its 2nd param aren't in the current data. To finish:
re-tap `egdecrypt2` with a larger window (≥1 KB) during a live in-world session and
re-run the decoder. The **OUT** direction is already complete.
