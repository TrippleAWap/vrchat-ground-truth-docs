# VRChat events

VRChat's application layer on top of Photon Realtime: the custom event codes a client
raises with op 253 RaiseEvent (and receives as `EventData`), the payload carried in
parameter 245 for each code, the moderation sub-protocol inside event 33, the actor and
room properties VRChat puts in its join request, and the VRChat-specific values of the
op 231 / op 226 parameters. It sits above `photon-messages.md` (generic operation,
parameter and event codes), which sits above `photon-serialization.md` (Protocol18 value
encoding) and `photon-transport.md` (eNet commands, fragmentation, encryption). Out of
scope here: the byte layout of movement, IK and avatar-parameter streams (events 7, 12,
13 and the bodies after the shared sync header of 14/16/17), which live in
`vrchat-movement.md`; avatar bundle contents (`unity-assetbundle.md`); EasyAntiCheat
(event 66 is listed once, as opaque).

## Conventions

- Every enum and struct is a compiled C++20 definition written against
  [`include/format_prelude.hpp`](include/format_prelude.hpp): packed structs, byte order in
  the type name (`lei32` = little-endian i32, `bef32` = big-endian f32), `VAR(type, name,
  count-or-condition)` for anything variable-size or conditional. A member comment that
  starts with a hex offset (`// 0x04`) and `// size: N` on a struct's opening line are
  checked by `scripts/check_format_docs.py`. Status: unmarked = confirmed; `[uncertain]`
  or `TODO` inline otherwise. Era: `CURRENT` (2025–2026 captures, Photon Realtime v5) and
  `HIST-2021` (PUN era), labels as in `docs/protocol/vrchat-photon.md`; historic-only types
  carry a `Hist2021` suffix.
- Two kinds of payload appear on this page. **Byte layouts** (`byte[]` payloads such as
  events 1, 6, 10 and the sync header) are VRChat-defined: integers are **little-endian**,
  two's complement, unaligned, with offsets in bytes from the start of the `byte[]`
  content (after Protocol18's own type byte and varuint length). The HIST-2021 event-6
  record and the Photon custom types `V`/`Q` are the exceptions: they are **big-endian**
  (Photon `Protocol.Serialize`), shown by their `be*` member types.
- **Keyed payloads** (Photon `Hashtable`, `Dictionary<byte,object>`, `object[]`, and
  operation parameters) have no fixed offsets, so their structs are lists of
  `VAR(<value type>, <name>, "<key or index>, <Protocol18 type>, <presence>")` in wire or
  insertion order, with no offset comments. The first argument is the C++ value type
  (`u8` Byte, `bool` Bool, `i16` Short, `i32` Int, `f32` Float, `utf8` String, `T[]`
  arrays, a struct from this page, or `auto` for any/untyped); the string names the
  Protocol18 value type as in `photon-serialization.md` (`Byte`, `Bool`, `Short`, `Int`,
  `Float`, `String`, `ByteArray`, `IntArray`, `StringArray`, `ObjectArray`, `Array`,
  `Hashtable`, `Dictionary`, `Null`). On the wire Protocol18 picks the compact form of an
  integer (`Int1`, `Int2`, `CompressedInt`, `IntZero`, ...); decoders must accept every
  form, and `Int` means "any 32-bit integer form". Where a payload is one of several
  alternative value types, the struct lists one `VAR` per form and says so.
- Strings are UTF-8. Server time is the Photon server clock: an `i32` millisecond
  counter that wraps and may be negative.
- Event codes are `u8`, given in decimal.

## Overview

```
UDP datagram (photon-transport.md: eNet command, GCM datagram encryption)
└─ Photon message F3 <type> (photon-messages.md, photon-serialization.md)
   ├─ out: OperationRequest op 253 RaiseEvent ............ struct VrcRaiseEventRequest
   │       244 Code = VRChat event code (enum VrcEventCode)
   │       245 Data = payload (struct per event, below)
   │       252 / 246 / 247 = targets, receiver group, cache
   └─ in:  EventData, Code = VRChat event code ............ struct VrcEventDataEnvelope
           245 Data = payload, 254 = sender actor (0 = server)

Payload families
├─ byte[] with LE header:  1 voice, 6 RPC, 10 Udon scene sync, 11 Udon player sync,
│                          14/16/17 object sync (header here, body in vrchat-movement.md),
│                          7/12/13 (vrchat-movement.md)
├─ Dictionary<byte,object>: 18 Udon RPC, 33 moderation, 34 rate limits, 74 world objects, 76 emoji
├─ Hashtable:              42 user state, 202 instantiate
├─ object[]:               24/25 snapshot chunks, 51, 53, 70, 71
└─ scalar / none:          2 string, 3/5/20 none, 8 bool, 22 int[2], 35 null, 40 short, 43 string, 44 byte

Join (op 231 → op 226 #1 → op 226 #2 → post-join raises 34, 202, 3)
├─ op 231 param 216: struct VrcAuthQueryString
└─ op 226 #2: struct VrcJoinGameRequest
   ├─ 248: struct VrcGameProperties (enum VrcGamePropertyKey)
   └─ 249: struct VrcPlayerPropertiesSent; peers later see struct VrcActorPropertiesReceived
```

## Enums

### enum VrcEventCode
Source: `crates/vrc-net/src/events.rs:20`.

```cpp
// Op 253 param 244 outgoing; EventData.Code incoming. Era: CURRENT. HIST-2021 meanings
// are in VrcEventCodeHist2021 (do not dispatch CURRENT traffic on that one).
// Codes 223 (AuthEvent), 226 (AppStats, sender -1), 253 (PropertiesChanged), 254 (Leave)
// and 255 (Join) are Photon LoadBalancing events, not VRChat ones: see photon-messages.md.
// The crate returns any code not listed here as VrcEventKind::Unknown with the raw payload,
// and a listed code whose payload does not match as VrcEventKind::Malformed
// (crates/vrc-net/src/events.rs:396).
enum class VrcEventCode : u8 {
    Voice                 = 1,   // [uncertain] CURRENT widths inferred. USpeak/Opus voice, byte[]; struct VrcVoicePacketCurrent
    ExecutiveMessage      = 2,   // server text shown on screen / disconnect reason; struct VrcExecutiveMessage
    SyncRequest           = 3,   // empty event aimed at one actor (252=[actor]) after join
    MasterSync            = 4,   // [uncertain] "Master sync"; VRCX treats it as master changed; payload kept raw
    DataSyncRequest       = 5,   // empty event aimed at the master (252=[actor])
    Rpc                   = 6,   // [uncertain] 26-byte header unknown. RPC trigger, byte[]; struct VrcRpcCurrent
    UnreliableObjectSync  = 7,   // unreliable object sync (drones, can carry movement); layout in vrchat-movement.md
    Interest              = 8,   // [uncertain] interest management; struct VrcInterestPayload
    ReliableSerialization = 9,   // [uncertain] HIST-2021 only; not seen in CURRENT captures; kept raw
    UdonSceneSync         = 10,  // Udon sync of scene objects; struct VrcUdonSceneSync
    UdonPlayerSync        = 11,  // [uncertain] Udon sync of player objects (chunked FlatBuffers); struct VrcUdonPlayerSync
    Movement              = 12,  // player movement / IK; layout in vrchat-movement.md
    AvatarParameters      = 13,  // avatar parameter sync (~20 Hz); layout in vrchat-movement.md
    Props                 = 14,  // [uncertain] props; struct VrcObjectSyncHeader + body (vrchat-movement.md)
    ObjectSync            = 16,  // [uncertain] object sync; struct VrcObjectSyncHeader + body
    Pickup                = 17,  // VRCPickup sync (retail capture); struct VrcObjectSyncHeader + body
    UdonRpc               = 18,  // Udon network event; struct VrcUdonRpc
    JoinWorld             = 20,  // "Join world", sender 0, no payload
    Unknown21             = 21,  // TODO seen in captures, purpose and payload unknown (docs/protocol/vrchat-photon.md:350)
    TakeOwnership         = 22,  // [viewId, newOwner]; struct VrcTakeOwnership
    Unknown23             = 23,  // TODO seen outgoing in a retail capture: 246=1 (All), payload object[] { IntArray [] } (.analysis/retail_photon.jsonl:121); not modelled by the crate
    SnapshotIn            = 24,  // instance snapshot chunk, server -> client; struct VrcSnapshotChunkIn
    SnapshotOut           = 25,  // snapshot chunk, client -> server; struct VrcSnapshotChunkOut
    Unknown26             = 26,  // TODO seen in captures, purpose unknown (docs/protocol/vrchat-photon.md:350)
    Unknown28             = 28,  // TODO seen in captures; maybe the actor number of the latest joiner
    Moderation            = 33,  // moderation / ExecutiveAction; struct VrcModerationEvent, enum VrcModerationType
    RateLimitTable        = 34,  // rate-limit table; raise with no payload to request it; struct VrcRateLimitTableCurrent
    RateLimitUpdate       = 35,  // "ping-ish", ~1 Hz, sender 0, Null payload; struct VrcRateLimitUpdate
    UserRecordUpdate      = 40,  // [uncertain] CURRENT meaning "avatar refresh?". Short bitmask, enum VrcUserRecordFlags
    UserState             = 42,  // changed actor properties of the sender; struct VrcUserState
    Chatbox               = 43,  // chatbox message; struct VrcChatboxMessage
    Typing                = 44,  // typing indicator; struct VrcTypingIndicator
    OnLoaded              = 51,  // [uncertain] "OnLoaded?" [viewId, bool, Dictionary[]], sender 0; struct VrcOnLoaded
    StorePurchase         = 53,  // [uncertain] store purchase notice; struct VrcStorePurchase
    PhysBonesPermissions  = 60,  // who may touch the sender's PhysBones (retail capture); struct VrcPhysBonesPermissions
    AntiCheat             = 66,  // EAC message relay: opaque, out of scope for docs/formats
    Unknown67             = 67,  // TODO labelled "AppId" by one source, payload unknown (docs/protocol/vrchat-photon.md:363)
    PortalLegacy          = 70,  // [uncertain] portal path read by VRCX, sub-code in [0]; struct VrcPortalLegacy
    EmojiLegacy           = 71,  // [uncertain] legacy emoji, replaced by 76; struct VrcEmojiLegacy
    PrivateAvatarToken    = 73,  // [uncertain] private-avatar access token, single-use; recognised and discarded by the crate
    WorldObject           = 74,  // world-object multiplexer (portal, pedestal, sticker, print, drone, props, warp); struct VrcWorldObject
    Emoji                 = 76,  // emoji {0: id, 1: token}; struct VrcEmoji
    Instantiate           = 202, // PUN-style player instantiate of own VRCPlayer (retail capture); struct VrcInstantiate
};
```

### enum VrcEventCodeHist2021
Source: `docs/protocol/vrchat-photon.md:331`.

```cpp
// Era: HIST-2021 (PUN era). Auxiliary table: do not dispatch CURRENT traffic on it.
// Every value is [uncertain]: single-source historic notes.
enum class VrcEventCodeHist2021 : u8 {
    Voice                   = 1,   // [uncertain] i32 senderActorNr, i32 serverTicks, USpeak packets (struct VrcVoicePacketHist2021)
    ExecutiveMessage        = 2,   // [uncertain] kick / alert text
    PastEvents              = 3,   // [uncertain] request to the master on join, no data
    SyncEvents              = 4,   // [uncertain] master -> joiner, cached past events (format never published)
    SyncFinished            = 5,   // [uncertain] master -> joiner, no data
    ProcessEvent            = 6,   // [uncertain] SDK2 VRC_EventHandler RPC (struct VrcRpcHist2021)
    UnreliableSerialization = 7,   // [uncertain] player IK, camera, muscles, ping
    InterestManagement      = 8,   // [uncertain] client {i32 viewId, u8, u8} records; server int[] of actors
    ReliableSerialization   = 9,   // [uncertain] AV3 params, Udon sync, late-join position
    ExecutiveAction         = 33,  // [uncertain] moderation (same key set as CURRENT)
    RatelimitValueSync      = 34,  // [uncertain] Dictionary<byte,int> code -> events/s (struct VrcRateLimitTableHist2021)
    RatelimitUpdate         = 35,  // [uncertain] Null or int[] of rate-limited actors, 1 Hz
    UserRecordUpdate        = 40,  // [uncertain] Short bitmask (enum VrcUserRecordFlags)
    UserRecordUpdate2       = 42,  // [uncertain] changed properties only, added in build 1169
    PhysBonesPermissions    = 60,  // [uncertain] client string[] user ids, server i32[][]
    PunRpc                  = 200, // [uncertain] PUN RPC
    PunSendSerialize        = 201, // [uncertain] PUN SendSerialize
    PunInstantiation        = 202, // [uncertain] PUN Instantiation: player instantiate
    PunCloseConnection      = 203, // [uncertain] PUN CloseConnection
    PunDestroy              = 204, // [uncertain] PUN Destroy
    PunRemoveCachedRPCs     = 205, // [uncertain] PUN RemoveCachedRPCs
    PunSendSerializeReliable = 206, // [uncertain] PUN SendSerializeReliable
    PunDestroyPlayer        = 207, // [uncertain] PUN DestroyPlayer
    PunAssignMaster         = 208, // [uncertain] PUN AssignMaster
    PunOwnershipRequest     = 209, // [uncertain] PUN OwnershipRequest; rate limit 20/s
    PunOwnershipTransfer    = 210, // [uncertain] PUN OwnershipTransfer; rate limit 90/s
    PunVacantViewIds        = 211, // [uncertain] PUN VacantViewIds
    PunLevelReload          = 212, // [uncertain] PUN levelReload
};
```

### enum VrcSenderActor
Source: `crates/vrc-net/src/session.rs:48`.

```cpp
// Incoming EventData param 254. Only the special values are listed; any positive value is
// a Photon actor number.
enum class VrcSenderActor : i32 {
    Server   = 0,  // server-originated or server-relayed events (8 in, 20, 24, 33 in, 35, 51, 53, 60 in, 74 in); retail captures show it explicitly as IntZero
    AppStats = -1, // [uncertain] Photon event 226 AppStats
};
```

### enum VrcModerationType
Source: `crates/vrc-net/src/moderation.rs:14`.

```cpp
// Event 33, key 0. HIST-2021 ModNetworkEvent table plus CURRENT 25.
enum class VrcModerationType : u8 {
    EnforceModeration = 1,  // [uncertain] HIST-2021 name only; no CURRENT payload known
    Alert             = 2,  // [uncertain] alert: key 5 heading, key 2 text
    Warn              = 3,  // [uncertain] warning: key 5 heading, key 2 text
    Kick              = 4,  // [uncertain] kick notice, key 2 text; event 2 usually carries the reason
    VoteKick          = 5,  // [uncertain] HIST-2021 name only
    PublicBan         = 6,  // [uncertain] HIST-2021 name only
    Ban               = 7,  // [uncertain] HIST-2021 name only
    MicOff            = 8,  // [uncertain] mic turned off by a moderator
    MicVolumeAdjust   = 9,  // [uncertain] HIST-2021 name only
    FriendChange      = 10, // [uncertain] HIST-2021 name only
    WarpToInstance    = 11, // [uncertain] warp: key 8 world id, key 9 instance id
    TeleportUser      = 12, // [uncertain] HIST-2021 name only (key 6 location data)
    QueryOrMessage    = 13, // HIST-2021 "Query"; CURRENT templated message when key 2 is present (struct VrcModerationMessage)
    RequestPlayerMods = 20, // server asks for our block/mute lists; the client answers with the same sub-type (struct VrcPlayerModerationsReply) (retail capture)
    ReplyPlayerMods   = 21, // block/mute state of other viewers towards us (struct VrcPlayerModerationState) (retail capture)
    BlockUser         = 22, // [uncertain] HIST-2021 name only
    MuteUser          = 23, // [uncertain] HIST-2021 name only
    Message           = 25, // CURRENT templated moderation message (struct VrcModerationMessage)
};
```

### enum VrcModerationKey
Source: `crates/vrc-net/src/moderation.rs:42`.

```cpp
// Keys of the event-33 Dictionary<byte,object> (OptoCloud ExecutiveAction names).
enum class VrcModerationKey : u8 {
    Type          = 0,  // enum VrcModerationType
    TargetUser    = 1,  // target / viewer actor number; 0 or absent selects the list form of 33/21
    Message       = 2,  // text, or a template with {{name}} placeholders
    MainProperty  = 3,  // contextual; for 33/20 the string[2][] block/mute lists (retail capture)
    Heading       = 5,  // [uncertain] alert / warn heading
    LocationData  = 6,  // [uncertain] teleport target (HIST-2021)
    WorldId       = 8,  // [uncertain] warp target world
    InstanceId    = 9,  // [uncertain] warp target instance
    BlockedUsers  = 10, // Bool (single form) or IntArray of actors (list form)
    MutedUsers    = 11, // Bool (single form) or IntArray of actors (list form)
    Unknown12     = 12, // TODO IntArray [1] in the retail 33/20 reply (.analysis/retail_photon.jsonl:40); not in the crate
    Substitutions = 14, // Hashtable placeholder name -> value for templated messages
};
```

### enum VrcUserRecordFlags
Source: `crates/vrc-net/src/events.rs:69`.

```cpp
// Flags (bitmask). Event 40 payload (a Photon Short). HIST-2021 meaning; CURRENT listed
// only as "avatar refresh?". All bits [uncertain].
enum class VrcUserRecordFlags : u16 {
    AVATAR               = 0x01, // [uncertain] avatar changed
    FALLBACK_AVATAR      = 0x02, // [uncertain] fallback avatar changed
    USER_ICON            = 0x04, // [uncertain] user icon changed
    STATUS               = 0x08, // [uncertain] status changed
    ALLOW_AVATAR_COPYING = 0x10, // [uncertain] avatar-cloning setting changed
    PROFILE_PICTURE      = 0x20, // [uncertain] profile picture changed
    BIO                  = 0x40, // [uncertain] bio changed
};
```

### enum VrcInterestForm
Source: `crates/vrc-net/src/events.rs:89`.

```cpp
// Event 8 param 245 form, selected by its Protocol18 value type (the crate dispatches on
// it). Values are the Protocol18 type codes.
enum class VrcInterestForm : u8 {
    Flag   = 2,  // Bool (also BooleanFalse/BooleanTrue 27/28): CURRENT incoming, sender 0
    Table  = 67, // [uncertain] record widths TODO. ByteArray (0x43): CURRENT outgoing packed (networkId, state) table, optionally compressed
    Actors = 73, // [uncertain] IntArray (0x49) or all-int object[]: HIST-2021 server -> client actor list
};
```

### enum VrcWorldObjectKind
Source: `crates/vrc-net/src/events.rs:153`.

```cpp
// Event 74 key 0; an obfuscated enum when outgoing, serialized as its integer.
enum class VrcWorldObjectKind : u8 {
    Portal                  = 0,  // portal; key 2 is the owner usr_..., keys 132-135 world data
    AvatarPedestal          = 1,  // [uncertain] avatar pedestal (key 2 = file_...)
    GiftDrop                = 2,  // [uncertain] VRC+ gift drop; also the legacy sticker id
    Print                   = 4,  // [uncertain] print (key 128 = prnt_...)
    DroneBody               = 5,  // [uncertain] drone body
    DroneControllerOrCamera = 6,  // [uncertain] drone controller / camera
    Sticker                 = 8,  // [uncertain] sticker (key 131 short-lived token)
    InventoryPropOld        = 9,  // [uncertain] inventory prop, old form
    WarpEffect              = 10, // [uncertain] warp effect (key 130 token)
    InventoryProp           = 11, // [uncertain] inventory prop, current form
};
```

### enum VrcWorldObjectOp
Source: `crates/vrc-net/src/events.rs:201`.

```cpp
// Event 74 key 1.
enum class VrcWorldObjectOp : u8 {
    Create  = 0,   // create object
    Destroy = 1,   // [uncertain] destroy object
    Event   = 128, // [uncertain] event on an existing object
};
```

### enum VrcPortalLegacySubCode
Source: `crates/vrc-net/src/events.rs:370`; meanings `docs/protocol/vrchat-photon.md:785`.

```cpp
// Event 70, element [0]. Read by VRCX; the crate only extracts the value.
enum class VrcPortalLegacySubCode : u8 {
    Spawn        = 20, // [uncertain] portal spawn: [1] portal id, [2] user id, [5] short name, [8].name world name
    SpawnNoWorld = 21, // [uncertain] portal spawn without world data
    Delete       = 22, // [uncertain] portal deleted
    PlayerCount  = 23, // [uncertain] player count in [3]
    Error        = 24, // [uncertain] portal error
};
```

### enum VrcEmojiLegacyType
Source: `crates/vrc-net/src/events.rs:377`.

```cpp
// Event 71, element [0].
enum class VrcEmojiLegacyType : u8 {
    Default = 0, // [uncertain] built-in emoji; index in [2]
    Custom  = 1, // [uncertain] custom emoji; file id in [1]
};
```

### enum VrcInstantiateViewSlot
Source: `crates/vrc-net/src/config.rs:299`; names `docs/protocol/vrchat-photon.md:698`.

```cpp
// Offset added to actor * multiplier (100000) to form event-202 view ids.
enum class VrcInstantiateViewSlot : i32 {
    VRCPlayer          = 1, // player root; also the instantiation id (key 7) (retail capture)
    USpeak             = 2, // [uncertain] names HIST-2021. Voice component
    PlayableController = 3, // [uncertain] names HIST-2021. Playable controller
    BigData            = 4, // [uncertain] names HIST-2021. Large-data component
};
```

### enum VrcCustomTypeCode
Source: `crates/vrc-net/src/session.rs:37`.

```cpp
// Photon custom-type codes VRChat registers (see photon-serialization.md).
enum class VrcCustomTypeCode : u8 {
    Player     = 80,  // [uncertain] 'P': i32 actor number (HIST-2021)
    Quaternion = 81,  // [uncertain] 'Q': struct VrcQuaternionCustom
    Vector3    = 86,  // [uncertain] 'V': struct VrcVector3Custom
    Vector2    = 100, // [uncertain] 'd': 2 x f32 (HIST-2021)
    Vector4    = 101, // [uncertain] 'e': 4 x f32 (HIST-2021)
};
```

### enum VrcEventType
Source: `docs/protocol/vrchat-photon.md:450`.

```cpp
// HIST-2021 event-6 record, field eventType (SDK2 VRC_EventHandler). Era: HIST-2021.
// Every value [uncertain]: historic, no CURRENT use.
enum class VrcEventType : i32 {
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
```

### enum VrcBroadcastType
Source: `docs/protocol/vrchat-photon.md:468`.

```cpp
// HIST-2021 event-6 record, field broadcastType (SDK2 broadcast mode). Era: HIST-2021.
enum class VrcBroadcastType : i16 {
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
```

### enum VrcJoinGameParam
Source: `crates/vrc-net/src/config.rs:272`.

```cpp
// Photon parameter codes of op 226 JoinGame #2 on the GameServer, with the values VRChat
// sends. Generic meanings: photon-messages.md.
// JoinGame #1 on the MasterServer carries only 255 (room name) and 215 (JoinMode 1)
// (crates/vrc-net/src/session.rs:399). Leave is op 254 with no parameters.
enum class VrcJoinGameParam : u8 {
    RoomOptionFlags     = 191, // Int 0x23 = CheckUserOnJoin | DeleteCacheOnLeave | BroadcastPropsChangeToAll; the response echoes 0x73
    JoinMode            = 215, // Byte 1 = CreateIfNotExists
    CheckUserOnJoin     = 232, // Bool true
    CleanupCacheOnLeave = 241, // Bool true
    GameProperties      = 248, // Hashtable, struct VrcGameProperties
    PlayerProperties    = 249, // Hashtable, struct VrcPlayerPropertiesSent
    Broadcast           = 250, // Bool true
    RoomName            = 255, // String, full VRChat location (wrld_...:<instance>~<tags>)
};
```

### enum VrcGamePropertyKey
Source: `crates/vrc-net/src/config.rs:237`.

```cpp
// Keys of op 226 param 248 as VRChat fills them; 250/253/254 are Photon GamePropertyKey.
enum class VrcGamePropertyKey : u8 {
    JoinToken          = 2,   // String, instance travel token (compact JWE) from /travel/{loc}/token, fresh per join
    TokenVersion       = 3,   // Int, version from the token response, fallback 2
    Unknown4           = 4,   // TODO meaning unknown (value confirmed): Int 225 in the reassembled retail request; captioned "enum Active" in older notes
    Unknown5           = 5,   // TODO meaning unknown (value confirmed): Bool false
    Unknown6           = 6,   // TODO meaning unknown (value confirmed): Bool true
    Unknown7           = 7,   // TODO meaning unknown (value confirmed): Bool false
    PropsListedInLobby = 250, // empty ObjectArray
    IsOpen             = 253, // Bool true
    IsVisible          = 254, // Bool false
};
```

### enum VrcAuthenticateOnceParam
Source: `crates/vrc-net/src/config.rs:68`; values `docs/protocol/vrchat-photon.md:119`.

```cpp
// Op 231 parameters with VRChat's values; generic meanings in photon-messages.md.
enum class VrcAuthenticateOnceParam : u8 {
    EncryptionMode             = 193, // Byte 13 = DatagramEncryptionGCM
    ExpectedProtocol           = 195, // [uncertain] Byte 0
    Region                     = 210, // String Photon region (eu, usw, ...)
    ClientAuthenticationParams = 216, // String query, struct VrcAuthQueryString
    ClientAuthenticationType   = 217, // Byte 0 = Custom
    AppVersion                 = 220, // [uncertain] String Release_<build>_<photonVersion>; current exact value TODO
    ApplicationId              = 224, // String bf0942f7-9935-4192-b359-f092fa85bef1
};
```

## Structures

### struct VrcRaiseEventRequest
Source: `crates/photon-realtime/src/ops.rs:517`.

```cpp
// Op 253 OperationRequest parameter table. Retail captures show only 244 and 245 (or 244
// alone) on most raises; parameter order on the wire follows the order below.
struct VrcRaiseEventRequest {
    VAR(u8, cache, "param 247, Byte, optional: present only when not DoNotCache"); // EventCaching (VRChat: 202 per crate config, see Open questions)
    VAR(i32[], actor_list, "param 252, IntArray, optional"); // target actors; used by 3 and 5 ([master]). Present instead of 246/240
    VAR(u8, group, "param 240, Byte, optional: present only when non-zero and no 252"); // interest group
    VAR(u8, receivers, "param 246, Byte, optional: present only when not Others (0)"); // ReceiverGroup. Retail sends 1 (All) with 23 and 25
    VAR(VrcEventCode, code, "param 244, Byte, required");
    VAR(auto, data, "param 245, any type, optional: absent for no-payload events (3, 5, 34 request)"); // payload
};
```

### struct VrcEventDataEnvelope
Source: `crates/photon-proto/src/message.rs:187`.

```cpp
// Incoming EventData, F3 04 <code>.
struct VrcEventDataEnvelope {
    VAR(VrcEventCode, code, "EventData.Code header byte, not a parameter");
    VAR(auto, data, "param 245, any type, optional: Null or absent for 20, 35"); // payload
    VAR(VrcSenderActor, sender, "param 254, Int"); // sender actor. The crate drops 24 and 34 claiming a remote actor as sender (crates/vrc-net/src/session.rs:1165)
};
```

### struct VrcExecutiveMessage
Source: `crates/vrc-net/src/events.rs:447`.

```cpp
// Event 2 param 245.
struct VrcExecutiveMessage {
    VAR(utf8, text, "param 245, String"); // on-screen or disconnect text, e.g. "You have been kicked". Expect a disconnect after it
};
```

### struct VrcVoiceFrame
Source: `crates/vrc-net/src/payload.rs:82`.

```cpp
// One USpeak packet inside event 1. Little-endian.
struct VrcVoiceFrame {
    le16 index; // 0x00 per-packet counter, wraps
    le16 size;  // 0x02 Opus byte count; > 0x3FF (1023) is rejected (payload.rs:90)
    VAR(u8, opus, size); // one Opus packet; first byte is the TOC
};
```

### struct VrcVoicePacketCurrent
Source: `crates/vrc-net/src/payload.rs:107`.

```cpp
// Event 1 byte[], CURRENT. [uncertain] field widths and byte order inferred
// (little-endian from the ImHex pattern's default).
struct VrcVoicePacketCurrent {
    lei32 server_time; // 0x00 server time at send
    VAR(VrcVoiceFrame, frames, "until end of buffer");
};
```

### struct VrcVoicePacketHist2021
Source: `crates/vrc-net/src/payload.rs:117`.

```cpp
// Event 1 byte[], HIST-2021. Little-endian (from the ImHex pattern's default).
struct VrcVoicePacketHist2021 {
    lei32 sender_actor_nr; // 0x00 sender actor number
    lei32 server_ticks;    // 0x04 server time at send
    VAR(VrcVoiceFrame, frames, "until end of buffer; normally 2-3");
};
```

### struct VrcRpcCurrent
Source: `crates/vrc-net/src/payload.rs:153`.

```cpp
// Event 6 byte[], CURRENT.
struct VrcRpcCurrent {
    u8 header[26]; // 0x00 TODO layout unknown
    VAR(utf8, method_text, "rest of buffer"); // text such as "(Camera) >> ChangeVisibility"; readers strip control characters
};
```

### struct VrcRpcHist2021
Source: `crates/vrc-net/src/payload.rs:171`.

```cpp
// Event 6, HIST-2021 (XanotyPhoton RPC.Deserialize). BIG-endian (Photon Protocol.Serialize).
// [uncertain] all unkN fields are unnamed in every source.
struct VrcRpcHist2021 {
    bef32 unk0;     // 0x00 unnamed
    bei32 unk1;     // 0x04 unnamed
    bei16 name_len; // 0x08 negative is invalid
    VAR(utf8, name, name_len); // RPC name
    bei32 event_type;       // enum VrcEventType
    bei16 unk2;             // unnamed
    bei32 unk3;             // unnamed
    bef32 unk4;             // unnamed
    bei32 unk5;             // unnamed
    bei16 param_string_len; // length of the next field
    VAR(utf8, parameter_string, param_string_len);
    bef32 unk6;             // unnamed
    bei16 broadcast_type;   // enum VrcBroadcastType
    bei16 param_bytes_len;  // length of the next field
    VAR(u8, parameter_bytes, param_bytes_len); // raw parameter bytes
};
```

### struct VrcObjectSyncHeader
Source: `crates/vrc-net/src/payload.rs:35`.

```cpp
// Shared by events 7, 14, 16, 17 (byte[]). Little-endian.
struct VrcObjectSyncHeader {
    lei32 view_id;     // 0x00 view / network id
    lei32 server_time; // 0x04 server time, ms
    VAR(u8, body, "rest of buffer"); // animator/pose state, position, rotation: see vrchat-movement.md
};
```

### struct VrcUdonSceneSync
Source: `crates/vrc-net/src/payload.rs:60`.

```cpp
// Event 10 byte[], never chunked. Little-endian.
struct VrcUdonSceneSync {
    lei32 network_id; // 0x00 scene object network id
    lei32 timestamp;  // 0x04 server time, ms
    VAR(u8, body, "rest of buffer"); // synced variables; shape depends on the Udon program
};
```

### struct VrcUdonPlayerSync
Source: `crates/vrc-net/src/events.rs:308`.

```cpp
// Event 11 byte[], kept raw by the crate. [uncertain] layout from one retail frame.
struct VrcUdonPlayerSync {
    lei32 network_id;   // 0x00 retail capture: 28 00 00 00 = 40 (docs/protocol/photon-deep-events.md:147)
    lei32 second_field; // 0x04 TODO retail capture: same value as the concurrent event-17 server time; older notes call it message id + chunk counter
    VAR(u8, flatbuffer, "rest of buffer"); // FlatBuffers chunk; valid only after reassembly of all chunks of a message. Schema TODO
};
```

### struct VrcInterestPayload
Source: `crates/vrc-net/src/events.rs:464`.

```cpp
// Event 8 param 245: exactly ONE of the forms below, selected by the value type
// (enum VrcInterestForm).
struct VrcInterestPayload {
    VAR(bool, flag, "param 245 is Bool"); // CURRENT incoming, sender 0
    VAR(u8, table, "param 245 is ByteArray"); // [uncertain] CURRENT outgoing; packed (networkId, state) records, first byte selects plain vs compressed. Widths TODO
    VAR(i32[], actors, "param 245 is IntArray"); // [uncertain] HIST-2021 incoming: actors we receive from
};
```

### struct VrcUdonRpc
Source: `crates/vrc-net/src/events.rs:102`.

```cpp
// Event 18 Dictionary<byte,object>.
struct VrcUdonRpc {
    VAR(u8, action, "key 0, Byte, required"); // seen: 2
    VAR(i32, entry_hash, "key 1, Int, required"); // hash of the entry-point name, unsigned value in a signed field. Hash function TODO
    VAR(i32, network_id, "key 2, Int, required"); // view / network id of the target behaviour
    VAR(u8, arg_count, "key 3, Byte, present only with arguments"); // <= 8
    VAR(u8, args, "key 4, ByteArray, present only with arguments"); // FlatBuffers table, schema TODO; > 1024 B is split (wire form TODO)
    VAR(i32, unknown_255, "key 255, Int, present only with arguments"); // meaning TODO. The crate does not send it
};
```

### struct VrcTakeOwnership
Source: `crates/vrc-net/src/events.rs:481`.

```cpp
// Event 22 IntArray of 2 elements.
struct VrcTakeOwnership {
    VAR(i32, view_id, "[0], Int, required"); // object view id
    VAR(i32, new_owner, "[1], Int, required"); // new owner actor number. Last writer wins, no ack
};
```

### struct VrcSnapshotChunkIn
Source: `crates/vrc-net/src/snapshot.rs:7`.

```cpp
// Event 24 ObjectArray of 4 elements, server -> client, sender 0, once at join.
struct VrcSnapshotChunkIn {
    VAR(i32, msg_id, "[0], Int, required"); // shared by all chunks of one snapshot
    VAR(i32, chunk_count, "[1], Int, required"); // number of chunks
    VAR(i32, chunk_index, "[2], Int, required"); // 0-based
    VAR(u8, chunk, "[3], ByteArray, required"); // concatenated in index order; the result starts 1F 8B (gzip) in the retail capture, then a FlatBuffers snapshot (schema TODO)
};
```

### struct VrcSnapshotChunkOut
Source: `crates/vrc-net/src/events.rs:488`.

```cpp
// Event 25 ObjectArray of 3 elements, client -> server; retail sends it with 246 = 1 (All).
struct VrcSnapshotChunkOut {
    VAR(i32, chunk_count, "[0], Int, required"); // number of chunks
    VAR(i32, chunk_index, "[1], Int, required"); // 0-based
    VAR(u8, chunk, "[2], ByteArray, required"); // gzip stream (first chunk starts 1F 8B); inflated: index + records keyed by object id
};
```

### struct VrcModerationEvent
Source: `crates/vrc-net/src/moderation.rs:133`.

```cpp
// Event 33 Dictionary<byte,object>; keys are enum VrcModerationKey, sub-type in key 0.
struct VrcModerationEvent {
    VAR(VrcModerationType, type, "key 0, Byte, required");
    VAR(i32, target_user, "key 1, Int, optional");
    VAR(utf8, message, "key 2, String, optional");
    VAR(auto, main_property, "key 3, any type, contextual");
    VAR(utf8, heading, "key 5, String, optional");
    VAR(utf8, world_id, "key 8, String, warp only");
    VAR(utf8, instance_id, "key 9, String, warp only");
    VAR(auto, blocked_users, "key 10, Bool or IntArray, optional"); // see struct VrcPlayerModerationState
    VAR(auto, muted_users, "key 11, Bool or IntArray, optional"); // see struct VrcPlayerModerationState
    VAR(i32[], unknown_12, "key 12, IntArray, retail 33/20 reply only"); // TODO
    VAR(auto, substitutions, "key 14, Hashtable, optional"); // templated messages
};
```

### struct VrcPlayerModerationState
Source: `crates/vrc-net/src/moderation.rs:61`.

```cpp
// Event 33 sub-type 21, server -> client, sender 0.
struct VrcPlayerModerationState {
    VAR(VrcModerationType, type, "key 0, Byte, required"); // 21
    VAR(i32, actor_nr, "key 1, Int, optional"); // single form: the viewer. Absent or 0 selects the list form
    VAR(auto, blocked, "key 10, Bool or IntArray, required"); // single form: that viewer blocked us. List form: actors that blocked us
    VAR(auto, muted, "key 11, Bool or IntArray, required"); // single form: that viewer muted us. List form: actors that muted us
};
```

### struct VrcPlayerModerationsReply
Source: `crates/vrc-net/src/moderation.rs:280`.

```cpp
// Event 33 sub-type 20, client -> server, to Others, reliable, DoNotCache.
// The retail client wrote the keys in the order 3, 12, 0 (.analysis/retail_photon.jsonl:40).
struct VrcPlayerModerationsReply {
    VAR(VrcModerationType, type, "key 0, Byte, required"); // 20
    VAR(utf8[], lists, "key 3, Array of StringArray, required"); // string[2][]: [0] blocked user ids, [1] muted user ids ([uncertain] order); both empty in the retail capture
    VAR(i32[], unknown_12, "key 12, IntArray, sent by retail"); // TODO retail sends [1]; the crate omits it
};
```

### struct VrcModerationMessage
Source: `crates/vrc-net/src/moderation.rs:212`.

```cpp
// Event 33 sub-type 13 (with key 2) or 25.
struct VrcModerationMessage {
    VAR(VrcModerationType, type, "key 0, Byte, required"); // 13 or 25
    VAR(utf8, template, "key 2, String, required"); // text with {{name}} placeholders
    VAR(auto, substitutions, "key 14, Hashtable, optional"); // String -> String or integer. Fill in one pass; never rescan substituted text
};
```

### struct VrcRateLimitTableCurrent
Source: `crates/vrc-net/src/ratelimit.rs:38`.

```cpp
// Event 34 Dictionary<byte,object>, CURRENT; requested by raising 34 with no 245.
struct VrcRateLimitTableCurrent {
    VAR(auto, table, "key 0, Dictionary<byte,int>, required"); // event code -> value ("cooldown", unit TODO; the crate defaults to events/s)
    VAR(bool, ratelimiter_active, "key 2, Bool, optional"); // [uncertain] fan-server form
};
```

### struct VrcRateLimitTableHist2021
Source: `crates/vrc-net/src/ratelimit.rs:49`.

```cpp
// Event 34 Dictionary<byte,int>, HIST-2021.
struct VrcRateLimitTableHist2021 {
    VAR(i32, rate, "key = event code, Int, one per rate-limited event"); // allowed events per second, e.g. {1:60, 6:400, 33:2, 202:1} (test vector crates/vrc-net/src/ratelimit.rs:180)
};
```

### struct VrcRateLimitUpdate
Source: `crates/vrc-net/src/events.rs:513`.

```cpp
// Event 35 param 245: one of the two forms.
struct VrcRateLimitUpdate {
    VAR(auto, data, "param 245 is Null"); // CURRENT: explicit Null, sender 0 (retail capture)
    VAR(i32[], data_hist, "param 245 is IntArray"); // HIST-2021: rate-limited actors
};
```

### struct VrcUserRecordUpdate
Source: `crates/vrc-net/src/events.rs:517`.

```cpp
// Event 40 param 245, a Photon Short (2 bytes).
struct VrcUserRecordUpdate {
    VAR(i16, flags, "param 245, Short"); // enum VrcUserRecordFlags
};
```

### struct VrcUserState
Source: `crates/vrc-net/src/events.rs:523`.

```cpp
// Event 42 Hashtable with String keys, to Others, not cached.
struct VrcUserState {
    VAR(auto, value, "key = <property name>, any type, one per changed property"); // changed actor properties only (keys of struct VrcActorPropertiesReceived), e.g. avatarEyeHeight Int 1700, avatarHipHeight Float, inVRMode Bool. Receivers merge into the sender's actor properties; ignore senders not in the room
};
```

### struct VrcChatboxMessage
Source: `crates/vrc-net/src/events.rs:528`.

```cpp
// Event 43, to Others, DoNotCache, reliable.
struct VrcChatboxMessage {
    VAR(utf8, text, "param 245, String"); // message text; rate-limited by the event-34 table
};
```

### struct VrcTypingIndicator
Source: `crates/vrc-net/src/events.rs:534`.

```cpp
// Event 44 param 245 (1 byte).
struct VrcTypingIndicator {
    VAR(u8, typing, "param 245, Byte"); // 0 or 1 (the crate also accepts Bool)
};
```

### struct VrcOnLoaded
Source: `crates/vrc-net/src/events.rs:537`.

```cpp
// Event 51 ObjectArray of 3 elements, sender 0.
struct VrcOnLoaded {
    VAR(i32, view_id, "[0], Int"); // view id
    VAR(bool, flag, "[1], Bool"); // meaning TODO
    VAR(auto, entries, "[2], DictionaryArray"); // content TODO; kept raw
};
```

### struct VrcStorePurchase
Source: `crates/vrc-net/src/events.rs:546`.

```cpp
// Event 53 ObjectArray of 3 elements.
struct VrcStorePurchase {
    VAR(utf8, tag, "[0], String"); // constant ":20F/" in the only sample; meaning TODO
    VAR(utf8, product_id, "[1], String"); // prod_...
    VAR(utf8[], buyers, "[2], StringArray"); // buyer display names
};
```

### struct VrcPhysBonesPermissions
Source: `crates/vrc-net/src/events.rs:555`.

```cpp
// Event 60 param 245: one of the forms below, by direction and era.
struct VrcPhysBonesPermissions {
    VAR(i32[], actors, "param 245 is IntArray"); // CURRENT client -> server: actor numbers allowed to interact (retail: [1])
    VAR(i32[], actor_lists, "param 245 is Array of IntArray"); // CURRENT server -> client, sender 0: i32[][] (retail: [[1, 1]]); inner meaning TODO
    VAR(utf8[], user_ids, "param 245 is StringArray"); // HIST-2021 client form: full user ids allowed to interact
};
```

### struct VrcPortalLegacy
Source: `crates/vrc-net/src/events.rs:572`.

```cpp
// Event 70 ObjectArray (the crate also accepts a byte-keyed dictionary indexed the same way).
struct VrcPortalLegacy {
    VAR(VrcPortalLegacySubCode, sub_code, "[0], Byte, required");
    VAR(auto, fields, "[1..], per sub-code"); // kept raw
};
```

### struct VrcEmojiLegacy
Source: `crates/vrc-net/src/events.rs:579`.

```cpp
// Event 71 ObjectArray of up to 3 elements (or byte-keyed dictionary).
struct VrcEmojiLegacy {
    VAR(VrcEmojiLegacyType, emoji_type, "[0], Byte");
    VAR(utf8, file_id, "[1], String"); // custom emoji file id; Null for default
    VAR(i32, index, "[2], Int"); // default emoji index
};
```

### struct VrcVec3Le
Source: `crates/vrc-net/src/payload.rs:21`.

```cpp
// Event 74 keys 4/5 ByteArray. Little-endian. Any other blob length is malformed.
struct VrcVec3Le { // size: 12
    lef32 x; // 0x00
    lef32 y; // 0x04
    lef32 z; // 0x08
};
```

### struct VrcWorldObject
Source: `crates/vrc-net/src/events.rs:198`.

```cpp
// Event 74 Dictionary<byte,object>; incoming sender is always 0. The crate treats every
// key as optional.
struct VrcWorldObject {
    VAR(VrcWorldObjectKind, kind, "key 0, Byte");
    VAR(VrcWorldObjectOp, op, "key 1, Byte");
    VAR(utf8, uid, "key 2, String"); // object UID, or the owner usr_... for portals
    VAR(utf8, owner, "key 3, String"); // owner usr_..., filled in by the server. Attribute objects by key 3 (key 2 for portals)
    VAR(VrcVec3Le, position, "key 4, ByteArray of 12");
    VAR(VrcVec3Le, rotation, "key 5, ByteArray of 12"); // euler degrees
    VAR(i32, lifetime, "key 6, Int"); // seconds (30 for portals)
    VAR(auto, key_7, "key 7, Bool or Byte"); // TODO meaning (portal create: 7 = false)
    VAR(auto, key_8, "key 8, Bool or Byte"); // TODO meaning (portal create: 8 = All)
    VAR(auto, key_9, "key 9, Bool or Byte"); // TODO meaning
    VAR(auto, key_11, "key 11, Bool or Byte"); // TODO meaning
    VAR(auto, kind_specific, "keys 128+, any type"); // kind-specific; contains short-lived JWE tokens for stickers (131) and warp effects (130); do not cache or replay
};
```

### struct VrcEmoji
Source: `crates/vrc-net/src/events.rs:591`.

```cpp
// Event 76 Dictionary<byte,object>.
struct VrcEmoji {
    VAR(utf8, id, "key 0, String"); // default_cloud or inv_...
    VAR(utf8, token, "key 1, String"); // single-use JWE from the API; not reusable. The crate drops it
};
```

### struct VrcVector3Custom
Source: `crates/vrc-net/src/payload.rs:240`.

```cpp
// Photon custom type 86 'V'. BIG-endian.
struct VrcVector3Custom { // size: 12
    bef32 x; // 0x00
    bef32 y; // 0x04
    bef32 z; // 0x08
};
```

### struct VrcQuaternionCustom
Source: `crates/vrc-net/src/payload.rs:245`.

```cpp
// Photon custom type 81 'Q'. BIG-endian.
struct VrcQuaternionCustom { // size: 16
    bef32 x; // 0x00
    bef32 y; // 0x04
    bef32 z; // 0x08
    bef32 w; // 0x0C
};
```

### struct VrcInstantiate
Source: `crates/vrc-net/src/events.rs:251`.

```cpp
// Event 202 Hashtable with Byte keys (PUN SendInstantiate layout).
// A peer counts as "ready" once its 202 arrives (crates/vrc-net/src/session.rs:1187).
struct VrcInstantiate {
    VAR(utf8, prefab, "key 0, String, required"); // "VRCPlayer"
    VAR(VrcVector3Custom, position, "key 1, custom type V, optional"); // not sent by the CURRENT retail client; the crate sends it by default
    VAR(VrcQuaternionCustom, rotation, "key 2, custom type Q, optional"); // same caveat as key 1
    VAR(i32[], view_ids, "key 4, IntArray, required"); // actor * 100000 + slot, slots 1..4 (enum VrcInstantiateViewSlot)
    VAR(i32, time, "key 6, Int, required"); // server time at send
    VAR(i32, instantiation_id, "key 7, Int, required"); // = view_ids[0]
};
```

### struct VrcAuthQueryString
Source: `crates/vrc-net/src/config.rs:68`.

```cpp
// Op 231 param 216, a URL query string (k=v joined by &, in this order).
struct VrcAuthQueryString {
    VAR(utf8, token, "query key token"); // VRChat API auth cookie value (authcookie_...), not a JWT
    VAR(utf8, user, "query key user"); // usr_... user id
    VAR(utf8, hwid, "query key hwid"); // 40 hex chars; derivation unknown; caller-supplied, never generated
    VAR(utf8, platform, "query key platform"); // standalonewindows, android, ...
    VAR(utf8, unityVersion, "query key unityVersion"); // engine version; 6000.0.67f1-DWR on the 2026-12-07 build
};
```

### struct VrcGameProperties
Source: `crates/vrc-net/src/config.rs:237`.

```cpp
// Op 226 param 248 Hashtable with Byte keys, in this order. Keys: enum VrcGamePropertyKey.
struct VrcGameProperties {
    VAR(bool, is_open, "key 253, Bool, required"); // true
    VAR(bool, is_visible, "key 254, Bool, required"); // false (keeps rooms out of the lobby listing)
    VAR(auto, props_listed_in_lobby, "key 250, ObjectArray, required"); // empty
    VAR(utf8, join_token, "key 2, String, required"); // instance travel token (JWE, ~2 KB)
    VAR(i32, token_version, "key 3, Int, required"); // from the token response; fallback 2
    VAR(i32, unknown_4, "key 4, Int"); // 225; TODO meaning
    VAR(bool, unknown_5, "key 5, Bool"); // false; TODO meaning
    VAR(bool, unknown_6, "key 6, Bool"); // true; TODO meaning
    VAR(bool, unknown_7, "key 7, Bool"); // false; TODO meaning
};
```

### struct VrcPlayerPropertiesSent
Source: `crates/vrc-net/src/config.rs:124`.

```cpp
// Op 226 param 249 Hashtable with String keys, in this order.
struct VrcPlayerPropertiesSent {
    VAR(i32, faceTrackingVersion, "key \"faceTrackingVersion\", Int, required"); // 1
    VAR(bool, modTag, "key \"modTag\", Bool, required"); // false
    VAR(bool, isInvisible, "key \"isInvisible\", Bool, required"); // false (the server rejects true from non-privileged users)
    VAR(bool, inVRMode, "key \"inVRMode\", Bool, required"); // VR or desktop
    VAR(bool, showSocialRank, "key \"showSocialRank\", Bool, required"); // true by default
    VAR(bool, showGroupBadgeToOthers, "key \"showGroupBadgeToOthers\", Bool, required"); // true by default
    VAR(utf8, groupOnNameplate, "key \"groupOnNameplate\", String, required"); // grp_..., or "" when no group
    VAR(bool, useImpostorAsFallback, "key \"useImpostorAsFallback\", Bool, required"); // false by default
    VAR(i32, avatarEyeHeight, "key \"avatarEyeHeight\", Int, absent on the first join of a session"); // e.g. 880 ([uncertain] millimetres)
    VAR(f32, avatarHipHeight, "key \"avatarHipHeight\", Float, absent on the first join of a session"); // e.g. 0.5976793
};
```

### struct VrcJoinGameRequest
Source: `crates/vrc-net/src/config.rs:272`.

```cpp
// Op 226 #2 parameter table; codes and values in enum VrcJoinGameParam.
struct VrcJoinGameRequest {
    VAR(utf8, room_name, "param 255, String, required"); // location string
    VAR(u8, join_mode, "param 215, Byte, required"); // 1
    VAR(VrcPlayerPropertiesSent, player_properties, "param 249, Hashtable, required");
    VAR(bool, broadcast, "param 250, Bool, required"); // true
    VAR(VrcGameProperties, game_properties, "param 248, Hashtable, required");
    VAR(i32, room_option_flags, "param 191, Int, required"); // 0x23
    VAR(bool, check_user_on_join, "param 232, Bool, required"); // true
    VAR(bool, cleanup_cache_on_leave, "param 241, Bool, required"); // true
};
```

### struct VrcUserRecord
Source: `crates/vrc-net/src/registry.rs:110`; key list `docs/protocol/vrchat-photon.md:247`.

```cpp
// The "user" actor property, Hashtable with String keys. Mirrors the VRChat API user
// record. Keys after displayName are not read by the crate
// ([uncertain] key list from VoxTrace/VRCX).
struct VrcUserRecord {
    VAR(utf8, id, "key \"id\", String"); // usr_...; the crate's actor <-> user index
    VAR(utf8, displayName, "key \"displayName\", String"); // display name
    VAR(auto, developerType, "key \"developerType\"");
    VAR(auto, currentAvatarImageUrl, "key \"currentAvatarImageUrl\"");
    VAR(auto, currentAvatarThumbnailImageUrl, "key \"currentAvatarThumbnailImageUrl\"");
    VAR(auto, profilePicOverride, "key \"profilePicOverride\"");
    VAR(auto, userIcon, "key \"userIcon\"");
    VAR(auto, last_platform, "key \"last_platform\"");
    VAR(auto, allowAvatarCopying, "key \"allowAvatarCopying\"");
    VAR(auto, pronouns, "key \"pronouns\"");
    VAR(auto, status, "key \"status\"");
    VAR(auto, statusDescription, "key \"statusDescription\"");
    VAR(auto, bio, "key \"bio\"");
    VAR(auto, tags, "key \"tags\"");
    VAR(auto, ageVerified, "key \"ageVerified\"");
    VAR(auto, ageVerificationStatus, "key \"ageVerificationStatus\"");
    VAR(auto, iconUrl, "key \"iconUrl\"");
    VAR(auto, iconFrame, "key \"iconFrame\"");
    VAR(auto, nameplateEffect, "key \"nameplateEffect\"");
    VAR(auto, profileEffect, "key \"profileEffect\"");
    VAR(auto, bannerType, "key \"bannerType\"");
    VAR(auto, bannerColor, "key \"bannerColor\"");
    VAR(auto, bannerUrl, "key \"bannerUrl\"");
};
```

### struct VrcActorPropertiesReceived
Source: `crates/vrc-net/src/registry.rs:17`.

```cpp
// Actor properties as peers see them (op 226 response param 249, event 255 param 249,
// event 253, event 42); filled in by the server. Hashtable with String keys.
struct VrcActorPropertiesReceived {
    VAR(VrcUserRecord, user, "key \"user\", Hashtable"); // authoritative identity
    VAR(auto, avatarDict, "key \"avatarDict\", Hashtable"); // current avatar (trimmed API record with unityPackages[]); see vrchat-movement.md and unity-assetbundle.md
    VAR(auto, favatarDict, "key \"favatarDict\", Hashtable"); // fallback avatar, same shape
    VAR(bool, isInstanceCreator, "key \"isInstanceCreator\", Bool"); // server-set
    VAR(bool, canModerateInstance, "key \"canModerateInstance\", Bool"); // server-set
    VAR(utf8, platform, "key \"platform\", String"); // peer platform
    VAR(VrcPlayerPropertiesSent, sent_keys, "the keys of struct VrcPlayerPropertiesSent, relayed"); // modTag presence is not a moderator signal on CURRENT; see Open questions
};
```

## Worked example

**1. Outgoing event 202 Instantiate** (retail client, `.analysis/retail_photon.jsonl:101`,
decoded with `cargo run -q -p photon-proto --example decodehex -- <hex>`). Our actor is 1.

```
f3                       Photon message
02                       OperationRequest
fd                       op 253 RaiseEvent
02                       2 parameters (no 247 cache, no 252)
f4 03 ca                 param 244 Code: Byte 202                 enum VrcEventCode
f5 15 04                 param 245 Data: Hashtable, 4 entries     struct VrcInstantiate
   22                      key ByteZero (0)
   07 09 56 52 43 50 6c 61 79 65 72
                           String(9) "VRCPlayer"                   prefab
   03 04                   key Byte 4
   49 04 c2 9a 0c c4 9a 0c c6 9a 0c c8 9a 0c
                           CompressedIntArray(4), zigzag varints:
                           200002/2=100001 100002 100003 100004    view_ids = 1*100000 + slot 1..4
   03 06                   key Byte 6
   09 9c bf e1 d1 0e       CompressedInt 3929563036/2 = 1964781518 time (server ms)
   03 07                   key Byte 7
   09 c2 9a 0c             CompressedInt 100001                    instantiation_id = view_ids[0]
```

No keys 1/2 (position/rotation) and no param 247: see Open questions.

**2. Outgoing event 42 UserState** (retail client, `.analysis/retail_photon.jsonl:305`):

```
f3 02 fd 02              OperationRequest, op 253, 2 parameters
f4 03 2a                 244 Code: Byte 42
f5 15 02                 245 Data: Hashtable, 2 entries           struct VrcUserState
   07 0f 61 76 61 74 61 72 45 79 65 48 65 69 67 68 74
                           key String(15) "avatarEyeHeight"
   0d a4 06                Int2 0x06a4 = 1700
   07 0f 61 76 61 74 61 72 48 69 70 48 65 69 67 68 74
                           key String(15) "avatarHipHeight"
   05 dc c1 05 3f          Float LE 0x3f05c1dc = 0.5224893
```

**3. Incoming event 33 sub-type 21, list form** (retail client, `.analysis/retail_photon.jsonl:42`):

```
f3 04 21 02              EventData, code 33, 2 parameters
f5 14 03 00 03           245: Dictionary<Byte,Object>, 3 entries  struct VrcPlayerModerationState
   00  03 15               key 0  = Byte 21                        enum VrcModerationType ReplyPlayerMods
   0a  49 00               key 10 = IntArray []                    no one blocked us
   0b  49 00               key 11 = IntArray []                    no one muted us
fe 1e                    254 sender: IntZero = 0                  enum VrcSenderActor Server
```

**4. Event 10 header** (test vector `crates/vrc-net/src/payload.rs:258`, from
`docs/protocol/vrchat-photon.md` §9.1). Param 245 `byte[]` content:

```
1d 01 00 00              network_id i32 LE = 285                  struct VrcUdonSceneSync
56 20 3e ed              timestamp  i32 LE = 0xed3e2056 = -314695594 (wrapped server ms)
…                        program-specific body
```

## Implementation map

| Item | Location |
|------|----------|
| enum VrcEventCode | `crates/vrc-net/src/events.rs:20` |
| decode dispatch (`try_decode_event`, `decode_event`) | `crates/vrc-net/src/events.rs:438`, `crates/vrc-net/src/events.rs:619` |
| enum VrcUserRecordFlags | `crates/vrc-net/src/events.rs:69` |
| enum VrcInterestForm / struct VrcInterestPayload | `crates/vrc-net/src/events.rs:89` |
| struct VrcUdonRpc | `crates/vrc-net/src/events.rs:102` |
| enum VrcWorldObjectKind, struct VrcWorldObject | `crates/vrc-net/src/events.rs:153`, `crates/vrc-net/src/events.rs:198` |
| struct VrcInstantiate (decode) | `crates/vrc-net/src/events.rs:251` |
| struct VrcPhysBonesPermissions | `crates/vrc-net/src/events.rs:264` |
| struct VrcObjectSyncHeader, VrcUdonSceneSync | `crates/vrc-net/src/payload.rs:35`, `crates/vrc-net/src/payload.rs:60` |
| struct VrcVoicePacketCurrent, VrcVoicePacketHist2021, VrcVoiceFrame | `crates/vrc-net/src/payload.rs:94`, `crates/vrc-net/src/payload.rs:82` |
| struct VrcRpcCurrent, VrcRpcHist2021 | `crates/vrc-net/src/payload.rs:153`, `crates/vrc-net/src/payload.rs:171` |
| struct VrcVec3Le, VrcVector3Custom, VrcQuaternionCustom | `crates/vrc-net/src/payload.rs:21`, `crates/vrc-net/src/payload.rs:240`, `crates/vrc-net/src/payload.rs:245` |
| enum VrcModerationType, VrcModerationKey | `crates/vrc-net/src/moderation.rs:14`, `crates/vrc-net/src/moderation.rs:42` |
| struct VrcModerationEvent / VrcPlayerModerationState / VrcModerationMessage | `crates/vrc-net/src/moderation.rs:177` |
| struct VrcPlayerModerationsReply (encode) | `crates/vrc-net/src/moderation.rs:280` |
| struct VrcRateLimitTableCurrent, VrcRateLimitTableHist2021 | `crates/vrc-net/src/ratelimit.rs:38` |
| struct VrcSnapshotChunkIn/Out, reassembly | `crates/vrc-net/src/snapshot.rs:7`, `crates/vrc-net/src/snapshot.rs:67` |
| struct VrcAuthQueryString | `crates/vrc-net/src/config.rs:68` |
| struct VrcPlayerPropertiesSent | `crates/vrc-net/src/config.rs:124` |
| struct VrcGameProperties, enum VrcGamePropertyKey | `crates/vrc-net/src/config.rs:237` |
| struct VrcJoinGameRequest, enum VrcJoinGameParam | `crates/vrc-net/src/config.rs:272` |
| Instantiate encode, post-join raises (34, 202, 3, 5) | `crates/vrc-net/src/session.rs:826`, `crates/vrc-net/src/session.rs:779` |
| Outgoing helpers (43, 44, 42, 33/20, 18) | `crates/vrc-net/src/session.rs:946`–`crates/vrc-net/src/session.rs:993` |
| Incoming handling (sender checks, 42 merge, 202 ready, 24 reassembly) | `crates/vrc-net/src/session.rs:1152` |
| struct VrcActorPropertiesReceived, VrcUserRecord | `crates/vrc-net/src/registry.rs:17`, `crates/vrc-net/src/registry.rs:110` |
| struct VrcRaiseEventRequest | `crates/photon-realtime/src/ops.rs:517` |
| struct VrcEventDataEnvelope (sender) | `crates/photon-proto/src/message.rs:187` |

## Open questions

1. **Event 202 cache and pose keys (code vs capture).** The retail raise has only params
   244/245 and payload keys 0/4/6/7 (`.analysis/retail_photon.jsonl:101`). The crate
   defaults to `247 = 4` AddToRoomCache (`crates/vrc-net/src/config.rs:323`) and sends
   keys 1/2 with a zero pose (`crates/vrc-net/src/config.rs:321`). The capture is newer;
   the code defaults look wrong for CURRENT. The same capture shows the view-id multiplier
   is 100000 (actor 1 → 100001), which settles `docs/protocol/vrchat-photon.md` §10 item 5.
2. **Event 33/20 reply key 12.** Retail sends `{3: string[2][], 12: IntArray [1], 0: 20}`
   (`.analysis/retail_photon.jsonl:40`); `player_moderations_reply`
   (`crates/vrc-net/src/moderation.rs:280`) omits key 12. Meaning of key 12 `TODO`.
   Also: the reply reuses sub-type 20, not the HIST-2021 name "Reply_PlayerMods" (21);
   the capture confirms 20.
3. **Event 60 direction forms.** Retail client → server is `IntArray` `[1]` (actor
   numbers), not the `string[]` of user ids in `docs/protocol/vrchat-photon.md` §6.14 and
   the `UserIds` doc comment (`crates/vrc-net/src/events.rs:265`). Server → client is
   `i32[][]` `[[1, 1]]`; inner meaning `TODO`.
4. **Event 34 request payload (doc vs capture).** `docs/protocol/photon-deep-events.md:231`
   says the outgoing 34 carries a `byte[]`; the retail frame is `f3 02 fd 01 f4 03 22`, one
   parameter, no 245 (`.analysis/retail_photon.jsonl:31`). The code (no payload) is right;
   the doc misread trailing bytes.
5. **Event 24 compression.** The retail chunk starts `1F 8B` (`.analysis/retail_photon.jsonl:126`):
   gzip, like 25. `docs/protocol/vrchat-photon.md` §6.10 lists it as `TODO`; the crate
   only checks the gzip magic (`crates/vrc-net/src/snapshot.rs:31`). FlatBuffers schema `TODO`.
6. **Event 11 header.** Older notes: network id, message id, chunk counter. The retail
   frame shows `i32 networkId` then a value equal to the concurrent event-17 server time
   (`docs/protocol/photon-deep-events.md:147`). Second field and chunking fields `TODO`.
7. **Event 23** is raised by retail with `246 = 1` and `object[] { int[] [] }`
   (`.analysis/retail_photon.jsonl:121`); not in the crate's `VrcEventCode` (listed here as `Unknown23`). Purpose `TODO`.
   Codes 21, 26, 28, 67 also `TODO`.
8. **`modTag` as a moderator signal.** `Player::has_mod_tag` (`crates/vrc-net/src/registry.rs:100`)
   returns true whenever the key exists, but CURRENT clients, retail and OpenVRC alike
   (`crates/vrc-net/src/config.rs:130`), send `modTag = false`; so it flags every player.
   Suspected bug; the HIST-2021 VRCX heuristic does not carry over.
9. **Player properties doc drift.** `docs/protocol/vrchat-photon.md` §4.1 lists
   `useImpostorAsFallback = True` and no `faceTrackingVersion`/`modTag`; the 2026-12-06
   capture used by the code sends `false` and both extra keys (`crates/vrc-net/src/config.rs:129`).
   The capture is newer; the doc is stale. Inside the code, the field doc comment says
   `groupOnNameplate` is omitted when `None` (`crates/vrc-net/src/config.rs:91`) but
   `to_properties` sends `""` (`crates/vrc-net/src/config.rs:136`), matching retail.
10. **Game property 4.** Older notes: obfuscated enum shown as "Active". The reassembled
    retail request has `Int 225` (`crates/vrc-net/src/config.rs:176`). Meaning of 3–7 `TODO`.
    The doc comment at `crates/vrc-net/src/config.rs:155` is garbled text ("unknatp ig"),
    as is `crates/vrc-net/src/lib.rs:17`.
11. **`unityVersion`.** The 2026-12-07 capture shows `6000.0.67f1-DWR`
    (`docs/protocol/vrchat-photon.md:110`); the field comment at
    `crates/vrc-net/src/config.rs:28` still says `6000.0.67f1`. Caller-supplied, so no wire
    impact.
12. **Join token fallback.** When the travel-token request fails and no EAC ticket exists,
    `VrcSession::join` builds a JWT-shaped token itself (`crates/vrc-net/src/session.rs:457`).
    It is not a VRChat format and the server rejects it; documented here only so nobody
    mistakes it for one.
13. Event 1 CURRENT field widths and byte order are inferred (`crates/vrc-net/src/payload.rs:105`).
14. Event 6 CURRENT 26-byte header layout `TODO`.
15. Event 8 outgoing table: record widths, compressed/plain discriminator, compression `TODO`.
16. Event 18: entry-point hash function, key 255, key-4 FlatBuffers schema, and the wire form
    of > 1024 B splitting `TODO`.
17. Event 34 CURRENT value unit (cooldown ms vs events/s) `TODO` (`crates/vrc-net/src/ratelimit.rs:25`).
18. Event 4 payload type, event 51 fields 1–2, event 53 element 0, event 74 keys 7/8/9/11,
    event 40 CURRENT meaning: `TODO`.
19. Event 70 vs 74 for portals: which the CURRENT client uses for what is unsettled.
20. Op 231 `AppVersion` exact value and `ExpectedProtocol` meaning `TODO`.
21. Send channels and delivery modes per event family are not public `TODO`.
22. `docs/formats/README.md` index entry for this page not added (task limited to this file).
