# World rendering: layers, cameras, mirrors and lighting

This page lists what a renderer needs to draw a VRChat world the way the client does: layers, the scene descriptor, camera settings, mirrors, baked lighting and shader globals.
The build is iOS 2026.4.1 (bundle 2026.4.10100, arm64 IL2CPP). For desktop, see [Desktop differences](desktop-differences.md).
Bundle parsing is on [Unity AssetBundle](../protocol/unity-assetbundle.md). Avatars are on [avatar rendering](avatar-rendering.md).

**Evidence.** Fields, enum values and constants come from the decompile. Behaviour comes from disassembly, cited as `[disasm: Class.Method @0xRVA]`.
`[asset]` marks a value read from the build's own data files. `[doc]` marks a claim found only in the official documentation.
`[uncertain]` marks an inference. `SPEC-GAP:` marks a known unknown.

## Engine versions

| Item | Version | Source |
|---|---|---|
| Player engine, iOS | 6000.0.67f1-DWR | [asset: header of data.unity3d] |
| Worlds | built with 2022.3.22f1 | [asset: header of the shipped errorworld.vrcw] |

World bundles are therefore written by an older editor than the engine that loads them. A parser must follow the bundle's own version.

## Layers

The names are from the TagManager in the build [asset: globalgamemanagers]. The purposes are from the [official layer page](https://creators.vrchat.com/worlds/layers).

| Layer | Name | Purpose |
|---|---|---|
| 0 | `Default` | World objects, avatar pedestals |
| 1 | `TransparentFX` | Flares, PhysBone and contact debug overlay |
| 2 | `Ignore Raycast` | Skipped by Unity raycasts without a mask. VRChat's raycasts do not skip it |
| 3 | `Item` | Items that users place |
| 4 | `Water` | Portals and mirrors |
| 5 | `UI` | Unity UI. The pointer ignores it unless the menu is open |
| 6 | `reserved6` | Reserved |
| 7 | `reserved7` | Reserved |
| 8 | `Interactive` | Free for worlds, no stickers |
| 9 | `Player` | Remote players |
| 10 | `PlayerLocal` | Local player, without the head |
| 11 | `Environment` | Free for worlds |
| 12 | `UiMenu` | The pointer ignores it unless the menu is open |
| 13 | `Pickup` | Pickups |
| 14 | `PickupNoEnvironment` | Pickups that ignore the environment |
| 15 | `StereoLeft` | Unused |
| 16 | `StereoRight` | Unused |
| 17 | `Walkthrough` | Does not collide with players |
| 18 | `MirrorReflection` | Local player with the head, for mirrors |
| 19 | `InternalUI` | Menu, nameplates, debug panels |
| 20 | `HardwareObjects` | Controllers and trackers |
| 21 | `reserved4` | Reserved |
| 22 to 31 | `user0` to `user9` | Free for worlds. The project's own names are lost at upload |

At upload, objects on layers 3, 6, 7 and 21 are moved to layer 0 `[doc]`.

### Collision matrix

This is the application default [asset: PhysicsManager `m_LayerCollisionMatrix` in globalgamemanagers]. Bit `j` of the mask for layer `i` is set if the two layers collide. The matrix is symmetric.

| Layer | Mask | Does not collide with |
|---|---|---|
| 0, 1, 2, 4, 8, 11 | `0xFFF7AFD7` | 3, 5, 12, 14, 19 |
| 3 | `0x00000008` | everything except 3 |
| 5, 12, 19 | `0x000000C0` | everything except 6 and 7 |
| 6, 7 | `0xFFFFFFF7` | 3 |
| 9, 10 | `0xFFF409D7` | 3, 5, 9, 10, 12, 13, 14, 15, 16, 17, 19 |
| 13 | `0xFFC3E9D7` | 3, 5, 9, 10, 12, 18, 19, 20, 21 |
| 14 | `0xFFC020C0` | everything except 6, 7, 13 and 22 to 31 |
| 15, 16 | `0x0037A9D7` | 3, 5, 9, 10, 12, 14, 19, 22 to 31 |
| 17 | `0xFFF7A9D7` | 3, 5, 9, 10, 12, 14, 19 |
| 18, 20, 21 | `0xFFF78FD7` | 3, 5, 12, 13, 14, 19 |
| 22 to 31 | `0xFFF66FD7` | 3, 5, 12, 15, 16, 19 |

The official page says layer 14 collides only with `Pickup`. The build also lets it collide with 6, 7 and the user layers.

When a world loads, the client applies the descriptor's `layerCollisionArr` only in part [disasm: world load MoveNext @0x2D93010, block 0x2D93B68 to 0x2D93FF0]:

- A pair is changed only if at least one of its layers is 22 or higher.
- A pair that contains 5, 12, 15, 16 or 19 is always set to ignore.
- For the other pairs, `ignore = !layerCollisionArr[i * 32 + j]`.

So a world cannot change how the built-in layers collide with each other.

### Which camera draws which layer

These are the culling masks in the shipped prefabs [asset: Camera components in data.unity3d]. The client changes some of them at runtime, see [photo camera layers](#photo-camera-layers).

| Camera | Mask | Layers not drawn |
|---|---|---|
| Main and per-eye cameras | `0xFFFBFFFF` | 18 |
| `PhotoCamera`, `VideoCamera`, `StreamCamera` | `0xFFF7EB17` | 3, 5, 6, 7, 10, 12, 19 |
| `FocusViewCamera`, `FPVCamera` | `0xFFFFEBDF` | 5, 10, 12 |
| `ThirdPersonViewCamera` | all | none |
| `FaceMirrorCamera` | layer 18 only | all others |
| Print creation camera | layer 19 only | all others |
| World mirror | see [mirrors](#mirrors) | 4 and 10 always |

| Camera | Near | Far | Lens |
|---|---|---|---|
| `PhotoCamera`, `VideoCamera`, `StreamCamera` | 0.03 | 1000 | 54.043° vertical, sensor 70 × 51 |
| `FocusViewCamera`, `FPVCamera` | 0.03 | 1000 | 60° |
| `FaceMirrorCamera` | 0.01 | 1.5 | orthographic, size 0.32, clears to transparent black |

`StackedVRCameraSystem` moves some layers from the main camera to extra cameras drawn on top. The iOS build ships one, `Cam_InternalUI`, which draws only layer 19 with occlusion culling off [asset: sharedassets0.assets]. Other platforms can ship other cameras.

### Photo camera layers

The client builds the photo camera mask when the user changes an option [disasm: UserCamera_Cam @0x1B2B18C, defaults @0x1B2E294; asset: level0, UserCamera]. It starts from `0xFFE7EB13` and then sets or clears one mask per option, in this order:

| Option | Mask | Layers | Default |
|---|---|---|---|
| UI | `0x00181020` | 5, 12, 19, 20 | off |
| Local player | `0x00040000` | 18 | on |
| Remote players | `0x00000200` | 9 | on |
| Environment | `0xFFE3E91B` | all except 2, 5, 6, 7, 9, 10, 12, 18, 19, 20 | on, always off with the green screen |
| Items | `0x00000008` | 3 | on |

| Situation | Mask | Layers not drawn |
|---|---|---|
| Defaults | `0xFFE7EB1B` | 2, 5, 6, 7, 10, 12, 19, 20 |
| UI on | `0xFFFFFB3B` | 2, 6, 7, 10 |
| Environment off, or green screen | `0x00040208` | all except 3, 9, 18 |

The option names are inferred from the masks `[uncertain]`. The numbers are read from the build. The preview, dolly and multi-stream cameras get the same mask. The green screen also clears to a solid colour.
The local player is drawn through layer 18, so photos show the local player with a head.

## Scene descriptor

The field order is in [section 4.2 of the movement and avatars page](../protocol/vrchat-movement-avatars.md#42-serialized-fields-in-order).
It was checked against [decomp: VRCSDKBase/VRC/SDKBase/VRC_SceneDescriptor.cs]. Names, types and order match, with these corrections:

| Row there | Correction |
|---|---|
| `Render*`, "32–52" | The block has 22 fields, so it is 32 to 53. The later rows each move up by one |
| Enum values of `ObjectBehaviourAtRespawnHeight` | Confirmed for SDK3: `Respawn` 0, `Destroy` 1 |
| Near clip "0.01–0.05" | That is ClientSim. The client clamps to 0.001 to 0.05, see below |

The 22 fields are:

| Group | Fields |
|---|---|
| Ambient (7) | `RenderAmbientEquatorColor`, `GroundColor`, `Intensity`, `Light`, `Mode`, `Probe`, `SkyColor` |
| Fog (6) | `RenderFog`, `FogColor`, `FogMode`, `FogDensity`, `FogLinearStart`, `FogLinearEnd` |
| Halo and flare (3) | `RenderHaloStrength`, `RenderFlareFadeSpeed`, `RenderFlareStrength` |
| Reflection and sky (6) | `RenderCustomReflection`, `DefaultReflectionMode`, `DefaultReflectionResolution`, `ReflectionBounces`, `ReflectionIntensity`, `RenderSkybox` |

The client does not use `LightMapsNear`, `LightMapsFar` and `LightMode`. None of the 65 functions that refer to the descriptor class reads them, and nothing calls the `LightmapSettings` setters [disasm: @0xB016D3C, @0xB016D7C]. The scripts of SDK 3.10.7 only declare them. Read the lightmaps from [LightmapSettings](#lightmapsettings).

What the client does with the descriptor when the scene loads:

| Step | Source |
|---|---|
| Turn off the `ReferenceCamera` object | [disasm: scene loaded handler @0x2D7CC70] |
| Turn off every other active camera tagged `MainCamera` | same |
| Log an error if the blueprint id is not the world id | same |
| Set `Physics.gravity` | [disasm: world load MoveNext @0x2D93010] |
| Apply the layer collisions | same |
| Give `interactThruLayers` to the pointer and to the sticker system | same |
| Set the NavMesh area costs from `NavigationAreas` (32 floats, area 1 skipped, defaults if the length is not 32) | same |

### Reference camera

The client copies some properties from the `Camera` on `ReferenceCamera` to its own cameras [disasm: VRC.CameraSystems, copy @0xB549E3C, near clip @0xB549498, applied @0xB549868 and @0xB549BD0].

| Property | Result | Without a reference camera |
|---|---|---|
| Near clip | copied, then clamped | 0.05 |
| Far clip | copied | 1000 |
| Clear flags | copied | Skybox |
| Background colour | copied | (0, 0, 0, 1) |
| HDR allowed | copied | true |
| Rendering path | always Forward (1) | same |
| MSAA allowed | always true | same |
| Layer cull distances | always 32 zeros, not spherical | same |
| Field of view, projection, culling mask, occlusion culling | not copied | |

Orthographic cameras of the client are skipped. Occlusion culling is on for the main and photo cameras. The photo camera also gets `DepthTextureMode.Depth`. The main camera gets `None`.

The near clip depends on the user setting "Forced Camera Near Distance":

| Value | Near clip before the clamp |
|---|---|
| 0 | reference near |
| 1, dynamic | `min(near, max(far / 1000000, 0.001))` |
| 2 | 0.001 |

The result is clamped to 0.001 to 0.05.

The iOS build does not copy post-processing. Desktop copies the `PostProcessLayer`, see [Desktop differences](desktop-differences.md). The official docs say the reference camera is used to add post-processing (<https://creators.vrchat.com/worlds/creating-your-first-world>).

## Camera settings for Udon

`VRCCameraSettings` lets a world change the cameras at runtime [decomp: VRCSDK3/VRC/SDK3/Rendering/VRCCameraSettings.cs]. The static `ScreenCamera` and `PhotoCamera` are the two instances.

| Access | Members |
|---|---|
| Read only | `Position`, `Rotation`, `Forward`, `Up`, `Right`, `PixelWidth`, `PixelHeight`, `FieldOfView`, `Aspect`, `Active`, `StereoEnabled`, `CameraMode` |
| Read and write | `NearClipPlane`, `FarClipPlane`, `ClearFlags`, `BackgroundColor`, `AllowHDR`, `DepthTextureMode`, `UseOcclusionCulling`, `AllowMSAA`, `CullingMask`, `LayerCullDistances` |
| No effect | `LayerCullSpherical`: the setter only logs a warning |
| Static | `GetEyePosition`, `GetEyeRotation`, `GetCurrentCamera` |

| `VRCCameraMode` | Value |
|---|---|
| `Unknown` | 0 |
| `Screen` | 1 |
| `FocusView` | 2 |
| `PhotoOrVideo` | 3 |
| `DroneHandheld` | 4 |
| `DroneFPV` | 5 |
| `Print` | 6 |
| `ThirdPersonView` | 7 |

Rules in the setters:

- `CullingMask` throws `InvalidOperationException` on any instance except `ScreenCamera`. Layers 6, 7, 19 and 21 are always added to the mask [disasm: set_CullingMask @0xEC00520, static constructor @0xEC01598].
- The result is then limited to the main camera's own mask, without the layers of the stacked cameras [disasm: VRCCameraSettingsInternal @0xB54FFE0, AND @0xB5501F4]. The own mask is `0xFFFBFFFF`. So a world can never turn on layer 18, and layer 19 stays on its stacked camera.
- `LayerCullDistances` needs 32 entries, else `ArgumentException`. `null` means all zeros. The four layers above are forced to 0. Other non-zero values are at least near + 0.1.
- The near clip is clamped like the reference camera. The far clip is at least near + 0.1.
- The photo camera always keeps the depth texture on.

`VRCQualitySettings` exposes antialiasing, pixel light count, LOD bias, maximum LOD level, shadow resolution, shadow cascades, VSync and shadow distance as read only. `ShadowDistance` has set and reset methods with a value per quality level. The cascade splits, `RealtimeReflectionProbes` and `ShadowmaskMode` can be written.

## Mirrors

`VRC_MirrorReflection` is the base class. `VRCMirrorReflection` is the SDK3 class [decomp: VRCSDKBase and VRCSDK3].

| Field | Type | Default | Meaning |
|---|---|---|---|
| `m_DisablePixelLights` | bool | true | Pixel light count is 0 while the mirror renders |
| `TurnOffMirrorOcclusion` | bool | true | Mirror camera does no occlusion culling |
| `m_ReflectLayers` | LayerMask | -1 | Layers to draw |
| `mirrorResolution` | enum | `Auto` | See below |
| `maximumAntialiasing` | enum | `X4` | 1, 2, 4 or 8 |
| `customShader` | Shader | null | Used instead of `FX/MirrorReflection` |
| `cameraClearFlags` | enum | `FromReferenceCamera` | SDK3 class only |
| `customSkybox` | Material | null | SDK3 class only |
| `customClearColor` | Color | (0, 0, 0, 1) | SDK3 class only |

Defaults are from [disasm: constructor @0xEC6D4D0].

### Texture size

| `mirrorResolution` | Value | Texture |
|---|---|---|
| `Auto` | 0 | Camera pixel size, limited by the user's mirror quality |
| `X256` | 256 | 256 × 256 |
| `X512` | 512 | 512 × 512 |
| `X1024` | 1024 | 1024 × 1024 |

| Mirror quality | Value | Effect on `Auto` |
|---|---|---|
| `Full` | 0 | capped at 2048 |
| `Half` | 1 | capped, then divided by 2 |
| `Quarter` | 2 | capped, then divided by 4 |
| `Unlimited` | 3 | cap is 65536 |

The user setting has no effect on the fixed sizes [disasm: @0xEC6D358]. `Full` is the class default.

The texture is a temporary `ARGBHalf` target with a 24-bit depth buffer [disasm: GetReflectionData @0xEC6AFAC]. If `QualitySettings.antiAliasing` is 2 or more, the camera renders into a multisampled target that is copied afterwards.
The official docs say `maximumAntialiasing` limits this. Neither the iOS nor the desktop method reads that field.

### When a mirror renders

The mirror renders inside the pre-cull event of the viewing camera [disasm: CameraOnPreCull @0xEC69F0C, visibility test @0xEC69B9C]. It is skipped if:

- the component or renderer is off, or the renderer has no material
- the viewing camera does not draw the mirror's layer
- another mirror is rendering, so mirrors never show mirrors through recursion
- the renderer bounds are outside the camera frustum
- the eye is behind the mirror: `dot(eyePos - mirrorPos, -mirror.forward) <= 0`, tested per eye

The visible side is the one that faces `-transform.forward`.

### Camera set-up

The mirror owns a hidden, disabled camera with a skybox component. Before each render [disasm: UpdateCameraModes @0xEC6B6E4]:

- It copies far clip, near clip, orthographic mode and size, aspect and MSAA from the viewing camera. The field of view is copied only outside stereo.
- Clearing follows `cameraClearFlags` [disasm: @0xEC1C080]:

| `cameraClearFlags` | Value | Result |
|---|---|---|
| `FromReferenceCamera` | 0 | Flags, colour and skybox of the viewing camera |
| `CustomSkybox` | 1 | `customSkybox`, or solid black if it is null |
| `SolidColor` | 2 | `customClearColor` |
| `Nothing` | 3 | No clear |
| `Depth` | 4 | Depth only |

- The culling mask is `(m_ReflectLayers | HardwareObjects) & ~PlayerLocal & ~Water`. In bits: add 20, remove 10 and 4 [disasm: Start @0xEC69A00, RenderMirror @0xEC6BD08].

Removing `Water` keeps mirrors and portals out of reflections. Removing `PlayerLocal` hides the headless body, and layer 18 supplies the full one.

### Eyes

In stereo the scene is rendered twice, once per eye [disasm: RenderMirrorCameras @0xEC6A4A0]:

```text
eyePos  = cameraParent.TransformPoint(InputTracking.GetLocalPosition(LeftEye or RightEye))
eyeRot  = cameraParent.rotation * InputTracking.GetLocalRotation(eye)
eyeProj = camera.GetStereoProjectionMatrix(eye)
```

The mono case uses the camera's own transform and `projectionMatrix`.
The two results go to `_ReflectionTex0` (left or mono) and `_ReflectionTex1` (right) through a `MaterialPropertyBlock`. The official docs name `_MainTex` for custom shaders. That name was not found in this path.

### Reflection matrix

Steps for one eye [disasm: RenderMirror @0xEC6BD08, matrix @0xEC6CC8C]:

```text
n    = -mirror.forward
p    = mirror.position
d    = -dot(p, n)
view = eye world-to-camera matrix * Reflection(n, d)

clipPlane  = plane (p, n) in camera space, with no offset
projection = CalculateObliqueMatrix(clipPlane)

toggle GL.invertCulling, render, restore
```

`Reflection(n, d)` is the usual plane reflection:

```text
| 1 - 2*nx*nx     -2*nx*ny     -2*nx*nz   -2*d*nx |
|    -2*ny*nx  1 - 2*ny*ny     -2*ny*nz   -2*d*ny |
|    -2*nz*nx     -2*nz*ny  1 - 2*nz*nz   -2*d*nz |
|       0            0            0          1    |
```

The oblique projection makes the near plane match the mirror, so nothing behind it is drawn. Front faces flip because the matrix has a negative determinant, which is why culling is inverted.

While a mirror renders, `_VRChatMirrorMode` is 1 for each eye in stereo and 2 in mono. `_VRChatMirrorCameraPos` is the viewing camera position reflected in the plane. Both go back to 0 afterwards.

The face mirror and personal mirror are separate features [decomp: Assembly-CSharp/VRC/PersonalMirror].

## Baked lighting

Each Unity scene file holds one object of each scene-wide class. The layouts below are the 2022.3.22f1 release type trees, taken from the public [TypeTreeDumps](https://github.com/AssetRipper/TypeTreeDumps). They were not checked against a world bundle.

| Class id | Class | Holds |
|---|---|---|
| 104 | `RenderSettings` | Fog, ambient light, skybox, default reflection, sun |
| 157 | `LightmapSettings` | Lightmap textures and the link to the light probes |
| 258 | `LightProbes` | Probe positions, tetrahedra and coefficients |
| 215 | `ReflectionProbe` | One component per probe |
| 45 | `Skybox` | Camera component with its own sky material |

### RenderSettings, fog and sky

The struct is on the [AssetBundle page](../protocol/unity-assetbundle.md).

| Item | Rule |
|---|---|
| Fog mode | 1 linear, 2 exponential, 3 exponential squared |
| Linear fog | uses the start and end distance |
| Exponential fog | uses the density |
| Ambient probe | 27 floats: 9 spherical harmonics coefficients for each of 3 colours |
| Sky | `m_SkyboxMaterial`. Drawn if the camera clears to Skybox |
| Reflection fallback | `m_CustomReflection` or the generated sky reflection, chosen by `m_DefaultReflectionMode` |

Udon can write `RenderSettings` directly [decomp: VRC.Udon.Wrapper, ExternUnityEngineRenderSettings]. Treat the serialized values as the starting state.
The `Render*` fields on the descriptor are a copy made by the SDK. For a full scene, read class 104.

### LightmapSettings

| Field | Type | Meaning |
|---|---|---|
| `m_EnlightenSceneMapping` | struct | Realtime GI data. Can be skipped for baked light |
| `m_LightProbes` | PPtr | The `LightProbes` object |
| `m_Lightmaps` | array | See below, 36 bytes per entry |
| `m_LightmapsMode` | i32 | 0 non-directional, 1 combined directional |
| `m_GISettings` | struct | `m_BounceScale`, `m_IndirectOutputScale`, `m_AlbedoBoost` f32, `m_EnvironmentLightingMode` u32, `m_EnableBakedLightmaps`, `m_EnableRealtimeLightmaps` bool, align |
| `m_LightingSettings` | PPtr | Editor lighting settings |

The Unity 6000.0 tree adds `m_BakeOnSceneLoad`.

One lightmap entry has three `PPtr<Texture2D>`: `m_Lightmap` (colour), `m_DirLightmap` (direction) and `m_ShadowMask`.

`m_EnlightenSceneMapping`, in order, for parsers that must step over it:

| Array | Element |
|---|---|
| `m_Renderers` | renderer PPtr, `dynamicLightmapSTInSystem` f32[4], `systemId` i32, `instanceHash` 16 bytes |
| `m_Systems` | `rendererIndex` u32, `rendererSize` u32, `atlasIndex` i32, `atlasOffsetX` i32, `atlasOffsetY` i32, `inputSystemHash` 16 bytes, `radiositySystemHash` 16 bytes |
| `m_Probesets` | 16-byte hash |
| `m_SystemAtlases` | `atlasSize` i32, `atlasHash` 16 bytes, `firstSystemId` i32 |
| `m_TerrainChunks` | `firstSystemId` i32, `numChunksInX` i32, `numChunksInY` i32 |

### Drawing a lightmapped mesh

The per-renderer fields are in [struct Renderer](../protocol/unity-assetbundle.md).

1. Read `m_LightmapIndex`. 65535 means no lightmap. 65534 means the object has a lightmap scale of 0 and has no lightmap either ([Unity](https://docs.unity3d.com/2022.3/Documentation/ScriptReference/Renderer-lightmapIndex.html)).
2. Take entry `m_LightmapIndex` of `m_Lightmaps`.
3. Use the mesh's second UV set, or the first if there is no second `[uncertain]`.
4. `uv = uv1 * m_LightmapTilingOffset.xy + m_LightmapTilingOffset.zw`.
5. Decode the colour as below.
6. In directional mode, the second texture stores the dominant light direction and a factor for how much of the light comes from it ([Unity](https://docs.unity3d.com/2022.3/Documentation/Manual/LightmappingDirectional.html)).

`m_LightmapIndexDynamic` and its offset are the same for realtime GI.

### Lightmap encoding

The texture itself does not say how it is encoded. The rule comes from the project's Lightmap Encoding setting at build time ([Unity 2022.3 manual](https://docs.unity3d.com/2022.3/Documentation/Manual/Lightmaps-TechnicalInformation.html)).

| Encoding | Decode, linear colour space | Range |
|---|---|---|
| dLDR | `rgb * 4.59482` (2^2.2) | 0 to 4.59 |
| RGBM | multiplier in alpha, maximum 34.49 (5^2.2) | 0 to 34.49 |
| HDR | none | 0 to 65504 |

| Platform | dLDR | RGBM | HDR |
|---|---|---|---|
| Windows | not used, low quality means RGBM | DXT5 | BC6H |
| Android, ASTC | ASTC | ASTC | ASTC HDR |
| iOS, ASTC | ASTC | ASTC | RGB9E5 |

The texture format narrows it down: BC6H, ASTC HDR and RGB9E5 mean HDR, and DXT5 on Windows means RGBM. With plain ASTC on mobile it can be dLDR or RGBM.

The VRChat SDK does not set the encoding. SDK 3.10.7 has no reference to it in its scripts or DLLs. The public world templates leave the list of encodings per platform empty, so Unity's own default applies ([template-world](https://github.com/vrchat-community/template-world)). A creator can change it. A reader therefore has to use the texture format, and ask the user or guess when plain ASTC leaves two choices.

### LightProbes

| Field | Type |
|---|---|
| `m_Name` | string |
| `m_Data.m_Tetrahedralization.m_Tetrahedra` | array of `indices` i32[4], `neighbors` i32[4], `matrix` f32[12] (80 bytes) |
| `m_Data.m_Tetrahedralization.m_HullRays` | Vector3 array |
| `m_Data.m_ProbeSets` | array of 16-byte hash, `m_Offset` i32, `m_Size` i32 |
| `m_Data.m_Positions` | Vector3 array |
| `m_Data.m_NonTetrahedralizedProbeSetIndexMap` | map of 16-byte hash to i32 |
| `m_BakedCoefficients` | array of 27 f32 (108 bytes) |
| `m_BakedLightOcclusion` | array of `m_ProbeOcclusionLightIndex` i32 array, `m_Occlusion` f32 array, `m_OcclusionMaskChannel` i8 array |

To light a moving object, find the tetrahedron that contains it and blend the coefficients of its four probes by barycentric weight `[uncertain: general Unity behaviour, not read in this build]`. If there are no probes, use the ambient probe. Unity 6000.0 adds `m_HasBeenEdited`.

### ReflectionProbe

| Order | Fields | Type |
|---|---|---|
| 1 | `m_GameObject` | PPtr |
| 2 | `m_Enabled` | u8, align |
| 3 | `m_Type`, `m_Mode`, `m_RefreshMode`, `m_TimeSlicingMode`, `m_Resolution`, `m_UpdateFrequency` | i32 |
| 4 | `m_BoxSize`, `m_BoxOffset` | Vector3 |
| 5 | `m_NearClip`, `m_FarClip`, `m_ShadowDistance` | f32 |
| 6 | `m_ClearFlags` | u32 |
| 7 | `m_BackGroundColor` | f32[4] |
| 8 | `m_CullingMask` | u32 |
| 9 | `m_IntensityMultiplier`, `m_BlendDistance` | f32 |
| 10 | `m_HDR`, `m_BoxProjection`, `m_RenderDynamicObjects`, `m_UseOcclusionCulling` | bool |
| 11 | `m_Importance` | i16, align |
| 12 | `m_CustomBakedTexture`, `m_BakedTexture` | PPtr to a cubemap |

`m_Mode` is 0 baked, 1 realtime, 2 custom ([Unity](https://docs.unity3d.com/2022.3/Documentation/ScriptReference/Rendering.ReflectionProbeMode.html)).

## Shader access from Udon

### VRCShader

`VRCShader` sets global shader properties [decomp: VRCSDK3/VRC/SDK3/Rendering].

- `PropertyToID` throws `InvalidOperationException` for an empty name.
- It adds the id to a whitelist only if the name starts with `_Udon`, or is `_AudioTexture` [disasm: PropertyToID @0xEC66EE0, static constructor @0xEC679E4].
- Every global setter throws `InvalidOperationException` for an id outside the whitelist [disasm: ValidateAgainstPropertyIDWhitelist @0xEC67140].

The setters cover integer, float, texture, colour, vector, matrix, float array, vector array and matrix array. So a world cannot overwrite the `_VRChat*` globals this way.

### VRCGraphics

`VRCGraphics` has overloads of `Blit` and `DrawMeshInstanced`. `Blit` with a null target throws `ArgumentException` [disasm: @0xEC65438].
Its `UiLayerMask` is `0x380000`, layers 19, 20 and 21 [disasm: GetLayerMask @0xEC66358]. The four overloads of `DrawMeshInstanced` with a layer argument test `UiLayerMask & layer` and throw `InvalidOperationException` with "VRCGraphics cannot render to" if it is not 0 [disasm: @0xEC65D34, test @0xEC65DCC].
The test uses the layer number itself, not `1 << layer`. A number from 0 to 31 never has bits 19 to 21 set, so the check never fires in this build.

### Global values set by the client

The table of `_VRChat*` globals, with the packing of the time values, is on [avatar rendering](avatar-rendering.md#shader-globals). They are the same for world shaders. The official list is [here](https://creators.vrchat.com/worlds/udon/vrc-graphics/vrchat-shader-globals).

## World components that affect the picture

### Avatar pedestal

`VRC_AvatarPedestal` [decomp: VRCSDKBase]:

| Field | Meaning |
|---|---|
| `blueprintId` | Avatar to show |
| `Placement` | Transform where the picture stands |
| `ChangeAvatarsOnUse` | A click changes the avatar |
| `scale` | Size |
| `grantBlueprintAccess` | Hidden in the inspector |

### Portal marker

`VRC_PortalMarker` [decomp: VRCSDKBase]:

| Field | Values |
|---|---|
| `world` | `None` 0, `Hub` 1, `Home` 2 |
| `roomId` | Target world id |
| `sortHeading` | `Featured` 0, `Trending` 1, `Updated` 2, `Created` 3, `Active` 4, `None` 5 |
| `sortOrder` | `Ascending` 0, `Descending` 1 |
| `offset`, `searchTerm`, `tag` | Search used when there is no `roomId` `[uncertain: from the names]` |
| `customPortalName`, `roomName` | Text |
| `useDefaultPresentation`, `effectPrefabName` | Built-in look or a named effect |

### Station

`VRCStation` [decomp: VRCSDKBase]:

| Field | Values |
|---|---|
| `PlayerMobility` | `Mobile` 0, `Immobilize` 1, `ImmobilizeForVehicle` 2 |
| `canUseStationFromStation`, `disableStationExit`, `seated` | bool |
| `animatorController` | Replaces the sitting animation |
| `stationEnterPlayerLocation`, `stationExitPlayerLocation` | Transforms |
| `controlsObject` | Station object |

### Camera dolly

`CameraDollyAnimation` describes a path for the user camera [decomp: VRCSDK3]. Its booleans are `IsRelativeToPlayer`, `IsSpeedBased`, `IsUsingLookAtMe`, `IsUsingGreenscreen` and `IsUsingMultiStream`.

| Enum field | Values |
|---|---|
| `PathType` | `Fitted` 0, `Loose` 1, `Linear` 2 |
| `LoopType` | `None` 0, `Repeat` 1, `Reverse` 2, `Revolve` 3 |
| `CaptureType` | `None` 0, `Photo` 1, `Video` 2, `Emoji` 3 |
| `FocusMode` | `Off` 0, `FullAuto` 1, `SemiAuto` 2, `Manual` 3 |
| `AnchorMode` | `Attached` 0, `Local` 1, `World` 2 |

| Path point value | Range |
|---|---|
| Zoom | 20 to 150 |
| Exposure | -10 to 4 |
| Duration | 0.1 to 60 |
| Speed | 0.1 to 15 |
| Focal distance | 0 to 10 |
| Aperture | 1.4 to 32 |
| Hue, saturation, lightness | 0 to 360, 0 to 100, 0 to 50 |
| Look-at-me X and Y | -25 to 25 |

## Checklist for a renderer

1. Load the scene. Read classes 104, 157 and 258, and the scene descriptor.
2. Take near, far, clear flags and background from the reference camera, with the clamp above. Then ignore that camera.
3. Draw with the main mask: every layer except 18.
4. Put remote avatars on layer 9 and the local avatar on 10 (no head) and 18 (with head).
5. Apply lightmaps, light probes and reflection probes.
6. For each visible mirror, render once per eye with the reflected view and the mirror mask.
7. Accept that Udon may change sky, fog, camera and shader globals at any time.

## Open questions

- SPEC-GAP: which stacked cameras desktop and Android ship. Only the iOS assets were read.

## Sources

- [decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRC_SceneDescriptor.cs, VRC_MirrorReflection.cs, VRC_AvatarPedestal.cs, VRC_PortalMarker.cs, VRCStation.cs]
- [decomp 2026.4.1: VRCSDK3/VRC/SDK3/Rendering/*.cs, VRCSDK3 VRCSceneDescriptor, VRCMirrorReflection, camera dolly classes]
- [asset 2026.4.1: globalgamemanagers (TagManager, PhysicsManager), data.unity3d (Camera components), errorworld.vrcw]
- `[disasm: ...]` tags refer to the same build, 2026.4.1.
- VRChat SDK 3.10.7, packages `com.vrchat.base` and `com.vrchat.worlds`
- Type trees: <https://github.com/AssetRipper/TypeTreeDumps>, 2022.3.22f1 and 6000.0.67f1
- Official docs: [layers](https://creators.vrchat.com/worlds/layers), [mirror](https://creators.vrchat.com/worlds/components/vrc_mirrorreflection), [scene descriptor](https://creators.vrchat.com/worlds/components/vrc_scenedescriptor), [shader globals](https://creators.vrchat.com/worlds/udon/vrc-graphics/vrchat-shader-globals)
- Unity 2022.3 manual: [lightmap technical information](https://docs.unity3d.com/2022.3/Documentation/Manual/Lightmaps-TechnicalInformation.html), [directional mode](https://docs.unity3d.com/2022.3/Documentation/Manual/LightmappingDirectional.html)
