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
//          Face tracking: 102 expression weights are packed into 90 bytes. The client ships a basis file
//          (VrcFaceBasisHeader, VrcFaceBasis), the same for everyone, that lists how to unpack them:
//            1. read the packet's bytes as one bit string, lowest bit of each byte first;
//            2. for each descriptor read `bits` bits; they give one or two expressions directly;
//            3. for each coefficient k read coef_bits[k] bits; c[k] = lo[k] + q / (2^bits - 1) * (hi[k] - lo[k]);
//            4. every other expression e = mean[e] + sum over direct i of (direct[i] - mean[expr(i)]) * coupling[i][e]
//               + sum over k of c[k] * basis[k][e], clamped to 0..1.
//          A packet may be cut short: every direct value and c[k] that is not complete in it is 0 (not
//          lo[k]). When no coefficient is left, the expressions that are not direct are 0.
//          The event 34 key 19 setting turns the feature on (vrc_events::VrcRateLimitTable).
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
//          - Finger order in VrcMovePoseFingerData.
//          - VrcFaceBasisHeader form 1 (an older layout the parser still accepts); only form 2 has been read
//            from a file.
//          - Where an avatar's custom expression parameters travel beyond the 8 puppet channels.
//          - View id multiplier: event 13 view ids 100003 / 100004 fit actor 1 * 100000 + slot.
//            The client splits view ids by 100000 (rev UnityFramework+0x16A49C8), which
//            agrees; only actor 1 has been captured.
//          - NetworkUpdateRates (UpdateRateMSMinimum / Normal / Desktop / Maximum / UdonManual) and
//            the interest-scaling values.
// History: 2026-12-23 face tracking decoded from the iOS 2026.4.1 client and its basis file: expression enum,
//                     transient code and age (were unk_01, unk_02), bitstream and basis layout; the 49 muscles
//                     named; undefined contents bits are 0x807F
//          2026-12-22 event 12 decoded from the iOS 2026.4.1 client: VrcMovePayload now has the flag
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
// client's. A receiver rejects any other bit (mask 0x807F).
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

// Client enum, 102 values (its Max is 102). The index in every table of VrcFaceBasis.
// rev UnityFramework: IL2CPP metadata, enum field names; UnityFramework+0xB62EF14 reconstruct sig EB 2B B9 6D E9 23 01 6D FA 67 02 A9 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9
enum class VrcFaceExpression : std::uint8_t {
    EyeLookOutRight       = 0,
    EyeLookInRight        = 1,
    EyeLookUpRight        = 2,
    EyeLookDownRight      = 3,
    EyeLookOutLeft        = 4,
    EyeLookInLeft         = 5,
    EyeLookUpLeft         = 6,
    EyeLookDownLeft       = 7,
    EyeClosedRight        = 8,
    EyeClosedLeft         = 9,
    EyeDilationRight      = 10,
    EyeDilationLeft       = 11,
    EyeConstrictRight     = 12,
    EyeConstrictLeft      = 13,
    EyeSquintRight        = 14,
    EyeSquintLeft         = 15,
    EyeWideRight          = 16,
    EyeWideLeft           = 17,
    BrowPinchRight        = 18,
    BrowPinchLeft         = 19,
    BrowLowererRight      = 20,
    BrowLowererLeft       = 21,
    BrowInnerUpRight      = 22,
    BrowInnerUpLeft       = 23,
    BrowOuterUpRight      = 24,
    BrowOuterUpLeft       = 25,
    NasalDilationRight    = 26,
    NasalDilationLeft     = 27,
    NasalConstrictRight   = 28,
    NasalConstrictLeft    = 29,
    CheekSquintRight      = 30,
    CheekSquintLeft       = 31,
    CheekPuffRight        = 32,
    CheekPuffLeft         = 33,
    CheekSuckRight        = 34,
    CheekSuckLeft         = 35,
    JawOpen               = 36,
    JawRight              = 37,
    JawLeft               = 38,
    JawForward            = 39,
    JawBackward           = 40,
    JawClench             = 41,
    JawMandibleRaise      = 42,
    MouthClosed           = 43,
    LipSuckUpperRight     = 44,
    LipSuckUpperLeft      = 45,
    LipSuckLowerRight     = 46,
    LipSuckLowerLeft      = 47,
    LipSuckCornerRight    = 48,
    LipSuckCornerLeft     = 49,
    LipFunnelUpperRight   = 50,
    LipFunnelUpperLeft    = 51,
    LipFunnelLowerRight   = 52,
    LipFunnelLowerLeft    = 53,
    LipPuckerUpperRight   = 54,
    LipPuckerUpperLeft    = 55,
    LipPuckerLowerRight   = 56,
    LipPuckerLowerLeft    = 57,
    MouthUpperUpRight     = 58,
    MouthUpperUpLeft      = 59,
    MouthUpperDeepenRight = 60,
    MouthUpperDeepenLeft  = 61,
    NoseSneerRight        = 62,
    NoseSneerLeft         = 63,
    MouthLowerDownRight   = 64,
    MouthLowerDownLeft    = 65,
    MouthUpperRight       = 66,
    MouthUpperLeft        = 67,
    MouthLowerRight       = 68,
    MouthLowerLeft        = 69,
    MouthCornerPullRight  = 70,
    MouthCornerPullLeft   = 71,
    MouthCornerSlantRight = 72,
    MouthCornerSlantLeft  = 73,
    MouthFrownRight       = 74,
    MouthFrownLeft        = 75,
    MouthStretchRight     = 76,
    MouthStretchLeft      = 77,
    MouthDimpleRight      = 78,
    MouthDimpleLeft       = 79,
    MouthRaiserUpper      = 80,
    MouthRaiserLower      = 81,
    MouthPressRight       = 82,
    MouthPressLeft        = 83,
    MouthTightenerRight   = 84,
    MouthTightenerLeft    = 85,
    TongueOut             = 86,
    TongueUp              = 87,
    TongueDown            = 88,
    TongueRight           = 89,
    TongueLeft            = 90,
    TongueRoll            = 91,
    TongueBendDown        = 92,
    TongueCurlUp          = 93,
    TongueSquish          = 94,
    TongueFlat            = 95,
    TongueTwistRight      = 96,
    TongueTwistLeft       = 97,
    SoftPalateClose       = 98,
    ThroatSwallow         = 99,
    NeckFlexRight         = 100,
    NeckFlexLeft          = 101,
};

// Client enum: a short facial movement that is sent as an event because the packet rate is too low to sample
// it. A receiver replays it from VrcFaceTransientShape. It drives VrcFaceExpression 8 and 9 (blinks and
// winks; LeftWink only 9, RightWink only 8), 18-21 (BrowFurrow) or 22-25 (brow raises).
// rev UnityFramework+0xB63556C sig 08 18 00 51 29 58 00 51 3F 11 00 71 E9 27 9F 1A 3F 20 00 71
enum class VrcFaceTransientKind : std::uint8_t {
    None            = 0,
    Blink           = 1,
    DoubleBlink     = 2, // two Blink beats, see kFaceTransientPairs
    LeftWink        = 3,
    RightWink       = 4,
    BrowFurrow      = 5,
    BrowRaise       = 6,
    DoubleBrowRaise = 7, // two BrowRaise beats
};

// Which expressions a VrcFaceChannelDescriptor sets from its value q, with max = 2^bits - 1. A receiver
// rejects other values.
// rev UnityFramework+0xB62D7BC sig E9 23 BB 6D F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9
enum class VrcFaceChannelKind : std::uint8_t {
    Single          = 0, // a = q / max; center is 0 and expression_b is 0xFF
    Pair            = 1, // a = max(0, (q - center) / (max - center)), b = max(0, (center - q) / center)
    PairSwapped     = 2, // as Pair with a and b exchanged
    PairSwappedLids = 3, // same formula as PairSwapped; name ours: the basis uses it for EyeClosed / EyeWide. TODO how the client treats it differently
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
// rev UnityFramework+0xB613924 Configuration..cctor (muscle list) sig FF 83 01 D1 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 ?? ?? ?? ??
// rev UnityFramework+0xB615380 Encode (signature at VrcMovePoseMotionFlags); retail client capture (event 12)
struct VrcMovePoseMuscleData {         // 0x6D bytes
    VrcMoveQuaternionTenBit body_rotation; // 0x00
    VrcMoveVector3Half      hip_position;  // 0x05 [uncertain] HumanPose.bodyPosition, i.e. scaled by body height: y is 0.988 in both captures
    std::uint16_t           muscles[49];   // 0x0B f16 each; unityfs::HumanMuscle 0-14 then 21-54, ascending. Not sent: eyes and jaw (15-20), fingers (55-94, see VrcMovePoseFingerData)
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

// One directly sent value of the face basis: one expression, or two that exclude each other (left / right).
// rev UnityFramework+0xB62D7BC sig E9 23 BB 6D F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9; client resource FaceTracking/Prototype
struct VrcFaceChannelDescriptor {      // 0x05 bytes
    VrcFaceChannelKind kind;           // 0x00
    VrcFaceExpression  expression_a;   // 0x01
    std::uint8_t       expression_b;   // 0x02 VrcFaceExpression; 0xFF when kind is Single
    std::uint8_t       bits;           // 0x03 1..8, width in the packet
    std::uint8_t       center;         // 0x04 q at which both expressions are 0; 0 when kind is Single
};
static_assert(sizeof(VrcFaceChannelDescriptor) == 0x05);
static_assert(offsetof(VrcFaceChannelDescriptor, expression_a) == 0x01);
static_assert(offsetof(VrcFaceChannelDescriptor, expression_b) == 0x02);
static_assert(offsetof(VrcFaceChannelDescriptor, bits)         == 0x03);
static_assert(offsetof(VrcFaceChannelDescriptor, center)       == 0x04);

// Start of the face basis file, a Unity TextAsset at Resources path FaceTracking/Prototype (17827 bytes). A
// gzip stream follows until the end of the file; unpacked it is a VrcFaceBasis. The client knows one basis,
// picked by the player property faceTrackingVersion = 1 (1-based) and matched by sha256.
// rev UnityFramework+0xB62FF0C file parser sig FF C3 03 D1 EB 2B 07 6D E9 23 08 6D FC 6F 09 A9
// rev UnityFramework+0xB632280 lookup by faceTrackingVersion sig F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 02 AA F4 03 01 AA F5 03 00 AA
struct VrcFaceBasisHeader {            // 0x2C bytes
    std::uint8_t  unk_00;              // 0x00 1; TODO meaning
    std::uint8_t  form;                // 0x01 payload layout: 2 = VrcFaceBasis; 1 = an older one, also accepted (TODO layout)
    std::uint8_t  encoded_bytes;       // 0x02 size of a full VrcMoveFaceTracking::data, 90
    std::uint8_t  num_direct;          // 0x03 expressions set by the descriptors, 21
    std::uint16_t version;             // 0x04 [uncertain] 1, the same number as faceTrackingVersion
    std::uint16_t num_expressions;     // 0x06 102
    std::uint32_t payload_size;        // 0x08 unpacked size, 21479
    std::uint8_t  sha256[32];          // 0x0C SHA-256 of bytes 0x00..0x0B followed by the unpacked payload (recomputed: matches)
};
static_assert(sizeof(VrcFaceBasisHeader) == 0x2C);
static_assert(offsetof(VrcFaceBasisHeader, form)            == 0x01);
static_assert(offsetof(VrcFaceBasisHeader, encoded_bytes)   == 0x02);
static_assert(offsetof(VrcFaceBasisHeader, num_direct)      == 0x03);
static_assert(offsetof(VrcFaceBasisHeader, version)         == 0x04);
static_assert(offsetof(VrcFaceBasisHeader, num_expressions) == 0x06);
static_assert(offsetof(VrcFaceBasisHeader, payload_size)    == 0x08);
static_assert(offsetof(VrcFaceBasisHeader, sha256)          == 0x0C);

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

// Shape of one transient. With t seconds since its start and x = t / duration:
// weight = smoothstep(x / rise) * smoothstep((1 - x) / fall); value = lerp(current value, amplitude, weight).
// rev UnityFramework+0xB636BE0 evaluate sig ED 33 BA 6D EB 2B 01 6D E9 23 02 6D F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9
struct VrcFaceTransientShape {
    VrcFaceTransientKind kind;
    std::uint8_t         variant;   // 0..7, from VrcMoveFaceTracking::transient
    float                duration;  // seconds
    float                amplitude; // expression weight at the peak
    float                rise;      // fraction of the duration
    float                fall;      // fraction of the duration
};

// rev UnityFramework+0xB638940 .cctor sig FF 43 03 D1 FA 67 08 A9 F8 5F 09 A9 F6 57 0A A9 F4 4F 0B A9 FD 7B 0C A9
inline constexpr std::array<VrcFaceTransientShape, 40> kFaceTransientShapes{{
    {VrcFaceTransientKind::Blink,      0, 0.14f, 1.00f, 0.25f, 0.50f},
    {VrcFaceTransientKind::Blink,      1, 0.20f, 1.00f, 0.25f, 0.50f},
    {VrcFaceTransientKind::Blink,      2, 0.16f, 0.70f, 0.30f, 0.45f},
    {VrcFaceTransientKind::Blink,      3, 0.24f, 1.00f, 0.20f, 0.40f},
    {VrcFaceTransientKind::Blink,      4, 0.28f, 1.00f, 0.20f, 0.40f},
    {VrcFaceTransientKind::Blink,      5, 0.24f, 0.70f, 0.30f, 0.45f},
    {VrcFaceTransientKind::Blink,      6, 0.28f, 0.70f, 0.30f, 0.45f},
    {VrcFaceTransientKind::Blink,      7, 0.10f, 1.00f, 0.25f, 0.50f},
    {VrcFaceTransientKind::LeftWink,   0, 0.18f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::LeftWink,   1, 0.26f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::LeftWink,   2, 0.20f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::LeftWink,   3, 0.30f, 1.00f, 0.20f, 0.40f},
    {VrcFaceTransientKind::LeftWink,   4, 0.10f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::LeftWink,   5, 0.14f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::LeftWink,   6, 0.28f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::LeftWink,   7, 0.14f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::RightWink,  0, 0.18f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::RightWink,  1, 0.26f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::RightWink,  2, 0.20f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::RightWink,  3, 0.30f, 1.00f, 0.20f, 0.40f},
    {VrcFaceTransientKind::RightWink,  4, 0.10f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::RightWink,  5, 0.14f, 1.00f, 0.25f, 0.45f},
    {VrcFaceTransientKind::RightWink,  6, 0.28f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::RightWink,  7, 0.14f, 0.70f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 0, 0.20f, 0.90f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 1, 0.30f, 0.90f, 0.25f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 2, 0.24f, 0.55f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 3, 0.36f, 1.00f, 0.20f, 0.35f},
    {VrcFaceTransientKind::BrowFurrow, 4, 0.12f, 0.90f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 5, 0.16f, 0.55f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 6, 0.36f, 0.55f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowFurrow, 7, 0.32f, 0.55f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  0, 0.18f, 0.95f, 0.30f, 0.45f},
    {VrcFaceTransientKind::BrowRaise,  1, 0.28f, 0.95f, 0.25f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  2, 0.22f, 0.60f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  3, 0.34f, 1.00f, 0.20f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  4, 0.36f, 0.95f, 0.25f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  5, 0.16f, 0.60f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  6, 0.36f, 0.60f, 0.30f, 0.40f},
    {VrcFaceTransientKind::BrowRaise,  7, 0.12f, 0.95f, 0.30f, 0.45f},
}};

// The two doubled kinds play a base shape twice. The transmitted time is the start of the second beat; the
// first one starts `gap` earlier.
// rev UnityFramework+0xB636BE0 evaluate sig ED 33 BA 6D EB 2B 01 6D E9 23 02 6D F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9
struct VrcFaceTransientPair {
    VrcFaceTransientKind kind;
    std::uint8_t         variant;      // 0..7, from VrcMoveFaceTracking::transient
    VrcFaceTransientKind base_kind;    // look up in kFaceTransientShapes
    std::uint8_t         base_variant;
    float                gap;          // seconds between the two starts
};

// rev UnityFramework+0xB638940 .cctor sig FF 43 03 D1 FA 67 08 A9 F8 5F 09 A9 F6 57 0A A9 F4 4F 0B A9 FD 7B 0C A9
inline constexpr std::array<VrcFaceTransientPair, 16> kFaceTransientPairs{{
    {VrcFaceTransientKind::DoubleBlink,     0, VrcFaceTransientKind::Blink,     0, 0.16f},
    {VrcFaceTransientKind::DoubleBlink,     1, VrcFaceTransientKind::Blink,     4, 0.24f},
    {VrcFaceTransientKind::DoubleBlink,     2, VrcFaceTransientKind::Blink,     0, 0.24f},
    {VrcFaceTransientKind::DoubleBlink,     3, VrcFaceTransientKind::Blink,     4, 0.32f},
    {VrcFaceTransientKind::DoubleBlink,     4, VrcFaceTransientKind::Blink,     2, 0.16f},
    {VrcFaceTransientKind::DoubleBlink,     5, VrcFaceTransientKind::Blink,     6, 0.24f},
    {VrcFaceTransientKind::DoubleBlink,     6, VrcFaceTransientKind::Blink,     7, 0.10f},
    {VrcFaceTransientKind::DoubleBlink,     7, VrcFaceTransientKind::Blink,     4, 0.36f},
    {VrcFaceTransientKind::DoubleBrowRaise, 0, VrcFaceTransientKind::BrowRaise, 0, 0.18f},
    {VrcFaceTransientKind::DoubleBrowRaise, 1, VrcFaceTransientKind::BrowRaise, 4, 0.28f},
    {VrcFaceTransientKind::DoubleBrowRaise, 2, VrcFaceTransientKind::BrowRaise, 0, 0.26f},
    {VrcFaceTransientKind::DoubleBrowRaise, 3, VrcFaceTransientKind::BrowRaise, 4, 0.36f},
    {VrcFaceTransientKind::DoubleBrowRaise, 4, VrcFaceTransientKind::BrowRaise, 2, 0.18f},
    {VrcFaceTransientKind::DoubleBrowRaise, 5, VrcFaceTransientKind::BrowRaise, 6, 0.26f},
    {VrcFaceTransientKind::DoubleBrowRaise, 6, VrcFaceTransientKind::BrowRaise, 7, 0.12f},
    {VrcFaceTransientKind::DoubleBrowRaise, 7, VrcFaceTransientKind::BrowRaise, 4, 0.38f},
}};

// Unpacked payload of the face basis file. The sizes in brackets are those of the shipped basis; together
// they make 21479 bytes, and its descriptor and coefficient widths add up to 720 bits = 90 bytes.
// rev UnityFramework+0xB632884 payload parser sig FF C3 04 D1 EB 2B 0B 6D E9 23 0C 6D FC 6F 0D A9; client resource FaceTracking/Prototype
struct VrcFaceBasis {                                 // variable size; parse in member order
    std::uint8_t                          num_channels; // 0x00 [12]
    std::uint8_t                          num_coefs;    // 0x01 [81]
    std::vector<VrcFaceChannelDescriptor> channels;     // 0x02 count = num_channels
    std::vector<std::uint8_t>             coef_bits;    // count = num_coefs; each 1..8 [65 x 8, then 16 x 7]
    std::vector<std::uint16_t>            mean;         // f16; count = VrcFaceBasisHeader::num_expressions
    std::vector<std::uint16_t>            basis;        // f16; count = num_coefs * num_expressions, one row per coefficient; each row has unit length (4 rows checked)
    std::vector<std::uint16_t>            coef_lo;      // f16; count = num_coefs; coefficient value when q = 0
    std::vector<std::uint16_t>            coef_hi;      // f16; count = num_coefs; value when q = 2^bits - 1
    std::vector<std::uint16_t>            coupling;     // f16; count = num_direct * num_expressions, one row per direct expression, in channel order (a, then b): how a direct expression moves the others (columns of direct expressions are 0)
};

// Face-tracking section of event 12, between the root transform and the pose. Its length is
// data_bytes + 3, at least 4; a full one is 93 bytes. A sender may cut the end off `data`.
// rev UnityFramework+0xB615964 Decode (signature at VrcMovePoseContents)
// rev UnityFramework+0xB62ECD0 decode sig FF 03 02 D1 E9 23 01 6D FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9
// rev UnityFramework+0xB638674 pack sig 00 08 1B 53 20 08 1E 33 40 04 00 33 C0 03 5F D6
// rev UnityFramework+0xB6360A8 sig FF 83 02 D1 ED 33 01 6D EB 2B 02 6D E9 23 03 6D FC 6F 04 A9 FA 67 05 A9
struct VrcMoveFaceTracking {
    std::uint8_t              data_bytes;    // 0x00 1..102; 90 for a full section
    std::uint8_t              transient;     // 0x01 bits 7-5 VrcFaceTransientKind, bits 4-2 variant, bits 1-0 sequence number; below 0x20 = no transient
    std::uint8_t              transient_age; // 0x02 unit 4 ms: the transient started at server_time - transient_age * 4
    std::vector<std::uint8_t> data;          // 0x03 data_bytes bytes: bit string, LSB first: one value per VrcFaceBasis channel, then one per coefficient. Decoding: see Notes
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

namespace face_basis_header_example { // client resource FaceTracking/Prototype, bytes 0x00..0x2B
constexpr std::array<std::uint8_t, 0x2C> bytes{0x01, 0x02, 0x5a, 0x15, 0x01, 0x00, 0x66, 0x00, 0xe7, 0x53, 0x00,
                                               0x00, 0x2e, 0x51, 0x48, 0x6c, 0x78, 0x00, 0x0f, 0x92, 0xbb, 0x33,
                                               0x8c, 0x43, 0xbc, 0xcd, 0x17, 0x5d, 0x20, 0xf2, 0xab, 0x0e, 0xda,
                                               0x14, 0x63, 0x0f, 0x0d, 0x93, 0xc4, 0x28, 0x97, 0x44, 0xea, 0x5d};
constexpr auto v = std::bit_cast<VrcFaceBasisHeader>(bytes);
static_assert(v.form == 2);
static_assert(v.encoded_bytes == 90);
static_assert(v.num_direct == 21);
static_assert(v.version == 1);
static_assert(v.num_expressions == 102);
static_assert(v.payload_size == 21479);
static_assert(v.sha256[0] == 0x2e && v.sha256[31] == 0x5d);
} // namespace face_basis_header_example

namespace face_channel_example { // the same file, unpacked, bytes 0x02..0x06
constexpr std::array<std::uint8_t, 0x05> bytes{0x01, 0x05, 0x04, 0x08, 0x80};
constexpr auto v = std::bit_cast<VrcFaceChannelDescriptor>(bytes);
static_assert(v.kind == VrcFaceChannelKind::Pair);
static_assert(v.expression_a == VrcFaceExpression::EyeLookInLeft);
static_assert(v.expression_b == static_cast<std::uint8_t>(VrcFaceExpression::EyeLookOutLeft));
static_assert(v.bits == 8);
static_assert(v.center == 128);
} // namespace face_channel_example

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
// Example: face basis (VrcFaceBasis), client resource FaceTracking/Prototype after gunzip, first 62 bytes
//   00  0c                num_channels  12
//   01  51                num_coefs     81
//   02  01 05 04 08 80    channels[0]   Pair EyeLookInLeft / EyeLookOutLeft, 8 bits, center 128
//   07  01 06 07 08 80    channels[1]   Pair EyeLookUpLeft / EyeLookDownLeft
//   0C  01 00 01 08 80    channels[2]   Pair EyeLookOutRight / EyeLookInRight
//   11  01 02 03 08 80    channels[3]   Pair EyeLookUpRight / EyeLookDownRight
//   16  03 08 10 08 c0    channels[4]   EyeClosedRight / EyeWideRight, center 192
//   1B  03 09 11 08 c0    channels[5]   EyeClosedLeft / EyeWideLeft, center 192
//   20  00 56 ff 06 00    channels[6]   Single TongueOut, 6 bits
//   25  00 2b ff 07 00    channels[7]   Single MouthClosed, 7 bits
//   2A  00 24 ff 07 00    channels[8]   Single JawOpen, 7 bits
//   2F  01 59 5a 06 20    channels[9]   Pair TongueRight / TongueLeft, 6 bits, center 32
//   34  01 57 58 06 20    channels[10]  Pair TongueUp / TongueDown
//   39  01 25 26 08 80    channels[11]  Pair JawRight / JawLeft, 8 bits, center 128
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
