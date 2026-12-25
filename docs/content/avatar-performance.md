# Avatar performance and platform differences

VRChat measures every avatar against a fixed table of limits, gives each category a rating, and uses the worst one as the overall rank.
Viewers then hide avatars, or strip components from them, below a rank they choose.
This page covers the enums, the statistics, how each scanner counts, the PC and mobile limits, size limits, platform packages and mobile restrictions.

It is written against the iOS client 2026.4.1 (bundle 2026.4.10100, arm64 IL2CPP).
Addresses are RVAs in that build. Shared SDK code should match on desktop, but addresses do not, and compile-time platform branches may differ.

Tags: no tag means read in the decompilation, the disassembly or a local asset file. `[uncertain]` means inferred. `[doc]` means only the official documentation says so. `SPEC-GAP:` marks a known unknown.

## Quick answers

| Question | Answer |
|---|---|
| How is the overall rank derived? | The numerically highest (worst) category rating. |
| Is a limit inclusive? | Yes. A value equal to the limit still gets that rank. |
| Does file size change the rank? | No. The size categories return Excellent or None only. |
| Which table does iOS use? | The same `Quest` table as Android. |
| Default minimum displayed rank? | Medium on mobile, Very Poor (show everything) elsewhere. |
| Can "Show Avatar" bypass everything on mobile? | No. PhysBone, contact and constraint caps still apply. |

## Enums

Source: `[decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/Validation/Performance/*.cs]`.

### PerformanceRating

| Value | Name |
|---:|---|
| 0 | `None` |
| 1 | `Excellent` |
| 2 | `Good` |
| 3 | `Medium` |
| 4 | `Poor` |
| 5 | `VeryPoor` |

The API schema [`PerformanceRatings`](../protocol/vrchat-api.md) has the same six members with the same spelling.
It lists them alphabetically, so its order must not be used for comparison.

### PerformancePlatform

| Value | Name | Used for |
|---:|---|---|
| 0 | `Windows` | Every non-mobile platform |
| 1 | `Android` | Every mobile platform, iOS included |

There is no iOS member. The client passes a `mobilePlatform` boolean, which maps to 1 or 0 `[disasm 2026.4.1: AvatarPerformance.GetPerformanceScannerSet @0xEC8CDF4]`.

### PerformanceInfoDisplayLevel

| Value | Name |
|---:|---|
| 0 | `None` |
| 1 | `Verbose` |
| 2 | `Info` |
| 3 | `Warning` |
| 4 | `Error` |

### AvatarPerformanceCategory

The label is the display string set in the static constructor of `AvatarPerformanceStats` `[disasm 2026.4.1: @0xEC95CB4]`.

| Value | Name | Label |
|---:|---|---|
| 0 | `None` | |
| 1 | `Overall` | |
| 2 | `DownloadSize` | Download Size |
| 3 | `UncompressedSize` | Uncompressed Size |
| 4 | `PolyCount` | Polygons |
| 5 | `AABB` | Bounds |
| 6 | `SkinnedMeshCount` | Skinned Meshes |
| 7 | `MeshCount` | Meshes |
| 8 | `MaterialCount` | Material Slots |
| 9 | `PhysBoneComponentCount` | PhysBone Components |
| 10 | `PhysBoneTransformCount` | PhysBone Transforms |
| 11 | `PhysBoneColliderCount` | PhysBone Colliders |
| 12 | `PhysBoneCollisionCheckCount` | PhysBone Collision Check Count |
| 13 | `ContactCount` | Contact Count |
| 14 | `AnimatorCount` | Animators |
| 15 | `BoneCount` | Bones |
| 16 | `LightCount` | Lights |
| 17 | `ParticleSystemCount` | Particle Systems |
| 18 | `ParticleTotalCount` | Total Max Particles |
| 19 | `ParticleMaxMeshPolyCount` | Mesh Particle Max Polygons |
| 20 | `ParticleTrailsEnabled` | Particle Trails Enabled |
| 21 | `ParticleCollisionEnabled` | Particle Collision Enabled |
| 22 | `TrailRendererCount` | Trail Renderers |
| 23 | `LineRendererCount` | Line Renderers |
| 24 | `ClothCount` | Cloths |
| 25 | `ClothMaxVertices` | Total Cloth Vertices |
| 26 | `PhysicsColliderCount` | Physics Colliders |
| 27 | `PhysicsRigidbodyCount` | Physics Rigidbodies |
| 28 | `AudioSourceCount` | Audio Sources |
| 29 | `TextureMegabytes` | Texture Memory |
| 30 | `ConstraintsCount` | Constraints |
| 31 | `ConstraintDepth` | Constraint Depth |
| 32 | `RaycastCount` | Raycast Count |
| 33 | `ForwardedParametersCount` | Forwarded Parameters |
| 34 | `FaceTrackingOperations` | Face Tracking Operations |
| 35 | `AvatarPerformanceCategoryCount` | Sentinel, not a category |

## Statistics and limit fields

`AvatarPerformanceStats` holds the measured values. Every measured field is nullable, and null means "not measured".
`AvatarPerformanceStatsLevel` is a ScriptableObject holding the limits for one rank. Its fields are not nullable.
Offsets are object offsets in this build, header included.

| Field | Type | Unit | Stats offset | Level offset | Category |
|---|---|---|---:|---:|---:|
| `avatarName` | string | | 0x10 | none | none |
| `polyCount` | int | triangles | 0x18 | 0x18 | 4 |
| `aabb` | `Bounds` | metres | 0x20 | 0x1C | 5 |
| `skinnedMeshCount` | int | renderers | 0x3C | 0x34 | 6 |
| `meshCount` | int | renderers | 0x44 | 0x38 | 7 |
| `materialCount` | int | submeshes and extra passes | 0x4C | 0x3C | 8 |
| `animatorCount` | int | components | 0x54 | 0x40 | 14 |
| `boneCount` | int | transforms | 0x5C | 0x44 | 15 |
| `lightCount` | int | lights | 0x64 | 0x48 | 16 |
| `particleSystemCount` | int | components | 0x6C | 0x4C | 17 |
| `particleTotalCount` | int | particles | 0x74 | 0x50 | 18 |
| `particleMaxMeshPolyCount` | int | triangles | 0x7C | 0x54 | 19 |
| `particleTrailsEnabled` | bool | | 0x84 | 0x58 | 20 |
| `particleCollisionEnabled` | bool | | 0x86 | 0x59 | 21 |
| `trailRendererCount` | int | components | 0x88 | 0x5C | 22 |
| `lineRendererCount` | int | components | 0x90 | 0x60 | 23 |
| `clothCount` | int | components | 0x98 | 0x64 | 24 |
| `clothMaxVertices` | int | vertices, summed | 0xA0 | 0x68 | 25 |
| `physicsColliderCount` | int | components | 0xA8 | 0x6C | 26 |
| `physicsRigidbodyCount` | int | components | 0xB0 | 0x70 | 27 |
| `audioSourceCount` | int | components | 0xB8 | 0x74 | 28 |
| `downloadSizeBytes` | int | bytes | 0xC0 | none | 2 |
| `uncompressedSizeBytes` | int | bytes | 0xC8 | none | 3 |
| `textureMegabytes` | float | MiB | 0xD0 | 0x78 | 29 |
| `physBone` | `PhysBoneStats` | see below | 0xD8 | 0x7C | 9 to 12 |
| `contactCount` | int | non-local contacts | 0xEC | 0x8C | 13 |
| `contactCompleteCount` | int | all contacts | 0xF4 | none | none |
| `constraintsCount` | int | components | 0xFC | 0x90 | 30 |
| `constraintDepth` | int | execution groups | 0x104 | 0x94 | 31 |
| `raycastCount` | int | components | 0x10C | 0x98 | 32 |
| `forwardedParametersCount` | int | distinct names | 0x114 | 0x9C | 33 |
| `faceTrackingOperations` | int | operations | 0x11C | 0xA0 | 34 |

`PhysBoneStats` is a struct of four ints: `componentCount` (+0x0), `transformCount` (+0x4), `colliderCount` (+0x8) and `collisionCheckCount` (+0xC).
They feed categories 9, 10, 11 and 12 in that order.

The stats class also caches one rating per category in a private `PerformanceRating[]` at 0x128.
The old `downloadSize` and `uncompressedSize` float properties are obsolete. They return bytes divided by 1,048,576.

## How ratings are calculated

### One category

`CalculatePerformanceRatingForCategory` @0xEC91A70 selects a comparison by category.
`CalculatePerformanceRating` @0xEC94C9C then compares the value with the Excellent, Good, Medium and Poor limits in that order.
The first level that is not exceeded wins. If all four are exceeded, the result is `VeryPoor`.

| Value type | Exceeds the limit when |
|---|---|
| int, float | value is greater than the limit |
| bool | value is true and the limit is false |
| `Bounds` | any half-size (extent) on x, y or z is greater than the limit's |
| any null value | never. The rating is `None` |

The bounds test uses Unity's approximate comparison. Only size matters, not the centre. A limit whose x extent is zero or less counts as "no limit" `[disasm 2026.4.1: @0xEC992E4, @0xEC94D88]`.

The download and uncompressed size cases only check whether a value exists. They return `Excellent` if it does and `None` if it does not `[disasm 2026.4.1: @0xEC928F0, @0xEC9269C]`.

### Overall

The `Overall` case @0xEC91E2C loops over every category except `None`, `Overall` and the sentinel, and keeps the highest rating number.
`None` is 0, so an unmeasured category never lowers the rank.

```text
overall = max(rating[category] for category in 2..34)
```

### Where the limits come from

The limits load from Unity Resources before the first scene `[disasm 2026.4.1: AvatarPerformanceStats.Initialize @0xEC90E7C, picker @0xEC90FE0]`:

| Platform | Resource path |
|---|---|
| Non-mobile | `Validation/Performance/StatsLevels/Windows/AvatarPerformanceStatLevels_Windows` |
| Mobile | `Validation/Performance/StatsLevels/Quest/AvatarPerformanceStatLevels_Quest` |

Each asset links four level objects: `excellent`, `good`, `medium` and `poor`. There is no Very Poor object.

### Ratings supplied by the server

`LoadAllPerformanceRatings` @0xEC93708 can fill the stats from a dictionary instead of a scan. Several of its keys differ from the C# field names:

| Key | Field |
|---|---|
| `totalPolygons` | `polyCount` |
| `bounds` | `aabb` |
| `materialSlotsUsed` | `materialCount` |
| `totalMaxParticles` | `particleTotalCount` |
| `meshParticleMaxPolygons` | `particleMaxMeshPolyCount` |
| `totalClothVertices` | `clothMaxVertices` |
| `physicsColliders`, `physicsRigidbodies` | `physicsColliderCount`, `physicsRigidbodyCount` |
| `totalTextureUsage` | `textureMegabytes` |
| `physBoneComponentCount`, `physBoneTransformCount`, `physBoneColliderCount`, `physBoneCollisionCheckCount` | members of `physBone` |
| `constraintCount` | `constraintsCount` |
| `constraintDepthCount` | `constraintDepth` |

The other keys match their field names: `skinnedMeshCount`, `meshCount`, `animatorCount`, `boneCount`, `lightCount`, `particleSystemCount`, `particleTrailsEnabled`, `particleCollisionEnabled`, `trailRendererCount`, `lineRendererCount`, `clothCount`, `audioSourceCount`, `contactCount`, `contactCompleteCount`, `raycastCount`, `forwardedParametersCount` and `faceTrackingOperations`.

## Limits

Both tables were read from the serialized limit assets, in the installed desktop game's `resources.assets` and in the iOS app's `data.unity3d`.
The two copies are identical, and they match the [official tables](https://creators.vrchat.com/avatars/avatar-performance-ranking-system).
Values are maximums. Anything above the Poor column is Very Poor.

### PC

| Category | Excellent | Good | Medium | Poor |
|---|---:|---:|---:|---:|
| Triangles | 32,000 | 70,000 | 70,000 | 70,000 |
| Bounds size (m) | 2.5 × 2.5 × 2.5 | 4 × 4 × 4 | 5 × 6 × 5 | 5 × 6 × 5 |
| Texture memory (MiB) | 40 | 75 | 110 | 150 |
| Skinned meshes | 1 | 2 | 8 | 16 |
| Basic meshes | 4 | 8 | 16 | 24 |
| Material slots | 4 | 8 | 16 | 32 |
| PhysBone components | 4 | 8 | 16 | 32 |
| PhysBone transforms | 16 | 64 | 128 | 256 |
| PhysBone colliders | 4 | 8 | 16 | 32 |
| PhysBone collision checks | 32 | 128 | 256 | 512 |
| Contacts | 8 | 16 | 24 | 32 |
| Constraints | 100 | 250 | 300 | 350 |
| Constraint depth | 20 | 50 | 80 | 100 |
| Animators | 1 | 4 | 16 | 32 |
| Bones | 75 | 150 | 256 | 400 |
| Lights | 0 | 0 | 0 | 1 |
| Particle systems | 0 | 4 | 8 | 16 |
| Total max particles | 0 | 300 | 1,000 | 2,500 |
| Mesh particle polygons | 0 | 1,000 | 2,000 | 5,000 |
| Particle trails | no | no | yes | yes |
| Particle collision | no | no | yes | yes |
| Trail renderers | 1 | 2 | 4 | 8 |
| Line renderers | 1 | 2 | 4 | 8 |
| Raycasts | 1 | 4 | 8 | 15 |
| Cloths | 0 | 1 | 1 | 1 |
| Cloth vertices | 0 | 50 | 100 | 200 |
| Physics colliders | 0 | 1 | 8 | 8 |
| Physics rigidbodies | 0 | 1 | 8 | 8 |
| Audio sources | 1 | 4 | 8 | 8 |
| Forwarded parameters | 10 | 20 | 30 | 40 |
| Face tracking operations | 2,000 | 4,000 | 8,000 | 16,000 |

Good, Medium and Poor share one triangle limit, so 70,001 triangles goes straight from Good to Very Poor.

### Mobile (Android, Quest and iOS)

| Category | Excellent | Good | Medium | Poor |
|---|---:|---:|---:|---:|
| Triangles | 7,500 | 10,000 | 15,000 | 20,000 |
| Bounds size (m) | 2.5 × 2.5 × 2.5 | 4 × 4 × 4 | 5 × 6 × 5 | 5 × 6 × 5 |
| Texture memory (MiB) | 10 | 18 | 25 | 40 |
| Skinned meshes | 1 | 1 | 2 | 2 |
| Basic meshes | 1 | 1 | 2 | 2 |
| Material slots | 1 | 1 | 2 | 4 |
| PhysBone components | 0 | 4 | 6 | 8 |
| PhysBone transforms | 0 | 16 | 32 | 64 |
| PhysBone colliders | 0 | 4 | 8 | 16 |
| PhysBone collision checks | 0 | 16 | 32 | 64 |
| Contacts | 2 | 4 | 8 | 16 |
| Constraints | 30 | 60 | 120 | 150 |
| Constraint depth | 5 | 15 | 35 | 50 |
| Animators | 1 | 1 | 1 | 2 |
| Bones | 75 | 90 | 150 | 150 |
| Lights | 0 | 0 | 0 | 0 |
| Particle systems | 0 | 0 | 0 | 2 |
| Total max particles | 0 | 0 | 0 | 200 |
| Mesh particle polygons | 0 | 0 | 0 | 400 |
| Particle trails | no | no | no | yes |
| Particle collision | no | no | no | yes |
| Trail renderers | 0 | 0 | 0 | 1 |
| Line renderers | 0 | 0 | 0 | 1 |
| Raycasts | 1 | 2 | 4 | 8 |
| Cloths, cloth vertices | 0 | 0 | 0 | 0 |
| Physics colliders, rigidbodies | 0 | 0 | 0 | 0 |
| Audio sources | 0 | 0 | 0 | 0 |
| Forwarded parameters | 10 | 20 | 30 | 40 |
| Face tracking operations | 2,000 | 4,000 | 8,000 | 16,000 |

## How each scanner counts

`PerformanceScannerSet.InitForPlatform` @0xEC8D6F0 finds scanner classes through the assembly attribute `PerformanceScannerAttribute` and keeps those whose `EnabledOnPlatform` returns true. The base method always does.
The coroutine version scans at most 10 components per frame. The synchronous version @0xEC9A0D8 has no such cap.

The SDK can supply an ignore callback. The client build has an `IsEditorOnly` test (the `EditorOnly` tag on an object or any parent), but the ignore check @0xEC8DD48 does not call it. The editor build probably does `[uncertain]`.

| Scanner | RVA | What it counts |
|---|---|---|
| Animator | 0xEC9ACB8 | `Animator` plus legacy `Animation` components. |
| Audio | 0xEC9B440 | `AudioSource` components, plus placeholders for removed audio sources. |
| Cloth | 0xEC9BCF4 | `Cloth` components. Vertices are the sum over all cloths, despite the field name `clothMaxVertices`. |
| Light | 0xEC9C820 | `Light` components, plus particle lights (below). |
| Line renderer | 0xEC9D054 | Each component adds 1 to line renderers and 1 to material slots. |
| Trail renderer | 0xECA3624 | Each component adds 1 to trail renderers and 1 to material slots. |
| Mesh | 0xECA0048 | Triangles, bounds, meshes, materials, bones and texture memory (below). |
| Particle | 0xECA13BC | Systems, particles, mesh polygons, trails, collision (below). |
| Physics | 0xECA2900 | `Collider` and `Rigidbody` components. Objects with a `VRCStation` are skipped. |
| Raycast | 0xECA30B8 | `IVRCRaycast` components. |
| Constraint | 0xEC41314 | Unity and VRChat constraints together (below). |
| PhysBone | 0xB6EF408 | PhysBone components, transforms, colliders and checks (below). |
| Contact | 0xB6EB6DC | Senders and receivers that are not local-only. `contactCompleteCount` includes the local-only ones. |
| Face tracking | 0xEBF2800 | Estimated operations and forwarded parameters (below). |

### Meshes, materials and bones

- **Triangles:** the sum over submeshes of index count / 3, or index count / 2 for quads `[disasm 2026.4.1: MeshUtils.GetMeshTriangleCount @0xEC8F040]`. A missing mesh counts 0. The total is capped at the int maximum.
- **LOD groups:** each group adds only its heaviest LOD. Renderers in an LOD group are left out of the normal sum.
- **Skinned meshes:** every `SkinnedMeshRenderer`, even without a mesh `[disasm 2026.4.1: @0xEC9EA8C]`.
- **Basic meshes:** every `MeshRenderer` `[disasm 2026.4.1: @0xEC9EF24]`.
- **Material slots:** the mesh's submesh count, not the length of the renderer's material array. Line, trail and particle renderers add to it.
- **Bones:** distinct non-null transforms in the `bones` arrays of all skinned meshes. Transforms no skinned mesh uses are not counted.
- **Bounds:** starts as a zero-size box at the avatar root, then grows to contain the world bounds of each mesh or skinned mesh renderer that has a mesh. Particle, line and trail renderers do not count.

The official page says a mesh with Read/Write disabled makes the avatar Very Poor `[doc]`. The client scan above has no readability test, so that check is probably in the SDK or on the server `[uncertain]`.

### Texture memory

The scanner collects the distinct shared materials of all renderers, then every distinct texture in their texture properties `[disasm 2026.4.1: AnalyzeMaterials @0xEC9DAD4]`. A texture shared by several materials counts once.

| Texture type | Size in bytes |
|---|---|
| `Texture2D` | sum over mips of `round(bpp × ((w × h) >> (2 × mip)))` |
| `Cubemap` | same as `Texture2D`; not multiplied by six faces |
| `Texture2DArray`, `Texture3D` | `w × h × depth × bpp`, without mips |
| `RenderTexture` | skipped |

The total is divided by 1,048,576. `bpp` is bytes per pixel from a fixed table `[disasm 2026.4.1: MeshPerformanceScanner static constructor @0xEC9F3A0]`:

| Bytes per pixel | Formats |
|---:|---|
| 0.11125 | ASTC 12x12 |
| 0.16 | ASTC 10x10 |
| 0.25 | ASTC 8x8, PVRTC 2-bit |
| 0.445 | ASTC 6x6 |
| 0.5 | DXT1, DXT1Crunched, BC4, ETC, ETC_RGB4Crunched, ETC2 RGB and RGBA1, EAC R, PVRTC 4-bit |
| 0.64 | ASTC 5x5 |
| 1 | Alpha8, R8, DXT5, DXT5Crunched, BC5, BC6H, BC7, ETC2 RGBA8 (also crunched), EAC RG, ASTC 4x4 |
| 2 | ARGB4444, RGBA4444, RGB565, R16, RG16, RHalf |
| 4 | RGB24, RGBA32, ARGB32, BGRA32, RGHalf, RFloat |
| 8 | RGBAHalf, RGFloat |
| 16 | RGBAFloat, and any format not in the table |

RGB24 is charged as 4 bytes. HDR ASTC formats are not in the table, so they are charged 16 bytes per pixel.

### Particles and lights

- **Particles per system:** `main.maxParticles`. If the ring buffer mode is 2 (`LoopUntilReplaced`), the scanner adds the peak emission over time, the peak emission over distance and the burst total.
- **Total particles:** the sum over systems, capped at the int maximum.
- **Mesh particle polygons:** only when the renderer mode is `Mesh`: the heaviest particle mesh × that system's particle estimate, summed.
- **Trails, collision:** true if any system has the module enabled.
- **Material slots:** 1 per system, or 2 if trails are enabled.
- **Particle lights:** a system whose lights module references a light adds the smaller of `lights.maxLights` and `main.maxParticles` to the light count `[disasm 2026.4.1: @0xEC9C360]`.

### PhysBones

- **Transforms:** the sum of each PhysBone's bone list. Two PhysBones over one chain count it twice.
- **Colliders:** distinct colliders referenced by any PhysBone, together with colliders marked as global.
- **Collision checks:** for each PhysBone, its non-null colliders × its collidable bones. A bone is collidable in any of these cases:
    - it has one child
    - it has two or more children and the multi-child type is not `Ignore`
    - it has no children and the endpoint position is non-zero
- Global colliders do not add to collision checks.

See [Avatar dynamics](avatar-dynamics.md) for the components themselves.

### Constraints

The count is Unity constraints plus VRChat constraints.
Depth `[disasm 2026.4.1: GetGroupDepth @0xEC40F08]` is the number of execution groups the VRChat constraints use, plus one for every constraint without a valid group.
A Unity constraint has no group, so each one adds a full level of depth.

### Face tracking

Both values are 0 when face tracking is disabled or there are more than 128 blendshape sets `[disasm 2026.4.1: @0xEBF2800, @0xEBF35C8]`.

- **Operations:** each tracked blendshape counts once per target mesh that has it. Behaviours add their inputs. In custom expressions, identifiers, functions and operators count, but constants do not. Visemes add up to 15 mappings in one lip sync mode.
- **Scan caps:** 16 meshes, 128 behaviours, 32 inputs per behaviour, 256 instructions per expression and 2,048 expression instructions in total.
- **Forwarded parameters:** distinct non-empty output names, cut to 64 characters, among the first 128 behaviours that forward to the animator `[disasm 2026.4.1: @0xEBF219C]`.

## Minimum displayed rank

### Defaults

`[disasm 2026.4.1: AvatarPerformance static constructor @0xEC8DEA4]`

| Setting | Mobile | Other platforms |
|---|---|---|
| Default | Medium (3) | Very Poor (5) |
| Strictest choice | Medium (3) | Medium (3) |
| Loosest choice | Poor (4) | Very Poor (5) |

This matches the [official page](https://creators.vrchat.com/avatars/avatar-performance-ranking-system).
The setting is `AvatarPerformanceRatingMinimumToDisplay`, stored under `VRC_AVATAR_PERFORMANCE_RATING_MINIMUM_TO_DISPLAY`.
In the iOS build the setter turns 5 into 4, so mobile can never show everything `[disasm 2026.4.1: @0x2160598]`.

### What happens to a filtered avatar

Filters run per category, not on the overall rank. A category is filtered when its rating is worse than the chosen minimum.
The filter list is the Resources asset `Validation/Performance/FilterSets/PerformanceFilterSet_Windows` or `..._Quest`, run in order until one blocks the avatar `[disasm 2026.4.1: @0xEC8E400, @0xEC8F718]`.

| Category over the limit | Effect | Filter RVA |
|---|---|---|
| Triangles, texture memory, meshes, skinned meshes, material slots, bones | Whole avatar blocked | 0x1534160 |
| Face tracking operations, forwarded parameters | Whole avatar blocked | 0x1533104 |
| Bounds | Nothing. No filter reads it | none |
| Animators | All animators except the root one removed | 0x15311D4 |
| Any particle category | Particle systems removed | 0x15347B4 |
| Trail renderers | Trail renderers removed | 0x15366C0 |
| Line renderers | Line renderers removed | 0x1533EE8 |
| PhysBone categories | PhysBones or their colliders removed | 0x153529C |
| Contacts | Senders and receivers removed | 0x15329A4 |
| Constraint count or depth | VRChat constraints removed | 0x1532638 |
| Raycasts | Raycast components removed | 0x1536404 |
| Lights | Lights removed, particle light modules disabled | 0x15332AC |
| Audio sources | Audio sources removed | 0x1531B7C |
| Physics colliders, rigidbodies | Those components removed | 0x1536120 |
| Cloths, cloth vertices | Cloth components removed | 0x1532020 |

The mobile set has no audio, cloth, light or physics filter. Those components are disabled on mobile avatars anyway.
A blocked avatar shows as its impostor or the user's fallback avatar.

### Show Avatar

On non-mobile platforms, "Show Avatar" skips the filters entirely.
On mobile it skips most of them, but the PhysBone, contact and constraint filters still run with their limit fixed at Poor.
Anything rated Very Poor there is removed, which gives these hard caps:

| Component | Mobile hard cap |
|---|---:|
| PhysBone components | 8 |
| PhysBone transforms | 64 |
| PhysBone colliders | 16 |
| PhysBone collision checks | 64 |
| Contacts | 16 |
| Constraints | 150 |
| Constraint depth | 50 |

### Limits for every avatar

These run on every downloaded avatar, whatever the rating settings are `[disasm 2026.4.1: VRCAvatarManager @0x2B8CA08]`. Extra components are removed.

| Component | Limit | RVA |
|---|---:|---|
| `VRCRaycast` and FinalIK together | 80 | 0x15166C8 |
| PhysBones | 256 | 0x151C374 |
| PhysBone colliders | 256 | 0x151C374 |
| Contacts, senders and receivers together | 256 | 0x151C374 |
| VRChat and Unity constraints together | 2000 | 0x151C374 |
| Stations | 6 | 0x15158A4 |

- Raycasts are counted before FinalIK, so FinalIK components are the first to go. The [raycast page](https://creators.vrchat.com/avatars/avatar-components/raycast) gives the same limit.
- Constraints work the same way: VRChat constraints count first, and Unity constraints get what is left.

## Fallback avatars

- The client selects a fallback through `avatars/{avatarId}/selectfallback` `[disasm 2026.4.1: ApiAvatar.AssignToThisUserAsFallback @0xEA0A1BC]`. The user record carries it as `fallbackAvatar`.
- A custom fallback must rank Good or Excellent on the Android/Quest limits, according to the [official fallback page](https://docs.vrchat.com/docs/avatar-fallback-system) `[doc]`. That page was read through a search excerpt only.
- The [community wiki](https://wiki.vrchat.com/wiki/Fallbacks) adds that the avatar must be marked as a fallback in its Android upload.
- The client does not check the rating itself. No such check is in the method above or in the code that calls it.
- The client's avatar menu fills one list with the user's own avatars that have the tag `author_quest_fallback`, and another with avatars that have `admin_quest_fallback_extended` `[disasm 2026.4.1: AvatarsManager.Awake @0x2065584]`. So eligibility reaches the client as a tag on the avatar record. The upload or the server must set it `[uncertain]`.

Impostors are separate. The `VRC_IMPOSTOR_WHEN_AVAILABLE` setting is on by default `[disasm 2026.4.1: @0x21A4B2C]` and makes the client use an impostor as the fallback when one exists.

## Size limits

These constants are in the SDK code the client ships `[decomp 2026.4.1: VRCSDKBase/VRC/ValidationHelpers.cs]`. The lookup is `GetAssetBundleSizeLimit` @0xEC366FC.

| Content | Platform | Download (compressed) | Uncompressed |
|---|---|---:|---:|
| Avatar, prop | PC | 209,715,200 (200 MiB) | 524,288,000 (500 MiB) |
| Avatar, prop | Mobile | 10,485,760 (10 MiB) | 41,943,040 (40 MiB) |
| World | PC | none (-1) | none (-1) |
| World | Mobile | 104,857,600 (100 MiB) | none (-1) |
| Effect, avatar part | Any | none (-1) | none (-1) |

"Mobile" is one boolean, so iOS gets the Android numbers.
The [avatar size page](https://creators.vrchat.com/avatars/avatar-size-limits) lists the same avatar limits for Android and PC but has no iOS row. It also says Build & Test does not enforce them.

Viewers have two more settings that limit which avatars they download:

| Setting | Preference key | Default in this build |
|---|---|---|
| `MaximumAvatarDownloadSize` | `VRC_AVATAR_MAXIMUM_DOWNLOAD_SIZE` | 10 MiB on mobile, 200 MiB otherwise `[disasm 2026.4.1: @0x21A0670]` |
| `MaximumAvatarUncompressedSize` | `VRC_AVATAR_MAXIMUM_UNCOMPRESSED_SIZE` | 26,214,400 (25 MiB) `[disasm 2026.4.1: @0x21A09D0]` |

Both are stored in bytes, and negative values are normalised to -1 `[disasm 2026.4.1: @0x21AF0F8, @0x21AF104]`.
-1 presumably means "no limit" `[uncertain]`, from how the SDK constants use it.
The uncompressed default is lower than the 40 MiB upload limit. It is a fixed value in the iOS binary. Desktop uses 524,288,000 (500 MiB), see [Desktop differences](desktop-differences.md).

## Platforms and package variants

### Platform strings

| String | Platform | `SupportedPlatforms` flag |
|---|---|---:|
| `standalonewindows` | PC | 2 |
| `android` | Android and Quest | 4 |
| `ios` | iOS | 8 |

`SupportedPlatforms` also has `None` 0 and `All` 14 `[decomp 2026.4.1: VRCCore-Standalone/VRC/Core/ApiModel.cs]`.

### Variants

Each `unityPackages[]` entry has a `variant`. The client enum is `ApiAvatar.AvatarVariant`:

| Value | Name | Meaning |
|---:|---|---|
| 0 | `Unknown` | Never selected as the main bundle. |
| 1 | `Shadow` | Never selected as the main bundle. No code in this client treats it specially, so it is ignored. |
| 2 | `Standard` | The normal upload. |
| 3 | `Impostor` | Generated stand-in. Stored as `impostorUrl`, never as the main bundle. |
| 4 | `Security` | Preferred over `Standard`, and allowed the same components `[disasm 2026.4.1: @0x1513B00]`. Probably a server-processed copy `[uncertain]`, from the name and the preference. |

### How the client picks a package

`[disasm 2026.4.1: ApiAvatar.ProcessUnityPackages @0xEA0AA20]`

1. Skip entries without a platform or a readable `unityVersion`.
2. For every non-impostor entry, add its platform to the supported set. Record its `performanceRating` for that platform unless it is missing or `None`. The newest Unity version wins.
3. Keep entries for the client's own platform. An iOS client also accepts `android` entries.
4. Drop entries with an empty `assetUrl`, or a Unity version newer than the client's or older than the content minimum.
5. Send impostor entries to `impostorUrl`.
6. Among the rest, an entry replaces the current choice only if its Unity version is not older and its variant value is not lower. The starting value is 2, which excludes `Unknown` and `Shadow`.
7. On iOS, an `android` entry never replaces a chosen `ios` entry.

Performance ratings are therefore per platform: one avatar can be Good on `android` and Very Poor on `standalonewindows`.
The [Avatar API page](../protocol/vrchat-api.md) covers the endpoints that return these records.

## Mobile restrictions

This section comes from [Android Content Limitations](https://creators.vrchat.com/platforms/android/quest-content-limitations) `[doc]` unless noted.

### Shaders

Mobile avatars may only use these shaders, all under `VRChat/Mobile/`:

| Shader | Avatars | Worlds |
|---|:--:|:--:|
| Toon Standard | yes | yes |
| Standard Lite | yes | yes |
| Bumped Diffuse | yes | yes |
| Bumped Mapped Specular | yes | yes |
| Diffuse | yes | yes |
| MatCap Lit | yes | yes |
| Toon Lit | yes | yes |
| Particles/Additive, Particles/Multiply | yes | yes |
| Lightmapped, Skybox, Supersampled UI | no | yes |

`Toon Standard (Outline)` is for PC and falls back on mobile. The shader list is a rule for avatars, not for worlds.

The client holds the same nine avatar shaders as an allow-list, but its checking method @0x151BBC4 has no caller `[disasm 2026.4.1: list built @0x151CCC8]`. The client therefore does not reject an avatar for its shaders.
It rebuilds each material instead. A shader on a second, longer list keeps its look, and any other shader gets a fallback `[disasm 2026.4.1: @0x20F1E7C]`. See [Avatar rendering](avatar-rendering.md#shader-replacement).

`VRChat/` names on the second list:

- `VRChat/Mobile/`: the nine avatar shaders, `Diffuse Color`, `Standard Lite Masked`, `Toon Standard (Outline)` and `Worlds/Supersampled UI`
- `VRChat/PC/`: `Toon Lit` and `Toon Lit Cutout`, each also as `(Double)`
- `VRChat/AvatarStandard`, `VRChat/UI/Default` and `VRChat/UI/TextMeshPro/Mobile/Distance Field`

`Particles/AdditiveV2` and the `Worlds/Standard Lite` versions are in the binary but not on the list, so an avatar that uses them gets a fallback. The SDK may still refuse an upload that uses a shader outside the nine `[doc]`.

### Components

| Component | Mobile avatars | Mobile worlds |
|---|---|---|
| Dynamic Bones, Cloth | disabled | disabled |
| Cameras | disabled | allowed |
| Lights | disabled | not restricted by the page |
| Audio sources | disabled | not restricted by the page |
| Rigidbodies, colliders, joints | disabled | allowed |
| Unity constraints | disabled; use VRChat constraints | allowed |
| FinalIK | disabled | not restricted by the page |
| Post-processing | disabled | disabled |
| Particle systems | allowed, tightly limited | not restricted by the page |
| Video players | not applicable | allowed, with limitations |

### Worlds

Worlds have no performance rank: every category above describes an avatar.
The one hard world limit found is the 100 MiB mobile download size, which the [optimization page](https://creators.vrchat.com/platforms/android/quest-content-optimization) also states.
A world with no build for your platform cannot be joined. iOS is the exception: VRChat tries the Android build when there is no iOS one, according to the [cross-platform page](https://creators.vrchat.com/platforms/android/cross-platform-setup) `[doc]`.
See [World rendering](world-rendering.md) for the rest.

## Per-platform avatar overrides

One avatar ID can hold a different avatar for each platform. This is an SDK feature. The client just receives several `unityPackages` entries.
Source: [Per-Platform Avatar Overrides](https://creators.vrchat.com/avatars/per-platform-avatar-overrides) `[doc]`.

- Set overrides in the SDK Builder panel. They are saved in a `VRC Per Platform Overrides` component on the avatar root.
- "Multi-Platform Build & Publish" uploads each platform's version under the same avatar ID.
- Uploading each platform by hand to the same ID gives the same result.
- Bone paths, and the root bone's scale and rotation, must match between versions ([cross-platform page](https://creators.vrchat.com/platforms/android/cross-platform-setup)).

Editor tools can use `VRC.SDK3A.Editor.PerPlatformOverrides`:

| Member | Use |
|---|---|
| `GetPlatformOverrides(GameObject)` | Returns `List<Option>`, or `null` when none are set. |
| `SetPlatformOverrides(GameObject, List<Option>)` | Saves the overrides, adding the component if needed. |
| `Option.platform` | A Unity `BuildTarget`. |
| `Option.avatar` | The avatar descriptor to build for that platform. |

These editor classes are not in the client. It does have three marker attributes: `PerPlatformOverrideIgnore`, `PerPlatformOverrideIgnoreIfFieldDiffers` and `PerPlatformOverrideWarning` `[decomp 2026.4.1: VRCSDK3.AssetCustomization/VRC/SDK3/AssetCustomization/]`.
By their names, they control how the SDK compares fields between versions `[uncertain]`.

## Open questions

- `SPEC-GAP:` where the "Mesh Read/Write Disabled" result is produced. The client scan does not make it, and the text is not in the iOS binary. The SDK editor code would show it.
- `SPEC-GAP:` what the server uses the `Shadow` variant for. The enum users in the client were checked, and none handles it. An API record that contains one would help.
- `SPEC-GAP:` the default of `MaximumAvatarUncompressedSize` on Android.
- `SPEC-GAP:` who sets the `author_quest_fallback` tag, the SDK or the server.
- `SPEC-GAP:` whether the server computes ratings with this same scanner code.

## Sources

- iOS client 2026.4.1 decompilation: `VRCSDKBase/VRC/SDKBase/Validation/Performance/`, `VRCSDKBase/VRC/ValidationHelpers.cs`, `VRCSDKBase/VRC/ContentType.cs`, `VRCCore-Standalone/VRC/Core/ApiAvatar.cs`, `ApiModel.cs`, and the disassembly of the methods cited above.
- Limit and filter assets in the desktop client's `VRChat_Data/resources.assets` (Unity 6000.0.67f1) and the iOS app's `data.unity3d`.
- <https://creators.vrchat.com/avatars/avatar-performance-ranking-system>
- <https://creators.vrchat.com/avatars/avatar-size-limits>
- <https://creators.vrchat.com/avatars/per-platform-avatar-overrides>
- <https://creators.vrchat.com/avatars/avatar-components/raycast>
- <https://creators.vrchat.com/platforms/android/quest-content-limitations>
- <https://creators.vrchat.com/platforms/android/quest-content-optimization>
- <https://creators.vrchat.com/platforms/android/cross-platform-setup>
- <https://docs.vrchat.com/docs/avatar-fallback-system> (through a search excerpt)
- <https://wiki.vrchat.com/wiki/Fallbacks> (community, through a search excerpt)
