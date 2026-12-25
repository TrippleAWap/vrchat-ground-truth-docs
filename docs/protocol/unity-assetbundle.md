# Unity AssetBundle (UnityFS) and SerializedFile format: loading VRChat content

Status: research spec for the rendering milestone. Read-only, in-session loading of world (`.vrcw`) and
avatar (`.vrca`) content that the local user is already entitled to view. This document does not
cover export or redistribution.

Confidence tags:
- `[confirmed: <url>]`: read directly in the cited source code or docs.
- `[confirmed: bundles]`: checked on real data, see below.
- `[confirmed: client files]`: checked on the installed desktop client's own `VRChat_Data` files
  (`6000.0.67f1-DWR`), read with the stock 6000.0.67f1 type trees.
- `[uncertain]`: inferred, from memory, or conflicting between sources.
- `TODO` / `SPEC-GAP`: a known gap.

**Bundle check.** 38 readable bundles were parsed in full: 36 from a desktop client cache and the 2
shipped with the client (a loading screen and one world). All 5,343 objects decoded through their type
trees with exactly `byteSize` bytes consumed. 37 distinct type trees, one per class, equal the
TypeTreeDumps release trees for 2022.3.22f1 node for node. Counts, complete field lists and annotated
bytes are in [`docs/formats/unity-assetbundle.md`](unity-assetbundle.md).

Source shorthand used in tags:
- **AS**: Perfare/AssetStudio (master)
- **AS-fork**: aelurum/AssetStudio, a maintained fork with 2022+ fixes
- **UPy**: K0lb3/UnityPy (master)
- **AR**: AssetRipper/AssetRipper (master)
- **TTD**: AssetRipper/TypeTreeDumps, `InfoJson/2022.3.22f1.json` and `InfoJson/6000.0.67f1.json`

The full URLs are in [Sources](#sources).

---

## 0. Target versions

| Item | Value | Confidence |
|---|---|---|
| SDK / content Unity version | `2022.3.22f1` | [confirmed: https://creators.vrchat.com/sdk/upgrade/current-unity-version/] and [confirmed: bundles] |
| Desktop client engine | `6000.0.67f1-DWR`. `-DWR` appears to mark VRChat's engine fork [uncertain: from the extra fields it adds; see the format page]. | [confirmed: client files] |
| Engine revisions in one desktop cache (153 bundles) | `2022.3.22f1` 34, `2022.3.22f1-DWR` 2, `6000.0.67f1-DWR` 117 | [confirmed: bundles] Header fields only for the last group. One cache is not a survey. |
| Bundle container | `UnityFS`, player version `5.x.x`. `.vrca` and `.vrcw` are Unity AssetBundles in this container. | [confirmed: bundles] All 153 cached files and both shipped files have this header; the protected ones cannot be read past it. |
| UnityFS archive version for 2022.3 | `8` (`BF_2022_2`, described as "exactly the same as" v7) | [confirmed: AR BundleVersion.cs] and [confirmed: bundles]; `6000.0.67f1-DWR` bundles also use 8 |
| SerializedFile format version for 2022.3 | `22` (`LargeFilesSupport`, "2020.1 to x"). The 6000.0.67f1 client files also use 22. Version 23+ is newer Unity (UPy has a separate path for it). | [confirmed: bundles; client files; AS SerializedFileFormatVersion.cs, UPy SerializedFile.py] |
| BuildTarget, PC | `StandaloneWindows64 = 19`. The two `2022.3.22f1-DWR` bundles have `StandaloneWindows = 5`, so accept both. | [confirmed: bundles; UPy enums/BuildTarget.py] |
| BuildTarget, Quest/Android | `Android = 13` | [confirmed: UPy enums/BuildTarget.py] |
| BuildTarget, iOS | `iOS = 9` | [confirmed: UPy enums/BuildTarget.py] |
| Type trees present in bundles | Yes: `m_EnableTypeTree = 1` in all 38 readable bundles, prefab and world. The client's own `*.assets` have none. | [confirmed: bundles; client files] |
| Protected bundles | They exist. All 117 `6000.0.67f1-DWR` bundles in the sample set archive flag `0x400` and do not parse with this layout. Recognise and reject them (section 2.7). | [confirmed: bundles] |

Implementation note: a reader can drive object decoding from the **embedded TypeTree** (section 4)
rather than from the hard-coded field layouts in section 6, keeping the hard-coded layouts as
documentation, as a validation cross-check, and as a fallback for files that have no type tree.

---

## 1. Primitive conventions

- **Strings in the bundle header** are null-terminated (`ReadStringToNull`). [confirmed: AS BundleFile.cs]
- **Bundle header integers and the blocks-info table** are **big-endian**. The AS `FileReader`
  defaults to big-endian, and AR opens with `EndianType.BigEndian`.
  [confirmed: AS BundleFile.cs and UPy BundleFile.py read the bundle header with their default (big-endian) reader; AR FileStreamBundleHeader.cs reads the same fields. AR SerializedFileHeader.cs opens the *SerializedFile* header with `EndianType.BigEndian`.]
- **SerializedFile header** is big-endian. **SerializedFile metadata and object data** use the
  endianness given by the header's endian byte: `0` means little-endian. For Windows and Android this is
  little-endian. [confirmed: AS SerializedFile.cs (`if (m_FileEndianess == 0) reader.Endian = LittleEndian`)]
- **`AlignStream()`** pads to a 4-byte boundary by default. `AlignStream(16)` pads to 16 bytes.
  Inside a SerializedFile, alignment is relative to the start of that SerializedFile's stream.
  [confirmed: bundles] Objects start on 8-byte boundaries, so object-relative alignment gives the same result.
- **Aligned string** (`ReadAlignedString`): `i32 length`, then `length` bytes of UTF-8, then align to 4. [confirmed: AS/UPy usage]
- **`T[]` arrays in object data**: `i32 count`, then the elements. Alignment follows TypeTree meta flags (section 4.3).
- **PPtr<T>** (object reference): `i32 m_FileID`, then `m_PathID`. `m_PathID` is `i64` when the format is ≥ 14 and `i32` otherwise.
  `m_FileID == 0` means the same file. `m_FileID == n` means `externals[n-1]`.
  [confirmed: AS PPtr.cs: the constructor reads `i32` then `m_Version < Unknown_14 ? i32 : i64`, and `TryGetAssetsFile` uses `m_Externals[m_FileID - 1]`, matched by file name, case-insensitive.]

---

## 2. UnityFS bundle container

### 2.1 Header

All fields are big-endian. [confirmed: AS BundleFile.cs, UPy files/BundleFile.py]

| # | Field | Type | Notes |
|---|---|---|---|
| 1 | signature | cstring | `"UnityFS"`. Legacy values are `"UnityWeb"`, `"UnityRaw"` and `"UnityArchive"` (unsupported). |
| 2 | version | u32 BE | Archive format version. AR names them `BF_520_x = 6`, `BF_LargeFilesSupport = 7` and `BF_2022_2 = 8`; v8 "seems to be exactly the same as" v7. [confirmed: AR BundleVersion.cs] The exact Unity releases where 6→7 happened are [uncertain]. UPy notes that 2019.4.15+ should be v7 but some 2019 games still write v6. |
| 3 | unityVersion / "version_player" | cstring | `"5.x.x"` in every file checked [confirmed: bundles]. AS names the field `unityVersion` and UPy names it `version_player`. |
| 4 | unityRevision / "version_engine" | cstring | Engine version, for example `"2022.3.22f1"` or `"2022.3.22f1-DWR"`. Ignore the suffix when comparing versions. UPy parses this string to make version-dependent decisions. |
| 5 | size | i64 BE | Total bundle file size. AR notes it is "sometimes equal to uncompressed data size without the header" [confirmed: AR FileStreamBundleHeader.cs], so do not use it as a hard check. It equalled the file size in all 155 files checked. |
| 6 | compressedBlocksInfoSize | u32 BE | |
| 7 | uncompressedBlocksInfoSize | u32 BE | |
| 8 | flags | u32 BE | `ArchiveFlags`. See 2.2. |
| 9 | (pad byte) | u8 | Present **only** when the signature is not `"UnityFS"` (UnityWeb/UnityRaw v6). |

After the header:
- When `version >= 7`, align the reader to 16 bytes, using the absolute file offset. UPy also aligns when
  the engine version is 2019.x with x `>= 2019.4.15`, even if the header says v6 (the check is
  `version[0] == 2019 and version >= (2019, 4, 15)`). [confirmed: UPy BundleFile.py `read_fs`; AS BundleFile.cs aligns on `version >= 7` only]
- For the header in section 8 the header ends at 0x32 and the alignment moves the reader to 0x40.

### 2.2 ArchiveFlags (u32)

| Bit/mask | Name | Meaning |
|---|---|---|
| `0x3F` | CompressionTypeMask | Compression type of the **blocks-info** blob (see 2.5). |
| `0x40` | BlocksAndDirectoryInfoCombined | The directory is inside the blocks-info blob. Neither AS nor UPy reads a UnityFS file without it; UPy's writer refuses to write one. "Always set in practice" is [uncertain]. |
| `0x80` | BlocksInfoAtTheEnd | The blocks-info blob sits at `fileLength - compressedBlocksInfoSize` instead of right after the header. |
| `0x100` | OldWebPluginCompatibility | |
| `0x200` | BlockInfoNeedPaddingAtStart | After reading blocks-info, align to 16 before the first data block. **This applies only for engine ≥ 2020.3.34 / 2021.3.2 / 2022.1.1.** In older engines, bit `0x200` means "UnityCN encryption". |
| `0x1400` | UsesAssetBundleEncryption (new) | Old value `0x400`, new value `0x1000`. The readers know it from UnityCN; VRChat's `6000.0.67f1-DWR` bundles set `0x400` too. Reject (section 2.7). |

[confirmed: AS BundleFile.cs, UPy enums/BundleFile.py, UPy BundleFile.py version gate]

For VRChat (2022.3.22f1), the **new** flag interpretation always applies. [confirmed by the version gate in UPy]

UPy's writer uses these archive-flag values. The low 6 bits give the compression of the blocks-info blob
only. Each data block's compression comes from its own `StorageBlock.flags & 0x3F` (UPy passes `block_info_flag` 1/2/3 for that).
- `0x40` (64): uncompressed.
- `0x41` (65): LZMA blocks-info (data blocks LZMA).
- `0xC2` (194): LZ4 blocks-info at the end of the file (data blocks LZ4).
- `0xC3` (195): LZ4HC blocks-info at the end (data blocks LZ4HC).

[confirmed: UPy BundleFile.py `save`]

Values seen in VRChat files [confirmed: bundles]:
- `0x243`: LZ4HC blocks-info after the header, padding before the data. All readable cached bundles.
- `0x43`: the same without padding, so the data starts right after the blocks-info. The shipped world.
- `0x4C0`: protected (section 2.7).

### 2.3 Blocks-info blob (after decompression)

Read from `header.flags & 0x80 ? (EOF - compressedSize) : current position`. Decompress it with
`flags & 0x3F` to `uncompressedBlocksInfoSize` bytes. All fields are BE. [confirmed: AS, UPy]

```
u8[16]  uncompressedDataHash      // not verified by either reader; all zero in the bundles checked
i32     blockCount
repeat blockCount:
    u32 uncompressedSize
    u32 compressedSize
    u16 flags                     // StorageBlockFlags: 0x3F = compression type, 0x40 = Streamed
    (u64 offset)                  // ONLY if archive version >= 9 (UPy), relative to the data start. Not present for VRChat (v8).
i32     nodeCount
repeat nodeCount:
    i64 offset                    // into the concatenated *uncompressed* block stream
    i64 size
    u32 flags                     // node flags; see note
    cstring path                  // e.g. "CAB-<hash>" / "CAB-<hash>.resS"
```

- The block entry layout is `uncompressedSize`, then `compressedSize`, then `u16 flags`. [confirmed: AS `ReadBlocksInfoAndDirectory`, UPy `BlockInfo.from_reader`]
- The `offset` field for v≥9 is [confirmed: UPy CompressionHelper.py]. That version is not relevant for 2022.3.
- Node flags (`NodeFlags`): `0 Default`, `1 Directory`, `2 Deleted`, `4 SerializedFile`.
  [confirmed: AR BundleFiles/FileStream/NodeFlags.cs] Bit `0x4` marks a SerializedFile, as opposed to a raw
  resource such as `.resS`/`.resource`. It was set on every SerializedFile node and clear on every raw
  node [confirmed: bundles]. Keep the header sanity check (AR's `IsSerializedFileHeader`, see 3.1) as a
  fallback for other builds.
- Node names [confirmed: bundles]: a prefab bundle has `CAB-<32 hex>`, usually with
  `CAB-<32 hex>.resS` (mesh and texture data) and `CAB-<32 hex>.resource` (audio). A world bundle has
  `BuildPlayer-<scene>.sharedAssets` and `BuildPlayer-<scene>`.

### 2.4 Data blocks

Data blocks follow the blocks-info. When it is not at the end, they follow it after an optional 16-byte
alignment (`0x200`). Each block is decompressed independently and the results are concatenated into one
logical stream. Directory nodes are `(offset, size)` slices of that stream. [confirmed: AS `ReadBlocks`, UPy `read_fs`]

A streaming loader can map a node's range to the blocks that cover it and decompress only those blocks.
LZ4 bundles use 128 KiB chunks, so this works well for them; chunks that do not shrink are stored (type 0)
in the same bundle. The shipped LZMA world has a single block for everything. [confirmed: bundles]

### 2.5 Compression types (`flags & 0x3F`)

| Value | Name | Decoder |
|---|---|---|
| 0 | None | copy |
| 1 | LZMA | 5-byte props header `[props u8][dictSize u32 **LE**]`, then a raw LZMA1 stream. There is **no** 8-byte uncompressed-size field (UPy calls `decompress_lzma(cd)` without `read_decompressed_size`). The decompressed size comes from the block entry. Props decode as `lc = props % 9`, `lp = (props/9) % 5`, `pb = props/45`. UPy's writer emits props `0x5D` (lc=3, lp=0, pb=2) and dict `0x800000` and calls these "the most commonly used values"; the shipped world bundle has props `0x5D` and dict `0x200000`, so read the dict size from the header [confirmed: bundles]. Legacy UnityWeb uses the 13-byte form (5-byte props + 8-byte size; `decompress_lzma(data, True)`). |
| 2 | LZ4 | raw LZ4 **block** format, not the frame format. Output size = `uncompressedSize`. Chunk size when writing is `0x20000`. |
| 3 | LZ4HC | same decoder as LZ4 |
| 4 | LZHAM | removed by Unity; unsupported |

[confirmed: AS BundleFile.cs, UPy helpers/CompressionHelper.py (`struct.unpack("<BI", data[:5])`, `COMPRESSION_CHUNK_SIZE_MAP`)]

Rust crates that fit (choice only; nothing has been added): `lz4_flex` (block API) and `lzma-rs` or `xz2`
(raw LZMA1 with the given props). [uncertain] Feature parity has not been verified.

All readable bundles in the client cache are LZ4HC; the world bundle shipped with the client is LZMA
[confirmed: bundles]. That uploads are LZMA and are recompressed for the cache is [uncertain]. Support both.

### 2.6 Legacy UnityWeb/UnityRaw (version < 6)

This is documented for completeness only and is not needed for 2022.3. [confirmed: AS `ReadHeaderAndBlocksInfo`]

The header continues as follows:
- `[hash 16][crc u32]` when v≥4
- `minimumStreamedBytes u32`
- `headerSize u32`
- `levelsBeforeStreaming u32`
- `levelCount i32`, then `levelCount × (compressed u32, uncompressed u32)`
- `completeFileSize u32` when v≥2
- `fileInfoHeaderSize u32` when v≥3

The data then starts at `headerSize`. UnityWeb data is LZMA. The directory is
`i32 count, then count × (cstring path, u32 offset, u32 size)`.

### 2.7 Protected bundles: recognise and reject

[confirmed: bundles] Header fields of the 117 `6000.0.67f1-DWR` files in the sample:
- signature `UnityFS`, version 8, player version `5.x.x`, size equal to the file size
- flags `0x4C0`: `0x400` protection, `0x80` blocks-info at the end, `0x40` combined, compression type 0
- `compressedBlocksInfoSize == uncompressedBlocksInfoSize`
- blocks-info bytes with near-random entropy (about 7.9 bits per byte), not a hash and a small count

A reader should test `flags & 0x1400` (new flag rule) right after the header and stop with a clear
"protected bundle" result, without reading the blocks-info or guessing sizes from it. Also reject any
blocks-info whose block or node counts do not fit its length. This documentation does not cover the
protection itself.

---

## 3. SerializedFile (the `CAB-*` entries)

### 3.1 Header

The header is big-endian. [confirmed: AS SerializedFile.cs, UPy SerializedFile.py, AR SerializedFileHeader.cs]

| Off | Field | Type | v≥22 note |
|---|---|---|---|
| 0x00 | metadataSize | u32 | `0` for v≥22 |
| 0x04 | fileSize | u32 | `0` for v≥22 |
| 0x08 | version | u32 | the format generation, `22` for VRChat |
| 0x0C | dataOffset | u32 | `0` for v≥22 |
| 0x10 | endianess | u8 | present when v≥9. `0` = little-endian, `1` = big-endian. |
| 0x11 | reserved | u8[3] | present when v≥9 |
| 0x14 | metadataSize | u32 | present when v≥22. Counted from 0x30 [confirmed: bundles] |
| 0x18 | fileSize | i64 | present when v≥22 |
| 0x20 | dataOffset | i64 | present when v≥22. Absolute offset of the object data area within this file. |
| 0x28 | unknown | i64 | present when v≥22; 0 in the bundles checked |
| 0x30 | metadata starts | | |

For v<9, the endianness byte is at `fileSize - metadataSize`. [confirmed: AS]

AR's sanity test (`IsSerializedFileHeader`) checks the following. It is useful for telling a SerializedFile
apart from `.resS` inside a bundle. [confirmed: AR SerializedFileHeader.cs]
- the stream has at least 16 bytes (`HeaderMinSize`)
- the version at +0x08 is a defined `FormatVersion` value
- for v≥22, metadataSize (i32) and fileSize (u64) are re-read from +0x14 and +0x18
- `metadataSize >= 13` (`MetadataMinSize`)
- `fileSize >= 16 + 13 = 29`
- the header's fileSize equals the actual stream length

### 3.2 Metadata

Metadata uses the file's endianness, which is LE for VRChat. Fields are read in this order.
[confirmed: AS SerializedFile.cs, UPy SerializedFile.py]

```
if v>=7:  cstring unityVersion            // "2022.3.22f1"; "0.0.0" = stripped version
if v>=8:  i32     targetPlatform          // BuildTarget (19 / 13 ...)
if v>=13: bool    enableTypeTree          // u8
i32 typeCount
repeat: SerializedType (isRefType=false)  // 3.3
if 7<=v<14: i32 bigIDEnabled
i32 objectCount
repeat: ObjectInfo                        // 3.4
if v>=11:
    i32 scriptCount
    repeat:
        i32 localSerializedFileIndex
        if v<14: i32 localIdentifierInFile
        else:    align(4); i64 localIdentifierInFile
i32 externalsCount
repeat: FileIdentifier                    // 3.5
if v>=20:
    i32 refTypeCount
    repeat: SerializedType (isRefType=true)
if v>=5: cstring userInformation
```

### 3.3 SerializedType

[confirmed: AS `ReadSerializedType`, UPy `SerializedType.__init__`]

```
i32  classID                                   // ClassIDType (section 5)
if v>=16: bool  isStrippedType
if v>=17: i16   scriptTypeIndex                // -1 if none
if v>=13:
    if (isRefType && scriptTypeIndex>=0)
       || (v<16 && classID<0)
       || (v>=16 && classID==114):             // MonoBehaviour
        u8[16] scriptID                        // Hash128
    u8[16] oldTypeHash                         // Hash128
if enableTypeTree:
    if v>=23:        TypeTreeNodeInfoHandler   // newer Unity only (UPy); v>=26 adds shared subtrees after refTypes; TODO not documented here
    elif v>=12 or v==10: TypeTree blob (3.6)
    else:            legacy recursive TypeTree (3.7)
    if v>=21:
        if isRefType: cstring className; cstring nameSpace; cstring assemblyName
        else:         i32 count; i32[count] typeDependencies
```

### 3.4 ObjectInfo, the object table

[confirmed: AS SerializedFile.cs]

```
if bigIDEnabled != 0: i64 pathID
elif v<14:            i32 pathID
else:                 align(4); i64 pathID
if v>=22: i64 byteStart  else: u32 byteStart
          byteStart += header.dataOffset       // absolute within this SerializedFile
u32 byteSize
i32 typeID          // v>=16: index into types[]; v<16: equals classID
if v<16:  u16 classID
if v<11:  u16 isDestroyed
if 11<=v<17: i16 scriptTypeIndex
if v==15 or v==16: u8 stripped
```

The table is sorted by pathID, and each `byteStart` is a multiple of 8. [confirmed: bundles]

For v22, each entry is `align4 + 8 + 8 + 4 + 4 = 24 bytes` once aligned. [confirmed: derived from the AS code path]

### 3.5 FileIdentifier (externals)

[confirmed: AS, UPy]

```
if v>=6: cstring tempEmpty      // usually ""
if v>=5: u8[16] guid; i32 type  // type: 0 NonAsset, 1 DeprecatedCached, 2 SerializedAsset, 3 MetaAsset
cstring pathName                // e.g. "archive:/CAB-<hash>/CAB-<hash>" or "library/unity default resources"
```

Resolve a path by its basename against the other nodes in the same bundle (UPy and AS both match on the
basename). Dependencies on built-in Unity resources are treated as "missing, substitute a default"
(section 7); that handling is a reader's choice. The built-in externals are `Library/unity default resources`
and `Resources/unity_builtin_extra`, both type 0 with a fixed guid. [confirmed: bundles]

### 3.6 TypeTree blob (v10, v≥12)

[confirmed: AS `TypeTreeBlobRead`, UPy `TypeTreeNode.parse_blob`]

```
i32 nodeCount
i32 stringBufferSize
repeat nodeCount:                 // 24 bytes, or 32 bytes when v>=19
    u16 version                   // AS reads u16, UPy reads i16 ("h")
    u8  level                     // depth; 0 = root
    u8  typeFlags                 // bit0 = set on Array and TypelessData nodes [confirmed: bundles]; readers detect "Array" by type name
    u32 typeStrOffset
    u32 nameStrOffset
    i32 byteSize                  // -1 for variable-size
    i32 index
    i32 metaFlag                  // 0x4000 = kAlignBytes (align to 4 after this node)
    if v>=19: u64 refTypeHash
u8[stringBufferSize] stringBuffer
```

String offset resolution:
- If bit 31 is clear, the value is an offset into the local `stringBuffer`, which is null-terminated.
- If bit 31 is set, `value & 0x7FFFFFFF` is an offset into Unity's built-in **common string table**.

Some common-string offsets, from AS CommonString.cs [confirmed]:

| Offset | String |
|---|---|
| 0 | `AABB` |
| 5 | `AnimationClip` |
| 19 | `AnimationCurve` |
| 34 | `AnimationState` |
| 49 | `Array` |
| 55 | `Base` |
| 76 | `bool` |
| 81 | `char` |
| 106 | `data` |
| 155 | `first` |
| 161 | `float` |
| 172 | `GameObject` |

The full table is a concatenation of null-terminated strings, so each offset is the cumulative byte position.
UPy obtains the table per version from TPK data (`helpers/Tpk.get_common_strings`).
The 2022.3.22f1 table has 109 entries and ends with `Hash128` at 1161. 6000.0.67f1 appends one entry,
`RenderingLayerMask` at 1169. [confirmed: TTD string lists; the table in the client's UnityPlayer.dll]
The full list is in [`enum CommonString`](unity-assetbundle.md).

### 3.7 Legacy recursive TypeTree (v<10, v=11)

[confirmed: AS `ReadTypeTree`] This is not needed for VRChat.

Each node is:
- `cstring type`
- `cstring name`
- `i32 byteSize`
- `[i32 variableCount when v==2]`
- `[i32 index when v!=3]`
- `i32 typeFlags`
- `i32 version`
- `[i32 metaFlag when v!=3]`
- `i32 childCount`, followed by the children, recursively

---

## 4. Reading objects through the TypeTree

The node list is a pre-order flattening of a tree, using `level`. An object's bytes start at `byteStart`
and are `byteSize` long. A reader compares bytes consumed with `byteSize` to check its work (AS logs a
mismatch). [confirmed: AS TypeTreeHelper.cs]

### 4.1 Primitive type names → reads

All primitives below are read in the file endianness. [confirmed: AS TypeTreeHelper.cs `ReadValue`]

| Type string | Read |
|---|---|
| `SInt8` | i8 |
| `UInt8` | u8 |
| `char` | 1 byte: every `char` node has `byteSize` 1 [confirmed: bundles]. AS reads 2 bytes (UTF-16), which is wrong for these files; it only avoids the problem because `string` is read whole. |
| `short`, `SInt16` | i16 |
| `UInt16`, `unsigned short` | u16 |
| `int`, `SInt32` | i32 |
| `UInt32`, `unsigned int`, `Type*` | u32 |
| `long long`, `SInt64` | i64 |
| `UInt64`, `unsigned long long`, `FileSize` | u64 |
| `float` | f32 |
| `double` | f64 |
| `bool` | u8 |
| `string` | aligned string (i32 len + bytes + align4). Skip its child nodes. |
| `TypelessData` | `i32 size`, then `size` raw bytes. Skip 2 child nodes. |

### 4.2 Composites

[confirmed: AS TypeTreeHelper.cs]
- **Array**: a node whose **next** node has type `"Array"`. Layout is `i32 size`, then `size ×` the element
  subtree, which is the node at index 3 relative to the vector node, after `Array` and `int size`.
  If the `Array` node has meta flag `0x4000`, align after the whole array.
- **map**: `i32 size`, then `size × (first, second)`. `first` and `second` are subtrees inside the `pair`
  node. AS takes them at index 4 and `4 + len(first)`. Alignment works as for arrays.
- **Class**: any other node. Read its children in order.
- **Alignment**: after reading any node whose `metaFlag & 0x4000` is set, align the stream to 4 bytes.

- **OffsetPtr**: an ordinary class with one child `data`; it adds no bytes. [confirmed: bundles]

### 4.3 Fast paths (recommendation)

Byte arrays such as `vector<UInt8>`, `m_DataSize`, `image data` and `m_IndexBuffer` should be read as one
slice, not element by element. [uncertain] This is an implementation advice only.

---

## 5. Class IDs needed for rendering

[confirmed: UPy enums/ClassIDType.py]

| ID | Class | Role |
|---|---|---|
| 1 | GameObject | scene node |
| 2 | Component | base class |
| 4 | Transform | hierarchy and TRS |
| 21 | Material | shader ref and properties |
| 23 | MeshRenderer | static mesh draw |
| 25 | Renderer | base class |
| 27 | Texture | base class |
| 28 | Texture2D | |
| 33 | MeshFilter | |
| 43 | Mesh | |
| 48 | Shader | identity only; to be substituted |
| 89 | Cubemap | skybox / reflection probes |
| 90 | Avatar | humanoid avatar definition |
| 95 | Animator | |
| 104 | RenderSettings | |
| 108 | Light | |
| 114 | MonoBehaviour | VRChat SDK components; use the type tree |
| 115 | MonoScript | |
| 137 | SkinnedMeshRenderer | |
| 142 | AssetBundle | the bundle's manifest object (section 6.10) |
| 150 | PreloadData | |
| 157 | LightmapSettings | |
| 224 | RectTransform | |

Counts per class in the bundle check, and further IDs (animation, audio, physics, particles), are in
[`enum ClassID`](unity-assetbundle.md).

---

## 6. Object layouts (Unity 2022.3, from hard-coded readers)

These layouts are the non-TypeTree fallback, written as conditions on the engine version. Only the branches
that apply to 2022.3 are shown. "Editor-only" fields (when `platform == NoTarget (-2)`) are omitted, because
player bundles do not contain them. [confirmed: AS Object.cs / EditorExtension.cs]

Prefer the TypeTree. Each class below lists the fields in order. Except for Texture2DArray, LODGroup and
AvatarMask, which come from TTD only, the layouts are [confirmed: bundles] or [confirmed: client files].

### 6.1 Object base / NamedObject

[confirmed: AS Object.cs, NamedObject.cs]
- Object: nothing in player builds. `u32 m_ObjectHideFlags` exists only when `NoTarget`.
- NamedObject: `string m_Name`.

### 6.2 GameObject (1)

[confirmed: AS-fork GameObject.cs]
1. `i32 count`, then `count × PPtr<Component>` as `m_Components`. For 5.5+ there is no leading `i32` per entry.
2. `i32 m_Layer`
3. `string m_Name`
4. `u16 m_Tag`, then `bool m_IsActive`, with no padding after it. [confirmed: bundles] AS stops reading after `m_Name`.

### 6.3 Component (2) / Transform (4)

[confirmed: AS-fork Component.cs, Transform.cs]
- Component: `PPtr<GameObject> m_GameObject`.
- Transform adds:
  1. `Quaternion m_LocalRotation` (4×f32, x y z w)
  2. `Vector3f m_LocalPosition`
  3. `Vector3f m_LocalScale`
  4. `i32 n`, then `n × PPtr<Transform>` as `m_Children`
  5. `PPtr<Transform> m_Father`

Unity uses a left-handed, Y-up coordinate system. Convert it for the renderer.
[uncertain] This is general Unity knowledge and is not stated in these sources.

### 6.4 MeshFilter (33)

`PPtr<GameObject>`, then `PPtr<Mesh> m_Mesh`. [confirmed: AS-fork MeshFilter.cs]

### 6.5 Renderer (25) base, used by MeshRenderer (23) and SkinnedMeshRenderer (137)

For 2022.3, the fields after Component are listed below. [confirmed: AS-fork Renderer.cs]

1. Flag bytes, then align(4):
   - `bool m_Enabled`
   - `u8 m_CastShadows`
   - `u8 m_ReceiveShadows`
   - `u8 m_DynamicOccludee`
   - `u8 m_StaticShadowCaster`
   - `u8 m_MotionVectors`
   - `u8 m_LightProbeUsage`
   - `u8 m_ReflectionProbeUsage`
   - `u8 m_RayTracingMode`
   - `u8 m_RayTraceProcedural`
2. `u32 m_RenderingLayerMask`
3. `i32 m_RendererPriority`
4. `u16 m_LightmapIndex`
5. `u16 m_LightmapIndexDynamic`
6. `Vector4f m_LightmapTilingOffset`
7. `Vector4f m_LightmapTilingOffsetDynamic`
8. `i32 n`, then `n × PPtr<Material>` as `m_Materials`. Material *i* applies to submesh *i*.
9. `StaticBatchInfo { u16 firstSubMesh; u16 subMeshCount }`
10. `PPtr<Transform> m_StaticBatchRoot`
11. `PPtr<Transform> m_ProbeAnchor`
12. `PPtr<GameObject> m_LightProbeVolumeOverride`
13. `i32 m_SortingLayerID`
14. `i16 m_SortingLayer`
15. `i16 m_SortingOrder`
16. align(4)

MeshRenderer then has `PPtr<Mesh> m_AdditionalVertexStreams` and `PPtr<Mesh> m_EnlightenVertexStream`.
[confirmed: bundles] The 6000.0.67f1 Renderer has three more bytes after `m_RayTraceProcedural`
[confirmed: client files].

Static batching: when `subMeshCount > 0`, the renderer draws the submeshes `[first, first+count)` of a
combined mesh. [uncertain] This is Unity semantics; no renderer checked was batched.

### 6.6 SkinnedMeshRenderer (137)

Fields after Renderer. [confirmed: AS-fork SkinnedMeshRenderer.cs]
1. `i32 m_Quality`
2. `bool m_UpdateWhenOffscreen`
3. `bool m_SkinnedMotionVectors`. [confirmed: bundles] AS calls this byte `m_SkinNormals`.
4. align(4)
5. `PPtr<Mesh> m_Mesh`
6. `i32 n`, then `n × PPtr<Transform>` as `m_Bones`. This array is parallel to `Mesh.m_BindPose`.
7. `f32[] m_BlendShapeWeights`. These are 0..100 per blend-shape channel.
8. `PPtr<Transform> m_RootBone`
9. `AABB m_AABB`
10. `bool m_DirtyAABB`, then align(4)

Items 8 to 10 are [confirmed: bundles]; AS does not read them.

### 6.7 Mesh (43)

Fields after NamedObject, in order, for 2022.3. [confirmed: AS-fork Mesh.cs]

1. `i32 n`, then `n × SubMesh`. Each SubMesh is:
   - `u32 firstByte`: byte offset into the index buffer
   - `u32 indexCount`
   - `i32 topology` (GfxPrimitiveType: 0 Triangles, 1 TriangleStrip, 2 Quads, 3 Lines, 4 LineStrip, 5 Points)
   - `u32 baseVertex`: added to every index (section 6.7.4)
   - `u32 firstVertex`
   - `u32 vertexCount`
   - `AABB localAABB` (center Vector3f, extent Vector3f)
2. `BlendShapeData m_Shapes`:
   - `i32 nv`, then `nv × BlendShapeVertex`. Each vertex is `Vector3f vertex`, `Vector3f normal`, `Vector3f tangent`, `u32 index`, 40 bytes in total.
   - `i32 ns`, then `ns × MeshBlendShape`. Each shape is `u32 firstVertex`, `u32 vertexCount`, `bool hasNormals`, `bool hasTangents`, then align(4).
   - `i32 nc`, then `nc × MeshBlendShapeChannel`. Each channel is `string name`, `u32 nameHash`, `i32 frameIndex`, `i32 frameCount`. `nameHash` is the CRC-32 of the name [confirmed: bundles].
   - `f32[] fullWeights`: frame weights indexed by `frameIndex`.
3. `Matrix4x4f[] m_BindPose` (`i32` count, then 16×f32 per matrix)
4. `u32[] m_BoneNameHashes`
5. `u32 m_RootBoneNameHash`
6. `i32 n`, then `n × MinMaxAABB` (24 bytes each) as `m_BonesAABB`
7. `i32 n`, then `n × u32` as `m_VariableBoneCountWeights`
8. `u8 m_MeshCompression`, `bool m_IsReadable`, `bool m_KeepVertices`, `bool m_KeepIndices`, then align(4)
9. `i32 m_IndexFormat` (0 = UInt16, 1 = UInt32)
10. `m_IndexBuffer`: `i32 byteSize`, then `byteSize` bytes, then align(4)
11. `VertexData m_VertexData` (6.7.1)
12. `CompressedMesh m_CompressedMesh` (6.7.3)
13. `AABB m_LocalAABB` (24 bytes)
14. `i32 m_MeshUsageFlags`
15. `i32 m_CookingOptions` (2022.1+)
16. `u8[] m_BakedConvexCollisionMesh`, then align(4)
17. `u8[] m_BakedTriangleCollisionMesh`, then align(4)
18. `f32 m_MeshMetrics[2]`
19. align(4), then `StreamingInfo m_StreamData` (6.9). When its `path` is non-empty, the vertex data bytes live in the `.resS` node, not in `m_DataSize`.

#### 6.7.1 VertexData (2018+)

[confirmed: AS-fork Mesh.cs VertexData]

```
u32 m_VertexCount
i32 channelCount            // 14 channels in 2018+
repeat: ChannelInfo { u8 stream; u8 offset; u8 format; u8 dimension (low 4 bits) }
u8[] m_DataSize             // i32 len + raw interleaved vertex bytes; then align(4)
```

Streams are **not** serialized in 5.0+. Derive them as follows:
- `streamCount = max(channel.stream) + 1`
- For each stream *s*, `stride = Σ dimension × sizeof(format)` over the channels where `stream == s` and `dimension > 0`.
- Streams are laid out back to back. `offset_s+1 = align16(offset_s + vertexCount × stride_s)`.

A component's byte position is `stream.offset + channel.offset + stream.stride × v + componentSize × d`.

The last stream is not padded: the data length is exactly `offset_last + vertexCount × stride_last`.
The high 4 bits of `dimension` can be non-zero: Float16 channels stored with 4 components have the byte
`0x34`. Mask with `0xF`. [confirmed: bundles]

Channel index → semantic, for 2018+. [confirmed: AS-fork `ReadVertexData`]

| idx | Channel |
|---|---|
| 0 | Vertex (position) |
| 1 | Normal |
| 2 | Tangent |
| 3 | Color |
| 4–11 | TexCoord0–7 |
| 12 | BlendWeight |
| 13 | BlendIndices |

#### 6.7.2 VertexFormat (2019+, so the raw byte is the enum value)

[confirmed: AS-fork MeshHelper]

| Value | Format | Size |
|---|---|---|
| 0 | Float | 4 |
| 1 | Float16 | 2 |
| 2 | UNorm8 | 1 |
| 3 | SNorm8 | 1 |
| 4 | UNorm16 | 2 |
| 5 | SNorm16 | 2 |
| 6 | UInt8 | 1 |
| 7 | SInt8 | 1 |
| 8 | UInt16 | 2 |
| 9 | SInt16 | 2 |
| 10 | UInt32 | 4 |
| 11 | SInt32 | 4 |

Normalisation rules:
- UNorm8 = `b/255`
- SNorm8 = `max(b/127, -1)`
- UNorm16 = `v/65535`
- SNorm16 = `max(v/32767, -1)`

[confirmed: AS-fork Mesh.cs `MeshHelper.BytesToFloatArray`, `GetFormatSize`]

Formats ≥ UInt8 are integers. Note that format values differ in 2017.x and pre-2017, which AS remaps.

Skinning: BlendWeight (12) and BlendIndices (13) give up to 4 influences per vertex. A mesh with
BlendIndices of dimension 1 and no BlendWeight has one bone per vertex with weight 1. `m_VariableBoneCountWeights`
is `{ vector<u32> m_Data }` and was empty in all 487 meshes checked [confirmed: bundles; client files].
When it is not empty it replaces the two channels. The first `vertexCount + 1` words are start indices into
`m_Data`. Vertex *v* owns words `m_Data[v]` to `m_Data[v+1] - 1`. Each of those words is one influence: low
16 bits are the bone index, high 16 bits are the weight × 65535 [disasm UnityPlayer.dll 6000.0.67f1-DWR:
@0x49CA40, @0x1176840]. That 2022.3 files use the same words is [uncertain: same field and type tree; none seen].
This matches the `Mesh.SetBoneWeights` documentation: up to 255 weights per vertex, stored as 16-bit
normalized values.

#### 6.7.3 CompressedMesh (5.0+ layout)

Used when `m_MeshCompression != 0`. In that case VertexData and IndexBuffer may be empty.
[confirmed: AS-fork CompressedMesh] On 22 compressed meshes (levels 2 and 3, unskinned) both were empty,
the item counts matched the rules below and the decoded positions filled `m_LocalAABB` [confirmed: bundles].

Field order:
- `PackedFloatVector m_Vertices`
- `PackedFloatVector m_UV`
- `PackedFloatVector m_Normals`
- `PackedFloatVector m_Tangents`
- `PackedIntVector m_Weights`
- `PackedIntVector m_NormalSigns`
- `PackedIntVector m_TangentSigns`
- `PackedFloatVector m_FloatColors`
- `PackedIntVector m_BoneIndices`
- `PackedIntVector m_Triangles`
- `u32 m_UVInfo`

For 5.0+ there is no `m_BindPoses` (only < 5) and no `m_Colors` PackedIntVector (only 3.5–4.x); `m_UVInfo` exists for 5.0+.
[confirmed: AS-fork Mesh.cs `CompressedMesh`]

Packed vector layouts. [confirmed: AS AnimationClip.cs `PackedFloatVector(ObjectReader)`, `PackedIntVector(ObjectReader)`]
- PackedFloatVector: `u32 m_NumItems; f32 m_Range; f32 m_Start; i32 n; u8[n] m_Data; align4; u8 m_BitSize; align4`
- PackedIntVector: `u32 m_NumItems; i32 n; u8[n] m_Data; align4; u8 m_BitSize; align4`

Bit unpacking is LSB-first across bytes. [confirmed: UPy helpers/PackedBitVector.py]

```
bitPos = bitSize*start; idx = bitPos/8; bitPos %= 8
for each item: value=0; bits=0
   while bits < bitSize:
      value |= (data[idx] >> bitPos) << bits
      n = min(bitSize-bits, 8-bitPos); bitPos += n; bits += n
      if bitPos == 8: idx++; bitPos = 0
   item = value & ((1<<bitSize)-1)
float = item * (range / ((1<<bitSize)-1)) + start      // bitSize==0 → start
```

Decompression semantics:
[confirmed: AS-fork Mesh.cs `DecompressCompressedMesh`, ~L1078]
- **Vertices**: `vertexCount = m_Vertices.numItems / 3`; unpack as floats, 3 per vertex.
- **UV**, when `m_UVInfo != 0`: for `uv` in 0..8, `bits = (m_UVInfo >> (uv*4)) & 0xF`. If `bits & 4`
  (kUVChannelExists), `dim = 1 + (bits & 3)`. Unpack `dim × vertexCount` floats starting at item
  `uvSrcOffset`, assign them to TexCoord*uv*, then `uvSrcOffset += dim × vertexCount`.
  When `m_UVInfo == 0`: UV0 = 2 floats per vertex from item 0. UV1 = 2 floats per vertex from item
  `2×vertexCount`, only if `m_UV.numItems >= 4×vertexCount`.
- **Normals**: unpack `(x, y)` pairs (`numItems/2` normals). `z = sqrt(1 - x² - y²)`. If that is negative, use
  `z = 0` and normalise `(x, y, 0)`. If `NormalSigns[i] == 0`, negate z.
- **Tangents**: the same `(x, y)` → z reconstruction. The sign of z is `TangentSigns[2i]` (0 means negate). `w = TangentSigns[2i+1] > 0 ? 1 : -1`.
- **FloatColors** (5.0+): unpack floats, 4 per vertex (RGBA).
- **Skin**: walk `m_Weights` (ints) and `m_BoneIndices` (ints) in step. Each weight is `w/31`. Accumulate
  `sum`. When `sum >= 31`, zero the remaining slots of that vertex and move to the next vertex. When three
  weights are read and `sum < 31`, the 4th weight is `(31 - sum)/31` and takes one more bone index, then move to the next vertex.
- **Triangles**: `m_Triangles` unpacked as ints is the index buffer. AS-fork has a special case: when the format is
  32-bit and `numItems/2 == Σ submesh.indexCount`, it reinterprets `m_Data` as raw u32 values (AssetStudioMod issue #147).

#### 6.7.4 Index buffer

For a UInt16 index format, use `byteSize/2` u16 values, then align(4). For UInt32, use `byteSize/4` u32
values (already 4-aligned). For submesh *i*, the first index is `firstByte / indexSize`, and the count is `indexCount`.
[confirmed: AS-fork `ReadIndexBuffer`, `GetTriangles` (`firstIndex = firstByte/2`, halved again for 32-bit)]
Add `baseVertex` to each index: it is the offset applied to every index to get the final vertex
[confirmed: https://docs.unity3d.com/2022.3/Documentation/ScriptReference/Rendering.SubMeshDescriptor-baseVertex.html].
AS-fork `GetTriangles` does not add it, which is harmless when it is 0, as in all 503 submeshes checked.
Non-triangle topologies: AS-fork de-stripifies TriangleStrip and skips degenerate triangles.

### 6.8 Texture2D (28), 2022.2+ layout

The Texture base comes after NamedObject. [confirmed: AS Texture.cs]
1. `i32 m_ForcedFallbackFormat`
2. `bool m_DownscaleFallback`
3. `bool m_IsAlphaChannelOptional`
4. align(4)

Texture2D fields follow. [confirmed: AS-fork Texture2D.cs, 2022.2 branch]
1. `i32 m_Width`
2. `i32 m_Height`
3. `u32 m_CompleteImageSize`
4. `i32 m_MipsStripped`
5. `i32 m_TextureFormat`
6. `i32 m_MipCount`
7. `bool m_IsReadable`
8. `bool m_IsPreProcessed`
9. `bool m_IgnoreMipmapLimit`, then align(4)
10. `string m_MipmapLimitGroupName`
11. `bool m_StreamingMipmaps`, then align(4)
12. `i32 m_StreamingMipmapsPriority`
13. `i32 m_ImageCount`
14. `i32 m_TextureDimension`
15. GLTextureSettings: `i32 m_FilterMode`, `i32 m_Aniso`, `f32 m_MipBias`, `i32 m_WrapU`, `i32 m_WrapV`, `i32 m_WrapW`
16. `i32 m_LightmapFormat`
17. `i32 m_ColorSpace`
18. `u8[] m_PlatformBlob`, then align(4)
19. `i32 image_data_size`, then that many bytes. When the size is 0, the pixels are streamed: see `StreamingInfo m_StreamData`.

**Perfare AS (unforked) lacks the 2022.2 `m_IgnoreMipmapLimit` alignment and `m_MipmapLimitGroupName`.
Do not use its layout for VRChat.** [confirmed: diff of AS vs AS-fork Texture2D.cs]

Mipmaps and streaming [confirmed: bundles; client files]:
- The mip chain is contiguous, largest mip first, with no padding between mips. Mip *i* is
  `max(1, w >> i) × max(1, h >> i)`, rounded up to whole blocks.
- `m_CompleteImageSize` is the size of one image with all its mips. The data length is
  `m_CompleteImageSize × m_ImageCount`.
- A Cubemap (89) has the Texture2D fields, `m_ImageCount = 6`, then `PPtr<Texture2D>[] m_SourceTextures`.
  Faces are stored one after another, each with its full mip chain. The face order is +X, -X, +Y, -Y, +Z, -Z, as in
  `UnityEngine.CubemapFace` [uncertain: inferred from the enum and the engine's pixel setter, not from pixels].
- Almost all textures are streamed: `image data` is empty and `m_StreamData` gives one range in the
  `.resS` node, at an offset that is a multiple of 16.
- `m_StreamingMipmaps = 1` does not change the layout. All mips are still in that one range, so a client
  that wants a smaller texture skips the first mips and reads the rest.
- `m_LightmapFormat` is Unity's `TextureUsageMode` (3 = DXT5nm normal map, 4 = plain normal map).

#### TextureFormat values

[confirmed: UPy enums/TextureFormat.py]

| Format | Value |
|---|---|
| Alpha8 | 1 |
| ARGB4444 | 2 |
| RGB24 | 3 |
| **RGBA32** | **4** |
| ARGB32 | 5 |
| RGB565 | 7 |
| R16 | 9 |
| **DXT1** | **10** |
| DXT3 | 11 |
| **DXT5** | **12** |
| RGBA4444 | 13 |
| BGRA32 | 14 |
| RHalf | 15 |
| RGHalf | 16 |
| RGBAHalf | 17 |
| RFloat | 18 |
| RGFloat | 19 |
| RGBAFloat | 20 |
| RGB9e5Float | 22 |
| BC6H | 24 |
| **BC7** | **25** |
| BC4 | 26 |
| BC5 | 27 |
| **DXT1Crunched** | **28** |
| **DXT5Crunched** | **29** |
| ETC_RGB4 | 34 |
| EAC_R | 41 |
| EAC_R_SIGNED | 42 |
| EAC_RG | 43 |
| EAC_RG_SIGNED | 44 |
| **ETC2_RGB** | **45** |
| ETC2_RGBA1 | 46 |
| **ETC2_RGBA8** | **47** |
| ASTC_RGB_4x4 / 5x5 / 6x6 / 8x8 / 10x10 / 12x12 | 48 / 49 / 50 / 51 / 52 / 53 |
| ASTC_RGBA_4x4 / 5x5 / 6x6 / 8x8 / 10x10 / 12x12 | 54 / 55 / 56 / 57 / 58 / 59 |
| RG16 | 62 |
| R8 | 63 |
| ETC_RGB4Crunched | 64 |
| ETC2_RGBA8Crunched | 65 |
| ASTC_HDR_4x4 … ASTC_HDR_12x12 | 66 … 71 |
| RG32 | 72 |
| RGB48 | 73 |
| RGBA64 | 74 |

Unused in the expected platforms: PVRTC values 30–33 and ATC values 35–36.

Per platform:
- **PC**: RGB24, RGBA32, DXT1, DXT5, BC6H, BC7 and both crunched DXT formats occur; crunched DXT was the
  most common. [confirmed: bundles]
- **Quest/Android**: ASTC and ETC2. [uncertain] No Android bundle was available.

**Crunch**: for engine ≥ 2017.3, and always for the ETC crunched formats, decode with **Unity's crunch fork**
("unitycrunch"). This yields DXT1/DXT5/ETC1/ETC2A8 blocks, which are then decoded or uploaded normally.
Older engines use the original crunch. [confirmed: AS AssetStudioUtility/Texture2DConverter.cs `UnpackCrunch`;
both decoders are in AS `Texture2DDecoderNative/`.] For a Rust client, upload BCn/ASTC/ETC2 directly when
the GPU supports them, and transcode only crunched or unsupported formats.

### 6.9 StreamingInfo

[confirmed: AS Texture2D.cs, 2020+ branch]
- `u64 offset`, read as i64 in 2020+
- `u32 size`
- `string path`: typically `"archive:/CAB-<hash>/CAB-<hash>.resS"`

Resolve the path by its basename against the bundle's directory nodes. UPy also tries the variants
`.resource`, `.assets.resS` and `.resS`. Then read `size` bytes at `offset` within that node.
[confirmed: UPy helpers/ResourceReader.py, AS ResourceReader.cs]

AudioClip uses a different record, `m_Resource { string m_Source; u64 m_Offset; u64 m_Size }`, that points
into the `.resource` node. The range is an FMOD `FSB5` bank with one Vorbis sample in all 71 clips.
[confirmed: bundles]

### 6.10 Material (21), 2021.2.18+ layout

Fields after NamedObject. [confirmed: AS-fork Material.cs]
1. `PPtr<Shader> m_Shader`
2. `string[] m_ValidKeywords`
3. `string[] m_InvalidKeywords`
4. `u32 m_LightmapFlags`
5. `bool m_EnableInstancingVariants`, `bool m_DoubleSidedGI`, then align(4). [confirmed: bundles] AS-fork reads only the first.
6. `i32 m_CustomRenderQueue`
7. `map<string,string> stringTagMap`: `i32 n`, then `n × (string, string)`
8. `string[] disabledShaderPasses`
9. `UnityPropertySheet m_SavedProperties`, which contains:
   - `i32 n`, then `n × (string name, UnityTexEnv { PPtr<Texture> m_Texture; Vector2f m_Scale; Vector2f m_Offset })` as `m_TexEnvs`
   - `i32 n`, then `n × (string, i32)` as `m_Ints` (2021+)
   - `i32 n`, then `n × (string, f32)` as `m_Floats`
   - `i32 n`, then `n × (string, ColorRGBA f32×4)` as `m_Colors`
10. `m_BuildTextureStacks`: `i32 n`, then `n × (string groupName, string itemName)`. [confirmed: bundles] Not read by AS.

For mapping to substitute shaders, the useful property names are the Unity-standard and
Poiyomi/lilToon conventions: `_MainTex`, `_Color`, `_BumpMap`, `_EmissionMap`, `_EmissionColor`, `_Cutoff`,
`_Mode`, and keywords such as `_ALPHATEST_ON` and `_ALPHABLEND_ON`. [uncertain] These are common shader
conventions and are not from the cited sources.

### 6.11 Shader (48)

A renderer that substitutes shaders rather than executing them needs only the shader's **name**, to
choose a substitute (for example "Standard", "VRChat/Mobile/...", "Poiyomi ..." or "lilToon").
- The name is `m_ParsedForm.m_Name`. `m_Name` was empty in all 104 shaders. [confirmed: bundles]
- `platforms` lists shader compiler platforms; it was `[4]` (D3D11) in every Windows bundle.
- `offsets`, `compressedLengths` and `decompressedLengths` are indexed `[platform][segment]`. Each segment is
  one raw LZ4 block inside `compressedBlob`; the segments are contiguous and cover it. Segment 0 starts
  with `u32 count` and `count × (u32 offset, u32 length, u32 segment)`. [confirmed: bundles]
- The entries themselves can be ignored by a renderer that substitutes shaders. See
  [`struct Shader`](unity-assetbundle.md).

### 6.12 AssetBundle (142), the manifest object

Fields after NamedObject. [confirmed: AS AssetBundle.cs (items 1–2), AS-fork AssetBundle.cs (items 1–8)]
1. `i32 n`, then `n × PPtr<Object>` as `m_PreloadTable`
2. `i32 n`, then `n × (string key, AssetInfo { i32 preloadIndex; i32 preloadSize; PPtr<Object> asset })` as `m_Container`
3. `AssetInfo m_MainAsset`
4. (5.4.x only) `i32 n`, then `n × (i32, i32)` as the class version map. Not present in 2022.3.
5. `u32 m_RuntimeCompatibility` (4.2+)
6. `string m_AssetBundleName` (5.0+)
7. `string[] m_Dependencies` (5.0+)
8. `bool m_IsStreamedSceneAssetBundle` (5.0+). AS-fork stops reading here.

The path ID of the AssetBundle object was 1 in the 37 prefab bundles and 2 in the world bundle, so find it by
class ID. [confirmed: bundles]

Semantics: the container key (an asset path) maps to the main asset pointer. The objects
`m_PreloadTable[preloadIndex .. preloadIndex+preloadSize)` must be loaded before the main asset is used.
`m_MainAsset` was null in every bundle checked: take the root from `m_Container`. Each cached prefab
bundle had exactly one `.prefab` entry, a GameObject. [confirmed: bundles] That avatar bundles look the same
is [uncertain].

After `m_IsStreamedSceneAssetBundle` come align(4), `i32 m_ExplicitDataLayout` (0), `i32 m_PathFlags` (7) and
`map<string,string> m_SceneHashes` (empty in every bundle checked). [confirmed: bundles]

World bundles are *streamed scene* bundles: `m_IsStreamedSceneAssetBundle = true`. The `.sharedAssets` node
holds the AssetBundle and PreloadData objects and the shared assets. The scene node holds the GameObjects,
RenderSettings and LightmapSettings, and refers to the first node through an
`archive:/BuildPlayer-<scene>/BuildPlayer-<scene>.sharedAssets` external. `m_Container` has one `.unity`
entry with a null asset. [confirmed: bundles, on the one world shipped with the client]

### 6.13 Other classes

Field lists for AnimationClip, AnimatorController, Animator, Avatar, AvatarMask, AudioClip, ParticleSystem,
Cloth, Rigidbody, colliders, LODGroup, Light, RenderSettings, Texture2DArray, MonoBehaviour and MonoScript
are in [`docs/formats/unity-assetbundle.md`](unity-assetbundle.md). The table of layout changes from 2022.3.22f1 to
6000.0.67f1 is [there too](unity-assetbundle.md).

---

## 7. Loading pipeline

1. Parse the UnityFS header. Stop if `flags & 0x1400` (section 2.7). Locate and decompress the blocks-info, then build the block → offset map.
2. For each directory node, map its range lazily (decompress the covering blocks on demand).
3. For each node that passes the SerializedFile sanity check (3.1), parse the metadata. Index objects by
   `(fileIndex, pathID)`.
4. Find the object with class 142 (AssetBundle). Walk `m_Container` and the preload ranges.
5. For each GameObject root, walk `Transform.m_Children` to build the scene graph. Attach the components:
   MeshFilter + MeshRenderer, or SkinnedMeshRenderer.
6. Decode the referenced Mesh, Material and Texture2D lazily. Resolve StreamingInfo from the `.resS` nodes.
7. For a PPtr into externals that are not present (Unity built-in resources), substitute defaults
   (white texture, default material).
8. MonoBehaviours (114), which hold VRChat SDK components, are only decodable through their type tree.
   For rendering, they can be ignored apart from what a later milestone needs.

Safety limits. A reader should apply these; AS-fork has similar checks such as `ThrowIfTooLarge`:
- Validate every count against the remaining bytes before allocating.
- Cap decompressed sizes.
- Reject `byteStart + byteSize` outside the file.
- Bound the TypeTree recursion depth.

---

## 8. Test vectors

Annotated real bytes are in the [worked example](unity-assetbundle.md): an LZ4HC bundle header with its
blocks-info, a SerializedFile v22 header with the first type tree, one object, an LZMA bundle header and a
protected header. They come from the bundles shipped with the client, so any installed copy reproduces them.
UPy's `tests/samples/*` are tiny files (about 130 bytes, most likely Git LFS pointers) and were not used.

Header of a readable bundle, field by field:

```
Offset  Bytes                                             Meaning
000000  55 6E 69 74 79 46 53 00                           "UnityFS\0"
000008  00 00 00 08                                       version = 8 (BE)
00000C  35 2E 78 2E 78 00                                 "5.x.x\0"
000012  32 30 32 32 2E 33 2E 32 32 66 31 00               "2022.3.22f1\0"
00001E  00 00 00 00 02 35 2C C5                           size = file size (i64 BE)
000026  00 00 07 8D                                       compressedBlocksInfoSize = 0x78D
00002A  00 00 13 5F                                       uncompressedBlocksInfoSize = 0x135F
00002E  00 00 02 43                                       flags = 0x243 = LZ4HC(3) | Combined(0x40) | PadAtStart(0x200)
000032  00 ...                                            align to 0x40 (v>=7: 16-byte alignment)
000040  <blocks-info, LZ4HC-compressed, 0x78D bytes>      then align to 0x7D0: data
```

---

## 9. Gaps (summary)

- `[uncertain]` `m_VariableBoneCountWeights` (§6.7.2) is read from the 6000.0 engine. No mesh with a non-empty
  array has been seen in a 2022.3.22f1 bundle.
- SPEC-GAP: no readable third-party avatar, world, Android or iOS bundle has been checked.
- Protected `6000.0.67f1-DWR` bundles are encrypted with a key the client receives from VRChat's
  servers at runtime (tied to the authenticated session), not stored in the file. Nothing in the
  download lets a reader derive it, so their contents, type trees included, cannot be read outside
  the client. This page detects and rejects them (section 2.7); it does not attempt decryption,
  because there is nothing in the bytes to decrypt them with.
- `[uncertain]` Cubemap face order: a cubemap with known, distinct faces would settle it.
- `[uncertain]` That uploads are LZMA and recompressed to LZ4 for the cache.
- `TODO` The v23+ `TypeTreeNodeInfoHandler`, which is not needed for 2022.3 or for the 6000.0.67f1 client.

---

## Sources

- VRChat current Unity version: https://creators.vrchat.com/sdk/upgrade/current-unity-version/
- AS BundleFile: https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/BundleFile.cs
- AS SerializedFile: https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/SerializedFile.cs
- AS SerializedFileFormatVersion: https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/SerializedFileFormatVersion.cs
- AS TypeTreeHelper: https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/TypeTreeHelper.cs
- AS CommonString: https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/CommonString.cs
- AS FileIdentifier / ObjectInfo / PPtr: https://github.com/Perfare/AssetStudio/tree/master/AssetStudio (FileIdentifier.cs, ObjectInfo.cs, Classes/PPtr.cs)
- AS Classes (Object, EditorExtension, NamedObject, Texture, Texture2D, AssetBundle): https://github.com/Perfare/AssetStudio/tree/master/AssetStudio/Classes
- AS Texture2DConverter (crunch selection): https://github.com/Perfare/AssetStudio/blob/master/AssetStudioUtility/Texture2DConverter.cs
- AS native decoders (crunch, unitycrunch): https://github.com/Perfare/AssetStudio/tree/master/Texture2DDecoderNative
- AS-fork Mesh: https://github.com/aelurum/AssetStudio/blob/master/AssetStudio/Classes/Mesh.cs
- AS-fork Texture2D: https://github.com/aelurum/AssetStudio/blob/master/AssetStudio/Classes/Texture2D.cs
- AS-fork Material, Renderer, SkinnedMeshRenderer, GameObject, Transform, MeshFilter, Component: https://github.com/aelurum/AssetStudio/tree/master/AssetStudio/Classes
- UPy BundleFile: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/files/BundleFile.py
- UPy SerializedFile: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/files/SerializedFile.py
- UPy bundle enums: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/enums/BundleFile.py
- UPy CompressionHelper: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/helpers/CompressionHelper.py
- UPy PackedBitVector: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/helpers/PackedBitVector.py
- UPy ResourceReader: https://github.com/K0lb3/UnityPy/blob/master/UnityPy/helpers/ResourceReader.py
- UPy enums (ClassIDType, TextureFormat, BuildTarget): https://github.com/K0lb3/UnityPy/tree/master/UnityPy/enums
- AR BundleVersion: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/BundleFiles/BundleVersion.cs
- AR FormatVersion: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/SerializedFiles/FormatVersion.cs
- AR SerializedFileHeader: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/SerializedFiles/Parser/SerializedFileHeader.cs
- AR NodeFlags: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/BundleFiles/FileStream/NodeFlags.cs
- AR StorageBlockFlags: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/BundleFiles/FileStream/StorageBlockFlags.cs
- AR FileStreamBundleHeader: https://github.com/AssetRipper/AssetRipper/blob/master/Source/AssetRipper.IO.Files/BundleFiles/FileStream/FileStreamBundleHeader.cs
- AS AnimationClip (PackedFloatVector / PackedIntVector readers): https://github.com/Perfare/AssetStudio/blob/master/AssetStudio/Classes/AnimationClip.cs
- AS-fork AssetBundle: https://github.com/aelurum/AssetStudio/blob/master/AssetStudio/Classes/AssetBundle.cs
- AS-fork Texture (2023.2 change): https://github.com/aelurum/AssetStudio/blob/master/AssetStudio/Classes/Texture.cs
- TTD: https://github.com/AssetRipper/TypeTreeDumps (InfoJson/2022.3.22f1.json, InfoJson/6000.0.67f1.json)
- UnityCsReference 2022.3 (TextureUsageMode, ShaderCompilerPlatform): https://github.com/Unity-Technologies/UnityCsReference/tree/2022.3
- Unity SubMeshDescriptor.baseVertex: https://docs.unity3d.com/2022.3/Documentation/ScriptReference/Rendering.SubMeshDescriptor-baseVertex.html
- Unity Mesh.SetBoneWeights: https://docs.unity3d.com/ScriptReference/Mesh.SetBoneWeights.html
- UPy TypeTreeNode (blob node struct `hBBIIiii` + `Q`): https://github.com/K0lb3/UnityPy/blob/master/UnityPy/helpers/TypeTreeNode.py

---

## Verification notes

Second pass, December 2026: the real-bundle check described at the top. It settled the type tree, node
flag, common-string, `char`, node naming, Shader name, mip order, AssetBundle tail, Renderer tail and
LZMA props questions, and replaced the earlier claim that VRChat bundles are never protected. The notes below are
the first pass; where they disagree with the sections above, the sections above are right.

An independent verifier re-read the cited source files (raw GitHub, master branches, fetched 2026-11-21) and the
VRChat "current Unity version" page, which still lists `2022.3.22f1`. No VRChat or Photon servers were contacted.

**Corrected**
- 3.6 common-string table: offset `0` is `AABB`, not `AnimationClip`. `AnimationClip` is at `5`, and `34 AnimationState` was added (AS CommonString.cs).
- 1 / Primitive conventions: the bundle big-endian claim cited AR SerializedFileHeader.cs, which covers the
  SerializedFile header only. The citation now points at AS/UPy BundleFile and AR FileStreamBundleHeader.

**Resolved TODOs / upgraded to confirmed**
- BuildTarget `iOS = 9` (UPy).
- PPtr `m_FileID - 1` externals indexing (AS PPtr.cs `TryGetAssetsFile`).
- Directory node flags: `1 Directory, 2 Deleted, 4 SerializedFile` (AR NodeFlags.cs).
- PackedFloatVector / PackedIntVector field layout (AS AnimationClip.cs).
- CompressedMesh decode: UV info, normal/tangent reconstruction, skin weights, triangles (AS-fork `DecompressCompressedMesh`).
- SNorm16 normalisation `max(v/32767, -1)` (AS-fork `BytesToFloatArray`).
- AssetBundle fields `m_MainAsset`, `m_RuntimeCompatibility`, `m_AssetBundleName`, `m_Dependencies`, `m_IsStreamedSceneAssetBundle` (AS-fork AssetBundle.cs).
- AR `IsSerializedFileHeader` full check list (adds the 16-byte minimum and `fileSize >= 29`).

**Downgraded to [uncertain] or clarified**
- The Unity-release boundaries for archive versions 6/7/8. AR only gives enum names. UPy's 2019.4.15 alignment special case applies to 2019.x only.
- "Unity writes LZMA props 0x5D / dict 0x800000": these are UPy's writer defaults.
- "0x40 always set in practice".
- The TypeTree node `typeFlags` bit0 = IsArray: no reader uses it.
- The SkinnedMeshRenderer byte name `m_SkinnedMotionVectors` (AS calls it `m_SkinNormals`).
- Material `m_DoubleSidedGI` (commented out in AS-fork).
- Index `baseVertex` addition: AS-fork `GetTriangles` does not add it.
- The UPy writer flag combinations: the low 6 bits compress the blocks-info only, and per-block compression comes from the block flags.

**Re-checked and left unchanged (matches source)**
- The UnityFS header field order and widths.
- The ArchiveFlags / StorageBlockFlags masks and the UPy old/new flag version gate (2020.3.34 / 2021.3.2 / 2022.1.1).
- The blocks-info layout, including the v≥9 `u64 offset`.
- The compression enum and the LZ4 chunk size `0x20000`.
- The legacy UnityWeb header.
- The SerializedFile header offsets (0x00–0x30).
- The metadata order, SerializedType, ObjectInfo (24 bytes per v22 entry), FileIdentifier and the TypeTree blob (24/32-byte nodes).
- TypeTreeHelper array/map/TypelessData/align rules.
- The class IDs, TextureFormat values and the Texture/Texture2D 2022.2+ layout.
- GLTextureSettings, StreamingInfo, ResourceReader name variants, Material 2021.2.18+ and the Renderer 2022.3 path.
- The SkinnedMeshRenderer read order and Mesh 2022.3 field order, SubMesh, VertexData/stream derivation (align 16) and VertexFormat sizes.
- Crunch selection (`UnpackUnityCrunch` for 2017.3+ or ETC crunched formats). AS Texture2DDecoderNative contains `crunch/` and `unitycrunch/`.
- The synthetic test vectors: offsets and the flags value 0x243 recomputed and correct.
