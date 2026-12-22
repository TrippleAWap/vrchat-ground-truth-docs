# Photon messages and LoadBalancing codes

Photon message bodies (the bytes after the `F3 <type>` envelope inside a transport
command payload) and every Photon Realtime / LoadBalancing code table:
operation, parameter, event and return codes, property keys, option enums, and the
parameter set of each operation and event the client sends or reads. It sits between
[`photon-transport.md`](photon-transport.md) (eNet/WebSocket commands, Init, datagram
encryption) and [`photon-serialization.md`](photon-serialization.md) (Protocol16/18 typed
values). Out of scope here: VRChat application events raised through RaiseEvent (codes
1..202 in param 244 and their param 245 payloads; see [`vrchat-events.md`](vrchat-events.md)
and [`vrchat-movement.md`](vrchat-movement.md)), and EasyAntiCheat/EOS internals.

## Conventions

The header [photon-messages.hpp](photon-messages.hpp) (namespace `photon_msg`) is the
source of truth; this page only explains it. Byte order: Protocol18 (VRChat's protocol)
is little-endian, counts and lengths are varuint32; Protocol16 differences are marked
`BE` on the field. Parameter sets (`Op*Params`, `Ev*Params`, `*ResponseParams`) are
decoded views of a ParameterTable: each member's comment gives the parameter key and
value type, and `std::optional` marks keys that can be absent. `R4` / `R5` = Photon
Realtime 4 / 5 (`through R4`, `since R5`).

Status markers in comments: unmarked = confirmed; `[uncertain] <why>`; `TODO <what is
missing>`; `[seen:N]` = observed in N captures; `NOT <hypothesis>: <how ruled out>`.

## Overview

```
transport command payload  (photon-transport.md)
└─ F3 | type (bit7 = encrypted) | body           PhotonEnvelope; type = photon_transport::PhotonMessageType
   ├─ 2 Operation / 6 InternalOperationRequest   PhotonOperationRequest
   │     u8 opCode | ParameterTable                 PhotonOperationCode
   ├─ 3 OperationResponse / 7 Internal...        PhotonOperationResponse
   │     u8 opCode | i16 returnCode | debugMsg | ParameterTable   PhotonErrorCode
   ├─ 4 Event                                    PhotonEventData
   │     u8 eventCode | ParameterTable              PhotonEventCode
   ├─ 5 DisconnectReason                         PhotonDisconnectMessage
   └─ 0,1,8,9 Init/InitResponse/Message/RawMessage  raw bytes (photon-transport.md)

ParameterTable = u8 count | count × PhotonParameter (u8 key = PhotonParameterCode, typed value)
```

VRChat session flow:

```mermaid
flowchart TB
    NS["<b>NameServer</b><br/>[Internal op 0 ExchangeKeys]<br/>→ op 231 AuthenticateOnce (full form)"]
    MS["<b>Master</b><br/>token via Init (or op 231 {221})<br/>→ op 226 JoinGame #1 {255, 215}"]
    GS["<b>GameServer</b><br/>token via Init (or op 231 {221})<br/>→ op 226 JoinGame #2 (8 params)"]
    R["<b>In room</b><br/>op 253 RaiseEvent (VRChat events)<br/>ev 255 / 254 / 253 · op 254 Leave"]
    NS --> MS --> GS --> R
```

Which parameter set goes with which message:

| Message | Parameter set |
|---|---|
| internal op 0 ExchangeKeys | `OpExchangeKeysParams` |
| op 230 / 231, full form (NameServer) | `OpAuthenticateParams` |
| op 230 / 231, token shortcut (Master, GameServer) | `OpAuthenticateTokenParams` |
| response 230 / 231 | `AuthResponseParams` |
| op 218 / 220 / 229 | `OpServerSettingsParams`, `OpGetRegionsParams`, `OpJoinLobbyParams` |
| op 226 / 227 / 225 | `OpJoinGameParams`, `OpCreateGameParams`, `OpJoinRandomGameParams` (room options: `RoomOptionsParams`) |
| response 226 / 227 | Master: `GameServerTicketParams`; GameServer: `JoinResponseParams` |
| op 254 / 253 / 252 / 248 / 222 | `OpLeaveParams`, `OpRaiseEventParams`, `OpSetPropertiesParams`, `OpChangeGroupsParams`, `OpFindFriendsParams` |
| events 255 / 254 / 253 / 251 / 223 / 226 / 224 | `EvJoinParams`, `EvLeaveParams`, `EvPropertiesChangedParams`, `EvErrorInfoParams`, `EvAuthEventParams`, `EvAppStatsParams`, `EvLobbyStatsParams` |

The header's top comment lists which Protocol18 type codes each parameter value type
accepts (for example `Boolean` = 27 / 28, and 2 on read). Hashtable, Dictionary and
"any" values are kept as raw typed values; their encodings are in
[`photon-serialization.md`](photon-serialization.md).

## Definitions

```cpp
--8<-- "docs/formats/photon-messages.hpp"
```

## Open questions

- `PropertyTypeFlag` (LoadBalancing `None/Game/Actor/GameAndActor`) has no known numeric
  values in these docs; TODO.
- `docs/protocol/photon-codes-reference.md` §2 says the OperationResponse `returnCode` is
  `i16 BE`; the header gives it as little-endian in Protocol18, consistent with
  `docs/protocol/photon-serialization.md` §3.8. Every captured code so far is 0, which does
  not distinguish.
- `PhotonDisconnectMessage.code` endianness in Protocol18 is uncertain (the only source
  reads BE; the header assumes LE).
- The header types key 221 of the auth response as `String` (matching the NameServer
  capture), but `docs/protocol/photon-deep-events.md` §3 describes the retail GameServer
  op 231 response's 221 as binary, "not a UTF-8 string". Needs a capture check.
- Key 223 `Int(0)` in the VRChat GameServer op 231 response: meaning unknown (Position?).
- `PhotonEncryptionMode` defines only 0, 10, 13; names for modes 11 and 12 are TODO
  (commented out in R5; see [`photon-transport.md`](photon-transport.md)).
- VRChat custom GameProperties keys 3..7 and the obfuscated `"Active"` enum value: TODO
  (document in [`vrchat-events.md`](vrchat-events.md) once known).
- Exact current `AppVersion` (220) string VRChat sends: TODO.
- What the Master answers to VRChat JoinGame #1 beyond 230/255: TODO.
- Whether keys 191, 201 and 200 are always present in `JoinResponseParams` or only sent by
  VRChat's GameServer: TODO.
- `PhotonMessageType` 8 Message / 9 RawMessage and Init bodies: TODO (raw pass-through).
- Types of params 194, 190, 189, 188 and parameters of event 220 CommandEvent: TODO.
- ChangeGroups empty-array = "all groups" semantic is uncertain.
- GetRegions, JoinRandomGame, FindFriends, AppStats and LobbyStats layouts come from
  `docs/protocol/photon-serialization.md` only; not checked against a capture.
