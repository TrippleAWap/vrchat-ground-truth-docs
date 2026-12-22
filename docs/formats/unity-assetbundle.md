# Unity AssetBundle (UnityFS + SerializedFile)

The container and object formats of VRChat worlds (`.vrcw`) and avatars
(`.vrca`): the UnityFS archive (header, blocks-info, storage blocks, directory), the
SerializedFile (`CAB-*` node) inside it (header, metadata, type table, TypeTree, object table,
script types, externals), the TypeTree-driven object encoding, and the per-class field layouts of
the main asset classes (GameObject, Transform, renderers, Mesh, Texture2D, Material, Shader,
AssetBundle, colliders). Everything here is read-only parsing of content the local user can already
view. Out of scope: VRChat SDK `MonoBehaviour` payloads such as the scene descriptor and spawn points
(not yet documented here); export or re-serialization; the legacy pre-v6
UnityWeb/UnityRaw layout (narrative in
`docs/protocol/unity-assetbundle.md` §2.6). Research notes, sources and confidence tags for
third-party readers (AssetStudio, UnityPy, AssetRipper) live in `docs/protocol/unity-assetbundle.md`;
this page is the reference spec.

## Conventions

The header [unity-assetbundle.hpp](unity-assetbundle.hpp) is the source of truth: plain C++20
(namespace `unityfs`) that compiles on its own. Its top comment block gives the formats, the
three version schemes (`archive vN` = UnityFS archive version, `vN` = SerializedFile version,
`Unity X.Y.Z` = engine version) and the byte-order rules.

Byte order: the UnityFS header, the blocks-info blob and the SerializedFile header are
big-endian, and every such member is marked `BE`. SerializedFile metadata and object data use the
byte order chosen by `SerializedFileHeader.endian` (`0` = little-endian, which PC and Android
builds use); those members are unmarked. The few little-endian exceptions are marked `LE`.

Status markers in member comments: unmarked = confirmed; `[uncertain] <why>`; `TODO <what is
missing>`; `[seen:N]` = observed in N samples (none yet: no real bundle has been checked);
`NOT <hypothesis>: <how it was ruled out>`.

## Overview

```
UnityFS file
├── BundleHeader                       (BE; then pad to 16-byte boundary since archive v7)
├── BlocksInfo blob                    (compressed by flags & 0x3F; here, or at EOF if flags & 0x80)
│   ├── hash[16]
│   ├── StorageBlock[block_count]
│   └── DirectoryNode[node_count]      (offset/size into the concatenated uncompressed stream)
├── [pad to 16-byte boundary if flags & 0x200 under the new flag rule]
└── data blocks (each compressed by StorageBlock.flags & 0x3F)
        │ concatenated uncompressed stream, sliced by DirectoryNode
        ├── "CAB-<hash>"        SerializedFile (NodeFlags 0x4, or passes the header sanity check)
        │   ├── SerializedFileHeader      (BE)
        │   ├── SerializedFileMetadata    (file byte order from here on)
        │   │   ├── UnitySerializedType[] ── TypeTreeBlob ── TypeTreeNode[] + string buffer
        │   │   ├── ObjectInfo[]
        │   │   ├── ScriptType[]
        │   │   ├── FileIdentifier[]          (externals; UnityPPtr.m_FileID n -> externals[n-1])
        │   │   └── UnitySerializedType[] (ref types)
        │   └── object data at data_offset + ObjectInfo.byte_start
        │         decoded by walking the object's TypeTree -> GameObject, Transform, Mesh, ...
        └── "CAB-<hash>.resS"   raw resource (streamed vertex / pixel data, see StreamingInfo)
```

Reading an object: find its `ObjectInfo`, take its type from `SerializedFileMetadata.types`, and
walk that type's TypeTree from the root over the object's bytes. The walk rules and the table of
primitive type names are on `TypeTreeNode` in the header. The asset-class structs (`GameObject`,
`Mesh`, `Texture2D`, …) list selected fields by TypeTree name in Unity 2022.3 order; they are
models, not byte overlays.

## Definitions

```cpp
--8<-- "docs/formats/unity-assetbundle.hpp"
```

## Open questions

- `TODO` Real (non-synthetic) test vectors. The page's worked examples were synthetic and have
  been dropped. A captured `.vrca`/`.vrcw` (or a locally built 2022.3.22f1 cube bundle) is needed
  to confirm the full path, including LZ4/LZMA blocks, type trees and class layouts, and to add
  example bytes to the header.
- `[uncertain]` `NodeFlags` `0x4`: whether every Unity build sets it. Without it, the
  `SerializedFileHeader` sanity check identifies SerializedFile nodes.
- `[uncertain]` `docs/protocol/unity-assetbundle.md` §3.4 says that through v15 `typeID` "equals
  classID". AssetStudio resolves the type by matching `type_id` (negative for script types) rather
  than the u16 `class_id` field.
- `TODO` SerializedFile v23+: `docs/protocol` §3.3 says these use a different
  `TypeTreeNodeInfoHandler`; not documented here. Not reached by VRChat (v22).
- `TODO` UnityFS archive v9: use of the per-block `u64 offset` is unconfirmed; the layout
  here assumes blocks are contiguous from the data start.
- `[uncertain]` `docs/protocol` §4.1 says `char` is 2 bytes (AssetStudio); the header reads
  1 byte when the node's `byte_size` is 1.
- `[uncertain]` Under the old flag rule only `0x200` is known to mean encryption; whether
  `0x400`/`0x1000` also apply is unconfirmed.
- `TODO` Common-string table: entries after `Hash128` (offset 1161) are not listed. Pin the 2022.3
  list.
- `TODO` Whether `SubMesh.baseVertex` must be added to indices.
- `TODO` `m_VariableBoneCountWeights` encoding.
- `TODO` Pre-2018 vertex channel layouts (< 14 channels) and pre-2019 `VertexFormat` numbering are
  not documented.
- `[uncertain]` Shader name path `m_ParsedForm.m_Name` unconfirmed on a real bundle.
- `TODO` Hard-coded (no type tree) class layouts are not documented. Whether VRChat bundles always
  carry type trees is unconfirmed.
- `[uncertain]` `enum BuiltinMeshPathID` values come from a single source.
- `[uncertain]` `ASTC_HDR_*` (66–71): the notes give only the value range, not each name.
- `TODO` `TerrainCollider` (154) and `Rigidbody` (54) layouts are not documented.
- `TODO` Sources for `Collider`, its four subclasses, `CapsuleDirection` and `BuiltinMeshPathID`:
  the page never cited one, and `docs/protocol/unity-assetbundle.md` has no collider section.
- `TODO` The asset-class structs list selected fields only (e.g. the renderer and `AssetBundle`
  tail fields are missing, notes §9).
