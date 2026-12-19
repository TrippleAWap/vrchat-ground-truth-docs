# VRChat movement, IK and avatar-parameter payloads

The `byte[]` payloads of VRChat's high-rate unreliable sync events: player movement / IK
(event 12), avatar parameters (event 13), and the object-sync family that shares the
`viewId + serverTime` header (events 7, 14, 16, 17). It also covers the quantisers these
payloads are built from (half floats, yaw fractions, 0..1 fixed point) and the pose-field
and flag enums known from the client's type names. These payloads ride as
Photon `RaiseEvent` parameter 245 (`byte[]`, Protocol18 type `0x43`); that envelope is in
[`photon-messages.md`](photon-messages.md) and [`photon-serialization.md`](photon-serialization.md),
and the transport below it is in [`photon-transport.md`](photon-transport.md). The event
code enum and every non-movement payload (voice event 1, RPC 6, Udon 10/11/18,
event 74 object poses, 202 instantiate) belong to [`vrchat-events.md`](vrchat-events.md).
Humanoid muscle and bone ordering inside avatar bundles is in
[`unity-assetbundle.md`](unity-assetbundle.md).

**State of knowledge.** The live event 12 and 13 bodies after their headers are **not
decoded**. OpenVRC reads only the 4-byte server time of event 12 and keeps the rest raw
(`MovementLayout::Opaque`). Bit widths, field order and quantiser constants of the pose
are not public (`docs/protocol/vrchat-movement-avatars.md` §1.6, §5). Everything below that
is not a header, a quantiser primitive the code implements, or OpenVRC's own synthetic
test layout is marked `uncertain` or `TODO`.

## Conventions

- Byte order: **little-endian** for every VRChat-defined field on this page (unlike
  Photon's own big-endian framing and the Photon custom types `V`/`Q`). The C++ type
  name carries it: `lei32`, `le16`, `lef32`.
- Integers are two's complement. `f32` is IEEE 754 binary32; `f16` is IEEE 754 binary16.
- Definitions are C++20 compiled after
  [`include/format_prelude.hpp`](include/format_prelude.hpp): structs are byte-packed,
  a member comment starting `// 0x..` is its byte offset (checked by
  `static_assert(offsetof)`), `// size: N` on the opening line is checked by
  `static_assert(sizeof)`. `VAR(type, name, "condition or length")` is a variable-size or
  conditional member; after the first `VAR` a struct documents wire order only, without
  offsets. A struct made only of `VAR` members is a layout whose sizes are not known.
- Bit-packed fields are C bitfields of the enclosing little-endian integer type. The first
  declared bitfield takes the **least significant** bits: `// bits 0..9` means bits 0 to 9
  of the integer read little-endian, so bit 15 of a `le16` is the top bit of its second
  byte.
- Names are prefixed `VrcMove` because all format pages compile as one translation unit.
- Status: unmarked = confirmed; `[uncertain]` or `TODO` inline otherwise. A whole type
  that no code models carries `[uncertain]` or `TODO` in its heading line.
- Server time is Photon's `i32` millisecond clock; it wraps and may be negative. Compare
  times with wrapping subtraction (`PoseTracker::push` does `raw.wrapping_sub(last)`).
- Positions are Unity world space: left-handed, Y up, metres. A 12-byte rotation is Euler
  angles in degrees, applied Z, then X, then Y (Unity order).
- No alignment or padding between fields. Strings do not occur.

## Overview

```
Photon RaiseEvent (op 253) / EventData           -> photon-messages.md
  param 244 = event code (u8)                    -> vrchat-events.md
  param 245 = byte[]  (P18 0x43, varint length)  -> photon-serialization.md
    event 7 / 14 / 16 / 17   struct VrcMoveObjectSyncHeader, then body (raw, TODO)
    event 13                 struct VrcMoveAvatarParameterPayload
                               = VrcMoveObjectSyncHeader shape, then body (raw, TODO)
    event 12 (live)          struct VrcMovePayload
                               i32 serverTime, then opaque pose bytes
    event 12 (test only)     struct VrcMoveSyntheticV1 (OpenVRC fixtures; never sent)

Quantiser primitives (wherever a field uses them):
    struct VrcMoveHalfFloat, struct VrcMoveSparseYawU16, struct VrcMoveZeroToOneQuantized,
    struct VrcMoveCompressedQuaternion (TODO), struct VrcMoveVector3F32,
    struct VrcMoveEulerAnglesF32

Pose content (names from the client's FlatBuffers8 schema, wire layout TODO):
    struct VrcMoveSyncPhysicsData        root transform
    enum VrcMovePoseRecorderField        humanoid pose table slots
```

OpenVRC never raises event 12 or 13 (`crates/vrc-net/src/movement.rs:17`); it only
receives them. Decoded samples feed `PoseTracker`, which unwraps server time and
interpolates on a delayed timeline; that smoothing is behaviour, not wire format, and is
not specified here.

## Enums

### enum VrcMoveLayout
Rust `MovementLayout`, selected by a config string; **not on the wire** (the numbers are
only the Rust declaration order). Source: `crates/vrc-net/src/movement.rs:70`.

```cpp
enum class VrcMoveLayout : u8 {
    Opaque      = 0, // config "opaque" or "" (default for live sessions). Reads only the
                     // i32 server time at offset 0; has_tracking = len > TRACKINGLESS_MAX_LEN
                     // (16); never yields a pose
    SyntheticV1 = 1, // config "synthetic-v1" or "synthetic". OpenVRC test layout
                     // struct VrcMoveSyntheticV1. Not what VRChat sends
};
```

### enum VrcMoveSyntheticFlags
Flags (bitmask), `u8` at offset 4 of `struct VrcMoveSyntheticV1`. OpenVRC-defined; not a
VRChat value. Source: `crates/vrc-net/src/movement.rs:114`.

```cpp
enum class VrcMoveSyntheticFlags : u8 {
    FLAG_TRACKING      = 0x01, // a root transform follows; without it the packet is the
                               // 5-byte header
    FLAG_YAW_ONLY      = 0x02, // rotation is struct VrcMoveSparseYawU16 (2 bytes) instead of
                               // struct VrcMoveEulerAnglesF32 (12 bytes)
    FLAG_HEAD          = 0x04, // a head position (struct VrcMoveVector3F32) follows the rotation
    FLAG_HANDS         = 0x08, // left then right hand positions (2 x VrcMoveVector3F32) follow
    FLAG_DISCONTINUITY = 0x10, // teleport: the receiver clears its history and snaps.
                               // Modelled on the client's DiscontinuityCounter
    // bits 5..7 (0xE0) unused; the decoder ignores them
};
```

### enum VrcMovePlayerViewSlot
Added to `actor * multiplier` to form an `i32` view id (`view_id = actor * 100000 + slot`
in OpenVRC's config). Values are HIST-2021. Source: `crates/vrc-net/src/config.rs:299`.

```cpp
enum class VrcMovePlayerViewSlot : i32 {
    VRCPlayer          = 1, // HIST-2021. Main player view
    USpeak             = 2, // HIST-2021. Voice view
    PlayableController = 3, // HIST-2021. [uncertain] avatar animator / parameters view;
                            // the 98-byte event 13 capture carries view id 100003
    BigData            = 4, // HIST-2021. [uncertain] large state view; event 13 captures
                            // carry view id 100004
};
// The CURRENT multiplier is unresolved in the code (crates/vrc-net/src/config.rs:296,
// 10000 vs 100000). Event 12 carries no view id at all.
```

### enum VrcMovePoseRecorderField
[uncertain] FlatBuffers vtable slot index of table `PoseRecorder` (FlatBuffers8 schema).
Names and order from the client's IL2CPP dump; not used by OpenVRC code.
Source: `docs/protocol/vrchat-movement-avatars.md:176`.

```cpp
enum class VrcMovePoseRecorderField : u16 { // all values [uncertain]: declaration order
    Contents              = 0,  // bitmask of which parts are present (_poseContents);
                                // bit assignment TODO
    MotionFlags           = 1,  // enum VrcMovePoseMotionFlags
    ExtraFlags            = 2,  // enum VrcMovePoseExtraFlags
    StandingHeight        = 3,  // scalar standing height; width TODO
    AngVelocity           = 4,  // yaw angular velocity, one byte via
                                // ConvertAngularVelocityFloatToByte; scale TODO
    Gestures              = 5,  // PoseHandGestures { HandGestureLeft; HandGestureRight },
                                // values enum VrcMoveHandGesture packed with weight
                                // (packing TODO)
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
```

Slot numbers follow declaration order, which FlatBuffers uses for vtable slots; nobody
has confirmed them against bytes. Tracker targets (head, hands, feet) are **not** fields:
the sender solves IK locally and sends a humanoid muscle pose. Which of Unity's 95
muscles are sent (`MuscleUsedIndices`) is TODO.

### enum VrcMoveSerializedType
[uncertain] FlatBuffers union tag (`u8`) of `SerializedObjects.ObjectsType` (generic bunch
container, events 7 / 9 family; not the direct event 12 path). Not the Unity
`SerializedType` of `unity-assetbundle.md`.
Source: `docs/protocol/vrchat-movement-avatars.md:268`.

```cpp
enum class VrcMoveSerializedType : u8 { // all values [uncertain]: inferred from member
                                        // order (1..9); not read from a binary
    NONE               = 0, // FlatBuffers union convention
    SyncPhysicsData    = 1, // struct VrcMoveSyncPhysicsData
    DestructiblePlayer = 2,
    SyncVideoPlayer    = 3,
    SyncVideoStream    = 4,
    SyncAnim           = 5,
    DataStorage        = 6,
    PoseRecorder       = 7, // enum VrcMovePoseRecorderField table
    Udon               = 8,
    ObjectPool         = 9,
};
```

### enum VrcMoveHandGesture
Integer index; wire width and packing with gesture weight TODO (`u8` here is a
placeholder). Source: `docs/protocol/vrchat-movement-avatars.md:220`.

```cpp
enum class VrcMoveHandGesture : u8 {
    Neutral     = 0,
    Fist        = 1,
    HandOpen    = 2,
    FingerPoint = 3,
    Victory     = 4,
    RockNRoll   = 5,
    HandGun     = 6,
    ThumbsUp    = 7,
};
```

Values are the documented `GestureLeft/GestureRight` animator parameter values; that the
wire uses the same indices is `uncertain` (`DecodeGestureIndexFromNetwork` exists).

### enum VrcMovePoseMotionFlags
TODO. Flags (bitmask) in `PoseRecorder.MotionFlags`. Bit values and width not public, so
the members are listed as comments, not defined.
Source: `docs/protocol/vrchat-movement-avatars.md:179`.

```cpp
enum class VrcMovePoseMotionFlags : u32 { // width TODO
    // IsLocomoting  = TODO, // player is moving under locomotion
    // IsGrounded    = TODO, // feet on ground
    // IsSeated      = TODO, // seated
    // InVehicle     = TODO, // in a vehicle
    // InStation     = TODO, // in a VRC station
    // IsImmobilized = TODO, // movement locked
};
```

### enum VrcMovePoseExtraFlags
TODO. Flags (bitmask) in `PoseRecorder.ExtraFlags` (`miscFlags`). Bit values and width
not public. Source: `docs/protocol/vrchat-movement-avatars.md:180`.

```cpp
enum class VrcMovePoseExtraFlags : u32 { // width TODO
    // IsAFK             = TODO, // player is AFK
    // IsOwnerIKDisabled = TODO, // sender disabled IK
    // IsMutingSelf      = TODO, // sender's microphone muted
};
```

### enum VrcMoveAvatarParameterType
[uncertain] Avatar expression parameter type; the numeric type code on the wire is TODO,
so members are comments. Source: `docs/protocol/vrchat-movement-avatars.md:252`.

```cpp
enum class VrcMoveAvatarParameterType : u8 { // type codes TODO
    // Int   = TODO, // [uncertain] 8 bits, unsigned 0..255. See VrcMoveAvatarParameterValue
    // Float = TODO, // [uncertain] 8 bits, signed fixed point, step 1/127, exact at -1, 0, 1
    // Bool  = TODO, // TODO width (no source in the repo states it)
};
```

The bit costs are VRChat's documented sync budget (256 bits of custom parameters per
avatar). That event 13 carries them in this form is inferred, not observed.

## Structures

Primitives first (they are used by the payloads below).

### struct VrcMoveVector3F32
Status: confirmed (event 74 vectors, test `documented_event_74_vectors_decode`).
Source: `crates/vrc-net/src/movement.rs:179`.

```cpp
struct VrcMoveVector3F32 { // size: 12
    lef32 x; // 0x00  metres, Unity world space
    lef32 y; // 0x04  up
    lef32 z; // 0x08  forward
};
```

### struct VrcMoveEulerAnglesF32
Status: confirmed (event 74 rotation vectors). Source: `crates/vrc-net/src/movement.rs:284`.

```cpp
struct VrcMoveEulerAnglesF32 { // size: 12
    lef32 x; // 0x00  pitch, degrees. Decoder output in -90..90
    lef32 y; // 0x04  yaw, degrees, clockwise seen from above, 0 = +Z
    lef32 z; // 0x08  roll, degrees
};
```

To quaternion: `q = Ry(y) * Rx(x) * Rz(z)`, each `R_axis(d) = (sin(d/2) on that axis, w = cos(d/2))`,
then normalised (`euler_to_quat`). The inverse (`quat_to_euler`) folds Z into Y at gimbal
lock (`|m12| >= 0.9999`).

### struct VrcMoveHalfFloat
IEEE 754 binary16 in one little-endian `u16`. Status: confirmed (test
`half_float_reference_values`). Source: `crates/vrc-net/src/movement.rs:226`.

```cpp
struct VrcMoveHalfFloat { // size: 2
    le16 fraction : 10; // bits 0..9    f
    le16 exponent : 5;  // bits 10..14  e
    le16 sign     : 1;  // bit 15       s; 1 = negative
    // e = 0:          (-1)^s * f * 2^-24            (subnormal)
    // e = 31, f = 0:  +/-infinity
    // e = 31, f != 0: NaN
    // otherwise:      (-1)^s * (1 + f/1024) * 2^(e-15)
};
```

The client's `Vector3Half`, `QuaternionHalf` and `FloatHalf` wrappers use this form;
which pose fields do is TODO.

### struct VrcMoveSparseYawU16
Status: confirmed for OpenVRC's synthetic layout; the client's sparse-rotation width is
`[uncertain]` (8 or 16 bits). Source: `crates/vrc-net/src/movement.rs:240`.

```cpp
struct VrcMoveSparseYawU16 { // size: 2
    le16 yaw; // 0x00  fraction of a full turn about +Y.
              //       decode: deg = v * 360 / 65536
              //       encode: v = round(((deg / 360) mod 1) * 65536) & 0xFFFF
              //       quaternion (0, sin(deg/2), 0, cos(deg/2))
};
```

Models the client's `SyncPhysicsDataSparseRotation.RotationAroundY` (yaw normalised by
2π, constants `TwoPi`/`InvTwoPi`).

### struct VrcMoveZeroToOneQuantized
[uncertain] One 0..1 component, 8, 10 or 12 bits wide (method names only; no OpenVRC
code). The three widths are alternatives, not consecutive fields; bit packing is TODO,
hence `VAR`. Source: `docs/protocol/vrchat-movement-avatars.md:234`.

```cpp
struct VrcMoveZeroToOneQuantized {
    VAR(u8,  eight_bit,  "8 bits: FloatToEightBit, [uncertain] q = round(v * 255), v = q / 255, v in 0..1");
    VAR(u16, ten_bit,    "10 bits: FloatToTenBit, [uncertain] factor 1023");
    VAR(u16, twelve_bit, "12 bits: FloatToTwelveBit, [uncertain] factor 4095");
};
```

Factors, the signed-to-0..1 remap (presumed `v*0.5 + 0.5`) and bit packing order are TODO.
Also present: `Vector3TenBit`, `Vector3Bytes`, `QuaternionTenBit`.

### struct VrcMoveCompressedQuaternion
TODO. Size TODO. Source: `docs/protocol/vrchat-movement-avatars.md:248`.

```cpp
struct VrcMoveCompressedQuaternion {
    VAR(u8, components, "TODO size and form");
    // Root/body rotation is "compressed, not 4 x f32". Whether QuaternionTenBit is
    // 4 x 10 bits or smallest-three (2-bit index of the dropped component plus three
    // scaled components) is not known. OpenVRC implements neither.
};
```

### struct VrcMoveSyncPhysicsData
[uncertain] FlatBuffers8 names only; order and sizes TODO.
Source: `docs/protocol/vrchat-movement-avatars.md:142`.

```cpp
struct VrcMoveSyncPhysicsData {
    VAR(u8, Flags, "TODO bits; includes IsKinematic, UseGravity, HeldInHand, DiscontinuityCounter");
    VAR(VrcMoveVector3F32, Position, "[uncertain] 12 bytes? probably three full f32 (getPosFloatAtOffset)");
    VAR(VrcMoveCompressedQuaternion, Rotation,
        "TODO; in the sparse variant replaced by RotationAroundY (VrcMoveSparseYawU16 analogue)");
};
```

### struct VrcMoveObjectSyncHeader
8-byte header + body. Used by events 7, 14, 16, 17 (`ObjectSync::parse`); the event 13
capture has the same shape (see `struct VrcMoveAvatarParameterPayload`). Status: confirmed
(test `object_sync_header`, capture below). The same header is listed in
`vrchat-events.md` with the event table. Source: `crates/vrc-net/src/payload.rs:35`.

```cpp
struct VrcMoveObjectSyncHeader {
    lei32 view_id;     // 0x00  view / network id. Owner's actor number plus an index;
                       //       see enum VrcMovePlayerViewSlot
    lei32 server_time; // 0x04  Photon server ms clock at send; wraps
    VAR(u8, body, "payload length - 8");
                       // kept raw. Animator/pose state then position/rotation; layout TODO
    // Fewer than 8 bytes is a decode error (Malformed), not a panic.
};
```

### struct VrcMovePayload
Event 12, live client, as OpenVRC reads it (`MovementLayout::Opaque`). Size variable
(captures: 122 or 136 bytes). Status: header confirmed by capture; body TODO.
Source: `crates/vrc-net/src/movement.rs:127`.

```cpp
struct VrcMovePayload {
    lei32 server_time; // 0x00  Photon server ms clock. Missing if the payload is shorter
                       //       than 4 bytes (server_time: None)
    VAR(u8, body, "payload length - 4");
    // TODO: opaque. Public notes say it starts with a "has tracking" flag, then root
    // position, compressed rotation and the pose; widths TODO. OpenVRC derives
    // has_tracking = len > 16 only. Capture observations (not a layout) are in the
    // worked example: first body byte 0x47 in all 136-byte packets, 0x02 in all 122-byte
    // ones, [uncertain] presumed flags.
};
```

There is no view id, actor number or sequence number: the sender is the Photon sender
(event parameter 254), and ordering is by `server_time`. The whole payload is kept in
`MovementSample::raw`.

### struct VrcMoveSyntheticV1
**OpenVRC test fixture layout, not VRChat's.** Size 5 bytes without tracking; otherwise
5 + 12 + (2 or 12) + (12 if head) + (24 if hands), max 65. Status: confirmed (round-trip
tests). Source: `crates/vrc-net/src/movement.rs:187`.

```cpp
struct VrcMoveSyntheticV1 {
    lei32 server_time; // 0x00  server ms clock
    u8    flags;       // 0x04  enum VrcMoveSyntheticFlags
    VAR(VrcMoveVector3F32, position, "flags & 0x01");   // offset 5. Root (feet) position
    VAR(VrcMoveSparseYawU16, yaw, "flags & 0x01 && flags & 0x02");      // offset 17
    VAR(VrcMoveEulerAnglesF32, rotation, "flags & 0x01 && !(flags & 0x02)"); // offset 17
    VAR(VrcMoveVector3F32, head, "flags & 0x01 && flags & 0x04"); // follows the rotation
    VAR(VrcMoveVector3F32, hands, 2, "flags & 0x01 && flags & 0x08");
                       // left, then right; follows head if any
};
```

Decoding never fails: a truncated body or a pose that is not plausible (non-finite, any
coordinate beyond `MAX_COORD` = 100000 m, or a near-zero quaternion) gives `pose: None`.
The encoder writes the hands block only when both hands are present, and the yaw form
drops pitch and roll.

### struct VrcMoveAvatarParameterPayload
Event 13. Size variable (captures: 70, 90, 98 bytes). OpenVRC keeps it raw
(`VrcEventKind::AvatarParameters`). Status: header `[uncertain]` (one capture session);
body TODO. Source: `crates/vrc-net/src/events.rs:314`.

```cpp
struct VrcMoveAvatarParameterPayload {
    lei32 view_id;     // 0x00  [uncertain] captured as 100004 and 100003
                       //       (VrcMovePlayerViewSlot 4 and 3 of actor 1, multiplier 100000)
    lei32 server_time; // 0x04  [uncertain] same clock as event 12; equals the event 12 time
                       //       in the same send
    VAR(u8, body, "payload length - 8");
    // TODO layout. Starts 00 01 0C 00 00 00 08 00 08 00 ... in every capture: looks like a
    // FlatBuffers buffer (root offset, vtable), not a Protocol18 array.
};
```

### struct VrcMoveAvatarParameterValue
[uncertain] Documented sync cost; wire placement unobserved. 1 byte per Int or Float
parameter; Bool TODO. The members are alternatives (a union).
Source: `docs/protocol/vrchat-movement-avatars.md:252`.

```cpp
union VrcMoveAvatarParameterValue { // size: 1
    u8 int_value;      // 0x00  VrcMoveAvatarParameterType Int: value 0..255 as is
    i8 float_value;    // 0x00  Float: value = q / 127, q = round(value * 127) for value in
                       //       -1..1. Signedness of the byte and handling of -128 TODO
    u8 bool_value : 1; // bit 0  Bool: [uncertain] assumed one bit of a packed field;
                       //        width and packing order TODO
};
```

## Worked example

### Event 12, captured (136 bytes)

Source: `.analysis/retail_photon.jsonl` line 171, an outgoing op 253 from the retail
client (`t` = 96022), parameters `F4 03 0C` (244 = 12) and `F5 43 88 01` (245 = byte[136]).

```
000: f5 83 1c 75 47 03 4e 62 b0 40 06 81 95 3e 4c 37
016: d9 3f 8d ff fd f7 df ff 6b 91 e7 3b a6 25 70 1c
032: 00 80 00 00 3c 19 da 0b 9d 99 00 00 00 00 00 00
048: c9 2c f1 99 d1 27 a9 ab be 1d 0e a4 34 38 36 16
064: bd b1 3b 3b b5 2f 2b a9 73 2c da 20 34 38 31 24
080: 52 30 3b 3b 96 1f 79 aa 3a ab 37 aa 85 b0 e4 30
096: 38 b9 83 32 cb ad 0e 3b 19 35 4a a9 a4 a5 2b af
112: aa 35 2c b9 d6 30 60 ab b4 3a 6b 33 1c 30 26 ac
128: 00 3c 00 ff 01 00 01 40
```

| Offset | Bytes | Field | Decoded | Status |
|-------:|-------|-------|---------|--------|
| 0 | `f5 83 1c 75` | `server_time` (i32 LE) | 1964803061 ms; identical to the event 17 header in the same send | confirmed |
| 4 | `47` | first body byte | 0x47 in all 136-byte packets, 0x02 in all 122-byte ones; presumed flags | uncertain |
| 5..135 | … | body | Opaque to OpenVRC (`MovementLayout::Opaque`, `has_tracking = true` because 136 > 16) | TODO |

Observation only, not a layout: bytes 6..17 read as three `f32` give (5.512, 0.292,
1.697), and the next two 136-byte packets repeat 5.512 and 1.697 with a different middle
value. The 14 bytes at 4..17 (`47 03` + 12 bytes) are what the 136-byte form has and the
122-byte form lacks; after them both continue with `ff fd f7 df ff`. Both end with
`00 3c` (binary16 1.0) followed by `00 ff ?? 00 01 40`.

The 122-byte form, line 240 (`t` = 114514):

```
000: c9 db 1c 75 02 ff fd f7 df ff 40 8f e8 3b e0 25
```

`server_time` = 1964825545 ms (22484 ms after line 171; the capture clock advanced 18492 ms).

### Event 13, captured header

Source: `.analysis/retail_photon.jsonl` line 300, outgoing, 98 bytes.

```
000: a4 86 01 00 d6 06 1d 75 00 01 0c 00 00 00 08 00
016: 08 00 00 00 04 00 08 00 00 00 04 00 00 00 01 00
```

| Offset | Bytes | Field | Decoded |
|-------:|-------|-------|---------|
| 0 | `a4 86 01 00` | `view_id` | 100004 |
| 4 | `d6 06 1d 75` | `server_time` | 1964836566 ms |
| 8 | `00 01 0c 00 …` | `body` | TODO (FlatBuffers-like) |

### Event 17, captured `VrcMoveObjectSyncHeader`

Source: `.analysis/retail_photon.jsonl` line 171 (same send as the event 12 above),
event 17 parameter 245 = byte[39]; also quoted in `docs/protocol/photon-deep-events.md:171`.

```
49 00 00 00   view_id      = 73
f5 83 1c 75   server_time  = 1964803061
01 e9 01 02 18 01 01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f …   body (TODO)
```

### Synthetic V1, test vector

From `crates/vrc-net/src/movement.rs:560` (test `synthetic_layout_round_trips`):
`encode_synthetic_v1(7, root([1, 2, 3], yaw_quat(270)), yaw_only = true, discontinuity = true)`;
the test asserts the length (19) and the last two bytes.

```
07 00 00 00   server_time = 7
13            flags = 0x13 = FLAG_TRACKING | FLAG_YAW_ONLY | FLAG_DISCONTINUITY
00 00 80 3f   position.x = 1.0
00 00 00 40   position.y = 2.0
00 00 40 40   position.z = 3.0
00 c0         yaw = 0xC000 = 49152 -> 49152 * 360 / 65536 = 270.0 degrees
```

The same test's other vector, `encode_synthetic_v1(-5, …)` with head and hands, starts
`fb ff ff ff 0d 06 c2 26 42 00 80 ed ba 4b 98 58 c2`: time −5, flags 0x0D
(`TRACKING | HEAD | HANDS`), position (41.689476, −0.0018119812, −54.148724), 65 bytes in all.

## Implementation map

| Item | Location |
|------|----------|
| `enum VrcMoveLayout` | `crates/vrc-net/src/movement.rs:70` |
| `enum VrcMoveSyntheticFlags` | `crates/vrc-net/src/movement.rs:114` |
| `enum VrcMovePlayerViewSlot` (multiplier, count) | `crates/vrc-net/src/config.rs:298`, `crates/vrc-net/src/session.rs:828` |
| `struct VrcMoveObjectSyncHeader` | `crates/vrc-net/src/payload.rs:35` (`ObjectSync::parse` `:48`) |
| `struct VrcMovePayload` | `crates/vrc-net/src/movement.rs:127` (`decode_movement`), `MovementSample` `:92`, `TRACKINGLESS_MAX_LEN` `:111` |
| `struct VrcMoveSyntheticV1` | `crates/vrc-net/src/movement.rs:187` (encode), `:148` (decode) |
| `struct VrcMoveAvatarParameterPayload` | `crates/vrc-net/src/events.rs:314` (raw only) |
| `struct VrcMoveVector3F32` | `crates/vrc-net/src/movement.rs:179`, `crates/vrc-net/src/payload.rs:21` |
| `struct VrcMoveEulerAnglesF32` | `crates/vrc-net/src/movement.rs:284`, `:295` |
| `struct VrcMoveHalfFloat` | `crates/vrc-net/src/movement.rs:226` |
| `struct VrcMoveSparseYawU16` | `crates/vrc-net/src/movement.rs:240`, `:245`, `:253` |
| Event 7/12/13/14/16/17 dispatch | `crates/vrc-net/src/events.rs:461`–`478` |
| Pose plausibility, `MAX_COORD` | `crates/vrc-net/src/movement.rs:56`, `:66` |
| Server-time unwrap and smoothing (`PoseTracker`) | `crates/vrc-net/src/movement.rs:390`, `:425` |
| Consumer (per-actor trackers) | `crates/openvrc/src/commands/remote_players.rs:342` |
| `enum VrcMovePoseRecorderField`, `VrcMoveSerializedType`, `VrcMoveHandGesture`, `VrcMovePoseMotionFlags`, `VrcMovePoseExtraFlags`, `VrcMoveAvatarParameterType`, `struct VrcMoveAvatarParameterValue`, `VrcMoveZeroToOneQuantized`, `VrcMoveCompressedQuaternion`, `VrcMoveSyncPhysicsData` | Not implemented; `docs/protocol/vrchat-movement-avatars.md` §1.4–§1.7 |

## Open questions

- **Event 12 body layout** (TODO). Offset 4 onward is undecoded. The captures in
  `.analysis/retail_photon.jsonl` (44 outgoing event 12 payloads, 122 or 136 bytes) are
  the material to decode it; the (5.512, 0.292, 1.697) reading at offset 6 is a lead, not
  a fact. Stand at a spawn of known coordinates to confirm.
- **Event 12 header width** (uncertain → supported). Code reads `i32` LE at offset 0 as a
  working assumption (`crates/vrc-net/src/movement.rs:94`). The capture supports it: the
  value equals the event 17 and event 13 `server_time` raised in the same send.
- **`TRACKINGLESS_MAX_LEN` = 16** (uncertain). A guess (`crates/vrc-net/src/movement.rs:109`);
  no trackingless packet is in the capture.
- **Event 13 body is not a Protocol18 array** (doc/code comment disagree with capture).
  `crates/vrc-net/src/events.rs:313` and `docs/protocol/vrchat-photon.md` §6.4 say
  "8-byte header + P18 array". The captured bodies start `00 01 0C 00 00 00 08 00 …`, which
  looks like a FlatBuffers buffer, consistent with event 13 being
  `PlayerSerialization32` / FlatBuffers32 (`vrchat-movement-avatars.md` §1.1). The 8-byte
  header is `view_id` + `server_time`, the `VrcMoveObjectSyncHeader` shape; the code keeps it raw.
- **View id multiplier** (uncertain). Event 13 view ids 100003 / 100004 fit
  `actor 1 * 100000 + slot`, the value in `crates/vrc-net/src/config.rs:319`; a multiplier
  of 10000 would need actor 10. One session only.
- **Direction of events 12/13 in OpenVRC.** `docs/protocol/photon-deep-events.md:154`
  labels event 12 "in+out"; the code never raises it (`crates/vrc-net/src/movement.rs:17`,
  `docs/protocol/vrchat-movement-avatars.md` §1.10). Code wins: receive only.
- **Common-header list.** `docs/protocol/photon-deep-events.md:66` says events 7, 10, 11,
  14, 16, 17 share the header; the code parses it with `ObjectSync` for 7/14/16/17 only,
  with a separate same-shape `UdonSceneSync` for 10 and keeps 11 raw.
- **Quantiser constants** (TODO): `VrcMoveZeroToOneQuantized` factors and remap, the compressed
  quaternion form (4 × 10 bits or smallest-three), which fields use half floats, the
  sparse-yaw width in the real client, `AngVelocity` and puppet byte scales.
- **Pose enums** (TODO): `PoseRecorder.Contents`, `VrcMovePoseMotionFlags`, `VrcMovePoseExtraFlags` bit
  values; `MuscleUsedIndices`; `VrcMoveHandGesture` wire packing with weight; FlatBuffers slot and
  union tag numbers (inferred from declaration order).
- **Avatar parameter wire form** (TODO): type codes, Bool width and packing, how
  parameters are ordered in event 13, signed/unsigned float byte.
- **Sequence numbers**: none exist in these payloads; ordering is by `server_time` and
  Photon's own reliable/unreliable sequence (`photon-transport.md`). Movement's Photon
  channel numbers are TODO (`docs/protocol/vrchat-movement-avatars.md` §1.8).
