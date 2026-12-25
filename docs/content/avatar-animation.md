# Avatar animation (SDK3 avatars)

How the client animates an SDK3 avatar at runtime: playable layers, state behaviours, the expression menu, avatar parameters, their network encoding and their saved state.
The build is 2026.4.1 (bundle 2026.4.10100), read from the iOS arm64 binary. Desktop and Android may differ where noted.
This page covers what drives the animator. The pose stream that carries bone data is in [vrchat-movement-avatars.md](../protocol/vrchat-movement-avatars.md), and the OSC addresses are in [vrchat-osc.md](../protocol/vrchat-osc.md).

Evidence tags:

- No tag: read in the decompiled types or in the disassembly of the named method.
- `[uncertain]`: inferred, with the reason given.
- `SPEC-GAP:` a known unknown.
- `[data 2026.4.1: ...]`: read from the serialized prefabs in the game data files.
- `[docs: page]`: only the official creator documentation says so. Pages are under `https://creators.vrchat.com/avatars/`.

Type paths such as `VRC_PlayableLayerControl.cs` are files under `VRCSDKBase/VRC/SDKBase/` in the decomp unless a longer path is given. Addresses are RVAs in the iOS binary.

## 1. Playable layers

### 1.1 Layer types on the descriptor

`VRCAvatarDescriptor.AnimLayerType` `[decomp 2026.4.1: VRCSDK3A/VRC/SDK3/Avatars/Components/VRCAvatarDescriptor.cs]`:

| Value | Name | Descriptor array | Default controller (`VRCAnimationPreset` field) |
|---|---|---|---|
| 0 | `Base` | `baseAnimationLayers` | `locomotion` |
| 1 | `Deprecated0` | none | none |
| 2 | `Additive` | `baseAnimationLayers` | `idle` |
| 3 | `Gesture` | `baseAnimationLayers` | `hands` |
| 4 | `Action` | `baseAnimationLayers` | `actions` |
| 5 | `FX` | `baseAnimationLayers` | `face` |
| 6 | `Sitting` | `specialAnimationLayers` | `sitting` |
| 7 | `TPose` | `specialAnimationLayers` | `tpose` |
| 8 | `IKPose` | `specialAnimationLayers` | `ikpose` |

The default controller mapping is `[disasm 2026.4.1: @0x197F8D8]`. The split between the two arrays follows the SDK inspector `[docs: playable-layers]`. `VRCAnimationPreset` also holds `locomotionOff` and `builtInClips[]`. The built-in clips replace the SDK's proxy clips at load.

The Base slot gets `locomotionOff` instead of any other controller, custom ones included, when all of these are true at load `[disasm 2026.4.1: AvatarPlayableController @0x269DEB0, VRCTrackingManager @0x2AFD660]`:

- The avatar is the local player's and is humanoid.
- The setting `VRC_IK_FBT_LOCOMOTION` is off. It is on by default.
- Legacy IK (`VRC_IK_LEGACY`) is off.
- Extra body trackers are in use, meaning a tracking device reports at least one of two states. That these are hip and feet is `[uncertain]`, from the setting name and the IK code that reads them.

Each entry is a `CustomAnimLayer`:

| Field | Type | Meaning |
|---|---|---|
| `isEnabled` | bool | |
| `type` | `AnimLayerType` | |
| `animatorController` | `RuntimeAnimatorController` | The user's controller |
| `mask` | `AvatarMask` | Mask for the whole playable layer |
| `isDefault` | bool | Use the default controller for this type |

Other descriptor fields used here: `customizeAnimationLayers`, `AnimationPreset`, `animationHashSet` (list of `DebugHash {hash, name}`), `autoFootsteps`, `autoLocomotion`, `customExpressions`, `expressionsMenu`, `expressionParameters`.

### 1.2 Mixer order

All controllers of one avatar are inputs of a single `AnimationLayerMixerPlayable` owned by `AvatarPlayableController`. A higher input index is applied later and wins at equal weight. The order is not the `AnimLayerType` order. `[disasm 2026.4.1: AvatarPlayableController @0x269DEB0, @0x26A0B88]`

Humanoid avatars (10 inputs):

| Input | Slot | Source | Initial weight | Mask |
|---|---|---|---|---|
| 0 | `BASE` | Base | 1 | none |
| 1 | `STATION_SITTING` | The station's own controller | 0 | none |
| 2 | `SITTING` | Sitting | 0 | none |
| 3 | `IDLE` | Additive | 1 if a controller exists, else 0 | descriptor mask if set |
| 4 | `GESTURE` | Gesture | 1 if a controller exists, else 0 | see 1.3 |
| 5 | `STATION_ACTION` | The station's own controller | 0 | none |
| 6 | `ACTION` | Action | 0 | none |
| 7 | `FX` | FX | 1 if a controller exists, else 0 | see 1.3 |
| 8 | `TPOSE` | TPose | 0 | none |
| 9 | `IKPOSE` | IKPose | 0 | none |

Input 3 is the only one set to additive blending (`SetLayerAdditive`). All others override.

Generic avatars, where `Animator.isHuman` is false (4 inputs):

| Input | Slot | Initial weight |
|---|---|---|
| 0 | `BASE` | 1 |
| 1 | `SITTING` | 0 |
| 2 | `ACTION` | 1 if a controller exists |
| 3 | `FX` | 1 if a controller exists |

Two consequences:

- `Action` starts at weight 0 on a humanoid but at weight 1 on a generic avatar.
- Additive, Gesture, TPose and IKPose are not loaded on a generic avatar.

A custom controller is used only when the entry is not `isDefault` and the avatar manager allows custom animation. Otherwise the default controller and default mask are used. The permission is the safety feature `CanUseCustomAnimations` of the wearer's class. If that is off, "Show Avatar" for that user still allows it `[disasm 2026.4.1: VRCPlayer @0x2C6558C, FeaturePermissionManager @0x13EFBE8]`. See [Safety features](avatar-rendering.md#safety-features). A generic avatar without the permission gets no layers.

### 1.3 Default masks

| Slot | Case | Mask |
|---|---|---|
| Gesture | default | All 13 humanoid body parts off except `LeftFingers` (7) and `RightFingers` (8). Every transform under the avatar root is added with weight 1. |
| Gesture | custom | The descriptor mask, which the SDK takes from layer 0 of the controller. If it is missing the client logs `Custom Gesture Layer must have valid mask on animator base layer!` |
| FX | default, or custom without a mask | All 13 humanoid body parts off. No transform paths are listed, so all transforms stay enabled. |
| FX | custom with a mask | The descriptor mask |

Sources: `[disasm 2026.4.1: AvatarPlayableController @0x269EA9C (gesture), @0x269EE5C (FX)]`. The log strings are `Using default gesture mask (hands)`, `Using custom gesture mask from base layer`, `Using default fx mask (all muscles disabled, all transforms enabled)` and `Using custom fx mask`.

`UnityEngine.AvatarMaskBodyPart`: `Root` 0, `Body` 1, `Head` 2, `LeftLeg` 3, `RightLeg` 4, `LeftArm` 5, `RightArm` 6, `LeftFingers` 7, `RightFingers` 8, `LeftFootIK` 9, `RightFootIK` 10, `LeftHandIK` 11, `RightHandIK` 12, `LastBodyPart` 13 (count).

The official page says any mask on the first layer of the Additive controller is ignored `[docs: playable-layers]`.

### 1.4 Weight blending

Each slot holds `{active, goalWeight, blendDuration, flag}`. `AvatarPlayableController.Update` `[disasm 2026.4.1: @0x26A35DC]` does this for each active slot, once per frame:

1. If the current weight equals the goal, stop.
2. If `blendDuration <= 0`, set the goal weight.
3. Otherwise move the weight linearly toward the goal by `deltaTime / blendDuration`.

`blendDuration` is therefore the time for a full 0 to 1 change. Going from 0.5 to 1 takes half of it.

The same rule applies to a layer inside a controller (`VRC_AnimatorLayerControl`). The layer index must be at least 1 and below the layer count. Index 0 is ignored. `[disasm 2026.4.1: @0x26A59E8]`

Slots 1, 2 and 5 start with a blend duration of 2.0 s; all others start with 0. On a humanoid, these three slots are disconnected from the mixer once they finish at weight 0.

`[docs: state-behaviors]` says that leaving the state during a blend sets the goal weight at once. The behaviour classes in this build only override `OnStateEnter`, and the blend runs in `Update`, so no code path for that was found. Treat the official sentence as unconfirmed for this build.

### 1.5 Stations

| Slot | When the blend starts | When it ends |
|---|---|---|
| 1 `STATION_SITTING` | Head and hands set to Tracking; hip and feet set to Animation. At weight 1 the client enters pose space. | Pose space is left; tracking is restored |
| 5 `STATION_ACTION` | Head, hands, hip, feet and fingers set to Animation. Eyes and mouth do not change. | The same parts are set to Tracking |

The tracking values are those of `VRC_AnimatorTrackingControl` (section 2.4).

### 1.6 What each pose controller is for

TPose supplies the measuring pose (viewpoint, wingspan, wrist alignment). IKPose supplies the bend direction of elbows and knees. Sitting plays while seated, and its pose is also used to calibrate the viewpoint `[docs: playable-layers]`.

## 2. State behaviours

Every behaviour is a `StateMachineBehaviour`. The SDK base class `VRC_X` in `VRCSDKBase` has a concrete subclass `VRCX` in `VRCSDK3A`, and the serialized MonoBehaviour refers to the subclass. The client attaches its handlers through static `Initialize` delegates. All handlers run on `OnStateEnter`, except where a row says otherwise.

All classes have `string debugString`. It is logged only for the local player's avatar.

| Behaviour | Runs on | Handler |
|---|---|---|
| `VRC_PlayableLayerControl` | every client | `@0x26A8B50` |
| `VRC_AnimatorLayerControl` | every client | `@0x26A95F4` |
| `VRC_AvatarParameterDriver` | every client, or local only if `localOnly` | `@0x26A9B40` |
| `VRC_AnimatorTrackingControl` | every client | `@0x269F294` |
| `VRC_AnimatorLocomotionControl` | local player only | `@0x26AA17C` |
| `VRC_AnimatorTemporaryPoseSpace` | local player only | `@0x26AA6B4` |
| `VRC_AnimatorPlayAudio` | nothing on iOS | `@0x26A797C`, `@0x26AA6B0` |
| `VRC_AnimatorFaceTrackingBlendshapesSet` | every client whose avatar has the face tracking controller | `@0x2B6DDC4` |

### 2.1 VRC_PlayableLayerControl

| Field | Type | Notes |
|---|---|---|
| `layer` | `BlendableLayer` | `Action` 0, `FX` 1, `Gesture` 2, `Additive` 3 |
| `goalWeight` | float | 0 to 1 |
| `blendDuration` | float | seconds, see 1.4 |
| `outputParamHash` | int | hidden |

Slot mapping: Action to 6 (generic 2), FX to 7 (generic 3), Gesture to 4, Additive to 3. Gesture and Additive are ignored on generic avatars. The Base layer cannot be blended.

### 2.2 VRC_AnimatorLayerControl

| Field | Type | Notes |
|---|---|---|
| `playable` | `BlendableLayer` | same values and mapping as 2.1 |
| `layer` | int | index inside the controller; 0 is ignored |
| `goalWeight` | float | 0 to 1 |
| `blendDuration` | float | seconds |

### 2.3 VRC_AvatarParameterDriver

Fields: `List<Parameter> parameters`, `bool localOnly`. The entries run in order.

| `Parameter` field | Type | Used by |
|---|---|---|
| `type` | `ChangeType`: `Set` 0, `Add` 1, `Random` 2, `Copy` 3 | all |
| `name` | string | destination |
| `source` | string | Copy |
| `value` | float | Set, Add |
| `valueMin`, `valueMax` | float | Random on Int and Float |
| `chance` | float, 0 to 1 | Random on Bool |
| `preventRepeats` | bool | Random on Int |
| `convertRange` | bool | Copy |
| `sourceMin`, `sourceMax`, `destMin`, `destMax` | float | Copy with `convertRange` |

Operations `[disasm 2026.4.1: VRCPlayableManager @0x26A9B40]`:

| Type | Result |
|---|---|
| Set | `value` |
| Add | current value + `value` |
| Random, Bool | 1 if `Random.Range(0, 1) < chance`, else 0 |
| Random, Int | uniform integer from `(int)valueMin` to `(int)valueMax`, both included |
| Random, Int, `preventRepeats` | picks from `valueMin` to `valueMax - 1`, then adds 1 if the pick is at or above the current value |
| Random, Float | `Random.Range(valueMin, valueMax)` |
| Copy | the source value as a float |
| Copy, `convertRange` | `t = clamp01((v - sourceMin) / (sourceMax - sourceMin))`, or 0 when the source range is about zero; result `destMin + t * (destMax - destMin)` |

`destMin` may be larger than `destMax`, which inverts the mapping.

The result is stored through one setter `[disasm 2026.4.1: @0x19816F0]`: Int truncates toward zero, Bool is true for any non-zero value, and synced parameters are clamped to their network range (section 5.3).

Name lookup `[disasm 2026.4.1: @0x26A8E08]`:

- Names are resolved by `Animator.StringToHash` in the avatar's parameter table.
- At avatar setup, a name that is missing from the table but exists as an animator controller parameter is added to it. It is unsynced and starts at the controller's default value. Any other unknown name is skipped.
- A destination must be writable. Built-in parameters are not, so they are ignored as destinations.
- A built-in parameter is accepted as a Copy source.

Two differences from `[docs: state-behaviors]`:

- The page says built-ins "do not work as source parameters". The lookup in this build has an explicit path that lets read-only parameters through for sources.
- The page says conversion to Int rounds down. The client truncates toward zero, which differs for negative values.

### 2.4 VRC_AnimatorTrackingControl

`TrackingType`: `NoChange` 0, `Tracking` 1, `Animation` 2.

| Field | Target in the client |
|---|---|
| `trackingHead`, `trackingLeftHand`, `trackingRightHand`, `trackingHip`, `trackingLeftFoot`, `trackingRightFoot` | `IkController` |
| `trackingLeftFingers`, `trackingRightFingers` | `HandProcessor` |
| `trackingEyes` | `EyeLookController`; disabled when set to Animation |
| `trackingMouth` | `LipSyncController` and jaw; enabled only when set to Tracking |

Eyes and mouth are also passed to `VRCAvatarFaceTrackingController`. The setting holds until another behaviour changes it `[docs: state-behaviors]`. The same page says that setting all tracked points to Animation makes remote clients play the animation itself instead of the networked IK pose.

### 2.5 VRC_AnimatorLocomotionControl

One field: `bool disableLocomotion`. It sets a flag on the local `InputStateController`.

### 2.6 VRC_AnimatorTemporaryPoseSpace

| Field | Type | Notes |
|---|---|---|
| `enterPoseSpace` | bool | true enters, false leaves |
| `fixedDelay` | bool | unit of `delayTime` |
| `delayTime` | float | seconds if `fixedDelay`, else normalized state time |

If `delayTime <= 0` it applies on enter. Otherwise it applies once from `OnStateUpdate` when the elapsed value reaches `delayTime`. Leaving the state earlier means it never applies. `[disasm 2026.4.1: VRC_AnimatorTemporaryPoseSpace @0xEC55F8C, @0xEC56010]`

### 2.7 VRC_AnimatorPlayAudio

| Field | Type | Notes |
|---|---|---|
| `Source` | `AudioSource` | hidden, resolved from `SourcePath` |
| `SourcePath` | string | relative to the avatar root |
| `PlaybackOrder` | `Order` | `Random` 0, `UniqueRandom` 1, `Roundabout` 2, `Parameter` 3 |
| `ParameterName` | string | clip index when the order is `Parameter` |
| `Volume`, `Pitch` | Vector2 | min and max of a random value |
| `Clips` | `AudioClip[]` | |
| `Loop` | bool | |
| `VolumeApplySettings`, `PitchApplySettings`, `ClipsApplySettings`, `LoopApplySettings` | `ApplySettings` | `AlwaysApply` 0, `ApplyIfStopped` 1, `NeverApply` 2 |
| `DelayInSeconds` | float | delay of play on enter |
| `PlayOnEnter`, `StopOnEnter`, `PlayOnExit`, `StopOnExit` | bool | |
| `playbackIndex` | int | hidden |

`ApplyIfStopped` applies when the source is not playing `[disasm 2026.4.1: @0xEC55110]`.

On the iOS build both client handlers are empty functions, so this behaviour does nothing there. Desktop has a full handler, see [Desktop differences](desktop-differences.md). On other platforms `[docs: state-behaviors]` gives these limits: volume 0 to 1, pitch -3 to 3, delay 0 to 60 s. It also says the behaviour is disabled if the source is not found on first use.

### 2.8 VRC_AnimatorFaceTrackingBlendshapesSet

Field: `List<BlendSet> blendSets`.

| `BlendSet` field | Type | Notes |
|---|---|---|
| `type` | `SourceType` | `Value` 0, `Parameter` 1 |
| `sourceParameter` | string | read once, on enter `[docs: state-behaviors]` |
| `blendshapesSetName` | string | set name on the descriptor |
| `weight` | float | 0 to 1 |
| `convertRange`, `sourceMin`, `sourceMax`, `destMin`, `destMax` | bool, floats | as in 2.3 |
| `lerpSpeed` | float | weight change per second, 0 to 100; 0 is instant |

What the handler does on state entry `[disasm 2026.4.1: VRCAvatarFaceTrackingController @0x2B6DDC4, entry parser @0x2B6E1D4, range conversion @0x2B6EAE4, target setter @0x2B6EBEC]`:

1. Find the controller registered for this animator. Without one, nothing happens.
2. On the first entry, parse `blendSets` and cache the result per behaviour. Only the first 64 entries are used. More than 64 logs a warning. An entry is skipped if its set name is empty or not on the descriptor, or if its speed is not a finite number.
3. For each entry, take `weight`, or read `sourceParameter` as a float.
4. If `convertRange` is on, map the source range to the destination range. The position inside the source range is clamped to 0 to 1.
5. Clamp the result to 0 to 1. NaN and infinity are skipped.
6. Store it as the target weight of the set, with the speed and the current frame number. A later entry for the same set replaces an earlier one.

The handler does not check whether the wearer has live face tracking.

## 3. Expression menu

`VRCExpressionsMenu` is a ScriptableObject with `Parameters` (reference to the parameter asset) and `List<Control> controls`. `MAX_CONTROLS` is 8 per menu. Submenus are references to other menu assets. `[decomp 2026.4.1: VRCSDK3A/VRC/SDK3/Avatars/ScriptableObjects/VRCExpressionsMenu.cs]`

| Value | `ControlType` | Behaviour `[docs: expression-menu-and-controls]` | `subParameters` |
|---|---|---|---|
| 101 | `Button` | Sets the parameter, then resets it after about a second | none |
| 102 | `Toggle` | Sets the parameter while on, resets it when off | none |
| 103 | `SubMenu` | Opens `subMenu`; may set `parameter` while open | none |
| 201 | `TwoAxisPuppet` | Joystick, -1 to 1 | 2: horizontal, vertical `[uncertain: order from the page's later wording; its table says vertical first]` |
| 202 | `FourAxisPuppet` | Joystick, 0 to 1 each | 4: up, right, down, left |
| 203 | `RadialPuppet` | Dial, 0 to 1 | 1: rotation |

`Control` fields: `name`, `icon` (Texture2D), `type`, `parameter {name, hash}`, `float value`, `style` (`Style1` 0 to `Style4` 3), `subMenu`, `subParameters[]`, `labels[] {name, icon}`.

For a puppet, `parameter` is optional and is set to `value` while the puppet is open. When the puppet closes, its axis parameters keep their last value `[docs: expression-menu-and-controls]`. While it is open, each axis parameter uses a puppet channel (section 5.5).

If the avatar has no custom expressions, the client uses its own default menu and parameters, held by `ActionMenuController` `[disasm 2026.4.1: AvatarPlayableController @0x26A4080]`.

## 4. Avatar parameters

### 4.1 Expression parameter asset

`VRCExpressionParameters.Parameter` `[decomp 2026.4.1: VRCSDK3A/VRC/SDK3/Avatars/ScriptableObjects/VRCExpressionParameters.cs]`:

| Field | Type | Default | Meaning |
|---|---|---|---|
| `name` | string | | |
| `valueType` | `ValueType` | | `Int` 0, `Float` 1, `Bool` 2 |
| `saved` | bool | true | Persist on this device (section 6) |
| `defaultValue` | float | | |
| `networkSynced` | bool | true | Counts toward the bit budget |
| `bitWidth` | byte | 8 | Int and Float only |
| `useCustomLerpDuration` | bool | | |
| `customLerpDuration` | float | | seconds |
| `flippedRepresentation` | bool | | Swaps the default signedness |

The enum order (Int, Float, Bool) is not the order of the client's runtime type (Unknown 0, Bool 1, Int 2, Float 3).

| Limit | Value |
|---|---|
| `MAX_PARAMETER_COST` | 256 bits, synced parameters only |
| `MAX_PARAMETER_COUNT` | 8192, synced and unsynced |
| `MinBitWidth`, `MaxBitWidth` | 2, 8 |
| `MinLerpDuration`, `MaxLerpDuration` | 0, 300 s |

| Type | Cost | Default sign | Synced range at 8 bits |
|---|---|---|---|
| Bool | 1 bit | unsigned | false, true |
| Int | `clamp(bitWidth, 2, 8)` | `Unsigned` 0 | 0 to 255; signed -128 to 127 |
| Float | `clamp(bitWidth, 2, 8)` | `Signed` 1 | -1 to 1; unsigned 0 to 1 |

Sources: `[disasm 2026.4.1: VRCExpressionParameters GetBitWidthByType @0xEBF45C0, CalcTotalCost @0xEBF4544, IsWithinBudget @0xEBF46C4, GetRepresentationByType @0xEBF4890]`. The older `TypeCost` helper (Bool 1, others 8) is marked obsolete. Older descriptions of this asset have no bit width and always cost 8 bits per Int or Float.

If a name appears twice, the first definition wins. The client logs `Avatar Expression Parameter '{0}' duplicate definition, New definition will be ignored and original type ...`.

The stock controllers use `VRCEmote` (Int, 1 to 16), `VRCFaceBlendH` and `VRCFaceBlendV` (Float, -1 to 1) `[docs: animator-parameters]`.

### 4.2 Built-in parameters

`AvatarAnimParamController` registers these on every avatar. All are read-only to the menu, drivers and OSC. None uses the synced parameter budget: every client computes them itself from the pose stream, voice and player state. `[disasm 2026.4.1: AvatarAnimParamController registration @0x263FE78, names @0x2640EC8]`

The id column is the client's internal index. The source column is the official sync type `[docs: animator-parameters]`: IK, Playable and Speech describe which data the remote value comes from.

| Id | Name | Type | Range or meaning | Source |
|---|---|---|---|---|
| 0 | `VelocityX` | Float | m/s, sideways | IK |
| 1 | `VelocityY` | Float | m/s, vertical | IK |
| 2 | `VelocityZ` | Float | m/s, forward | IK |
| 3 | `AngularY` | Float | yaw rate, rounded to a multiple of 8 | IK |
| 4, 5 | `Upright` | Float | 0 prone to 1 standing; starts at 1 | IK |
| 6 | `Seated` | Bool | | IK |
| 7 | `InStation` | Bool | | IK |
| 8 | `Grounded` | Bool | starts true | IK |
| 9 | `AFK` | Bool | | IK |
| 10, 11 | `GestureLeft`, `GestureRight` | Int | 0 to 7, see below | IK |
| 12, 13 | `GestureLeftWeight`, `GestureRightWeight` | Float | 0 to 1 | Playable |
| 14 | `Viseme` | Int | 0 to 14; 0 to 100 in jaw-flap mode | Speech |
| 15 | `Voice` | Float | 0 to 1 | Speech |
| 16 | `TrackingType` | Int | 0 to 6, see below | Playable |
| 17 | `VRMode` | Int | 0 or 1 | IK |
| 18 | `MuteSelf` | Bool | | Playable |
| 19 | `Earmuffs` | Bool | | Playable |
| 20 | `IsLocal` | Bool | true on the wearer's client only | None |
| 21 | `AvatarVersion` | Int | 3 for an SDK3 avatar, else 2 | IK |
| 22 | `VelocityMagnitude` | Float | length of the velocity | IK |
| 23 | `ScaleFactor` | Float | current height / default height | Playable |
| 24 | `ScaleFactorInverse` | Float | `1 / max(ScaleFactor, 0.0001)` | Playable |
| 25 | `ScaleModified` | Bool | heights differ by more than 0.001 m | Playable |
| 26 | `EyeHeightAsPercent` | Float | `(height - 0.2) / 4.8`, not clamped | Playable |
| 27 | `EyeHeightAsMeters` | Float | metres | Playable |
| 28 | `IsOnFriendsList` | Bool | wearer is a friend of the viewer; false locally | Other |
| 29 | `PreviewMode` | Int | section 4.6 | None |
| 30 | `IsAnimatorEnabled` | Bool | starts true; false one frame before the animator is disabled `[docs: animator-parameters]` | None |
| 31 | `UserEyeTracking` | Bool | eye tracking data is available | Other |
| 32 | `UserFaceTracking` | Bool | face tracking is active | Other |

SDK2 avatars use older names for some of these: `MovementX`, `MovementZ`, `HeightScale`, `HeightScaleNOMOVE`, `HandGestureLeft` and `HandGestureRight`. Id 5 is that legacy `HeightScaleNOMOVE` slot.

Gesture values `[docs: animator-parameters]`: 0 Neutral, 1 Fist, 2 HandOpen, 3 FingerPoint, 4 Victory, 5 RockNRoll, 6 HandGun, 7 ThumbsUp.

Viseme values `[docs: animator-parameters]`: 0 sil, 1 pp, 2 ff, 3 th, 4 dd, 5 kk, 6 ch, 7 ss, 8 nn, 9 rr, 10 aa, 11 e, 12 ih, 13 oh, 14 ou.

`TrackingType` is the internal `IkController` enum. Values above 6 are reported as 0 `[disasm 2026.4.1: @0x2641890]`:

| Value | Client name | Meaning |
|---|---|---|
| 0 | `Init` | Not initialised |
| 1 | `None` | Generic rig, no IK |
| 2 | `Limb` | Hands only, transitional |
| 3 | `ThreePoint` | Head and hands. Also a desktop user when `VRMode` is 0 |
| 4 | `FourPoint` | Head, hands, hip |
| 5 | `FivePoint` | Head, hands, feet |
| 6 | `SixPoint` | Head, hands, hip, feet |

### 4.3 How the per-frame values are smoothed

`[disasm 2026.4.1: AvatarAnimParamController @0x2641F98]`

- `VelocityX` and `VelocityZ` move toward their target at 10 units per second squared. The current value is clamped to ±4 before each step, so the output does not reflect very high speeds exactly.
- `VelocityY` is copied directly.
- `AngularY` becomes `round(v / 8) * 8`.
- `Voice` moves toward `clamp01(level * 10)` with a factor of `15 * deltaTime`, and snaps when within 0.001.
- `UserEyeTracking` and `UserFaceTracking` come from the tracking manager for the local player. For remote players they come from flag bits received with the pose: any of `0x1800` for eyes, `0x2000` for face `[disasm 2026.4.1: @0x26409A8]`.

`AvatarVersion` differs from `[docs: animator-parameters]`, which gives 0 for an avatar that is not SDK3. This build writes 2.

### 4.4 Type mismatch

The client keeps one value per parameter and converts it when the animator parameter has another type.

| From | To | Result |
|---|---|---|
| Int | Float | exact |
| Int | Bool | not 0 |
| Float | Int | nearest, ties to even (`Convert.ToInt32`) |
| Float | Bool | not 0 |
| Bool | Int, Float | 0 or 1 |

This matches the official table (0.5 to 0, 1.5 to 2). NaN and infinity are ignored by the float setter `[disasm 2026.4.1: @0x1981234]`. The parameter driver uses the other setter, which truncates (section 2.3).

### 4.5 Smoothing of custom parameters

| Case | Result |
|---|---|
| `useCustomLerpDuration` is set | The value moves over `customLerpDuration`, on the local and on remote clients |
| Float on a puppet channel, remote avatar | Moves over a short automatic duration taken from `VRC.Networking.SimulationTime` |
| Everything else | Changes at once |

The first value received is always applied without smoothing. `[disasm 2026.4.1: @0x197FDE0, @0x1980774, @0x264192C]`

`[docs: animator-parameters]` says every remote Float is smoothed by default. In this build the automatic case checks for a puppet channel.

### 4.6 PreviewMode

`PreviewMode` is registered with value 0 on a normal in-world avatar, and no code was found that changes it there.

The menu preview does not use the normal parameter system. It writes fixed values straight to the preview animator `[disasm 2026.4.1: VRC.SimpleAvatarPedestal @0x1464B6C]`:

| Parameter | Value |
|---|---|
| `PreviewMode` | 1 |
| `Upright` | 1.0 |
| `Grounded` | true |
| `AvatarVersion` | 3 |
| `VRMode`, `TrackingType` | 0 |
| `Seated`, `InStation`, `AFK` | false |

The official use is an extra state in the Base controller, entered when `PreviewMode` equals 1 `[docs: animator-parameters/preview-mode]`.

## 5. Parameter sync

Class: `AvatarVariablesController`. The envelope is event 13; see [vrchat-photon.md](../protocol/vrchat-photon.md).

### 5.1 Layout

The synced values are packed into one 32-byte (256-bit) array. Each parameter has a bit offset and a width.

- The wearer assigns offsets in declaration order, with no padding `[disasm 2026.4.1: @0x20A42B4]`. Past 256 bits it logs `Total parameter bits exceeds budget ({0})` and stops assigning.
- Remote clients use the map from the avatar's API record, `syncedExpressionParameterMap`, when it is present. Its type is `Dictionary<string, SyncedParameterLayout>`. The key is the parameter name hash as a decimal string. A parameter that is not in the map is not synced.

`SyncedParameterLayout`: `byte bitOffset`, `byte bitWidth`, `bool isSigned`, `string type`.

The hash is `Animator.StringToHash(name)`. `[docs: animator-parameters]` says parameters match across platforms by position and type, not by name. That describes the offset rule. With the map present, a receiver finds the offset by name hash.

### 5.2 Message

FlatBuffers table `SyncPlayable` `[decomp 2026.4.1: VRC.Core.Networking/FlatBuffers32]`:

| Field | Type | Meaning |
|---|---|---|
| `StageParamsOffset` | int | Position of the parameter block |
| `Puppet` | `PuppetData`, optional | Puppet channels |
| `AvatarDiscriminator` | ushort | Checksum of the avatar id. A receiver drops the update when this differs from its own value for the avatar |

The parameter block is a sparse array: a bit mask of the bytes present, then only those bytes that differ from the baseline. That the baseline is all zero is `[uncertain]`; it is a static array and no write to it was found. A force-full flag sends all bytes, for example when a player joins `[disasm 2026.4.1: @0x20A2A94]`.

Only the 32-bit serializer is used. The 8-bit paths throw `NotImplementedException`.

`AvatarDiscriminator` is a Fletcher-16 checksum of the avatar id string, or 0 without an avatar id `[disasm 2026.4.1: AvatarVariablesController @0x20A4D9C, Hash.Fletcher16 @0xB60F224 and @0xB60F264]`:

```text
a = b = 0
for each byte c of the id string:
    a = (a + c) % 255
    b = (b + a) % 255
AvatarDiscriminator = a | (b << 8)
```

The bytes come from `Encoding.Default`. Avatar ids are plain ASCII, so the choice of encoding does not matter in practice.

### 5.3 Quantisation

`b` is the bit width. `[disasm 2026.4.1: encode @0x20A2FA8 (float), @0x20A2F58 (int); decode @0x20A3E10]`

| Type | Encode | Decode |
|---|---|---|
| Bool | 1 bit | |
| Int, unsigned | `clamp(v, 0, 2^b - 1)` | the raw value |
| Int, signed | `clamp(v, -2^(b-1), 2^(b-1) - 1) + 2^(b-1)` | raw - `2^(b-1)` |
| Float | `N = 2^b - 2`; `q = round((v - min) / (1 - min) * N)` | `min + (1 - min) * q / N` |

For Float, `min` is -1 when signed and 0 when unsigned.

- At 8 bits signed, `N` is 254. The step is 1/127, and `q = 127` is exactly 0.
- At 8 bits unsigned the step is 1/254.
- At 2 bits signed, only -1, 0 and 1 exist.
- The code `2^b - 1` is never produced.
- Signed ties round toward zero. Unsigned ties round to even.

A synced parameter is also clamped to its network range on the wearer's own client when it is set. An unsynced parameter is not clamped, and the wearer's animator sees the full 32-bit float.

### 5.4 Cadence

- An update is sent only when a value changed, by the avatar's owner, after initialisation.
- The minimum interval is **50 ms**, so at most 20 updates per second. A captured rate of about 20 Hz matches; see [vrchat-photon.md](../protocol/vrchat-photon.md).
- The official docs give other numbers: Playable sync every 0.1 to 1 s as needed, and IK sync every 0.1 s `[docs: animator-parameters]`.
- The class also stores `now + 10 * (1 + random)` seconds for every byte it sends. No method of the class reads that private array, so in this build it does nothing and there is no periodic resend `[disasm 2026.4.1: write in @0x20A53B4]`.

The interval comes from the serializer component, not from the parameter class `[disasm 2026.4.1: FlatBufferNetworkSerializer interval @0x1689A90, send loop @0x1692A70, send @0x1688A98]`. Rules for the objects of a player, first match wins:

| Condition | Interval | Default |
|---|---|---:|
| The component has `RequireFastRate` | `Minimum` | 50 ms |
| The local player is in VR | `VR` | 50 ms |
| The platform is Android or iOS | `Mobile` | 200 ms |
| Event 12 with active face tracking | the smaller of `Desktop` and 100 ms | 100 ms |
| Anything else | `Desktop` | 200 ms |

The defaults are static values that `GET /config` can replace `[disasm 2026.4.1: @0xB56A18C, @0x214FC64]`. The player prefab sets the components like this `[data 2026.4.1: iOS data.unity3d, resources.assets]`:

| Object | Sync type | Fast rate | Result |
|---|---|---|---|
| `VRCPlayer/AvatarParameters` (event 13) | manual | yes | up to 20/s, only after a change |
| `VRCPlayer` (event 12, pose and puppet channels) | continuous | no | VR 20/s; desktop 5/s, or 10/s with face tracking; mobile 5/s |
| `VRCPlayer/BigData` | manual | yes | up to 20/s, only after a change |

A player who is alone in the instance sends continuous data at most every 5 s `[disasm 2026.4.1: @0x1689FB8]`. Manual data is not affected.

### 5.5 Puppet channels

While a puppet control is open, its parameters move from the event 13 block to the continuous pose stream. There are 8 channels per avatar. Each holds the bit offset of its parameter, with `0xFF` meaning free, plus flags for float, bit width and sign. Running out logs `Ran out of free puppet channels!`. `[disasm 2026.4.1: AvatarVariablesController @0x20A26C4, @0x20A281C, @0x20A606C]`

Closing the control returns the parameter to normal sync.

### 5.6 What late joiners see

Late joiners receive the synced values through the force-full update. Animator state, unsynced parameters and layer weights are not sent. An avatar that must look the same for late joiners has to derive its state from synced parameters `[uncertain: follows from the message content in 5.2]`.

## 6. Saved parameters

Class `LocalAvatarPersistance`. It exists only on the local player's avatar.

Path: `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\LocalAvatarData\<usr_id>\<avtr_id>`. The file has no extension. It is compact JSON in UTF-8 without BOM. See also [local-files.md](../client/local-files.md).

```json
{
  "animationParameters": [
    { "name": "Clothing/Hat", "value": 1.0 },
    { "name": "VRCEmote", "value": 0.0 }
  ],
  "eyeHeight": 0.0,
  "legacyFingers": false
}
```

| Key | Type | Meaning |
|---|---|---|
| `eyeHeight` | number | Saved eye height in metres. 0 means not set; it is restored only when above 0 |
| `legacyFingers` | bool | Per-avatar finger mode |
| `animationParameters` | array | One entry per expression parameter with `saved` true |
| `animationParameters[].name` | string | The literal parameter name, not a hash. The hash is computed at load |
| `animationParameters[].value` | number | Int and Bool are stored as numbers too |

Rules:

- On load, an entry is applied only if the avatar still has a parameter with that name and it is still `saved`.
- A change to a saved parameter starts a 60 s timer, and the file is written when it ends. It is also written on avatar change and when the avatar is destroyed.
- Locally built test avatars are not saved.
- The stored value is the wearer's local float, so it can be finer than the network step.
- Names can repeat when the avatar's asset has duplicates. In a structural scan of 457 files, 33 had duplicate names, and the largest file had 647 entries. Every file had exactly these three top-level keys.

Saved values are per device and per account. They are not uploaded by this class.

## 7. Unity assets needed outside Unity

To evaluate an avatar's animation outside Unity you need these objects from the avatar bundle, plus the `Avatar` asset (class 90) for humanoid muscles. Read all of them through the type tree stored in the file, not through a fixed layout. See [unity-assetbundle.md](../protocol/unity-assetbundle.md) for the container and type tree format, and [vrchat-movement-avatars.md section 3](../protocol/vrchat-movement-avatars.md) for muscles.

The field names below are from the Unity 2022.3.22f1 release type tree `[public: https://github.com/AssetRipper/TypeTreeDumps]`, the version of the avatar bundles.

### 7.1 AnimationClip (74)

| Field | Content |
|---|---|
| `m_SampleRate`, `m_WrapMode`, `m_Legacy` | Playback settings |
| `m_MuscleClip.m_Clip.data` | The runtime curves, split into `m_StreamedClip`, `m_DenseClip` and `m_ConstantClip` |
| `m_MuscleClip.m_StartTime`, `m_StopTime`, `m_LoopTime`, `m_CycleOffset`, `m_Mirror` | Timing and looping |
| `m_ClipBindingConstant.genericBindings` | One entry per bound property: `path` hash, `attribute` hash, `typeID`, `customType`, `isPPtrCurve`, `isIntCurve`, `script` |
| `m_ClipBindingConstant.pptrCurveMapping` | Objects used by object-reference curves, such as material swaps |
| `m_RotationCurves`, `m_PositionCurves`, `m_ScaleCurves`, `m_EulerCurves`, `m_FloatCurves`, `m_PPtrCurves` | Editor-style curves with string paths; normally empty in non-legacy built clips `[uncertain: general Unity behaviour, not checked on a bundle]` |
| `m_Events` | Animation events |

Curve parts:

| Part | Fields |
|---|---|
| `StreamedClip` | `data` (u32 array), `curveCount`, `discreteCurveCount` |
| `DenseClip` | `m_FrameCount`, `m_CurveCount`, `m_SampleRate`, `m_BeginTime`, `m_SampleArray` |
| `ConstantClip` | `data` (one float per curve) |

Bindings store hashes. A path hash is turned back into a string with `m_TOS` of the `Avatar` or of the controller, or by hashing the transform paths of the hierarchy.

### 7.2 AnimatorController (91)

| Field | Content |
|---|---|
| `m_Controller.m_LayerArray` | Per layer: state machine index, synced layer index, `m_BodyMask`, `m_SkeletonMask`, `m_LayerBlendingMode`, `m_DefaultWeight`, `m_IKPass` |
| `m_Controller.m_StateMachineArray` | States, any-state transitions, selector (entry and exit) states, default state |
| `m_Controller.m_Values` | Parameters: `m_ID` (name hash), `m_Type`, `m_Index` |
| `m_Controller.m_DefaultValues` | Default float, int and bool values, addressed by `m_Index` |
| `m_TOS` | Map from hash to string for state, parameter and path names |
| `m_AnimationClips` | PPtr list; blend tree leaves refer to it by index |
| `m_StateMachineBehaviours` | PPtr list of MonoBehaviours, the behaviours of section 2 |
| `m_StateMachineBehaviourVectorDescription` | Maps `(state id, layer index)` to a range of that list |

`m_Type` uses `AnimatorControllerParameterType`: `Float` 1, `Int` 3, `Bool` 4, `Trigger` 9 `[decomp 2026.4.1: UnityEngine.AnimationModule]`.

Main nested structures:

| Structure | Fields that matter |
|---|---|
| `StateConstant` | transitions, blend trees, `m_Speed`, `m_SpeedParamID`, `m_TimeParamID`, `m_CycleOffset`, `m_WriteDefaultValues`, `m_Loop`, `m_Mirror` |
| `TransitionConstant` | conditions, `m_DestinationState`, `m_TransitionDuration`, `m_TransitionOffset`, `m_ExitTime`, `m_HasExitTime`, `m_HasFixedDuration`, `m_InterruptionSource`, `m_CanTransitionToSelf` |
| `ConditionConstant` | `m_ConditionMode`, `m_EventID` (parameter hash), `m_EventThreshold` |
| `BlendTreeNodeConstant` | `m_BlendType`, `m_BlendEventID`, `m_BlendEventYID`, `m_ChildIndices`, 1D, 2D or direct child data, `m_ClipID` |

### 7.3 AnimatorOverrideController (221)

`m_Controller` (PPtr to the base controller) and `m_Clips`, a list of `{m_OriginalClip, m_OverrideClip}`. Evaluate the base controller with the clips replaced. The official documentation supports only plain animator controllers in playable layer slots `[docs: playable-layers]`, so this class is more likely in worlds and stations.

### 7.4 AvatarMask (319)

`m_Mask` (u32 array, one entry per humanoid body part in the order of section 1.3) and `m_Elements`, a list of `{m_Path, m_Weight}`. An empty element list masks no transform.

Masks on layers inside a controller are not `AvatarMask` objects. They are compiled into `m_BodyMask` (three u32 words) and `m_SkeletonMask` (path hash and weight).

### 7.5 Evaluation order

1. Resolve the default controllers for `isDefault` entries. They ship with the client and the SDK, not with the avatar bundle.
2. Update all parameters (section 4).
3. Update the state machines of every controller, and run the state behaviours on state entry.
4. Blend layers within each controller by weight and mask.
5. Blend the controllers in the mixer order of section 1.2.
6. Apply IK and tracking on top, according to the tracking control state.

Steps 2 to 6 are a summary of this page and of normal Unity evaluation. The exact order of parameter update and animator evaluation within a frame was not measured `[uncertain]`.

For what the result drives, see [avatar-rendering.md](avatar-rendering.md) and [avatar-dynamics.md](avatar-dynamics.md).

## 8. Open questions

- Which two tracker states select `locomotionOff` (section 1). They are virtual getters on the tracking device classes, and only their callers were read. Naming the overrides would settle it.
- Whether desktop differs from the iOS build in any other handler. The SDK types are shared, but client code can be compiled per platform.

## 9. Sources

- Decompiled client 2026.4.1 (iOS, bundle 2026.4.10100): `VRCSDKBase`, `VRCSDK3A`, `VRC.Core.Networking`, `Assembly-CSharp` (`AvatarPlayableController`, `VRCPlayableManager`, `AvatarAnimParamController`, `AvatarVariablesController`, `LocalAvatarPersistance`, `OscAvatarController`), `UnityEngine.AnimationModule`.
- Disassembly of the same binary at the RVAs given in the text.
- Structural scan of local `LocalAvatarData` files: keys, types and counts only.
- Official documentation: <https://creators.vrchat.com/avatars/playable-layers>, <https://creators.vrchat.com/avatars/state-behaviors>, <https://creators.vrchat.com/avatars/expression-menu-and-controls>, <https://creators.vrchat.com/avatars/animator-parameters>, <https://creators.vrchat.com/avatars/animator-parameters/preview-mode>.
- Unity 2022.3.22f1 type trees: <https://github.com/AssetRipper/TypeTreeDumps>.
