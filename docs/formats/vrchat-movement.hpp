// Format:  VRChat high-rate sync payloads: the byte[] carried as Photon RaiseEvent
//          parameter 245 (Protocol18 type 0x43, varint length; photon_msg / photon_ser)
//          for player movement / IK (event 12), avatar parameters (event 13) and the
//          object-sync family sharing the view id + server time header (events 7, 14,
//          16, 17). Also the quantiser primitives these payloads are built from and the
//          pose-field and flag enums known from the client's type names.
// Covers:  the live (retail) client as captured; build not recorded. Values from
//          2021-era sources are marked HIST-2021 (the repo's tag for a historical
//          source). The event 12 and 13 bodies after their headers are NOT decoded:
//          bit widths, field order and quantiser constants of the pose are not public
//          (docs/protocol/vrchat-movement-avatars.md §1.6, §5); TODO.
//          Out of scope: event codes and every non-movement payload (voice 1, RPC 6,
//          Udon 10/11/18, event 74 object poses, 202 instantiate; vrc_events,
//          vrchat-events.hpp), the Photon envelope (photon_msg, photon_ser), the
//          transport (photon_transport), humanoid muscle and bone order in avatar
//          bundles (unityfs, unity-assetbundle.hpp).
// Order:   little-endian for every field here (VRChat-defined byte[] payloads; unlike
//          Photon's own big-endian framing and the Photon custom types V/Q). No BE
//          fields. Integers are two's complement; float is IEEE 754 binary32;
//          `std::uint16_t // f16` is IEEE 754 binary16 raw bits. No alignment or
//          padding between fields; no strings.
//          Server time is Photon's i32 millisecond clock: it wraps and may be negative;
//          compare times with wrapping subtraction.
//          Positions are Unity world space: left-handed, Y up, metres.
// Sources: retail client captures (44 outgoing event 12 payloads, event 13 and 17
//          payloads of the same session; not stored in this repo);
//          docs/protocol/vrchat-movement-avatars.md (names from a public client
//          IL2CPP dump, official docs); docs/protocol/photon-deep-events.md;
//          docs/protocol/vrchat-photon.md.
// Notes:   Layering: Photon RaiseEvent (op 253) / EventData (photon-messages.hpp); param 244 =
//          event code (u8, vrchat-events.hpp); param 245 = byte[] (P18 0x43, varint length,
//          photon-serialization.hpp). Events 7 / 14 / 16 / 17: VrcMoveObjectSyncPayload =
//          VrcMoveObjectSyncHeader, then body (raw, TODO). Event 13: VrcMoveAvatarParameterPayload
//          = VrcMoveObjectSyncHeader shape, then body (raw, TODO). Event 12 (live): VrcMovePayload
//          = i32 server_time, then opaque pose bytes.
//          Quantiser primitives: VrcMoveHalfFloat, VrcMoveSparseYawU16, VrcMoveZeroToOneQuantized,
//          VrcMoveCompressedQuaternion (TODO), VrcMoveVector3F32, VrcMoveEulerAnglesF32. Pose
//          content (names from the client's FlatBuffers8 schema, wire layout TODO):
//          VrcMoveSyncPhysicsData (root transform), VrcMovePoseRecorderField (humanoid pose table
//          slots).
//          Event 12 has no view id, actor number or sequence number: the sender is the Photon
//          sender (event parameter 254) and receivers order samples by server_time. Two event 12
//          sizes were captured, 136 and 122 bytes; the longer form carries 14 extra bytes right
//          after server_time. The i32 LE at offset 0 is supported by the capture: it equals the
//          event 17 and event 13 server_time raised in the same send.
//          Event 13 body is not a Protocol18 array: vrchat-photon.md §6.4 says "8-byte header +
//          P18 array", but the captured bodies start 00 01 0C 00 00 00 08 00 ..., which looks like
//          a FlatBuffers buffer, consistent with event 13 being PlayerSerialization32 /
//          FlatBuffers32 (vrchat-movement-avatars.md §1.1). The 8-byte header is view_id +
//          server_time, the VrcMoveObjectSyncHeader shape.
//          Common header: photon-deep-events.md:66 says events 7, 10, 11, 14, 16, 17 share the
//          header; here 7/14/16/17 use VrcMoveObjectSyncHeader, 10 has the same-shape
//          VrcUdonSceneSync, and the event 11 header is [uncertain] (vrchat-events.hpp).
//          Examples: the captured bytes come from a retail client capture session that is not
//          stored in this repo; only the event 17 bytes are also quoted in
//          photon-deep-events.md:171.
//          Sequence numbers: none exist in these payloads; ordering is by server_time and Photon's
//          own reliable/unreliable sequence (photon-transport.hpp).
// TODO:    open questions:
//          - Event 12 body layout: offset 4 onward is undecoded. The retail captures (44 outgoing
//            event 12 payloads, 122 or 136 bytes) are the material to decode it; the
//            (5.512, 0.292, 1.697) reading at offset 6 is a lead, not a fact. Stand at a spawn of
//            known coordinates to confirm.
//          - Event 12 header width: the i32 LE at offset 0 is a working assumption. [uncertain]
//          - View id multiplier: event 13 view ids 100003 / 100004 fit actor 1 * 100000 + slot; a
//            multiplier of 10000 would need actor 10. One session only. [uncertain]
//          - Quantiser constants: VrcMoveZeroToOneQuantized factors and remap, the compressed
//            quaternion form (4 x 10 bits or smallest-three), which fields use half floats, the
//            sparse-yaw width in the real client, AngVelocity and puppet byte scales.
//          - Pose enums: PoseRecorder.Contents, VrcMovePoseMotionFlags and VrcMovePoseExtraFlags
//            bit values; MuscleUsedIndices; VrcMoveHandGesture wire packing with weight;
//            FlatBuffers slot and union tag numbers (inferred from declaration order).
//          - Avatar parameter wire form: type codes, Bool width and packing, how parameters are
//            ordered in event 13, signed/unsigned float byte.
//          - Movement's Photon channel numbers (docs/protocol/vrchat-movement-avatars.md §1.8).
// History: 2026-12-21 moved the overview and open questions of vrchat-movement.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 added the rates / channels / serializer-constant notes from
//                     vrchat-movement-avatars.md §1.3, §1.8, §3.4; no layout changes
//          2026-12-21 converted from vrchat-movement.md to a plain C++ header; no layout changes
#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <variant>
#include <vector>

namespace vrc_movement {

// Rates, channels and serializer constants (no byte layout; names from the dwgx IL2CPP dump
// Networking.cs / Tween.cs, docs/protocol/vrchat-movement-avatars.md §1.3, §1.8, §3.4):
// - IFlatBufferNetworkSerializer has HeaderLength8, HeaderLength32, EventCode, IsSparse,
//   MaxContentLength8/32; values TODO. [uncertain] VoxTrace's "8-byte header" on event 13 is HeaderLength32.
// - Player serialization rotates over a range of Photon channels (ReliableSerializationDataChannelStart..End,
//   ChannelCount, round-robin sNextPlayerSerializationChannel); numbers TODO.
// - Rate: "IK" sync every 0.1 s (10 Hz) per the official docs, "Playable" every 0.1-1 s. A capture measured
//   event 13 at about 20 Hz [uncertain] (perhaps several remote players). NetworkUpdateRates has
//   UpdateRateMSMinimum / Normal / Desktop / Maximum / UdonManual, values TODO. HIST: SDK2
//   VRC_SceneDescriptor.UpdateTimeInMS, Range(33, 150), default 33; gone from the current descriptor.
// - Interest scaling: FlatBufferConfig DistanceClose, DistanceFar, DistanceFactor, NotVisibleFactor,
//   PlayerOrderFactor, PlayerOrderBucketSize, SlowUpdateFactorThreadhold (sic), InterestRequestTimeLimit,
//   ForcedInterestUpdateTimeLimit. A player with no entry in the event 8 interest table is not serialized to you.
// - Playback: TweenableValue keeps _time, Delta and four samples A, B, C, D ([uncertain] cubic interpolation
//   over a delay buffer).
// - Generic (non-humanoid) avatars, TrackingType 1 "Generic rig ... tracking is ignored", have no muscle pose;
//   place them by root transform only. A mapped humanoid always has Hips, Spine, Chest, Neck, Head, both
//   Shoulders, hands and feet (rig requirements). Muscle order: unityfs::HumanMuscle (unity-assetbundle.hpp).

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------

// HIST-2021 (docs/protocol/vrchat-movement-avatars.md §1.8); event 13 capture view ids.
// Added to actor * multiplier to form an i32 view id: view_id = actor * 100000 + slot.
// [uncertain] multiplier 100000: one capture session (event 13 view ids 100003 / 100004
// = actor 1); 10000 would need actor 10. Event 12 carries no view id at all.
enum class VrcMovePlayerViewSlot : std::int32_t {
    VRCPlayer          = 1, // HIST-2021. Main player view
    USpeak             = 2, // HIST-2021. Voice view
    PlayableController = 3, // HIST-2021. [uncertain] avatar animator / parameters view;
                            // the 98-byte event 13 capture carries view id 100003
    BigData            = 4, // HIST-2021. [uncertain] large state view; event 13 captures
                            // carry view id 100004
};

// docs/protocol/vrchat-movement-avatars.md:176 (names and order from the client's IL2CPP dump)
// [uncertain] FlatBuffers vtable slot index of table PoseRecorder (FlatBuffers8 schema).
// All values [uncertain]: slot numbers follow declaration order, which FlatBuffers uses
// for vtable slots; nobody has confirmed them against bytes.
// Tracker targets (head, hands, feet) are NOT fields: the sender solves IK locally and
// sends a humanoid muscle pose. Which of Unity's 95 muscles are sent
// (MuscleUsedIndices) is TODO.
enum class VrcMovePoseRecorderField : std::uint16_t {
    Contents              = 0,  // bit mask of which parts are present (_poseContents);
                                // bit assignment TODO
    MotionFlags           = 1,  // VrcMovePoseMotionFlags
    ExtraFlags            = 2,  // VrcMovePoseExtraFlags
    StandingHeight        = 3,  // scalar standing height; width TODO
    AngVelocity           = 4,  // yaw angular velocity, one byte via
                                // ConvertAngularVelocityFloatToByte; scale TODO
    Gestures              = 5,  // PoseHandGestures { HandGestureLeft; HandGestureRight },
                                // values VrcMoveHandGesture packed with weight (packing TODO)
    Fingers               = 6,  // PoseFingerData { FingerStretch[]; FingerSpread[] }
    PoseType              = 7,  // union tag for Pose
    Pose                  = 8,  // union PosePositionData; only member seen
                                // PoseMuscleData { BodyRotation; HipPosition; Muscles[] }
    Puppet                = 9,  // PuppetData { Channels[] } (avatar parameter channels,
                                // ConvertPuppetFloatToByte)
    EyeLookTargetPosition = 10, // eye target, relative position 0..1
    EyeClosedAmount       = 11, // scalar
    SpineLengthFactor     = 12, // scalar
    FaceTrackedVisemes    = 13, // FaceTrackedVisemeData { FaceTrackedVisemeValues[] }
};

// docs/protocol/vrchat-movement-avatars.md:268
// [uncertain] FlatBuffers union tag of SerializedObjects.ObjectsType (generic bunch
// container, events 7 / 9 family; not the direct event 12 path). NOT Unity's
// SerializedType (unityfs, unity-assetbundle.hpp).
// All values [uncertain]: inferred from member order (1..9); not read from a binary.
enum class VrcMoveSerializedType : std::uint8_t {
    NONE               = 0, // FlatBuffers union convention
    SyncPhysicsData    = 1, // VrcMoveSyncPhysicsData
    DestructiblePlayer = 2,
    SyncVideoPlayer    = 3,
    SyncVideoStream    = 4,
    SyncAnim           = 5,
    DataStorage        = 6,
    PoseRecorder       = 7, // table whose slots are VrcMovePoseRecorderField
    Udon               = 8,
    ObjectPool         = 9,
};

// docs/protocol/vrchat-movement-avatars.md:220
// Integer index. Values are the documented GestureLeft/GestureRight animator parameter
// values; [uncertain] that the wire uses the same indices (DecodeGestureIndexFromNetwork
// exists). Wire width and packing with gesture weight TODO; std::uint8_t is a
// placeholder.
enum class VrcMoveHandGesture : std::uint8_t {
    Neutral     = 0,
    Fist        = 1,
    HandOpen    = 2,
    FingerPoint = 3,
    Victory     = 4,
    RockNRoll   = 5,
    HandGun     = 6,
    ThumbsUp    = 7,
};

// Bit mask; docs/protocol/vrchat-movement-avatars.md:179
// TODO: flags in PoseRecorder.MotionFlags. Bit values and width not public
// (std::uint32_t is a placeholder), so the members are listed as comments, not defined.
enum class VrcMovePoseMotionFlags : std::uint32_t {
    // IsLocomoting  = TODO, // player is moving under locomotion
    // IsGrounded    = TODO, // feet on ground
    // IsSeated      = TODO, // seated
    // InVehicle     = TODO, // in a vehicle
    // InStation     = TODO, // in a VRC station
    // IsImmobilized = TODO, // movement locked
};

// Bit mask; docs/protocol/vrchat-movement-avatars.md:180
// TODO: flags in PoseRecorder.ExtraFlags (miscFlags). Bit values and width not public
// (std::uint32_t is a placeholder), so the members are listed as comments.
enum class VrcMovePoseExtraFlags : std::uint32_t {
    // IsAFK             = TODO, // player is AFK
    // IsOwnerIKDisabled = TODO, // sender disabled IK
    // IsMutingSelf      = TODO, // sender's microphone muted
};

// docs/protocol/vrchat-movement-avatars.md:252
// [uncertain] avatar expression parameter type. The numeric type code on the wire is
// TODO (std::uint8_t is a placeholder), so the members are comments. The bit costs are
// VRChat's documented sync budget (256 bits of custom parameters per avatar); that
// event 13 carries them in this form is [uncertain]: inferred, not observed.
enum class VrcMoveAvatarParameterType : std::uint8_t {
    // Int   = TODO, // [uncertain] 8 bits, unsigned 0..255. See VrcMoveAvatarParameterValue
    // Float = TODO, // [uncertain] 8 bits, signed fixed point, step 1/127, exact at -1, 0, 1
    // Bool  = TODO, // TODO width (no source in the repo states it)
};

// ---------------------------------------------------------------------------
// Fixed-size structs
// ---------------------------------------------------------------------------

#pragma pack(push, 1)

// docs/protocol/vrchat-movement-avatars.md §1.9 (event 74 position vectors, 3 x f32 LE)
struct VrcMoveVector3F32 {             // 0x0C bytes
    float x;                           // 0x00 metres, Unity world space
    float y;                           // 0x04 up
    float z;                           // 0x08 forward
};
static_assert(sizeof(VrcMoveVector3F32) == 0x0C);
static_assert(offsetof(VrcMoveVector3F32, y) == 0x04);
static_assert(offsetof(VrcMoveVector3F32, z) == 0x08);

// docs/protocol/vrchat-movement-avatars.md §1.9 (event 74 rotation vectors)
// Euler angles in degrees, applied Z, then X, then Y (Unity order).
// To quaternion: q = Ry(y) * Rx(x) * Rz(z), each R_axis(d) = (sin(d/2) on that axis,
// w = cos(d/2)), then normalised.
struct VrcMoveEulerAnglesF32 {         // 0x0C bytes
    float x;                           // 0x00 pitch, degrees
    float y;                           // 0x04 yaw, degrees, clockwise seen from above, 0 = +Z
    float z;                           // 0x08 roll, degrees
};
static_assert(sizeof(VrcMoveEulerAnglesF32) == 0x0C);
static_assert(offsetof(VrcMoveEulerAnglesF32, y) == 0x04);
static_assert(offsetof(VrcMoveEulerAnglesF32, z) == 0x08);

// IEEE 754 binary16; docs/protocol/vrchat-movement-avatars.md §1.6
// The client's Vector3Half, QuaternionHalf and FloatHalf wrappers use this form; which
// pose fields do is TODO.
struct VrcMoveHalfFloat {              // 0x02 bytes
    std::uint16_t raw;                 // 0x00 f16: bit 15 sign s (1 = negative),
                                       //   bits 14-10 exponent e = (raw >> 10) & 0x1F,
                                       //   bits 9-0 fraction f = raw & 0x3FF
                                       // e = 0:          (-1)^s * f * 2^-24 (subnormal)
                                       // e = 31, f = 0:  +/-infinity
                                       // e = 31, f != 0: not a number
                                       // otherwise:      (-1)^s * (1 + f/1024) * 2^(e-15)
};
static_assert(sizeof(VrcMoveHalfFloat) == 0x02);

// docs/protocol/vrchat-movement-avatars.md §1.4 (client type
// SyncPhysicsDataSparseRotation.RotationAroundY: yaw normalised by 2*pi, constants
// TwoPi / InvTwoPi)
// [uncertain] the client's sparse-rotation width is 8 or 16 bits; the 16-bit form is shown.
struct VrcMoveSparseYawU16 {           // 0x02 bytes
    std::uint16_t yaw;                 // 0x00 fraction of a full turn about +Y.
                                       //   decode: deg = v * 360 / 65536
                                       //   encode: v = round(((deg / 360) mod 1) * 65536) & 0xFFFF
                                       //   quaternion (0, sin(deg/2), 0, cos(deg/2))
};
static_assert(sizeof(VrcMoveSparseYawU16) == 0x02);

// retail client capture (event 17, same send as the event 12 example below);
// docs/protocol/photon-deep-events.md:66, :171
// Header of events 7, 14, 16, 17 (VrcMoveObjectSyncPayload); the event 13 capture has
// the same shape (VrcMoveAvatarParameterPayload). vrchat-events.hpp includes this header
// and uses this type for those events.
struct VrcMoveObjectSyncHeader {       // 0x08 bytes
    std::int32_t view_id;              // 0x00 view / network id: owner's actor number plus
                                       //   an index; see VrcMovePlayerViewSlot
    std::int32_t server_time;          // 0x04 Photon server ms clock at send; wraps
};
static_assert(sizeof(VrcMoveObjectSyncHeader) == 0x08);
static_assert(offsetof(VrcMoveObjectSyncHeader, server_time) == 0x04);

// docs/protocol/vrchat-movement-avatars.md:252
// [uncertain] documented sync cost; wire placement unobserved. 1 byte per Int or Float
// parameter; Bool TODO. The members are alternatives, selected by
// VrcMoveAvatarParameterType.
union VrcMoveAvatarParameterValue {    // 0x01 bytes
    std::uint8_t int_value;            // 0x00 Int: value 0..255 as is
    std::int8_t  float_value;          // 0x00 Float: value = q / 127, q = round(value * 127)
                                       //   for value in -1..1. Signedness of the byte and
                                       //   handling of -128 TODO
    std::uint8_t bool_value;           // 0x00 bit 0 Bool: [uncertain] assumed one bit of a
                                       //   packed field; width and packing order TODO
};
static_assert(sizeof(VrcMoveAvatarParameterValue) == 0x01);
static_assert(offsetof(VrcMoveAvatarParameterValue, float_value) == 0x00);
static_assert(offsetof(VrcMoveAvatarParameterValue, bool_value)  == 0x00);

#pragma pack(pop)

// ---------------------------------------------------------------------------
// Variable-size records
// ---------------------------------------------------------------------------

// docs/protocol/vrchat-movement-avatars.md:234 (method names only)
// [uncertain] one 0..1 component, 8, 10 or 12 bits wide. The three widths are
// alternatives, not consecutive fields. Also present in the client: Vector3TenBit,
// Vector3Bytes, QuaternionTenBit. TODO: factors, the signed-to-0..1 remap
// ([uncertain] presumed v * 0.5 + 0.5), bit packing order, which fields use which width.
struct VrcMoveZeroToOneQuantized {     // 8, 10 or 12 bits; bit packing TODO
    std::variant<std::uint8_t, std::uint16_t, std::uint16_t> value;
        // tag = width the using field is quantised with (TODO where that is stated):
        //   0 eight_bit:  8 bits, FloatToEightBit, [uncertain] q = round(v * 255), v = q / 255
        //   1 ten_bit:    10 bits held in a u16, FloatToTenBit, [uncertain] factor 1023
        //   2 twelve_bit: 12 bits held in a u16, FloatToTwelveBit, [uncertain] factor 4095
};

// docs/protocol/vrchat-movement-avatars.md:248
// TODO size and form. Root/body rotation is "compressed, not 4 x f32".
struct VrcMoveCompressedQuaternion {   // size TODO
    std::vector<std::uint8_t> components; // TODO length and form: whether QuaternionTenBit
                                          // is 4 x 10 bits or smallest-three (2-bit index
                                          // of the dropped component plus three scaled
                                          // components) is not known
};

// docs/protocol/vrchat-movement-avatars.md:142
// [uncertain] FlatBuffers8 names only (SyncPhysicsData { Flags; Position; Rotation });
// wire order and sizes TODO.
struct VrcMoveSyncPhysicsData {        // wire layout TODO
    std::uint8_t                Flags;    // TODO width and bits; includes IsKinematic,
                                          // UseGravity, HeldInHand, DiscontinuityCounter
    VrcMoveVector3F32           Position; // [uncertain] 12 bytes: three full f32 inferred from
                                          // the accessor name getPosFloatAtOffset
    std::variant<VrcMoveCompressedQuaternion, VrcMoveSparseYawU16> Rotation;
        // tag = full vs sparse variant (selector TODO): 0 Rotation (compressed, TODO);
        // 1 RotationAroundY of SyncPhysicsDataSparseRotation (VrcMoveSparseYawU16 analogue)
};

// docs/protocol/photon-deep-events.md:66; docs/protocol/vrchat-photon.md §6.4
// Events 7, 14, 16, 17: param 245 byte[] (photon_ser).
struct VrcMoveObjectSyncPayload {      // variable size; parse in member order
    VrcMoveObjectSyncHeader   header;  // 0x00
    std::vector<std::uint8_t> body;    // 0x08 until end of payload (payload length - 8);
                                       // animator/pose state then position/rotation;
                                       // layout TODO
};

// Event 12, live client; retail client captures (44 outgoing payloads, 122 or 136 bytes);
// docs/protocol/vrchat-movement-avatars.md §1.2
// There is no view id, actor number or sequence number: the sender is the Photon sender
// (event parameter 254), and ordering is by server_time.
struct VrcMovePayload {                // variable size; parse in member order
    std::int32_t              server_time; // 0x00 Photon server ms clock.
                                           // [uncertain] width: i32 is a working assumption
                                           // (vrchat-movement-avatars.md §1.2); supported by
                                           // capture: equals the event 17 and event 13
                                           // server_time raised in the same send
    std::vector<std::uint8_t> body;        // 0x04 until end of payload (payload length - 4).
        // TODO layout: opaque. Public notes say it starts with a "has tracking" flag, then
        // root position, compressed rotation and the pose; widths TODO.
        // Capture observations (not a layout): first body byte 0x47 in all 136-byte
        // packets, 0x02 in all 122-byte ones, [uncertain] presumed flags. The 14 bytes at
        // payload offset 4..17 are what the 136-byte form has and the 122-byte form lacks.
};

// Event 13; retail client capture (one session; 70, 90, 98 bytes)
// Header [uncertain]: one capture session.
struct VrcMoveAvatarParameterPayload { // variable size; parse in member order
    std::int32_t              view_id;     // 0x00 [uncertain] captured as 100004 and 100003
                                           // (VrcMovePlayerViewSlot 4 and 3 of actor 1,
                                           // multiplier 100000)
    std::int32_t              server_time; // 0x04 [uncertain] same clock as event 12; equals
                                           // the event 12 time in the same send
    std::vector<std::uint8_t> body;        // 0x08 until end of payload (payload length - 8).
        // TODO layout. Starts 00 01 0C 00 00 00 08 00 08 00 ... in every capture:
        // [uncertain] looks like a FlatBuffers buffer (root offset, vtable), consistent with
        // event 13 being PlayerSerialization32 / FlatBuffers32 (vrchat-movement-avatars.md §1.1).
        // NOT a Protocol18 array as docs/protocol/vrchat-photon.md §6.4 says ("8-byte header
        // + P18 array"): every captured body starts with the FlatBuffers-like bytes above.
};

// ---------------------------------------------------------------------------
// Compile-time example checks (little-endian host)
// ---------------------------------------------------------------------------

namespace object_sync_header_example { // retail client capture: event 17 param 245 byte[39], bytes 0..7
constexpr std::array<std::uint8_t, 0x08> bytes{0x49, 0x00, 0x00, 0x00, 0xf5, 0x83, 0x1c, 0x75};
constexpr auto v = std::bit_cast<VrcMoveObjectSyncHeader>(bytes);
static_assert(v.view_id == 73);
static_assert(v.server_time == 1964803061); // 0x751c83f5; same as the event 12 below
} // namespace object_sync_header_example

} // namespace vrc_movement

// Example: event 12 (VrcMovePayload), retail client capture: an outgoing op 253 at
// capture time t = 96022 ms, parameters F4 03 0C (244 = 12) and F5 43 88 01
// (245 = byte[136]). 136 bytes:
//   000: f5 83 1c 75 47 03 4e 62 b0 40 06 81 95 3e 4c 37
//   016: d9 3f 8d ff fd f7 df ff 6b 91 e7 3b a6 25 70 1c
//   032: 00 80 00 00 3c 19 da 0b 9d 99 00 00 00 00 00 00
//   048: c9 2c f1 99 d1 27 a9 ab be 1d 0e a4 34 38 36 16
//   064: bd b1 3b 3b b5 2f 2b a9 73 2c da 20 34 38 31 24
//   080: 52 30 3b 3b 96 1f 79 aa 3a ab 37 aa 85 b0 e4 30
//   096: 38 b9 83 32 cb ad 0e 3b 19 35 4a a9 a4 a5 2b af
//   112: aa 35 2c b9 d6 30 60 ab b4 3a 6b 33 1c 30 26 ac
//   128: 00 3c 00 ff 01 00 01 40
//   00  f5 83 1c 75       server_time   1964803061 ms; identical to the event 17 header in the same send
//   04  47                body[0]       0x47 in all 136-byte packets, 0x02 in all 122-byte ones;
//                                       [uncertain] presumed flags
//   05  03 4e … 01 40     body[1..]     undecoded, TODO
// Observation only, not a layout: bytes 6..17 read as three f32 give (5.512, 0.292,
// 1.697), and the next two 136-byte packets repeat 5.512 and 1.697 with a different
// middle value. The 14 bytes at 4..17 (47 03 + 12 bytes) are what the 136-byte form has
// and the 122-byte form lacks; after them both continue with ff fd f7 df ff. Both end
// with 00 3c (binary16 1.0) followed by 00 ff ?? 00 01 40.
//
// Example: event 12, 122-byte form, a later packet in the same capture (t = 114514 ms),
// first 16 bytes:
//   000: c9 db 1c 75 02 ff fd f7 df ff 40 8f e8 3b e0 25
//   00  c9 db 1c 75       server_time   1964825545 ms (22484 ms after the 136-byte packet;
//                                       the capture clock advanced 18492 ms)
//   04  02                body[0]       see above
//
// Example: event 13 (VrcMoveAvatarParameterPayload), retail client capture, outgoing,
// 98 bytes, first 32 shown:
//   000: a4 86 01 00 d6 06 1d 75 00 01 0c 00 00 00 08 00
//   016: 08 00 00 00 04 00 08 00 00 00 04 00 00 00 01 00
//   00  a4 86 01 00       view_id       100004
//   04  d6 06 1d 75       server_time   1964836566 ms
//   08  00 01 0c 00 …     body          TODO ([uncertain] FlatBuffers-like)
//
// Example: event 17 (VrcMoveObjectSyncPayload), retail client capture, same send as the
// 136-byte event 12 above; param 245 = byte[39]; also quoted in
// docs/protocol/photon-deep-events.md:171. Checked at compile time above.
//   00  49 00 00 00       header.view_id      73
//   04  f5 83 1c 75       header.server_time  1964803061
//   08  01 e9 01 02 18 01 01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f …
//                         body                TODO
