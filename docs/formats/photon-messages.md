# Photon messages and LoadBalancing codes

Photon message bodies (the bytes after the `F3 <type>` envelope inside a transport
command payload) and every Photon Realtime / LoadBalancing code table OpenVRC knows:
operation, parameter, event and return codes, property keys, option enums, and the
parameter set of each operation and event the client sends or reads. It sits between
[`photon-transport.md`](photon-transport.md) (eNet/WebSocket commands, Init, datagram
encryption) and [`photon-serialization.md`](photon-serialization.md) (Protocol16/18 typed
values). Out of scope here: VRChat application events raised through RaiseEvent (codes
1..202 in param 244 and their param 245 payloads; see [`vrchat-events.md`](vrchat-events.md)
and [`vrchat-movement.md`](vrchat-movement.md)), and EasyAntiCheat/EOS internals.

## Conventions

Protocol18 (VRChat's protocol): multi-byte scalars little-endian, counts and lengths are
varuint32, strings are varuint32 length + UTF-8 ([`photon-serialization.md`](photon-serialization.md)).
Message headers use fixed `u8` codes and an `i16` return code (LE in Protocol18, BE in
Protocol16). No alignment. Codes are decimal; flag values are hex.

Definitions are compilable C++20 written against
[`include/format_prelude.hpp`](include/format_prelude.hpp): byte order is in the type name
(`lei16` = little-endian `i16`), structs are packed, a member comment starting with a hex
offset (`// 0x01`) and `// size: N` are checked by `static_assert`, and `VAR(type, name,
count-or-condition)` marks a variable-size or conditional member (it emits nothing, so a
struct containing one documents wire order). Enumerators that share a value are aliases
(Photon reuses codes with operation-dependent names). Status: unmarked = confirmed;
`[uncertain]` and `TODO` are marked inline. `R4` / `R5` = only in Photon Realtime 4 / 5.

Parameter sets (`Op*Params`, `Ev*Params`, `*ResponseParams`, …) are not fixed layouts: each
member is one entry of the ParameterTable, written
`VAR(<Protocol18 value type>, <name>, "param <code>, <required/optional/condition>")`.
OpenVRC writes keys in the order the official `LoadBalancingPeer` inserts them, and members
are listed in that order (the table is semantically unordered). Value type names are the
`Value` variants: `Byte` (3 / 34 ByteZero), `Boolean` (27 false / 28 true; 2 is accepted on
read), `Int` (any of 9 CompressedInt, 11/12 Int1, 13/14 Int2, 30 IntZero), `Short`, `String`
(7), `ByteArray` (0x43), `IntArray` (0x49), `StringArray` (0x47), `ObjectArray` (23),
`Hashtable` (21), `Dictionary` (20), `any`; `A | B` = either type.

## Overview

```
transport command payload  (photon-transport.md)
└─ F3 | type (bit7 = encrypted) | body           struct PhotonEnvelope, enum PhotonMessageType
   ├─ 2 Operation / 6 InternalOperationRequest   struct PhotonOperationRequest
   │     u8 opCode | ParameterTable                 enum PhotonOperationCode
   ├─ 3 OperationResponse / 7 Internal...        struct PhotonOperationResponse
   │     u8 opCode | i16 returnCode | debugMsg | ParameterTable   enum PhotonErrorCode
   ├─ 4 Event                                    struct PhotonEventData
   │     u8 eventCode | ParameterTable              enum PhotonEventCode
   ├─ 5 DisconnectReason                         struct PhotonDisconnectMessage
   └─ 0,1,8,9 Init/InitResponse/Message/RawMessage  raw bytes (photon-transport.md)

ParameterTable = u8 count | count × struct PhotonParameter (u8 key = enum PhotonParameterCode, value)
```

VRChat session, as OpenVRC drives it (`crates/photon-realtime/src/client.rs`):

```
NameServer : [Internal op 0 ExchangeKeys] → op 231 AuthenticateOnce (full form)
Master     : token via Init (or op 231 {221}) → op 226 JoinGame #1 {255, 215}
GameServer : token via Init (or op 231 {221}) → op 226 JoinGame #2 (8 params)
in room    : op 253 RaiseEvent (VRChat events) / ev 255, 254, 253 / op 254 Leave
```

## Enums

The low 7 bits of envelope byte 1 are `enum PhotonMessageType`, defined once in
[`photon-transport.md`](photon-transport.md) (codes 0..9; 10..127 are rejected as
`UnknownMessageType` by `crates/photon-proto/src/message.rs:218`). Bodies on this page:
2 Operation → struct PhotonOperationRequest, 3 OperationResponse → struct
PhotonOperationResponse, 4 Event → struct PhotonEventData, 5 DisconnectReason → struct
PhotonDisconnectMessage, 6/7 InternalOperation* → same bodies as 2/3. Init (0/1),
Message (8) and RawMessage (9) are passed through raw.

### enum PhotonEnvelopeFlag
Flags (bitmask) on envelope byte 1. Source: `crates/photon-proto/src/message.rs:263`.

```cpp
enum class PhotonEnvelopeFlag : u8 {
    Encrypted = 0x80, // body is payload-encrypted (e.g. 0x83 = encrypted OperationResponse);
                      // decrypt before decoding (photon-transport.md)
};
```

### enum PhotonOperationCode
Source: `crates/photon-proto/src/codes.rs:9`.

```cpp
enum class PhotonOperationCode : u8 {
    Join                      = 255, // R4 only: legacy Lite join, removed in R5
    Leave                     = 254, // leave the room; struct OpLeaveParams
    RaiseEvent                = 253, // send an event to the room; struct OpRaiseEventParams. All VRChat gameplay traffic
    SetProperties             = 252, // set actor or room properties; struct OpSetPropertiesParams
    GetProperties             = 251, // get properties; not built by OpenVRC
    ExchangeKeysForEncryption = 250, // R4 only: key exchange. OpenVRC uses internal op 0 instead (struct OpExchangeKeysParams)
    ChangeGroups              = 248, // change interest groups; struct OpChangeGroupsParams
    AuthenticateOnce          = 231, // authenticate once on the NameServer, token reused; struct OpAuthenticateParams. VRChat uses this
    Authenticate              = 230, // authenticate on every server; struct OpAuthenticateParams
    JoinLobby                 = 229, // struct OpJoinLobbyParams
    LeaveLobby                = 228, // no parameters; not built by OpenVRC
    CreateGame                = 227, // struct OpCreateGameParams
    JoinGame                  = 226, // struct OpJoinGameParams. VRChat's room join (sent twice: Master, then GameServer)
    JoinRandomGame            = 225, // also JoinRandomOrCreate; struct OpJoinRandomGameParams. Not built by OpenVRC
    FindFriends               = 222, // struct OpFindFriendsParams; not built by OpenVRC
    GetLobbyStats             = 221, // lobby statistics; not built by OpenVRC
    GetRegions                = 220, // region list; struct OpGetRegionsParams. Not built by OpenVRC
    WebRpc                    = 219, // R4 only
    ServerSettings            = 218, // struct OpServerSettingsParams
    GetGameList               = 217, // SQL-lobby game list; not built by OpenVRC
};
```

### enum PhotonParameterCode
Several codes carry more than one name (aliases share the value); the meaning depends on
the operation. Value type in parentheses. Source: `crates/photon-proto/src/codes.rs:56`.

```cpp
enum class PhotonParameterCode : u8 {
    RoomName                   = 255, // String. VRChat: full location string
    ActorNr                    = 254, // Int; also the event sender key
    TargetActorNr              = 253, // Int, target actor of PropertiesChanged (0 = room)
    ActorList                  = 252, // IntArray, actor list / RaiseEvent target actors
    Properties                 = 251, // Hashtable; also create-room GameProperties in JoinRandomOrCreate
    Broadcast                  = 250, // Boolean, broadcast property change
    PlayerProperties           = 249, // Hashtable (in join responses actorNr -> Hashtable)
    GameProperties             = 248, // Hashtable, room properties; keys PhotonGamePropertyKey + custom
    Cache                      = 247, // Byte, PhotonEventCaching
    ReceiverGroup              = 246, // Byte, PhotonReceiverGroup
    Data                       = 245, // any: event content / custom-auth response data
    CustomEventContent         = 245, //   alias of Data
    Code                       = 244, // Byte, RaiseEvent event code
    CleanupCacheOnLeave        = 241, // Boolean
    Group                      = 240, // Byte, interest group
    Remove                     = 239, // ByteArray (ChangeGroups)
    PublishUserId              = 239, //   alias: Boolean room option
    Add                        = 238, // ByteArray (ChangeGroups)
    ExpectedUsers              = 238, //   alias: StringArray on room entry
    SuppressRoomEvents         = 237, // Boolean
    EmptyRoomTTL               = 236, // Int, ms
    PlayerTTL                  = 235, // Int, ms; -1 = forever
    EventForward               = 234, // Byte, PhotonWebFlags
    IsInactive                 = 233, // Boolean
    IsComingBack               = 233, //   alias of IsInactive
    CheckUserOnJoin            = 232, // Boolean
    ExpectedValues             = 231, // Hashtable, CAS expected properties
    Address                    = 230, // String, next server address (StringArray in GetRegions)
    PeerCount                  = 229, // Int / IntArray
    GameCount                  = 228, // Int / IntArray
    MasterPeerCount            = 227, // Int
    UserId                     = 225, // String
    ApplicationId              = 224, // String, AppId
    Position                   = 223, // Int
    MatchMakingType            = 223, //   alias: Byte, PhotonMatchmakingMode
    GameList                   = 222, // Hashtable, room name -> props
    Secret                     = 221, // String in code; auth token. R4 name
    Token                      = 221, //   alias: R5 name of Secret
    AppVersion                 = 220, // String
    Info                       = 218, // String, ErrorInfo text
    ClientAuthenticationType   = 217, // Byte, PhotonCustomAuthenticationType
    ClientAuthenticationParams = 216, // String, custom-auth URL query string
    JoinMode                   = 215, // Byte, PhotonJoinMode
    ClientAuthenticationData   = 214, // String | ByteArray | Dictionary, custom-auth POST body
    LobbyName                  = 213, // String
    LobbyType                  = 212, // Byte, PhotonLobbyType
    LobbyStats                 = 211, // Boolean (request) / stats data
    Region                     = 210, // String / StringArray
    AzureNodeInfo              = 210, //   alias, R4
    UriPath                    = 209, //
    AzureLocalNodeId           = 209, //   alias, R4
    WebRpcParameters           = 208, //
    AzureMasterNodeId          = 208, //   alias, R4
    WebRpcReturnCode           = 207, // WebRpc
    WebRpcReturnMessage        = 206, // WebRpc
    CacheSliceIndex            = 205, // Int
    Plugins                    = 204, // StringArray
    MasterClientId             = 203, // Int
    NickName                   = 202, // String
    PluginName                 = 201, // String. VRChat GameServer answers "Network"
    PluginVersion              = 200, // String. VRChat: "1"
    Cluster                    = 196, // String
    ExpectedProtocol           = 195, // Byte, PhotonConnectionProtocol
    CustomInitData             = 194, // [uncertain] type TODO
    EncryptionMode             = 193, // Byte, PhotonEncryptionMode
    EncryptionData             = 192, // Dictionary<byte,object>, keys PhotonEncryptionDataParameters
    RoomOptionFlags            = 191, // Int, PhotonRoomOptionFlags
    Ticket                     = 190, // R5; [uncertain] type TODO
    MatchmakingGroupId         = 189, // R5; [uncertain] type TODO
    AllowRepeats               = 188, // R5; [uncertain] type TODO
    FindFriendsOptions         = 2,   // Int, op 222 request
    FindFriendsResponseRoomIdList = 2, //  alias: StringArray, op 222 response
    FindFriendsRequestList     = 1,   // StringArray, op 222 request; also ExchangeKeys public key (internal op 0)
    FindFriendsResponseOnlineList = 1, //  alias: op 222 response
    ReceiveLobbyStats          = 0,   // Boolean, ServerSettings (218) receiveLobbyStats
};
```

### enum PhotonEventCode
LoadBalancing (server) events only; VRChat events are in
[`vrchat-events.md`](vrchat-events.md). Source: `crates/photon-proto/src/codes.rs:144`.

```cpp
enum class PhotonEventCode : u8 {
    Join              = 255, // actor joined; struct EvJoinParams
    Leave             = 254, // actor left; struct EvLeaveParams
    PropertiesChanged = 253, // struct EvPropertiesChangedParams
    SetProperties     = 253, //   alias of PropertiesChanged
    ErrorInfo         = 251, // server error text; struct EvErrorInfoParams
    CacheSliceChanged = 250, // not read by OpenVRC
    GameList          = 230, // lobby game list (param 222 GameList); not read by OpenVRC
    GameListUpdate    = 229, // lobby game list delta (param 222); not read by OpenVRC
    QueueState        = 228, // not read by OpenVRC
    Match             = 227, // not read by OpenVRC
    AppStats          = 226, // application statistics; struct EvAppStatsParams
    LobbyStats        = 224, // lobby statistics; struct EvLobbyStatsParams
    AuthEvent         = 223, // token refresh; struct EvAuthEventParams
    CommandEvent      = 220, // R5 only; parameters TODO
    AzureNodeInfo     = 210, // R4 only
};
```

### enum PhotonErrorCode
OperationResponse `return_code` (also called ReturnCode). Source: `crates/photon-proto/src/codes.rs:169`.

```cpp
enum class PhotonErrorCode : i16 {
    Ok                                = 0,     // success
    InternalServerError               = -1,
    InvalidOperation                  = -2,
    InvalidOperationCode              = -2,    //   alias of InvalidOperation
    OperationNotAllowedInCurrentState = -3,
    InvalidAuthentication             = 32767, // 0x7FFF. Bad AppId/token; also GetRegions failure
    GameIdAlreadyExists               = 32766,
    GameFull                          = 32765,
    GameClosed                        = 32764,
    AlreadyMatched                    = 32763,
    ServerFull                        = 32762,
    UserBlocked                       = 32761,
    NoRandomMatchFound                = 32760,
    // 32759: TODO undefined in all sources (gap in the sequence)
    GameDoesNotExist                  = 32758,
    MaxCcuReached                     = 32757,
    InvalidRegion                     = 32756,
    CustomAuthenticationFailed        = 32755, // custom-auth webhook rejected op 230/231
    // 32754: TODO undefined in all sources (gap in the sequence)
    AuthenticationTicketExpired       = 32753, // 0x7FF1
    PluginReportedError               = 32752, // server plugin failed the op. VRChat's GameServer returns it to
                                               // op 226 JoinGame #2 when its join gate rejects, with an empty
                                               // debug message (gate internals out of scope)
    PluginMismatch                    = 32751,
    JoinFailedPeerAlreadyJoined       = 32750,
    JoinFailedFoundInactiveJoiner     = 32749,
    JoinFailedWithRejoinerNotFound    = 32748,
    JoinFailedFoundExcludedUserId     = 32747,
    JoinFailedFoundActiveJoiner       = 32746,
    HttpLimitReached                  = 32745,
    ExternalHttpCallFailed            = 32744,
    OperationLimitReached             = 32743, // R5
    SlotError                         = 32742,
    InvalidEncryptionParameters       = 32741,
};
```

### enum PhotonGamePropertyKey
Byte keys inside param 248 / 251 Hashtables. Source: `crates/photon-proto/src/codes.rs:209`.

```cpp
enum class PhotonGamePropertyKey : u8 {
    MaxPlayers          = 255, // Byte; sent only if > 0. VRChat response: Byte(0)
    IsVisible           = 254, // Boolean. VRChat sends false
    IsOpen              = 253, // Boolean. VRChat sends true
    PlayerCount         = 252,
    Removed             = 251,
    PropsListedInLobby  = 250, // StringArray (Realtime) or ObjectArray (VRChat capture); [] if none
    CleanupCacheOnLeave = 249, // Boolean false, sent only when disabled
    MasterClientId      = 248, // Int; read from join response and PropertiesChanged
    ExpectedUsers       = 247,
    PlayerTtl           = 246, // Int
    EmptyRoomTtl        = 245, // Int
    MaxPlayersInt       = 243, // R5; Int
};
```

VRChat also puts its own byte keys 2..7 into GameProperties (key 2 = instance JWE token,
opaque); see [`vrchat-events.md`](vrchat-events.md) for VRChat-defined properties.

### enum PhotonActorProperties
Byte keys inside player-property Hashtables. Source: `crates/photon-proto/src/codes.rs:230`.

```cpp
enum class PhotonActorProperties : u8 {
    PlayerName = 255, // String. R4 name
    NickName   = 255, //   alias: R5 name of PlayerName
    IsInactive = 254, // Boolean
    UserId     = 253, // String
};
```

### enum PhotonEventCaching
Param 247. Source: `crates/photon-proto/src/codes.rs:242`.

```cpp
enum class PhotonEventCaching : u8 {
    DoNotCache                       = 0,  // default; param 247 omitted
    MergeCache                       = 1,
    ReplaceCache                     = 2,
    RemoveCache                      = 3,
    AddToRoomCache                   = 4,
    AddToRoomCacheGlobal             = 5,
    RemoveFromRoomCache              = 6,  // only param 252 (if set) besides 247/244/245
    RemoveFromRoomCacheForActorsLeft = 7,  // request carries only 247
    SliceIncreaseIndex               = 10, // request carries only 247
    SliceSetIndex                    = 11, // request carries only 247
    SlicePurgeIndex                  = 12, // request carries only 247
    SlicePurgeUpToIndex              = 13, // request carries only 247
};
```

### enum PhotonReceiverGroup
Param 246. Source: `crates/photon-proto/src/codes.rs:262`.

```cpp
enum class PhotonReceiverGroup : u8 {
    Others       = 0, // default; param 246 omitted
    All          = 1, // including sender
    MasterClient = 2, // master client only
};
```

### enum PhotonJoinMode
Param 215. Source: `crates/photon-proto/src/codes.rs:273`.

```cpp
enum class PhotonJoinMode : u8 {
    Default           = 0, // join only; param 215 omitted
    CreateIfNotExists = 1, // VRChat sends this on both op 226
    JoinOrRejoin      = 2, // not built by OpenVRC
    RejoinOnly        = 3, // rejoin
};
```

### enum PhotonMatchmakingMode
Param 223 in JoinRandomGame. Source: `crates/photon-proto/src/codes.rs:285`.

```cpp
enum class PhotonMatchmakingMode : u8 {
    FillRoom       = 0, // default; param 223 omitted
    SerialMatching = 1,
    RandomMatching = 2,
};
```

### enum PhotonLobbyType
Param 212. Source: `crates/photon-proto/src/codes.rs:296`.

```cpp
enum class PhotonLobbyType : u8 {
    Default          = 0,
    SqlLobby         = 2, // required by GetGameList (217)
    AsyncRandomLobby = 3,
};
```

### enum PhotonCustomAuthenticationType
Param 217. Source: `crates/photon-proto/src/codes.rs:307`.

```cpp
enum class PhotonCustomAuthenticationType : u8 {
    Custom         = 0,   // VRChat uses this
    Steam          = 1,
    Facebook       = 2,
    Oculus         = 3,
    PlayStation    = 4,   // R5 name PlayStation4
    Xbox           = 5,
    Viveport       = 10,
    NintendoSwitch = 11,
    PlayStation5   = 12,  // R5
    Epic           = 13,  // R5
    FacebookGaming = 15,  // R5
    None           = 255, // no custom auth; params 217/216/214 omitted
};
```

### enum PhotonEncryptionMode
Param 193; also `EncryptionData` key 0. Source: `crates/photon-proto/src/codes.rs:330`.

```cpp
enum class PhotonEncryptionMode : u8 {
    PayloadEncryption     = 0,
    DatagramEncryption    = 10, // R4 only
    DatagramEncryptionGCM = 13, // R5; VRChat and OpenVRC default
};
```

### enum PhotonEncryptionDataParameters
Keys of the param 192 Dictionary. Source: `crates/photon-proto/src/codes.rs:343`.

```cpp
enum class PhotonEncryptionDataParameters : u8 {
    Mode    = 0, // PhotonEncryptionMode (any integer type accepted)
    Secret1 = 1, // ByteArray, required (AES key)
    Secret2 = 2, // ByteArray, optional (HMAC key for modes 10/11)
};
```

### enum PhotonConnectionProtocol
Param 195. Source: `crates/photon-proto/src/codes.rs:354`.

```cpp
enum class PhotonConnectionProtocol : u8 {
    Udp             = 0, // VRChat and OpenVRC default
    Tcp             = 1,
    WebSocket       = 4,
    WebSocketSecure = 5,
};
```

### enum PhotonRoomOptionFlags
Flags (bitmask). Param 191, sent as `Int`. Source: `crates/photon-proto/src/codes.rs:366`.

```cpp
enum class PhotonRoomOptionFlags : i32 {
    CheckUserOnJoin           = 0x01, // always set by OpenVRC
    DeleteCacheOnLeave        = 0x02, // set when CleanupCacheOnLeave (default)
    SuppressRoomEvents        = 0x04,
    PublishUserId             = 0x08,
    DeleteNullProps           = 0x10,
    BroadcastPropsChangeToAll = 0x20, // default on
    SuppressPlayerInfo        = 0x40, // R5
};
```

Default request value `0x23` (VRChat sends 35). The VRChat GameServer echoes `0x73` in the
op 226 response.

### enum PhotonWebFlags
Flags (bitmask). Param 234. Source: `crates/photon-proto/src/codes.rs:382`.

```cpp
enum class PhotonWebFlags : u8 {
    HttpForward    = 0x01, // RaiseEvent sends 234 only when this bit is set
    SendAuthCookie = 0x02, // Leave: forward auth cookie to webhooks (contents out of scope)
    SendSync       = 0x04,
    SendState      = 0x08,
};
```

## Structures

### struct PhotonEnvelope
2 bytes + body. Source: `crates/photon-proto/src/message.rs:267`.

```cpp
struct PhotonEnvelope {
    u8 magic; // 0x00  always 0xF3; anything else is InvalidMagic
    u8 type;  // 0x01  low 7 bits PhotonMessageType; bit 7 PhotonEnvelopeFlag
    VAR(u8, body, "rest of the payload"); // ciphertext if encrypted, else the body for `type`
                                          // (structs below). Trailing bytes after a decoded body are an error
};
```

### struct PhotonParameter
One entry of a ParameterTable. Source: `crates/photon-proto/src/protocol18.rs:593`.

```cpp
struct PhotonParameter {
    PhotonParameterCode key; // 0x00
    VAR(Value, value);       // typed value (photon-serialization.md). A duplicate key overwrites the earlier value
};
```

### struct PhotonOperationRequest
Message types 2 and 6. Source: `crates/photon-proto/src/protocol18.rs:615`.

```cpp
struct PhotonOperationRequest {
    PhotonOperationCode code; // 0x00  internal ops: 0 = ExchangeKeys
    u8 param_count;           // 0x01  Protocol18. Protocol16: be16, shifting later offsets by 1
    VAR(PhotonParameter, params, param_count);
};
```

### struct PhotonOperationResponse
Message types 3 and 7. Source: `crates/photon-proto/src/protocol18.rs:622`.

```cpp
struct PhotonOperationResponse {
    PhotonOperationCode code; // 0x00  operation being answered
    lei16 return_code;        // 0x01  PhotonErrorCode. Little-endian in Protocol18, big-endian in Protocol16
    VAR(Value, debug_message);  // typed value: 08 Null or 07 String; any other type is an error
    VAR(u8, param_count);       // Protocol16: be16
    VAR(PhotonParameter, params, param_count);
};
```

### struct PhotonEventData
Message type 4. Source: `crates/photon-proto/src/protocol18.rs:631`.

```cpp
struct PhotonEventData {
    u8 code;        // 0x00  PhotonEventCode, or a VRChat event code (vrchat-events.md)
    u8 param_count; // 0x01  Protocol16: be16
    VAR(PhotonParameter, params, param_count); // sender actor in param 254 (Int), custom content in param 245
};
```

### struct PhotonDisconnectMessage
Message type 5. Source: `crates/photon-proto/src/protocol18.rs:638`.

```cpp
struct PhotonDisconnectMessage {
    lei16 code; // 0x00  disconnect code. [uncertain] byte order: Protocol18 LE by default
                //       (the disconnect_code_big_endian option switches to BE)
    VAR(Value, debug_message); // Null or String
    VAR(u8, param_count);      // Protocol16: be16
    VAR(PhotonParameter, params, param_count); // OpenVRC only logs code and message
};
```

### struct OpExchangeKeysParams
InternalOperationRequest (type 6), op code 0; DH key exchange sent on the NameServer
before authenticating. Source: `crates/photon-realtime/src/ops.rs:148`.

```cpp
struct OpExchangeKeysParams {
    VAR(ByteArray, client_key, "param 1, required"); // client DH public key. The InternalOperationResponse
        // (type 7, op 0) returns the server key in param 1 (ByteArray, non-empty); see photon-transport.md
};
```

### struct OpAuthenticateParams
Op 230 Authenticate / op 231 AuthenticateOnce, full form (NameServer). Sent reliable and
payload-encrypted. Source: `crates/photon-realtime/src/ops.rs:83`. Values confirmed against a
live retail capture (`docs/protocol/captures/op231-op226-flow-2026-12-07.md`, build
`6000.0.67f1-DWR`); that capture's op231 request is exactly these 7 params, in this order.

```cpp
struct OpAuthenticateParams {
    VAR(Boolean, lobby_stats,       "param 211, optional, op 230 only");  // when lobby stats are wanted;
                                                                         // OpenVRC never sets it on the NameServer
    VAR(Byte,    expected_protocol, "param 195, required, op 231 only");  // PhotonConnectionProtocol; VRChat 0 [capture]
    VAR(Byte,    encryption_mode,   "param 193, required, op 231 only");  // PhotonEncryptionMode; VRChat 13 [capture]
    VAR(String,  app_version,       "param 220, required"); // VRChat build string; "Release_1936_2.5" [capture 2026-12-07]
    VAR(String,  application_id,    "param 224, required"); // "bf0942f7-9935-4192-b359-f092fa85bef1" [capture]
    VAR(String,  region,            "param 210, optional, if non-empty"); // VRChat sends it; "usw" [capture]
    VAR(String,  user_id,           "param 225, optional, if set");       // VRChat does not send it (absent in capture)
    VAR(Byte,    client_authentication_type,   "param 217, if auth type != None (255)"); // VRChat 0 Custom [capture]
    VAR(String,  client_authentication_params, "param 216, if type != None and non-empty"); // String(201) [capture]
        // VRChat: token=authcookie_<redacted>&user=usr_<redacted>&hwid=<redacted>&platform=standalonewindows
        // &unityVersion=6000.0.67f1-DWR, each value URI-escaped. The token value is an auth cookie: opaque, out of scope
    VAR(String | ByteArray | Dictionary, client_authentication_data,
                                    "param 214, optional, if type != None and POST data set"); // VRChat does not send it
};
```

### struct OpAuthenticateTokenParams
Token shortcut for op 230/231 on Master and GameServer, sent reliable and unencrypted.
With the default `TokenDelivery::Init`, OpenVRC sends no op at all: the token rides in the
Init message ([`photon-transport.md`](photon-transport.md)) and the server answers with an
unsolicited op 230/231 response. Source: `crates/photon-realtime/src/ops.rs:130`.

```cpp
struct OpAuthenticateTokenParams {
    VAR(Boolean, lobby_stats, "param 211, optional, op 230 only, Master only"); // when lobby stats are wanted
    VAR(String,  secret,      "param 221, required"); // token (R5 name Token) from the previous auth response; opaque
};
```

### struct AuthResponseParams
OperationResponse 230/231 with return code 0. Every parameter is optional; the NameServer
response must carry 221 and 230. Source: `crates/photon-realtime/src/response.rs:42`. Confirmed
against the live NameServer op231 response in
`docs/protocol/captures/op231-op226-flow-2026-12-07.md` (6 params: 196, 230, 221, 245, 225, 192).

```cpp
struct AuthResponseParams {
    VAR(String,     address,         "param 230, optional (NameServer only)"); // Master address host:port;
                                                    // "GCSC1144.exitgames.com:5055" [capture]. Rewritten to the
                                                    // alternative UDP port when enabled
    VAR(String,     secret,          "param 221, optional"); // token; replaces the stored token whenever present.
                                                    // GpType String, ~6636 bytes, valid UTF-8 (base64-like) [capture];
                                                    // opaque, out of scope. (An earlier heap-scan capture mis-sized it
                                                    // into non-UTF-8 heap junk; the managed byte[] capture shows a clean
                                                    // String that decode_message parses fine, so opt_string's String
                                                    // read is correct here.)
    VAR(String,     user_id,         "param 225, optional"); // assigned Photon user id (GUID) [capture]
    VAR(String,     nick_name,       "param 202, optional");
    VAR(String,     cluster,         "param 196, optional"); // "default" [capture]
    VAR(Dictionary, encryption_data, "param 192, optional"); // Dictionary<Byte,Object>{0: mode Byte(13), 1: ByteArray(32)
                                                    // secret} [capture]; keys PhotonEncryptionDataParameters. Hashtable
                                                    // also accepted. Installs the datagram cipher
    VAR(any,        data,            "param 245, optional"); // custom-auth webhook response; observed
                                                    // Dictionary<String,Object>{"Token": "authcookie_<redacted>"}
                                                    // [capture] (opaque, out of scope); surfaced as CustomAuthResponse
    VAR(Int,        position,        "param 223, optional"); // seen in the VRChat GameServer op 231 response (Int(0));
                                                    // meaning TODO, ignored by OpenVRC
};
```

### struct OpServerSettingsParams
Op 218. Sent on the Master after AuthenticateOnce, only when lobby stats are enabled
(VRChat config: not sent). Source: `crates/photon-realtime/src/ops.rs:153`.

```cpp
struct OpServerSettingsParams {
    VAR(Boolean, receive_lobby_stats, "param 0, required");
};
```

### struct OpGetRegionsParams
Op 220 (NameServer). [uncertain] Not built by OpenVRC; layout from `photon-serialization.md`
§6.2. Source: `crates/photon-proto/src/codes.rs:45`.

```cpp
struct OpGetRegionsParams { // [uncertain] not implemented
    VAR(String, application_id, "param 224, required"); // sent encrypted. Response: param 210 Region
        // (StringArray region codes) and param 230 Address (StringArray, parallel)
};
```

### struct OpJoinLobbyParams
Op 229. Source: `crates/photon-realtime/src/ops.rs:175`.

```cpp
struct OpJoinLobbyParams {
    VAR(String, lobby_name, "param 213, omitted (with 212) for the default lobby");
    VAR(Byte,   lobby_type, "param 212");  // PhotonLobbyType
};
```

### struct OpJoinGameParams
Op 226. Same builder for Master (matchmaking) and GameServer (real join); GameServer-only
parameters are marked. Source: `crates/photon-realtime/src/ops.rs:393`. Confirmed against the
live capture (`docs/protocol/captures/op231-op226-flow-2026-12-07.md`): JoinGame #1 (Master)
was `{255, 215=1}`, JoinGame #2 (GameServer) was `{255, 215, 249, 250, 248, 241, 232, 191}`.

```cpp
struct OpJoinGameParams {
    VAR(String,      room_name,         "param 255, required for join"); // VRChat: full location string (contains
                                        // user IDs; see vrchat-events.md for the grammar)
    VAR(Byte,        join_mode,         "param 215, omitted for plain join"); // PhotonJoinMode: 1 for join-or-create
                                        // (VRChat, both joins), 3 for rejoin
    VAR(String,      lobby_name,        "param 213, join-or-create only, if the lobby has a name"); // VRChat: not sent
    VAR(Byte,        lobby_type,        "param 212, with 213");
    VAR(StringArray, add,               "param 238, ExpectedUsers, if non-empty"); // VRChat: not sent
    VAR(Hashtable,   player_properties, "param 249, GameServer only, if non-empty"); // custom props then byte key
                                        // 255 = nickname. VRChat sends string-keyed props (see vrchat-events.md)
    VAR(Boolean,     broadcast,         "param 250, GameServer only"); // always true
    VAR(RoomOptionsParams, room_options, "GameServer, join-or-create/create only: params 248, 241, 232, ... 191");
        // struct RoomOptionsParams follows from param 248 GameProperties
};
```

VRChat JoinGame #1 (Master) is exactly `{255, 215=1}`; JoinGame #2 (GameServer) is
`{255, 215, 249, 250, 248, 241, 232, 191}` in that order.

### struct RoomOptionsParams
The `RoomOptionsToOpParameters` block appended to op 227, to op 226 with
CreateIfNotExists on the GameServer, and (with 251 instead of 248) to JoinRandomOrCreate.
Source: `crates/photon-realtime/src/ops.rs:324`.

```cpp
struct RoomOptionsParams {
    VAR(Hashtable,   game_properties,        "param 248, always (251 in JoinRandomOrCreate)");
        // keys in order: 253 IsOpen, 254 IsVisible, 250 PropsListedInLobby, custom props, 255 MaxPlayers (if > 0),
        // 249 CleanupCacheOnLeave=false (if disabled). VRChat: 253 true, 254 false, 250 ObjectArray [],
        // then byte keys 2..7 (key 2 = instance token, opaque)
    VAR(Boolean,     cleanup_cache_on_leave, "param 241, always");     // VRChat true
    VAR(Boolean,     check_user_on_join,     "param 232, always");     // always true
    VAR(Int,         player_ttl,             "param 235, if > 0 or == -1");
    VAR(Int,         empty_room_ttl,         "param 236, if > 0");
    VAR(Boolean,     suppress_room_events,   "param 237, if set");
    VAR(StringArray, plugins,                "param 204, if set");
    VAR(Boolean,     publish_user_id,        "param 239, if set");
    VAR(Int,         room_option_flags,      "param 191, always");     // PhotonRoomOptionFlags; VRChat 35 (0x23) [capture]
};
```

### struct OpCreateGameParams
Op 227. Source: `crates/photon-realtime/src/ops.rs:393`.

```cpp
struct OpCreateGameParams {
    VAR(String,      room_name,         "param 255, optional");  // server picks one if omitted
    VAR(String,      lobby_name,        "param 213, if the lobby has a name");
    VAR(Byte,        lobby_type,        "param 212, with 213");
    VAR(StringArray, add,               "param 238, ExpectedUsers, if non-empty");
    VAR(Hashtable,   player_properties, "param 249, GameServer only, if non-empty");
    VAR(Boolean,     broadcast,         "param 250, GameServer only"); // true
    VAR(RoomOptionsParams, room_options, "GameServer only: params 248, 241, 232, ... 191");
};
```

### struct OpJoinRandomGameParams
Op 225. [uncertain] Not built by OpenVRC; parameters from `photon-serialization.md` §6.6.
Source: `crates/photon-proto/src/codes.rs:39`.

```cpp
struct OpJoinRandomGameParams { // [uncertain] not implemented
    VAR(Hashtable,   game_properties,   "param 248"); // expected room properties filter (incl. 255 MaxPlayers as Byte)
    VAR(Byte,        match_making_type, "param 223, only if not FillRoom"); // PhotonMatchmakingMode
    VAR(String,      lobby_name,        "param 213"); // lobby
    VAR(Byte,        lobby_type,        "param 212"); // lobby
    VAR(String,      data,              "param 245"); // SQL filter
    VAR(StringArray, add,               "param 238"); // ExpectedUsers
    VAR(Byte,        join_mode,         "param 215, JoinRandomOrCreate only"); // 1, plus 255 and the room options
                                        // with create-room properties in param 251
};
```

### struct GameServerTicketParams
Successful Master response to op 226/227. Source: `crates/photon-realtime/src/response.rs:70`.

```cpp
struct GameServerTicketParams {
    VAR(String, address,   "param 230, required"); // GameServer host:port
    VAR(String, room_name, "param 255, optional"); // falls back to the requested name, error if neither
};
```

### struct JoinResponseParams
Successful GameServer response to op 226/227. Source: `crates/photon-realtime/src/room.rs:108`.

```cpp
struct JoinResponseParams {
    VAR(Int,       actor_nr,          "param 254, required");  // local actor number
    VAR(Hashtable, game_properties,   "param 248");            // room properties; key 248 = MasterClientId
    VAR(Int,       master_client_id,  "param 203, optional");
    VAR(Hashtable, player_properties, "param 249, optional");  // Int actorNr -> Hashtable props;
                                                               // server values override requested ones
    VAR(IntArray,  actor_list,        "param 252, optional");  // all actor numbers (capped at MAX_ACTORS)
    VAR(Int,       room_option_flags, "param 191, not read");  // seen from VRChat (115 = 0x73)
    VAR(String,    plugin_name,       "param 201, not read");  // seen from VRChat ("Network")
    VAR(String,    plugin_version,    "param 200, not read");  // seen from VRChat ("1")
};
```

### struct OpLeaveParams
Op 254. VRChat sends no parameters. Source: `crates/photon-realtime/src/ops.rs:471`.

```cpp
struct OpLeaveParams {
    VAR(Boolean, is_inactive,   "param 233, optional"); // true to stay as inactive
    VAR(Byte,    event_forward, "param 234, optional"); // 0x02 SendAuthCookie
};
```

### struct OpRaiseEventParams
Op 253. See `enum PhotonEventCaching` for which branches drop parameters. Transport options
(reliability, channel, encryption) are not serialized. Source: `crates/photon-realtime/src/ops.rs:517`.

```cpp
struct OpRaiseEventParams {
    VAR(Byte,     cache,          "param 247, optional, if caching != DoNotCache"); // slice ops and 7 send only this param
    VAR(IntArray, actor_list,     "param 252, optional"); // target actors. First match of 252 / 240 / 246
    VAR(Byte,     group,          "param 240, optional, if != 0 and no 252");       // interest group
    VAR(Byte,     receiver_group, "param 246, optional, if != Others and no 252/240"); // PhotonReceiverGroup
    VAR(Byte,     event_forward,  "param 234, optional, only when HttpForward is set"); // PhotonWebFlags
    VAR(Byte,     code,           "param 244, required"); // event code; VRChat codes in vrchat-events.md
    VAR(any,      data,           "param 245, optional"); // content. VRChat sometimes omits it (e.g. code 34 after join)
};
```

### struct OpSetPropertiesParams
Op 252, actor or room. Source: `crates/photon-realtime/src/ops.rs:564`.

```cpp
struct OpSetPropertiesParams {
    VAR(Hashtable, properties,      "param 251, required");
    VAR(Int,       actor_nr,        "param 254, actor target only");
    VAR(Boolean,   broadcast,       "param 250, always");    // true
    VAR(Hashtable, expected_values, "param 231, optional");  // non-empty CAS values
    VAR(Byte,      event_forward,   "param 234, optional");  // PhotonWebFlags
};
```

### struct OpChangeGroupsParams
Op 248. Source: `crates/photon-realtime/src/ops.rs:589`.

```cpp
struct OpChangeGroupsParams {
    VAR(ByteArray, remove, "param 239, optional"); // [uncertain] empty array = all groups
    VAR(ByteArray, add,    "param 238, optional"); // [uncertain] empty array = all groups
};
```

### struct OpFindFriendsParams
Op 222. [uncertain] Not built by OpenVRC. Source: `crates/photon-proto/src/codes.rs:136`.

```cpp
struct OpFindFriendsParams { // [uncertain] not implemented
    VAR(StringArray, find_friends_request_list, "param 1, required"); // user ids
    VAR(Int,         find_friends_options,      "param 2, optional"); // flags. Response: 1 online list (bool[]),
                                                                      // 2 room id list (StringArray)
};
```

### struct EvJoinParams
Event 255. Source: `crates/photon-realtime/src/room.rs:200`.

```cpp
struct EvJoinParams {
    VAR(Int,       actor_nr,          "param 254, required"); // event ignored without it
    VAR(Hashtable, player_properties, "param 249, optional"); // joiner props
    VAR(IntArray,  actor_list,        "param 252, read only when the joiner is the local actor");
};
```

### struct EvLeaveParams
Event 254. Source: `crates/photon-realtime/src/room.rs:230`.

```cpp
struct EvLeaveParams {
    VAR(Int,     actor_nr,         "param 254, required");
    VAR(Boolean, is_inactive,      "param 233, optional"); // true keeps the actor as inactive
    VAR(Int,     master_client_id, "param 203, optional"); // new master (applied before the leave is raised)
};
```

### struct EvPropertiesChangedParams
Event 253. Source: `crates/photon-realtime/src/room.rs:268`.

```cpp
struct EvPropertiesChangedParams {
    VAR(Int,       target_actor_nr, "param 253, optional"); // 0 or absent = room
    VAR(Hashtable, properties,      "param 251, required"); // changed keys. Room key 248 switches master
};
```

### struct EvErrorInfoParams
Event 251. Source: `crates/photon-realtime/src/client.rs:677`.

```cpp
struct EvErrorInfoParams {
    VAR(String, info, "param 218"); // error text, surfaced as ClientEvent::ErrorInfo
};
```

### struct EvAuthEventParams
Event 223. Source: `crates/photon-realtime/src/client.rs:671`.

```cpp
struct EvAuthEventParams {
    VAR(String, secret, "param 221"); // new token, replaces the stored one (opaque)
};
```

### struct EvAppStatsParams
Event 226. [uncertain] Not parsed by OpenVRC (passed through as a raw event); layout from
`photon-serialization.md` §6.9. Source: `crates/photon-proto/src/codes.rs:158`.

```cpp
struct EvAppStatsParams { // [uncertain] not parsed
    VAR(Int, peer_count,        "param 229");
    VAR(Int, game_count,        "param 228");
    VAR(Int, master_peer_count, "param 227");
};
```

### struct EvLobbyStatsParams
Event 224. [uncertain] Not parsed by OpenVRC; layout from `photon-serialization.md` §6.9.
Source: `crates/photon-proto/src/codes.rs:159`.

```cpp
struct EvLobbyStatsParams { // [uncertain] not parsed
    VAR(StringArray, lobby_name, "param 213"); // lobby names
    VAR(ByteArray,   lobby_type, "param 212"); // lobby types
    VAR(IntArray,    peer_count, "param 229"); // peers per lobby
    VAR(IntArray,    game_count, "param 228"); // rooms per lobby
};
```

## Worked example

**1. Real VRChat op 226 JoinGame #2 success response** (GameServer → client), captured
from the retail client: `.analysis/op226_IN_3_t32199.hex` (the tap reads a fixed window;
the message is the first 61 bytes, the rest is padding). Decoded with
`cargo run -p photon-proto --example decode226 -- <hex>` → `consumed 61 of 61 bytes`.
Contains no secrets.

```
F3                    PhotonEnvelope.magic
03                    PhotonEnvelope.type = 3 OperationResponse, not encrypted
E2                    PhotonOperationResponse.code = 226 JoinGame
00 00                 return_code = 0 Ok (i16 LE)
08                    debug_message = Null
05                    param_count = 5
FE 0B 01              param 254 ActorNr       = Int1 1          (local actor 1)
F8 15 0A              param 248 GameProperties = Hashtable, 10 entries:
   03 FE 1B             Byte 254 IsVisible      = false
   03 FD 1C             Byte 253 IsOpen         = true
   03 07 1B             Byte 7   (VRChat key)   = false
   03 F8 0B 01          Byte 248 MasterClientId = Int1 1
   03 F6 1E             Byte 246 PlayerTtl      = IntZero
   03 F5 1E             Byte 245 EmptyRoomTtl   = IntZero
   03 06 1C             Byte 6   (VRChat key)   = true
   03 F3 1E             Byte 243 MaxPlayersInt  = IntZero
   03 05 1B             Byte 5   (VRChat key)   = false
   03 FF 22             Byte 255 MaxPlayers     = ByteZero
BF 0B 73              param 191 RoomOptionFlags = Int1 115 (0x73)
C9 07 07 4E 65 74 77 6F 72 6B   param 201 PluginName    = String "Network"
C8 07 01 31                     param 200 PluginVersion = String "1"
```

**2. RaiseEvent request vector** (`#[test] raise_event_matches_vector_7_3`,
`crates/photon-realtime/src/ops.rs:846`; also `crates/photon-proto/tests/vectors.rs:219`):
`RaiseEvent(code 7, content "hi")`, default options.

```
F3 02                 PhotonEnvelope: type 2 Operation
FD                    PhotonOperationRequest.code = 253 RaiseEvent
02                    param_count = 2
F4 03 07              param 244 Code = Byte 7
F5 07 02 68 69        param 245 Data = String "hi"
```

Protocol16 equivalent: `F3 02 FD 00 02 F4 62 07 F5 73 00 02 68 69` (u16 BE param count).

## Implementation map

| Item | Location |
|------|----------|
| enum PhotonMessageType, struct PhotonEnvelope, enum PhotonEnvelopeFlag | `crates/photon-proto/src/message.rs:218`, `:267`, `:263` |
| struct PhotonOperationRequest / PhotonOperationResponse / PhotonEventData / PhotonDisconnectMessage (types) | `crates/photon-proto/src/message.rs:102`, `:127`, `:163`, `:201` |
| InternalOperationRequest/Response aliases | `crates/photon-proto/src/message.rs:211` |
| Parameter table (ordered) | `crates/photon-proto/src/message.rs:11` |
| Protocol18 body reader / writer | `crates/photon-proto/src/protocol18.rs:593`–`:678`, `:1064`–`:1133` |
| Protocol16 body reader / writer | `crates/photon-proto/src/protocol16.rs:425`, `:751` |
| Codec encode/decode message | `crates/photon-proto/src/codec.rs:557`, `:589` |
| All code enums (Photon*) | `crates/photon-proto/src/codes.rs:9`–`:390` |
| Operation builders (Op*Params, RoomOptionsParams) | `crates/photon-realtime/src/ops.rs:83`–`:598` |
| AuthResponseParams, GameServerTicketParams | `crates/photon-realtime/src/response.rs:42`, `:70` |
| JoinResponseParams, EvJoinParams/EvLeaveParams/EvPropertiesChangedParams | `crates/photon-realtime/src/room.rs:108`, `:191` |
| EvAuthEventParams, EvErrorInfoParams, PhotonDisconnectMessage handling | `crates/photon-realtime/src/client.rs:670`, `:640` |
| Auth flow, token shortcut, ServerSettings, ExchangeKeys | `crates/photon-realtime/src/client.rs:898`, `:1023`, `:968`, `:925` |
| EncryptionData parsing | `crates/photon-realtime/src/encryption.rs:40` |
| AuthMode / TokenDelivery / AuthValues, defaults | `crates/photon-realtime/src/config.rs:78`, `:88`, `:123`, `:274` |

## Open questions

- `PropertyTypeFlag` (LoadBalancing `None/Game/Actor/GameAndActor`) has no constant in
  `codes.rs` and no value in the repo docs; TODO if a code path ever needs it.
- `docs/protocol/photon-codes-reference.md` §2 says the OperationResponse `returnCode` is
  `i16 BE`; the Protocol18 codec reads/writes it little-endian
  (`crates/photon-proto/src/protocol18.rs:625`, `:1098`). Code wins. Same mismatch in
  `crates/photon-proto/examples/decode226.rs:26` (reads BE); it only works because the
  captured codes are 0.
- `PhotonDisconnectMessage.code` endianness in Protocol18 is uncertain (only source reads BE;
  default LE) — `crates/photon-proto/src/protocol18.rs:86`.
- `AuthResponse.parse` rejects a non-`String` param 221 (`crates/photon-realtime/src/response.rs:49`),
  but `docs/protocol/photon-deep-events.md` §3 describes the retail GameServer op 231
  response's 221 as binary, "not a UTF-8 string". If it is really a `ByteArray`, the
  GameServer auth would fail with `InvalidResponse`. Needs a capture check.
- Param 223 `Int(0)` in the VRChat GameServer op 231 response: meaning unknown (Position?).
- `EncryptionData` doc comment lists modes 0, 10, 11, 12, 13
  (`crates/photon-realtime/src/encryption.rs:20`) but `enum PhotonEncryptionMode` defines only
  0, 10, 13; names for 11 and 12 are TODO (commented out in R5).
- VRChat custom GameProperties keys 3..7 and the obfuscated `"Active"` enum value: TODO
  (document in [`vrchat-events.md`](vrchat-events.md) once known).
- Exact current `AppVersion` (220) string VRChat sends: TODO.
- What the Master answers to VRChat JoinGame #1 beyond 230/255: TODO.
- `PhotonMessageType` 8 Message / 9 RawMessage and Init bodies: TODO (raw pass-through).
- Types of params 194, 190, 189, 188 and parameters of event 220 CommandEvent: TODO.
- ChangeGroups empty-array = "all groups" semantic is uncertain
  (`crates/photon-realtime/src/ops.rs:588`).
- GetRegions, JoinRandomGame, FindFriends, AppStats and LobbyStats layouts come from
  `photon-serialization.md` only; OpenVRC does not build or parse them.
