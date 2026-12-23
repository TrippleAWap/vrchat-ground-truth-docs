// Format:  VRChat high-rate sync payloads: the byte[] carried as Photon RaiseEvent
//          parameter 245 (Protocol18 type 0x43, varint length; photon_msg / photon_ser)
//          for player movement / IK (event 12), the two headers shared by every other
//          serializer event (7, 9, 10, 11, 13, 14, 15, 16, 17, 61), and the packed
//          structs and quantisers those payloads are built from.
// Covers:  the live client as captured (build not recorded) and the iOS client 2026.4.1
//          (bundle version 2026.4.10100), read from its IL2CPP code. The event 12 layout
//          comes from that code and fits the captured packets. HIST-2021 marks values from
//          2021-era sources.
//          Out of scope: the FlatBuffers tables that follow the headers of the other
//          serializer events (vrc_fb, vrchat-flatbuffers.hpp), event codes and every
//          non-movement payload (vrc_events, vrchat-events.hpp), the Photon envelope
//          (photon_msg, photon_ser), the transport (photon_transport), humanoid muscle and
//          bone order in avatar bundles (unityfs, unity-assetbundle.hpp).
// Order:   little-endian for every field here (unlike Photon's own big-endian framing and
//          the Photon custom types V/Q). No BE fields. Integers are two's complement; float
//          is IEEE 754 binary32; `std::uint16_t // f16` is IEEE 754 binary16 raw bits. No
//          alignment or padding between fields; no strings.
//          Bit-packed groups are filled LSB first: the first component is in the low bits
//          of the first byte.
//          Server time is Photon's i32 millisecond clock: it wraps and may be negative;
//          compare times with wrapping subtraction.
//          Positions are Unity world space: left-handed, Y up, metres.
// Sources: UnityFramework of the iOS client 2026.4.1 (sha256 4005f3950c7be108...; Mach-O arm64,
//          RVA = file offset); cited as `rev UnityFramework+0x...`. The client's names are
//          obfuscated except where one is quoted here;
//          retail client captures (44 outgoing event 12 payloads, event 13 and 17
//          payloads of the same session; not stored in this repo);
//          docs/protocol/vrchat-movement-avatars.md (names from a public client
//          IL2CPP dump, official docs); docs/protocol/photon-deep-events.md;
//          docs/protocol/vrchat-photon.md.
// Notes:   Layering: Photon RaiseEvent (op 253) / EventData (photon-messages.hpp); param 244 =
//          event code (u8, vrchat-events.hpp); param 245 = byte[] (P18 0x43, varint length,
//          photon-serialization.hpp).
//          Event 12 (VrcMovePayload) is not a FlatBuffer. The pose sits at the END of the
//          payload and is read backwards from the last byte: extra flags, contents mask,
//          then each block the mask names. The front holds the time, a flag byte and the
//          root transform. An optional face-tracking section fills the gap between them.
//          The 14 bytes that a 136-byte packet has and a 122-byte one lacks are the
//          sparse root transform.
//          Event 12 has no view id, actor number or sequence number: the sender is the Photon
//          sender (event parameter 254) and receivers order samples by server_time.
//          The other serializer events carry a FlatBuffer after a header: 8 bytes
//          (VrcMoveObjectSyncHeader) for the 8-bit container, 10 bytes (VrcMoveBunchHeader)
//          for the 32-bit one, which can be split over several events.
//          Event 13 body is not a Protocol18 array, as vrchat-photon.md §6.4 says: it is a
//          bunch header and a slice of a 32-bit FlatBuffer.
//          Tracker targets (head, hands, feet) are not sent: the sender solves IK locally and
//          sends a humanoid muscle pose.
//          Generic (non-humanoid) avatars, TrackingType 1, have no muscle pose; place them by
//          root transform only. Muscle order: unityfs::HumanMuscle (unity-assetbundle.hpp).
//          Rate: "IK" sync every 0.1 s (10 Hz) per the official docs, "Playable" every 0.1-1 s. A
//          capture measured event 13 at about 20 Hz [uncertain] (perhaps several remote players).
//          HIST: SDK2 VRC_SceneDescriptor.UpdateTimeInMS, Range(33, 150), default 33; gone from
//          the current descriptor.
//          Interest scaling: FlatBufferConfig DistanceClose, DistanceFar, DistanceFactor,
//          NotVisibleFactor, PlayerOrderFactor, PlayerOrderBucketSize, SlowUpdateFactorThreadhold
//          (sic), InterestRequestTimeLimit, ForcedInterestUpdateTimeLimit. A player with no entry in
//          the event 8 interest table is not serialized to you.
//          Playback: TweenableValue keeps _time, Delta and four samples A, B, C, D ([uncertain]
//          cubic interpolation over a delay buffer).
// TODO:    open questions:
//          - Which 49 of Unity's 95 muscles are sent, and in which order (the client's
//            Configuration.MuscleUsedIndices is filled at run time and was not read).
//          - VrcMoveFaceTracking header bytes 1 and 2, and the blendshape encoding.
//          - Where an avatar's custom expression parameters travel beyond the 8 puppet channels.
//          - View id multiplier: event 13 view ids 100003 / 100004 fit actor 1 * 100000 + slot.
//            The client splits view ids by 100000 (rev UnityFramework+0x16A49C8), which
//            agrees; only actor 1 has been captured.
//          - NetworkUpdateRates (UpdateRateMSMinimum / Normal / Desktop / Maximum / UdonManual) and
//            the interest-scaling values.
// History: 2026-12-22 event 12 decoded from the iOS 2026.4.1 client: VrcMovePayload now has the flag
//                     byte, root transform, face tracking and pose; flag and contents masks have
//                     values; SerializedType values corrected (moved to vrchat-flatbuffers.hpp with
//                     the PoseRecorder slots); events 9/11/13/15 use a 10-byte header
//                     (VrcMoveBunchHeader); removed the guesses VrcMoveSparseYawU16 (yaw is 10 bits),
//                     VrcMoveZeroToOneQuantized, VrcMoveCompressedQuaternion (it is 4 x 10 bits) and
//                     VrcMoveAvatarParameterValue
//          2026-12-21 moved the overview and open questions of vrchat-movement.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 added the rates / channels / serializer-constant notes from
//                     vrchat-movement-avatars.md §1.3, §1.8, §3.4; no layout changes
//          2026-12-21 converted from vrchat-movement.md to a plain C++ header; no layout changes
#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace vrc_movement {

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

// Values are the documented GestureLeft / GestureRight animator parameter values. On the
// wire the index is bits 2-0 of a VrcMovePoseHandGestures byte.
// docs/protocol/vrchat-movement-avatars.md:220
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

// Bit mask; client enum PlayerSerializationFlags. A receiver drops the packet when an
// undefined bit is set, when bit 2, 6 or 7 is set without bit 0, or when bit 6 or 7 is set
// without bit 2.
// rev UnityFramework+0xB614030 TryInspect sig FC 6F BA A9 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 F3 03 03 AA F6 03 02 AA F4 03 01 AA F5 03 00 AA ?? ?? ?? ?? E8 7A 4B 39
enum class VrcMoveSerializationFlags : std::uint8_t {
    HasSyncPhysics      = 0x01, // a root transform follows
    HasPoseRecorder     = 0x02, // the payload ends with a VrcMovePose
    UsesSparseRotation  = 0x04, // the root transform is the 14-byte sparse form
    SparseRotationData0 = 0x40, // bit 8 of the 10-bit yaw
    SparseRotationData1 = 0x80, // bit 9 of the 10-bit yaw
};

// Bit mask: which blocks a pose contains (PoseRecorder.Contents). Block sizes are the
// client's. A receiver rejects any other bit.
// rev UnityFramework+0xB615964 Decode sig FF 83 03 D1 E9 23 08 6D FA 67 09 A9 F8 5F 0A A9 F6 57 0B A9 F4 4F 0C A9 FD 7B 0D A9 FD 43 03 91 08 1C A0 4E F5 03 02 AA F3 03 01 AA F4 03 00 AA
enum class VrcMovePoseContents : std::uint16_t {
    Gestures        = 0x0080, // VrcMovePoseHandGestures, 2 bytes
    Muscles         = 0x0100, // VrcMovePoseMuscleData, 109 bytes
    Fingers         = 0x0200, // VrcMovePoseFingerData, 20 bytes
    Puppet          = 0x0400, // VrcMovePuppetData, 8 bytes
    EyeLookTarget   = 0x0800, // VrcMoveVector3TenBit, 4 bytes
    EyeClosedAmount = 0x1000, // 1 byte
    Visemes         = 0x2000, // VrcMoveVisemeData, 15 bytes
    FaceTracking    = 0x4000, // VrcMoveFaceTracking section before the pose; excludes 0x0800, 0x1000, 0x2000
};

// Bit mask; PoseRecorder.MotionFlags.
// rev UnityFramework+0xB615380 Encode sig E9 23 B9 6D FC 6F 01 A9 FA 67 02 A9 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F3 03 02 AA F4 03 01 AA F5 03 00 AA ?? ?? ?? ?? C8 9E 4B 39
enum class VrcMovePoseMotionFlags : std::uint8_t {
    IsImmobilized = 0x01, // movement locked
    IsLocomoting  = 0x02, // player is moving under locomotion
    IsSeated      = 0x04,
    InVehicle     = 0x08,
    IsGrounded    = 0x10, // feet on ground
    IsAFK         = 0x20,
    InStation     = 0x40, // in a VRC station
};

// Bit mask; PoseRecorder.ExtraFlags. Bits 5-0: TODO, not read by the pose code.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags)
enum class VrcMovePoseExtraFlags : std::uint8_t {
    IsMutingSelf      = 0x40, // sender's microphone muted
    IsOwnerIKDisabled = 0x80, // sender disabled IK
};

// Bit mask; flag byte of both root transforms.
// rev UnityFramework+0xB579004 (bit 0), +0xB57904C (bit 1), +0xB578BD4 (hand), +0xB578BB4 (counter)
enum class VrcMoveSyncPhysicsFlags : std::uint8_t {
    IsKinematic          = 0x01, // [uncertain] the code only shows a bool; name from the field order in a public dump
    UseGravity           = 0x02, // [uncertain] same reason
    HeldInHand           = 0x0C, // bits 3-2: 0 not held, 1 left, 2 right (SDK VRC_Pickup.PickupHand)
    DiscontinuityCounter = 0xF0, // bits 7-4, a 4-bit value; [uncertain] name from the same dump
};

// Avatar expression parameter type (SDK VRCExpressionParameters.ValueType). Not known to appear on
// the wire. VRChat budgets 256 bits of synced custom parameters per avatar.
// client enum VRCExpressionParameters.ValueType, iOS 2026.4.1; docs/protocol/vrchat-movement-avatars.md:252
enum class VrcMoveAvatarParameterType : std::uint8_t {
    Int   = 0, // 8 bits, unsigned 0..255
    Float = 1, // 8 bits, signed fixed point, step 1/127, exact at -1, 0, 1
    Bool  = 2, // [uncertain] 1 bit of the budget; no source in the repo states the width
};

// ---------------------------------------------------------------------------
// Quantiser constants
// ---------------------------------------------------------------------------

// The client quantises a 0..1 value v as q = trunc(v * factor), masked to the width, and
// decodes it as q / factor.
// rev UnityFramework+0xB60E6D8 BitPack sig F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F6 03 03 AA F4 03 02 AA F5 03 01 AA F3 03 00 AA ?? ?? ?? ?? E8 DA 4A 39
struct VrcMoveQuantiserFactors {
    std::uint8_t  eight_bit;  // for 8-bit components
    std::uint16_t ten_bit;    // for 10-bit components
    std::uint16_t twelve_bit; // for 12-bit components
};
inline constexpr VrcMoveQuantiserFactors kVrcMoveQuantiserFactors{255, 1023, 4095};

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

// IEEE 754 binary16; client type FloatHalf.
// docs/protocol/vrchat-movement-avatars.md §1.6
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

// Client type Vector3Half.
// rev UnityFramework+0xB615964 Decode (signature at VrcMovePoseContents)
struct VrcMoveVector3Half {            // 0x06 bytes
    std::uint16_t x;                   // 0x00 f16, see VrcMoveHalfFloat
    std::uint16_t y;                   // 0x02 f16
    std::uint16_t z;                   // 0x04 f16
};
static_assert(sizeof(VrcMoveVector3Half) == 0x06);
static_assert(offsetof(VrcMoveVector3Half, y) == 0x02);
static_assert(offsetof(VrcMoveVector3Half, z) == 0x04);

// Client type Vector3TenBit: a vector whose components are already 0..1.
// rev UnityFramework+0xB615964 Decode (signature at VrcMovePoseContents)
struct VrcMoveVector3TenBit {          // 0x04 bytes
    std::uint32_t packed;              // 0x00 bits 9-0 x, bits 19-10 y, bits 29-20 z; each q / 1023, no remap to -1..1.
                                       //   Bits 31-30 unused
};
static_assert(sizeof(VrcMoveVector3TenBit) == 0x04);

// Client type QuaternionTenBit: all four components, not smallest-three. The sender normalises
// first. Encode q = trunc((c + 1) * 0.5 * 1023), decode c = q / 1023 * 2 - 1.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags)
struct VrcMoveQuaternionTenBit {       // 0x05 bytes
    std::uint8_t packed[5];            // 0x00 40-bit LE integer: bits 9-0 x, bits 19-10 y, bits 29-20 z, bits 39-30 w
};
static_assert(sizeof(VrcMoveQuaternionTenBit) == 0x05);

// Client type SyncPhysicsData: a root transform with a full rotation.
// rev UnityFramework+0xB614030 TryInspect (signature at VrcMoveSerializationFlags); retail client capture (event 17)
struct VrcMoveSyncPhysicsData {        // 0x12 bytes
    std::uint8_t            flags;     // 0x00 VrcMoveSyncPhysicsFlags
    VrcMoveVector3F32       position;  // 0x01 unaligned; metres
    VrcMoveQuaternionTenBit rotation;  // 0x0D
};
static_assert(sizeof(VrcMoveSyncPhysicsData) == 0x12);
static_assert(offsetof(VrcMoveSyncPhysicsData, position) == 0x01);
static_assert(offsetof(VrcMoveSyncPhysicsData, rotation) == 0x0D);

// Client type SyncPhysicsDataSparseRotation: a root transform that only turns about +Y.
// The yaw is 10 bits: q = yaw_low | (serialization flags >> 6) << 8, turn = q / 1023,
// angle = turn * 2 * pi, quaternion (0, sin(angle/2), 0, cos(angle/2)).
// rev UnityFramework+0xB57A8E8 DecodeSparseRotation sig FC 6F BA A9 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 F5 03 03 AA F3 03 02 AA F6 03 01 AA F4 03 00 AA ?? ?? ?? ?? E8 42 75 39
struct VrcMoveSyncPhysicsDataSparse {  // 0x0E bytes
    std::uint8_t      flags;           // 0x00 VrcMoveSyncPhysicsFlags
    VrcMoveVector3F32 position;        // 0x01 unaligned; metres
    std::uint8_t      yaw_low;         // 0x0D bits 7-0 of the yaw; bits 9-8 are VrcMoveSerializationFlags bits 7-6
};
static_assert(sizeof(VrcMoveSyncPhysicsDataSparse) == 0x0E);
static_assert(offsetof(VrcMoveSyncPhysicsDataSparse, position) == 0x01);
static_assert(offsetof(VrcMoveSyncPhysicsDataSparse, yaw_low)  == 0x0D);

// Client type PoseMuscleData, in Unity HumanPose terms.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags); retail client capture (event 12)
struct VrcMovePoseMuscleData {         // 0x6D bytes
    VrcMoveQuaternionTenBit body_rotation; // 0x00
    VrcMoveVector3Half      hip_position;  // 0x05 [uncertain] HumanPose.bodyPosition, i.e. scaled by body height: y is 0.988 in both captures
    std::uint16_t           muscles[49];   // 0x0B f16 each; TODO which Unity muscle each entry is. Fingers are not here (VrcMovePoseFingerData)
};
static_assert(sizeof(VrcMovePoseMuscleData) == 0x6D);
static_assert(offsetof(VrcMovePoseMuscleData, hip_position) == 0x05);
static_assert(offsetof(VrcMovePoseMuscleData, muscles)      == 0x0B);

// Client type PoseHandGestures.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags)
struct VrcMovePoseHandGestures {       // 0x02 bytes
    std::uint8_t left;                 // 0x00 bits 2-0 VrcMoveHandGesture, bits 7-3 weight (q / 31)
    std::uint8_t right;                // 0x01 same
};
static_assert(sizeof(VrcMovePoseHandGestures) == 0x02);
static_assert(offsetof(VrcMovePoseHandGestures, right) == 0x01);

// Client type PoseFingerData: one entry per finger. TODO finger order.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags)
struct VrcMovePoseFingerData {         // 0x14 bytes
    std::uint8_t stretch[10];          // 0x00 q / 255
    std::uint8_t spread[10];           // 0x0A q / 255
};
static_assert(sizeof(VrcMovePoseFingerData) == 0x14);
static_assert(offsetof(VrcMovePoseFingerData, spread) == 0x0A);

// Client type FaceTrackedVisemeData: one weight per viseme.
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags)
struct VrcMoveVisemeData {             // 0x0F bytes
    std::uint8_t weights[15];          // 0x00 q / 255; [uncertain] order of the SDK's Viseme enum (sil, PP, FF, TH, DD, kk,
                                       //   CH, SS, nn, RR, aa, E, ih, oh, ou), which also has 15 entries
};
static_assert(sizeof(VrcMoveVisemeData) == 0x0F);

// Client type PuppetData: 8 avatar parameter channels. The byte alone does not say how to read
// it; the receiver takes the type, bit width and signedness of each channel from its own state.
//   float: n = 2^bits - 2, lo = signed ? -1 : 0; q = round((v - lo) / (1 - lo) * n), v = lo + (1 - lo) * q / n.
//          At 8 bits signed the step is 1/127 and 0 is stored as 127.
//   int:   clamped to the range; signed values are stored with 2^(bits - 1) added.
//   1 bit: 0 or 1.
// rev UnityFramework+0xB581490 encode sig FF C3 01 D1 EB 2B 01 6D E9 23 02 6D F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F3 03 02 AA F4 03 01 AA F5 03 00 AA 08 1C A0 4E
// rev UnityFramework+0xB58172C decode sig F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F5 03 03 AA F4 03 02 AA F6 03 01 AA F3 03 00 AA ?? ?? ?? ?? E8 62 70 39
struct VrcMovePuppetData {             // 0x08 bytes
    std::uint8_t channels[8];          // 0x00 NOT two's complement: the decoder subtracts an offset
};
static_assert(sizeof(VrcMovePuppetData) == 0x08);

// Header of every serializer event that carries an 8-bit FlatBuffer: 7, 10, 14, 16, 17, 61. The
// buffer follows in the same event and is never split.
// rev UnityFramework+0x16910A8 send sig FF 83 02 D1 E9 23 03 6D FC 6F 04 A9 FA 67 05 A9 F8 5F 06 A9 F6 57 07 A9 F4 4F 08 A9 FD 7B 09 A9 FD 43 02 91 FB 03 01 AA F3 03 00 AA; retail client capture (event 17)
struct VrcMoveObjectSyncHeader {       // 0x08 bytes
    std::int32_t view_id;              // 0x00 view / network id: owner's actor number plus
                                       //   an index; see VrcMovePlayerViewSlot
    std::int32_t server_time;          // 0x04 Photon server ms clock at send; wraps
};
static_assert(sizeof(VrcMoveObjectSyncHeader) == 0x08);
static_assert(offsetof(VrcMoveObjectSyncHeader, server_time) == 0x04);

// Header of every serializer event that carries a 32-bit FlatBuffer: 9, 11, 13, 15. The
// buffer is cut into bunch_count slices, one per event; join them in bunch_index order.
// rev UnityFramework+0x168F38C raise sig FF 43 02 D1 FA 67 04 A9 F8 5F 05 A9 F6 57 06 A9 F4 4F 07 A9 FD 7B 08 A9 FD 03 02 91 F7 03 04 AA F3 03 03 AA F4 03 02 AA F5 03 01 AA F6 03 00 AA; retail client capture (event 13)
struct VrcMoveBunchHeader {            // 0x0A bytes
    std::int32_t view_id;              // 0x00 as in VrcMoveObjectSyncHeader
    std::int32_t server_time;          // 0x04 Photon server ms clock at send
    std::uint8_t bunch_index;          // 0x08 0-based
    std::uint8_t bunch_count;          // 0x09 1..255
};
static_assert(sizeof(VrcMoveBunchHeader) == 0x0A);
static_assert(offsetof(VrcMoveBunchHeader, server_time) == 0x04);
static_assert(offsetof(VrcMoveBunchHeader, bunch_index) == 0x08);
static_assert(offsetof(VrcMoveBunchHeader, bunch_count) == 0x09);

#pragma pack(pop)

// ---------------------------------------------------------------------------
// Variable-size records
// ---------------------------------------------------------------------------

// Face-tracking section of event 12, between the root transform and the pose. Its length is
// blendshape_bytes + 3, at least 4.
// rev UnityFramework+0xB615964 Decode (signature at VrcMovePoseContents)
struct VrcMoveFaceTracking {
    std::uint8_t              blendshape_bytes; // 0x00 1..102
    std::uint8_t              unk_01;           // 0x01 TODO meaning
    std::uint8_t              unk_02;           // 0x02 TODO meaning
    std::vector<std::uint8_t> blendshapes;      // 0x03 blendshape_bytes bytes; TODO encoding. The client knows 102 face expressions
};

// The pose at the end of event 12. Members are in file order, but which blocks the front has
// depends on `contents` near the end, so parse from the last byte towards the front.
// Size: 6 bytes when `contents` is 0, otherwise 8 + the blocks it names.
// rev UnityFramework+0xB615964 Decode (signature at VrcMovePoseContents); retail client capture (event 12)
struct VrcMovePose {
    std::optional<VrcMovePuppetData>       puppet;              // only if contents & 0x0400
    std::optional<VrcMoveVisemeData>       visemes;             // only if contents & 0x2000
    std::optional<std::uint8_t>            eye_closed_amount;   // only if contents & 0x1000; [uncertain] q / 255
    std::optional<VrcMoveVector3TenBit>    eye_look_target;     // only if contents & 0x0800
    std::optional<VrcMovePoseFingerData>   fingers;             // only if contents & 0x0200
    std::optional<VrcMovePoseHandGestures> gestures;            // only if contents & 0x0080
    std::optional<VrcMovePoseMuscleData>   muscles;             // only if contents & 0x0100
    std::optional<VrcMoveHalfFloat>        spine_length_factor; // only if contents != 0; otherwise 1.0
    std::int8_t                            ang_velocity;        // yaw angular velocity = value * 8, clamped to +/-1024; TODO unit
    std::uint8_t                           standing_height;     // [uncertain] q / 255
    std::uint8_t                           motion_flags;        // VrcMovePoseMotionFlags
    std::uint16_t                          contents;            // VrcMovePoseContents
    std::uint8_t                           extra_flags;         // last byte of the payload; VrcMovePoseExtraFlags
};

// Events 7, 10, 14, 16, 17, 61: param 245 byte[] (photon_ser).
// rev UnityFramework+0x16910A8 send (signature at VrcMoveObjectSyncHeader); docs/protocol/photon-deep-events.md:66
struct VrcMoveObjectSyncPayload {      // variable size; parse in member order
    VrcMoveObjectSyncHeader   header;  // 0x00
    std::vector<std::uint8_t> body;    // 0x08 until end of payload; an 8-bit FlatBuffer, vrc_fb::Fb8SerializedObjects or
                                       // vrc_fb::Fb8SparseSerializedObjects (vrchat-flatbuffers.hpp)
};

// Events 9, 11, 13, 15: param 245 byte[] (photon_ser). Event 13 belongs to the player object.
// rev UnityFramework+0x168F38C raise (signature at VrcMoveBunchHeader); retail client capture (event 13: 70, 90, 98 bytes)
struct VrcMoveBunchPayload {           // variable size; parse in member order
    VrcMoveBunchHeader        header;  // 0x00
    std::vector<std::uint8_t> slice;   // 0x0A until end of payload; the joined slices are one 32-bit FlatBuffer,
                                       // vrc_fb::Fb32SerializedObjects or vrc_fb::Fb32SparseSerializedObjects
};

// Event 12, live client. Everything after server_time is at most 384 bytes. Sent on Photon
// channel 50 + actor % 50.
// rev UnityFramework+0xB614030 TryInspect (signature at VrcMoveSerializationFlags); retail client captures (44 outgoing payloads, 122 or 136 bytes)
struct VrcMovePayload {                // variable size
    std::int32_t server_time;          // 0x00 Photon server ms clock; equals the event 17 and event 13 time raised in the same send
    std::uint8_t flags;                // 0x04 VrcMoveSerializationFlags; 0x47 in every 136-byte capture, 0x02 in every 122-byte one
    std::optional<std::variant<VrcMoveSyncPhysicsData, VrcMoveSyncPhysicsDataSparse>> root; // 0x05 only if flags & 0x01; tag = flags & 0x04: 0 full, 1 sparse
    std::optional<VrcMoveFaceTracking> face_tracking; // only if the pose has contents & 0x4000; ends where the pose starts
    std::optional<VrcMovePose>         pose;          // only if flags & 0x02; ends at the last byte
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

namespace sync_physics_data_example { // retail client capture: event 17 param 245 byte[39], bytes 14..31 (a pickup)
constexpr std::array<std::uint8_t, 0x12> bytes{0x01, 0xae, 0x47, 0xa5, 0x40, 0x33, 0x33, 0x53, 0x3f,
                                               0x7f, 0x6a, 0xfc, 0xbf, 0x64, 0x6b, 0x22, 0x1c, 0x8f};
constexpr auto v = std::bit_cast<VrcMoveSyncPhysicsData>(bytes);
static_assert(v.flags == 0x01);
static_assert(v.position.x == 5.165f);
static_assert(v.position.y == 0.825f);
static_assert(v.position.z == -1.972f);
constexpr std::uint64_t q = std::uint64_t{v.rotation.packed[0]} | std::uint64_t{v.rotation.packed[1]} << 8 |
                            std::uint64_t{v.rotation.packed[2]} << 16 | std::uint64_t{v.rotation.packed[3]} << 24 |
                            std::uint64_t{v.rotation.packed[4]} << 32;
static_assert((q & 0x3FF) == 868);         // x =  0.697
static_assert(((q >> 10) & 0x3FF) == 154); // y = -0.699
static_assert(((q >> 20) & 0x3FF) == 450); // z = -0.120
static_assert(((q >> 30) & 0x3FF) == 572); // w =  0.118; the four squares sum to 1.00
} // namespace sync_physics_data_example

namespace sync_physics_sparse_example { // retail client capture: event 12 param 245 byte[136], bytes 5..18
constexpr std::array<std::uint8_t, 0x0E> bytes{0x03, 0x4e, 0x62, 0xb0, 0x40, 0x06, 0x81,
                                               0x95, 0x3e, 0x4c, 0x37, 0xd9, 0x3f, 0x8d};
constexpr auto v = std::bit_cast<VrcMoveSyncPhysicsDataSparse>(bytes);
static_assert(v.flags == 0x03);
static_assert(v.position.x == 5.512f);
static_assert(v.position.y == 0.292f);
static_assert(v.position.z == 1.697f);
static_assert(v.yaw_low == 0x8D);          // with flag byte 0x47: 0x18D = 397, 139.7 degrees
} // namespace sync_physics_sparse_example

namespace bunch_header_example { // retail client capture: event 13 param 245 byte[98], bytes 0..9
constexpr std::array<std::uint8_t, 0x0A> bytes{0xa4, 0x86, 0x01, 0x00, 0xd6, 0x06, 0x1d, 0x75, 0x00, 0x01};
constexpr auto v = std::bit_cast<VrcMoveBunchHeader>(bytes);
static_assert(v.view_id == 100004);
static_assert(v.server_time == 1964836566);
static_assert(v.bunch_index == 0);
static_assert(v.bunch_count == 1);
} // namespace bunch_header_example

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
//   04  47                flags         HasSyncPhysics | HasPoseRecorder | UsesSparseRotation | SparseRotationData0
//   05  03 4e … 3f 8d     root          sparse: (5.512, 0.292, 1.697), yaw 0x18D = 397 / 1023 turn = 139.7 degrees
//   13  ff fd f7 df ff    pose.muscles.body_rotation   511, 511, 511, 1023: identity
//   18  6b 91 e7 3b a6 25 pose.muscles.hip_position    (-0.0007, 0.9878, 0.0221)
//   1E  70 1c … 26 ac     pose.muscles.muscles         49 x f16, all within -0.66..0.91
//   80  00 3c             pose.spine_length_factor     1.0
//   82  00                pose.ang_velocity            0
//   83  ff                pose.standing_height         255
//   84  01                pose.motion_flags            IsImmobilized
//   85  00 01             pose.contents                0x0100 Muscles
//   87  40                pose.extra_flags             IsMutingSelf
//
// Example: event 12, 122-byte form, a later packet in the same capture (t = 114514 ms),
// first 16 bytes. 122 = 4 + 1 + (109 + 8): no root transform.
//   000: c9 db 1c 75 02 ff fd f7 df ff 40 8f e8 3b e0 25
//   00  c9 db 1c 75       server_time   1964825545 ms (22484 ms after the 136-byte packet;
//                                       the capture clock advanced 18492 ms)
//   04  02                flags         HasPoseRecorder
//   05  ff fd f7 df ff    pose.muscles.body_rotation   identity
//   0A  40 8f e8 3b e0 25 pose.muscles.hip_position    (-0.0004, 0.9883, 0.0229)
//
// Example: event 13 (VrcMoveBunchPayload), retail client capture, outgoing,
// 98 bytes, first 32 shown:
//   000: a4 86 01 00 d6 06 1d 75 00 01 0c 00 00 00 08 00
//   016: 08 00 00 00 04 00 08 00 00 00 04 00 00 00 01 00
//   00  a4 86 01 00       header.view_id      100004
//   04  d6 06 1d 75       header.server_time  1964836566 ms
//   08  00 01             header              bunch_index 0, bunch_count 1
//   0A  0c 00 00 00 …     slice               a 32-bit FlatBuffer, decoded in vrchat-flatbuffers.hpp
//
// Example: event 17 (VrcMoveObjectSyncPayload), retail client capture, same send as the
// 136-byte event 12 above; param 245 = byte[39]; also quoted in
// docs/protocol/photon-deep-events.md:171. Checked at compile time above.
//   00  49 00 00 00       header.view_id      73
//   04  f5 83 1c 75       header.server_time  1964803061
//   08  01 e9 01 02 18 01 01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f …
//                         body                an 8-bit FlatBuffer, decoded in vrchat-flatbuffers.hpp
