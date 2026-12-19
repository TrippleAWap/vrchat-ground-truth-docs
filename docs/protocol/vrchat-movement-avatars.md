# VRChat movement, avatar identity, humanoid posing and spawn data

Status: research notes, compiled 2026-11-21 from public sources only. No traffic was sent
to VRChat or Photon while writing this, and no credentials were used. No code accompanies
this document.

Companion to `vrchat-photon.md` (event table, envelope, properties), `vrchat-api.md`
(REST endpoints) and `unity-assetbundle.md` (bundle and type-tree decoding). Section
numbers written as `photon §6.4` point into those files.

Confidence tags (same meaning as in `vrchat-photon.md`):
- `[confirmed: <url>]`: a public source states it or shows it in code or a capture. It has
  not been verified against live traffic.
- `[uncertain]`: an inference, a conflict between sources, or one unverified claim.
- `TODO`: unknown; the entry says what is missing.

Out of scope on purpose: nothing

**Headline result.** No public source gives the byte layout of the current player
movement payload (event 12). What is public is: the header facts in §1.2, the complete
*field inventory* of the pose from an IL2CPP name dump (§1.3–§1.5), the set of
quantisers the client has (§1.6), and the rate/interest knobs (§1.8). Bit widths, field
order on the wire and constants are not public. §1.10 says how OpenVRC should behave
given that.

---

## 1. Movement / IK sync

### 1.1 Which events carry player transforms

| Event | Era | Carries | Type | Tag |
|---|---|---|---|---|
| 12 | CURRENT | Player root position, rotation, IK/pose payload | `byte[]` | [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md] |
| 7 | CURRENT | Generic unreliable object sync (drone etc.); "also usable as a movement channel instead of Code 12", with the player's view id derived from the player id | `byte[]` | [confirmed: Both.md] |
| 13 | CURRENT | Avatar parameter sync, not transforms | `byte[]` | [confirmed: Both.md; https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md] |
| 16 / 14 / 17 | CURRENT | Object sync / props / pickups: view id + timestamp + position. Not players | `byte[]` | [confirmed: Both.md] |
| 202 | HIST-2021 | Spawn pose of the `VRCPlayer` prefab: key 1 `Vector3`, key 2 `Quaternion` | Hashtable | [confirmed: photon §6.11 sources] |
| 7 | HIST-2021 | Player physics (pos, rot, flags), camera physics, muscles, ping | `byte[]` | [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/UnreliableSerialization/README.md] |
| 9 | HIST-2021 | Late-joiner position sync, AV3 params, Udon sync (reliable) | `byte[]` | [confirmed: OptoCloud README] |
| 74 | CURRENT | Not players, but spawned objects (portal, sticker, camera) placed at a player-chosen pose: `byte[12]` position and `byte[12]` rotation | Dictionary | [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OpRaise.md] |

A capture in which the local player barely moved contained no event 7 or 9 at all and 6946
events 13 [confirmed: VoxTrace PHOTON.md §5]. Event 12 does not appear in that capture's
table either, which is unexplained: either the capture tool filtered it or the table lists
only some directions [uncertain]. TODO: a capture summary that includes event 12 counts.

Client-side enum names. An IL2CPP name dump of a 2026 build lists the members of
`VRC.Core.Networking.VRCPhotonEvent` in this order (values are not in the dump)
[confirmed: https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Networking.cs]:

```
... ProcessEvent, Serialization8, ReceiveInterval, Serialization32,
UdonSerialization8, UdonSerialization32, PlayerSerialization8, PlayerSerialization32,
PropSerialization8, PropSerialization32, PhysicsSerialization,
UdonUnreliableSerialization, UdonNetworkCall, OwnershipCollection, OwnershipRequest, ...
```

Lining that run up with the observed codes, starting from `ProcessEvent = 6`, gives
6 ProcessEvent, 7 Serialization8, 8 ReceiveInterval, 9 Serialization32,
10 UdonSerialization8, 11 UdonSerialization32, **12 PlayerSerialization8**,
**13 PlayerSerialization32**, 14 PropSerialization8, 15 PropSerialization32,
16 PhysicsSerialization, 17 UdonUnreliableSerialization, 18 UdonNetworkCall. Every one of
those agrees with an independently observed meaning (8 interest, 10/11 Udon, 12 movement,
13 avatar parameters, 14 props, 16 object sync, 18 Udon RPC) [uncertain: the numeric
values are inferred from declaration order, not read from the binary; a second analysis
of the same dump warns that the enum also contains `...Types` registry members and must
not be equated blindly with older event tables:
https://github.com/dwgx/Romantic/blob/HEAD/research/PHOTON-MAP.md]. The one mismatch is
17, which captures describe as VRCPickup.

So in client terms event 12 is "player serialization, 8-bit (quantised) flavour" and
event 13 is "player serialization, 32-bit (full precision) flavour". "8" and "32" name
two FlatBuffers schema families, `FlatBuffers8` and `FlatBuffers32` [confirmed:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/network_layer_analysis.md §5].

### 1.2 Event 12 envelope and header (what is confirmed)

- Raised with op 253, parameter 244 = `12`, parameter 245 = `byte[]` (Photon type `0x43`,
  varint length + data) [confirmed: OpRaise.md; VoxTrace PHOTON.md §2].
- The payload has **no actor number and no view id**. The sender is the Photon sender
  (event parameter 254) [confirmed: OpRaise.md]. Contrast with events 7/16, which start
  `i32 viewId @0, i32 serverTime @4`, little-endian [confirmed: Both.md].
- It "begins with a server timestamp and a flag telling whether the packet includes
  tracking data. If it does, position, rotation and the IK payload follow; if not, the
  packet is much shorter" [confirmed: Both.md]. "Full-body and VR packets are long,
  trackingless ones are tiny" [confirmed: Both.md].
- Rotation is "not stored as four floats — it is compressed, which is why a value read
  out and written back is never bit-identical" [confirmed: Both.md].
- Receivers interpolate against the embedded timestamp, not arrival order [confirmed:
  OpRaise.md].
- Movement "has its own channel, separate from everything else", and its own delivery
  mode [confirmed: OpRaise.md; https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md].
  The channel number and the delivery mode value are not given. TODO.
- Endianness: VRChat-defined `byte[]` payloads are little-endian (photon §1.2), unlike
  Photon's own big-endian framing. FlatBuffers is little-endian by specification
  [confirmed: https://flatbuffers.dev/internals/].

Working layout for a parser (widths are assumptions, not sourced):

```
off  size  field
0    4     serverTime, i32 LE, Photon server ms clock (wraps; photon §7)   [uncertain: width]
4    1?    "has tracking data" flag / content flags                        [uncertain: width, bits]
...        if set: root position, compressed root rotation, pose payload   [layout TODO]
```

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

Reading these together with §1.2: the current event 12 payload is most likely the
*direct* player encoding — a hand-packed buffer of timestamp, flags, `SyncPhysics` root
transform, then the quantised pose — and `_emptyPlayerBuffer` is the "tiny, trackingless"
packet [uncertain: inferred from names; nothing public shows which switch value ships].
`ForcePlayerSyncEveryN` suggests that a full packet is forced every N sends and that
packets in between may omit unchanged parts [uncertain].

`IFlatBufferNetworkSerializer` exposes constants `HeaderLength8` and `HeaderLength32` and
properties `EventCode`, `IsSparse`, `MaxContentLength8/32` [confirmed: dwgx
Networking.cs]. Their values are not public. VoxTrace's "8-byte header" on event 13
(photon §6.4) is a plausible `HeaderLength32` [uncertain].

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
So the "sparse rotation" form sends the root rotation as a single yaw angle, normalised by
2π, instead of a quaternion. That fits an upright player capsule and matches
`UseSparseRotationForPlayerSerialization8` [uncertain: the width of the yaw value is
unknown; 8 or 16 bits are both plausible].

Decoded value type `PositionEvent : TweenableValue` has `_flags`, `Velocity`, `Position`,
`Rotation`, `WasSleeping`, `HasValue`, `OwnerID`, `_discontinuity`, with flag accessors
`IsKinematic`, `UseGravity`, `HeldInHand`, `DiscontinuityCounter` and methods
`Interpolate`, `Extrapolate`, `IsDiscontinuousWith` [confirmed: dwgx Networking.cs].
Notes:
- `Velocity` is a field of the decoded event, but the FlatBuffers struct has only
  `Flags/Position/Rotation`. Velocity is therefore probably derived on the receiver from
  successive samples, not sent [uncertain]. The one velocity-like value that is in the
  pose payload is `AngVelocity` (§1.5), a single yaw rate.
- `DiscontinuityCounter` in the flags is how a teleport is told apart from fast motion:
  when it changes, snap instead of interpolating [uncertain: inferred from the name].
- Position quantiser for the root: the nested local helper is named
  `getPosFloatAtOffset`, which reads *floats* at offsets, so the root position is
  probably three full `f32` (12 bytes), consistent with the `byte[12]` positions in event
  74 (§1.9) [uncertain].

### 1.5 Pose payload: field inventory

FlatBuffers8 table `PoseRecorder`. Fields in generated-code order, which for FlatBuffers
is schema declaration order and therefore vtable slot order
[confirmed for names and order: dwgx FlatBuffers8/P.cs; uncertain for slot numbers]:

| Slot | Field | Type (from accessor shape) | Decoded `PoseEvent` field |
|---|---|---|---|
| 0 | `Contents` | scalar bitmask: which parts are present | `_poseContents` (`Contains/Add/Remove/CountOnes`) |
| 1 | `MotionFlags` | scalar | `motionFlags` → `IsLocomoting`, `IsGrounded`, `IsSeated`, `InVehicle`, `InStation`, `IsImmobilized` |
| 2 | `ExtraFlags` | scalar | `miscFlags` → `IsAFK`, `IsOwnerIKDisabled`, `IsMutingSelf` |
| 3 | `StandingHeight` | scalar | `standingHeight` |
| 4 | `AngVelocity` | scalar | `angVelocityY` (byte via `ConvertAngularVelocityFloatToByte`) |
| 5 | `Gestures` | struct `PoseHandGestures { HandGestureLeft; HandGestureRight }` | `handGestureLeft/Right`, `handGestureIndexLeft/Right`, `handGestureWeightLeft/Right` |
| 6 | `Fingers` | struct `PoseFingerData { FingerStretch[]; FingerSpread[] }` | `fingerStretch`, `fingerSpread` |
| 7 | `PoseType` | union tag | |
| 8 | `Pose` | union `PosePositionData`; only member seen: `PoseMuscleData { BodyRotation; HipPosition; Muscles[] }` | `bodyRotation`, `hipPosition`, `muscles` |
| 9 | `Puppet` | struct `PuppetData { Channels[] }` | `puppetValues`, `puppetIsFloat` |
| 10 | `EyeLookTargetPosition` | struct | `eyeTargetRelativePosition01` |
| 11 | `EyeClosedAmount` | scalar | `eyeClosedAmount` |
| 12 | `SpineLengthFactor` | scalar | `spineLengthFactor` |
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

`VRC.Core.Networking.Pose.Configuration` constants (names only): `MuscleCount`,
`MuscleUsed`, `MuscleUsedIndices`, `MuscleUsedCount`, `MUSCLE_FLAGS`,
`FIRST_FINGER_MUSCLE`, `FRAME_BUFFER_BONES`, `VISEME_COUNT`, `PUPPET_FLAGS` [confirmed:
dwgx Pose/Pose.cs]. Readings:
- Only a subset of Unity's 95 muscles is sent (`MuscleUsed*`). Which ones is TODO. The
  finger muscles (Unity indices 55–94, §3.3) are replaced by the compact
  `FingerStretch`/`FingerSpread` arrays; `FIRST_FINGER_MUSCLE` is then 55 [uncertain].
- `MUSCLE_FLAGS` plus `QuantizedPose.lastEncodedMuscles/muscleCache` indicate delta
  coding: a bitmask says which muscles changed since the last encode [uncertain].
- `QuantizedPose` reads in this order by method layout: `ReadHandGestures`,
  `ReadMuscles`, `ReadFingers`, `ReadEyes`, `ReadLegacyFace`, `ReadPuppet`.
  `DirectQuantizedPose` has `ReadMuscles`, `ReadFingers`, `ReadLegacyFace`, `ReadPuppet`
  only [confirmed for method names: dwgx Pose/Pose.cs; uncertain that method order is
  wire order].

Hand gesture values are the documented `GestureLeft/Right` indices: 0 Neutral, 1 Fist,
2 HandOpen, 3 FingerPoint, 4 Victory, 5 RockNRoll, 6 HandGun, 7 ThumbsUp [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/avatars/animator-parameters/index.md].
`PoseEvent.DecodeGestureIndexFromNetwork/DecodeGestureFromNetwork` show the wire value
packs index and something else (probably weight) into one field [uncertain].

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

Not public: which family each field uses, the factors (1023, 4095, 255 are the obvious
candidates), how a signed quantity is mapped into 0..1 (`x*0.5+0.5` is the obvious
candidate), bit packing order, and whether "TenBit quaternion" is 4 × 10 bits or
smallest-three. All [uncertain]. Since quaternion components lie in −1..1 and the
quantisers are named "ZeroToOne", a remap of each component is implied.

Related, and confirmed from official docs: synced avatar `float` parameters are 8 bits by
default, "signed fixed-point", precision `1/127`, exact for −1, 0 and 1; `int` is 0–255;
total custom parameter budget 256 bits [confirmed: animator-parameters/index.md]. That is
the encoding behind `ConvertPuppetFloatToByte` and the event 13 payload [uncertain].
Avatar scale is "synchronized for each player as eye height, quantized to 3 decimal
points" [confirmed:
https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/avatars/avatar-scaling.md],
which explains the player property `avatarEyeHeight = 880 (Int32)` as **millimetres**
(0.880 m) and resolves the unit TODO in photon §4.1 [uncertain: inference, but the two
sources fit exactly].

### 1.7 Generic bunch container (events 7 / 9-family, not event 12 direct)

```
table SerializedObjects       { ObjectsType:[ubyte]; Objects:[SerializedType] }   // vector of unions
table SparseSerializedObjects { Objects; Bitmap:[ubyte] }
union SerializedType { SyncPhysicsData, DestructiblePlayer, SyncVideoPlayer, SyncVideoStream,
                       SyncAnim, DataStorage, PoseRecorder, Udon, ObjectPool }
```
[confirmed for names and member order: dwgx FlatBuffers8/S.cs; uncertain: union tag
numbers 1..9 in that order, 0 = NONE by FlatBuffers convention]. `PoseRecorder` is a
member, so a pose can also travel inside a generic bunch; that is the non-direct path.
`ValidateVersion` + `GetRootAs…` + `Finish…Buffer` exist for `SerializedObjects`,
`SparseSerializedObjects`, `PoseRecorder` and `SyncAnim`, so each can be a FlatBuffers
root. `DecodeParameters8` carries `Objects`, `ObjectIndex`, `SendTime`,
`SerializationRecovery` [confirmed: dwgx Networking.cs].

### 1.8 View ids, channels, rates

View ids:
- HIST-2021: `actorNr * 100000 + n`; `…00001` VRCPlayer, `…00002` USpeak, `…00003`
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
  The multiplier is still unresolved (photon §6.11). `FlatBufferConfig.ViewSegmentLength`
  and FlatBuffers32 `WorldMetadata` (max view ids, min view id) show it is a configured
  segment size, possibly per world [uncertain].

Channels: `VRC.Networking.VRCPhotonEventSequence` defines ranges
`InterestRequestChannel`, `UdonSerializationDataChannelStart..End`,
`PlayerSerializationDataChannelStart..End`, `UnreliableSerializationDataChannelStart..End`,
`ReliableSerializationDataChannelStart..End`, `ChannelCount`, and round-robin cursors
`sNextPlayerSerializationChannel` etc. [confirmed:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Networking/Networking.cs].
So player serialization uses a *range* of Photon channels in rotation, not one channel.
Numbers TODO.

Rates:
- "IK" sync type: "updates continuously every 0.1 seconds (10 updates per second), and
  interpolates float values locally for remote users". "Playable" sync: every 0.1 to 1 s
  as needed [confirmed: animator-parameters/index.md]. 10 Hz is the documented nominal
  rate for the pose stream.
- A capture measured event 13 at roughly 20 Hz [confirmed: VoxTrace PHOTON.md §4]. The
  two figures conflict; the capture may include several remote players [uncertain].
- `NetworkUpdateRates` has `UpdateRateMSMinimum`, `UpdateRateMSNormal`,
  `UpdateRateMSDesktop`, `UpdateRateMSMaximum`, `UpdateRateMSUdonManual` [confirmed: dwgx
  Networking.cs]. Values TODO. Desktop users get their own interval.
- HIST: SDK2 `VRC_SceneDescriptor.UpdateTimeInMS`, `[Range(33,150)]`, default 33
  [confirmed:
  https://github.com/ZettaiVR/VRC2CVR/blob/HEAD/Sources/VRCSDK2/VRC_SceneDescriptor.cs].
  The field is gone from the current descriptor (§4.2).
- The rate is scaled per receiver by interest: `FlatBufferConfig` has `DistanceClose`,
  `DistanceFar`, `DistanceFactor`, `NotVisibleFactor`, `PlayerOrderFactor`,
  `PlayerOrderBucketSize`, `SlowUpdateFactorThreadhold`, `InterestRequestTimeLimit`,
  `ForcedInterestUpdateTimeLimit` [confirmed: dwgx Networking.cs]. Far or invisible
  players are updated less often [uncertain: inferred from names]. A player with no entry
  in the event 8 interest table is not serialized to you at all [confirmed: OpRaise.md].
- Playback: `TweenableValue` keeps `_time`, `Delta` and four samples `A, B, C, D` with
  `Tween/Interpolate/Extrapolate` [confirmed:
  https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/Core/Networking/Tween/Tween.cs].
  Four samples implies cubic (Catmull-Rom/Hermite style) interpolation over a delay
  buffer [uncertain].

### 1.9 Hex test vectors

There is **no public hex dump of an event 12 (or 7, 13) payload**. Vectors that do exist
and bear on player-space transforms:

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

### 1.10 What OpenVRC should do with this

- Receive: treat event 12 as opaque except for the first 4 bytes as `i32 LE` server time
  [uncertain], and use packet length as a coarse "has tracking" signal. Do not guess
  positions from unknown offsets and present them as real.
- Until the layout is known, remote player placement has to come from data that *is*
  decodable: the spawn point (§4), and event 74 object poses for owned objects.
- `openvrc-testkit` may define its own event 12 fixture, but must label it synthetic.
  A fixture shaped like §1.2 (`i32 time, u8 flags, 3×f32 pos, …`) is a reasonable
  placeholder as long as nothing asserts it matches VRChat.
- Send: a client that never raises event 12 is simply a player with no transform updates.
  Fabricating a guessed layout would send malformed pose data to other clients, which is
  exactly the "bytes that break the avatar" class of problem Both.md describes for event
  7. Do not send event 12 until the layout is confirmed.
- The highest-value missing artefact is one legitimately self-captured, decrypted event 12
  sample with a known ground-truth position (stand at a spawn of known coordinates).
  Searching the payload for the three `f32` values would settle §1.4 immediately.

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
| `syncedExpressionParameterMap` | seen in current captures; content not described. Presumably the avatar's synced parameter list, needed to decode event 13 | VoxTrace [uncertain: meaning] |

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
the thumbnail to show while the bundle loads. `user.allowAvatarCopying` is a cloning
permission and irrelevant to rendering.

Private avatars: for a non-public avatar the `assetUrl` alone is not sufficient and a
separate per-file token arrives by event 73 [confirmed: OnEvent.md]. Out of scope; OpenVRC
should show the fallback (`favatarDict`) or a placeholder for any avatar it cannot fetch
with the normal authenticated request.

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

Receiver rule for OpenVRC: on every property update for an actor, compare
`avatarDict.id` **and** the selected package's `assetUrl` (the same id can be re-uploaded
with a new file version) against what is loaded; reload when either differs.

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
   [uncertain: values not enumerated in any source]. The current editor/bundle version is
   `2022.3.22f1` [confirmed:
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

Official client cache naming, useful for OpenVRC's own cache keys and for recognising an
already-downloaded bundle [confirmed:
https://github.com/vrcx-team/VRCX/blob/master/Dotnet/AssetBundleManager.cs]:

```
dir1 = upper(hex(SHA256(utf8(fileId + variant))))[0..16]
dir2 = lower( hex(LE bytes of i32 variantVersion) + hex(LE bytes of i32 fileVersion) ), left-padded with '0' to 32 chars
path = <cache root>/dir1/dir2/__data
```
with `variant = "security"` when the package's variant is empty or `standard`.
Derived vector (computed here, not captured): `fileId = file_cd0caa7b-69ba-4715-8dfe-7d667a9d2537`
with empty variant → `dir1 = 6AB18744EA1C31EE`; `fileVersion = 65, variantVersion = 0` →
`dir2 = 00000000000000000000000041000000`; `variantVersion = 3` →
`00000000000000000300000041000000`.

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
  transform's `localScale`; target eye height is clamped to 0.1–100 m by Udon and 0.2–5 m
  by the menu [confirmed: avatar-scaling.md]. With §1.6:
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

`HumanBodyBones` (public enum) [confirmed:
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
`GetBoneIndexFromMono/ToMono` [confirmed:
https://github.com/Unity-Technologies/UnityCsReference/blob/2022.3/Modules/Animation/ScriptBindings/HumanTrait.bindings.cs].
The native body order is believed to be the same list with `UpperChest` inserted after
`Chest` (index 9) for 25 body bones, with the 2 × 15 finger bones held separately in
`m_LeftHand/m_RightHand.m_HandBoneIndex` [uncertain: from memory of Mecanim; verify
against a real Avatar asset by resolving names through `m_TOS`].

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
`PoseMuscleData { BodyRotation, HipPosition, Muscles }` carries (§1.5), which is strong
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
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/src/VRC/SDKBase/SDKBase.cs;
uncertain for the exact derived class/assembly strings — from memory of the SDK]. In the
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
VRCLightVolumes Example.unity; field set cross-checked against dwgx SDKBase.cs]:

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
| 9 | `interactThruLayers` | LayerMask (u32 bits) | 0 | |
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
| 32–52 | `RenderAmbient*`, `RenderFog*`, `RenderHaloStrength`, `RenderFlare*`, `RenderCustomReflection`, `RenderDefaultReflection*`, `RenderReflection*`, `RenderSkybox` | | | snapshot of scene `RenderSettings`; `RenderAmbientProbe` is 27 × f32 |
| 53 | `NetworkIDs` | array of (id, GameObject) pairs | | scene object network ids |
| 54–55 | `portraitCameraPositionOffset` (Vector3), `portraitCameraRotationOffset` (Quaternion) | | | |
| 56–57 | `PlayerPersistence`, `NavigationAreas` | | | newer SDKs only |

Enum numbering is from the SDK2 source, where the three enums are declared with the same
member names and order [confirmed:
https://github.com/ZettaiVR/VRC2CVR/blob/HEAD/Sources/VRCSDK2/VRC_SceneDescriptor.cs;
uncertain that SDK3 kept the values, though the example's `spawnOrder: 2` with SDK2's
default `Random` agrees]. Field meanings [confirmed:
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
dumped world bundle. TODO: confirm on a real `.vrcw`, including whether type trees are
present in world bundles at all (unity-assetbundle §0 has the same open question).]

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

For OpenVRC's viewer: replace the hard-coded origin spawn
(`crates/openvrc/src/commands/world_view.rs`, `SPAWN = [0,0,0]`) with `spawns[0]`'s world
position and yaw, keep the origin as the fallback when no descriptor is found, and clamp
the fly camera's reset to `RespawnHeightY`. `ReferenceCamera`'s `Camera` component gives
far clip and clear colour; the simulator clamps near clip to 0.01–0.05 [confirmed:
ClientSim `CopyCameraValues`].

---

## 5. Gaps / TODO

1. Event 12 byte layout: header width, flag bits, which root-rotation form ships, which
   quantiser each pose field uses, the muscle subset and its delta mask, bit packing.
   No public source. One self-captured sample with known position would unblock §1.4.
2. Event 13 layout, `HeaderLength8/32`, and the meaning of `syncedExpressionParameterMap`.
3. Numeric values of `VRCPhotonEvent`, `NetworkUpdateRates`, `FlatBufferConfig` and the
   channel ranges in `VRCPhotonEventSequence`.
4. Current view-id segment size and whether a player still owns `+1..+4` views.
5. Whether the live server broadcasts avatar changes as event 253, event 42, or both, and
   the exact current `avatarDict` key set.
6. `GET …/file/<id>/<v>/file` response behaviour (redirect target, headers) and the full
   list of `variant` values.
7. Native human-bone order and the muscle → rotation formula (§3.3–3.4) need validation
   against a real Avatar asset.
8. Whether world bundles ship type trees, and a byte-level dump of a real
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
