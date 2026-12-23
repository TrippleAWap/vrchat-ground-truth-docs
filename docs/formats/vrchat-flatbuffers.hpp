// Format:  VRChat's two FlatBuffers schemas: the object state that follows the header of the
//          serializer events (7, 9, 10, 11, 13, 14, 15, 16, 17, 61), the arguments of an Udon
//          network event (18), and the world state exchanged at join (24, 25). Sits above
//          vrchat-movement.hpp (vrc_movement), which has the headers and the packed structs.
// Covers:  the iOS client 2026.4.1 (bundle version 2026.4.10100). Two containers with their own
//          schemas: FB8 (client namespace FlatBuffers8, prefix Fb8 here), a VRChat variant
//          with one-byte offsets, and FB32 (FlatBuffers32, prefix Fb32), standard
//          FlatBuffers. Types that are the same in both have the prefix Fb.
//          Out of scope: event codes (vrc_events), event 12 (vrc_movement; not a FlatBuffer).
// Order:   little-endian. No BE fields.
//          FB32 is the public FlatBuffers format
//          (https://flatbuffers.dev/internals/): u32 root offset; a table starts with an i32 that
//          is subtracted from its position to find the vtable; vtable = u16 vtable bytes, u16
//          table bytes, one u16 per slot; u32 offsets and vector lengths; strings are a
//          vector of UTF-8 bytes plus a 0 byte.
//          FB8 is the same with every one of those fields one byte wide: u8 root offset; table
//          starts with an i8 subtracted from its position; vtable = u8 vtable bytes, u8 table
//          bytes, one u8 per slot (slot n is at vtable + 2 + n); 1-byte offsets and
//          vector lengths. An offset is relative to the byte that holds it, so a buffer
//          stays small.
//          In both, a slot that is 0 or lies past the end of the vtable is absent and has its
//          default. Members of the tables below are listed by slot, not by position in the file.
//          Structs and scalars are aligned to their size inside the buffer (packed structs: 1).
// Sources: UnityFramework of the iOS client 2026.4.1 (sha256 4005f3950c7be108...; Mach-O arm64,
//          RVA = file offset): slot numbers, defaults and struct sizes were read from every
//          generated Add / Create / Start method of the two schemas (namespaces
//          FlatBuffers8 and FlatBuffers32 in VRC.Core.Networking), whose names are not
//          obfuscated; retail client captures (events 13 and 17); docs/protocol/vrchat-photon.md
//          §9.3 (event 18, third party).
// Notes:   Root of a serializer event: Fb8SerializedObjects or Fb32SerializedObjects, one entry per
//          networked component of the object. The sender does not write ObjectsType: the
//          receiver knows the type of each entry from its own component list. When the
//          serializer is sparse the root is the Sparse form, whose bitmap says which
//          components have an entry.
//          A union vector is two parallel vectors: one byte per tag, one offset per value.
//          Udon variables and event arguments use the union FbUdonValue. In events a scalar
//          is a one-field struct and an array or string is a table with the value in slot 0;
//          the variants below hold the value itself.
// TODO:    - Whether the DataType vector of FbUdon is sent for synced variables. It is absent from the
//            one captured event-18 argument buffer, which has no values.
//          - Which of UdonByte and UdonUByte is signed (both are read as raw bytes).
//          - Meaning of most fields beyond their name: only names, types, slots and defaults are
//            known. No capture of the video, animation, PhysBone or player-data tables.
// History: 2026-12-22 created; corrects the SerializedType values that were inferred in
//                     vrchat-movement.hpp
#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "vrchat-movement.hpp"  // lower layer: event headers and packed structs

namespace vrc_fb {

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------

// Tag of Fb8SerializedObjects.objects_type. There is no 2.
// client enum FlatBuffers8.SerializedType
enum class Fb8SerializedType : std::uint8_t {
    NONE               = 0,
    SyncPhysicsData    = 1,  // vrc_movement::VrcMoveSyncPhysicsData
    DestructiblePlayer = 3,  // Fb8DestructiblePlayer
    SyncVideoPlayer    = 4,  // Fb8SyncVideoPlayer
    SyncVideoStream    = 5,  // Fb8SyncVideoStream
    SyncAnim           = 6,  // Fb8SyncAnim
    DataStorage        = 7,  // FbDataStorage
    PoseRecorder       = 8,  // Fb8PoseRecorder
    Udon               = 9,  // FbUdon
    ObjectPool         = 10, // FbObjectPool
};

// Tag of Fb32SerializedObjects.objects_type. There is no 1..6.
// client enum FlatBuffers32.SerializedType
enum class Fb32SerializedType : std::uint8_t {
    NONE                   = 0,
    SyncPlayable           = 7,  // Fb32SyncPlayable
    DataStorage            = 8,  // FbDataStorage
    Udon                   = 9,  // FbUdon
    ObjectPool             = 10, // FbObjectPool
    PlayerStationStateData = 11, // Fb32PlayerStationStateData
    PhysBoneRecorder       = 12, // Fb32PhysBoneRecorder
    PlayerData             = 13, // Fb32PlayerData
};

// Tag of an Udon value. The SDK's VRCUdonSyncType has the same values 0..37 and adds 100..102,
// which are not members of the union.
// client enums FlatBuffers8.UdonValue, FlatBuffers32.UdonValue; VRC.SDK3.Network.VRCUdonSyncType
enum class FbUdonValueType : std::uint8_t {
    NONE            = 0,
    UdonShort       = 1,
    UdonUShort      = 2,
    UdonChar        = 3,
    UdonByte        = 4,
    UdonUByte       = 5,
    UdonLong        = 6,
    UdonULong       = 7,
    UdonDouble      = 8,
    UdonBool        = 9,
    UdonFloat       = 10,
    UdonInt         = 11,
    UdonUInt        = 12,
    Vector2         = 13,
    Vector3         = 14,
    Vector4         = 15,
    Quaternion      = 16,
    Color           = 17,
    Color32         = 18,
    UdonShortArray  = 19,
    UdonUShortArray = 20,
    UdonCharArray   = 21,
    UdonByteArray   = 22,
    UdonUByteArray  = 23,
    UdonLongArray   = 24,
    UdonULongArray  = 25,
    UdonDoubleArray = 26,
    UdonBoolArray   = 27,
    UdonFloatArray  = 28,
    UdonIntArray    = 29,
    UdonUIntArray   = 30,
    Vector2Array    = 31,
    Vector3Array    = 32,
    Vector4Array    = 33,
    QuaternionArray = 34,
    ColorArray      = 35,
    Color32Array    = 36,
    UdonString      = 37,
    UdonVRCUrl      = 100, // SDK value only
    UdonVRCUrlArray = 101, // SDK value only
    UdonStringArray = 102, // SDK value only
};

// Tag of an FbDataStorage entry.
// client enum FlatBuffers8.DataStorageEntry, FlatBuffers32.DataStorageEntry
enum class FbDataStorageType : std::uint8_t {
    NONE              = 0,
    DataStorageBool   = 1,
    DataStorageInt    = 2,
    DataStorageFloat  = 3,
    DataStorageString = 4,
    DataStorageBytes  = 5,
};

// Tag of an animator parameter in Fb8SyncAnim.
// client enum FlatBuffers8.AnimatorParameter
enum class Fb8AnimatorParameterType : std::uint8_t {
    NONE          = 0,
    AnimatorBool  = 1,
    AnimatorInt   = 2,
    AnimatorFloat = 3,
};

// Tag of Fb8PoseRecorder.pose.
// client enum FlatBuffers8.PosePositionData
enum class Fb8PosePositionType : std::uint8_t {
    NONE           = 0,
    PoseMuscleData = 1, // vrc_movement::VrcMovePoseMuscleData
};

// Tag of an Fb32PlayerDataPair value (Udon PlayerData, persistent per-player key/value data).
// client enum FlatBuffers32.PlayerDataType
enum class Fb32PlayerDataType : std::uint8_t {
    NONE          = 0,
    Vector2       = 1,
    Vector3       = 2,
    Vector4       = 3,
    Quaternion    = 4,
    Color         = 5,
    Color32       = 6,
    WrappedString = 7,
    WrappedShort  = 8,
    WrappedInt    = 9,
    WrappedFloat  = 10,
    WrappedBool   = 11,
    WrappedByte   = 12,
    WrappedBytes  = 13,
    WrappedUShort = 14,
    WrappedUByte  = 15,
    WrappedUInt   = 16,
    WrappedULong  = 17,
    WrappedDouble = 18,
    WrappedLong   = 19,
};

// ---------------------------------------------------------------------------
// Fixed-size structs, as stored inline in a buffer
// ---------------------------------------------------------------------------

#pragma pack(push, 1)

// client struct Vector2, both schemas
struct FbVector2 {                     // 0x08 bytes, aligned to 4
    float x;                           // 0x00
    float y;                           // 0x04
};
static_assert(sizeof(FbVector2) == 0x08);
static_assert(offsetof(FbVector2, y) == 0x04);

// client struct Vector3, both schemas
struct FbVector3 {                     // 0x0C bytes, aligned to 4
    float x;                           // 0x00
    float y;                           // 0x04
    float z;                           // 0x08
};
static_assert(sizeof(FbVector3) == 0x0C);
static_assert(offsetof(FbVector3, y) == 0x04);
static_assert(offsetof(FbVector3, z) == 0x08);

// client struct Vector4, both schemas
struct FbVector4 {                     // 0x10 bytes, aligned to 4
    float x;                           // 0x00
    float y;                           // 0x04
    float z;                           // 0x08
    float w;                           // 0x0C
};
static_assert(sizeof(FbVector4) == 0x10);
static_assert(offsetof(FbVector4, y) == 0x04);
static_assert(offsetof(FbVector4, z) == 0x08);
static_assert(offsetof(FbVector4, w) == 0x0C);

// client struct Quaternion, both schemas; not quantised
struct FbQuaternion {                  // 0x10 bytes, aligned to 4
    float x;                           // 0x00
    float y;                           // 0x04
    float z;                           // 0x08
    float w;                           // 0x0C
};
static_assert(sizeof(FbQuaternion) == 0x10);
static_assert(offsetof(FbQuaternion, y) == 0x04);
static_assert(offsetof(FbQuaternion, z) == 0x08);
static_assert(offsetof(FbQuaternion, w) == 0x0C);

// client struct Color, both schemas
struct FbColor {                       // 0x10 bytes, aligned to 4
    float r;                           // 0x00
    float g;                           // 0x04
    float b;                           // 0x08
    float a;                           // 0x0C
};
static_assert(sizeof(FbColor) == 0x10);
static_assert(offsetof(FbColor, g) == 0x04);
static_assert(offsetof(FbColor, b) == 0x08);
static_assert(offsetof(FbColor, a) == 0x0C);

// client struct Color32, both schemas
struct FbColor32 {                     // 0x04 bytes
    std::uint8_t r;                    // 0x00
    std::uint8_t g;                    // 0x01
    std::uint8_t b;                    // 0x02
    std::uint8_t a;                    // 0x03
};
static_assert(sizeof(FbColor32) == 0x04);
static_assert(offsetof(FbColor32, g) == 0x01);
static_assert(offsetof(FbColor32, b) == 0x02);
static_assert(offsetof(FbColor32, a) == 0x03);

// client struct FlatBuffers32.PhysBoneChain
struct Fb32PhysBoneChain {             // 0x18 bytes, aligned to 8
    std::uint64_t chain_id_a;          // 0x00 128-bit chain id, first half
    std::uint64_t chain_id_b;          // 0x08 second half
    std::uint16_t bone_offset;         // 0x10 [uncertain] index of the chain's first entry in Fb32PhysBoneRecorder.bones (from the name)
    std::uint8_t  bone_count;          // 0x12 [uncertain] its entries there (from the name)
    std::uint8_t  pad_13[5];           // 0x13 alignment
};
static_assert(sizeof(Fb32PhysBoneChain) == 0x18);
static_assert(offsetof(Fb32PhysBoneChain, chain_id_b)  == 0x08);
static_assert(offsetof(Fb32PhysBoneChain, bone_offset) == 0x10);
static_assert(offsetof(Fb32PhysBoneChain, bone_count)  == 0x12);
static_assert(offsetof(Fb32PhysBoneChain, pad_13)      == 0x13);

// client struct FlatBuffers32.PhysBoneGrab: a bone the player is holding
struct Fb32PhysBoneGrab {              // 0x20 bytes, aligned to 8
    std::uint64_t chain_id_a;          // 0x00 128-bit chain id, first half
    std::uint64_t chain_id_b;          // 0x08 second half
    std::uint8_t  bone;                // 0x10
    std::uint8_t  pad_11[3];           // 0x11 alignment
    FbVector3     offset;              // 0x14 TODO space (hand or bone)
};
static_assert(sizeof(Fb32PhysBoneGrab) == 0x20);
static_assert(offsetof(Fb32PhysBoneGrab, chain_id_b) == 0x08);
static_assert(offsetof(Fb32PhysBoneGrab, bone)       == 0x10);
static_assert(offsetof(Fb32PhysBoneGrab, pad_11)     == 0x11);
static_assert(offsetof(Fb32PhysBoneGrab, offset)     == 0x14);

// client struct FlatBuffers32.PhysBoneTransform
struct Fb32PhysBoneTransform {         // 0x08 bytes
    std::uint8_t                          bone_id;  // 0x00
    vrc_movement::VrcMoveHalfFloat        position; // 0x01 one f16, not a vector; [uncertain] distance along the bone
    vrc_movement::VrcMoveQuaternionTenBit rotation; // 0x03
};
static_assert(sizeof(Fb32PhysBoneTransform) == 0x08);
static_assert(offsetof(Fb32PhysBoneTransform, position) == 0x01);
static_assert(offsetof(Fb32PhysBoneTransform, rotation) == 0x03);

// client struct FlatBuffers32.Guid
struct Fb32Guid {                      // 0x10 bytes
    std::uint8_t bytes[16];            // 0x00 TODO byte order
};
static_assert(sizeof(Fb32Guid) == 0x10);

// client struct FlatBuffers32.SHA256
struct Fb32Sha256 {                    // 0x20 bytes
    std::uint8_t bytes[32];            // 0x00
};
static_assert(sizeof(Fb32Sha256) == 0x20);

#pragma pack(pop)

// ---------------------------------------------------------------------------
// Tables shared by both schemas (members by slot)
// ---------------------------------------------------------------------------

// One Udon variable or event argument. Tag = FbUdonValueType 0..37, in the same order.
// client union UdonValue, both schemas
struct FbUdonValue {
    std::variant<
        std::monostate,             // 0  NONE
        std::int16_t,               // 1  UdonShort
        std::uint16_t,              // 2  UdonUShort
        std::uint16_t,              // 3  UdonChar, a UTF-16 unit
        std::uint8_t,               // 4  UdonByte
        std::uint8_t,               // 5  UdonUByte
        std::int64_t,               // 6  UdonLong
        std::uint64_t,              // 7  UdonULong
        double,                     // 8  UdonDouble
        std::uint8_t,               // 9  UdonBool
        float,                      // 10 UdonFloat
        std::int32_t,               // 11 UdonInt
        std::uint32_t,              // 12 UdonUInt
        FbVector2,                  // 13 Vector2
        FbVector3,                  // 14 Vector3
        FbVector4,                  // 15 Vector4
        FbQuaternion,               // 16 Quaternion
        FbColor,                    // 17 Color
        FbColor32,                  // 18 Color32
        std::vector<std::int16_t>,  // 19 UdonShortArray
        std::vector<std::uint16_t>, // 20 UdonUShortArray
        std::vector<std::uint16_t>, // 21 UdonCharArray
        std::vector<std::uint8_t>,  // 22 UdonByteArray
        std::vector<std::uint8_t>,  // 23 UdonUByteArray
        std::vector<std::int64_t>,  // 24 UdonLongArray
        std::vector<std::uint64_t>, // 25 UdonULongArray
        std::vector<double>,        // 26 UdonDoubleArray
        std::vector<std::uint8_t>,  // 27 UdonBoolArray
        std::vector<float>,         // 28 UdonFloatArray
        std::vector<std::int32_t>,  // 29 UdonIntArray
        std::vector<std::uint32_t>, // 30 UdonUIntArray
        std::vector<FbVector2>,     // 31 Vector2Array
        std::vector<FbVector3>,     // 32 Vector3Array
        std::vector<FbVector4>,     // 33 Vector4Array
        std::vector<FbQuaternion>,  // 34 QuaternionArray
        std::vector<FbColor>,       // 35 ColorArray
        std::vector<FbColor32>,     // 36 Color32Array
        std::string                 // 37 UdonString
    > value; // tag = FbUdonValueType; 1..18 are inline structs, 19..37 tables with the value in slot 0
};

// The synced variables of an UdonBehaviour, or the arguments of a network event (event 18 key 4).
// client table Udon, both schemas
struct FbUdon {
    std::optional<std::vector<FbUdonValueType>> data_type; // slot 0, vector of u8 tags
    std::optional<std::vector<FbUdonValue>>     data;      // slot 1, vector of offsets, one per tag
};

// One DataStorage entry. Tag = FbDataStorageType.
// client union DataStorageEntry, both schemas
struct FbDataStorageValue {
    std::variant<std::monostate,           // 0 NONE
                 std::uint8_t,             // 1 DataStorageBool
                 std::int32_t,             // 2 DataStorageInt
                 float,                    // 3 DataStorageFloat
                 std::string,              // 4 DataStorageString
                 std::vector<std::uint8_t>> // 5 DataStorageBytes
        value; // tag = FbDataStorageType; 1..3 are inline structs, 4..5 tables with the value in slot 0
};

// State of an SDK2 / legacy VRC_DataStorage component.
// client table DataStorage, both schemas
struct FbDataStorage {
    std::optional<std::vector<FbDataStorageType>>  entries_type; // slot 0, vector of u8 tags
    std::optional<std::vector<FbDataStorageValue>> entries;      // slot 1, vector of offsets, one per tag
};

// State of a VRCObjectPool.
// client table ObjectPool, both schemas
struct FbObjectPool {
    std::optional<std::vector<std::uint8_t>> data; // slot 0, vector of u8; [uncertain] which pooled objects are active, as bits
};

// ---------------------------------------------------------------------------
// FB8 tables (members by slot)
// ---------------------------------------------------------------------------

// client table FlatBuffers8.DestructiblePlayer
struct Fb8DestructiblePlayer {
    std::optional<float> health; // slot 0, f32
};

// client table FlatBuffers8.PlayerDrone; not a member of Fb8SerializedType
struct Fb8PlayerDrone {
    std::optional<float> throttle; // slot 0, f32
};

// client table FlatBuffers8.SyncVideoPlayer
struct Fb8SyncVideoPlayer {
    std::uint8_t         is_playing;             // slot 0, bool, default 0
    std::optional<float> time;                   // slot 1, f32; seconds
    std::int16_t         playback_speed;         // slot 2, i16, default 0; TODO scale
    std::int16_t         current_playlist_index; // slot 3, i16, default 0
};

// client table FlatBuffers8.SyncVideoStream
struct Fb8SyncVideoStream {
    std::uint8_t         is_playing;             // slot 0, bool, default 0
    std::optional<float> time;                   // slot 1, f32; seconds
    std::int16_t         playback_rate;          // slot 2, i16, default 0; TODO scale
    std::int16_t         current_playlist_index; // slot 3, i16, default 0
    std::uint8_t         sync_type;              // slot 4, u8, default 0; TODO values
    std::int16_t         sync_minutes;           // slot 5, i16, default 0
};

// client table FlatBuffers8.AnimationState
struct Fb8AnimationState {
    std::optional<float>       weight; // slot 0, f32
    std::optional<float>       time;   // slot 1, f32
    std::optional<std::string> name;   // slot 2, string
};

// client table FlatBuffers8.AnimatorLayer
struct Fb8AnimatorLayer {
    std::int32_t         hash;   // slot 0, i32, default 0; [uncertain] Unity state name hash
    std::optional<float> weight; // slot 1, f32
    std::optional<float> time;   // slot 2, f32; [uncertain] normalised state time
};

// State of a synced Animation or Animator.
// client table FlatBuffers8.SyncAnim
struct Fb8SyncAnim {
    std::uint8_t                                  animation_is_playing; // slot 0, bool, default 0
    std::optional<std::vector<Fb8AnimationState>> animation_states;     // slot 1, vector of tables
    std::optional<std::vector<Fb8AnimatorLayer>>  animator_layers;      // slot 2, vector of tables
    std::optional<std::vector<Fb8AnimatorParameterType>> animator_parameters_type; // slot 3, vector of u8 tags
    std::optional<std::vector<std::variant<std::monostate, std::uint8_t, std::int32_t, float>>>
        animator_parameters; // slot 4, vector of offsets to one-field structs; tag = Fb8AnimatorParameterType: 0 none, 1 bool, 2 i32, 3 f32
};

// A player pose as a table. Event 12 sends the same fields without FlatBuffers
// (vrc_movement::VrcMovePose), so this form appears only inside Fb8SerializedObjects.
// client table FlatBuffers8.PoseRecorder
struct Fb8PoseRecorder {
    std::uint16_t       contents;        // slot 0, u16, default 0; vrc_movement::VrcMovePoseContents
    std::uint8_t        motion_flags;    // slot 1, u8, default 0; vrc_movement::VrcMovePoseMotionFlags
    std::uint8_t        extra_flags;     // slot 2, u8, default 0; vrc_movement::VrcMovePoseExtraFlags
    std::uint8_t        standing_height; // slot 3, u8, default 0
    std::uint8_t        ang_velocity;    // slot 4, u8, default 0; holds the i8 of VrcMovePose
    std::optional<vrc_movement::VrcMovePoseHandGestures> gestures; // slot 5, struct
    std::optional<vrc_movement::VrcMovePoseFingerData>   fingers;  // slot 6, struct
    Fb8PosePositionType pose_type;       // slot 7, u8, default 0
    std::optional<vrc_movement::VrcMovePoseMuscleData>   pose;     // slot 8, offset to a struct; tag = pose_type
    std::optional<vrc_movement::VrcMovePuppetData>       puppet;   // slot 9, struct
    std::optional<vrc_movement::VrcMoveVector3TenBit>    eye_look_target_position; // slot 10, struct
    std::uint8_t        eye_closed_amount; // slot 11, u8, default 0
    std::optional<vrc_movement::VrcMoveHalfFloat>        spine_length_factor;      // slot 12, struct
    std::optional<vrc_movement::VrcMoveVisemeData>       face_tracked_visemes;     // slot 13, struct
};

// One component of a networked object. Tag = Fb8SerializedType; the variant index is not the
// tag because the tag skips 2.
// client union FlatBuffers8.SerializedTypeUnion
struct Fb8SerializedObject {
    std::variant<std::monostate,                       // tag 0 NONE
                 vrc_movement::VrcMoveSyncPhysicsData, // tag 1, an inline struct; all others are tables
                 Fb8DestructiblePlayer,                // tag 3
                 Fb8SyncVideoPlayer,                   // tag 4
                 Fb8SyncVideoStream,                   // tag 5
                 Fb8SyncAnim,                          // tag 6
                 FbDataStorage,                        // tag 7
                 Fb8PoseRecorder,                      // tag 8
                 FbUdon,                               // tag 9
                 FbObjectPool>                         // tag 10
        value; // tag = Fb8SerializedType, which is not on the wire (see Notes)
};

// Root of events 7, 10, 14, 16, 17 and 61 when the serializer is not sparse.
// client table FlatBuffers8.SerializedObjects;
// rev UnityFramework+0xB56F77C encoder sig FF 43 02 D1 FC 6F 03 A9 FA 67 04 A9 F8 5F 05 A9 F6 57 06 A9 F4 4F 07 A9 FD 7B 08 A9 FD 03 02 91 F3 03 01 AA F4 03 00 AA ?? ?? ?? ?? A8 62 74 39
struct Fb8SerializedObjects {
    std::optional<std::vector<Fb8SerializedType>> objects_type; // slot 0, vector of u8 tags; never written by the client
    std::vector<Fb8SerializedObject>              objects;      // slot 1, vector of offsets, one per component
};

// Root of the same events when the serializer is sparse.
// client table FlatBuffers8.SparseSerializedObjects
struct Fb8SparseSerializedObjects {
    std::optional<Fb8SerializedObjects>      objects; // slot 0, table; only the components whose bit is set
    std::optional<std::vector<std::uint8_t>> bitmap;  // slot 1, vector of u8; component i is bit (i % 8) of byte i / 8, LSB first
};

// ---------------------------------------------------------------------------
// FB32 tables (members by slot)
// ---------------------------------------------------------------------------

// Avatar animator state of a player.
// client table FlatBuffers32.SyncPlayable
struct Fb32SyncPlayable {
    std::int32_t                                   stage_params_offset;  // slot 0, i32, default 0; TODO meaning
    std::optional<vrc_movement::VrcMovePuppetData> puppet;               // slot 1, struct
    std::uint16_t                                  avatar_discriminator; // slot 2, u16, default 0; [uncertain] tells updates for the previous avatar apart
};

// client table FlatBuffers32.PlayerStationStateData
struct Fb32PlayerStationStateData {
    std::optional<std::vector<std::uint32_t>> active_stations; // slot 0, vector of u32; TODO what identifies a station
};

// PhysBones that other players must see moved: grabbed and posed ones.
// client table FlatBuffers32.PhysBoneRecorder
struct Fb32PhysBoneRecorder {
    std::optional<std::vector<Fb32PhysBoneChain>>     chains; // slot 0, vector of structs
    std::optional<std::vector<Fb32PhysBoneTransform>> bones;  // slot 1, vector of structs
    std::optional<Fb32PhysBoneGrab>                   grab_l; // slot 2, struct; left hand
    std::optional<Fb32PhysBoneGrab>                   grab_r; // slot 3, struct; right hand
};

// One PlayerData key. Tag = Fb32PlayerDataType, in the same order.
// client table FlatBuffers32.PlayerDataPair
struct Fb32PlayerDataPair {
    std::optional<std::string> key;       // slot 0, string
    Fb32PlayerDataType         value_type; // slot 1, u8, default 0
    std::variant<std::monostate,            // 0  NONE
                 FbVector2,                 // 1  Vector2
                 FbVector3,                 // 2  Vector3
                 FbVector4,                 // 3  Vector4
                 FbQuaternion,              // 4  Quaternion
                 FbColor,                   // 5  Color
                 FbColor32,                 // 6  Color32
                 std::string,               // 7  WrappedString
                 std::int16_t,              // 8  WrappedShort
                 std::int32_t,              // 9  WrappedInt
                 float,                     // 10 WrappedFloat
                 std::uint8_t,              // 11 WrappedBool
                 std::uint8_t,              // 12 WrappedByte
                 std::vector<std::uint8_t>, // 13 WrappedBytes
                 std::uint16_t,             // 14 WrappedUShort
                 std::uint8_t,              // 15 WrappedUByte
                 std::uint32_t,             // 16 WrappedUInt
                 std::uint64_t,             // 17 WrappedULong
                 double,                    // 18 WrappedDouble
                 std::int64_t>              // 19 WrappedLong
        value; // slot 2, offset; tag = value_type. 7, 13, 17 and 19 are tables with the value in slot 0, the others inline structs
};

// client table FlatBuffers32.PlayerData
struct Fb32PlayerData {
    std::optional<std::vector<Fb32PlayerDataPair>> pairs; // slot 0, vector of tables
};

// One component of a networked object. Tag = Fb32SerializedType; the variant index is not the tag.
// client union FlatBuffers32.SerializedTypeUnion
struct Fb32SerializedObject {
    std::variant<std::monostate,             // tag 0 NONE
                 Fb32SyncPlayable,           // tag 7
                 FbDataStorage,              // tag 8
                 FbUdon,                     // tag 9
                 FbObjectPool,               // tag 10
                 Fb32PlayerStationStateData, // tag 11
                 Fb32PhysBoneRecorder,       // tag 12
                 Fb32PlayerData>             // tag 13
        value; // tag = Fb32SerializedType, which is not on the wire (see Notes)
};

// Root of events 9, 11, 13 and 15 (joined slices) when the serializer is not sparse.
// client table FlatBuffers32.SerializedObjects; retail client capture (event 13)
struct Fb32SerializedObjects {
    std::optional<std::vector<Fb32SerializedType>> objects_type; // slot 0, vector of u8 tags; absent in the capture
    std::vector<Fb32SerializedObject>              objects;      // slot 1, vector of offsets, one per component
};

// Root of the same events when the serializer is sparse.
// client table FlatBuffers32.SparseSerializedObjects
struct Fb32SparseSerializedObjects {
    std::optional<Fb32SerializedObjects>     objects; // slot 0, table; only the components whose bit is set
    std::optional<std::vector<std::uint8_t>> bitmap;  // slot 1, vector of u8; as in Fb8SparseSerializedObjects
};

// ---------------------------------------------------------------------------
// FB32 world state (members by slot)
// ---------------------------------------------------------------------------

// A stored slice of an object's last state.
// client table FlatBuffers32.ObjectBunch
struct Fb32ObjectBunch {
    std::int32_t time;                             // slot 0, i32, default 0; [uncertain] server time, as in the event header
    std::int32_t sender;                           // slot 1, i32, default 0; [uncertain] actor number
    std::uint8_t index;                            // slot 2, u8, default 0; [uncertain] bunch_index
    std::optional<std::vector<std::uint8_t>> data; // slot 3, vector of u8; [uncertain] the event body after its header
};

// Names and types of an Udon program's synced variables.
// client table FlatBuffers32.UdonInfo
struct Fb32UdonInfo {
    std::optional<std::vector<std::string>> names; // slot 0, vector of strings
    std::optional<std::vector<std::string>> types; // slot 1, vector of strings
};

// client table FlatBuffers32.ComponentInfo
struct Fb32ComponentInfo {
    std::int32_t                             type_id;          // slot 0, i32, default 0
    std::int32_t                             unique_hash;      // slot 1, i32, default 0
    std::optional<std::vector<std::int32_t>> hashes;           // slot 2, vector of i32
    std::int32_t                             game_object_hash; // slot 3, i32, default 0
    std::optional<Fb32UdonInfo>              udon_info;        // slot 4, table
};

// client table FlatBuffers32.ObjectMetadata
struct Fb32ObjectMetadata {
    std::uint8_t is_8_bit;                                        // slot 0, bool, default 0; [uncertain] payload is FB8, otherwise FB32
    std::uint8_t do_not_persist;                                  // slot 1, bool, default 0
    std::uint8_t code;                                            // slot 2, u8, default 0; [uncertain] event code the object is sent with
    std::optional<std::vector<Fb32ComponentInfo>> component_info; // slot 3, vector of tables
    std::optional<std::vector<Fb32ObjectBunch>>   payload;        // slot 4, vector of tables
    std::optional<std::string>                    initial_path;   // slot 5, string; [uncertain] scene path of the object
};

// client table FlatBuffers32.ObjectMetadataPair
struct Fb32ObjectMetadataPair {
    std::int32_t                      view_id;  // slot 0, i32, default 0
    std::optional<Fb32ObjectMetadata> metadata; // slot 1, table
};

// client table FlatBuffers32.NetworkCallingParameter
struct Fb32NetworkCallingParameter {
    std::uint8_t type; // slot 0, u8, default 0; [uncertain] FbUdonValueType
};

// A method that network events may call.
// client table FlatBuffers32.NetworkCallingEntrypoint
struct Fb32NetworkCallingEntrypoint {
    std::uint32_t name_hash; // slot 0, u32, default 0; vrc_events::VrcUdonRpc.entry_hash
    std::int32_t  ratelimit; // slot 1, i32, default 0; [uncertain] calls per second (NetworkCallable maxEventsPerSecond)
    std::optional<std::vector<Fb32NetworkCallingParameter>> parameters; // slot 2, vector of tables
};

// client table FlatBuffers32.NetworkCallingView
struct Fb32NetworkCallingView {
    std::int32_t view_id;         // slot 0, i32, default 0
    std::int32_t component_index; // slot 1, i32, default 0; vrc_events::VrcUdonRpc.component_index
    std::optional<std::vector<Fb32NetworkCallingEntrypoint>> entrypoints; // slot 2, vector of tables
};

// Root of the world state. The client sends it, gzipped and in chunks, as event 25; that event
// 24 (server to client) carries the same table is [uncertain]: inferred from the matching gzip form.
// client table FlatBuffers32.WorldMetadata;
// rev UnityFramework+0x28CBDE4 (raises event 23, then this table as event 25)
struct Fb32WorldMetadata {
    std::optional<Fb32Sha256> hash;                    // slot 0, struct
    std::optional<Fb32Guid>   player_persistence_guid; // slot 1, struct
    std::optional<std::vector<Fb32ObjectMetadataPair>> player_persistence_metadatas; // slot 2, vector of tables
    std::optional<std::vector<Fb32ObjectMetadataPair>> object_metadatas;             // slot 3, vector of tables
    std::int32_t maximum_view_ids;             // slot 4, i32, default 0
    std::int32_t minimum_view_id;              // slot 5, i32, default 0
    std::int32_t first_player_persistence_id;  // slot 6, i32, default 0
    std::int32_t max_player_persistence_id;    // slot 7, i32, default 0
    std::optional<std::vector<Fb32NetworkCallingView>> network_calling_views;        // slot 8, vector of tables
};

} // namespace vrc_fb

// Example: event 17 body (Fb8SerializedObjects), retail client capture: a VRCPickup with an
// UdonBehaviour. 31 bytes after the 8-byte VrcMoveObjectSyncHeader; the first 24 were recorded.
//   00  01                root offset: table at 0x01
//   01  e9                i8 -23: vtable at 0x01 + 23 = 0x18 (not recorded)
//   02  01                slot 1 objects: vector at 0x02 + 1 = 0x03
//   03  02                2 entries
//   04  18                entry 0 at 0x04 + 24 = 0x1C (not recorded); 3 bytes are left there, so
//                         [uncertain] a table without members, e.g. FbUdon with nothing synced
//   05  01                entry 1 at 0x05 + 1 = 0x06
//   06  01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f
//                         vrc_movement::VrcMoveSyncPhysicsData, position (5.165, 0.825, -1.972);
//                         checked at compile time in vrchat-movement.hpp
//
// Example: event 18 key 4 (FbUdon, 32-bit container), third-party capture in
// docs/protocol/vrchat-photon.md §9.3, 24 bytes, whole buffer.
//   00  0c 00 00 00       root offset: table at 0x0C
//   04  08 00 08 00       vtable: 8 bytes, table 8 bytes
//   08  00 00 04 00       slot 0 data_type absent, slot 1 data at table + 4
//   0C  08 00 00 00       table: vtable at 0x0C - 8 = 0x04
//   10  04 00 00 00       data: vector at 0x10 + 4 = 0x14
//   14  00 00 00 00       no values
//
// Example: event 13 slice (Fb32SerializedObjects), retail client capture: 88 bytes after the
// 10-byte VrcMoveBunchHeader, first 22 shown.
//   00  0c 00 00 00       root offset: table at 0x0C
//   04  08 00 08 00       vtable: 8 bytes, table 8 bytes
//   08  00 00 04 00       slot 0 objects_type absent, slot 1 objects at table + 4
//   0C  08 00 00 00       table: vtable at 0x0C - 8 = 0x04
//   10  04 00 00 00       objects: vector at 0x10 + 4 = 0x14
//   14  01 00 …           1 entry (the first two of the four length bytes)
