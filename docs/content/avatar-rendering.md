# Avatar rendering: from bundle to screen

This page describes what the client does between "the avatar bundle is on disk" and "the avatar is on screen", in order.
It covers avatar kinds, attaching, component and shader filtering, safety settings, scale, lip sync, eye look, hiding, head chop and the shader globals.
Numbers come from the iOS 2026.4.1 build unless noted. Desktop may differ, and the text says so where it is likely.

Related pages: [performance ranks and size limits](avatar-performance.md), [playable layers and parameters](avatar-animation.md), [PhysBones, contacts and constraints](avatar-dynamics.md), [bundle format](../protocol/unity-assetbundle.md), [rig and pose stream](../protocol/vrchat-movement-avatars.md).

**Tags.** Untagged claims were read in decompiled types or in disassembly. `[doc]` is stated only by an official page. `[uncertain]` is inferred. `SPEC-GAP:` is a known unknown. `[data 2026.4.1: ...]` was read from the prefabs in the game data files.
Most method names in this area are obfuscated, so sources give the class and the RVA.

## Order of work

1. Decide which avatar to load, and which package of it.
2. Show the loading stand-in. Download and open the bundle.
3. Instantiate the prefab as an object named `Avatar`, measure its performance, and block it if needed.
4. Remove the previous avatar and attach the new one: renderers, layers, descriptor, animator.
5. For the local player only, create the mirror clone.
6. If the avatar is a custom avatar, apply the safety features and replace shaders.
7. Every frame: animate, apply the pose, run dynamics, set visemes and eyes, chop the local head, then render.
8. When needed, swap the avatar for a stand-in because of distance or count.

`[disasm 2026.4.1: VRCAvatarManager attach state machine @0x2BB3314, attach @0x2B83B04, safety pass @0x2B864D4]`.
The order inside step 7 is a summary, not a trace. See [Frame order](avatar-dynamics.md#frame-order) for the dynamics part.

## Avatar kinds

`VRCAvatarManager` stores what is currently shown `[decomp 2026.4.1: Assembly-CSharp/VRCAvatarManager.cs]`.

| Value | Kind | When it is used |
|---:|---|---|
| 0 | `Undefined` | Nothing attached |
| 1 | `Loading` | While the real avatar downloads |
| 2 | `Error` | Load or attach failed |
| 3 | `Blocked` | Avatar is blocked `[uncertain]` |
| 4 | `Safety` | Custom avatars are not allowed for this user `[uncertain]` |
| 5 | `Performance` | Blocked by performance rating |
| 6 | `Substitute` | No package for this platform. Shows the robot, whose `Body` material is tinted |
| 7 | `Fallback` | The user's chosen fallback avatar |
| 8 | `Custom` | The real avatar |
| 9 | `Impostor` | Generated stand-in |
| 10 | `Filtered` | Built-in stand-in for a filtered avatar `[uncertain]` |

The three uncertain rows are inferred from the names. The others were seen in the load code.

Each built-in stand-in has its own load routine. If the filtered, loading, performance or safety stand-in fails to load, the client switches to the error avatar.
If that fails as well, it logs `FATAL ERROR: Couldn't even switch to error avatar!` `[disasm 2026.4.1: VRCAvatarManager error routine @0x2C1899C]`.

The manager uses three more enums:

| Enum | Values, from 0 |
|---|---|
| Why the custom avatar is not shown | `Undefined`, `Platform`, `Size`, `Performance`, `ServerSideChecks`, `Invalid`, `Cancelled` |
| Download result | `Unknown`, `Success`, `Error`, `PerfBlockedSize`, `PerfBlocked`, `Cancelled` |
| Attach result | `Unknown`, `Success`, `PerfBlocked`, `PerfBlockedFinal`, `Error`, `Cancelled`, `InvalidImpostor` |

## Loading and attaching

### Before the download

`[disasm 2026.4.1: VRCAvatarManager load routine @0x2C0C1AC]`

- Ids that start with `prefab://` name a built-in prefab and are handled separately.
- A private avatar worn by a player who may not use it leads to the error avatar.
- An avatar without a package for this platform leads to a stand-in.
- Package choice is described in [Platforms and package variants](avatar-performance.md#platforms-and-package-variants).

The download step also checks known performance statistics (@0x2BA7B3C), so a blocked avatar may never be downloaded. Limits are in [Minimum displayed rank](avatar-performance.md#minimum-displayed-rank).

### Instantiate and measure

`[disasm 2026.4.1: VRCAvatarManager attach state machine @0x2BB3314]`

1. Instantiate the prefab and name it `Avatar`.
2. Compute the performance statistics on the live object.
3. If the rating is too low, destroy the object and show a stand-in. The group permission `group-instance-bypass-avatar-performance` is read here.
4. Destroy the previous avatar.
5. Attach the new one.

An impostor is rejected if the object is not an impostor (`not_an_impostor`), or if it would be stuck in a T-pose.

### Attach

`[disasm 2026.4.1: VRCAvatarManager attach @0x2B83B04]`

| Step | What happens |
|---|---|
| Parent | Keep the prefab's local scale, parent it under the manager, reset local position and rotation, restore the scale |
| Descriptor | Find the SDK3 descriptor, else the SDK2 one. A missing descriptor or animator is reported |
| Audio | Add the client's own audio source wrapper to each source |
| Renderers | Set `lightProbeUsage` on mesh and skinned renderers. Set `updateWhenOffscreen` on skinned renderers |
| Layers | Set every object to `PlayerLocal` for the local user, or `Player` for others. Objects on `UiMenu` keep their layer |
| Animator | Read `isHuman`, build the playable graph, set update, root motion and culling modes |
| Eye height | Measure the prefab eye height, used for scaling |
| Networking | Assign network ids, see [avatar-dynamics.md](avatar-dynamics.md#networking) |
| Mirror clone | Local user only, see [Local head and mirrors](#local-head-and-mirrors) |
| Safety | Run the safety pass, see [Safety features](#safety-features) |

The public layer numbers are `Player` 9, `PlayerLocal` 10 and `MirrorReflection` 18 `[doc]` (<https://creators.vrchat.com/worlds/layers>).

## Component filter

Only whitelisted component types survive on an avatar.
The client builds one type list per descriptor version and package variant, and caches it as `avatar-sdk2-{variant}` or `avatar-sdk3-{variant}`.
Each list is a common list plus an SDK2 or SDK3 list. The `Impostor` variant adds one more list. An object with no descriptor gets an empty list and logs `Malformed avatar` `[disasm 2026.4.1: whitelist builder @0x1513B00]`.

The allowed groups, in outline `[doc]` (<https://creators.vrchat.com/avatars/whitelisted-avatar-components>):

| Group | Members |
|---|---|
| VRChat | Avatar descriptor, constraints, contacts, head chop, PhysBones and colliders, raycast, spatial audio source, station, pipeline manager, `VRCIKFollower` (deprecated) |
| Unity rendering | Transform, mesh filter, mesh and skinned renderers, particle system and renderer, line and trail renderers, light, camera, flare layer |
| Unity other | Animator, animation, audio source, cloth, collider, rigidbody, joints, Unity constraints |
| Third party | FinalIK components, dynamic bones (deprecated) |

Android removes more, see [Mobile restrictions](avatar-performance.md#mobile-restrictions).

Extra rules in the client:

- Stations over `MAX_STATIONS_PER_AVATAR` (6) are removed. A station that disables exit is changed to allow it. A station whose enter or exit point is too far away is disabled `[disasm 2026.4.1: station filter @0x15158A4]`.
- Particle systems over the limits are throttled, with the log text `breached particle limits, it has been limited` `[disasm 2026.4.1: particle limiter @0x1514A28]`.
- Cameras of remote users start disabled. They are removed unless the wearer is a friend or "Show Avatar" is on `[doc]`. The client routine for this is at @0x1516A78.

## Safety features

### Features and storage

There are 11 per-user features:
`CanSpeak`, `CanUseCustomAvatar`, `CanUseAvatarAudio`, `CanUseCustomAnimations`, `CanUseParticleSystems`, `CanUseCustomShaders`, `CanUseUserIcons`, `CanUseTriggers`, `CanUseAnimatedEmoji`, `CanUseCustomImages`, `CanUseDrone`.
The saved form calls the tenth one `CanUseEmojiStickersSharing`.

The level is `Maximum` 0, `PanicMode` 1, `Normal` 2, `None` 4 or `Custom` 5, stored under `VRC_SAFETY_LEVEL`. The code's default constant is `Normal`.
The client finds the other player's class, then reads the feature set for that class at the current level.
If the feature is off, the client looks for a player moderation of type `ShowAvatar` (5) against that user. If there is one, the feature is allowed `[disasm 2026.4.1: @0x13EFBE8, @0x175AB5C]`.

| Class | Value | Class | Value |
|---|---:|---|---:|
| `LocalPlayer` | 1 | `TrustedTrustLevel` | 7 |
| `Friend` | 2 | `KnownUserTrustLevel` | 8 |
| `VeryNegativeTrustLevel` | 3 | `UserTrustLevel` | 9 |
| `NegativeTrustLevel` | 4 | `NewUserTrustLevel` | 10 |
| | | `VisitorTrustLevel` | 11 |

### Default tables

The built-in levels use these named presets `[disasm 2026.4.1: safety preset constructor @0x13EA4C0]`:

| Preset | Voice | Avatar | Audio | Anim. | Particles | Shaders | Icons | Triggers | Emoji | Images | Drone |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| `Everything` | on | on | on | on | on | on | on | on | on | on | on |
| `Nothing` | off | off | off | off | off | off | off | off | off | off | off |
| `VoiceOnly` | on | off | off | off | off | off | off | off | off | off | off |
| `NoAvatarEffects` | on | on | off | off | off | off | on | off | on | on | on |
| `NoAvatarEffectsUntrusted` | on | on | off | off | off | off | on | off | off | off | on |
| `NoAvatarGraphicsFX` | on | on | on | on | off | off | on | on | on | on | on |
| `NoAvatarGraphicsAudioFX` | on | on | off | on | off | off | on | on | on | on | on |

They map to classes like this `[disasm 2026.4.1: safety level defaults @0x13E6668, reached from FeaturePermissionManager.Awake]`:

| Class | Maximum | Normal | None | Panic |
|---|---|---|---|---|
| Local player, friend | `Everything` | `Everything` | `Everything` | `Everything` |
| Trusted | `NoAvatarEffects` | `Everything` | `Everything` | `Nothing` |
| Known user | `NoAvatarEffects` | `NoAvatarGraphicsFX` | `Everything` | `Nothing` |
| User | `VoiceOnly` | `NoAvatarGraphicsAudioFX` | `Everything` | `Nothing` |
| New user, visitor | `VoiceOnly` | `NoAvatarEffects` | `Everything` | `Nothing` |
| Negative, very negative | `Nothing` | `Nothing` | `NoAvatarEffectsUntrusted` | `Nothing` |

`Custom` starts as a copy of the Normal table. Each feature is then replaced by the saved value from the `CustomTrustLevel_...` keys, if there is one `[disasm 2026.4.1: @0x13E7BF4, copy @0x13E7FF4, load @0x13E7194]`. Desktop defaults were not compared.

### Effect on the avatar

The safety pass runs only when the kind is `Custom`. For the local user it goes straight to the shader step `[disasm 2026.4.1: VRCAvatarManager safety pass @0x2B864D4]`.

| Feature off | Effect on a remote avatar |
|---|---|
| Custom avatar | A stand-in is shown `[uncertain]` |
| Audio | See below. On iOS all avatar audio is silent |
| Animations | Animators are removed, except a valid humanoid one `[uncertain]` (@0x1517444) |
| Particles | Lights, line renderers and trail renderers are removed. Particle systems are handled by a separate step |
| Shaders | See below |

**Audio.** The safety pass puts an `AvatarAudioSourceFilter` on every audio source of a custom avatar. The filter stops the source and writes zeros while its mute counter is above 0 `[disasm 2026.4.1: @0x1291DE8, OnAudioFilterRead @0x1291430]`.
In the iOS build nothing calls the unmute method (@0x12921F8) or the function that reads `CanUseAvatarAudio` (@0x13EE9A4). Avatar audio is therefore silent for every user, whatever the setting says. Desktop unmutes it when the feature is on, see [Desktop differences](desktop-differences.md).
The filter also keeps the source priority between 200 and 255 and limits the spatializer gain to 0 to 24.

**Shaders.** In this iOS build the shader step does not depend on the feature.
No direct call to the function that reads `CanUseCustomShaders` (@0x13EF470) was found, and the pass runs for every custom avatar, the local one included.
So on mobile every material is rebuilt from a client shader. Desktop replaces a remote avatar's shaders only when the feature is off, see [Desktop differences](desktop-differences.md).

## Shader replacement

### Per material

`[disasm 2026.4.1: material replacement @0x1517828, renderer loop @0x1517E30]`

1. Reuse the replacement if this avatar already made one for the same material.
2. Missing material or shader: use a built-in matcap material, named `MC_{0}_{1}`.
3. Shader name is on the internal list: use the client's own copy of that shader and copy the properties. The material is named `INT_{0}_{1}_{2}`.
4. Otherwise pick a fallback, named `FB_{0}_{1}_{2}`.

The matcap in step 2 is tinted with a per-user colour: `colour * 0.8 + 0.2` per RGB channel.

The public page lists the internal shaders: `Standard`, most of `Legacy Shaders/`, and some matcap, toon and particle shaders `[doc]` (<https://creators.vrchat.com/avatars/shader-fallback-system>).
The list in the binary also has the `VRChat/Mobile/` shaders, `VRChat/AvatarStandard`, `TextMeshPro/` and `Unlit/` names.

### The VRCFallback tag

A shader author sets a sub-shader tag, for example `"VRCFallback"="ToonCutout"`.
The client lower-cases the value and searches it for substrings, so case and word order do not matter `[disasm 2026.4.1: AssetManagement fallback picker @0x20FE78C]`.
The first matching row wins. "World" and "avatar" are the content type passed by the caller.

| Order | Tag contains | Result on this mobile build |
|---:|---|---|
| 1 | (shader name is on a discard list) | `VRChat/Internal/Replacement/DiscardAllVertices` |
| 2 | `hidden` | `Sprites/Default` with colour (0,0,0,0), so invisible |
| 3 | equals `toonstandard` or `toonstandardoutline`, or the shader name starts with `VRChat/Mobile/Toon Standard` | `VRChat/Mobile/Toon Standard` |
| 4 | `sprite` | `Sprites/Default` |
| 5 | `particle` | `VRChat/Mobile/Particles/Additive` if `additive` is also present, else `VRChat/Mobile/Particles/Multiply` |
| 6 | `matcap` | Built-in matcap material |
| 7 | `mobiletoon` | `VRChat/Mobile/Toon Lit` |
| 8 | `toon` | `VRChat/Mobile/Toon Lit`, or `Legacy Shaders/VertexLit` if `vertexlit` is also present |
| 9 | `unlit` | No main texture: `Unlit/Color`. Avatar: `Unlit/Texture`. World: `Unlit/Transparent Cutout`, `Unlit/Transparent` or `Unlit/Texture` |
| 10 | `vertexlit` | `Legacy Shaders/VertexLit` |
| 11 | anything else | Avatar: `VRChat/Mobile/Standard Lite`. World: that, or `VRChat/Mobile/Worlds/Standard Lite - Fade`, `- Transparent` or `- Cutout` |

Official tags are `Unlit`, `VertexLit`, `Toon`, `Transparent`, `Cutout`, `Fade`, `Particle`, `Sprite`, `Matcap`, `MobileToon`, `DoubleSided`, `Hidden`, `toonstandard` and `toonstandardoutline` `[doc]`.
`Toon` and `Unlit` combine with `Transparent`, `Cutout` and `Fade`. `Toon` also combines with `DoubleSided`, for example `DoubleSidedCutout`.
On the public page, `Toon` with `Transparent` or `Fade` gives a transparent unlit shader, and any unknown tag gives `Standard`.

This build differs from the public page:

| Topic | Public page | iOS 2026.4.1 |
|---|---|---|
| `toonstandardoutline` | `VRChat/Mobile/Toon Standard (Outline)` | `VRChat/Mobile/Toon Standard`, no outline |
| `DoubleSided` | A supported tag | Searched for, but the result is unused |
| `Transparent`, `Fade`, `Cutout` on avatars | Supported | Ignored for avatars, used for worlds only |
| Default | `Standard` | `VRChat/Mobile/Standard Lite` |

These look like mobile differences, not errors in the page. For desktop, use the table in [Desktop differences](desktop-differences.md). There, `Toon` with `Transparent` or `Fade` gives the toon cutout shader, unlike the public page.

### No tag

Without the tag the client reads the shader name. This search is case-sensitive.
It looks for `Unlit`, `VertexLit`, `Toon` (or a `_Ramp` property), `Particle`, `Sprite`, `MatCap` and `Additive`. The same table then applies.
For worlds it also reads transparency from the name, from the keywords `_ALPHATEST_ON`, `_ALPHABLEND_ON` and `_ALPHAPREMULTIPLY_ON`, and from `_Mode` (1 cutout, 2 fade, 3 transparent).

### Copied properties

The new material starts as a copy of the old one with the shader swapped. Matching properties are then copied `[disasm 2026.4.1: AssetManagement property copy @0x20F6EF0]`.
The public page lists the copied names `[doc]`:

| Group | Properties |
|---|---|
| Textures | `_MainTex`, `_MetallicGlossMap`, `_SpecGlossMap`, `_BumpMap`, `_ParallaxMap`, `_OcclusionMap`, `_EmissionMap`, `_DetailMask`, `_DetailAlbedoMap`, `_DetailNormalMap` |
| Colours | `_Color`, `_EmissionColor`, `_SpecColor` |
| Floats | `_Cutoff`, `_Glossiness`, `_GlossMapScale`, `_SpecularHighlights`, `_GlossyReflections`, `_SmoothnessTextureChannel`, `_Metallic`, `_BumpScale`, `_Parallax`, `_OcclusionStrength`, `_DetailNormalMapScale`, `_UVSec` |
| Blend state | `_Mode`, `_SrcBlend`, `_DstBlend`, `_ZWrite` |

### Blend state and render queue

The copy also sets the blend state `[disasm 2026.4.1: AssetManagement blend setup @0x20FABC4]`:

| Mode | `RenderType` | Src, Dst | ZWrite | Keyword | Queue |
|---|---|---|:-:|---|---:|
| Opaque | empty | One, Zero | 1 | none | -1 (shader default) |
| Cutout | `TransparentCutout` | One, Zero | 1 | `_ALPHATEST_ON` | 2450 |
| Fade | `Transparent` | SrcAlpha, OneMinusSrcAlpha | 0 | `_ALPHABLEND_ON` | 3000 |
| Transparent | `Transparent` | One, OneMinusSrcAlpha | 0 | `_ALPHAPREMULTIPLY_ON` | 3000 |

`SPEC-GAP:` no VRChat rule about stencil values or reserved queue ranges on avatars was found.

## Scale and eye height

The prefab eye height is the Y of the descriptor's `ViewPosition` `[doc]`. Scaling changes only the avatar root:

```text
avatarScale     = targetEyeHeight / prefabEyeHeight
root.localScale = (1, 1, 1) * avatarScale * baseFactor
```

`baseFactor` is a stored float on the manager, probably the scale the prefab was authored with `[uncertain]`.
The animation controller is told the new scale. Changes can be tweened `[disasm 2026.4.1: VRCAvatarManager scale @0x2B88C80, @0x2B891A0]`.

| Rule | Value | Source |
|---|---|---|
| Player radial menu | 0.2 to 5 m | `[doc]` |
| Udon, supported range | 0.1 to 100 m | `[doc]` |
| Udon, accepted range | 0.01 to 10000 m | `[doc]`, player API page only |
| Avatar uploaded outside the range, never scaled | keeps its prefab height | `[doc]` |

The two official pages disagree on Udon. [Avatar scaling](https://creators.vrchat.com/avatars/avatar-scaling) says the height is clamped to 0.1 to 100 m. [Player scaling](https://creators.vrchat.com/worlds/udon/players/player-avatar-scaling) says 0.01 to 10000 m can be set.
While the wearer turns the scale dial, only the mirror copy changes. Scaling never changes collision with the world `[doc]`.
How the height is sent is in [the movement page](../protocol/vrchat-movement-avatars.md).

## Skinning and blendshapes

This is Unity's standard method, not VRChat code. Mesh data layout is in [unity-assetbundle.md](../protocol/unity-assetbundle.md).

Blendshapes come first, in mesh space. A weight is normally 0 to 100, and shapes with several frames interpolate between frame weights. For a shape with one frame at 100:

```text
p0 = position + sum over shapes( weight / 100 * deltaPosition )
```

Normals and tangents use the same sum with their own deltas. Then linear blend skinning:

```text
bindpose[i] = bones[i].worldToLocal * renderer.localToWorld      (at bind time)
skin[i]     = bones[i].localToWorld * bindpose[i]                (now)
p_world     = sum over influences k( w[k] * skin[ index[k] ] * p0 ),   sum of w[k] = 1
```

- `bones[]` is `SkinnedMeshRenderer.m_Bones`. Its order matches the bindposes of the mesh.
- A skinned renderer without bones uses its own transform.
- With uneven scale in the bones, transform normals by the inverse transpose and normalise.
- A bone scaled to almost zero collapses its vertices to a point. Head chop relies on this.

Reference: [Unity, Mesh.bindposes](https://docs.unity3d.com/ScriptReference/Mesh-bindposes.html).

## Lip sync

### Modes

`VRC_AvatarDescriptor.lipSync` `[decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRC_AvatarDescriptor.cs]`:

| Value | Mode | Drives |
|---:|---|---|
| 0 | `Default` | Automatic choice `[uncertain]` |
| 1 | `JawFlapBone` | `lipSyncJawBone`, between `lipSyncJawClosed` and `lipSyncJawOpen` |
| 2 | `JawFlapBlendShape` | One blendshape, `MouthOpenBlendShapeName` |
| 3 | `VisemeBlendShape` | 15 blendshapes on `VisemeSkinnedMesh`, names in `VisemeBlendShapes[]` |
| 4 | `VisemeParameterOnly` | Only the `Viseme` animator parameter |
| 5 | `VisemeBlendShapeFaceTracking` | Visemes through the face tracking blendshape sets |

### Visemes

| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| sil | PP | FF | TH | DD | kk | CH | SS | nn | RR | aa | E | ih | oh | ou |

- The client runs Oculus OVRLipSync on voice audio. It gives 15 weights from 0 to 1.
- Blendshape weight = viseme weight * 100, set every frame `[disasm 2026.4.1: OVRLipSyncContextMorphTarget @0x2566E00]`.
- `Viseme` parameter = index of the largest weight, or 0 if all are zero `[disasm 2026.4.1: OVRLipSyncContextPlayableParam.Update @0x26A7260]`.
- Smoothing runs from 1 (none) to 100. Setup asks for 10. The blendshape component then applies its own amount, whose code default is 70. A prefab may override 70 `[disasm 2026.4.1: LipSyncController @0x267BA90, OVRLipSyncContextMorphTarget constructor @0x2567F18]`.
- The client can add a runtime blendshape named `vrc_runtime_inverse_aa`, built from the avatar's `aa` shape. It is the `aa` shape with every delta negated `[disasm 2026.4.1: @0x26795AC]`.
- The same function has a path for tracked mouth data. There most shapes get the larger of the audio weight and a value estimated from the tracked face.
- `vrc_runtime_inverse_aa` is used only in that path. The tracked jaw already opens the mouth, and the `oh`, `ou` and `E` shapes would open it again. The inverse shape takes that part back. Its weight is `100 * s * (oh + ou + 0.7 * E)`, where `s` scales the tracked shapes so that their sum stays within `1.2 - aa` `[disasm 2026.4.1: @0x2566E00]`.
- When the voice volume is 0, lip sync stops and all viseme weights go to 0.

### Jaw flap

Both jaw modes use the same smoothed loudness `x` `[disasm 2026.4.1: JawController.LateUpdate @0x26758B4]`:

```text
level = clamp01(voice loudness)
x    += (level - x) * clamp01(15 * deltaTime)      (set to level when within 0.001)
```

| Output | Value |
|---|---|
| Jaw bone rotation | `Quaternion.Lerp(closed, open, clamp01(g * x))` |
| Mouth blendshape weight | `clamp(1000 * x, 0, 100)` |
| `Viseme` parameter | `round(100 * clamp01(g * x))`, so 0 to 100 here |

The gain `g` is 10 for an SDK3 avatar and 3 for an SDK2 one. The mouth is therefore fully open at a loudness of 0.1.
An SDK2 avatar has no stored jaw rotations. Its closed pose is the current one, and its open pose is 40 degrees around the avatar's X axis `[disasm 2026.4.1: @0x26767A4]`.

## Eye look

`VRCAvatarDescriptor.customEyeLookSettings`, active when `enableEyeLook` is set `[decomp 2026.4.1: VRCSDK3A/VRC/SDK3/Avatars/Components/VRCAvatarDescriptor.cs]`:

| Field | Contents |
|---|---|
| `eyeMovement` | `confidence` and `excitement`, 0 to 1 |
| `eyeGazeMode` | `BoneRotation`, `FaceTracking`, `Both` |
| `leftEye`, `rightEye` | Eye transforms |
| `eyesLookingStraight`, `Up`, `Down`, `Left`, `Right` | `linked` flag and one rotation per eye |
| `eyelidType` | `None`, `Bones`, `Blendshapes`, `FaceTracking` |
| Eyelid transforms | Upper and lower, left and right |
| `eyelidsDefault`, `Closed`, `LookingUp`, `LookingDown` | Rotations for bone eyelids |
| `eyelidsSkinnedMesh`, `eyelidsBlendshapes[]` | Mesh, and shape indices for blink, looking up, looking down |

Simulated eye movement uses the "Realistic Eye Movements" library: look targets, small eye jumps and blinks.
The client converts the two sliders, with `c` = confidence and `e` = excitement `[disasm 2026.4.1: EyeLookController setup @0x2658588]`:

| Result | Formula | Clamped to |
|---|---|---|
| Minimum seconds between blinks | `5 - 4e` | 1 to 5 |
| Maximum seconds between blinks | `25 - 20e` | 5 to 25 |
| Nervousness (more small eye movements) | `0.9e - 3.2e² + 4.8e³` | 0 to 2.5 |
| Look-at-player ratio, and stare-back factor | `2.467c - 2c² + 0.533c³` | 0 to 1 |
| Personal space, closer means look away | `2 - 5.469c + 5.071c² - 1.602c³` m | 0 to 2 |
| Notice a player within | 3 m | fixed |
| Time on one target | 1 to 5 s | fixed |

The client does not blend the five eye rotations. Setup turns them into angle limits for each eye `[disasm 2026.4.1: @0x2658588, EyeRotationLimiter @0x2FB949C]`:

| Limit | Computed from |
|---|---|
| Up, down | Largest Euler angle of `inverse(straight) * up` and `inverse(straight) * down` |
| Away from the nose | The larger of: left eye, `straight` to `left`; right eye, `straight` to `right` |
| Towards the nose | The smaller of: left eye, `straight` to `right`; right eye, `straight` to `left`. If 0, the outward limit is used |

Each frame, for each eye:

1. Take pitch and yaw of the target direction relative to the straight pose, and clamp them to the limits `[disasm 2026.4.1: @0x2FC88D4]`.
2. Move there with a quick jump. For a jump of `A` degrees the peak speed is `473 * (1 - e^(-A / 7.8))` degrees per second and the duration is `0.025 + 0.00235 * A` seconds.
3. Blink during the jump if `A` is 25 or more.
4. Write the result as the local rotation of the eye bone `[disasm 2026.4.1: @0x2FCB754]`.

Blink times are random, so two viewers probably do not see the same blink `[uncertain]`.

### Updates that stop far away

`AvatarCullingMonitor` belongs to lip sync and eye look, not to the hide-distance setting.
It can stop those two updates when the avatar is small on screen, or when the avatar kind is not in its list. Screen size is the angular height of the avatar bounds divided by the camera's field of view, from 0 to 1. The largest value over all cameras counts, and the local user always gets 1 `[disasm 2026.4.1: @0x2B8DC2C, @0x2B94060]`.

| Rule | Value |
|---|---|
| Stops below | 0.15 |
| Starts again at | 0.20 |
| Avatar kinds that run at all | `Custom` (8) and `Fallback` (7) |

The values are the same for lip sync and eye look `[data 2026.4.1: player prefab in the iOS data.unity3d]`. A player with voice priority 1 to 3 keeps running at any size `[disasm 2026.4.1: @0x2B9BBD4]`.

## Local head and mirrors

The local user's avatar exists twice `[disasm 2026.4.1: VRCAvatarManager attach @0x2B83B04, clone creation @0x2B87D6C]`:

| Copy | Layer | Seen by | Head |
|---|---|---|---|
| Original | `PlayerLocal` | The first-person view | Chopped |
| `_AvatarMirrorClone` | `MirrorReflection` | Mirrors and handheld cameras, not the main camera | Full |

- The clone is made for the local user only. Remote avatars are drawn once, in full.
- `AvatarClone` copies bone transforms, blendshapes and materials from the original in `LateUpdate`.
- Shadow casting is turned off on the original's renderers.

The camera prefabs show which copy each camera draws `[data 2026.4.1: culling masks in the iOS data.unity3d]`. Code can still change a mask at run time.

| Camera | Mask | `PlayerLocal` (10) | `MirrorReflection` (18) |
|---|---|:-:|:-:|
| Main view | `0xFFFBFFFF` | yes | no |
| Photo, video and stream camera | `0xFFF7EB17` | no | yes |
| FPV and focus view camera | `0xFFFFEBDF` | no | yes |

### Head chop

`[disasm 2026.4.1: head chop @0x2B98778 and @0x2B98E34, VRCHeadChop @0xEBFAB20]`

1. Collect the targets of every active, enabled `VRCHeadChop`. At most 32 bones per component and 16 components.
2. Skip a target if its condition fails: `AlwaysApply` 0, `VrOnly` 1, `NonVrOnly` 2. The avatar root cannot be a target.
3. Factor = clamp01( clamp01(`scaleFactor`) * `globalScaleFactor` ). If two components name one bone, the factors multiply.
4. Add the head bone with factor 0, unless a component already named it.
5. Factor 0: scale the bone so that its largest axis is 0.0001.
6. Factor above 0: scale the bone back towards its normal size by that factor, and move it to its original place. This undoes the shrinking inherited from the head.
7. The original transforms are kept so they can be restored.

Chopping is skipped when the head is farther from the view camera than a radius, for example in third person `[disasm 2026.4.1: check @0x2B78EF8, radius @0x2B80CB0]`:

```text
radius = max( longest distance from the head bone to a hand bone,
              4 * distance from the head bone to HmdPivot )
```

The bones are measured in the T-pose. `HmdPivot` is the viewpoint transform under the head. The check uses `HmdPivot`, or the head bone if there is none.
Usage notes are on the [official page](https://creators.vrchat.com/avatars/avatar-components/vrc-headchop).

## Hide distance and maximum shown avatars

Settings `[decomp and disasm 2026.4.1: VRC.UI.AvatarProxySettings]`:

| Key | Default | Notes |
|---|---|---|
| `avatarProxyShowAtRange` | 100 m | Slider 0 to 100 |
| `avatarProxyShowAtRangeToggle` | off at 100 m | Defaults to `range + 1 <= 100` |
| `avatarProxyShowMaxNumber` | 15 | Up to 80 |
| `avatarProxyAlwaysShowFriends` | not extracted | Friends are never hidden |
| `avatarProxyAlwaysShowExplicit` | not extracted | Users with "Show Avatar" are never hidden |

An avatar is hidden if either enabled test is true `[disasm 2026.4.1: VRCAvatarManager @0x2B7BB34, @0x2B93448, @0x2B90DD4]`:

- **Distance:** the range is 0, or the distance to the local player exceeds the range. The border has 0.1 m hysteresis both ways.
- **Count:** the maximum is 0, or the avatar's place in the sorted list is not below the maximum. The menu text says the nearest avatars are kept.

The local avatar is never hidden this way. A hidden avatar is replaced by a simple proxy. Its animator, audio, particles and colliders are turned off, and players leave its stations.
Shown remote animators use `CullCompletely`, so an avatar outside every camera does not animate. The local one uses `AlwaysAnimate` `[disasm 2026.4.1: VRCAvatarManager proxy switch @0x2BF6380]`.

## Impostors

An impostor is a separate generated package with the `Impostor` variant. Body parts become sprites that share one texture sheet `[doc]`.
Each part (`VRC.Impostors.Impostor`) holds several meshes and one renderer, and picks a mesh by view index `[decomp 2026.4.1: VRC.Impostors]`.
Shader replacement skips kind 9.

It appears in three cases `[doc]` (<https://creators.vrchat.com/avatars/avatar-impostors>): avatar preview, performance blocking, and platform mismatch. Only humanoid avatars get one.

`VRCImpostorSettings` only affects generation `[doc]`:

| Setting | Effect |
|---|---|
| Resolution scale | Share of the texture sheet for this body part |
| Transforms to ignore | Left out of the capture |
| Extra child transforms | Captured as separate sprites |
| Re-parent here | Merged into this part |

## Shader globals

### Mirrors and cameras

The mirror code sets its two globals just before each mirror camera renders, and resets them to zero after `[disasm 2026.4.1: VRC_MirrorReflection @0xEC6A4A0]`.

| Global | Type | Value |
|---|---|---|
| `_VRChatMirrorMode` | float | 0 normal, 1 mirror seen in VR, 2 mirror seen on desktop |
| `_VRChatMirrorCameraPos` | float3 | Mirror camera position, the same for both eyes. Zero outside mirrors |
| `_VRChatFaceMirrorMode` | float | 1 while the face mirror renders, else 0 (@0x1B89B2C, @0x1B89D58) |
| `_VRChatCameraMode` | float | 0 normal, 1 VR handheld camera, 2 desktop handheld camera, 3 screenshot `[doc]` |
| `_VRChatCameraMask` | uint | Culling mask of the camera, valid if the mode is not 0 `[doc]` |
| `_VRChatScreenCameraPos`, `_VRChatPhotoCameraPos` | float3 | World position, zero when inactive `[doc]` |
| `_VRChatScreenCameraRot`, `_VRChatPhotoCameraRot` | float4 | World rotation quaternion, zero when inactive `[doc]` |

In VR a mirror renders the left and right eye as two separate passes, both with mode 1.

### Time

Set once per frame, all as `uint` `[disasm 2026.4.1: VRCBuiltInShaderGlobals.Update @0xEC64684]`. The packing matches the [official page](https://creators.vrchat.com/worlds/udon/vrc-graphics/vrchat-shader-globals).

| Global | Contents |
|---|---|
| `_VRChatTimeUTCUnixSeconds` | Low 32 bits of the Unix time |
| `_VRChatTimeNetworkMs` | `Networking.GetServerTimeInMilliseconds()`, can wrap |
| `_VRChatTimeEncoded1` | See the first formula |
| `_VRChatTimeEncoded2` | See the second formula |

```text
Encoded1 = utcHour | utcMinute << 5 | second << 11 | localHour << 17 | localMinute << 22
Encoded2 = millisecond | (offset < 0 ? 1 : 0) << 10 | abs(offsetSeconds) << 11
```

Local time is the viewer's time, in the time zone chosen in the VRChat settings.

### Stereo

World shaders must support single-pass stereo rendering `[doc]` (<https://creators.vrchat.com/worlds/submitting-a-world-to-be-made-public>).
The installed desktop client sets SteamVR to single-pass double-wide, see [Desktop differences](desktop-differences.md). `SPEC-GAP:` the mode on Quest.

## Checklist: draw an avatar outside the client

This assumes you hold a bundle you are allowed to use, such as your own upload.

1. Read the prefab root, meshes, materials and textures with [unity-assetbundle.md](../protocol/unity-assetbundle.md). Stop if the bundle is protected or not for your platform.
2. Find the avatar descriptor. Take `ViewPosition.y` as the prefab eye height.
3. Drop components that are not on the whitelist. Skip inactive objects and disabled renderers.
4. Pose the humanoid bones with [vrchat-movement-avatars.md](../protocol/vrchat-movement-avatars.md), and run the layers from [avatar-animation.md](avatar-animation.md).
5. Run constraints and PhysBones after the animation, in the order given in [avatar-dynamics.md](avatar-dynamics.md#frame-order).
6. Set the root scale to `targetEyeHeight / prefabEyeHeight`, times the prefab's own scale.
7. Set viseme and eyelid blendshape weights, then eye bones.
8. Apply blendshapes, then skin with `bone.localToWorld * bindpose`.
9. Map each material: use your own version of known shaders, otherwise follow the `VRCFallback` tag. Copy the listed properties.
10. Draw by render queue: opaque, cutout (2450), then transparent (3000) sorted back to front.
11. Set `_VRChatMirrorMode` and the other globals to 0 if you run real avatar shaders.
12. For a first-person view, shrink the head bone to 0.0001 and draw a full copy in mirrors.
13. If anything fails, draw a neutral stand-in, as the client does.

## Open questions

- `SPEC-GAP:` stereo mode on Quest.

## Sources

- iOS 2026.4.1 (bundle 2026.4.10100): decompiled types and arm64 disassembly. RVAs are given in the text. The binary also holds unused copies of obfuscated methods with altered constants. Check that a function has a caller before trusting its numbers.
- VRChat Creator Documentation: [shader fallback](https://creators.vrchat.com/avatars/shader-fallback-system), [allowed components](https://creators.vrchat.com/avatars/whitelisted-avatar-components), [avatar scaling](https://creators.vrchat.com/avatars/avatar-scaling), [head chop](https://creators.vrchat.com/avatars/avatar-components/vrc-headchop), [impostors](https://creators.vrchat.com/avatars/avatar-impostors), [shader globals](https://creators.vrchat.com/worlds/udon/vrc-graphics/vrchat-shader-globals), [layers](https://creators.vrchat.com/worlds/layers).
- Unity Scripting Reference: [Mesh.bindposes](https://docs.unity3d.com/ScriptReference/Mesh-bindposes.html).
