# VRChat movement, avatar identity, humanoid posing and spawn data

Status: research notes. First compiled 2026-11-21 from public sources. Updated 2026-12-24
from the iOS client 2026.4.1 (decompiled types and disassembly) and from payloads captured
from the desktop retail client. No code accompanies this document. The byte layouts are in
[`vrchat-movement.md`](vrchat-movement-avatars.md); this page explains behaviour.

Companion to `vrchat-photon.md` (event table, envelope, properties), `vrchat-api.md`
(REST endpoints) and `unity-assetbundle.md` (bundle and type-tree decoding). Section
numbers written as `photon §6.4` point into those files.

Confidence tags (same meaning as in `vrchat-photon.md`):
- `[confirmed: <url>]`: a public source states it or shows it in code or a capture. It has
  not been verified against live traffic.
- `[decomp 2026.4.1: <type>]`: read in the decompiled types (offsets, enum and const values).
- `[disasm 2026.4.1: <method> @0x<rva>]`: read in the machine code of the iOS binary. The
  desktop build may differ.
- `[capture]`: seen in a payload of the desktop retail client.
- `[uncertain]`: an inference, a conflict between sources, or one unverified claim.
- `TODO`: unknown; the entry says what is missing.

Out of scope on purpose: nothing

**Headline result.** The movement payload (event 12) is decoded, except the inside of its
optional face-tracking section. It is a hand-packed buffer: server time, a flag byte, an
optional root transform and an optional humanoid pose. The two captured sizes, 122 and 136
bytes, add up exactly and give a unit rotation, a plausible position and left/right
symmetric muscles. Events 13, 16 and 17 share a FlatBuffers container with a view-id header.

---

## 1. Movement / IK sync

### 1.1 Which events carry player transforms

| Event | Era | Carries | Type | Tag |
|---|---|---|---|---|
| 12 | CURRENT | Player root position, rotation, IK/pose payload | `byte[]` | [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md] |
| 7 | CURRENT | Generic unreliable object sync (drone etc.); "also usable as a movement channel instead of Code 12", with the player's view id derived from the player id | `byte[]` | [confirmed: Both.md] |
| 13 | CURRENT | 32-bit player content: avatar parameters and other player objects, not transforms | `byte[]` | [confirmed: Both.md; https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md] |
| 16 / 14 / 17 | CURRENT | Object sync / props / continuous Udon objects: view id + timestamp + FlatBuffers objects. Not players | `byte[]` | [confirmed: Both.md; code selection: disasm 2026.4.1 @0x16908b4] |
| 202 | HIST-2021 | Spawn pose of the `VRCPlayer` prefab: key 1 `Vector3`, key 2 `Quaternion` | Hashtable | [confirmed: photon §6.11 sources] |
| 7 | HIST-2021 | Player physics (pos, rot, flags), camera physics, muscles, ping | `byte[]` | [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/UnreliableSerialization/README.md] |
| 9 | HIST-2021 | Late-joiner position sync, AV3 params, Udon sync (reliable) | `byte[]` | [confirmed: OptoCloud README] |
| 74 | CURRENT | Not players, but spawned objects (portal, sticker, camera) placed at a player-chosen pose: `byte[12]` position and `byte[12]` rotation | Dictionary | [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OpRaise.md] |

A capture in which the local player barely moved contained no event 7 or 9 at all and 6946
events 13 [confirmed: VoxTrace PHOTON.md §5]. Event 12 does not appear in that capture's
table either, which is unexplained: either the capture tool filtered it or the table lists
only some directions [uncertain]. TODO: a capture summary that includes event 12 counts.

Client-side enum. An IL2CPP name dump of a 2026 build lists the members of
`VRC.Core.Networking.VRCPhotonEvent` in this order [confirmed:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Networking.cs]:

```
... ProcessEvent, Serialization8, ReceiveInterval, Serialization32,
UdonSerialization8, UdonSerialization32, PlayerSerialization8, PlayerSerialization32,
PropSerialization8, PropSerialization32, PhysicsSerialization,
UdonUnreliableSerialization, UdonNetworkCall, OwnershipCollection, OwnershipRequest, ...
```

In 2026.4.1 the names are obfuscated but the values are not. In declaration order they are
`0, 2, 33, 34, 35, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 61, 15, 16, 17, 18, 20..30,
40, 42, 43, 44, 50..53, 60, 66, 67, 72, 73, 74, 77, 76, 78, 197, 198, 199`
[decomp 2026.4.1: VRC.Core.Networking, event code constants]. Lining the two lists up gives
6 ProcessEvent, 7 Serialization8, 8 ReceiveInterval, 9 Serialization32,
10 UdonSerialization8, 11 UdonSerialization32, **12 PlayerSerialization8**,
**13 PlayerSerialization32**, 14 PropSerialization8, 15 PropSerialization32,
16 PhysicsSerialization, 17 UdonUnreliableSerialization, 18 UdonNetworkCall. 61 sits between
14 and 15 and is new. The name mapping is still by position, but the sender's code selection
confirms the roles [disasm 2026.4.1: FlatBufferNetworkSerializer @0x16908b4]:

| Object | 8-bit content | 32-bit content |
|---|---|---|
| Player | 12 | 13 |
| Instantiated prop with Udon | 61 if manual sync, else 14 | 15 |
| Other Udon object | 10 if manual sync, else 17 | 11 |
| Physics object without Udon (`VRCObjectSync`) | 7 while held, occupied, or just gone to sleep or woken; else 16 | 9 |
| Everything else | 7 | 9 |

So event 17 is continuous-sync Udon data. Captures call it "VRCPickup" because a pickup with
an Udon behaviour is sent that way [uncertain: reason inferred].

"8" and "32" name two FlatBuffers runtimes. `FlatBuffers32` is the standard format.
`FlatBuffers8` uses one-byte offsets and lengths [disasm 2026.4.1:
Google.FlatBuffers8.Table.__offset @0xb562430].

### 1.2 Event 12 envelope and header (what is confirmed)

- Raised with op 253, parameter 244 = `12`, parameter 245 = `byte[]` (Photon type `0x43`,
  varint length + data) [confirmed: OpRaise.md; VoxTrace PHOTON.md §2].
- The payload has **no actor number and no view id**. The sender is the Photon sender
  (event parameter 254) [confirmed: OpRaise.md]. Contrast with events 7/16, which start
  `i32 viewId @0, i32 serverTime @4`, little-endian [confirmed: Both.md].
- After the `i32` little-endian server time comes one flag byte. Bit 0: root transform
  present. Bit 1: pose present. Bit 2: rotation is yaw only. Bits 6 and 7: the two high bits
  of that yaw. Undefined bits make the receiver reject the packet [decomp 2026.4.1:
  PlayerSerializationFlags; disasm 2026.4.1: DirectPlayerPose.TryInspect @0xb614030].
  Public notes describe the same thing as a "has tracking" flag [confirmed: Both.md].
- The content after the time is 1 to 384 bytes [decomp 2026.4.1: DirectPlayerPose
  `ContentLimit`].
- Rotation is compressed, "which is why a value read out and written back is never
  bit-identical" [confirmed: Both.md]. It is a 10-bit yaw, or a quaternion of 4 x 10 bits
  (§1.6).
- Receivers interpolate against the embedded timestamp, not arrival order [confirmed:
  OpRaise.md]. A packet counts as newer when `time - previous > 0` in wrapping arithmetic
  [disasm 2026.4.1: @0xb6148fc]. Packets more than 60 s away from the current server time
  are dropped [disasm 2026.4.1: @0x168cdb0].
- Movement "has its own channel, separate from everything else", and its own delivery
  mode [confirmed: OpRaise.md; https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md].
  Channel and delivery mode are in §1.8.

```
off  size       field
0    4          server time, i32 LE, Photon server ms clock (wraps; photon §7)
4    1          flags
5    14 or 18   if bit 0: root transform (14 with yaw only, 18 with a full rotation)
...  N + 3      face-tracking section, if the pose says so
...  6..        if bit 1: pose, read from the last byte backwards
```

Full layout: [`VrcMovePayload`](vrchat-movement-avatars.md).

### 1.3 Two encodings exist: FlatBuffers and "direct"

The client has both of these for players
[confirmed: dwgx Networking.cs, classes `FlatBufferSerializerCodec`, `FlatBufferConfig`]:

- `FlatBufferSerializerCodec.Encode8/Decode8` and `Encode32/Decode32`: generic bunches of
  FlatBuffers objects, plus `SparseEncode8/SparseDecode8` delta forms.
- `EncodePlayer8/DecodePlayer8`, with fields `_playerEncodeBuffer`, `_emptyPlayerBuffer`,
  `_firstPlayerEncodeTime`, `_playerEncodeCount`, `ForcePlayerSyncEveryN`,
  `SyncPhysicsLength`, and the check `IsPlayerSerialization8MissingFields`.
- Config switches `FlatBufferConfig.UseDirectPlayerSerialization8` and
  `UseSparseRotationForPlayerSerialization8`.
- Two pose codecs, `QuantizedPose` and `DirectQuantizedPose`, both `PoseCodec<T>`, and
  `IPoseRecorder.UseDirectPoseCodec`
  [confirmed: https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Pose/Pose.cs].

The captured event 12 is the *direct* player encoding [capture]. The FlatBuffers8
`PoseRecorder` table is the other form of the same pose.

What goes into a packet [disasm 2026.4.1: @0xb56fe78]:
- The root transform is written when the physics object reports a change, or when a full
  packet is forced.
- A full packet is forced on every send during the first 10 seconds after the first encode.
  After that it is forced on every 50th encode (`ForcePlayerSyncEveryN`).
- This matches the capture: a 136-byte packet with a transform early in the session, a
  122-byte packet without one later.

Header sizes [decomp 2026.4.1: consts of the serializer interface]: `HeaderLength8` = 8
(view id, time) and `HeaderLength32` = 10 (view id, time, bunch index, bunch count). Event
12 is the exception and has only the time [disasm 2026.4.1: sender @0x16910a8]. The
"8-byte header" that VoxTrace reports for event 13 (photon §6.4) is therefore 10 bytes; the
captured `00 01` after it is bunch 0 of 1 [capture].

### 1.4 Root transform: `SyncPhysics`

FlatBuffers8 types [confirmed:
https://github.com/dwgx/vrchat-il2cpp-re/tree/HEAD/output/src/VRC/Core/Networking/FlatBuffers/FlatBuffers8 (S.cs)]:

```
struct SyncPhysicsData               { Flags; Position; Rotation }
struct SyncPhysicsDataSparseRotation { Flags; Position; RotationAroundY }
```

`SyncPhysicsCodec` has `Encode`, `EncodeSparseRotation`, `GetAngleAroundY`, `Decode`,
`DecodeSparseRotation`, buffers `positionBuffer`, `rotationBuffer`,
`sparseRotationBuffer`, and constants `TwoPi`, `InvTwoPi` [confirmed: dwgx Networking.cs].
So the "sparse rotation" form sends the root rotation as a single yaw angle instead of a
quaternion. The yaw has 10 bits: 8 in the struct and 2 in the event 12 flag byte. A full
turn is 1023 steps [disasm 2026.4.1: encode @0xb579aa0, decode @0xb57a8e8]. The structs are
14 and 18 bytes: flags, three `f32` for the position, then the yaw byte or a 5-byte
quaternion [decomp 2026.4.1: DirectPlayerPose consts]. The desktop client uses the sparse
form [capture].

Decoded value type `PositionEvent : TweenableValue` has `_flags`, `Velocity`, `Position`,
`Rotation`, `WasSleeping`, `HasValue`, `OwnerID`, `_discontinuity`, with flag accessors
`IsKinematic`, `UseGravity`, `HeldInHand`, `DiscontinuityCounter` and methods
`Interpolate`, `Extrapolate`, `IsDiscontinuousWith` [confirmed: dwgx Networking.cs].
Notes:
- `Velocity` is a field of the decoded event, but the FlatBuffers struct has only
  `Flags/Position/Rotation`. Velocity is therefore probably derived on the receiver from
  successive samples, not sent [uncertain]. The one velocity-like value that is in the
  pose payload is `AngVelocity` (§1.5), a single yaw rate.
- `DiscontinuityCounter` is the top 4 bits of the physics flags. A changed counter marks the
  sample as discontinuous, which tells a teleport apart from fast motion [disasm 2026.4.1:
  @0xb578ff8]. That the receiver then snaps is [uncertain].
- The root position is three full `f32` (12 bytes) [decomp 2026.4.1:
  FlatBuffers8.Vector3Bytes; capture].

### 1.5 Pose payload: field inventory

FlatBuffers8 table `PoseRecorder` [confirmed for names and order: dwgx FlatBuffers8/P.cs;
types and slots 0 to 4: disasm 2026.4.1, PoseRecorder accessors]. The direct event 12 form
carries the same fields:

| Slot | Field | Type (from accessor shape) | Decoded `PoseEvent` field |
|---|---|---|---|
| 0 | `Contents` | `u16` bitmask: which parts are present | `_poseContents` (`Contains/Add/Remove/CountOnes`) |
| 1 | `MotionFlags` | `u8` | `motionFlags` → bit 0 `IsImmobilized`, 1 `IsLocomoting`, 2 `IsSeated`, 3 `InVehicle`, 4 `IsGrounded`, 5 `IsAFK`, 6 `InStation` |
| 2 | `ExtraFlags` | `u8` | `miscFlags` → bits 0 to 3 IK mode (3 ThreePoint, 4 FourPoint, 5 FivePoint, 6 SixPoint), 5 a voice setting [uncertain: which], 6 `IsMutingSelf`, 7 `IsOwnerIKDisabled` |
| 3 | `StandingHeight` | `u8`, value / 255 | `standingHeight` |
| 4 | `AngVelocity` | `u8` holding an `i8` | `angVelocityY` = value × 8 |
| 5 | `Gestures` | struct `PoseHandGestures { HandGestureLeft; HandGestureRight }` | `handGestureLeft/Right`, `handGestureIndexLeft/Right`, `handGestureWeightLeft/Right` |
| 6 | `Fingers` | struct `PoseFingerData { FingerStretch[]; FingerSpread[] }` | `fingerStretch`, `fingerSpread` |
| 7 | `PoseType` | union tag | |
| 8 | `Pose` | union `PosePositionData`; only member seen: `PoseMuscleData { BodyRotation; HipPosition; Muscles[] }` | `bodyRotation`, `hipPosition`, `muscles` |
| 9 | `Puppet` | struct `PuppetData { Channels[] }` | `puppetValues`, `puppetIsFloat` |
| 10 | `EyeLookTargetPosition` | struct | `eyeTargetRelativePosition01` |
| 11 | `EyeClosedAmount` | `u8`, value / 255 | `eyeClosedAmount` |
| 12 | `SpineLengthFactor` | half float | `spineLengthFactor` |
| 13 | `FaceTrackedVisemes` | struct `FaceTrackedVisemeData { FaceTrackedVisemeValues[] }` | `faceTrackedVisemes` |

`PoseEvent` also has `leftHandPosition/Rotation`, `rightHandPosition/Rotation`,
`headPosition/Rotation`, `leftFootPosition/Rotation`, `rightFootPosition/Rotation`,
`hipPosition/Rotation` [confirmed: dwgx Pose/Pose.cs]. None of the head/hand/foot fields
has a counterpart in `PoseRecorder`. So **raw tracker targets are not on the wire**: the
sender solves IK locally and sends the resulting *humanoid muscle pose* (body rotation,
hip position, muscle array, plus finger stretch/spread). The six end-effector fields are
probably filled on the receiver from the posed skeleton, or used only locally
[uncertain]. This matches the 2021 description of event 7 as carrying "Muscles"
[confirmed: OptoCloud README], and the SDK statement that remote
`GetTrackingData(Head/LeftHand/RightHand)` returns the *bone* transforms, not tracker data
[confirmed: https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/players/player-positions.md].

`VRC.Core.Networking.Pose.Configuration` [decomp 2026.4.1; disasm 2026.4.1: .cctor
@0xb613924]: `MuscleCount` 95, `MuscleUsedCount` 49, `MUSCLE_FLAGS` 256,
`FIRST_FINGER_MUSCLE` 55, `FRAME_BUFFER_BONES` 20, `VISEME_COUNT` 15, `PUPPET_FLAGS` 1024.
- The 49 sent muscles are Unity indices 0 to 14 and 21 to 54 (§3.3). Eyes and jaw (15 to 20)
  are left out. Finger muscles (55 to 94) are replaced by the 20-byte
  `FingerStretch`/`FingerSpread` block.
- The finger block runs thumb, index, middle, ring, little for the left hand and then the right.
  Stretch is the mean of three finger muscles, scaled by 1/5; spread is scaled by 1/2 [disasm
  2026.4.1: @0x1c1c684]. Formulas:
  [`VrcMoveFingerData`](vrchat-movement-avatars.md).
- `MUSCLE_FLAGS` and `PUPPET_FLAGS` are bits of `Contents`, not delta masks. The direct form
  always sends all 49 muscles.

Hand gesture values are the documented `GestureLeft/Right` indices: 0 Neutral, 1 Fist,
2 HandOpen, 3 FingerPoint, 4 Victory, 5 RockNRoll, 6 HandGun, 7 ThumbsUp [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/avatars/animator-parameters/index.md].
On the wire one byte per hand holds the index in bits 0 to 2 and the weight in bits 3 to 7,
where 31 is full weight [disasm 2026.4.1: PoseEvent.DecodeGestureFromNetwork @0xb61603c].

### 1.6 Quantisers available to the client

`VRC.Core.Networking.QuantizedSerialization` [confirmed: dwgx Networking.cs]:

| Family | Methods | Constant |
|---|---|---|
| None (raw `f32`) | `Serialize{Vector3,Quaternion,Floats}AsNone` | |
| IEEE half float (16 bit) | `Serialize{Vector,Quaternion,Float,Floats}AsHalfFloat`; `NumericExtensions.FloatToHalf/HalfToFloat` | |
| 12-bit, range 0..1 | `...AsZeroToOneTwelveBitFloat`, `FloatToTwelveBit/TwelveBitToFloat` | `twelveBitFloatFactor` |
| 10-bit, range 0..1 | `...AsZeroToOneTenBitFloat`, `FloatToTenBit/TenBitToFloat` | `tenBitToFloatFactor` |
| 8-bit, range 0..1 | `...AsZeroToOneEightBitFloat`, `FloatToEightBit/EightBitToFloat` | `eightBitFloatFactor` |
| Special | `ConvertPuppetFloatToByte`, `ConvertAngularVelocityFloatToByte` | |

Also `IdentityQuaternion8`, `IdentityQuaternion32`, tolerances `MinimumFloatTolerance`,
`MinimumRotationTolerance`, `MinimumVectorTolerance` (a value is not re-sent if it moved
less than the tolerance [uncertain]), and FlatBuffers8 wrapper structs `Vector3Half`,
`Vector3TenBit`, `Vector3Bytes`, `QuaternionHalf`, `QuaternionTenBit`, `FloatHalf`, each a
struct with one fixed-length `Data[]` array [confirmed: dwgx FlatBuffers8 Q.cs, V.cs,
F.cs].

Which field uses which form [disasm 2026.4.1; addresses in the formats page]:

| Field | Form |
|---|---|
| Root position | 3 × `f32` |
| Root rotation | 10-bit yaw, or 4 × 10-bit quaternion |
| Body rotation | 4 × 10-bit quaternion |
| Hip position, 49 muscles, spine length factor | half float |
| Eye target | 3 × 10 bits, 0..1 |
| Finger stretch and spread, visemes | 8 bits, 0..1 |
| Angular velocity | `i8` × 8 |
| Puppet channels | avatar parameter coding, up to 8 bits |

The factors are 1023, 4095 and 255. Encoding truncates. Quaternion components are mapped
with `(c + 1) * 0.5`; it is 4 × 10 bits, not smallest-three. Bits are packed least
significant first.

Related, and confirmed from official docs: synced avatar `float` parameters are 8 bits by
default, "signed fixed-point", precision `1/127`, exact for −1, 0 and 1; `int` is 0–255;
total custom parameter budget 256 bits [confirmed: animator-parameters/index.md]. That is
the encoding behind `ConvertPuppetFloatToByte` and the event 13 payload [disasm 2026.4.1:
@0xb581490, @0x20a2fa8].

**Event 13, avatar parameters.** Parameters live in a 256-bit block. Each has a fixed bit
offset and width, given by `syncedExpressionParameterMap` in the avatar record (§2.2). The
event sends a 4-byte mask and only the bytes of the block that are not zero. It also sends which parameter each of the eight puppet channels of event 12
drives, and a 16-bit check value (Fletcher-16 of the avatar id). A receiver ignores the values while its loaded avatar gives
a different check value [disasm 2026.4.1: AvatarVariablesController @0x20a53b4, @0x20a66b0,
@0x20a3b54]. Layout:
[`VrcMoveSyncPlayable`](vrchat-movement-avatars.md).

Avatar scale is "synchronized for each player as eye height, quantized to 3 decimal
points" [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/avatars/avatar-scaling.md],
which explains the player property `avatarEyeHeight = 880 (Int32)` as **millimetres**
(0.880 m) and resolves the unit TODO in photon §4.1 [uncertain: inference, but the two
sources fit exactly].

### 1.7 Generic object container (events 7, 9 to 11, 13 to 17, 61)

```
table SerializedObjects       { ObjectsType:[ubyte]; Objects:[SerializedType] }   // vector of unions
table SparseSerializedObjects { Objects; Bitmap:[ubyte] }
FlatBuffers8  SerializedType { SyncPhysicsData = 1, DestructiblePlayer = 3, SyncVideoPlayer = 4,
                               SyncVideoStream = 5, SyncAnim = 6, DataStorage = 7,
                               PoseRecorder = 8, Udon = 9, ObjectPool = 10 }
FlatBuffers32 SerializedType { SyncPlayable = 7, DataStorage = 8, Udon = 9, ObjectPool = 10,
                               PlayerStationStateData = 11, PhysBoneRecorder = 12, PlayerData = 13 }
```
[decomp 2026.4.1: FlatBuffers8/SerializedType.cs, FlatBuffers32/SerializedType.cs]. The
client does not send `ObjectsType`; the receiver knows the types from the serializers on the
view [disasm 2026.4.1: @0xb571b58; capture: events 13 and 17]. `PoseRecorder` is a
member, so a pose can also travel inside a generic bunch; that is the non-direct path.
`ValidateVersion` + `GetRootAs…` + `Finish…Buffer` exist for `SerializedObjects`,
`SparseSerializedObjects`, `PoseRecorder` and `SyncAnim`, so each can be a FlatBuffers
root. `DecodeParameters8` carries `Objects`, `ObjectIndex`, `SendTime`,
`SerializationRecovery` [confirmed: dwgx Networking.cs].

### 1.8 View ids, channels, rates

View ids:
- CURRENT: `actorNr * 100000 + n`. A retail event 202 of actor 1 carries view ids 100001 to
  100004 [capture]. `+1` is the main view (root and pose), `+2` voice, `+3` player state and `+4`
  avatar parameters [disasm 2026.4.1: player prefab, @0x14527e4]. Views 3 and 4 use event 13.
- HIST-2021: the same rule; `…00001` VRCPlayer, `…00002` USpeak, `…00003`
  PlayableController, `…00004` BigData [confirmed: photon §6.11]. A 2020s server
  emulator plugin still enforces `mainViewId == actorNr*100000 + 1` and allows only
  `+1..+4` in the 202 payload, and strips keys 1 and 2 (position, rotation) before
  caching it [confirmed:
  https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/Services/InstantiationService.cs].
  That is an emulator of an older protocol generation, not the live server.
- CURRENT: event 12 has no view id. Event 7 used as a movement channel uses a view id
  "derived from their player id" [confirmed: Both.md]. Spawned-object ids such as
  `6710007` and `77110005` are "built from the owning player's id plus an index"
  [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Event74.md].
  They fit the same multiplier (actors 67 and 771).

Channels: `VRC.Networking.VRCPhotonEventSequence` defines ranges
`InterestRequestChannel`, `UdonSerializationDataChannelStart..End`,
`PlayerSerializationDataChannelStart..End`, `UnreliableSerializationDataChannelStart..End`,
`ReliableSerializationDataChannelStart..End`, `ChannelCount`, and round-robin cursors
`sNextPlayerSerializationChannel` etc. [confirmed:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Networking/Networking.cs].
So player serialization uses a *range* of Photon channels in rotation, not one channel
[decomp 2026.4.1: channel constants; disasm 2026.4.1: allocators @0xb569b78, @0xb569d40,
@0xb569ddc, @0xb569fa0]:

| Channels | Use |
|---|---|
| 0 | most small events; interest requests (event 8) use channel 24 |
| 25 to 49 | Udon serialization, manual sync |
| 50 to 99 | player serialization |
| 100 to 200 | other unreliable serialization |
| 201 to 253 | other reliable serialization |
| 254 | channel count |

`DirectPlayerPose.ChannelForActor` maps an actor to `50 + actor % 50` [disasm 2026.4.1:
@0xb61490c]. Send options [disasm 2026.4.1: @0x16910a8]: manual-sync objects go out
`Reliable`, everything else `UnreliableUnsequenced`. Encryption is on.

Rates:
- "IK" sync type: "updates continuously every 0.1 seconds (10 updates per second), and
  interpolates float values locally for remote users". "Playable" sync: every 0.1 to 1 s
  as needed [confirmed: animator-parameters/index.md]. 10 Hz is the documented nominal
  rate for the pose stream.
- A capture measured event 13 at roughly 20 Hz [confirmed: VoxTrace PHOTON.md §4]. The
  second figure matches the client: this view uses the 50 ms Minimum interval [disasm 2026.4.1:
  @0x1689a90].
- `NetworkUpdateRates` has `UpdateRateMSMinimum`, `UpdateRateMSNormal`,
  `UpdateRateMSDesktop`, `UpdateRateMSMaximum`, `UpdateRateMSUdonManual` [confirmed: dwgx
  Networking.cs]. Built-in defaults of 2026.4.1, in ms: UdonManual 50, Minimum 50,
  Normal 200, Desktop 200, Mobile 200, VR 50, Maximum 2000 [disasm 2026.4.1: @0xb56a18c].
  `GET /config` can replace each one through `updateRateMsUdonManual`, `…Minimum`,
  `…Normal`, `…Desktop`, `…Mobile`, `…VR` and `…Maximum` [disasm 2026.4.1: @0x214fc64].
  The serializer loop runs at most once per Minimum interval [disasm 2026.4.1: @0x1692a70].
  For event 12 the interval is `VR` for a VR user, `Mobile` on a mobile client and `Desktop`
  otherwise, and at most 100 ms on desktop while face tracking runs [disasm 2026.4.1: @0x1689a90].
  So the default is 5 Hz on desktop and mobile and 20 Hz in VR. Full rules:
  [send rate](vrchat-movement-avatars.md).
- HIST: SDK2 `VRC_SceneDescriptor.UpdateTimeInMS`, `[Range(33,150)]`, default 33
  [confirmed:
  https://github.com/ZettaiVR/VRC2CVR/blob/HEAD/Sources/VRCSDK2/VRC_SceneDescriptor.cs].
  The field is gone from the current descriptor (§4.2).
- The rate is scaled per receiver by interest: `FlatBufferConfig` has `DistanceClose`,
  `DistanceFar`, `DistanceFactor`, `NotVisibleFactor`, `PlayerOrderFactor`,
  `PlayerOrderBucketSize`, `SlowUpdateFactorThreadhold`, `InterestRequestTimeLimit`,
  `ForcedInterestUpdateTimeLimit` [confirmed: dwgx Networking.cs]. Built-in defaults:
  DistanceClose 2, DistanceFar 80, DistanceFactor 100, NotVisibleFactor 100,
  PlayerOrderFactor 55, PlayerOrderBucketSize 5, slow-update threshold 25, view segment
  length 5, maximum bunch size 247, maximum direct player content 384 [disasm 2026.4.1:
  @0xb56b0d8]. Remote config key `events` can replace them. Far or invisible
  players are updated less often [uncertain: inferred from names]. A player with no entry
  in the event 8 interest table is not serialized to you at all [confirmed: OpRaise.md].
- Playback: `TweenableValue` keeps `_time`, `Delta` and four samples `A, B, C, D` with
  `Tween/Interpolate/Extrapolate` [confirmed:
  https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Tween/Tween.cs].
  Four samples implies cubic (Catmull-Rom/Hermite style) interpolation over a delay
  buffer [uncertain].

### 1.9 Hex test vectors

Captured event 12 packets (136 and 122 bytes), an event 13 header and an event 17 are decoded
field by field in
[`vrchat-movement.md`](vrchat-movement-avatars.md). Public sources have no
event 12 dump. Other vectors that bear on player-space transforms:

Event 74 portal, keys 4 (position) and 5 (rotation), each `byte[12]` = 3 × `f32` LE
[confirmed: OpRaise.md; decoded here]:

| Bytes | Decodes to |
|---|---|
| `06 C2 26 42 00 80 ED BA 4B 98 58 C2` | position (41.689476, −0.0018119812, −54.148724) |
| `00 00 00 00 64 00 AC 42 00 00 00 00` | rotation as **Euler degrees** (0, 86.00076, 0) |
| `E7 95 46 C1 4F 81 88 41 83 0E E5 41` | sticker position (−12.411597, 17.063139, 28.632086) |
| `56 E0 6C 42 1D 0B DF 3A 66 D8 AF 42` | sticker Euler (59.219078, 0.0017016862, 87.92265) |
| `2D 4C 13 42 60 A8 88 3F 48 62 64 C2` | sticker position (36.82439, 1.0676384, −57.095978) |
| `5F 14 08 BA 8E FF 33 43 7F 5F 08 3B` | sticker Euler (−0.00051910238, 179.99826, 0.0020808873) |

These fix two conventions: positions are Unity world space (left-handed, Y up, metres) as
raw `f32` LE, and a 12-byte rotation is Euler angles in degrees, not a quaternion.

Player properties (op 226 param 249) [confirmed: Operations.md; encodings derived]:
`avatarEyeHeight = 880` → `i32 LE 70 03 00 00`; `avatarHipHeight = 0.5976793` →
`f32 LE 83 01 19 3F`. (Inside Photon these travel big-endian in Protocol 1.8 typed
values; the LE bytes are for comparison with VRChat `byte[]` blobs only.)

Derived reference vectors for the quantiser primitives. These are standard encodings, not
captured data, and only apply where a field actually uses that family:

| Value | IEEE half, LE bytes |
|---|---|
| 1.0 | `00 3C` |
| −1.0 | `00 BC` |
| 0.5 | `00 38` |
| 1.6 | `66 3E` (decodes to 1.5996094) |
| −2.0 | `00 C0` |
| 0.0 | `00 00` |

### 1.10 Consequences and open questions

- A remote player can be placed from event 12 alone: the root transform needs no avatar data.
  The pose needs the avatar's humanoid rig (§3).
- A packet without a root transform is normal. Keep the last one.
- Puppet channels in event 12 need the event 13 state and the avatar's parameter map.
- A client that never raises event 12 is simply a player with no transform updates.
  A guessed layout would put malformed pose data in front of other clients, which is
  exactly the "bytes that break the avatar" class of problem Both.md describes for event
  7.
- Still open: the inside of the face-tracking section, the low 6 bits of `ExtraFlags`, the
  finger order, and a capture that shows fingers, gestures or eyes.

---

## 2. Avatar identity for a remote player

### 2.1 Carried in Photon player properties, filled in by the server

A remote player's avatar is announced through string-keyed **actor custom properties**:
`avatarDict` (current avatar) and `favatarDict` (fallback avatar), alongside `user`
[confirmed: VoxTrace PHOTON.md §4; https://github.com/vrcx-team/VRCX/blob/HEAD/src/stores/photon.js].
They arrive in:
- the JoinGame (op 226) response actor list,
- event 255 Join, parameter 249,
- event 253 PropertiesChanged, parameter 251 (`actorNr → properties`),
- event 42, whose payload VRCX reads the same way (`user42.avatarDict`, `user42.user`)
  [confirmed: VRCX photon.js].

The joining client does **not** send them. It sends only the small settings table (photon
§4.1). The server injects the user and avatar records. Two independent server emulators
show the mechanism: on join the Photon server plugin validates the join token against the
API and gets back `{ time, valid, ip, user, avatarDict, favatarDict, worldCapacity,
worldAuthor, instanceCreator }`, then writes `user`, `avatarDict`, `favatarDict` into the
actor's properties and rejects client attempts to set protected keys [confirmed:
https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/Services/PropertyService.cs;
https://github.com/CyberFlameGO/shoya-go/blob/master/models/photon.go]. Both are
re-implementations of an older protocol generation, so key names are trustworthy and
exact current field sets are not [uncertain].

### 2.2 `avatarDict` contents

It is the API avatar object, trimmed.

| Field | Meaning | Source |
|---|---|---|
| `id` | `avtr_<uuid>`: the avatar identity | VRCX `parsePhotonAvatar`; Kumo; shoya |
| `name`, `description`, `authorId`, `authorName`, `imageUrl`, `thumbnailImageUrl`, `releaseStatus`, `tags` | display metadata | VRCX `parsePhotonAvatar` |
| `version` (int), `updated_at`, `featured`, `assetUrl` | legacy top-level asset pointer and version | Kumo `ToAvatarProperties`; shoya `PhotonPropAvatarDict` |
| `unityPackages[]` | per-platform bundles, see below | VoxTrace; Kumo; shoya |
| `syncedExpressionParameterMap` | parameter name → `{ bitOffset: u8, bitWidth: u8, isSigned: bool }` and a value type. Gives the bit position of each parameter in event 13 (§1.6) | VoxTrace; [decomp 2026.4.1: VRC.Core.ApiAvatar.SyncedParameterLayout; disasm 2026.4.1: @0x20a42b4] |

`unityPackages[]` entry as seen in current captures: `assetUrl`, `unityVersion`,
`unitySortNumber`, `assetVersion`, `platform`, `variant`, `scanStatus`,
`performanceRating` [confirmed: VoxTrace PHOTON.md §4]. Older form: `id`, `assetUrl`,
`assetUrlObject`, `created_at`, `platform`, `pluginUrl`, `pluginUrlObject`,
`unityVersion`, `unitySortNumber` [confirmed: Kumo `ToUnityPackage`]. API schema for the
same object, with `platform` "normally `android`, `ios`, `standalonewindows`" and
`unitySortNumber` example `20180414000` [confirmed:
https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/UnityPackage.yaml;
https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/Platform.yaml].

Related top-level properties: `platform`, `inVRMode`, `avatarEyeHeight` (i32, mm — §1.6),
`avatarHipHeight` (f32, metres [uncertain]), `useImpostorAsFallback` [confirmed: photon
§4.1–4.2 sources]. `user.currentAvatarImageUrl` / `currentAvatarThumbnailImageUrl` are
the thumbnail to show while the bundle loads. The client sends `useImpostorAsFallback`
(default `false`) with two newer keys, `faceTrackingVersion` (Int, 1) and `modTag` (Bool,
`false`) [capture; `formats/vrchat-events.md`, `VrcPlayerPropertiesSent`]. Because every
client sends `modTag`, its presence says nothing about a player. `user.allowAvatarCopying` is a cloning
permission and irrelevant to rendering.

Private avatars: for a non-public avatar the `assetUrl` alone is not sufficient and a
separate per-file token arrives by event 73 [confirmed: OnEvent.md]. That token flow is
out of scope here; `favatarDict` carries the fallback avatar.

### 2.3 Avatar change

- "There is no dedicated 'avatar changed' event", but event 42 "tends to show up around an
  avatar switch" [confirmed:
  https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md].
- VRCX detects a change purely by comparing `avatarDict.id` with the last id it saw for
  that `user.id`, each time properties arrive (JoinGame response, 253, 255, 42)
  [confirmed: VRCX photon.js `parsePhotonAvatarChange`].
- Mechanism, best reconstruction: the switching client calls the API
  (`PUT /avatars/{avatarId}/select`, vrchat-api §3.4), then raises event 40, a `short`
  bitmask with bit 0 = Avatar, bit 1 = Fallback_Avatar (photon §6.9). The server re-reads
  the user record from the API, rewrites the actor properties and broadcasts them. In the
  emulator this is `SetProperties(actor, prepared)` followed by a broadcast of event 42
  wrapped as `{245: properties, 254: actorNr}` [confirmed for the emulator:
  https://github.com/ehkogh/Kumo/blob/HEAD/src/Kumo.Plugin/Services/ProfileRefreshService.cs;
  uncertain for the live service].
- Not a change of identity: the RPC `ReloadAvatarNetworkedRPC` on event 6 means "reload
  the same avatar"; VRCX labels it `AvatarReset` [confirmed: VRCX photon.js].
- `avatarEyeHeight` / `avatarHipHeight` change on their own when the player rescales
  (§1.6), without an avatar change.

An avatar change is therefore visible as a change of `avatarDict.id` **or** of the selected
package's `assetUrl` (the same id can be re-uploaded with a new file version) [uncertain].

### 2.4 How the bundle is fetched

1. Pick the package. VRCX's rule for locating the client's cached copy, which mirrors what
   the client loaded: walk `unityPackages` from last to first; skip entries whose
   `variant` is set and is not `security`; take the first with
   `platform == "standalonewindows"` whose `unitySortNumber` is acceptable for the
   client's Unity version (`sdkUnityVersion` from `GET /config`); fall back to the
   top-level `assetUrl` [confirmed:
   https://github.com/vrcx-team/VRCX/blob/master/src/coordinators/cacheCoordinator.js
   `checkVRChatCache`; https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/avatar.js
   `compareUnityVersion`]. `unitySortNumber` packs the version as
   `YYYY MM PP 0 t 0` digits: `2022.3.6f1` → `20220306000`, `5.3.4p1` → `50304010`
   [confirmed: comments in `compareUnityVersion`]. A package is acceptable when
   `unitySortNumber <= ` the client's own number, i.e. not built with a newer Unity than
   the client [confirmed: same function].
   Other `variant` values exist (`standard`, `impostor`-style entries carry `impostorUrl`)
   [uncertain: values not enumerated in any source]. The SDK builds bundles with
   Unity `2022.3.22f1`, while the retail client itself runs Unity `6000.0.67f1`
   ([capture](runtime-capture-2026-12-04.md)). So the SDK version is not the client version.
   [SDK version confirmed:
   https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/sdk/upgrade/current-unity-version.md].
2. Parse the URL. `assetUrl` has the shape
   `https://api.vrchat.cloud/api/1/file/file_<uuid>/<version>/file`, optionally with a
   query `?v=<variantVersion>`. VRCX extracts the file id with `/file_[0-9A-Za-z-]+/`,
   the version with `/\/file_[0-9A-Za-z-]+\/([0-9]+)/`, and the variant version from the
   `v` query parameter, default 0 [confirmed:
   https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/fileUtils.js].
3. Download. `GET` that URL with the session cookie (`auth=…`). The spec documents
   `GET /file/{fileId}/{versionId}` ("Download File Version") and metadata at
   `GET /file/{fileId}`; the trailing `/file` form is the one used in `assetUrl`
   [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/files.yaml].
   Whether the response is a redirect to a CDN host, and which hosts, is not in any
   source read here. TODO (same gap as vrchat-api §3.6). Follow redirects, but only to
   hosts in `/config` → `whiteListedAssetUrls` (vrchat-api §3.7).
4. If the authoritative record is wanted (for example the Photon copy is stale or lacks
   fields), `GET /avatars/{avatarId}` returns the full `Avatar` with `unityPackages[]`
   [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/Avatar.yaml].
   It fails for private avatars the caller cannot see; treat that as "use fallback".
5. The payload is a UnityFS AssetBundle (`.vrca`), decoded per `unity-assetbundle.md`.

Client cache naming, useful for recognising an already-downloaded bundle: a cached bundle is at
`<cache root>/dir1/dir2/__data`, where `dir1` comes from a SHA-256 of the file id and variant and
`dir2` holds the variant and file versions. The rule, test vectors and the points where it differs
from VRCX's version are in [local files, section 4](../client/local-files.md#4-caches).

---

## 3. Humanoid rig essentials for posing from the pose stream

### 3.1 What is in the avatar bundle

- A prefab root `GameObject` with an `Animator` (class 95) whose `m_Avatar` is a
  `PPtr<Avatar>` (class 90), `SkinnedMeshRenderer`s (137) with `m_Bones` parallel to
  `Mesh.m_BindPose` (unity-assetbundle §6), and a `MonoBehaviour` (114) for
  `VRCAvatarDescriptor`.
- `VRCAvatarDescriptor` serialized fields, in order, from an SDK3 prefab: `Name`,
  `ViewPosition` (Vector3), `Animations`, `ScaleIPD`, `lipSync`, `lipSyncJawBone`,
  `lipSyncJawClosed`, `lipSyncJawOpen`, `VisemeSkinnedMesh`, `MouthOpenBlendShapeName`,
  `VisemeBlendShapes`, `unityVersion`, `portraitCameraPositionOffset`,
  `portraitCameraRotationOffset`, `networkIDs`, `customExpressions`, `expressionsMenu`,
  `expressionParameters`, `enableEyeLook`, `customEyeLookSettings`,
  `customizeAnimationLayers`, `baseAnimationLayers`, `specialAnimationLayers`,
  `AnimationPreset`, `animationHashSet`, `autoFootsteps`, `autoLocomotion`,
  `collider_head`, `collider_torso`, `collider_footR/L`, `collider_handR/L`,
  `collider_finger{Index,Middle,Ring,Little}{L,R}` [confirmed:
  https://github.com/bdunderscore/modular-avatar/blob/HEAD/UnitTests~/_CommonAssets/MinimalAvatarVRC.prefab].
  Read it through the type tree. For rendering only `ViewPosition` matters: its `y` is the
  "prefab eye height" [confirmed: avatar-scaling.md].
- Scale: `avatarScale = targetEyeHeight / prefabEyeHeight`, applied as the root
  transform's `localScale`; Udon supports a target eye height of 0.1–100 m and the menu allows
  0.2–5 m [confirmed: avatar-scaling.md]. The full limits are in
  [avatar rendering](../content/avatar-rendering.md#scale-and-eye-height). With §1.6:
  `scale = (avatarEyeHeight / 1000) / ViewPosition.y` [uncertain: depends on the mm
  reading].

### 3.2 The `Avatar` asset (class 90)

Layout as read by AssetStudio for Unity ≥ 2018.2, in order [confirmed:
https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/Classes/Avatar.cs]:

```
Avatar : NamedObject
  u32 m_AvatarSize
  AvatarConstant m_Avatar
    Skeleton     m_AvatarSkeleton        { Node[] {i32 parentId, i32 axesId}; u32[] m_ID; Axes[] m_AxesArray }
    SkeletonPose m_AvatarSkeletonPose    { xform[] m_X }      // xform = t (vec3), q (vec4), s (vec3)
    SkeletonPose m_DefaultPose
    u32[]        m_SkeletonNameIDArray
    Human        m_Human
      xform        m_RootX
      Skeleton     m_Skeleton            // the humanoid sub-skeleton
      SkeletonPose m_SkeletonPose        // its reference (T-pose) local transforms
      Hand         m_LeftHand, m_RightHand   { i32[] m_HandBoneIndex }   // 15 each
      i32[]        m_HumanBoneIndex      // human bone slot -> index into m_Human.m_Skeleton, -1 if unmapped
      f32[]        m_HumanBoneMass
      f32 m_Scale, m_ArmTwist, m_ForeArmTwist, m_UpperLegTwist, m_LegTwist,
          m_ArmStretch, m_LegStretch, m_FeetSpacing
      bool m_HasLeftHand, m_HasRightHand, m_HasTDoF
    i32[] m_HumanSkeletonIndexArray         // human skeleton node -> avatar skeleton node
    i32[] m_HumanSkeletonReverseIndexArray
    i32   m_RootMotionBoneIndex; xform m_RootMotionBoneX; Skeleton/Pose/i32[] root-motion data
  map<u32, string> m_TOS                    // CRC32(path) -> transform path below the Animator
Axes { vec4 m_PreQ; vec4 m_PostQ; vec3 m_Sgn; Limit { vec3 m_Min; vec3 m_Max }; f32 m_Length; u32 m_Type }
```

The exact field list should be taken from the bundle's type tree where present; the list
above is the fallback and the cross-check (unity-assetbundle §4). `m_Skeleton.m_ID[i]` is
the CRC32 of the transform path; `m_TOS` turns it back into a path, which resolves to a
`Transform` under the Animator's GameObject.

### 3.3 Bones and muscles

`HumanBodyBones` (public enum; same values in the client [decomp 2026.4.1:
UnityEngine.HumanBodyBones]) [confirmed:
https://github.com/Unity-Technologies/UnityCsReference/blob/2022.3/Modules/Animation/ScriptBindings/Avatar.bindings.cs]:

```
0 Hips            1 LeftUpperLeg   2 RightUpperLeg  3 LeftLowerLeg   4 RightLowerLeg
5 LeftFoot        6 RightFoot      7 Spine          8 Chest          9 Neck
10 Head           11 LeftShoulder  12 RightShoulder 13 LeftUpperArm  14 RightUpperArm
15 LeftLowerArm   16 RightLowerArm 17 LeftHand      18 RightHand     19 LeftToes
20 RightToes      21 LeftEye       22 RightEye      23 Jaw
24..38 Left  Thumb/Index/Middle/Ring/Little × Proximal/Intermediate/Distal
39..53 Right Thumb/Index/Middle/Ring/Little × Proximal/Intermediate/Distal
54 UpperChest     55 LastBone
```

The native (serialized) human-bone order is **not** this enum: the bindings convert with
`GetBoneIndexFromMono/ToMono`, which the client also has as native calls [decomp 2026.4.1:
UnityEngine.HumanTrait] [confirmed:
https://github.com/Unity-Technologies/UnityCsReference/blob/2022.3/Modules/Animation/ScriptBindings/HumanTrait.bindings.cs].
The native body order is the same list with `UpperChest` inserted at 9: 0–8 as above, 9 UpperChest,
10 Neck, 11 Head, 12/13 Shoulders, 14/15 UpperArms, 16/17 LowerArms, 18/19 Hands, 20/21 Toes,
22/23 Eyes, 24 Jaw (left before right). `m_HumanBoneIndex` has 25 entries; −1 means absent. Fingers are in
`m_LeftHand`/`m_RightHand.m_HandBoneIndex`, 15 each: Thumb, Index, Middle, Ring, Little × Proximal,
Intermediate, Distal [confirmed: the 17 humanoid Avatar assets in the 6000.0.67f1-DWR client files,
names resolved through `m_TOS`].

The muscle limits are `m_AxesArray[].m_Limit.m_Min/m_Max`, in radians. All 17 assets hold the same values.
In degrees, where `±n` means −n to n:

| Bone | x | y | z |
|---|---|---|---|
| Hips, Spine, Chest, Neck, Head | ±40 | ±40 | ±40 |
| UpperChest | ±20 | ±20 | ±20 |
| UpperLeg | ±60 | ±60 | −90 to 50 |
| LowerLeg, LowerArm | ±90 | 0 | ±80 |
| Foot | 0 | ±30 | ±50 |
| Toes | 0 | 0 | ±50 |
| Shoulder | 0 | ±15 | −15 to 30 |
| UpperArm | ±90 | ±100 | −60 to 100 |
| Hand | 0 | ±40 | ±80 |
| Eye | 0 | ±20 | −10 to 15 |
| Jaw | 0 | ±10 | ±10 |
| Thumb proximal | 0 | ±25 | ±20 |
| Thumb intermediate, distal | 0 | 0 | −40 to 35 |
| Index, Little proximal | 0 | ±20 | ±50 |
| Middle, Ring proximal | 0 | ±7.5 | ±50 |
| Other finger intermediate, distal | 0 | 0 | ±45 |

x is the roll axis, y the second muscle and z the first [uncertain: inferred by matching limits to muscle names].

Muscles: `HumanTrait.MuscleCount` = 95 = `Dof.LastDof`, in this order [confirmed:
Avatar.bindings.cs enums `BodyDof`, `HeadDof`, `LegDof`, `ArmDof`, `FingerDof`, `Dof`]:

| Index | Group | Members in order |
|---|---|---|
| 0–8 | Body | Spine FrontBack, LeftRight, RollLeftRight; Chest ×3; UpperChest ×3 |
| 9–20 | Head | Neck FrontBack, LeftRight, RollLeftRight; Head ×3; LeftEye DownUp, InOut; RightEye DownUp, InOut; Jaw DownUp, LeftRight |
| 21–28 | Left leg | UpperLeg FrontBack, InOut, RollInOut; Leg CloseOpen, RollInOut; Foot CloseOpen, InOut; Toes UpDown |
| 29–36 | Right leg | same |
| 37–45 | Left arm | Shoulder DownUp, FrontBack; Arm DownUp, FrontBack, RollInOut; ForeArm CloseOpen, RollInOut; Hand DownUp, InOut |
| 46–54 | Right arm | same |
| 55–74 | Left fingers | Thumb, Index, Middle, Ring, Little × (Proximal DownUp, Proximal InOut, Intermediate CloseOpen, Distal CloseOpen) |
| 75–94 | Right fingers | same |

A `HumanPose` is `{ Vector3 bodyPosition; Quaternion bodyRotation; float[95] muscles }`,
applied with `HumanPoseHandler.SetHumanPose` [confirmed:
https://github.com/Unity-Technologies/UnityCsReference/blob/2022.3/Modules/Animation/ScriptBindings/HumanPoseHandler.bindings.cs].
Muscle values are normalised: 0 is the rest pose, ±1 the configured limits [uncertain:
general Unity knowledge; the reference page
https://docs.unity3d.com/ScriptReference/HumanPose-muscles.html was not readable when
this was written]. That is the same triple
`PoseMuscleData { BodyRotation, HipPosition, Muscles }` carries (§1.5). Event 12 leaves out
muscles 15 to 20 and 55 to 94. The capture supports the order: matching left and right
muscles have nearly equal values. This is strong
evidence that the receiver feeds the wire data into a `HumanPoseHandler`-equivalent
[uncertain].

### 3.4 Turning muscles into bone rotations without Unity

Unity's retargeting maths is native and not public. The standard reconstruction, used by
open-source muscle-space tools, per human bone `b` with skeleton axes `A = m_AxesArray[axesId]`
[uncertain: community reconstruction, not from Unity source; validate against a bundle]:

```
for each axis k in {x (twist/roll), y, z}:
    m      = muscles[ muscleIndex(b, k) ]              # 0 if the bone has no such DoF
    limit  = m >= 0 ? A.m_Limit.m_Max[k] : -A.m_Limit.m_Min[k]     # radians
    angle[k] = m * limit * A.m_Sgn[k]
q_muscle = swingTwist(angle)                           # ZY swing then X twist
localRot = A.m_PreQ * q_muscle * inverse(A.m_PostQ)
```

Then:
- Hips: world rotation from `bodyRotation`, world position from `hipPosition` /
  `bodyPosition` scaled by `m_Human.m_Scale` (Unity's body position is normalised by human
  scale and refers to the centre of mass, not the hips bone; `m_RootX` relates the two)
  [uncertain].
- Non-humanoid bones keep their bind/default local transforms.
- Twist distribution (`m_ArmTwist`, `m_ForeArmTwist`, `m_UpperLegTwist`, `m_LegTwist`)
  moves part of a limb's roll to its child; skipping it gives candy-wrapper wrists but a
  recognisable pose.
- `SpineLengthFactor` and `StandingHeight` (§1.5) are VRChat extras for spine
  stretch/crouch. Ignoring them is safe for a first pass [uncertain].

Staged plan that needs none of the above: (a) draw the avatar in its bind pose at the
player root; (b) add root yaw; (c) add muscles once event 12 decodes. VRChat's own rig
rules mean a mapped humanoid always has Hips, Spine, Chest, Neck, Head, both Shoulders,
hands and feet, with the Hips bone an ancestor of all humanoid bones [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/avatars/rig-requirements.md].
Generic (non-humanoid) avatars have no muscle pose at all: `TrackingType` 1 "Generic rig
… tracking is ignored" [confirmed: animator-parameters/index.md]. Place those by root
transform only.

---

## 4. Spawn points and the scene descriptor

### 4.1 Where it lives in a world bundle

A world (`.vrcw`) is a streamed-scene AssetBundle. The descriptor is a `MonoBehaviour`
(class 114) on a scene GameObject. Its script is the SDK3 class `VRCSceneDescriptor`
(namespace `VRC.SDK3.Components`, assembly `VRCSDK3.dll`), which derives from
`VRC.SDKBase.VRC_SceneDescriptor`, where the serialized fields are declared [confirmed for
the base class and its fields:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/SDKBase/SDKBase.cs; derived
class, namespace and assembly: decomp 2026.4.1, VRCSDK3]. In the
bundle the GUID is gone; identify the object by following `m_Script` (`PPtr<MonoScript>`)
and reading the `MonoScript`'s `m_ClassName` / `m_Namespace` / `m_AssemblyName`, or by
matching the type-tree field names below. A `PipelineManager` MonoBehaviour sits on the
same GameObject with `blueprintId = wrld_…` and `contentType = 1` (world; 0 = avatar)
[confirmed:
https://github.com/REDSIM/VRCLightVolumes/blob/HEAD/Packages/red.sim.lightvolumes/Examples~/Scenes/Example.unity;
MinimalAvatarVRC.prefab].

There should be exactly one descriptor per world; the SDK exposes it as a singleton
(`VRC_SceneDescriptor.Instance`) [confirmed:
https://github.com/vrchat-community/ClientSim/blob/HEAD/Source/Runtime/System/ClientSimSceneManager.cs].

### 4.2 Serialized fields, in order

After the standard MonoBehaviour header (`m_GameObject` PPtr, `m_Enabled` u8 + align,
`m_Script` PPtr, `m_Name` string), from a Unity 2022.3.22f1 SDK3 scene [confirmed:
VRCLightVolumes Example.unity; all 57 names and their order match the client: decomp
2026.4.1, VRC.SDKBase.VRC_SceneDescriptor and VRC.SDK3.Components.VRCSceneDescriptor]:

| # | Field | Type | Example | Notes |
|---|---|---|---|---|
| 1 | `spawns` | `Transform[]` = i32 count + PPtr<Transform> each | 1 entry | The spawn points |
| 2 | `spawnRadius` | f32 | 0 | Random offset radius; 0 = exact |
| 3 | `spawnOrder` | i32 enum | 2 | 0 First, 1 Sequential, 2 Random, 3 Demo |
| 4 | `spawnOrientation` | i32 enum | 0 | 0 Default, 1 AlignPlayerWithSpawnPoint, 2 AlignRoomWithSpawnPoint |
| 5 | `ReferenceCamera` | PPtr<GameObject> | | Near/far clip, clear flags, post-processing source |
| 6 | `RespawnHeightY` | f32 | −10 | Below this Y players respawn. SDK2 default was −100 |
| 7 | `ObjectBehaviourAtRespawnHeight` | i32 enum | 0 | 0 Respawn, 1 Destroy |
| 8 | `ForbidUserPortals` | bool | 0 | |
| 9 | `interactThruLayers` | i32 used as a layer bit mask | 0 | |
| 10 | `autoSpatializeAudioSources` | bool | 0 | |
| 11 | `gravity` | Vector3 | (0, −9.81, 0) | |
| 12 | `layerCollisionArr` | `bool[]` (32 × 32 = 1024) | | |
| 13 | `capacity` | i32 | 0 | |
| 14–18 | `contentSex`, `contentViolence`, `contentGore`, `contentOther`, `releasePublic` | bool | | |
| 19 | `unityVersion` | string | `2022.3.22f1` | |
| 20 | `udonProducts` | array | `[]` | |
| 21–22 | `Name` (string), `NSFW` (bool) | | | obsolete |
| 23 | `SpawnPosition` | Vector3 | (0,0,0) | legacy; not the spawn |
| 24 | `SpawnLocation` | PPtr<Transform> | null | legacy |
| 25–26 | `DrawDistance` (f32), `useAssignedLayers` (bool) | | | |
| 27–28 | `DynamicPrefabs`, `DynamicMaterials` | PPtr arrays | | deprecated |
| 29–31 | `LightMapsNear`, `LightMapsFar`, `LightMode` | | | |
| 32–53 | `RenderAmbient*`, `RenderFog*`, `RenderHaloStrength`, `RenderFlare*`, `RenderCustomReflection`, `RenderDefaultReflection*`, `RenderReflection*`, `RenderSkybox` | | | snapshot of scene `RenderSettings`; `RenderAmbientProbe` is 27 × f32 |
| 54 | `NetworkIDs` | array of (id, GameObject) pairs | | scene object network ids |
| 55–56 | `portraitCameraPositionOffset` (Vector3), `portraitCameraRotationOffset` (Quaternion) | | | |
| 57–58 | `PlayerPersistence` (`VRCPlayerObject[]`), `NavigationAreas` (`f32[]`) | | | declared in the SDK3 class; newer SDKs only |

The three enums have the same members in the client, numbered from 0 in the order shown
[decomp 2026.4.1: VRC_SceneDescriptor.SpawnOrder, SpawnOrientation,
RespawnHeightBehaviour]. The SDK2 source agrees [confirmed:
https://github.com/ZettaiVR/VRC2CVR/blob/HEAD/Sources/VRCSDK2/VRC_SceneDescriptor.cs].
Field meanings [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/components/vrc_scenedescriptor.md].

The field set changes between SDK releases (SDK2 had `VoiceFalloffRangeNear/Far`,
`UpdateTimeInMS`, `UseCustomVoiceFalloffRange`, and `spawns` in a different position). So
**never read this object by fixed offsets; walk the type tree and look fields up by name**
(unity-assetbundle §4). A fixed-layout fallback is not safe here.

Byte encoding of the first six fields when read via the type tree, little-endian, with
the usual 4-byte alignment after arrays, bools and strings:

```
i32 spawnsCount
  repeat: PPtr<Transform> { i32 m_FileID; i64 m_PathID }      # 12 bytes each, Unity >= 5
f32 spawnRadius
i32 spawnOrder
i32 spawnOrientation
PPtr<GameObject> ReferenceCamera { i32 m_FileID; i64 m_PathID }
f32 RespawnHeightY
i32 ObjectBehaviourAtRespawnHeight
```
[uncertain: derived from Unity serialization rules and the field order above, not from a
dumped descriptor. The world that ships inside the client carries type trees
([unity-assetbundle](unity-assetbundle.md)); a downloaded `.vrcw` was not checked.]

### 4.3 From `spawns` to a world position

Each `spawns[i]` is a `PPtr<Transform>` (class 4) in the same serialized file
(`m_FileID == 0`) [uncertain: a spawn could in principle live in another file of the
bundle]. Resolve its **world** transform by walking `m_Father` to the root and composing
`m_LocalPosition`, `m_LocalRotation`, `m_LocalScale`. The example scene's spawn transform
is `m_LocalPosition {0, 0.5, -0.058}`, `m_LocalRotation {x:-0, y:1, z:-0, w:0.0000029504295}`
(a 180° yaw) [confirmed: VRCLightVolumes Example.unity]. Player forward is the transform's
+Z; up is +Y.

Selection, as implemented in VRChat's official editor simulator [confirmed: ClientSim
`ClientSimSceneManager.GetSpawnPoint`]:

```
if spawns is empty or spawns[0] is null: error (no spawn)
First, Demo, or "remote player": spawns[0]
Random:     spawns[ uniform int in [0, len) ]
Sequential: spawns[counter]; counter = (counter + 1) % len       # counter starts at 0
otherwise:  spawns[0]
```

`spawnRadius` then offsets the position randomly within that radius [confirmed:
vrc_scenedescriptor.md; the distribution is not specified]. `spawnOrientation` Default and
AlignPlayerWithSpawnPoint both take the spawn transform's rotation; AlignRoomWithSpawnPoint
centres the VR playspace on the spawn instead [confirmed: vrc_scenedescriptor.md]. For a
desktop-style client all three reduce to "stand at the spawn, face its +Z".

Respawn: when the player's Y drops below `RespawnHeightY`, the player is sent back to a
spawn point; pickups are respawned or destroyed according to
`ObjectBehaviourAtRespawnHeight` [confirmed: vrc_scenedescriptor.md; ClientSim
`GetRespawnHeight`, `ShouldObjectsDestroyAtRespawnHeight`].

`ReferenceCamera`'s `Camera` component gives
far clip and clear colour. The client clamps near clip to 0.001–0.05
[disasm 2026.4.1: @0xB549498]; the editor simulator clamps it to 0.01–0.05 [confirmed:
ClientSim `CopyCameraValues`]. See [world rendering](../content/world-rendering.md).

---

## 5. Gaps / TODO

1. Event 12: fingers, gestures, eyes, visemes, face tracking and puppet channels are read from the
   iOS build only; no capture shows them. `ExtraFlags` bit 5 is a voice setting without a known name.
2. Event 13: no full captured body.
3. Send rates are the iOS built-in values; no timed desktop capture was compared.
4. Whether a current player owns views other than `+1..+4`.
5. Whether the live server broadcasts avatar changes as event 253, event 42, or both, and
   the exact current `avatarDict` key set.
6. `GET …/file/<id>/<v>/file` response behaviour (redirect target, headers) and the full
   list of `variant` values.
7. The muscle → rotation formula (§3.4) needs validation against a real Avatar asset. The native
   bone order and the limits are read (§3.3).
8. Whether downloaded world bundles ship type trees, and a byte-level dump of a real
   `VRCSceneDescriptor`.

## Sources

Community protocol notes and captures:
- https://github.com/Harmonyasha/VRChat-Event-Codes (Both.md, OpRaise.md, OnEvent.md, Operations.md, Event74.md)
- https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md
- https://github.com/OptoCloud/VRC-PhotonDocs (README, UnreliableSerialization/README.md)

Reverse-engineering name dumps (names only; no values or code bodies):
- https://github.com/dwgx/vrchat-il2cpp-re — `output/network_layer_analysis.md`,
  `output/photon_protocol_analysis.md`, `output/src/VRC/Core/Networking/Networking.cs`,
  `…/Networking/Pose/Pose.cs`, `…/Networking/Tween/Tween.cs`,
  `…/Networking/FlatBuffers/FlatBuffers8/*.cs`, `output/src/VRC/Networking/Networking.cs`,
  `output/src/VRC/SDKBase/SDKBase.cs`
- https://github.com/dwgx/Romantic/blob/HEAD/research/PHOTON-MAP.md (only for its caution
  about equating the client enum with older event tables)

Client build (local analysis):
- iOS client 2026.4.1 (bundle 2026.4.10100): decompiled types and disassembly
- desktop retail client captures, quoted in `docs/formats/vrchat-movement.md`

Open-source tools and emulators:
- https://github.com/vrcx-team/VRCX — `src/stores/photon.js`,
  `src/coordinators/cacheCoordinator.js`, `src/shared/utils/fileUtils.js`,
  `src/shared/utils/avatar.js`, `Dotnet/AssetBundleManager.cs`
- https://github.com/ehkogh/Kumo — `src/Kumo.Plugin/Services/{PropertyService,ProfileRefreshService,InstantiationService}.cs`, `Models/ApiModels.cs`, `Protocol/EventCodes.cs`
- https://github.com/CyberFlameGO/shoya-go/blob/master/models/photon.go
- https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/Classes/Avatar.cs

VRChat official:
- https://github.com/vrchat-community/creator-docs — `avatars/animator-parameters/index.md`,
  `avatars/avatar-scaling.md`, `avatars/rig-requirements.md`,
  `worlds/components/vrc_scenedescriptor.md`, `worlds/udon/players/player-positions.md`,
  `worlds/udon/networking/network-details.md`, `sdk/upgrade/current-unity-version.md`
- https://github.com/vrchat-community/ClientSim/blob/HEAD/Source/Runtime/System/ClientSimSceneManager.cs

SDK-serialized examples and decompiled SDK2:
- https://github.com/REDSIM/VRCLightVolumes/blob/HEAD/Packages/red.sim.lightvolumes/Examples~/Scenes/Example.unity
- https://github.com/bdunderscore/modular-avatar/blob/HEAD/UnitTests~/_CommonAssets/MinimalAvatarVRC.prefab
- https://github.com/ZettaiVR/VRC2CVR/blob/HEAD/Sources/VRCSDK2/VRC_SceneDescriptor.cs

Unity and API references:
- https://github.com/Unity-Technologies/UnityCsReference/tree/2022.3/Modules/Animation/ScriptBindings (Avatar.bindings.cs, HumanTrait.bindings.cs, HumanPoseHandler.bindings.cs)
- https://github.com/vrchatapi/specification (schemas `Avatar.yaml`, `UnityPackage.yaml`, `Platform.yaml`; `paths/files.yaml`)
- https://flatbuffers.dev/internals/
