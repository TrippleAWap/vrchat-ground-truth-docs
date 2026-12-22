// Format:  Photon message bodies (the bytes after the F3 <type> envelope inside a
//          transport command payload) and the Photon Realtime / LoadBalancing code
//          tables: operation, parameter, event and return codes, property keys,
//          option enums, and the parameter set of each operation and event.
//          Sits above photon_transport (photon-transport.hpp: commands, Init,
//          datagram encryption) and photon_ser (photon-serialization.hpp: typed values).
// Covers:  Protocol18 (VRChat's protocol); Protocol16 differences are noted on the
//          fields. Photon Realtime (LoadBalancing) 4 and 5, written R4 / R5:
//          "through R4" = R4 only, "since R5" = R5 only. VRChat uses R5.
//          Out of scope: VRChat application events raised through RaiseEvent (codes
//          in key 244 and their key 245 payloads; see vrc_events, vrc_movement),
//          EasyAntiCheat/EOS internals, Init / Message / RawMessage bodies (raw
//          pass-through, TODO).
// Order:   Protocol18: multi-byte scalars little-endian, counts and lengths varuint32,
//          strings varuint32 byte length then UTF-8 (photon_ser). Message headers use
//          u8 codes and u8 parameter counts; Protocol16 uses BE (marked per field).
//          No alignment. Codes are decimal, flag values hex.
// Sources: docs/protocol/photon-serialization.md (§3.8, §4, §6),
//          docs/protocol/photon-codes-reference.md, docs/protocol/photon-deep-events.md,
//          docs/protocol/photon-transport.md (§8.1 ExchangeKeys),
//          docs/protocol/captures/op231-op226-flow-2026-12-07.md (live retail capture,
//          VRChat build 6000.0.67f1-DWR), docs/protocol/photon-wire-reference-2026-12-06.md
//          (in-world inventory), docs/protocol/photon-deep-transport.md §8. Official LoadBalancingPeer behaviour (R4/R5)
//          as summarized in those notes.
// Notes:   Envelope: F3 | type (bit 7 = encrypted) | body, type = photon_transport::PhotonMessageType.
//          2 Operation / 6 InternalOperationRequest = PhotonOperationRequest (u8 opCode,
//          ParameterTable); 3 OperationResponse / 7 InternalOperationResponse =
//          PhotonOperationResponse (u8 opCode, i16 returnCode, debugMsg, ParameterTable);
//          4 Event = PhotonEventData (u8 eventCode, ParameterTable); 5 DisconnectReason =
//          PhotonDisconnectMessage; 0, 1, 8, 9 Init / InitResponse / Message / RawMessage are
//          raw bytes (photon-transport.hpp). ParameterTable = u8 count, count x PhotonParameter
//          (u8 key = PhotonParameterCode, typed value).
//          VRChat session flow: NameServer [internal op 0 ExchangeKeys] -> op 231
//          AuthenticateOnce (full form); Master: token via Init (or op 231 {221}) -> op 226
//          JoinGame #1 {255, 215}; GameServer: token via Init (or op 231 {221}) -> op 226
//          JoinGame #2 (8 params); in room: op 253 RaiseEvent (VRChat events), events 255 / 254 /
//          253, op 254 Leave.
//          Parameter set per message: internal op 0 OpExchangeKeysParams; op 230 / 231 full form
//          (NameServer) OpAuthenticateParams, token shortcut (Master, GameServer)
//          OpAuthenticateTokenParams; response 230 / 231 AuthResponseParams; op 218 / 220 / 229
//          OpServerSettingsParams, OpGetRegionsParams, OpJoinLobbyParams; op 226 / 227 / 225
//          OpJoinGameParams, OpCreateGameParams, OpJoinRandomGameParams (room options
//          RoomOptionsParams); response 226 / 227: Master GameServerTicketParams, GameServer
//          JoinResponseParams; op 254 / 253 / 252 / 248 / 222 OpLeaveParams, OpRaiseEventParams,
//          OpSetPropertiesParams, OpChangeGroupsParams, OpFindFriendsParams; events 255 / 254 /
//          253 / 251 / 223 / 226 / 224 EvJoinParams, EvLeaveParams, EvPropertiesChangedParams,
//          EvErrorInfoParams, EvAuthEventParams, EvAppStatsParams, EvLobbyStatsParams.
// TODO:    open questions:
//          - PropertyTypeFlag (LoadBalancing None/Game/Actor/GameAndActor) has no known numeric
//            values in these docs.
//          - photon-codes-reference.md §2 says the OperationResponse returnCode is i16 BE; here it
//            is little-endian in Protocol18, consistent with photon-serialization.md §3.8. Every
//            captured code so far is 0, which does not distinguish.
//          - PhotonDisconnectMessage.code byte order in Protocol18 is uncertain (the only source
//            reads BE; this header assumes LE).
//          - Auth-response key 221 is typed String (matching the NameServer capture), but
//            photon-deep-events.md §3 describes the retail GameServer op 231 response's 221 as
//            binary, "not a UTF-8 string". Needs a capture check.
//          - Key 223 Int(0) in the VRChat GameServer op 231 response: meaning unknown (Position?).
//          - PhotonEncryptionMode defines only 0, 10, 13; names for modes 11 and 12 (commented out
//            in R5; photon-transport.hpp).
//          - VRChat custom GameProperties keys 3..7 and the obfuscated "Active" enum value
//            (document in vrchat-events.hpp once known).
//          - Exact current AppVersion (220) string VRChat sends.
//          - What the Master answers to VRChat JoinGame #1 beyond 230/255.
//          - Whether keys 191, 201 and 200 are always present in JoinResponseParams or only sent
//            by VRChat's GameServer.
//          - PhotonMessageType 8 Message / 9 RawMessage and Init bodies (raw pass-through).
//          - Types of params 194, 190, 189, 188 and the parameters of event 220 CommandEvent.
//          - ChangeGroups empty array = "all groups" is uncertain.
//          - GetRegions, JoinRandomGame, FindFriends, AppStats and LobbyStats layouts come from
//            photon-serialization.md only; not checked against a capture.
// History: 2026-12-21 moved the overview and open questions of photon-messages.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 recorded the in-world inventory of photon-wire-reference-2026-12-06.md
//                     (op 231 response on the GameServer [seen:4], events 226 / 253 counts) and its
//                     BE reading of return_code; no layout changes
//          2026-12-21 converted from photon-messages.md to a plain C++ header; no layout changes
//          2026-12-07 OpAuthenticateParams, AuthResponseParams and OpJoinGameParams confirmed
//          against op231-op226-flow-2026-12-07.md; auth-response key 221 typed String
//          (an earlier heap-scan capture had mis-sized it)
//
// Parameter sets (Op*Params, Ev*Params, *ResponseParams) are decoded views of one
// ParameterTable: each member is one key, its comment gives the key, the Photon
// parameter name and the Protocol18 value type. Required keys are plain members,
// keys that can be absent are std::optional. Members are listed in the order the
// official LoadBalancingPeer inserts the keys (the table itself is unordered).
// Value types and the Protocol18 type codes each accepts (photon_ser):
//   Byte        std::uint8_t (or the named enum)   3, 34 ByteZero
//   Boolean     std::uint8_t, 0 false / 1 true     27 false, 28 true; 2 accepted on read
//   Int         std::int32_t                       9 CompressedInt, 11/12 Int1, 13/14 Int2, 30 IntZero
//   String      std::string                        7
//   ByteArray   std::vector<std::uint8_t>          0x43
//   IntArray    std::vector<std::int32_t>          0x49
//   StringArray std::vector<std::string>           0x47
//   Hashtable (21), Dictionary (20), ObjectArray (23) and "any" are kept as the raw
//   typed value (type byte + body, photon_ser::P18TypedValue) in std::vector<std::uint8_t>.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "photon-transport.hpp"  // lower layer: PhotonMessageHeader

namespace photon_msg {

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------

// Bit mask on envelope byte 1; the low 7 bits are photon_transport::PhotonMessageType.
// docs/protocol/photon-serialization.md §4
enum class PhotonEnvelopeFlag : std::uint8_t {
    Encrypted = 0x80, // body is payload-encrypted (e.g. 0x83 = encrypted OperationResponse);
                      // decrypt before decoding (photon_transport)
};

// Operation codes. Every operation: request C->S (message type 2), response S->C
// (type 3). Internal operations use types 6 / 7.
// docs/protocol/photon-codes-reference.md §4; docs/protocol/photon-serialization.md §6.4
enum class PhotonOperationCode : std::uint8_t {
    Join                      = 255, // through R4: legacy Lite join, removed in R5
    Leave                     = 254, // leave the room; OpLeaveParams
    RaiseEvent                = 253, // send an event to the room; OpRaiseEventParams. All VRChat gameplay traffic
    SetProperties             = 252, // set actor or room properties; OpSetPropertiesParams
    GetProperties             = 251, // get properties
    ExchangeKeysForEncryption = 250, // through R4: key exchange. Internal op 0 is used instead
    ChangeGroups              = 248, // change interest groups; OpChangeGroupsParams
    AuthenticateOnce          = 231, // authenticate once on the NameServer, token reused; OpAuthenticateParams. VRChat uses this
    Authenticate              = 230, // authenticate on every server; OpAuthenticateParams
    JoinLobby                 = 229, // OpJoinLobbyParams
    LeaveLobby                = 228, // no parameters
    CreateGame                = 227, // OpCreateGameParams
    JoinGame                  = 226, // OpJoinGameParams. VRChat's room join (sent twice: Master, then GameServer)
    JoinRandomGame            = 225, // also JoinRandomOrCreate; OpJoinRandomGameParams
    FindFriends               = 222, // OpFindFriendsParams
    GetLobbyStats             = 221, // lobby statistics
    GetRegions                = 220, // region list; OpGetRegionsParams
    WebRpc                    = 219, // through R4
    ServerSettings            = 218, // OpServerSettingsParams
    GetGameList               = 217, // SQL-lobby game list
    ExchangeKeys              = 0,   // internal op (message types 6 / 7 only): DH key exchange; OpExchangeKeysParams
};

// Parameter (ParameterTable key) codes. Several codes carry more than one name:
// enumerators that share a value are aliases, and the meaning depends on the
// operation. Value type first in each comment.
// docs/protocol/photon-codes-reference.md §5; docs/protocol/photon-serialization.md §6.5
enum class PhotonParameterCode : std::uint8_t {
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
    AzureNodeInfo              = 210, //   alias, through R4
    UriPath                    = 209,
    AzureLocalNodeId           = 209, //   alias, through R4
    WebRpcParameters           = 208,
    AzureMasterNodeId          = 208, //   alias, through R4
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
    CustomInitData             = 194, // [uncertain] TODO value type
    EncryptionMode             = 193, // Byte, PhotonEncryptionMode
    EncryptionData             = 192, // Dictionary<byte,object>, keys PhotonEncryptionDataParameters
    RoomOptionFlags            = 191, // Int, PhotonRoomOptionFlags
    Ticket                     = 190, // since R5; [uncertain] TODO value type
    MatchmakingGroupId         = 189, // since R5; [uncertain] TODO value type
    AllowRepeats               = 188, // since R5; [uncertain] TODO value type
    FindFriendsOptions            = 2, // Int, op 222 request
    FindFriendsResponseRoomIdList = 2, //   alias: StringArray, op 222 response
    FindFriendsRequestList        = 1, // StringArray, op 222 request; also ExchangeKeys public key (internal op 0)
    FindFriendsResponseOnlineList = 1, //   alias: op 222 response
    ReceiveLobbyStats             = 0, // Boolean, ServerSettings (218) receiveLobbyStats
};

// LoadBalancing (server) event codes, all S->C (message type 4). VRChat events are
// in vrc_events.
// docs/protocol/photon-codes-reference.md §6; docs/protocol/photon-serialization.md §6.9
enum class PhotonEventCode : std::uint8_t {
    Join              = 255, // actor joined; EvJoinParams
    Leave             = 254, // actor left; EvLeaveParams
    PropertiesChanged = 253, // EvPropertiesChangedParams
    SetProperties     = 253, //   alias of PropertiesChanged
    ErrorInfo         = 251, // server error text; EvErrorInfoParams
    CacheSliceChanged = 250,
    GameList          = 230, // lobby game list (key 222 GameList)
    GameListUpdate    = 229, // lobby game list delta (key 222)
    QueueState        = 228,
    Match             = 227,
    AppStats          = 226, // application statistics; EvAppStatsParams
    LobbyStats        = 224, // lobby statistics; EvLobbyStatsParams
    AuthEvent         = 223, // token refresh; EvAuthEventParams
    CommandEvent      = 220, // since R5; TODO parameters
    AzureNodeInfo     = 210, // through R4
};

// OperationResponse return_code (ReturnCode).
// docs/protocol/photon-codes-reference.md §7; docs/protocol/photon-serialization.md §6.10
enum class PhotonErrorCode : std::int16_t {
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
    OperationLimitReached             = 32743, // since R5
    SlotError                         = 32742,
    InvalidEncryptionParameters       = 32741,
};

// Byte keys inside key 248 / 251 Hashtables. VRChat also puts its own byte keys
// 2..7 into GameProperties (key 2 = instance JWE token, opaque); VRChat-defined
// properties are in vrc_events.
// docs/protocol/photon-codes-reference.md §8
enum class PhotonGamePropertyKey : std::uint8_t {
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
    MaxPlayersInt       = 243, // since R5; Int
};

// Byte keys inside player-property Hashtables.
// docs/protocol/photon-codes-reference.md §8
enum class PhotonActorProperties : std::uint8_t {
    PlayerName = 255, // String. R4 name
    NickName   = 255, //   alias: R5 name of PlayerName
    IsInactive = 254, // Boolean
    UserId     = 253, // String
};

// Key 247. docs/protocol/photon-codes-reference.md §9
enum class PhotonEventCaching : std::uint8_t {
    DoNotCache                       = 0,  // default; key 247 omitted
    MergeCache                       = 1,
    ReplaceCache                     = 2,
    RemoveCache                      = 3,
    AddToRoomCache                   = 4,
    AddToRoomCacheGlobal             = 5,
    RemoveFromRoomCache              = 6,  // only key 252 (if set) besides 247/244/245
    RemoveFromRoomCacheForActorsLeft = 7,  // request carries only 247
    SliceIncreaseIndex               = 10, // request carries only 247
    SliceSetIndex                    = 11, // request carries only 247
    SlicePurgeIndex                  = 12, // request carries only 247
    SlicePurgeUpToIndex              = 13, // request carries only 247
};

// Key 246. docs/protocol/photon-codes-reference.md §9
enum class PhotonReceiverGroup : std::uint8_t {
    Others       = 0, // default; key 246 omitted
    All          = 1, // including sender
    MasterClient = 2, // master client only
};

// Key 215. docs/protocol/photon-codes-reference.md §9
enum class PhotonJoinMode : std::uint8_t {
    Default           = 0, // join only; key 215 omitted
    CreateIfNotExists = 1, // VRChat sends this on both op 226
    JoinOrRejoin      = 2,
    RejoinOnly        = 3, // rejoin
};

// Key 223 in JoinRandomGame. docs/protocol/photon-codes-reference.md §9
enum class PhotonMatchmakingMode : std::uint8_t {
    FillRoom       = 0, // default; key 223 omitted
    SerialMatching = 1,
    RandomMatching = 2,
};

// Key 212. docs/protocol/photon-codes-reference.md §9
enum class PhotonLobbyType : std::uint8_t {
    Default          = 0,
    SqlLobby         = 2, // required by GetGameList (217)
    AsyncRandomLobby = 3,
};

// Key 217. docs/protocol/photon-codes-reference.md §9; docs/protocol/photon-serialization.md §6.3
enum class PhotonCustomAuthenticationType : std::uint8_t {
    Custom         = 0,   // VRChat uses this
    Steam          = 1,
    Facebook       = 2,
    Oculus         = 3,
    PlayStation    = 4,   // R5 name PlayStation4
    Xbox           = 5,
    Viveport       = 10,
    NintendoSwitch = 11,
    PlayStation5   = 12,  // since R5
    Epic           = 13,  // since R5
    FacebookGaming = 15,  // since R5
    None           = 255, // no custom auth; keys 217/216/214 omitted
};

// Key 193; also EncryptionData key 0. Defined once, in photon-transport.hpp, with what each
// mode does to the transport.
// docs/protocol/photon-codes-reference.md §9; docs/protocol/photon-serialization.md §6.3
using PhotonEncryptionMode = photon_transport::TransportEncryptionMode;

// Keys of the key 192 Dictionary. docs/protocol/photon-codes-reference.md §9
enum class PhotonEncryptionDataParameters : std::uint8_t {
    Mode    = 0, // PhotonEncryptionMode (any integer type accepted)
    Secret1 = 1, // ByteArray, required (AES key)
    Secret2 = 2, // ByteArray, optional (HMAC key for modes 10/11)
};

// Key 195. docs/protocol/photon-codes-reference.md §9; docs/protocol/photon-serialization.md §4
enum class PhotonConnectionProtocol : std::uint8_t {
    Udp             = 0, // VRChat default
    Tcp             = 1,
    WebSocket       = 4,
    WebSocketSecure = 5,
};

// Bit mask. Key 191, sent as Int. Default request value 0x23 (VRChat sends 35); the
// VRChat GameServer echoes 0x73 in the op 226 response.
// docs/protocol/photon-codes-reference.md §9; docs/protocol/photon-serialization.md §6.6
enum class PhotonRoomOptionFlags : std::int32_t {
    CheckUserOnJoin           = 0x01,
    DeleteCacheOnLeave        = 0x02, // set when CleanupCacheOnLeave (default)
    SuppressRoomEvents        = 0x04,
    PublishUserId             = 0x08,
    DeleteNullProps           = 0x10,
    BroadcastPropsChangeToAll = 0x20, // default on
    SuppressPlayerInfo        = 0x40, // since R5
};

// Bit mask. Key 234. docs/protocol/photon-codes-reference.md §9
enum class PhotonWebFlags : std::uint8_t {
    HttpForward    = 0x01, // RaiseEvent sends 234 only when this bit is set
    SendAuthCookie = 0x02, // Leave: forward auth cookie to webhooks (contents out of scope)
    SendSync       = 0x04,
    SendState      = 0x08,
};

// ---------------------------------------------------------------------------
// Message bodies
// ---------------------------------------------------------------------------

// One entry of a ParameterTable. A duplicate key overwrites the earlier value.
// docs/protocol/photon-serialization.md §3.8
struct PhotonParameter {                       // variable size; parse in member order
    PhotonParameterCode       key;             // 0x00
    std::vector<std::uint8_t> value;           // 0x01 typed value: type byte, then the body that type selects
                                               // (photon_ser::P18TypedValue); kept raw
};

// Message types 2 Operation and 6 InternalOperationRequest.
// docs/protocol/photon-serialization.md §3.8
struct PhotonOperationRequest {                // variable size; parse in member order
    PhotonOperationCode          code;         // 0x00 internal ops (type 6): 0 = ExchangeKeys
    std::vector<PhotonParameter> params;       // 0x01 u8 count (Protocol16: u16 count BE, shifting later
                                               // bytes by 1), then count x PhotonParameter
};

// Message types 3 OperationResponse and 7 InternalOperationResponse.
// In-world GameServer inventory (photon-wire-reference-2026-12-06.md): op 226 IN [seen:4], op 231 IN [seen:4].
// docs/protocol/photon-serialization.md §3.8
struct PhotonOperationResponse {               // variable size; parse in member order
    PhotonOperationCode          code;         // 0x00 operation being answered
    PhotonErrorCode              return_code;  // 0x01 i16, LE in Protocol18, BE in Protocol16.
                                               // [uncertain] Protocol18 order: LE per
                                               // docs/protocol/photon-serialization.md §3.8, BE per
                                               // docs/protocol/photon-codes-reference.md §2 and
                                               // photon-wire-reference-2026-12-06.md ("the BE int16", carrying
                                               // the 32752 op 226 reject with DebugMessage ""); every captured
                                               // code so far is 0, which does not distinguish
    std::optional<std::string>   debug_message; // 0x03 typed value: 08 Null (nullopt) or 07 String
                                               // (photon_ser::P18String); any other type is an error
    std::vector<PhotonParameter> params;       // u8 count (Protocol16: u16 count BE), then count x PhotonParameter
};

// Message type 4 Event, S->C. Photon.Client.EventData also names SenderKey and CustomDataKey bytes:
// the keys under which the sender actor (254) and the custom data (245) ride.
// docs/protocol/photon-serialization.md §3.8; docs/protocol/photon-wire-reference-2026-12-06.md
struct PhotonEventData {                       // variable size; parse in member order
    std::uint8_t                 code;         // 0x00 PhotonEventCode, or a VRChat event code (vrc_events)
    std::vector<PhotonParameter> params;       // 0x01 u8 count (Protocol16: u16 count BE), then count x
                                               // PhotonParameter. Sender actor in key 254 (Int), custom
                                               // content in key 245
};

// Message type 5 DisconnectReason, S->C. Photon.Client.DisconnectMessage {short Code, string
// DebugMessage, ParameterDictionary Parameters}; the client then reports a photon_transport::PhotonStatusCode.
// docs/protocol/photon-serialization.md §3.8; docs/protocol/photon-deep-transport.md §8
struct PhotonDisconnectMessage {               // variable size; parse in member order
    std::int16_t                 code;         // 0x00 disconnect code. [uncertain] byte order: assumed LE in
                                               // Protocol18; the only source (SE-P18) reads it BE
    std::optional<std::string>   debug_message; // 0x02 typed value: 08 Null (nullopt) or 07 String
    std::vector<PhotonParameter> params;       // u8 count (Protocol16: u16 count BE), then count x PhotonParameter
};

// The F3 <type> envelope; one per transport command payload.
// docs/protocol/photon-serialization.md §4
struct PhotonEnvelope {                        // variable size; parse in member order
    photon_transport::PhotonMessageHeader header; // 0x00 F3, then type: bits 6-0 PhotonMessageType,
                                               // bit 7 PhotonEnvelopeFlag; magic other than F3 is invalid
    std::variant<std::vector<std::uint8_t>,    // ciphertext (bit 7 set; photon_transport), or raw bytes for
                                               // types 0 Init, 1 InitResponse, 8 Message, 9 RawMessage
                 PhotonOperationRequest,       // type 2, 6
                 PhotonOperationResponse,      // type 3, 7
                 PhotonEventData,              // type 4
                 PhotonDisconnectMessage>      // type 5
        body;                                  // 0x02 until end of payload; tag = type (bit 7 first, then
                                               // bits 6-0). Trailing bytes after a decoded body are an error
};

// ---------------------------------------------------------------------------
// Parameter sets (decoded ParameterTables)
// ---------------------------------------------------------------------------

// Internal op 0 ExchangeKeys, C->S as InternalOperationRequest (type 6): DH key
// exchange on the NameServer before authenticating. The InternalOperationResponse
// (type 7, op 0) returns the server key in key 1 (ByteArray, non-empty); see
// photon_transport. docs/protocol/photon-transport.md §8.1
struct OpExchangeKeysParams {
    std::vector<std::uint8_t> client_key;      // key 1 (FindFriendsRequestList), ByteArray; client DH public key
};

// Op 230 Authenticate / op 231 AuthenticateOnce, full form (NameServer). Sent reliable
// and payload-encrypted. Captured op 231 request is exactly these 7 keys in this order:
// 195, 193, 220, 224, 210, 217, 216.
// docs/protocol/photon-serialization.md §6.3; docs/protocol/captures/op231-op226-flow-2026-12-07.md
struct OpAuthenticateParams {
    std::optional<std::uint8_t> lobby_stats;   // key 211 (LobbyStats), Boolean; only if op 230 and lobby stats are wanted
    std::optional<PhotonConnectionProtocol> expected_protocol; // key 195 (ExpectedProtocol), Byte; only if op 231
                                               // (required there). VRChat 0 Udp [seen:1]
    std::optional<PhotonEncryptionMode> encryption_mode; // key 193 (EncryptionMode), Byte; only if op 231
                                               // (required there). VRChat 13 [seen:1]
    std::string   app_version;                 // key 220 (AppVersion), String; VRChat build string,
                                               // "Release_1936_2.5" [seen:1]
    std::string   application_id;              // key 224 (ApplicationId), String;
                                               // "bf0942f7-9935-4192-b359-f092fa85bef1" [seen:1]
    std::optional<std::string> region;         // key 210 (Region), String; only if non-empty. VRChat sends it,
                                               // "usw" [seen:1]
    std::optional<std::string> user_id;        // key 225 (UserId), String; only if set. VRChat does not send it
    std::optional<PhotonCustomAuthenticationType> client_authentication_type; // key 217 (ClientAuthenticationType),
                                               // Byte; only if auth type != None (255). VRChat 0 Custom [seen:1]
    std::optional<std::string> client_authentication_params; // key 216 (ClientAuthenticationParams), String;
                                               // only if type != None and non-empty. VRChat (201 bytes) [seen:1]:
                                               // token=authcookie_<redacted>&user=usr_<redacted>&hwid=<redacted>
                                               // &platform=standalonewindows&unityVersion=6000.0.67f1-DWR, each
                                               // value URI-escaped. The token value is an auth cookie: opaque,
                                               // out of scope
    std::optional<std::vector<std::uint8_t>> client_authentication_data; // key 214 (ClientAuthenticationData),
                                               // raw typed value: 07 String, 0x43 ByteArray or 0x14 Dictionary
                                               // (photon_ser); only if type != None and POST data set.
                                               // VRChat does not send it
};

// Token shortcut for op 230/231 on Master and GameServer, sent reliable and
// unencrypted. Alternatively the token rides in the Init message (photon_transport);
// then no op is sent and the server answers with an unsolicited op 230/231 response.
// docs/protocol/photon-serialization.md §6.3
struct OpAuthenticateTokenParams {
    std::optional<std::uint8_t> lobby_stats;   // key 211 (LobbyStats), Boolean; only if op 230 on the Master
                                               // and lobby stats are wanted
    std::string   secret;                      // key 221 (Secret; R5 name Token), String; token from the
                                               // previous auth response; opaque
};

// OperationResponse 230/231 with return code 0. Every key is optional; the NameServer
// response must carry 221 and 230. Captured NameServer op 231 response: 6 keys
// (196, 230, 221, 245, 225, 192).
// docs/protocol/captures/op231-op226-flow-2026-12-07.md
struct AuthResponseParams {
    std::optional<std::string> address;        // key 230 (Address), String; only on the NameServer. Master
                                               // host:port, "GCSC1144.exitgames.com:5055" [seen:1]. Rewritten
                                               // to the alternative UDP port when enabled
    std::optional<std::string> secret;         // key 221 (Secret / Token), String; replaces the stored token
                                               // whenever present. ~6636 bytes, valid UTF-8 (base64-like)
                                               // [seen:1]; opaque, out of scope. [uncertain]
                                               // docs/protocol/photon-deep-events.md §3 calls the retail
                                               // GameServer op 231 response's 221 binary, "not a UTF-8 string"
                                               // NOT non-UTF-8 heap data: an earlier heap-scan capture mis-sized
                                               // it; the managed byte[] capture shows a clean String
    std::optional<std::string> user_id;        // key 225 (UserId), String; assigned Photon user id (GUID) [seen:1]
    std::optional<std::string> nick_name;      // key 202 (NickName), String
    std::optional<std::string> cluster;        // key 196 (Cluster), String; "default" [seen:1]
    std::optional<std::vector<std::uint8_t>> encryption_data; // key 192 (EncryptionData), raw typed value:
                                               // photon_ser::P18Dictionary (Hashtable also accepted), keys
                                               // PhotonEncryptionDataParameters. Seen {0: mode Byte(13),
                                               // 1: ByteArray(32) secret} [seen:1]. Installs the datagram cipher
    std::optional<std::vector<std::uint8_t>> data; // key 245 (Data), raw typed value (any): custom-auth webhook
                                               // response. Seen Dictionary<String,Object>
                                               // {"Token": "authcookie_<redacted>"} [seen:1]; opaque, out of scope
    std::optional<std::int32_t> position;      // key 223 (Position), Int; seen in the VRChat GameServer op 231
                                               // response (Int(0)). TODO meaning. The GameServer answers the
                                               // token Init with op 231 [seen:4] (photon-wire-reference-2026-12-06.md)
};

// Op 218. Sent on the Master after AuthenticateOnce, only when lobby stats are
// enabled (VRChat config: not sent). docs/protocol/photon-serialization.md §6.2
struct OpServerSettingsParams {
    std::uint8_t  receive_lobby_stats;         // key 0 (ReceiveLobbyStats), Boolean
};

// Op 220 (NameServer). [uncertain] from docs/protocol/photon-serialization.md §6.2
// only; not checked against a capture. Response: key 210 Region (StringArray region
// codes) and key 230 Address (StringArray, parallel).
struct OpGetRegionsParams {
    std::string   application_id;              // key 224 (ApplicationId), String; sent encrypted
};

// Op 229. docs/protocol/photon-serialization.md §6.4
struct OpJoinLobbyParams {
    std::optional<std::string>     lobby_name; // key 213 (LobbyName), String; omitted (with 212) for the default lobby
    std::optional<PhotonLobbyType> lobby_type; // key 212 (LobbyType), Byte; omitted (with 213) for the default lobby
};

// The RoomOptionsToOpParameters block appended to op 227, to op 226 with
// CreateIfNotExists on the GameServer, and (with 251 instead of 248) to
// JoinRandomOrCreate. docs/protocol/photon-serialization.md §6.6
struct RoomOptionsParams {
    std::vector<std::uint8_t> game_properties; // key 248 (GameProperties; 251 in JoinRandomOrCreate), raw typed
                                               // value photon_ser::P18Hashtable; always. Keys in order: 253
                                               // IsOpen, 254 IsVisible, 250 PropsListedInLobby, custom props,
                                               // 255 MaxPlayers (if > 0), 249 CleanupCacheOnLeave=false (if
                                               // disabled). VRChat: 253 true, 254 false, 250 ObjectArray [], then
                                               // byte keys 2..7 (key 2 = instance token, opaque)
    std::uint8_t  cleanup_cache_on_leave;      // key 241 (CleanupCacheOnLeave), Boolean; always. VRChat true
    std::uint8_t  check_user_on_join;          // key 232 (CheckUserOnJoin), Boolean; always true
    std::optional<std::int32_t> player_ttl;    // key 235 (PlayerTTL), Int; only if > 0 or == -1
    std::optional<std::int32_t> empty_room_ttl; // key 236 (EmptyRoomTTL), Int; only if > 0
    std::optional<std::uint8_t> suppress_room_events; // key 237 (SuppressRoomEvents), Boolean; only if set
    std::optional<std::vector<std::string>> plugins; // key 204 (Plugins), StringArray; only if set
    std::optional<std::uint8_t> publish_user_id; // key 239 (PublishUserId), Boolean; only if set
    std::int32_t  room_option_flags;           // key 191 (RoomOptionFlags), Int; always. PhotonRoomOptionFlags;
                                               // VRChat 35 (0x23) [seen:1]
};

// Op 226. Same key set for Master (matchmaking) and GameServer (real join); GameServer-
// only keys are marked. Captured: JoinGame #1 (Master) is exactly {255, 215=1};
// JoinGame #2 (GameServer) is {255, 215, 249, 250, 248, 241, 232, 191} in that order.
// docs/protocol/captures/op231-op226-flow-2026-12-07.md
struct OpJoinGameParams {
    std::string   room_name;                   // key 255 (RoomName), String; required for join. VRChat: full
                                               // location string (contains user IDs; grammar in vrc_events)
    std::optional<PhotonJoinMode> join_mode;   // key 215 (JoinMode), Byte; omitted for plain join. 1 for
                                               // join-or-create (VRChat, both joins), 3 for rejoin
    std::optional<std::string> lobby_name;     // key 213 (LobbyName), String; only for join-or-create, if the
                                               // lobby has a name. VRChat: not sent
    std::optional<PhotonLobbyType> lobby_type; // key 212 (LobbyType), Byte; only with 213
    std::optional<std::vector<std::string>> add; // key 238 (ExpectedUsers), StringArray; only if non-empty.
                                               // VRChat: not sent
    std::optional<std::vector<std::uint8_t>> player_properties; // key 249 (PlayerProperties), raw typed value
                                               // photon_ser::P18Hashtable; only on the GameServer, if non-empty.
                                               // Custom props, then byte key 255 = nickname. VRChat sends
                                               // string-keyed props (vrc_events)
    std::optional<std::uint8_t> broadcast;     // key 250 (Broadcast), Boolean; only on the GameServer; always true
    std::optional<RoomOptionsParams> room_options; // keys 248, 241, 232, ... 191; only on the GameServer for
                                               // join-or-create / create
};

// Op 227. docs/protocol/photon-serialization.md §6.6
struct OpCreateGameParams {
    std::optional<std::string> room_name;      // key 255 (RoomName), String; server picks one if omitted
    std::optional<std::string> lobby_name;     // key 213 (LobbyName), String; only if the lobby has a name
    std::optional<PhotonLobbyType> lobby_type; // key 212 (LobbyType), Byte; only with 213
    std::optional<std::vector<std::string>> add; // key 238 (ExpectedUsers), StringArray; only if non-empty
    std::optional<std::vector<std::uint8_t>> player_properties; // key 249 (PlayerProperties), raw typed value
                                               // photon_ser::P18Hashtable; only on the GameServer, if non-empty
    std::optional<std::uint8_t> broadcast;     // key 250 (Broadcast), Boolean; only on the GameServer; true
    std::optional<RoomOptionsParams> room_options; // keys 248, 241, 232, ... 191; only on the GameServer
};

// Op 225. [uncertain] keys from docs/protocol/photon-serialization.md §6.6 only; not
// checked against a capture.
struct OpJoinRandomGameParams {
    std::vector<std::uint8_t> game_properties; // key 248 (GameProperties), raw typed value photon_ser::P18Hashtable;
                                               // expected room properties filter (incl. 255 MaxPlayers as Byte)
    std::optional<PhotonMatchmakingMode> match_making_type; // key 223 (MatchMakingType), Byte; only if not FillRoom
    std::string   lobby_name;                  // key 213 (LobbyName), String
    PhotonLobbyType lobby_type;                // key 212 (LobbyType), Byte
    std::string   data;                        // key 245 (Data), String; SQL filter
    std::vector<std::string> add;              // key 238 (ExpectedUsers), StringArray
    std::optional<PhotonJoinMode> join_mode;   // key 215 (JoinMode), Byte; only for JoinRandomOrCreate: 1, plus
                                               // 255 and the room options with create-room properties in 251
};

// Successful Master response to op 226/227. docs/protocol/photon-serialization.md §6.2
struct GameServerTicketParams {
    std::string   address;                     // key 230 (Address), String; GameServer host:port
    std::optional<std::string> room_name;      // key 255 (RoomName), String; falls back to the requested name,
                                               // error if neither
};

// Successful GameServer response to op 226/227. VRChat values from a retail capture
// decoded in docs/protocol/photon-deep-events.md §4.2 (frame op226_IN_3_t32199.hex).
struct JoinResponseParams {
    std::int32_t  actor_nr;                    // key 254 (ActorNr), Int; local actor number
    std::vector<std::uint8_t> game_properties; // key 248 (GameProperties), raw typed value photon_ser::P18Hashtable;
                                               // room properties; key 248 = MasterClientId
    std::optional<std::int32_t> master_client_id; // key 203 (MasterClientId), Int
    std::optional<std::vector<std::uint8_t>> player_properties; // key 249 (PlayerProperties), raw typed value
                                               // photon_ser::P18Hashtable: Int actorNr -> Hashtable props; server
                                               // values override requested ones
    std::optional<std::vector<std::int32_t>> actor_list; // key 252 (ActorList), IntArray; all actor numbers
    std::optional<std::int32_t> room_option_flags; // key 191 (RoomOptionFlags), Int; PhotonRoomOptionFlags. Seen
                                               // from VRChat: 115 (0x73) [seen:1]. TODO whether always present
    std::optional<std::string> plugin_name;    // key 201 (PluginName), String; seen from VRChat: "Network"
                                               // [seen:1]. TODO whether always present
    std::optional<std::string> plugin_version; // key 200 (PluginVersion), String; seen from VRChat: "1" [seen:1].
                                               // TODO whether always present
};

// Op 254. VRChat sends no keys. docs/protocol/photon-serialization.md §6.4
struct OpLeaveParams {
    std::optional<std::uint8_t> is_inactive;   // key 233 (IsInactive), Boolean; true to stay as inactive
    std::optional<std::uint8_t> event_forward; // key 234 (EventForward), Byte; PhotonWebFlags, 0x02 SendAuthCookie
};

// Op 253. PhotonEventCaching says which caching values drop keys. Transport options
// (reliability, channel, encryption) are not serialized.
// docs/protocol/photon-serialization.md §6.7
struct OpRaiseEventParams {
    std::optional<PhotonEventCaching> cache;   // key 247 (Cache), Byte; only if != DoNotCache. Slice ops and 7
                                               // send only this key
    std::optional<std::vector<std::int32_t>> actor_list; // key 252 (ActorList), IntArray; target actors. First
                                               // match of 252 / 240 / 246 is sent
    std::optional<std::uint8_t> group;         // key 240 (Group), Byte; only if != 0 and no 252. Interest group
    std::optional<PhotonReceiverGroup> receiver_group; // key 246 (ReceiverGroup), Byte; only if != Others and
                                               // no 252 / 240
    std::optional<std::uint8_t> event_forward; // key 234 (EventForward), Byte; PhotonWebFlags; only if
                                               // HttpForward is set
    std::uint8_t  code;                        // key 244 (Code), Byte; event code (VRChat codes in vrc_events)
    std::optional<std::vector<std::uint8_t>> data; // key 245 (Data), raw typed value (any); content. VRChat
                                               // sometimes omits it (e.g. code 34 after join)
};

// Op 252, actor or room. docs/protocol/photon-serialization.md §6.8
struct OpSetPropertiesParams {
    std::vector<std::uint8_t> properties;      // key 251 (Properties), raw typed value photon_ser::P18Hashtable
    std::optional<std::int32_t> actor_nr;      // key 254 (ActorNr), Int; only for an actor target
    std::uint8_t  broadcast;                   // key 250 (Broadcast), Boolean; always, true
    std::optional<std::vector<std::uint8_t>> expected_values; // key 231 (ExpectedValues), raw typed value
                                               // photon_ser::P18Hashtable; only if non-empty (CAS values)
    std::optional<std::uint8_t> event_forward; // key 234 (EventForward), Byte; PhotonWebFlags
};

// Op 248. docs/protocol/photon-serialization.md §6.4
struct OpChangeGroupsParams {
    std::optional<std::vector<std::uint8_t>> remove; // key 239 (Remove), ByteArray of groups; [uncertain] empty
                                               // array = all groups
    std::optional<std::vector<std::uint8_t>> add; // key 238 (Add), ByteArray of groups; [uncertain] empty
                                               // array = all groups
};

// Op 222. [uncertain] from docs/protocol/photon-serialization.md §6.4 only; not
// checked against a capture. Response: key 1 online list (bool[]), key 2 room id
// list (StringArray).
struct OpFindFriendsParams {
    std::vector<std::string> find_friends_request_list; // key 1 (FindFriendsRequestList), StringArray; user ids
    std::optional<std::int32_t> find_friends_options; // key 2 (FindFriendsOptions), Int; flags
};

// Event 255 Join, S->C. docs/protocol/photon-serialization.md §6.9
struct EvJoinParams {
    std::int32_t  actor_nr;                    // key 254 (ActorNr), Int; event ignored without it
    std::optional<std::vector<std::uint8_t>> player_properties; // key 249 (PlayerProperties), raw typed value
                                               // photon_ser::P18Hashtable; joiner props
    std::optional<std::vector<std::int32_t>> actor_list; // key 252 (ActorList), IntArray; read only when the
                                               // joiner is the local actor
};

// Event 254 Leave, S->C. docs/protocol/photon-serialization.md §6.9
struct EvLeaveParams {
    std::int32_t  actor_nr;                    // key 254 (ActorNr), Int
    std::optional<std::uint8_t> is_inactive;   // key 233 (IsInactive), Boolean; true keeps the actor as inactive
    std::optional<std::int32_t> master_client_id; // key 203 (MasterClientId), Int; new master (applied before
                                               // the leave is raised)
};

// Event 253 PropertiesChanged, S->C. In-world VRChat inventory: IN [seen:4]
// (photon-wire-reference-2026-12-06.md, labelled "raised-event echo / properties").
// docs/protocol/photon-serialization.md §6.9
struct EvPropertiesChangedParams {
    std::optional<std::int32_t> target_actor_nr; // key 253 (TargetActorNr), Int; 0 or absent = room
    std::vector<std::uint8_t> properties;      // key 251 (Properties), raw typed value photon_ser::P18Hashtable;
                                               // changed keys. Room key 248 switches master
};

// Event 251 ErrorInfo, S->C. docs/protocol/photon-serialization.md §6.9
struct EvErrorInfoParams {
    std::string   info;                        // key 218 (Info), String; error text
};

// Event 223 AuthEvent, S->C. docs/protocol/photon-serialization.md §6.9
struct EvAuthEventParams {
    std::string   secret;                      // key 221 (Secret / Token), String; new token, replaces the
                                               // stored one (opaque)
};

// Event 226 AppStats, S->C. [uncertain] from docs/protocol/photon-serialization.md
// §6.9 only; not checked against a capture. Event 226 IN was seen twice on the VRChat
// GameServer [seen:2], labelled "(actor join broadcast)" in photon-wire-reference-2026-12-06.md;
// [uncertain] that label conflicts with Photon's 226 = AppStats (join is 255); payload not decoded.
struct EvAppStatsParams {
    std::int32_t  peer_count;                  // key 229 (PeerCount), Int
    std::int32_t  game_count;                  // key 228 (GameCount), Int
    std::int32_t  master_peer_count;           // key 227 (MasterPeerCount), Int
};

// Event 224 LobbyStats, S->C. [uncertain] from docs/protocol/photon-serialization.md
// §6.9 only; not checked against a capture.
struct EvLobbyStatsParams {
    std::vector<std::string>     lobby_name;   // key 213 (LobbyName), StringArray; lobby names
    std::vector<PhotonLobbyType> lobby_type;   // key 212 (LobbyType), ByteArray; lobby types
    std::vector<std::int32_t>    peer_count;   // key 229 (PeerCount), IntArray; peers per lobby
    std::vector<std::int32_t>    game_count;   // key 228 (GameCount), IntArray; rooms per lobby
};

} // namespace photon_msg

// Example: VRChat op 226 JoinGame #2 success response, GameServer -> client, from the
// retail client (frame op226_IN_3_t32199.hex, decoded in docs/protocol/photon-deep-events.md
// §4.2 and docs/protocol/photon-codes-reference.md §11). The capture read a fixed
// window; the message is the first 61 bytes. Contains no secrets.
//   00  F3                         PhotonEnvelope.magic
//   01  03                         PhotonEnvelope.type        3 OperationResponse, not encrypted
//   02  E2                         PhotonOperationResponse.code  226 JoinGame
//   03  00 00                      return_code                0 Ok (i16 LE)
//   05  08                         debug_message              Null
//   06  05                         params                     5 entries:
//   07  FE 0B 01                     key 254 ActorNr          Int1 1 (local actor 1)
//   0A  F8 15 0A                     key 248 GameProperties   Hashtable, 10 entries:
//   0D  03 FE 1B                       Byte 254 IsVisible       false
//   10  03 FD 1C                       Byte 253 IsOpen          true
//   13  03 07 1B                       Byte 7 (VRChat key)      false
//   16  03 F8 0B 01                    Byte 248 MasterClientId  Int1 1
//   1A  03 F6 1E                       Byte 246 PlayerTtl       IntZero
//   1D  03 F5 1E                       Byte 245 EmptyRoomTtl    IntZero
//   20  03 06 1C                       Byte 6 (VRChat key)      true
//   23  03 F3 1E                       Byte 243 MaxPlayersInt   IntZero
//   26  03 05 1B                       Byte 5 (VRChat key)      false
//   29  03 FF 22                       Byte 255 MaxPlayers      ByteZero
//   2C  BF 0B 73                     key 191 RoomOptionFlags  Int1 115 (0x73)
//   2F  C9 07 07 4E 65 74 77 6F 72 6B  key 201 PluginName   String "Network"
//   39  C8 07 01 31                  key 200 PluginVersion    String "1"
