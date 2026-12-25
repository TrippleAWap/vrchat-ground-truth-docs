// Format:  VRChat events: VRChat's application layer on Photon Realtime. The custom event
//          codes a client raises with op 253 RaiseEvent (and receives as EventData), the
//          param-245 payload of each code, the moderation sub-protocol inside event 33, the
//          actor and room properties in the join request, and VRChat's values for the
//          op 231 / op 226 parameters. Sits above photon-messages.hpp (photon_msg), which
//          sits above photon-serialization.hpp (photon_ser, Protocol18 value encoding) and
//          photon-transport.hpp (photon_transport, eNet commands, fragmentation, encryption).
// Covers:  two eras, labels as in docs/protocol/vrchat-photon.md: CURRENT (2025-2026
//          captures, Photon Realtime v5) and HIST-2021 (PUN era). `since`/`through` name an
//          era, or a VRChat build number where one is known. Current layouts keep the base
//          name; HIST-2021 layouts that differ are `<Name>V1` (`through HIST-2021`).
//          Facts marked `rev UnityFramework+0x...` are from the iOS client 2026.4.1.
//          Out of scope: movement and the serializer-event headers (vrchat-movement.hpp), the
//          FlatBuffers that follow those headers (vrchat-flatbuffers.hpp), avatar bundle
//          contents (unity-assetbundle.hpp), EasyAntiCheat (event 66, listed as opaque).
// Order:   byte[] payloads (events 1, 6, 10, 11, the sync header of 7/14/16/17, the event-74
//          vectors) are VRChat-defined: little-endian, two's complement, unaligned, offsets
//          from the start of the byte[] content (after Protocol18's type byte and varuint
//          length). BE fields are marked: the HIST-2021 event-6 record (VrcRpcV1) and the
//          Photon custom types V/Q (Photon Protocol.Serialize).
//          Keyed payloads (Photon Hashtable, Dictionary<byte,object>, object[], operation
//          parameters) have no offsets: members hold the decoded values in wire or insertion
//          order, and each comment starts with `key <k>`, `[<index>]` or `param <p>`, then
//          the Protocol18 value type as in photon-serialization.hpp (Byte, Bool, Short, Int,
//          Float, String, ByteArray, IntArray, StringArray, ObjectArray, Array, Hashtable,
//          Dictionary, Null). Protocol18 picks a compact integer form on the wire (Int1, Int2,
//          CompressedInt, IntZero, ...); decoders accept every form, and `Int` means any
//          32-bit integer form. Bool is held as std::uint8_t 0/1. "raw Protocol18 value" is
//          a std::vector<std::uint8_t> with the value as on the wire (type code + content),
//          left undecoded here. Strings are UTF-8. Server time is the Photon server clock:
//          an i32 millisecond counter that wraps and may be negative. Event codes: decimal.
// Sources: docs/protocol/vrchat-photon.md, docs/protocol/photon-deep-events.md, retail
//          client captures (2026-12-06, 2026-12-07 builds; cited per type as "retail
//          capture"), third-party readers named in vrchat-photon.md (VRCX, VoxTrace,
//          OptoCloud, XanotyPhoton, Harmonyasha); docs/protocol/captures/op231-op226-flow-2026-12-07.md;
//          docs/protocol/photon-wire-reference-2026-12-06.md (in-world inventory);
//          docs/protocol/vrchat-movement-avatars.md §2 (avatarDict); UnityFramework of the iOS
//          client 2026.4.1 (bundle version 2026.4.10100, sha256 4005f3950c7be108..., RVA = file offset).
// Notes:   Layering: UDP datagram (photon-transport.hpp: eNet command, GCM datagram encryption)
//          -> Photon message F3 <type> (photon-messages.hpp, photon-serialization.hpp) ->
//          out: OperationRequest op 253 RaiseEvent (VrcRaiseEventRequest): 244 Code = VRChat
//          event code (VrcEventCode), 245 Data = payload (one struct per event), 252 / 246 / 247
//          = targets, receiver group, cache; in: EventData, Code = VRChat event code
//          (VrcEventDataEnvelope): 245 Data = payload, 254 = sender actor (0 = server).
//          Payload families: byte[] with LE header: 1 voice, 6 RPC, 12 movement
//          (vrchat-movement.hpp), 7/9/10/11/13/14/15/16/17/61 object state (headers in
//          vrchat-movement.hpp, FlatBuffers in vrchat-flatbuffers.hpp). Dictionary<byte,object>: 18 Udon RPC, 33 moderation, 34 rate
//          limits, 74 world objects, 76 emoji. Hashtable: 42 user state, 202 instantiate.
//          object[]: 24/25 snapshot chunks, 51, 53, 70, 71. Scalar or none: 2 string, 3/5/20
//          none, 8 bool, 22 int[2], 35 null, 40 short, 43 string, 44 byte.
//          Serializer events: one client component sends the state of every networked object and picks the
//          code from the object, not from its content (rev UnityFramework+0x16908B4):
//            player: 12 (its own format) / 13 (32-bit FlatBuffer);
//            object with an UdonBehaviour: 10 manual / 17 continuous sync (8-bit), 11 (32-bit);
//            the same on a player object (PlayerObject): 61 manual / 14 continuous (8-bit), 15 (32-bit);
//            other objects: 7 or 16 (8-bit), 9 (32-bit). 16 and one path to 7 belong to a separate
//            mode of the serializer; [uncertain] sparse.
//          Codes the 2026.4.1 client has constants for that no source here explains: 0, 15 (see above),
//          27, 29, 30, 52, 61 (see above), 72, 77, 78, 197, 198, 199.
//          Join: op 231 -> op 226 #1 -> op 226 #2 -> post-join raises 34, 202, 3. Op 231 param 216
//          is VrcAuthQueryString; op 226 #2 is VrcJoinGameRequest, whose 248 is VrcGameProperties
//          (VrcGamePropertyKey) and 249 VrcPlayerPropertiesSent; peers later see
//          VrcActorPropertiesReceived.
//          Event 202 (retail capture): the raise has only params 244/245 and payload keys
//          0/4/6/7: no 247 cache parameter and no position/rotation keys 1/2. The view-id
//          multiplier is 100000 (actor 1 -> 100001), which settles vrchat-photon.md §10 item 5.
//          Event 33/20 reply: retail sends {3: string[2][], 12: IntArray [1], 0: 20}; the reply
//          reuses sub-type 20, not the HIST-2021 name "Reply_PlayerMods" (21).
//          Event 60: retail client -> server is IntArray [1] (actor numbers), not the string[] of
//          user ids in vrchat-photon.md §6.14; server -> client is i32[][] [[1, 1]]. Each inner
//          array is [allowed..., actor]: the last element is the actor the list belongs to, the
//          rest its allowed set [disasm 2026.4.1: @0x221D390, @0x3785268].
//          Event 34 request: photon-deep-events.md:231 says the outgoing 34 carries a byte[]; the
//          retail frame is f3 02 fd 01 f4 03 22, one parameter, no 245. The request has no
//          payload; the doc misread trailing bytes.
//          Event 24: the retail chunk starts 1F 8B: gzip, like 25 (vrchat-photon.md §6.10 lists
//          it as TODO).
//          Event 11: older notes say network id, message id, chunk counter. It is network id, server
//          time, u8 slice index, u8 slice count (vrc_movement::VrcMoveBunchHeader).
//          Event 23 is raised by retail with 246 = 1 and object[] { int[] [] }. The client raises it just
//          before the event-25 world state, from its list of PhotonViews.
//          modTag: CURRENT clients send modTag = false, so the key is present for every player
//          and its presence alone would flag everyone; the HIST-2021 VRCX heuristic does not carry
//          over. Player properties: vrchat-photon.md §4.1 lists useImpostorAsFallback = True and
//          no faceTrackingVersion/modTag; the 2026-12-06 capture sends false and both extra keys
//          (the capture is newer; the doc is stale). Retail sends groupOnNameplate as "" when
//          there is no group. Game property 4: older notes show an obfuscated enum "Active"; the
//          reassembled retail request has Int 225.
// TODO:    open questions:
//          1. Event 33/20 reply key 12: meaning.
//          2. Event 24: whether it carries vrc_fb::Fb32WorldMetadata like event 25.
//          3. What selects event 7 or 16 for objects without Udon.
//          4. Event 23: which views it lists; codes 21, 26, 28, 67.
//          5. Game properties 3-7: meaning.
//          6. Event 1 CURRENT field widths and byte order are inferred.
//          7. Event 6 CURRENT 26-byte header layout.
//          8. Event 8 outgoing table: record widths, compressed/plain discriminator, compression.
//          9. Event 18: key 255, which the 2026.4.1 client neither sends nor reads.
//          10. Event 34 CURRENT value unit (cooldown ms vs events/s).
//          11. Event 4 payload type, event 51 fields 1-2, event 53 element 0, event 74 keys
//              7/8/9/11, event 40 CURRENT meaning.
//          12. Event 70 vs 74 for portals: which the CURRENT client uses for what is unsettled.
//          13. Op 231 ExpectedProtocol meaning.
//          14. Send channels and delivery modes per event family are not public.
//          15. Raw bytes for two examples: the retail event-202 raise and the incoming 33/21
//              list-form event are known only as decoded values (photon-deep-events.md §2 has the
//              202 values); their raw bytes are not recorded under docs/protocol/, so there is no
//              byte example for them. Record the frames (redacted) to restore those examples.
//          16. Event 34: keys 1, 3-10, 12, 13, 15-18 have known types but no known meaning.
// History: 2026-12-24 added the per-event-code delivery/priority/limit table and the object-channel pools [disasm 2026.4.1]
//          2026-12-24 event 60 server -> client i32[][]: each inner array is [allowed..., actor], the last
//                     element being the actor the list belongs to [disasm 2026.4.1: @0x221D390, @0x3785268]
//          2026-12-23 event 34 carries 19 keys (were 0 and 2): limit buckets (14), face-tracking setting (19) and
//                     others with known types only, from the iOS 2026.4.1 client
//          2026-12-22 from the iOS 2026.4.1 client: event 18 keys 3 and 5 (key 3 is a component index, not an
//                     argument count), name hash (Fletcher-32) and splitting; event 11 is a 10-byte header
//                     (was 8); events 15 and 61 added; meaning of 7/9/10/11/14/16/17 by object type; user
//                     record flags 0x80..0x1000 and 0x20 = profile banner; event 74 kinds 3, 6, 7 and ops 2, 3
//          2026-12-22 added UdonNetworkLimits (official Creator Docs limits, until now only in the notes)
//          2026-12-21 moved the overview and open questions of vrchat-events.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 VrcJoinGameRequest members put in wire order (255, 215, 249, 250, 248, 241, 232,
//                     191) per op231-op226-flow-2026-12-07.md; op 231 AppVersion value recorded
//                     (Release_1936_2.5); VrcActorPropertiesReceived avatarDict / favatarDict typed as
//                     VrcAvatarDict (was raw); event 66 points to vrchat-eac.hpp
//          2026-12-21 converted from vrchat-events.md to a plain C++ header; no layout changes
//          2026-12-06 op 226 param 249: retail capture sends faceTrackingVersion and modTag,
//                     and useImpostorAsFallback false (vrchat-photon.md §4.1 is stale)
//          2022+      event 1 dropped the sender actor number (VrcVoicePacketV1 -> VrcVoicePacket);
//                     exact date TODO
//          2022       event 42 added in build 1169 (changed properties only)
#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "vrchat-movement.hpp"    // lower layer: sync headers, vector types
#include "vrchat-flatbuffers.hpp" // lower layer: object-state and event-argument tables

namespace vrc_events {

// ---------------------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------------------

// Op 253 param 244 (outgoing); EventData.Code (incoming). Era CURRENT. HIST-2021 meanings
// are in VrcEventCodeV1 (do not dispatch CURRENT traffic on that one).
// Codes 223 (AuthEvent), 226 (AppStats, sender -1), 253 (PropertiesChanged), 254 (Leave)
// and 255 (Join) are Photon LoadBalancing events, not VRChat ones: photon-messages.hpp.
// Direction from photon-deep-events.md §2 (its "in" = S->C, "out" = C->S, "in+out" = both).
// docs/protocol/vrchat-photon.md §6.0, docs/protocol/photon-deep-events.md §2, retail captures
enum class VrcEventCode : std::uint8_t {
    Voice                 = 1,   // both. USpeak/Opus voice, byte[]; VrcVoicePacket. [uncertain] CURRENT widths inferred
    ExecutiveMessage      = 2,   // S->C. Server text shown on screen / disconnect reason; VrcExecutiveMessage
    SyncRequest           = 3,   // both: raised after join with param 252 = [actor], received per photon-deep-events.md. Empty event aimed at one actor
    MasterSync            = 4,   // S->C. [uncertain] "Master sync"; VRCX treats it as master changed. Payload type TODO
    DataSyncRequest       = 5,   // both: raised with param 252 = [master], received per photon-deep-events.md. Empty event aimed at the master
    Rpc                   = 6,   // both. RPC trigger, byte[]; VrcRpc. [uncertain] 26-byte header unknown
    UnreliableObjectSync  = 7,   // both. State of an object without Udon, 8-bit FlatBuffer; vrc_movement::VrcMoveObjectSyncPayload. Older notes: drones, can carry movement
    Interest              = 8,   // both. Interest management; VrcInterestPayload. [uncertain] reason not recorded on the source page
    ReliableSerialization = 9,   // both. State of an object without Udon, 32-bit FlatBuffer; vrc_movement::VrcMoveBunchPayload. Not seen in CURRENT captures; the 2026.4.1 client still sends it
    UdonSceneSync         = 10,  // both. Udon object with manual sync, 8-bit FlatBuffer; VrcUdonSceneSync
    UdonPlayerSync        = 11,  // both. Udon object whose state needs the 32-bit FlatBuffer, in slices; VrcUdonPlayerSync. NOT player objects: those use 14, 15 and 61
    Movement              = 12,  // both. Player movement / IK; vrc_movement::VrcMovePayload
    AvatarParameters      = 13,  // both. Player state in a 32-bit FlatBuffer (avatar parameters, PhysBones, stations, player data), ~20 Hz; vrc_movement::VrcMoveBunchPayload
    Props                 = 14,  // both. Udon on a player object, continuous sync, 8-bit FlatBuffer; vrc_movement::VrcMoveObjectSyncPayload. Older notes call it props
    PlayerObjectSync32    = 15,  // both. Udon on a player object, 32-bit FlatBuffer; vrc_movement::VrcMoveBunchPayload. Name is ours; not captured
    ObjectSync            = 16,  // both. State of an object without Udon, 8-bit FlatBuffer; vrc_movement::VrcMoveObjectSyncPayload. [uncertain] what separates it from 7
    Pickup                = 17,  // both. Udon object with continuous sync, 8-bit FlatBuffer, such as a synced VRCPickup (retail capture); vrc_movement::VrcMoveObjectSyncPayload
    UdonRpc               = 18,  // both. Udon network event; VrcUdonRpc
    JoinWorld             = 20,  // S->C. "Join world", sender 0, no payload
    Unknown21             = 21,  // TODO seen in captures, purpose and payload unknown (docs/protocol/vrchat-photon.md:350)
    TakeOwnership         = 22,  // both. [viewId, newOwner]; VrcTakeOwnership
    Unknown23             = 23,  // C->S. Raised just before the world state (25); 246 = 1 (All), payload object[] { IntArray }: [uncertain] view ids, taken from the client's PhotonView list
    SnapshotIn            = 24,  // S->C. Instance snapshot chunk; VrcSnapshotChunkIn
    SnapshotOut           = 25,  // C->S. Snapshot chunk; VrcSnapshotChunkOut
    Unknown26             = 26,  // TODO seen in captures, purpose unknown (docs/protocol/vrchat-photon.md:350)
    Unknown28             = 28,  // TODO seen in captures; [uncertain] the actor number of the latest joiner, listed with a question mark in vrchat-photon.md §6.0
    Moderation            = 33,  // both. Moderation / ExecutiveAction; VrcModerationEvent, VrcModerationType
    RateLimitTable        = 34,  // both: C->S request (no payload), S->C server settings; VrcRateLimitTable. [uncertain] photon-deep-events.md §2 decodes an
                                 // outgoing 34 WITH a param-245 byte[] ("type 0x7f/binary form"); Harmonyasha Operations.md: no 245
    RateLimitUpdate       = 35,  // S->C. "Ping-ish", ~1 Hz, sender 0, Null payload; VrcRateLimitUpdate
    UserRecordUpdate      = 40,  // S->C. [uncertain] CURRENT meaning only "avatar refresh?". Short bit mask VrcUserRecordFlags; VrcUserRecordUpdate
    UserState             = 42,  // both. Changed actor properties of the sender; VrcUserState
    Chatbox               = 43,  // both. Chatbox message; VrcChatboxMessage
    Typing                = 44,  // both. Typing indicator; VrcTypingIndicator
    OnLoaded              = 51,  // S->C. "OnLoaded?" [viewId, bool, Dictionary[]], sender 0; VrcOnLoaded. [uncertain] name has a question mark in the source
    StorePurchase         = 53,  // S->C. Store purchase notice; VrcStorePurchase. [uncertain] one sample
    PhysBonesPermissions  = 60,  // both. Who may touch the sender's PhysBones (retail capture); VrcPhysBonesPermissions
    PlayerObjectManual    = 61,  // both. Udon on a player object, manual sync, 8-bit FlatBuffer; vrc_movement::VrcMoveObjectSyncPayload. Name is ours; not captured
    AntiCheat             = 66,  // both. EAC message relay (EOS AntiCheat blob in 245): vrchat-eac.hpp. In-world only, desktop only;
                                 // S->C 168x in the wire-reference inventory, 66 x213 in a VoxTrace idle session
    Unknown67             = 67,  // TODO labelled "AppId" by one source, payload unknown (docs/protocol/vrchat-photon.md:363)
    PortalLegacy          = 70,  // S->C. Portal path read by VRCX, sub-code in [0]; VrcPortalLegacy. [uncertain] VRCX only; 70 vs 74 for portals unsettled
    EmojiLegacy           = 71,  // S->C. Legacy emoji, replaced by 76; VrcEmojiLegacy. [uncertain] VRCX only
    PrivateAvatarToken    = 73,  // Private-avatar access token, single-use (per-file token for a non-public avatar's bundle). S->C [seen:1]
                                 // in photon-wire-reference-2026-12-06.md's inventory; photon-deep-events.md also decodes an outgoing (op 253)
                                 // frame whose 245 holds an ASCII file_<uuid>, the literal "security" and a binary token blob.
                                 // [uncertain] vrchat-photon.md §6.0 (Harmonyasha) says "not added YET"; payload type TODO
    WorldObject           = 74,  // both. World-object multiplexer (portal, pedestal, sticker, print, drone, props, warp); VrcWorldObject
    Emoji                 = 76,  // both. Emoji {0: id, 1: token}; VrcEmoji
    Instantiate           = 202, // both. PUN-style player instantiate of own VRCPlayer (retail capture); VrcInstantiate
};

// through HIST-2021 (PUN era). Auxiliary table: do not dispatch CURRENT traffic on it.
// Every value is [uncertain]: single-source historic notes.
// docs/protocol/vrchat-photon.md:331
enum class VrcEventCodeV1 : std::uint8_t {
    Voice                    = 1,   // [uncertain] i32 senderActorNr, i32 serverTicks, USpeak packets (VrcVoicePacketV1)
    ExecutiveMessage         = 2,   // [uncertain] kick / alert text
    PastEvents               = 3,   // [uncertain] request to the master on join, no data
    SyncEvents               = 4,   // [uncertain] master -> joiner, cached past events (format never published)
    SyncFinished             = 5,   // [uncertain] master -> joiner, no data
    ProcessEvent             = 6,   // [uncertain] SDK2 VRC_EventHandler RPC (VrcRpcV1)
    UnreliableSerialization  = 7,   // [uncertain] player IK, camera, muscles, ping
    InterestManagement       = 8,   // [uncertain] client {i32 viewId, u8, u8} records; server int[] of actors
    ReliableSerialization    = 9,   // [uncertain] AV3 params, Udon sync, late-join position
    ExecutiveAction          = 33,  // [uncertain] moderation (same key set as CURRENT)
    RatelimitValueSync       = 34,  // [uncertain] Dictionary<byte,int> code -> events/s (VrcRateLimitTableV1)
    RatelimitUpdate          = 35,  // [uncertain] Null or int[] of rate-limited actors, 1 Hz
    UserRecordUpdate         = 40,  // [uncertain] Short bit mask (VrcUserRecordFlags)
    UserRecordUpdate2        = 42,  // [uncertain] changed properties only; since build 1169
    PhysBonesPermissions     = 60,  // [uncertain] client string[] user ids, server i32[][]
    PunRpc                   = 200, // [uncertain] PUN RPC
    PunSendSerialize         = 201, // [uncertain] PUN SendSerialize
    PunInstantiation         = 202, // [uncertain] PUN Instantiation: player instantiate
    PunCloseConnection       = 203, // [uncertain] PUN CloseConnection
    PunDestroy               = 204, // [uncertain] PUN Destroy
    PunRemoveCachedRPCs      = 205, // [uncertain] PUN RemoveCachedRPCs
    PunSendSerializeReliable = 206, // [uncertain] PUN SendSerializeReliable
    PunDestroyPlayer         = 207, // [uncertain] PUN DestroyPlayer
    PunAssignMaster          = 208, // [uncertain] PUN AssignMaster
    PunOwnershipRequest      = 209, // [uncertain] PUN OwnershipRequest; rate limit 20/s
    PunOwnershipTransfer     = 210, // [uncertain] PUN OwnershipTransfer; rate limit 90/s
    PunVacantViewIds         = 211, // [uncertain] PUN VacantViewIds
    PunLevelReload           = 212, // [uncertain] PUN levelReload
};

// Incoming EventData param 254. Only the special values are listed; any positive value is
// a Photon actor number.
// docs/protocol/vrchat-photon.md §5, retail captures
enum class VrcSenderActor : std::int32_t {
    Server   = 0,  // server-originated or server-relayed events (8 in, 20, 24, 33 in, 35, 51, 53, 60 in, 66 in, 74 in); retail captures show it
                   // explicitly as IntZero (fe 1e, after param 245 on event 66: captures/eac-photon-plaintext.txt)
    AppStats = -1, // Photon event 226 AppStats. [uncertain] reason not recorded on the source page
};

// Event 33, key 0. HIST-2021 ModNetworkEvent table plus CURRENT 25.
// docs/protocol/vrchat-photon.md §6.7 (OptoCloud ExecutiveAction), retail capture
enum class VrcModerationType : std::uint8_t {
    EnforceModeration = 1,  // [uncertain] HIST-2021 name only; no CURRENT payload known
    Alert             = 2,  // [uncertain] alert: key 5 heading, key 2 text; HIST-2021 source only
    Warn              = 3,  // [uncertain] warning: key 5 heading, key 2 text; HIST-2021 source only
    Kick              = 4,  // [uncertain] kick notice, key 2 text; event 2 usually carries the reason
    VoteKick          = 5,  // [uncertain] HIST-2021 name only
    PublicBan         = 6,  // [uncertain] HIST-2021 name only
    Ban               = 7,  // [uncertain] HIST-2021 name only
    MicOff            = 8,  // [uncertain] mic turned off by a moderator; HIST-2021 source only
    MicVolumeAdjust   = 9,  // [uncertain] HIST-2021 name only
    FriendChange      = 10, // [uncertain] HIST-2021 name only
    WarpToInstance    = 11, // [uncertain] warp: key 8 world id, key 9 instance id; HIST-2021 source only
    TeleportUser      = 12, // [uncertain] HIST-2021 name only (key 6 location data)
    QueryOrMessage    = 13, // HIST-2021 "Query"; CURRENT templated message when key 2 is present (VrcModerationMessage)
    RequestPlayerMods = 20, // server asks for the client's block/mute lists; the client answers with the same sub-type (VrcPlayerModerationsReply) (retail capture)
    ReplyPlayerMods   = 21, // block/mute state of other viewers towards the local player (VrcPlayerModerationState) (retail capture)
    BlockUser         = 22, // [uncertain] HIST-2021 name only
    MuteUser          = 23, // [uncertain] HIST-2021 name only
    Message           = 25, // CURRENT templated moderation message (VrcModerationMessage)
};

// Keys of the event-33 Dictionary<byte,object> (OptoCloud ExecutiveAction names).
// docs/protocol/vrchat-photon.md §6.7, retail capture
enum class VrcModerationKey : std::uint8_t {
    Type          = 0,  // VrcModerationType
    TargetUser    = 1,  // target / viewer actor number; 0 or absent selects the list form of 33/21
    Message       = 2,  // text, or a template with {{name}} placeholders
    MainProperty  = 3,  // contextual; for 33/20 the string[2][] block/mute lists (retail capture)
    Heading       = 5,  // [uncertain] alert / warn heading; HIST-2021 source only
    LocationData  = 6,  // [uncertain] teleport target; HIST-2021 source only
    WorldId       = 8,  // [uncertain] warp target world; HIST-2021 source only
    InstanceId    = 9,  // [uncertain] warp target instance; HIST-2021 source only
    BlockedUsers  = 10, // Bool (single form) or IntArray of actors (list form)
    MutedUsers    = 11, // Bool (single form) or IntArray of actors (list form)
    Unknown12     = 12, // TODO meaning; IntArray [1] in the retail 33/20 reply (retail capture)
    Substitutions = 14, // Hashtable placeholder name -> value for templated messages
};

// Bit mask. Event 40 payload (a Photon Short). The values and names are the client's own;
// [uncertain] that CURRENT event 40 still carries them (listed only as "avatar refresh?").
// client enum (name obfuscated), iOS 2026.4.1; docs/protocol/vrchat-photon.md §6.9 (OptoCloud, 0x01..0x40)
enum class VrcUserRecordFlags : std::uint16_t {
    AVATAR                  = 0x0001,
    FALLBACK_AVATAR         = 0x0002,
    USER_ICON               = 0x0004,
    STATUS                  = 0x0008,
    ALLOW_AVATAR_COPYING    = 0x0010,
    PROFILE_BANNER          = 0x0020, // through HIST-2021: profile picture
    BIO                     = 0x0040,
    BIO_LINKS               = 0x0080,
    TAGS                    = 0x0100,
    PRONOUNS                = 0x0200,
    AGE_VERIFICATION_STATUS = 0x0400,
    AVATAR_LOOK             = 0x0800,
    PROFILE_DECORATIONS     = 0x1000,
};

// Event 8 param 245 form, selected by its Protocol18 value type. Values are the Protocol18
// type codes.
// docs/protocol/vrchat-photon.md §6.6
enum class VrcInterestForm : std::uint8_t {
    Flag   = 2,  // Bool (also BooleanFalse/BooleanTrue 27/28): CURRENT incoming, sender 0
    Table  = 67, // ByteArray (0x43): CURRENT outgoing packed (networkId, state) table, optionally compressed. [uncertain] record widths TODO
    Actors = 73, // IntArray (0x49) or all-int object[]: HIST-2021 server -> client actor list. [uncertain] HIST-2021 source only
};

// Event 74 key 0; an obfuscated enum when outgoing, serialized as its integer.
// The iOS 2026.4.1 client has 0, 3..8, 10 and 11; 1, 2 and 9 are from a third-party table
// (Harmonyasha Event74.md).
// client enum (name obfuscated), iOS 2026.4.1; docs/protocol/vrchat-photon.md §6.13
enum class VrcWorldObjectKind : std::uint8_t {
    Portal                  = 0,  // portal; key 2 is the owner usr_..., keys 132-135 world data
    AvatarPedestal          = 1,  // [uncertain] avatar pedestal (key 2 = file_...); not in 2026.4.1
    GiftDrop                = 2,  // [uncertain] VRC+ gift drop; also the legacy sticker id; not in 2026.4.1
    GiftDisplay             = 3,  // gift display
    Print                   = 4,  // print (key 128 = prnt_...)
    DroneBody               = 5,  // client name Drone
    DroneControllerOrCamera = 6,  // client name UserCameraIndicator; third-party table: drone controller / camera
    Share                   = 7,  // [uncertain] sharing pedestal (client name Share)
    Sticker                 = 8,  // sticker (key 131 short-lived token)
    InventoryPropOld        = 9,  // [uncertain] inventory prop, old form; not in 2026.4.1
    WarpEffect              = 10, // warp effect (key 130 token)
    InventoryProp           = 11, // client name Prop
};

// Event 74 key 1. 0..3 are common to all kinds; from 128 on the meaning depends on the kind.
// client enums, one per kind (names obfuscated), iOS 2026.4.1; docs/protocol/vrchat-photon.md §6.13
enum class VrcWorldObjectOp : std::uint8_t {
    Create         = 0,   // create object
    Destroy        = 1,   // destroy object
    Update         = 2,
    RequestFailure = 3,   // not every kind has it
    Event          = 128, // print: Print; portal: PortalEntered; others: Consume, Direct, IndicatorAction or Unique (kind not known)
    Event129       = 129, // print: Save; portal: CreateStaticPortal; another kind: SetupNetworkMetadata
    Event130       = 130, // print: UpdateNote
};

// Event 70, element [0]. Read by VRCX. All values [uncertain]: VRCX only; event 70 vs 74
// for portals is unsettled.
// docs/protocol/vrchat-photon.md:785
enum class VrcPortalLegacySubCode : std::uint8_t {
    Spawn        = 20, // [uncertain] portal spawn: [1] portal id, [2] user id, [5] short name, [8].name world name
    SpawnNoWorld = 21, // [uncertain] portal spawn without world data
    Delete       = 22, // [uncertain] portal deleted
    PlayerCount  = 23, // [uncertain] player count in [3]
    Error        = 24, // [uncertain] portal error
};

// Event 71, element [0]. Both values [uncertain]: VRCX only.
// docs/protocol/vrchat-photon.md §6.14
enum class VrcEmojiLegacyType : std::uint8_t {
    Default = 0, // [uncertain] built-in emoji; index in [2]
    Custom  = 1, // [uncertain] custom emoji; file id in [1]
};

// Offset added to actor * multiplier (100000) to form event-202 view ids.
// Names: docs/protocol/vrchat-photon.md:698; multiplier and slot 1: retail capture.
enum class VrcInstantiateViewSlot : std::int32_t {
    VRCPlayer          = 1, // player root; also the instantiation id (key 7) (retail capture)
    USpeak             = 2, // [uncertain] names HIST-2021. Voice component
    PlayableController = 3, // [uncertain] names HIST-2021. Playable controller
    BigData            = 4, // [uncertain] names HIST-2021. Large-data component
};

// Photon custom-type codes VRChat registers (photon-serialization.hpp). All [uncertain]:
// HIST-2021 bots only; whether CURRENT still registers them is TODO.
// docs/protocol/vrchat-photon.md §1.1
enum class VrcCustomTypeCode : std::uint8_t {
    Player     = 80,  // [uncertain] 'P': i32 actor number (HIST-2021)
    Quaternion = 81,  // [uncertain] 'Q': VrcQuaternionCustom
    Vector3    = 86,  // [uncertain] 'V': VrcVector3Custom
    Vector2    = 100, // [uncertain] 'd': 2 x f32 (HIST-2021)
    Vector4    = 101, // [uncertain] 'e': 4 x f32 (HIST-2021)
};

// HIST-2021 event-6 record, field event_type (SDK2 VRC_EventHandler). through HIST-2021.
// Every value [uncertain]: historic, no CURRENT use.
// docs/protocol/vrchat-photon.md:450
enum class VrcEventType : std::int32_t {
    MeshVisibility        = 0,  // [uncertain] SDK2 action
    AnimationFloat        = 1,  // [uncertain] SDK2 action
    AnimationBool         = 2,  // [uncertain] SDK2 action
    AnimationTrigger      = 3,  // [uncertain] SDK2 action
    AudioTrigger          = 4,  // [uncertain] SDK2 action
    PlayAnimation         = 5,  // [uncertain] SDK2 action
    SendMessage           = 6,  // [uncertain] SDK2 action
    SetParticlePlaying    = 7,  // [uncertain] SDK2 action
    TeleportPlayer        = 8,  // [uncertain] SDK2 action
    RunConsoleCommand     = 9,  // [uncertain] SDK2 action
    SetGameObjectActive   = 10, // [uncertain] SDK2 action
    SetWebPanelURI        = 11, // [uncertain] SDK2 action
    SetWebPanelVolume     = 12, // [uncertain] SDK2 action
    SpawnObject           = 13, // [uncertain] SDK2 action
    SendRPC               = 14, // [uncertain] named RPC (ChangeVisibility, PhotoCapture, SpawnEmojiRPC, ...)
    ActivateCustomTrigger = 15, // [uncertain] SDK2 action
    DestroyObject         = 16, // [uncertain] SDK2 action
    SetLayer              = 17, // [uncertain] SDK2 action
    SetMaterial           = 18, // [uncertain] SDK2 action
    AddHealth             = 19, // [uncertain] SDK2 action
    AddDamage             = 20, // [uncertain] SDK2 action
    SetComponentActive    = 21, // [uncertain] SDK2 action
    AnimationInt          = 22, // [uncertain] SDK2 action
    AnimationIntAdd       = 23, // [uncertain] SDK2 action
    AnimationIntSubtract  = 24, // [uncertain] SDK2 action
    AnimationIntMultiply  = 25, // [uncertain] SDK2 action
    AnimationIntDivide    = 26, // [uncertain] SDK2 action
    AddVelocity           = 27, // [uncertain] SDK2 action
    SetVelocity           = 28, // [uncertain] SDK2 action
    AddAngularVelocity    = 29, // [uncertain] SDK2 action
    SetAngularVelocity    = 30, // [uncertain] SDK2 action
    AddForce              = 31, // [uncertain] SDK2 action
    SetUIText             = 32, // [uncertain] SDK2 action
    CallUdonMethod        = 33, // [uncertain] only in VRCX's copy; absent from XanotyPhoton's
};

// HIST-2021 event-6 record, field broadcast_type (SDK2 broadcast mode). through HIST-2021.
// Every value [uncertain]: historic, no CURRENT use.
// docs/protocol/vrchat-photon.md:468
enum class VrcBroadcastType : std::int16_t {
    Always           = 0, // [uncertain] SDK2 broadcast mode
    Master           = 1, // [uncertain] SDK2 broadcast mode
    Local            = 2, // [uncertain] SDK2 broadcast mode
    Owner            = 3, // [uncertain] SDK2 broadcast mode
    AlwaysUnbuffered = 4, // [uncertain] SDK2 broadcast mode
    MasterUnbuffered = 5, // [uncertain] SDK2 broadcast mode
    OwnerUnbuffered  = 6, // [uncertain] SDK2 broadcast mode
    AlwaysBufferOne  = 7, // [uncertain] SDK2 broadcast mode
    MasterBufferOne  = 8, // [uncertain] SDK2 broadcast mode
    OwnerBufferOne   = 9, // [uncertain] SDK2 broadcast mode
};

// Photon parameter codes of op 226 JoinGame #2 on the GameServer, with the values VRChat
// sends. Generic meanings: photon-messages.hpp.
// JoinGame #1 on the MasterServer carries only 255 (room name) and 215 (JoinMode 1).
// Leave is op 254 with no parameters.
// docs/protocol/vrchat-photon.md §2.3, retail capture
enum class VrcJoinGameParam : std::uint8_t {
    RoomOptionFlags     = 191, // Int 0x23 = CheckUserOnJoin | DeleteCacheOnLeave | BroadcastPropsChangeToAll; the response echoes 0x73
    JoinMode            = 215, // Byte 1 = CreateIfNotExists
    CheckUserOnJoin     = 232, // Bool true
    CleanupCacheOnLeave = 241, // Bool true
    GameProperties      = 248, // Hashtable, VrcGameProperties
    PlayerProperties    = 249, // Hashtable, VrcPlayerPropertiesSent
    Broadcast           = 250, // Bool true
    RoomName            = 255, // String, full VRChat location (wrld_...:<instance>~<tags>)
};

// Keys of op 226 param 248 as VRChat fills them; 250/253/254 are Photon GamePropertyKey.
// docs/protocol/vrchat-photon.md §2.3, retail capture (reassembled request)
enum class VrcGamePropertyKey : std::uint8_t {
    JoinToken          = 2,   // String, instance travel token (compact JWE) from /travel/{loc}/token, fresh per join
    TokenVersion       = 3,   // Int, version from the token response, fallback 2
    Unknown4           = 4,   // TODO meaning (value confirmed): Int 225 in the reassembled retail request; captioned "enum Active" in older notes
    Unknown5           = 5,   // TODO meaning (value confirmed): Bool false
    Unknown6           = 6,   // TODO meaning (value confirmed): Bool true
    Unknown7           = 7,   // TODO meaning (value confirmed): Bool false
    PropsListedInLobby = 250, // empty ObjectArray
    IsOpen             = 253, // Bool true
    IsVisible          = 254, // Bool false
};

// Op 231 parameters with VRChat's values; generic meanings in photon-messages.hpp. Captured request order:
// 195, 193, 220, 224, 210, 217, 216 (photon_msg::OpAuthenticateParams). No 214.
// docs/protocol/vrchat-photon.md:119; docs/protocol/captures/op231-op226-flow-2026-12-07.md
enum class VrcAuthenticateOnceParam : std::uint8_t {
    EncryptionMode             = 193, // Byte 13 = DatagramEncryptionGCM
    ExpectedProtocol           = 195, // Byte 0. [uncertain] meaning: that 0 is ConnectionProtocol.Udp is an inference
    Region                     = 210, // String Photon region (eu, usw, ...)
    ClientAuthenticationParams = 216, // String query, VrcAuthQueryString
    ClientAuthenticationType   = 217, // Byte 0 = Custom
    AppVersion                 = 220, // String Release_<build>_<photonVersion>: "Release_1936_2.5" on build 1936 [seen:2] (op231-op226-flow-2026-12-07.md,
                                      // vrchat-eac.md heap scan); older "Release_1626_2.5" (Harmonyasha), HIST-2021 "Release_2018_server_944_2.5".
                                      // How <build> maps to the client build: matches X-GameServer-Version "Release_1936" (vrchat-mitm-2026-12-06.md)
    ApplicationId              = 224, // String bf0942f7-9935-4192-b359-f092fa85bef1
};

// ---------------------------------------------------------------------------------------
// Fixed-size structs
// ---------------------------------------------------------------------------------------

#pragma pack(push, 1)

// Photon custom type 86 'V'. Big-endian (Photon Protocol.Serialize). [uncertain] HIST-2021
// registration; whether CURRENT still registers it is TODO.
// docs/protocol/vrchat-photon.md §1.1
struct VrcVector3Custom {        // 0x0C bytes
    std::uint32_t x;             // 0x00 BE float
    std::uint32_t y;             // 0x04 BE float
    std::uint32_t z;             // 0x08 BE float
};
static_assert(sizeof(VrcVector3Custom) == 0x0C);
static_assert(offsetof(VrcVector3Custom, y) == 0x04);
static_assert(offsetof(VrcVector3Custom, z) == 0x08);

// Photon custom type 81 'Q'. Big-endian (Photon Protocol.Serialize). [uncertain] HIST-2021
// registration; whether CURRENT still registers it is TODO.
// docs/protocol/vrchat-photon.md §1.1
struct VrcQuaternionCustom {     // 0x10 bytes
    std::uint32_t x;             // 0x00 BE float
    std::uint32_t y;             // 0x04 BE float
    std::uint32_t z;             // 0x08 BE float
    std::uint32_t w;             // 0x0C BE float
};
static_assert(sizeof(VrcQuaternionCustom) == 0x10);
static_assert(offsetof(VrcQuaternionCustom, y) == 0x04);
static_assert(offsetof(VrcQuaternionCustom, z) == 0x08);
static_assert(offsetof(VrcQuaternionCustom, w) == 0x0C);

#pragma pack(pop)

// Event 74 keys 4/5 ByteArray content: exactly 12 bytes, little-endian; any other blob length is
// malformed. Key 4 = vrc_movement::VrcMoveVector3F32, key 5 = vrc_movement::VrcMoveEulerAnglesF32.
// docs/protocol/vrchat-photon.md §6.13, §9.2
namespace vec3_le_example { // docs/protocol/vrchat-photon.md §9.2 (Harmonyasha OnEvent.md), portal key 4; little-endian host
constexpr std::array<std::uint8_t, 0x0C> bytes{0x9A, 0x8B, 0x0E, 0x42, 0x00, 0xA0, 0x0B, 0x3A,
                                                0x11, 0x6B, 0x54, 0xC2};
constexpr auto v = std::bit_cast<vrc_movement::VrcMoveVector3F32>(bytes);
static_assert(std::bit_cast<std::uint32_t>(v.x) == 0x420E8B9A && v.x > 35.636f && v.x < 35.637f);      // 35.6363
static_assert(std::bit_cast<std::uint32_t>(v.y) == 0x3A0BA000 && v.y > 0.000532f && v.y < 0.000534f); // 0.000533
static_assert(std::bit_cast<std::uint32_t>(v.z) == 0xC2546B11 && v.z < -53.104f && v.z > -53.105f);    // -53.1046
} // namespace vec3_le_example

namespace vec3_le_more_examples { // docs/protocol/vrchat-photon.md §9.2 (Harmonyasha OnEvent.md); little-endian host
constexpr auto portal_rot = std::bit_cast<vrc_movement::VrcMoveEulerAnglesF32>(std::array<std::uint8_t, 0x0C>{
    0x00, 0x00, 0x00, 0x00, 0x1D, 0xC0, 0xAE, 0x43, 0x00, 0x00, 0x00, 0x00});  // portal key 5
static_assert(portal_rot.x == 0.0f && std::bit_cast<std::uint32_t>(portal_rot.y) == 0x43AEC01D && portal_rot.z == 0.0f); // (0, 349.5009, 0)
constexpr auto pedestal_pos = std::bit_cast<vrc_movement::VrcMoveVector3F32>(std::array<std::uint8_t, 0x0C>{
    0x7E, 0xCF, 0x6B, 0xC1, 0x00, 0x00, 0x00, 0x00, 0x1A, 0xB6, 0xB5, 0xC1});  // pedestal key 4
static_assert(std::bit_cast<std::uint32_t>(pedestal_pos.x) == 0xC16BCF7E && pedestal_pos.y == 0.0f
              && std::bit_cast<std::uint32_t>(pedestal_pos.z) == 0xC1B5B61A);                                   // (-14.7382, 0, -22.7139)
constexpr auto pedestal_rot = std::bit_cast<vrc_movement::VrcMoveEulerAnglesF32>(std::array<std::uint8_t, 0x0C>{
    0x00, 0x00, 0x00, 0x00, 0x55, 0x3D, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00});  // pedestal key 5
static_assert(std::bit_cast<std::uint32_t>(pedestal_rot.y) == 0x43003D55);                                       // (0, 128.2396, 0)
constexpr auto print_rot = std::bit_cast<vrc_movement::VrcMoveEulerAnglesF32>(std::array<std::uint8_t, 0x0C>{
    0x00, 0x00, 0x00, 0x80, 0x12, 0x43, 0x71, 0xC3, 0x00, 0x00, 0x00, 0x80});  // print key 5
static_assert(std::bit_cast<std::uint32_t>(print_rot.x) == 0x80000000 && std::bit_cast<std::uint32_t>(print_rot.y) == 0xC3714312
              && std::bit_cast<std::uint32_t>(print_rot.z) == 0x80000000);                                       // (-0, -241.262, -0)
} // namespace vec3_le_more_examples

// ---------------------------------------------------------------------------------------
// Envelopes
// ---------------------------------------------------------------------------------------

// Op 253 OperationRequest parameter table (photon-messages.hpp). Retail captures show only
// 244 and 245 (or 244 alone) on most raises; parameter order on the wire follows the
// member order.
// docs/protocol/vrchat-photon.md §5, retail captures
struct VrcRaiseEventRequest {
    std::optional<std::uint8_t> cache;                  // param 247, Byte; only if not DoNotCache. EventCaching; the retail 202 raise carries none
    std::optional<std::vector<std::int32_t>> actor_list; // param 252, IntArray; only if targeting actors (3, and 5 with [master]); sent instead of 246/240
    std::optional<std::uint8_t> group;                  // param 240, Byte; only if non-zero and no 252. Interest group
    std::optional<std::uint8_t> receivers;              // param 246, Byte; only if not Others (0). ReceiverGroup; retail sends 1 (All) with 23 and 25
    VrcEventCode code;                                  // param 244, Byte
    std::optional<std::vector<std::uint8_t>> data;      // param 245, any type, raw Protocol18 value; only if the event has a payload (absent for 3, 5, 34 request)
};

// Incoming EventData, F3 04 <code> (photon-messages.hpp).
// docs/protocol/vrchat-photon.md §5, retail captures
struct VrcEventDataEnvelope {
    VrcEventCode code;                              // EventData.Code header byte, not a parameter
    std::optional<std::vector<std::uint8_t>> data;  // param 245, any type, raw Protocol18 value; only if present (Null or absent for 20, 35)
    VrcSenderActor sender;                          // param 254, Int; sender actor number, special values in VrcSenderActor
};

// ---------------------------------------------------------------------------------------
// byte[] payloads (little-endian)
// ---------------------------------------------------------------------------------------

// One USpeak packet inside event 1. Little-endian.
// docs/protocol/vrchat-photon.md §6.1
struct VrcVoiceFrame {
    std::uint16_t             index;  // 0x00 per-packet counter, wraps
    std::vector<std::uint8_t> opus;   // 0x02 u16 byte length (Opus byte count), then one Opus packet; first byte is the TOC.
                                      //      Length <= 0x3FF (1023), larger packets are dropped by receivers. Opus: 48 kHz band mode,
                                      //      "24 kHz" bitrate (24 kbit/s [uncertain]), stereo, 20 ms ("Opus Delay"; frame size [uncertain])
};

// Event 1 byte[]. since CURRENT (the sender actor number was dropped in 2022+).
// [uncertain] field widths and byte order inferred (little-endian from the ImHex pattern's default).
// docs/protocol/vrchat-photon.md §6.1
struct VrcVoicePacket {
    std::int32_t               server_time; // 0x00 server time at send
    std::vector<VrcVoiceFrame> frames;      // 0x04 until end of record
};

// Event 1 byte[], through HIST-2021. Little-endian (from the ImHex pattern's default).
// docs/protocol/vrchat-photon.md §6.1
struct VrcVoicePacketV1 {
    std::int32_t               sender_actor_nr; // 0x00 sender actor number
    std::int32_t               server_ticks;    // 0x04 server time at send
    std::vector<VrcVoiceFrame> frames;          // 0x08 until end of record; normally 2-3
};

// Event 6 byte[], CURRENT.
// docs/protocol/vrchat-photon.md §6.3
struct VrcRpc {
    std::uint8_t header[26];  // 0x00 TODO layout unknown
    std::string  method_text; // 0x1A until end of record, UTF-8; text such as "(Camera) >> ChangeVisibility"; readers strip control characters
};

// Event 6, through HIST-2021 (XanotyPhoton RPC.Deserialize). Big-endian (Photon
// Protocol.Serialize): every member BE. [uncertain] all unkN fields are unnamed in every source.
// docs/protocol/vrchat-photon.md §6.3
struct VrcRpcV1 {
    float                     unk0;             // 0x00 BE f32; unnamed
    std::int32_t              unk1;             // 0x04 BE i32; unnamed
    std::string               name;             // 0x08 BE i16 byte length (negative is invalid), then UTF-8 bytes; RPC name
    VrcEventType              event_type;       // BE i32
    std::int16_t              unk2;             // BE i16; unnamed
    std::int32_t              unk3;             // BE i32; unnamed
    float                     unk4;             // BE f32; unnamed
    std::int32_t              unk5;             // BE i32; unnamed
    std::string               parameter_string; // BE i16 byte length, then UTF-8 bytes
    float                     unk6;             // BE f32; unnamed
    VrcBroadcastType          broadcast_type;   // BE i16
    std::vector<std::uint8_t> parameter_bytes;  // BE i16 byte length, then raw parameter bytes
};

// Events 7, 14, 16, 17, 61 (byte[]) share one header: vrc_movement::VrcMoveObjectSyncHeader
// (view_id, server_time), then the body; the whole record is vrc_movement::VrcMoveObjectSyncPayload.
// Events 9, 13, 15 use vrc_movement::VrcMoveBunchPayload.
// docs/protocol/vrchat-photon.md §6.4, §1.2; docs/protocol/photon-deep-events.md §1.3

// VRChat's published limits on Udon traffic (events 10, 11 and 18). The docs
// call every value subject to change, and the rates and continuous-sync size approximate.
// Over the limit, a continuous behaviour fails to send and logs an error, a manual one keeps the
// data and retries, and a network event waits in an unbounded queue on the sender. Event rate limits are
// enforced by the sending client and by the server.
// https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/network-details.md
// https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/events.md
struct UdonNetworkLimits {
    std::uint8_t  udon_output_kb_per_s;      // about; "Udon scripts can send out about 11 kilobytes per second"
    std::uint8_t  total_output_kb_per_s;     // about; hard cap on all outgoing data incl. network overhead (8-10 KB/s in practice)
    std::uint32_t manual_sync_bytes;         // max per serialization; the send rate drops as the size grows
    std::uint16_t continuous_sync_bytes;     // about; max per serialization
    std::uint8_t  event_max_params;          // per network event
    std::uint16_t event_max_param_bytes;     // all parameters of one network event together
    std::uint16_t event_split_bytes;         // more parameter bytes than this: split into several internal events, each counted by the rate limits
    std::uint8_t  event_default_per_s;       // per event, when NetworkCallable sets no maxEventsPerSecond
    std::uint8_t  event_max_per_s;           // highest maxEventsPerSecond (range 1-100)
    std::uint8_t  event_global_per_s;        // about; all outgoing events together, dynamic
};
inline constexpr UdonNetworkLimits kUdonNetworkLimits{11, 18, 280496, 200, 8, 16384, 1024, 5, 100, 100};

// Event 10 byte[], never split. The shape of vrc_movement::VrcMoveObjectSyncPayload.
// docs/protocol/vrchat-photon.md §6.5, §9.1; rev UnityFramework+0x16910A8 (signature in vrchat-movement.hpp)
struct VrcUdonSceneSync {
    std::int32_t              network_id; // 0x00 scene object network id
    std::int32_t              timestamp;  // 0x04 server time, ms
    std::vector<std::uint8_t> body;       // 0x08 until end of record; 8-bit FlatBuffer vrc_fb::Fb8SerializedObjects, synced variables in vrc_fb::FbUdon
};

// Event 11 byte[]. The shape of vrc_movement::VrcMoveBunchPayload. Retail frame:
// 28 00 00 00 f5 83 1c 75 00 01 04 00 00 00 f0 ff ff ff ... (40 bytes).
// docs/protocol/photon-deep-events.md:147, retail capture; rev UnityFramework+0x168F38C (signature in vrchat-movement.hpp)
struct VrcUdonPlayerSync {
    std::int32_t              network_id;  // 0x00 retail capture: 40 [seen:1]
    std::int32_t              server_time; // 0x04 ms; equal to the concurrent event-17 time in the retail capture
    std::uint8_t              bunch_index; // 0x08 0-based slice number
    std::uint8_t              bunch_count; // 0x09 number of slices
    std::vector<std::uint8_t> slice;       // 0x0A until end of record; joined slices are a 32-bit FlatBuffer, vrc_fb::Fb32SerializedObjects
};

// ---------------------------------------------------------------------------------------
// Keyed and scalar payloads (Protocol18 values, decoded)
// ---------------------------------------------------------------------------------------

// Event 2 param 245.
// docs/protocol/photon-deep-events.md §2
struct VrcExecutiveMessage {
    std::string text; // param 245, String; on-screen or disconnect text, e.g. "You have been kicked". Expect a disconnect after it
};

// Event 8 param 245: exactly one form, selected by the Protocol18 value type (VrcInterestForm).
// docs/protocol/vrchat-photon.md §6.6
struct VrcInterestPayload {
    std::variant<std::uint8_t,               // Bool: CURRENT incoming, sender 0
                 std::vector<std::uint8_t>,  // ByteArray: [uncertain] CURRENT outgoing; packed (networkId, state) records, first byte selects plain vs compressed. Widths TODO
                 std::vector<std::int32_t>>  // IntArray: [uncertain] HIST-2021 incoming: actors we receive from
        form; // param 245; tag = Protocol18 value type: Bool (2/27/28) -> [0], ByteArray (67) -> [1], IntArray (73) or all-int object[] -> [2]
};

// Event 18 key 0. The SDK's NetworkEventTarget.
// client enum VRC.Udon.Common.Interfaces.NetworkEventTarget, iOS 2026.4.1
enum class VrcNetworkEventTarget : std::uint8_t {
    All    = 0,
    Owner  = 1,
    Others = 2, // [seen:1]
    Self   = 3,
};

// Event 18 Dictionary<byte,object>. More than 1024 bytes of arguments are cut into 1024-byte
// parts, one event each: the first event has all keys, the later ones only 4 and 5.
// entry_hash is Fletcher-32 over the UTF-16LE code units of the method name: a = b = 0; for each
// unit a = (a + unit) % 65535, b = (b + a) % 65535; hash = b << 16 | a.
// rev UnityFramework+0x16F256C send sig FC 6F BA A9 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 FF C3 06 D1 F9 03 02 AA FB 03 01 AA F4 03 00 AA E3 13 0B A9
// rev UnityFramework+0xEC88E54 Fletcher32Fast sig F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F4 03 02 AA F3 03 01 AA F5 03 00 AA ?? ?? ?? ?? C8 86 58 39
// Not checked against a known name; the captured hashes 431490142 (0x19B8045E) and 613549406 (0x2492055E)
// have the small halves this gives for names of about 10 to 14 characters.
// docs/protocol/vrchat-photon.md §6.5, §9.3
struct VrcUdonRpc {
    std::optional<VrcNetworkEventTarget> target;          // key 0, Byte; only in the first part
    std::optional<std::int32_t>          entry_hash;      // key 1, Int; only in the first part. Hash of the method name, unsigned value in a signed field
    std::optional<std::int32_t>          network_id;      // key 2, Int; only in the first part. View / network id of the target object
    std::optional<std::uint8_t>          component_index; // key 3, Byte; which UdonBehaviour of the object, below 256. NOT an argument count: the sender stores the
                                                          // component's index. Captures have it (value 1) only on events that also have key 4
    std::optional<std::vector<std::uint8_t>> args;        // key 4, ByteArray; only if the event has arguments (at most 8, 16384 bytes). 32-bit FlatBuffer with
                                                          // vrc_fb::FbUdon as root (rev UnityFramework+0x16E56E4)
    std::optional<std::uint32_t>         split_info;      // key 5, Int; only if split. bits 7-0 part index, bits 15-8 part count, bits 31-16 message counter
    std::optional<std::int32_t>          unknown_255;     // key 255, Int; TODO meaning; captured only on events with arguments, absent from the 2026.4.1 client code
};

// Event 22 IntArray of 2 elements.
// docs/protocol/vrchat-photon.md §6.12, §9.5
struct VrcTakeOwnership {
    std::int32_t view_id;   // [0], Int; object view id
    std::int32_t new_owner; // [1], Int; new owner actor number. Last writer wins, no ack
};

// Event 24 ObjectArray of 4 elements, server -> client, sender 0, once at join.
// docs/protocol/vrchat-photon.md §6.10, retail capture
struct VrcSnapshotChunkIn {
    std::int32_t              msg_id;      // [0], Int; shared by all chunks of one snapshot
    std::int32_t              chunk_count; // [1], Int; number of chunks
    std::int32_t              chunk_index; // [2], Int; 0-based
    std::vector<std::uint8_t> chunk;       // [3], ByteArray; concatenated in index order; the result starts 1F 8B (gzip) in the retail capture, then a FlatBuffers snapshot, [uncertain] vrc_fb::Fb32WorldMetadata as in event 25
};

// Event 25 ObjectArray of 3 elements, client -> server; retail sends it with 246 = 1 (All).
// docs/protocol/vrchat-photon.md §6.10, retail capture
struct VrcSnapshotChunkOut {
    std::int32_t              chunk_count; // [0], Int; number of chunks
    std::int32_t              chunk_index; // [1], Int; 0-based
    std::vector<std::uint8_t> chunk;       // [2], ByteArray; gzip stream (first chunk starts 1F 8B) of a vrc_fb::Fb32WorldMetadata FlatBuffer
};

// Event 33 Dictionary<byte,object>; keys are VrcModerationKey, sub-type in key 0.
// The sub-type-specific shapes are VrcPlayerModerationState (21),
// VrcPlayerModerationsReply (20) and VrcModerationMessage (13, 25).
// docs/protocol/vrchat-photon.md §6.7, retail capture
struct VrcModerationEvent {
    VrcModerationType type;                                // key 0, Byte
    std::optional<std::int32_t> target_user;               // key 1, Int; only if present
    std::optional<std::string> message;                    // key 2, String; only if present
    std::optional<std::vector<std::uint8_t>> main_property; // key 3, any type, raw Protocol18 value; contextual (33/20: string[2][])
    std::optional<std::string> heading;                    // key 5, String; only if present
    std::optional<std::vector<std::uint8_t>> location_data; // key 6, raw Protocol18 value; [uncertain] teleport target, HIST-2021 only. Type TODO
    std::optional<std::string> world_id;                   // key 8, String; only if warp
    std::optional<std::string> instance_id;                // key 9, String; only if warp
    std::optional<std::variant<std::uint8_t, std::vector<std::int32_t>>> blocked_users; // key 10, Bool or IntArray; only if present. Tag = value type; see VrcPlayerModerationState
    std::optional<std::variant<std::uint8_t, std::vector<std::int32_t>>> muted_users;   // key 11, Bool or IntArray; only if present. Tag = value type; see VrcPlayerModerationState
    std::optional<std::vector<std::int32_t>> unknown_12;   // key 12, IntArray; only in the retail 33/20 reply. TODO meaning
    std::optional<std::vector<std::pair<std::string, std::vector<std::uint8_t>>>> substitutions; // key 14, Hashtable; only for templated messages. Placeholder name -> String or integer (raw Protocol18 value)
};

// Event 33 sub-type 21, server -> client, sender 0.
// docs/protocol/vrchat-photon.md §6.7, retail capture
struct VrcPlayerModerationState {
    VrcModerationType type;                // key 0, Byte; 21
    std::optional<std::int32_t> actor_nr;  // key 1, Int; single form: the viewer. Absent or 0 selects the list form
    std::variant<std::uint8_t, std::vector<std::int32_t>> blocked; // key 10, Bool or IntArray; tag = value type. Single form (Bool): that viewer blocked us. List form (IntArray): actors that blocked us
    std::variant<std::uint8_t, std::vector<std::int32_t>> muted;   // key 11, Bool or IntArray; tag = value type. Single form (Bool): that viewer muted us. List form (IntArray): actors that muted us
};

// Event 33 sub-type 20, client -> server, to Others, reliable, DoNotCache.
// The retail client wrote the keys in the order 3, 12, 0 (retail capture).
// docs/protocol/vrchat-photon.md §6.7, retail capture
struct VrcPlayerModerationsReply {
    VrcModerationType type;                             // key 0, Byte; 20
    std::vector<std::vector<std::string>> lists;        // key 3, Array of StringArray: string[2][]: [0] blocked user ids, [1] muted user ids ([uncertain] order, both empty in the retail capture)
    std::optional<std::vector<std::int32_t>> unknown_12; // key 12, IntArray; only if sent (retail sends [1]). TODO meaning
};

// Event 33 sub-type 13 (with key 2) or 25.
// docs/protocol/vrchat-photon.md §6.7
struct VrcModerationMessage {
    VrcModerationType type;       // key 0, Byte; 13 or 25
    std::string template_text;    // key 2, String; text with {{name}} placeholders
    std::optional<std::vector<std::pair<std::string, std::vector<std::uint8_t>>>> substitutions; // key 14, Hashtable; only if present. String key -> String or integer (raw Protocol18 value). Fill in one pass; never rescan substituted text
};

// One entry of VrcRateLimitTable key 14. The client logs "Received invalid bucket hash" or "invalid limit data"
// for a bad one.
// rev UnityFramework+0x28C936C sig FF C3 02 D1 FC 6F 05 A9 FA 67 06 A9 F8 5F 07 A9 F6 57 08 A9 F4 4F 09 A9
struct VrcRateLimitBucket {
    std::int32_t bucket_hash; // element 0; TODO what is hashed
    std::int32_t unknown_1;   // element 1; limit data, TODO meaning
    std::int32_t unknown_2;   // element 2; limit data, TODO meaning
};

// VrcRateLimitTable key 19: turns face tracking in event 12 on. Any other shape, or a value outside these
// ranges, turns it off.
// rev UnityFramework+0x1686DD0 sig FF C3 01 D1 FA 67 02 A9 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F4 03 01 AA F3 03 00 AA
struct VrcFaceTrackingSetting {
    std::uint8_t enabled;          // element 0, Bool
    std::int32_t send_interval_ms; // element 1, Int; 1..10000
    std::int32_t max_event_bytes;  // element 2, Int; 271..384, largest event 12 the client may send
};

// Event 34 Dictionary<byte,object>, CURRENT; requested by raising 34 with no param 245. More than rate limits:
// the server's settings for the client. Every key is optional. The client does not read key 11.
// docs/protocol/vrchat-photon.md §6.8 (keys 0 and 2); rev UnityFramework+0x2149284 handler sig FF C3 01 D1 FC 6F 01 A9 FA 67 02 A9 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9
struct VrcRateLimitTable {
    std::vector<std::pair<std::uint8_t, std::int32_t>> table; // key 0, Dictionary<Byte,Int>: event code -> value ("cooldown", unit TODO), merged over the client's
                                                              // defaults; entries for 12, 43, 74 and others seen, values unpublished; the client applies them
                                                              // itself and a client must honour them
    std::optional<std::vector<std::pair<std::uint8_t, std::int32_t>>> unknown_1; // key 1, Dictionary<Byte,Int>; TODO meaning
    std::optional<std::uint8_t> ratelimiter_active;           // key 2, Bool
    std::optional<std::int32_t> unknown_3;                    // key 3, Int; TODO meaning
    std::optional<std::int32_t> unknown_4;                    // key 4, Int; TODO meaning
    std::optional<std::int32_t> unknown_5;                    // key 5, Int; TODO meaning
    std::optional<std::int32_t> unknown_6;                    // key 6, Int; TODO meaning
    std::optional<std::int32_t> unknown_7;                    // key 7, Int; TODO meaning
    std::optional<std::int32_t> unknown_8;                    // key 8, Int; TODO meaning
    std::optional<std::int32_t> unknown_9;                    // key 9, Int; TODO meaning
    std::optional<std::int32_t> unknown_10;                   // key 10, Int; TODO meaning
    std::optional<std::vector<std::pair<std::uint32_t, std::int32_t>>> unknown_12; // key 12, Dictionary<UInt,Int>; TODO meaning
    std::optional<std::vector<std::pair<std::uint8_t, std::int32_t>>> unknown_13; // key 13, Dictionary<Byte,Int>; TODO meaning
    std::optional<std::vector<VrcRateLimitBucket>> buckets;   // key 14, int[][]: one int[3] per bucket
    std::optional<std::int32_t> unknown_15;                   // key 15, Int; the client uses 50000001 when it is absent; TODO meaning
    std::optional<std::int32_t> unknown_16;                   // key 16, Int; TODO meaning
    std::optional<std::int32_t> unknown_17;                   // key 17, Int; TODO meaning
    std::optional<std::uint8_t> unknown_18;                   // key 18, Bool; passed to the client's FlatBufferNetworkSerializer; TODO meaning
    std::optional<VrcFaceTrackingSetting> face_tracking;      // key 19, object[3]
};

// Event 34 Dictionary<byte,int>, through HIST-2021.
// docs/protocol/vrchat-photon.md §6.8
struct VrcRateLimitTableV1 {
    std::vector<std::pair<std::uint8_t, std::int32_t>> rates; // whole param 245, Dictionary<Byte,Int>: one entry per rate-limited event, key = event code, value = allowed
                                                              // events per second. OptoCloud table: {1:60, 3:5, 4:200, 5:50, 6:400, 7:500, 8:1, 9:75, 33:2, 40:1,
                                                              // 42:1, 60:1, 202:1, 209:20, 210:90}
};

// ---------------------------------------------------------------------------------------
// Outgoing delivery: queue priority, per-code limit, delivery mode and channel
// ---------------------------------------------------------------------------------------

// Client behaviour metadata, not a wire struct: how the 2026.4.1 client sends each event code.
// Read from the iOS client 2026.4.1; desktop tuning may differ [uncertain: not compared].
//
// Limit is the built-in maximum number of events per period before event 34 (VrcRateLimitTable)
// replaces it [disasm 2026.4.1: table @0x21414A8, gate @0x2185BC8]; a code with no limit entry
// gets 10 [disasm 2026.4.1: @0x380B018]. The period is one second: the client clears its three
// counters itself more than one second after the last clear, and also whenever event 35 arrives
// [disasm 2026.4.1: timer @0x214C390, event 35 @0x21444F0, clear @0x2145250]. Event 34 key 2
// (VrcRateLimitTable::ratelimiter_active) turns the client's own timer off.
// Priority orders the outgoing queue: a lower number is sent first, and `bypass` skips the queue
// [disasm 2026.4.1: @0x213CA40, @0x214DCE8]. "Not listed" in the priority column means the
// default -1024.
//
//   Code(s)          Priority    Limit/period       Delivery and channel
//   1                -23         100                see docs/content/voice-audio.md
//   3, 4, 5          -23         50, 200, 50        to one actor; reliable, channel 0
//   6                7           90                 reliable, channel 0, to Others
//   8                -1          2                  unreliable unsequenced, channel 24
//   7, 9, 10, 11     6           500, 75, 500, 75   object channels (below)
//   12, 13, 14,      4           500, 75, 500,      object channels (below)
//      15, 61                       75, 500
//   16, 17           5           500, 500           object channels (below)
//   18               7           100                reliable, channel 0, to Others [disasm 2026.4.1: @0x16F3AF4 -> @0x16A0758]
//   20               -11         not listed         server only
//   21, 22           -2          20, 90             reliable, channel 0, to All
//   23, 25           -11         100, 100           reliable, channel 0, to All
//   24               -11         no limit           server only
//   26               bypass      1                  reliable, channel 0, to Others
//   27               -2          not listed         server only: the 2026.4.1 client has no raise site
//   28, 29           -10         10, 1              server only
//   30               not listed  1                  reliable, channel 0, to Others
//   33               -24         2                  reliable, channel 0, to Others
//   34               bypass      1                  request: reliable, channel 0, to Others
//   40               -23         1                  reliable, channel 0, to Others
//   42               -24         1                  reliable, channel 0, to Others
//   43, 44           not listed  5, 5               reliable, channel 0, to All
//   50               1           10                 reliable, channel 0, to Others
//   52, 53           1           120, 5             reliable, channel 0, to Others [disasm 2026.4.1: @0x1C61C04, @0x1C642D0]
//   60               not listed  1                  reliable, channel 0, to Others
//   67               bypass      2                  reliable, channel 0, to Others
//   72, 78           not listed  not listed         reliable, channel 0, to All
//   73               not listed  4                  reliable, channel 0, to Others
//   74               not listed  3                  reliable, channel 0, to All or Others depending on the kind
//   77               not listed  2                  server to client only
//   199              8           1000               server to client only
//   202              -23         1                  reliable, channel 0, to Others, no room cache
//
// The two raise helpers used by most small events set Reliable, Encrypt = true and channel 0
// [disasm 2026.4.1: broadcast @0x16A0758, to one actor @0x16A05A8, options @0x16A4C38]. The
// broadcast helper sends param 246 = 1 (All) or omits it (Others).
//
// Object channels [disasm 2026.4.1: sender @0x16910A8, pools @0x1691EB8]. Every serialized object
// (events 7, 9, 10, 11, 12, 13, 14, 15, 16, 17, 61) gets fixed channels from round-robin pools,
// all with Encrypt = true. The sender picks the event code from the object class and the body size
// [disasm 2026.4.1: @0x16908B4]; the object-class -> code mapping is in the top-comment Notes
// (Serializer events).
//   Manual sync (sync type 3)   reliable                channel pool 201..253, or 25..49 for one
//                                                        flagged class [uncertain: Udon behaviours]
//   Any other, player object    unreliable unsequenced  channel pool 50..99
//   Any other                   unreliable unsequenced  channel pool 100..200
// [disasm 2026.4.1: delivery table @0x21414A8, limit gate @0x2185BC8, per-code default @0x380B018]

// Event 35 param 245: one of two forms.
// docs/protocol/vrchat-photon.md §6.8, retail capture
struct VrcRateLimitUpdate {
    std::variant<std::monostate,             // Null: CURRENT, explicit Null, sender 0 (retail capture)
                 std::vector<std::int32_t>>  // IntArray: HIST-2021, rate-limited actors
        data; // param 245; tag = Protocol18 value type: Null -> [0], IntArray -> [1]
};

// Event 40 param 245, a Photon Short (2 bytes).
// docs/protocol/vrchat-photon.md §6.9
struct VrcUserRecordUpdate {
    std::int16_t flags; // param 245, Short; bit mask VrcUserRecordFlags
};

// Event 42 Hashtable with String keys, to Others, not cached.
// docs/protocol/vrchat-photon.md §6.9; docs/protocol/photon-deep-events.md §1.1 (retail capture)
struct VrcUserState {
    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> changed; // whole param 245, Hashtable: one entry per changed property, key String = property name (keys of VrcActorPropertiesReceived), value = raw Protocol18 value, e.g. avatarEyeHeight Int 1700, avatarHipHeight Float, inVRMode Bool. Receivers merge into the sender's actor properties; ignore senders not in the room
};

// Event 43, to Others, DoNotCache, reliable.
// docs/protocol/vrchat-photon.md §6.14
struct VrcChatboxMessage {
    std::string text; // param 245, String; message text, rate-limited by the event-34 table
};

// Event 44 param 245 (1 byte).
// docs/protocol/vrchat-photon.md §6.14
struct VrcTypingIndicator {
    std::uint8_t typing; // param 245, Byte; 0 or 1
};

// Event 51 ObjectArray of 3 elements, sender 0.
// docs/protocol/photon-deep-events.md §2
struct VrcOnLoaded {
    std::int32_t              view_id; // [0], Int; view id
    std::uint8_t              flag;    // [1], Bool; TODO meaning
    std::vector<std::uint8_t> entries; // [2], DictionaryArray, raw Protocol18 value; TODO content
};

// Event 53 ObjectArray of 3 elements.
// docs/protocol/vrchat-photon.md §6.14
struct VrcStorePurchase {
    std::string              tag;        // [0], String; constant ":20F/" in the only sample [seen:1]; TODO meaning
    std::string              product_id; // [1], String; prod_...
    std::vector<std::string> buyers;     // [2], StringArray; buyer display names
};

// Event 60 param 245: one form, by direction and era.
// docs/protocol/vrchat-photon.md §6.14, retail capture
struct VrcPhysBonesPermissions {
    std::variant<std::vector<std::int32_t>,              // IntArray: CURRENT client -> server, actor numbers allowed to interact (retail: [1])
                 std::vector<std::vector<std::int32_t>>, // Array of IntArray: CURRENT server -> client, sender 0, i32[][] (retail: [[1, 1]]). Each inner array is [allowed..., actor]: the LAST element is the actor the list belongs to, the preceding elements are its allowed set [disasm 2026.4.1: @0x221D390 reads the last via @0x3785268, builds a HashSet from the rest]
                 std::vector<std::string>>               // StringArray: HIST-2021 client form, full user ids allowed to interact
        form; // param 245; tag = Protocol18 value type: IntArray -> [0], Array of IntArray -> [1], StringArray -> [2]
};

// Event 70 ObjectArray.
// docs/protocol/vrchat-photon.md:785
struct VrcPortalLegacy {
    VrcPortalLegacySubCode sub_code;                  // [0], Byte
    std::vector<std::vector<std::uint8_t>> fields;    // [1..] until end of array, each a raw Protocol18 value; meaning per sub-code (VrcPortalLegacySubCode)
};

// Event 71 ObjectArray of up to 3 elements (or byte-keyed dictionary).
// docs/protocol/vrchat-photon.md §6.14
struct VrcEmojiLegacy {
    VrcEmojiLegacyType          emoji_type; // [0], Byte
    std::optional<std::string>  file_id;    // [1], String; custom emoji file id; Null for default
    std::optional<std::int32_t> index;      // [2], Int; only if present (array has up to 3 elements); default emoji index
};

// Event 74 Dictionary<byte,object>; incoming sender is always 0.
// Which keys each kind/op sends: TODO beyond the portal-create example in
// docs/protocol/vrchat-photon.md §6.13.
// Key 4 / key 5 example bytes: vec3_le_example and vec3_le_more_examples (vrchat-photon.md §9.2).
// docs/protocol/vrchat-photon.md §6.13
struct VrcWorldObject {
    VrcWorldObjectKind kind;                  // key 0, Byte
    VrcWorldObjectOp   op;                    // key 1, Byte
    std::optional<std::string>  uid;          // key 2, String; object UID, or the owner usr_... for portals
    std::optional<std::string>  owner;        // key 3, String; owner usr_..., filled in by the server. Attribute objects by key 3 (key 2 for portals)
    std::optional<vrc_movement::VrcMoveVector3F32>     position; // key 4, ByteArray of exactly 12 bytes, LE
    std::optional<vrc_movement::VrcMoveEulerAnglesF32> rotation; // key 5, ByteArray of exactly 12 bytes, LE; euler degrees
    std::optional<std::int32_t> lifetime;     // key 6, Int; seconds (30 for portals)
    std::optional<std::uint8_t> key_7;        // key 7, Bool or Byte; TODO meaning (portal create: 7 = false)
    std::optional<std::uint8_t> key_8;        // key 8, Bool or Byte; TODO meaning (portal create: 8 = All)
    std::optional<std::uint8_t> key_9;        // key 9, Bool or Byte; TODO meaning
    std::optional<std::uint8_t> key_11;       // key 11, Bool or Byte; TODO meaning
    std::vector<std::pair<std::uint8_t, std::vector<std::uint8_t>>> kind_specific; // keys 128+, any type, raw Protocol18 values; kind-specific. Contains short-lived JWE tokens for stickers (131) and warp effects (130); do not cache or replay.
                                              // Portal create (outgoing): 132 String instance short id, 134 String "", 135 String "default_portal"; incoming adds
                                              // 133 world record {id, name, capacity, recommendedCapacity, releaseStatus, imageUrl, thumbnailImageUrl, authorId,
                                              // authorName, unityPackages[], tags[]}. Print: 128 = prnt_.... Drone: 129/130/131 scale, 3 x f32 LE (00 00 80 3F x3 = 1, 1, 1).
                                              // [uncertain] "event 74 camera sound key 132 (i32)" timestamp (vrchat-photon.md §7) vs the portal's 132 String
};

// Event 76 Dictionary<byte,object>.
// docs/protocol/vrchat-photon.md §6.14
struct VrcEmoji {
    std::string id;    // key 0, String; default_cloud or inv_...
    std::string token; // key 1, String; single-use JWE from the API, not reusable
};

// Event 202 Hashtable with Byte keys (PUN SendInstantiate layout: 0 prefab, 1 pos, 2 rot, 3 group, 4 viewIDs,
// 5 data, 6 ServerTimestamp, 7 instantiationId, 8 levelPrefix; VRChat uses 0, 1, 2, 4, 6, 7).
// HIST-2021: pikkmin sent it AddToRoomCache, reliable, channel 1, view ids +1..+2, key 6 = local TickCount;
// XanotyPhoton RaiseEventOptions.Default + SendReliable (channel 0), +1..+4, key 6 = server time. OptoCloud
// records the raise as 245 = {{48, "VRCPlayer"}}, 247 = 4 (AddToRoomCache); [uncertain] key 48 = '0'.
// A server emulator (Kumo, older protocol generation, not the live server) enforces key 4's main view id
// == actorNr*100000 + 1, allows +1..+4, and strips keys 1/2 before caching (vrchat-movement-avatars.md §1).
// docs/protocol/vrchat-photon.md §6.11; docs/protocol/photon-deep-events.md §2 (retail capture)
struct VrcInstantiate {
    std::string                         prefab;           // key 0, String; "VRCPlayer"
    std::optional<VrcVector3Custom>     position;         // key 1, custom type V; only if sent: not sent by the CURRENT retail client
    std::optional<VrcQuaternionCustom>  rotation;         // key 2, custom type Q; only if sent: not sent by the CURRENT retail client
    std::vector<std::int32_t>           view_ids;         // key 4, IntArray; actor * 100000 + slot, slots 1..4 (VrcInstantiateViewSlot)
    std::int32_t                        time;             // key 6, Int; server time at send
    std::int32_t                        instantiation_id; // key 7, Int; = view_ids[0]
};

// ---------------------------------------------------------------------------------------
// Join: op 231 and op 226 #2
// ---------------------------------------------------------------------------------------

// Op 231 param 216, a URL query string: k=v pairs joined by &, in member order (201 bytes captured).
// The capture carries these five keys; no op 231 param 214, auth rides entirely in 216. The pikkmin bot sent only token and user.
// docs/protocol/vrchat-photon.md §2.2; docs/protocol/captures/op231-op226-flow-2026-12-07.md
struct VrcAuthQueryString {
    std::string token;        // query key token: VRChat API auth cookie value (authcookie_...), not a JWT
    std::string user;         // query key user: usr_... user id
    std::string hwid;         // query key hwid: 40 hex chars; derivation TODO
    std::string platform;     // query key platform: standalonewindows (desktop capture), android (XanotyPhoton bot). iOS: [uncertain] "ios",
                              //   not captured (only standalonewindows / android are string constants in the decompile)
    std::string unityVersion; // query key unityVersion: engine version; 6000.0.67f1-DWR on the 2026-12-07 build [seen:2]. Older: 2022.3.22f2-DWR
                              //   (Harmonyasha). NOT plain 6000.0.67f1: runtime-capture-2026-12-04.md recorded it so, corrected 2026-12-07.
                              //   [uncertain] whether iOS carries the -DWR suffix
};

// Op 226 param 248 Hashtable with Byte keys, in member order. Keys: VrcGamePropertyKey.
// docs/protocol/vrchat-photon.md §2.3, retail capture
struct VrcGameProperties {
    std::uint8_t is_open;                                   // key 253, Bool; true
    std::uint8_t is_visible;                                // key 254, Bool; false (keeps rooms out of the lobby listing)
    std::vector<std::vector<std::uint8_t>> props_listed_in_lobby; // key 250, ObjectArray, raw Protocol18 values; empty
    std::string  join_token;                                // key 2, String; instance travel token (JWE, ~2 KB)
    std::int32_t token_version;                             // key 3, Int; from the token response, fallback 2
    std::int32_t unknown_4;                                 // key 4, Int; 225; TODO meaning
    std::uint8_t unknown_5;                                 // key 5, Bool; false; TODO meaning
    std::uint8_t unknown_6;                                 // key 6, Bool; true; TODO meaning
    std::uint8_t unknown_7;                                 // key 7, Bool; false; TODO meaning
};

// Op 226 param 249 Hashtable with String keys, in member order.
// 2026-12-06 retail capture (docs/protocol/vrchat-photon.md §4.1 is stale, see TODO in the top comment)
struct VrcPlayerPropertiesSent {
    std::int32_t faceTrackingVersion;          // key "faceTrackingVersion", Int; 1 = the face basis the sender uses, 1-based (vrc_movement::VrcFaceBasisHeader)
    std::uint8_t modTag;                       // key "modTag", Bool; false
    std::uint8_t isInvisible;                  // key "isInvisible", Bool; false (the server rejects true from non-privileged users)
    std::uint8_t inVRMode;                     // key "inVRMode", Bool; VR or desktop
    std::uint8_t showSocialRank;               // key "showSocialRank", Bool; true by default
    std::uint8_t showGroupBadgeToOthers;       // key "showGroupBadgeToOthers", Bool; true by default
    std::string  groupOnNameplate;             // key "groupOnNameplate", String; grp_..., or "" when no group
    std::uint8_t useImpostorAsFallback;        // key "useImpostorAsFallback", Bool; false by default
    std::optional<std::int32_t> avatarEyeHeight; // key "avatarEyeHeight", Int; only if not the first join of a session. e.g. 880 ([uncertain] millimetres: integer, unit unstated)
    std::optional<float> avatarHipHeight;      // key "avatarHipHeight", Float; only if not the first join of a session. e.g. 0.5976793
};

// Op 226 #2 parameter table, members in wire order: 255, 215, 249, 250, 248, 241, 232, 191
// (op231-op226-flow-2026-12-07.md, 8 params). Codes and values in VrcJoinGameParam. The decode in
// photon-deep-events.md §4.1 lists 191 right after 248 but stops early ("+ one more"); the complete
// managed byte[] capture is the authority. Before 2026-12-21 this struct listed 191, 232, 241.
// docs/protocol/vrchat-photon.md §2.3, docs/protocol/captures/op231-op226-flow-2026-12-07.md
struct VrcJoinGameRequest {
    std::string             room_name;              // param 255, String(107) in the capture; location string
    std::uint8_t            join_mode;              // param 215, Byte; 1
    VrcPlayerPropertiesSent player_properties;      // param 249, Hashtable
    std::uint8_t            broadcast;              // param 250, Bool; true
    VrcGameProperties       game_properties;        // param 248, Hashtable
    std::uint8_t            cleanup_cache_on_leave; // param 241, Bool; true
    std::uint8_t            check_user_on_join;     // param 232, Bool; true
    std::int32_t            room_option_flags;      // param 191, Int; 35 (0x23)
};

// ---------------------------------------------------------------------------------------
// Actor properties as received
// ---------------------------------------------------------------------------------------

// The "user" actor property, Hashtable with String keys. Mirrors the VRChat API user
// record. [uncertain] key list from VoxTrace/VRCX; value types TODO beyond id/displayName,
// so the rest are raw Protocol18 values.
// docs/protocol/vrchat-photon.md:247
struct VrcUserRecord {
    std::string               id;                             // key "id", String; usr_...
    std::string               displayName;                    // key "displayName", String; display name
    std::vector<std::uint8_t> developerType;                  // key "developerType", raw Protocol18 value
    std::vector<std::uint8_t> currentAvatarImageUrl;          // key "currentAvatarImageUrl", raw Protocol18 value
    std::vector<std::uint8_t> currentAvatarThumbnailImageUrl; // key "currentAvatarThumbnailImageUrl", raw Protocol18 value
    std::vector<std::uint8_t> profilePicOverride;             // key "profilePicOverride", raw Protocol18 value
    std::vector<std::uint8_t> userIcon;                       // key "userIcon", raw Protocol18 value
    std::vector<std::uint8_t> last_platform;                  // key "last_platform", raw Protocol18 value
    std::vector<std::uint8_t> allowAvatarCopying;             // key "allowAvatarCopying", raw Protocol18 value
    std::vector<std::uint8_t> pronouns;                       // key "pronouns", raw Protocol18 value
    std::vector<std::uint8_t> status;                         // key "status", raw Protocol18 value
    std::vector<std::uint8_t> statusDescription;              // key "statusDescription", raw Protocol18 value
    std::vector<std::uint8_t> bio;                            // key "bio", raw Protocol18 value
    std::vector<std::uint8_t> tags;                           // key "tags", raw Protocol18 value
    std::vector<std::uint8_t> ageVerified;                    // key "ageVerified", raw Protocol18 value
    std::vector<std::uint8_t> ageVerificationStatus;          // key "ageVerificationStatus", raw Protocol18 value
    std::vector<std::uint8_t> iconUrl;                        // key "iconUrl", raw Protocol18 value
    std::vector<std::uint8_t> iconFrame;                      // key "iconFrame", raw Protocol18 value
    std::vector<std::uint8_t> nameplateEffect;                // key "nameplateEffect", raw Protocol18 value
    std::vector<std::uint8_t> profileEffect;                  // key "profileEffect", raw Protocol18 value
    std::vector<std::uint8_t> bannerType;                     // key "bannerType", raw Protocol18 value
    std::vector<std::uint8_t> bannerColor;                    // key "bannerColor", raw Protocol18 value
    std::vector<std::uint8_t> bannerUrl;                      // key "bannerUrl", raw Protocol18 value
};

// One "unityPackages" element of VrcAvatarDict, String-keyed Hashtable. Current key set (VoxTrace);
// older form (Kumo emulator): id, assetUrl, assetUrlObject, created_at, platform, pluginUrl,
// pluginUrlObject, unityVersion, unitySortNumber.
// Package choice (VRCX checkVRChatCache, mirrors the client): walk unityPackages last to first; skip entries
// whose variant is set and is not "security"; take the first with platform "standalonewindows" and
// unitySortNumber <= the client's own (sdkUnityVersion from GET /config); else the top-level assetUrl.
// Client cache path for a bundle (VRCX AssetBundleManager.cs): dir1 = first 16 chars of
// upper(hex(SHA-256(UTF-8(fileId + variant)))), variant "security" when empty or "standard";
// dir2 = lower(hex(i32 LE variantVersion) + hex(i32 LE fileVersion)), left-padded with '0' to 32 chars;
// file <cache root>/dir1/dir2/__data. Derived vector (computed in the note, not captured): fileId
// file_cd0caa7b-69ba-4715-8dfe-7d667a9d2537, empty variant -> 6AB18744EA1C31EE; fileVersion 65,
// variantVersion 0 -> 00000000000000000000000041000000; variantVersion 3 -> 00000000000000000300000041000000.
// docs/protocol/vrchat-movement-avatars.md §2.2, §2.4
struct VrcUnityPackage {
    std::string               assetUrl;          // key "assetUrl", String; https://api.vrchat.cloud/api/1/file/file_<uuid>/<version>/file
                                                 //   [?v=<variantVersion>, default 0]; GET with the auth cookie; payload is a UnityFS .vrca (unityfs)
    std::string               unityVersion;      // key "unityVersion", String; e.g. 2022.3.22f1 (current SDK)
    std::vector<std::uint8_t> unitySortNumber;   // key "unitySortNumber", raw Protocol18 value (integer); digits YYYYMMPP0t0 of the Unity
                                                 //   version: 2022.3.6f1 -> 20220306000, 5.3.4p1 -> 50304010; spec example 20180414000
    std::vector<std::uint8_t> assetVersion;      // key "assetVersion", raw Protocol18 value
    std::string               platform;          // key "platform", String; "android", "ios", "standalonewindows"
    std::optional<std::string> variant;          // key "variant", String; "" / "standard" / "security", others ("impostor"-style with
                                                 //   impostorUrl) [uncertain]
    std::vector<std::uint8_t> scanStatus;        // key "scanStatus", raw Protocol18 value
    std::vector<std::uint8_t> performanceRating; // key "performanceRating", raw Protocol18 value
};

// Actor property "avatarDict" / "favatarDict": the API avatar object, trimmed; String-keyed Hashtable filled
// in by the server (an emulator's validate-join reply {time, valid, ip, user, avatarDict, favatarDict,
// worldCapacity, worldAuthor, instanceCreator} feeds it; [uncertain] current field set).
// docs/protocol/vrchat-movement-avatars.md §2.1, §2.2; docs/protocol/vrchat-photon.md §4.2
struct VrcAvatarDict {
    std::string               id;                // key "id", String; avtr_<uuid>
    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> metadata; // keys "name", "description", "authorId", "authorName",
                                                 //   "imageUrl", "thumbnailImageUrl", "releaseStatus", "tags" (VRCX parsePhotonAvatar); legacy
                                                 //   "version" (Int), "updated_at", "featured", "assetUrl" (Kumo / shoya). Raw Protocol18 values
    std::vector<VrcUnityPackage> unityPackages;  // key "unityPackages", ObjectArray of Hashtable; per-platform bundles
    std::optional<std::vector<std::uint8_t>> syncedExpressionParameterMap; // key "syncedExpressionParameterMap", raw Protocol18 value;
                                                 //   seen in current captures. TODO content ([uncertain] the synced parameter list event 13 needs)
};

// Actor properties as peers see them (op 226 response param 249, event 255 param 249,
// event 253, event 42); filled in by the server. Hashtable with String keys.
// docs/protocol/vrchat-photon.md §4.2
struct VrcActorPropertiesReceived {
    VrcUserRecord             user;                // key "user", Hashtable; authoritative identity
    VrcAvatarDict             avatarDict;          // key "avatarDict", Hashtable; current avatar (trimmed API record); server-filled. A change of avatarDict.id
                                                   // (or of the chosen package's assetUrl [uncertain]) is the avatar-change signal: there is no dedicated event
    VrcAvatarDict             favatarDict;         // key "favatarDict", Hashtable; fallback avatar, same shape ([uncertain] meaning from the name and VRCX use)
    std::uint8_t              isInstanceCreator;   // key "isInstanceCreator", Bool; server-set
    std::uint8_t              canModerateInstance; // key "canModerateInstance", Bool; server-set
    std::string               platform;            // key "platform", String; peer platform
    VrcPlayerPropertiesSent   sent_keys;           // the keys of VrcPlayerPropertiesSent, relayed in the same Hashtable. modTag presence is not a moderator signal on CURRENT; see TODO in the top comment
};

} // namespace vrc_events

// Example: event 42 UserState, outgoing (op 253), retail capture, from
// docs/protocol/photon-deep-events.md §1.1
//   f3 02 fd 02                OperationRequest, op 253 RaiseEvent, 2 parameters
//   f4 03 2a                   param 244 Code: Byte 42                VrcEventCode::UserState
//   f5 15 …                    param 245 Data: Hashtable (count byte not recorded), 2 entries  VrcUserState
//     07 0f 61 76 … 74           key String(15) "avatarEyeHeight"
//     0d a4 06                   Int2 0x06a4 = 1700
//     07 0f 61 76 … 74           key String(15) "avatarHipHeight"
//     05 dc c1 05 3f             Float LE 0x3f05c1dc = 0.5224893
//
// Example: event 10 header, param 245 byte[] content, from docs/protocol/vrchat-photon.md
// §9.1 (Harmonyasha OnEvent.md)
//   00  1d 01 00 00            network_id   285                       VrcUdonSceneSync
//   04  56 20 3e ed            timestamp    0xed3e2056 = -314695594 (wrapped server ms)
//   08  …                      body         program-specific
