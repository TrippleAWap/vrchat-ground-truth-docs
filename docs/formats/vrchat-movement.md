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
decoded**. Bit widths, field order and quantiser constants of the pose are not public
(`docs/protocol/vrchat-movement-avatars.md` §1.6, §5). Everything below that is not a
header or a quantiser primitive is marked `[uncertain]` or `TODO`.

## Conventions

- [`vrchat-movement.hpp`](vrchat-movement.hpp) (namespace `vrc_movement`) is the source
  of truth; it is plain C++20 and compiles on its own. This page only explains it.
- Byte order: **little-endian** for every field on this page (VRChat-defined `byte[]`
  payloads). A big-endian field would be marked `BE` in its comment; none occur here.
- Status in comments: unmarked = confirmed; `[uncertain] <why>`; `TODO <what is
  missing>`; `[seen:N]` = observed in N captures; `NOT <idea>: <why>` = ruled out.
  `HIST-2021` marks values from a 2021-era source.

## Overview

```
Photon RaiseEvent (op 253) / EventData           -> photon-messages.md
  param 244 = event code (u8)                    -> vrchat-events.md
  param 245 = byte[]  (P18 0x43, varint length)  -> photon-serialization.md
    event 7 / 14 / 16 / 17   VrcMoveObjectSyncPayload
                               = VrcMoveObjectSyncHeader, then body (raw, TODO)
    event 13                 VrcMoveAvatarParameterPayload
                               = VrcMoveObjectSyncHeader shape, then body (raw, TODO)
    event 12 (live)          VrcMovePayload
                               i32 server_time, then opaque pose bytes

Quantiser primitives (wherever a field uses them):
    VrcMoveHalfFloat, VrcMoveSparseYawU16, VrcMoveZeroToOneQuantized,
    VrcMoveCompressedQuaternion (TODO), VrcMoveVector3F32, VrcMoveEulerAnglesF32

Pose content (names from the client's FlatBuffers8 schema, wire layout TODO):
    VrcMoveSyncPhysicsData        root transform
    VrcMovePoseRecorderField      humanoid pose table slots
```

Event 12 has no view id, actor number or sequence number: the sender is the Photon sender
(event parameter 254) and receivers order samples by `server_time`. Two event 12 sizes
were captured, 136 and 122 bytes; the longer form carries 14 extra bytes right after
`server_time`.

## Definitions

```cpp
--8<-- "docs/formats/vrchat-movement.hpp"
```

## Open questions

- **Event 12 body layout** (TODO). Offset 4 onward is undecoded. The retail captures (44
  outgoing event 12 payloads, 122 or 136 bytes) are the material to decode it; the
  (5.512, 0.292, 1.697) reading at offset 6 is a lead, not a fact. Stand at a spawn of
  known coordinates to confirm.
- **Event 12 header width** (`[uncertain]`, supported). An `i32` LE at offset 0 is a
  working assumption. The capture supports it: the value equals the event 17 and event 13
  `server_time` raised in the same send.
- **Event 13 body is not a Protocol18 array** (doc disagrees with capture).
  `docs/protocol/vrchat-photon.md` §6.4 says "8-byte header + P18 array". The captured
  bodies start `00 01 0C 00 00 00 08 00 …`, which looks like a FlatBuffers buffer,
  consistent with event 13 being `PlayerSerialization32` / FlatBuffers32
  (`vrchat-movement-avatars.md` §1.1). The 8-byte header is `view_id` + `server_time`, the
  `VrcMoveObjectSyncHeader` shape.
- **View id multiplier** (`[uncertain]`). Event 13 view ids 100003 / 100004 fit
  `actor 1 * 100000 + slot`; a multiplier of 10000 would need actor 10. One session only.
- **Common-header list.** `docs/protocol/photon-deep-events.md:66` says events 7, 10, 11,
  14, 16, 17 share the header; here 7/14/16/17 use `VrcMoveObjectSyncHeader`, 10 has the
  same-shape `VrcUdonSceneSync`, and the event 11 header is `[uncertain]` (see
  `vrchat-events.md`).
- **Example source.** The captured bytes in the header's examples come from a retail
  client capture session that is not stored in this repo; only the event 17 bytes are
  also quoted in `docs/protocol/photon-deep-events.md:171`.
- **Quantiser constants** (TODO): `VrcMoveZeroToOneQuantized` factors and remap, the
  compressed quaternion form (4 × 10 bits or smallest-three), which fields use half
  floats, the sparse-yaw width in the real client, `AngVelocity` and puppet byte scales.
- **Pose enums** (TODO): `PoseRecorder.Contents`, `VrcMovePoseMotionFlags`,
  `VrcMovePoseExtraFlags` bit values; `MuscleUsedIndices`; `VrcMoveHandGesture` wire
  packing with weight; FlatBuffers slot and union tag numbers (inferred from declaration
  order).
- **Avatar parameter wire form** (TODO): type codes, Bool width and packing, how
  parameters are ordered in event 13, signed/unsigned float byte.
- **Sequence numbers**: none exist in these payloads; ordering is by `server_time` and
  Photon's own reliable/unreliable sequence (`photon-transport.md`). Movement's Photon
  channel numbers are TODO (`docs/protocol/vrchat-movement-avatars.md` §1.8).
