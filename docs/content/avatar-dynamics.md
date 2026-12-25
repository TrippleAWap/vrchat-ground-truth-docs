# Avatar dynamics: PhysBones, contacts, constraints and raycasts

This page describes the four VRChat "dynamics" systems that avatars can carry: PhysBones, contacts, VRChat constraints and `VRCRaycast`.
It covers the serialized fields and what the client does with them each frame.
The build is iOS 2026.4.1 (bundle 2026.4.10100, arm64 IL2CPP). Desktop was not checked and may differ.
Performance-rank limits are on [avatar performance](avatar-performance.md). Animator parameters are on [avatar animation](avatar-animation.md).

**Evidence.** Field names, types, enum values and constants come from the decompile. Behaviour comes from disassembly, cited as `[disasm: Class.Method @0xRVA]`.
Most solver code also exists as Burst-compiled native code, which was not in the index. The managed fallback methods were read instead. Both should come from the same source, but float results can differ slightly `[uncertain]`.
`[uncertain]` marks an inference. `SPEC-GAP:` marks a known unknown. `[data: ...]` was read from the prefabs in the game data files.

## Frame order

All four systems are driven by `VRCDynamicsScheduler`.

| Step | Work | Source |
|---|---|---|
| 1 | Finish the previous dynamics job | [disasm: PreScheduleDynamics @0xB64D8A4] |
| 2 | Constraints, stage `PrePhysBone` | same |
| 3 | PhysBones | same |
| 4 | Constraints, stage `PostPhysBone` | same |
| 5 | Contact receivers | same |
| 6 | Wait for those jobs, then submit and complete avatar raycasts in the same call | [disasm: HandleFinishedPreScheduleDynamics @0xB64DC18, VRCRaycastHandler.UpdateRaycastHandler @0xEBF6E84] |
| 7 | Constraints, stage `PostLocalAvatarProcess` | [disasm: PostScheduleDynamics @0xB64DCC0] |
| 8 | Finish the frame and signal completion | [disasm: CompleteDynamicsFrame @0xB64DE14] |

`DynamicsUsage` records where a component lives. `DynamicsUsageFlags` is the matching filter mask.

| Usage | `DynamicsUsage` | `DynamicsUsageFlags` |
|---|---|---|
| Unassigned / Nothing | 0 | 0 |
| Avatar | 1 | 1 |
| World | 2 | 2 |
| Item | 3 | 4 |
| Everything | n/a | -1 |

## PhysBones

### Component fields

Class `VRCPhysBoneBase`. Defaults are from the constructor [disasm: VRCPhysBoneBase..ctor @0xB695900]. A blank default means zero, false or null.
Every field marked "curve" has a matching `AnimationCurve` named `<field>Curve`.

| Field | Type, range | Default | Notes |
|---|---|---|---|
| `version` | `Version` | 0 | The editor picks the latest version for new components ([docs](https://creators.vrchat.com/common-components/physbones)) |
| `integrationType` | `IntegrationType` | 0 | |
| `rootTransform` | Transform | | Empty means the component's own transform |
| `ignoreTransforms` | List of Transform | empty | |
| `ignoreOtherPhysBones` | bool | | |
| `endpointPosition` | Vector3 | 0,0,0 | Adds a virtual end bone when non-zero |
| `multiChildType` | `MultiChildType` | 0 | |
| `pull` | float 0..1, curve | 0.2 | |
| `spring` | float 0..1, curve | 0.2 | Shown as Momentum in Advanced mode |
| `stiffness` | float 0..1, curve | 0.2 | Used only in Advanced mode |
| `gravity` | float -1..1, curve | | Negative values push up |
| `gravityFalloff` | float 0..1, curve | | |
| `immobileType` | `ImmobileType` | 0 | |
| `immobile` | float 0..1, curve | | |
| `allowCollision`, `collisionFilter` | `AdvancedBool`, filter | True, all | Applies to global colliders |
| `radius` | float, curve | | |
| `colliders` | List of colliders | empty | Used regardless of `allowCollision` |
| `limitType` | `LimitType` | 0 | |
| `maxAngleX` | float 0..180, curve | 45 | Degrees |
| `maxAngleZ` | float 0..90, curve | 45 | Degrees, Polar only |
| `limitRotation` | Vector3 with X, Y and Z curves | 0,0,0 | |
| `allowGrabbing`, `grabFilter` | `AdvancedBool`, filter | True, all | Formerly `isGrabbable` |
| `allowPosing`, `poseFilter` | `AdvancedBool`, filter | True, all | Formerly `isPoseable` |
| `snapToHand` | bool | | |
| `grabMovement` | float 0..1 | 0.5 | |
| `maxStretch` | float, curve | | Multiple of the rest length |
| `maxSquish` | float 0..1, curve | | |
| `stretchMotion` | float 0..1, curve | | |
| `isAnimated` | bool | | Re-reads the animated rest pose every frame |
| `resetWhenDisabled` | bool | | |
| `parameter` | string | | Prefix for animator parameters |

`showGizmos`, `boneOpacity` and `limitOpacity` only affect the editor view.

| Enum | Values |
|---|---|
| `Version` | `Version_1_0`=0, `Version_1_1`=1 |
| `IntegrationType` | Simplified=0, Advanced=1 |
| `MultiChildType` | Ignore=0, First=1, Average=2 |
| `ImmobileType` | AllMotion=0, World=1 |
| `LimitType` | None=0, Angle=1, Hinge=2, Polar=3 |
| `AdvancedBool` | False=0, True=1, Other=2 |

**Curves.** The effective value is `base * curve(t)`. An empty curve counts as 1. `t` goes from the chain root to its end.
Pull, spring, stiffness, immobile, gravity falloff, stretch motion and max squish are clamped to 0..1 after the curve. Max stretch and the two angles are clamped to 0 or more. Gravity, radius and limit rotation are not clamped.
Bone values use `t = index / (maxIndex - 1)`. The radius uses `t = index / maxIndex` [disasm: CalcBoneRatio @0xB694ACC, CalcTransformRatio @0xB694BA0].

### Building a chain

[disasm: PhysBoneManager.AddChains @0xB67C48C]

| Children of a bone | Result |
|---|---|
| 1 | The bone points at that child |
| 2 or more, `Ignore` | The bone is not simulated |
| 2 or more, `First` | The bone points at the first child |
| 2 or more, `Average` | The bone points at the average child position |
| 0 | The bone points at `endpointPosition`. If that is zero, the bone is not simulated |

A chain with 0 bones or more than 256 is rejected with a logged error.
Fields are copied into the job at start, and copied again only when the component is flagged as changed.

### Simulation rate

PhysBones simulate at 60 Hz, whatever the frame rate.

- Each root accumulates time. Steps for a frame are `min(elapsed * 60, 6)`, and only the fraction is carried over. Time beyond 6 steps is dropped [disasm: UpdateRootsJob.Execute @0xB69117C].
- The step count is rounded up. Full steps save their state. The last, partial step only produces an interpolated pose, and the next frame starts again from the last full step [disasm: PhysBoneJob.Execute @0xB68A114].
- When a frame needs more than one step, the root transforms and collider positions are interpolated between steps.
- World scenes can pick the clock with `VRCPhysBoneRoot`. The automatic mode compares fixed time with real time, and switches after 8 better readings in a row [disasm: @0xB691304].

### Solver order per bone

[disasm: PhysBoneJob.SolveChain @0xB68B89C]. Bones are solved from root to tip. `R` is the rest tail position under the already solved parent.

1. Restore the bone's rest local position and its last local rotation.
2. Apply immobile: `tail = lerp(tail, immobileSpaceTail, immobile)`. AllMotion uses the space of the root's parent. World uses the scene root.
3. Skip the bone if it is shorter than 8e-6.
4. Apply gravity, pull, spring, stiffness and stretch motion. The formulas depend on the version.
5. If the bone is grabbed: `v = lerp(v, R - tail, grabMovement)`.
6. Add the velocity and clamp the length to `[rest * (1 - maxSquish), rest * (1 + maxStretch)]`.
7. Resolve collisions.
8. Apply the angle limit and write the rotation. Stretch is written as a changed bone length.

Limits run after collisions, so a limit can push a bone into a collider.

**Version 1.1**

```text
if gravity != 0 and the bone is not grabbed or posed:
    s = |gravity|
    if falloff > 0: s *= lerp(1 - falloff, 1, min(1, 1 - dot(restGravityDir, down)))
    R direction = lerp(R - begin, sign(gravity) * down * length, s), rescaled to the rest length

Simplified:  v = lerp((R - tail) * pull, prevV, min(1, spring * 0.99))
Advanced:    v = prevV * spring
             v += (R - (tail + v)) * pull
             v += (prevVector - ((tail + v) - begin)) * stiffness
```

Then `stretchMotion` blends the bone length between its normal length (0) and the free length (1).

**Version 1.0** differs in these ways:

- Gravity is a force. In Advanced it is added to the velocity as `down * length * gravity`. In Simplified only the part across the bone is used.
- Stiffness adds `prevVector * stiffness` to the velocity instead of holding the previous direction.
- The length moves toward rest by `(rest - length) * pull * 0.5` per step. `stretchMotion` is not used.

In 1.1 gravity only moves the rest target, so a positive `pull` is needed for it to act. The [official docs](https://creators.vrchat.com/common-components/physbones) describe the same change.

### Limits

[disasm: ApplyAngleLimits @0xB690950]

| Type | Effect |
|---|---|
| Angle | Clamps the bone to a cone of `maxAngleX` around the limit axis |
| Hinge | Projects the bone onto a plane, then clamps to `maxAngleX` |
| Polar | Clamps the two angles separately, to `maxAngleX` and `maxAngleZ` |

`limitRotation` rotates the limit's own axes.

### Colliders

Class `VRCPhysBoneColliderBase`. Defaults are from [disasm: VRCPhysBoneColliderBase..ctor @0xB697058].

| Field | Type | Default | Notes |
|---|---|---|---|
| `rootTransform` | Transform | | |
| `shapeType` | Sphere=0, Capsule=1, Plane=2 | 0 | |
| `insideBounds` | bool | | Keeps bones inside the shape |
| `radius` | float | 0.5 | |
| `height` | float | 2 | Along Y, includes both end caps |
| `position`, `rotation` | Vector3, Quaternion | identity | |
| `bonesAsSpheres` | bool | | |
| `globalCollision` | `AdvancedBool` | False | Lets the collider affect other PhysBones |
| `globalCollisionAllowSelf`, `globalCollisionAllowOthers` | bool | true | Used with `Other` |
| `globalCollisionFlags` | `DynamicsUsageFlags` | | |

How a hit is resolved [disasm: SolveCollisions @0xB6902F4]:

- Colliders are applied in order, and only the tail of the bone is moved. The bone length is clamped again after each hit.
- By default the nearest point on the bone segment is tested, with the radius interpolated along it. With `bonesAsSpheres` only a sphere at the tail is tested.
- A bone needs a radius above 0 to hit a sphere or capsule from outside. A plane or an `insideBounds` shape also works at radius 0.
- In Simplified mode a hit also removes 25% of the stored velocity. Advanced mode has no friction.

A chain uses its own `colliders` list first, then global colliders. Everything after the 32nd is ignored [disasm: UpdateCollidersForChain @0xB680D44].
An avatar can have at most 4 colliders with global collision ([docs](https://creators.vrchat.com/common-components/physbones)).

### Permissions

[disasm: IsInteractionAllowed @0xB6925A0, IsCollisionAllowed @0xB692670, IsGrabAllowed @0xB69275C]

A `PermissionFilter` has `allowSelf`, `allowOthers` and `contentTypes`.

| Setting | Result |
|---|---|
| False | Never |
| True | Always |
| Other | The same player needs `allowSelf`, another player needs `allowOthers`. The source usage must also be in `contentTypes` |

- The self/others test is skipped when either player id is -1.
- A global collision must pass the filters of both the collider and the bone.
- Grabs, and collisions between players, also need the interaction permission described under [networking](#networking).

### Grabbing and posing

- A sphere grab looks at bones whose radius is above 0 and picks the closest one that passes the filters. Chains that are already grabbed are skipped [disasm: AttemptGrab @0xB6867AC].
- The offset between hand and bone is kept. With `snapToHand` it is zero.
- A grabbed chain is solved with FABRIK: at most 16 iterations, stopping at an error of 0.01. Angle limits apply inside the loop [disasm: SolveGrabIK @0xB68E390].
- When a grab is released into a pose, the pose filter is checked first. If it passes, the grabbed bones become posed bones [disasm: ReleaseGrab @0xB687304].
- Grabbing a posed chain reuses the existing pose.

### Animator parameters

The suffixes are appended to `parameter`.

| Suffix | Type | Value |
|---|---|---|
| `_IsGrabbed` | bool | The chain is grabbed |
| `_IsPosed` | bool | The chain is posed |
| `_Angle` | float 0..1 | Largest angle between the rest and current root-to-end direction, divided by 180 degrees |
| `_Stretch` | float 0..1 | `(length - rest) / (max - rest)`, largest over the chain ends |
| `_Squish` | float 0..1 | `(rest - length) / (rest - min)`, largest over the chain ends |

The floats are written every frame [disasm: UpdateChains @0xB68050C].

### Execution groups and hard limits

A chain depends on a PhysBone above it in the hierarchy and on the colliders in its own list. This sorts chains into execution groups. Groups run one after another, and chains inside a group run in parallel [disasm: UpdateExecutionGroups @0xB6834F0, GetKnownDependencies @0xB692968].
A cyclic dependency logs a warning. The log text says it usually means a collider that runs one frame late.

| Limit | Value |
|---|---|
| Bones per chain | 256 |
| Colliders per chain | 32 |
| Execution groups | 8 for avatars and items, 64 for worlds [disasm: get_MaximumExecutionGroups @0xB692BE4] |
| Steps per frame | 6 |
| Size of a chain's bounds | 10 m |
| Grab ray length | 1000 m |
| Shapes in one collision scene | 5120: 1024 world, 4096 other |
| Collision events | 2560 |

## Contacts

### Shared fields

Class `ContactBase`, used by senders and receivers. Defaults are from [disasm: ContactBase..ctor @0xB668E3C].

| Field | Type | Default | Notes |
|---|---|---|---|
| `rootTransform` | Transform | | |
| `shapeType` | Sphere=0, Capsule=1, Box=2 | 0 | |
| `radius` | float | 0.5 | Capped at 3 m after scaling |
| `height` | float | 2 | Capsule, along Y. Capped at 6 m after scaling |
| `size` | Vector3 | 1,1,1 | Box. Capped at 6 m per axis ([docs](https://creators.vrchat.com/common-components/contacts)) |
| `position`, `rotation` | Vector3, Quaternion | identity | |
| `localOnly` | bool | false | |
| `contentTypes` | `DynamicsUsageFlags` | Everything | |
| `collisionTags` | List of string | empty | Case sensitive |

`MAX_SIZE` is 6 and `MAX_COLLISION_TAGS` is 16. Extra tags are removed with a warning [disasm: ValidateTagsList @0xB66862C].
A `localOnly` contact on another player's avatar is refused at initialization [disasm: DynamicsSetup, contact callback @0x2224FD0].

### Receiver fields

Defaults are from [disasm: ContactReceiver..ctor @0xB673D38].

| Field | Type | Default |
|---|---|---|
| `allowSelf`, `allowOthers` | bool | true |
| `useFaceProximity` | bool | false |
| `receiverType` | Constant=0, OnEnter=1, Proximity=2 | 0 |
| `parameter` | string | |
| `minVelocity` | float | 0.05 |
| `writeToMaterials`, `writeToMaterialsContactTags` | bool | false |
| `separateShaderParameter` | string | |
| `shaderTargetRenderers` | Renderer[] | empty |
| `advancedParameters` | flags | None |

World and Item receivers always behave as Proximity, whatever `receiverType` says [disasm: get_EffectiveReceiverType @0xB66BB44].
The official docs list a receiver property called `Value`. This build has no such serialized field, and the client writes 1 [disasm: UpdateParameter @0xB66FD38].

### When a contact counts

A pair must pass every test [disasm: ValidateCollider @0xB6713E4, ValidateColliderPermissions @0xB67160C]:

1. The sender's usage is in the receiver's `contentTypes`, and the receiver's usage is in the sender's.
2. If both are Avatar or Item, the receiver's `allowSelf` or `allowOthers` must allow the owner. World contacts skip this test.
3. They share at least one tag.
4. Contacts between players need the interaction permission described under [networking](#networking).

### Values

| Type | Value |
|---|---|
| Constant | 1 while at least one sender is inside, otherwise 0 |
| OnEnter | 1 when a sender enters faster than `minVelocity`, set back to 0 on a following update |
| Proximity | 0..1, computed every frame |

- Only OnEnter uses `minVelocity`. The relative speed must be greater than it, not equal [disasm: AttemptAddCollision @0xB67008C].
- With several senders, Proximity uses the highest value [disasm: UpdateReceivers.Execute @0xB66BD3C].

Proximity by receiver shape [disasm: CalcProximity @0xB66CEF4]:

| Receiver | Formula |
|---|---|
| Sphere | `1 - distance(center, nearest point on the sender) / radius` |
| Capsule | The same, measured from the capsule's axis |
| Box | `1 - max(abs(x)/hx, abs(y)/hy, abs(z)/hz)`, with the sender's nearest point in box space and `h` the half size |
| Box with `useFaceProximity` | How far the sender reaches along local Z: 0 at the -Z face, 1 at the +Z face |

Contact velocity is smoothed. Each update moves it toward the measured velocity by `min(1, deltaTime * 30)` [disasm: UpdateVelocity @0xB641EC0].

### Advanced parameters

| Flag | Value | Suffix |
|---|---|---|
| `SenderType` | 0x01 | `_SenderType` |
| `SenderLocalPosition` | 0x02 | `_SenderLocalPositionX`, `Y`, `Z` |
| `SenderLossyScale` | 0x04 | `_SenderLossyScaleX`, `Y`, `Z` |
| `SenderVelocity` | 0x08 | `_SenderVelocityX`, `Y`, `Z` and `_SenderVelocityMagnitude` |
| `PointSeparation` | 0x10 | `_PointSeparation` |
| `ProximitySpeed` | 0x20 | `_ProximitySpeed`, Proximity receivers only |
| `CollisionTags` | 0x80000000 | `_CollisionTag_<tag>` for each tag on the receiver |

- They describe the nearest sender. Position and velocity are in the receiver's local space.
- `_PointSeparation` is -1 when nothing touches [disasm: SetAdvancedParameters @0xB671A20].
- `_SenderType` values: None=0, AvatarSelf=1, AvatarOther=2, World=3, Item=4.
- `writeToMaterials` sends up to 8 senders to up to 4 renderers. The shader properties start with `_VRChatContact_Transforms_` and `_VRChatContact_Data_`.

### Built-in tags

Any string works as a tag. These are the ones the SDK offers ([docs](https://creators.vrchat.com/common-components/contacts/built-in-contact-tags)).

| Group | Tags |
|---|---|
| Body | `Head`, `Torso`, `Hand`, `Foot`, `Finger`, `FingerIndex`, `FingerMiddle`, `FingerRing`, `FingerLittle` |
| Body, one side | `HandL`, `FootL`, `FingerL`, `FingerIndexL`, `FingerMiddleL`, `FingerRingL`, `FingerLittleL`, and the same with `R` |
| Elements | `Hot`, `Cold`, `Fire`, `Freezer`, `Wet`, `Water`, `Wind` |
| Combat | `Weapon`, `Shield`, `Damage`, `DamageBlunt`, `DamageSharp`, `Ammunition`, `Projectile` |
| Interaction | `Consumable`, `ConsumableFood`, `ConsumableDrink`, `Brush`, `Dye` |

Humanoid avatars get senders with the body tags automatically (same docs page). The client builds them from the descriptor's collider settings. A collider whose height is more than twice its radius becomes a capsule, otherwise a sphere [disasm: AvatarDynamicsPlayerSetup @0x2EE5C88].

## Constraints

### Shared fields

Class `VRCConstraintBase`.

| Field | Type | Default | Notes |
|---|---|---|---|
| `IsActive` | bool | false | |
| `GlobalWeight` | float | 1 | |
| `TargetTransform` | Transform | | Empty means the component's own transform |
| `SmoothingFactor` | float, 0 or more | 0 | |
| `SolveInLocalSpace` | bool | false | |
| `FreezeToWorld` | bool | false | |
| `RebakeOffsetsWhenUnfrozen` | bool | false | |
| `Locked` | bool | false | No effect in play mode, where the job always counts as locked [disasm: UpdateJobData @0xB65D218] |
| `Sources` | keyable list | empty | |

The first 16 sources are stored as separate fields, `source0` to `source15`. Later sources go in an overflow list that is marked as not keyable by animation.
Each source has `SourceTransform`, `Weight`, `ParentPositionOffset` and `ParentRotationOffset`. Only parent constraints use the two offsets.

### Types

| Type | Own fields |
|---|---|
| Position | `PositionAtRest`, `PositionOffset`, `AffectsPositionX/Y/Z` |
| Rotation | `RotationAtRest`, `RotationOffset`, `AffectsRotationX/Y/Z` |
| Scale | `ScaleAtRest`, `ScaleOffset`, `AffectsScaleX/Y/Z` |
| Parent | `PositionAtRest`, `RotationAtRest`, `AffectsPositionX/Y/Z`, `AffectsRotationX/Y/Z` |
| Aim | `RotationAtRest`, `RotationOffset`, `AffectsRotationX/Y/Z`, `AimAxis`, `UpAxis`, `WorldUp`, `WorldUpVector`, `WorldUpTransform` |
| LookAt | `RotationAtRest`, `RotationOffset`, `Roll`, `UseUpTransform`, `WorldUpTransform` |

The position, rotation and parent axis toggles default to on. For Aim, `AimAxis` defaults to +Z, and `UpAxis` and `WorldUpVector` default to +Y [disasm: VRCAimConstraintBase..ctor @0xB698108].

| `WorldUpType` | Value | Up direction [disasm: PerformAimAt @0xB652C78] |
|---|---|---|
| `SceneUp` | 0 | Scene up |
| `ObjectUp` | 1 | From the target toward `WorldUpTransform` |
| `ObjectRotationUp` | 2 | `WorldUpVector` rotated by `WorldUpTransform`. Without a transform, the vector itself |
| `Vector` | 3 | `WorldUpVector` |
| `None` | 4 | No up direction. The shortest rotation is used |

LookAt uses `ObjectUp` when `UseUpTransform` is on, otherwise `SceneUp`.

### How a constraint is solved

[disasm: VRCConstraintJob.Execute @0xB65070C, ProcessSource @0xB651EB8, FinalizeLocalScaleResult @0xB652A5C]

1. Skip the constraint if it is inactive, or if it has no sources and is not frozen.
2. Combine the sources. Each weight is divided by the total weight.
3. Blend from the at-rest value to the result by `GlobalWeight`.
4. If `SmoothingFactor` is above 0, blend from the current pose by `1 - exp(-deltaTime / SmoothingFactor)`.
5. Put back the original value on axes that are switched off.
6. Write the local position, rotation and scale. World-space results are converted to local space.

| Channel | Combination |
|---|---|
| Position | Weighted sum of the source positions plus the offset |
| Rotation | The first source, then a normalized lerp toward each next source by its divided weight |
| Scale | Product of `abs(scale) ^ weight`, with the sign kept |

- Rotation depends on source order with three or more sources. Three equal weights give shares of about 4/9, 2/9 and 3/9.
- For parent constraints, `ParentPositionOffset` follows the source's position and rotation but ignores its scale.
- If the total weight is 0, the target goes to its at-rest values on every axis, including axes that are switched off.
- With exactly one source, a position constraint still uses a weight below 1. It blends between its position offset and the source by that weight.
- A rotation constraint does not. One rotation source with any weight above 0 is followed in full, because its weight is divided by itself. Only `GlobalWeight` blends it. A single negative weight takes a separate path that replaces the source with a rotation built from the constraint's own offset [disasm: Execute @0xB65184C, @0xB651908].
- `SolveInLocalSpace` uses the sources' local values instead of their world values.

**Freeze to world.** On the first frozen update, the target's world position, rotation and scale are stored. The constraint then holds them and ignores its sources and `GlobalWeight`. Only enabled axes are held. When it is switched off, `RebakeOffsetsWhenUnfrozen` bakes new offsets.

**Bake methods.** `ActivateConstraint` bakes the at-rest values and offsets, then sets active and locked [disasm: @0xB657F08]. `ZeroConstraint` clears the offsets, solves once, then bakes the at-rest values [disasm: @0xB657FE4].

### Order

A constraint gets a stage from how it relates to PhysBones [disasm: EstablishPlayerLoopStage @0xB65CEAC, DeterminePhysBoneDependency @0xB65CD78].

| Stage | Value | Used for |
|---|---|---|
| `PrePhysBone` | 1 | A PhysBone root sits under the target, and the constraint does not depend on any PhysBone |
| `PostPhysBone` | 2 | Everything else, including constraints with no PhysBone relation |
| `PostLocalAvatarProcess` | 3 | Constraints with the flag `DependsOnLocalAvatarProcessing`. Never set in this build |

The stage is passed along dependencies, so a constraint does not run in an earlier stage than one it depends on.

`DependsOnLocalAvatarProcessing` is an internal property. Its setter @0xB657EF4 has no caller in the iOS binary, and nothing else writes the field, so stage 3 stays empty there. A desktop build could set it `[uncertain]`.

Inside a stage, constraints are sorted into groups. Groups run one after another. Constraints in one group run in parallel, in batches of 32 [disasm: ScheduleExecutionJobs @0xB6619B4]. Constraint A runs before B when one of these is true [disasm: CalculateOrder @0xB6592CC]:

- Both have the same target and are on the same object, and A comes first in component order.
- B's target is under A's target.
- A source of B is A's target or is under it.

`MAX_DEPENDENCY_DEPTH` is 512 and `MAX_TRAVERSAL_STEPS` is 32768.

### Differences from Unity constraints

- VRChat adds a separate target transform, smoothing, local solving, freeze to world and rebake.
- Unity constraints on avatars are converted when the avatar loads ([docs](https://creators.vrchat.com/common-components/constraints)). The conversion method is `VRCConstraintManager.TryCreateSubstituteConstraint`.
- An animation cannot change the target transform (same docs page).

## Raycasts

Class `VRCRaycast`. `IVRCRaycast` is an empty marker interface used by the performance scanner. Defaults are from [disasm: VRCRaycast..ctor @0xEBF6324].

| Field | Type | Default | Notes |
|---|---|---|---|
| `version` | `Version_1_0`=0, `Version_1_1`=1 | 0 | The latest is 1.1 |
| `rootTransform` | Transform | | Empty means the component's own transform |
| `raycastDirection` | Vector3 | 0,0,1 | Local space |
| `distance` | float | 10 | 0, negative or invalid means 1000 |
| `applyTransformScale` | bool | false | Multiplies the distance by lossy scale Z |
| `collisionMode` | enum | 0 | See below |
| `customCollisionLayers` | LayerMask | 0 | |
| `resultTransform` | Transform | | Required in 1.0, optional in 1.1 |
| `applyRotation` | bool | false | |
| `alignmentAxis` | Vector3 | 0,1,0 | Axis that points along the hit normal |
| `behaviorOnMiss` | DoNothing=0, SnapToStart=1, SnapToEnd=2 | 0 | |
| `parameter` | string | | |

| `collisionMode` | Value | Layers [disasm: Awake @0xEBF4EA4] |
|---|---|---|
| `HitWorlds` | 0 | `Default`, `Environment` and layers 22 to 31 |
| `HitPlayers` | 1 | `Player`, `PlayerLocal` |
| `HitWorldsAndPlayers` | 2 | Both sets |
| `HitCustomLayers` | 3 | `customCollisionLayers` |

Behaviour [disasm: PopulateRaycastCommands @0xEBF5560, HandleRaycastResult @0xEBF5B44, CalculateEffectiveDistance @0xEBF57BC]:

- The distance never exceeds 1000 m.
- Version 1.0 ignores trigger colliders. Version 1.1 accepts triggers on the `Player` layer only.
- In 1.1, a mask with `Player` and other layers sends two rays. The closer hit wins.
- On a miss, the snap modes point the alignment axis back toward the ray's start if `applyRotation` is on.

| Suffix | Type | Hit | Miss |
|---|---|---|---|
| `_Hit` | bool | true | false |
| `_Ratio` | float | Hit distance / maximum, 0..1 | DoNothing keeps the last value, SnapToStart 0, SnapToEnd 1 |
| `_Distance` | float | Hit distance in metres | DoNothing keeps the last value, SnapToStart 0, SnapToEnd the maximum |

An avatar can have 80 raycasts, a limit shared with FinalIK components ([docs](https://creators.vrchat.com/avatars/avatar-components/raycast)).

## Networking

Dynamics are simulated on every client. Player actions and permissions are what gets sent.

| State | Synced? |
|---|---|
| PhysBone motion, collisions and parameters | No. Each client simulates its own copy, so views can differ slightly |
| Grabs | Yes, through `PhysBoneRecorder` |
| Poses | Yes, through the same component |
| Contacts, constraints and raycasts | No send path was found in the code that was read, so each client evaluates them `[uncertain]` |
| Permission to interact | Yes, event 60 |

The [docs](https://creators.vrchat.com/common-components/physbones) also say PhysBone parameters need no synced expression parameters, because every client runs the PhysBones.

### Grab and pose data

`PhysBoneRecorder` is a networked behaviour that is added at run time to the `BigData` child of the player object [disasm: AvatarDynamicsPlayerSetup.Start @0x2EE80A4]. It uses the 32-bit FlatBuffers path only: `CanSerialize32Bit` returns true and `CanSerialize8Bit` returns false.

| Table | Fields |
|---|---|
| `PhysBoneRecorder` | `Chains` (list of `PhysBoneChain`), `Bones` (list of `PhysBoneTransform`), `GrabL`, `GrabR` (`PhysBoneGrab`) |
| `PhysBoneGrab` | `ChainIdA` ulong, `ChainIdB` ulong, `Bone` byte, `Offset` Vector3 |
| `PhysBoneChain` | `ChainIdA` ulong, `ChainIdB` ulong, `BoneOffset` ushort, `BoneCount` byte |
| `PhysBoneTransform` | `BoneId` byte, `Position` half float, `Rotation` 10-bit quaternion |

`Chains` and `Bones` hold poses. Each chain points at a run of `Bones`, and only posed bones are written [disasm: PhysBoneRecorder, pose writer @0x222CCA4]. The receiver checks the bone and chain ranges and logs "data incorrect" when they are wrong [disasm: @0x222B008].
The low 64 bits of a chain id pack a type (bits 0 to 5), a network id (from bit 6), a sub id (from bit 24) and the actor number (from bit 32) [disasm: BuildChainId @0xB6927B4].
There is also a `ReleaseBones` RPC, sent to all players.

**Rate.** A grab, release or pose change sets a dirty flag, and only then is data sent. The serializer on `BigData` is manual with the fast rate, so the shortest interval is 50 ms, or 20 per second [data: player prefab in `data.unity3d`; disasm: NeedsSync @0x222F2DC, interval @0x1689A90]. The interval rules are in [Avatar animation](avatar-animation.md#54-cadence).

**Rotation.** Four components of 10 bits each, not smallest-three. Each goes from -1 to 1: `q = trunc((c + 1) * 0.5 * 1023)`, and back with `c = q / 1023 * 2 - 1`, then normalize. The byte layout is [VrcMoveQuaternionTenBit](../protocol/vrchat-movement-avatars.md).

`WorldPhysBoneRecorder` is a second object of the same class. The client creates one per world for PhysBones that belong to the world [disasm: @0x2D7914C].

### Interaction permission, event 60

`AvatarInteractionAuthorization` keeps, for each actor number, the set of actors that this player allows. The event layout is [VrcPhysBonesPermissions](../protocol/vrchat-photon.md).

- **Client to server:** event code 60 with an `int[]` of allowed actor numbers. With self interaction on, the client adds its own number [disasm: @0x221E830].
- **Server to client:** `int[][]`. In each inner array, the **last** element is the actor whose list it is. All elements before it are that actor's allowed set [disasm: @0x221D390; last element @0x3785268, all but the last @0x376B404 with iterator @0x8A585CC]. So `[[1, 1]]` means actor 1 allows actor 1, and `[[2, 3, 1]]` means actor 1 allows actors 2 and 3.
- **Check:** A and B can interact only if A allows B and B allows A. For the same player, their own list must contain them. An actor with no list allows nobody. Ids below 1 skip the check [disasm: @0x2220B7C, @0x12B9AC8].
- The same check is installed for PhysBones and for contacts [disasm: AvatarInteractionManager.Awake @0x12B92B8].

The local setting is None=0, Friends=1 or All=2, stored under `VRC_AV_INTERACT_LEVEL`. Self interaction is stored under `VRC_AV_INTERACT_SELF`.

## Open questions

- SPEC-GAP: the Burst-compiled code was not compared with the managed fallback.
- SPEC-GAP: the server side of event 60, and desktop behaviour in general.

## Sources

- [decomp 2026.4.1: VRC.Dynamics/VRC/Dynamics/VRCPhysBoneBase.cs, VRCPhysBoneColliderBase.cs, PhysBoneManager.cs, CollisionScene.cs]
- [decomp 2026.4.1: VRC.Dynamics/VRC/Dynamics/ContactBase.cs, ContactReceiver.cs, ContactManager.cs, DynamicsComponent.cs]
- [decomp 2026.4.1: VRC.Dynamics/VRC/Dynamics/VRCConstraintBase.cs, VRCConstraintJob.cs, VRCConstraintJobData.cs, VRCConstraintManager.cs, VRCConstraintGrouper.cs, VRCConstraintSourceKeyableList.cs, ManagedTypes/*.cs]
- [decomp 2026.4.1: VRCSDK3A/VRC/SDK3/Avatars/Components/VRCRaycast.cs, VRCRaycastHandler.cs]
- [decomp 2026.4.1: Assembly-CSharp/VRC/Dynamics/PhysBoneRecorder.cs, AvatarInteractionAuthorization.cs, DynamicsSetup.cs; Assembly-CSharp/AvatarInteractionManager.cs, AvatarDynamicsPlayerSetup.cs]
- [decomp 2026.4.1: VRC.Core.Networking/VRC/Core/Networking/FlatBuffers/FlatBuffers32/PhysBone*.cs]
- `[disasm: ...]` tags refer to the same build, 2026.4.1.
- Official docs: [PhysBones](https://creators.vrchat.com/common-components/physbones), [contacts](https://creators.vrchat.com/common-components/contacts), [constraints](https://creators.vrchat.com/common-components/constraints), [raycast](https://creators.vrchat.com/avatars/avatar-components/raycast)
