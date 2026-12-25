// Format:  Unity AssetBundle as shipped by VRChat: the UnityFS archive (header, blocks-info,
//          storage blocks, directory), the SerializedFile ("CAB-*" node) inside it (header,
//          metadata, type table, TypeTree, object table, script types, externals), the
//          TypeTree-driven object encoding, and selected fields of the main asset classes.
// Magic:   "UnityFS\0" at 0x00 of the bundle file
// Files:   VRChat worlds (.vrcw) and avatars (.vrca); inside them the nodes "CAB-<hash>"
//          (SerializedFile) and "CAB-<hash>.resS" (raw resource, see StreamingInfo).
// Covers:  three version schemes, written as follows everywhere in this file:
//          "archive vN" = BundleHeader.version (UnityFS archive format version), 6-9;
//          "vN" = SerializedFileHeader.version (SerializedFile format version), with
//          v22 the main path; "Unity X.Y.Z" = the engine version, compared as
//          (major, minor, patch) parsed from strings such as "2022.3.22f1" ("5.x.x" and
//          "0.0.0" do not parse). VRChat ships Unity 2022.3.22f1, so archive v8 and v22
//          are the paths that matter; other branches are documented where known.
//          Also: the Avatar asset (class 90) model, HumanBodyBones and the 95 muscles, and the
//          VRChat SDK MonoBehaviours VRCAvatarDescriptor, VRC_SceneDescriptor (spawn points) and
//          PipelineManager (docs/protocol/vrchat-movement-avatars.md §3, §4).
//          Out of scope: export / re-serialization, the legacy archive layout below archive v6
//          (UnityWeb/UnityRaw, see docs/protocol/unity-assetbundle.md §2.6), SerializedFile
//          v23+ TypeTree nodes (TODO), class layouts read without a TypeTree (TODO).
// Order:   UnityFS (BundleHeader, BlocksInfo, StorageBlock, DirectoryNode) and
//          SerializedFileHeader are big-endian; every such member is marked BE.
//          SerializedFile metadata and object data (every type from SerializedFileMetadata
//          on) use the byte order selected by SerializedFileHeader.endian: 0 = little-endian
//          (PC and Android builds), non-zero = big-endian; those members are unmarked
//          ("file order"). Fixed structs in file order overlay a little-endian file
//          directly; for a big-endian file byte-swap each member first. Exceptions, marked
//          LE: LzmaBlock.dict_size, and Texture2D pixel data. Integers are two's complement.
//          cstring = NUL-terminated UTF-8. Every count is an i32; a valid count is
//          non-negative and fits in the remaining bytes. Alignment pads with zeros and is
//          relative to the start of the enclosing stream: the bundle file for UnityFS,
//          the SerializedFile node for metadata and object data.
// Sources: docs/protocol/unity-assetbundle.md (research notes on the third-party readers
//          AssetStudio, UnityPy, AssetRipper, with per-claim confidence tags). No real
//          bundle has been checked against this header (TODO in the top comment).
//          docs/protocol/vrchat-movement-avatars.md §3-§4 (AssetStudio Avatar.cs, UnityCsReference
//          2022.3, VRChat SDK prefabs and scenes, ClientSim).
// Notes:   File tree: BundleHeader (BE; then pad to a 16-byte boundary since archive v7);
//          BlocksInfo blob (compressed by flags & 0x3F; here, or at EOF if flags & 0x80) =
//          hash[16], StorageBlock[block_count], DirectoryNode[node_count] (offset/size into the
//          concatenated uncompressed stream); [pad to a 16-byte boundary if flags & 0x200 under
//          the new flag rule]; data blocks (each compressed by StorageBlock.flags & 0x3F). The
//          concatenated uncompressed stream is sliced by DirectoryNode into "CAB-<hash>"
//          (SerializedFile: NodeFlags 0x4, or passes the header sanity check) and
//          "CAB-<hash>.resS" (raw resource: streamed vertex / pixel data, see StreamingInfo).
//          SerializedFile = SerializedFileHeader (BE) + SerializedFileMetadata (file byte order
//          from here on: UnitySerializedType[] -> TypeTreeBlob -> TypeTreeNode[] + string buffer,
//          ObjectInfo[], ScriptType[], FileIdentifier[] externals (UnityPPtr.m_FileID n ->
//          externals[n-1]), UnitySerializedType[] ref types) + object data at data_offset +
//          ObjectInfo.byte_start.
//          Reading an object: find its ObjectInfo, take its type from
//          SerializedFileMetadata.types, and walk that type's TypeTree from the root over the
//          object's bytes (walk rules and primitive type names on TypeTreeNode). The asset-class
//          structs (GameObject, Mesh, Texture2D, ...) list selected fields by TypeTree name in
//          Unity 2022.3 order; they are models, not byte overlays. Everything here is read-only
//          parsing of content the local user can already view.
// TODO:    open questions:
//          - Real (non-synthetic) test vectors: the earlier worked examples were synthetic and have
//            been dropped. A captured .vrca/.vrcw (or a locally built 2022.3.22f1 cube bundle) is
//            needed to confirm the full path, including LZ4/LZMA blocks, type trees and class
//            layouts, and to add example bytes here.
//          - [uncertain] NodeFlags 0x4: whether every Unity build sets it. Without it, the
//            SerializedFileHeader sanity check identifies SerializedFile nodes.
//          - [uncertain] unity-assetbundle.md §3.4 says that through v15 typeID "equals classID";
//            AssetStudio resolves the type by matching type_id (negative for script types) rather
//            than the u16 class_id field.
//          - SerializedFile v23+: unity-assetbundle.md §3.3 says these use a different
//            TypeTreeNodeInfoHandler; not documented here. Not reached by VRChat (v22).
//          - UnityFS archive v9: use of the per-block u64 offset is unconfirmed; the layout here
//            assumes blocks are contiguous from the data start.
//          - [uncertain] unity-assetbundle.md §4.1 says char is 2 bytes (AssetStudio); this header
//            reads 1 byte when the node's byte_size is 1.
//          - [uncertain] Under the old flag rule only 0x200 is known to mean encryption; whether
//            0x400/0x1000 also apply is unconfirmed.
//          - Common-string table: entries after Hash128 (offset 1161) are not listed. Pin the
//            2022.3 list.
//          - Whether SubMesh.baseVertex must be added to indices.
//          - Pre-2018 vertex channel layouts (< 14 channels) and pre-2019 VertexFormat numbering.
//          - [uncertain] Shader name path m_ParsedForm.m_Name unconfirmed on a real bundle.
//          - Hard-coded (no type tree) class layouts are not documented. Whether VRChat bundles
//            always carry type trees is unconfirmed.
//          - [uncertain] BuiltinMeshPathID values come from a single source.
//          - [uncertain] ASTC_HDR_* (66-71): the notes give only the value range, not each name.
//          - TerrainCollider (154) and Rigidbody (54) layouts are not documented.
//          - Sources for Collider, its four subclasses, CapsuleDirection and BuiltinMeshPathID:
//            none was ever cited, and docs/protocol/unity-assetbundle.md has no collider section.
//          - The asset-class structs list selected fields only (e.g. the renderer and AssetBundle
//            tail fields are missing, notes §9).
// History: 2026-12-24 added Cubemap, Texture2DArray/3D, Light, Animator/AnimatorController, AnimationClip
//                     + StreamedFrame/StreamedKey, GenericBinding/BindingCustomType, AvatarMask,
//                     StreamedResource and the 6000.0 layout-change notes
//          2026-12-24 decoded Mesh.m_VariableBoneCountWeights (struct VariableBoneWeights,
//                     PackedBoneWeight); named Texture2D.m_ColorSpace and the ChannelInfo.dimension
//                     mask; noted that protected (0x4C0) bundles use a server-provisioned key not in
//                     the file. Broader client-only classes (Animator/Cubemap/AnimationClip internals)
//                     remain in docs/protocol/unity-assetbundle.md.
//          2026-12-21 moved the overview and open questions of unity-assetbundle.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 added Avatar (class 90) model, HumanBodyBones, HumanMuscle, VrcSpawnOrder,
//                     VrcSpawnOrientation, VrcRespawnHeightBehaviour, VrcPipelineManagerContentType,
//                     VrcSceneDescriptor, PipelineManager and the VRCAvatarDescriptor field list
//          2026-12-21 converted from unity-assetbundle.md to a plain C++ header; no layout changes
#pragma once
#include <array>
#include <cstddef>            // offsetof
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace unityfs {

// ---------------------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------------------

// Bit mask; BundleHeader.flags. docs/protocol/unity-assetbundle.md §2.2
// Bit 0x200 has two meanings. The "new" rule (0x200 = padding, encryption = 0x1400)
// applies when the header's engine revision is >= Unity 2020.3.34, >= 2021.3.2 (2021.x) or
// >= 2022.1.1 (2022.x), any Unity 2023+ version, or when the revision does not parse;
// Unity 2019 and older use the "old" rule (0x200 = encryption).
enum class ArchiveFlags : std::uint32_t {
    CompressionTypeMask            = 0x3F,   // CompressionType of the blocks-info blob only
    BlocksAndDirectoryInfoCombined = 0x40,   // directory is inside the blocks-info blob
    BlocksInfoAtTheEnd             = 0x80,   // blocks-info blob is the last len_blocks_info bytes of the file instead of following the header
    OldWebPluginCompatibility      = 0x100,
    BlockInfoNeedPaddingAtStart    = 0x200,  // new rule: pad to 16-byte boundary after the blocks-info, before the first data block. Old rule: UnityCN encryption
    UsesAssetBundleEncryption      = 0x1400, // new rule only: UnityCN encryption (0x400 old bit, 0x1000 new bit); any bit set means the archive is encrypted
                                             // [uncertain] under the old rule only 0x200 is known to mean encryption; whether 0x400 / 0x1000 also apply is unconfirmed
                                             // VRChat's protected (0x4C0) bundles are encrypted with a key the client gets from VRChat's servers at runtime (tied to the authenticated session),
                                             // not stored in the file; a reader cannot derive it from the download. Detect and reject these (reader, below); decryption is not possible from the bytes alone.
};

// Low 6 bits of a flags field (flags & 0x3F): ArchiveFlags for the blocks-info blob,
// StorageBlockFlags for a data block. Values 5..63 are undefined.
// docs/protocol/unity-assetbundle.md §2.5
enum class CompressionType : std::uint8_t {
    None  = 0,      // stored; the first uncompressed_size bytes are used
    Lzma  = 1,      // raw LZMA1 with a 5-byte props header and no size field; see LzmaBlock
    Lz4   = 2,      // raw LZ4 block format (not frame); output must be exactly uncompressed_size
    Lz4Hc = 3,      // same block format as Lz4
    Lzham = 4,      // removed by Unity
};

// Bit mask; StorageBlock.flags. docs/protocol/unity-assetbundle.md §2.3
enum class StorageBlockFlags : std::uint16_t {
    CompressionTypeMask = 0x3F,   // CompressionType of this data block
    Streamed            = 0x40,
};

// Bit mask; DirectoryNode.flags; 0 = plain entry. docs/protocol/unity-assetbundle.md §2.3
enum class NodeFlags : std::uint32_t {
    Directory      = 1,      // directory entry
    Deleted        = 2,      // deleted entry
    SerializedFile = 4,      // [uncertain] whether every Unity build sets it is unconfirmed. Node is a SerializedFile;
                             // unflagged nodes may still pass the SerializedFileHeader sanity check
};

// UnitySerializedType.class_id; ObjectInfo.class_id. A subset of Unity's class IDs.
// docs/protocol/unity-assetbundle.md §5
enum class ClassID : std::int32_t {
    GameObject          = 1,      // scene node (GameObject)
    Component           = 2,      // base class
    Transform           = 4,      // hierarchy and local TRS (Transform)
    Material            = 21,     // Material
    MeshRenderer        = 23,     // MeshRenderer
    Renderer            = 25,     // base class
    Texture             = 27,     // base class
    Texture2D           = 28,     // Texture2D
    MeshFilter          = 33,     // MeshFilter
    Mesh                = 43,     // Mesh
    Shader              = 48,     // Shader (name only)
    Rigidbody           = 54,     // TODO layout not documented
    MeshCollider        = 64,     // MeshCollider
    BoxCollider         = 65,     // BoxCollider
    AnimationClip       = 74,     // AnimationClip
    Cubemap             = 89,     // Cubemap
    Avatar              = 90,
    AnimatorController  = 91,     // AnimatorController
    Animator            = 95,     // Animator
    RenderSettings      = 104,
    Light               = 108,
    MonoBehaviour       = 114,    // VRChat SDK components. Also selects script_id in UnitySerializedType (since v16)
    MonoScript          = 115,
    Texture3D           = 117,    // same tail as Texture2DArray
    SphereCollider      = 135,    // SphereCollider
    CapsuleCollider     = 136,    // CapsuleCollider
    SkinnedMeshRenderer = 137,    // SkinnedMeshRenderer
    AssetBundle         = 142,    // manifest object (AssetBundle)
    CharacterController = 143,
    PreloadData         = 150,
    TerrainCollider     = 154,    // TODO layout not documented
    LightmapSettings    = 157,
    Texture2DArray      = 187,    // Texture2DArray
    RectTransform       = 224,    // subclass of Transform; starts with the Transform fields
    AvatarMask          = 319,    // AvatarMask
};

// UnityEngine.HumanBodyBones (the public C# enum). NOT the serialized (native) human-bone order:
// the bindings convert with GetBoneIndexFromMono / ToMono. [uncertain] native order = this body list
// with UpperChest after Chest (index 9), 25 body bones, fingers held in Hand.m_HandBoneIndex (15 each);
// verify by resolving names through Avatar.m_TOS.
// docs/protocol/vrchat-movement-avatars.md §3.3 (UnityCsReference 2022.3 Avatar.bindings.cs)
enum class HumanBodyBones : std::int32_t {
    Hips                    = 0,
    LeftUpperLeg            = 1,
    RightUpperLeg           = 2,
    LeftLowerLeg            = 3,
    RightLowerLeg           = 4,
    LeftFoot                = 5,
    RightFoot               = 6,
    Spine                   = 7,
    Chest                   = 8,
    Neck                    = 9,
    Head                    = 10,
    LeftShoulder            = 11,
    RightShoulder           = 12,
    LeftUpperArm            = 13,
    RightUpperArm           = 14,
    LeftLowerArm            = 15,
    RightLowerArm           = 16,
    LeftHand                = 17,
    RightHand               = 18,
    LeftToes                = 19,
    RightToes               = 20,
    LeftEye                 = 21,
    RightEye                = 22,
    Jaw                     = 23,
    LeftThumbProximal       = 24,
    LeftThumbIntermediate   = 25,
    LeftThumbDistal         = 26,
    LeftIndexProximal       = 27,
    LeftIndexIntermediate   = 28,
    LeftIndexDistal         = 29,
    LeftMiddleProximal      = 30,
    LeftMiddleIntermediate  = 31,
    LeftMiddleDistal        = 32,
    LeftRingProximal        = 33,
    LeftRingIntermediate    = 34,
    LeftRingDistal          = 35,
    LeftLittleProximal      = 36,
    LeftLittleIntermediate  = 37,
    LeftLittleDistal        = 38,
    RightThumbProximal      = 39,
    RightThumbIntermediate  = 40,
    RightThumbDistal        = 41,
    RightIndexProximal      = 42,
    RightIndexIntermediate  = 43,
    RightIndexDistal        = 44,
    RightMiddleProximal     = 45,
    RightMiddleIntermediate = 46,
    RightMiddleDistal       = 47,
    RightRingProximal       = 48,
    RightRingIntermediate   = 49,
    RightRingDistal         = 50,
    RightLittleProximal     = 51,
    RightLittleIntermediate = 52,
    RightLittleDistal       = 53,
    UpperChest              = 54,
    LastBone                = 55,
};

// Muscle index in HumanPose.muscles (float[95]), Unity order (enums BodyDof, HeadDof, LegDof, ArmDof,
// FingerDof, Dof). Values normalised: 0 rest pose, +-1 the configured limits [uncertain]. HumanPose =
// {Vector3 bodyPosition; Quaternion bodyRotation; float[95] muscles}, the same triple as VRChat's
// PoseMuscleData (vrchat-movement.hpp).
// docs/protocol/vrchat-movement-avatars.md §3.3 (UnityCsReference 2022.3 Avatar.bindings.cs, HumanPoseHandler.bindings.cs)
enum class HumanMuscle : std::int32_t {
    SpineFrontBack                    = 0, // Body
    SpineLeftRight                    = 1,
    SpineRollLeftRight                = 2,
    ChestFrontBack                    = 3,
    ChestLeftRight                    = 4,
    ChestRollLeftRight                = 5,
    UpperChestFrontBack               = 6,
    UpperChestLeftRight               = 7,
    UpperChestRollLeftRight           = 8,
    NeckFrontBack                     = 9, // Head
    NeckLeftRight                     = 10,
    NeckRollLeftRight                 = 11,
    HeadFrontBack                     = 12,
    HeadLeftRight                     = 13,
    HeadRollLeftRight                 = 14,
    LeftEyeDownUp                     = 15,
    LeftEyeInOut                      = 16,
    RightEyeDownUp                    = 17,
    RightEyeInOut                     = 18,
    JawDownUp                         = 19,
    JawLeftRight                      = 20,
    LeftUpperLegFrontBack             = 21, // Left leg
    LeftUpperLegInOut                 = 22,
    LeftUpperLegRollInOut             = 23,
    LeftLegCloseOpen                  = 24,
    LeftLegRollInOut                  = 25,
    LeftFootCloseOpen                 = 26,
    LeftFootInOut                     = 27,
    LeftToesUpDown                    = 28,
    RightUpperLegFrontBack            = 29, // Right leg
    RightUpperLegInOut                = 30,
    RightUpperLegRollInOut            = 31,
    RightLegCloseOpen                 = 32,
    RightLegRollInOut                 = 33,
    RightFootCloseOpen                = 34,
    RightFootInOut                    = 35,
    RightToesUpDown                   = 36,
    LeftShoulderDownUp                = 37, // Left arm
    LeftShoulderFrontBack             = 38,
    LeftArmDownUp                     = 39,
    LeftArmFrontBack                  = 40,
    LeftArmRollInOut                  = 41,
    LeftForeArmCloseOpen              = 42,
    LeftForeArmRollInOut              = 43,
    LeftHandDownUp                    = 44,
    LeftHandInOut                     = 45,
    RightShoulderDownUp               = 46, // Right arm
    RightShoulderFrontBack            = 47,
    RightArmDownUp                    = 48,
    RightArmFrontBack                 = 49,
    RightArmRollInOut                 = 50,
    RightForeArmCloseOpen             = 51,
    RightForeArmRollInOut             = 52,
    RightHandDownUp                   = 53,
    RightHandInOut                    = 54,
    LeftThumbProximalDownUp           = 55, // Left fingers
    LeftThumbProximalInOut            = 56,
    LeftThumbIntermediateCloseOpen    = 57,
    LeftThumbDistalCloseOpen          = 58,
    LeftIndexProximalDownUp           = 59,
    LeftIndexProximalInOut            = 60,
    LeftIndexIntermediateCloseOpen    = 61,
    LeftIndexDistalCloseOpen          = 62,
    LeftMiddleProximalDownUp          = 63,
    LeftMiddleProximalInOut           = 64,
    LeftMiddleIntermediateCloseOpen   = 65,
    LeftMiddleDistalCloseOpen         = 66,
    LeftRingProximalDownUp            = 67,
    LeftRingProximalInOut             = 68,
    LeftRingIntermediateCloseOpen     = 69,
    LeftRingDistalCloseOpen           = 70,
    LeftLittleProximalDownUp          = 71,
    LeftLittleProximalInOut           = 72,
    LeftLittleIntermediateCloseOpen   = 73,
    LeftLittleDistalCloseOpen         = 74,
    RightThumbProximalDownUp          = 75, // Right fingers
    RightThumbProximalInOut           = 76,
    RightThumbIntermediateCloseOpen   = 77,
    RightThumbDistalCloseOpen         = 78,
    RightIndexProximalDownUp          = 79,
    RightIndexProximalInOut           = 80,
    RightIndexIntermediateCloseOpen   = 81,
    RightIndexDistalCloseOpen         = 82,
    RightMiddleProximalDownUp         = 83,
    RightMiddleProximalInOut          = 84,
    RightMiddleIntermediateCloseOpen  = 85,
    RightMiddleDistalCloseOpen        = 86,
    RightRingProximalDownUp           = 87,
    RightRingProximalInOut            = 88,
    RightRingIntermediateCloseOpen    = 89,
    RightRingDistalCloseOpen          = 90,
    RightLittleProximalDownUp         = 91,
    RightLittleProximalInOut          = 92,
    RightLittleIntermediateCloseOpen  = 93,
    RightLittleDistalCloseOpen        = 94,
    Count                             = 95, // HumanTrait.MuscleCount = Dof.LastDof
};

// VRC_SceneDescriptor.spawnOrder. Numbering from the SDK2 source; [uncertain] that SDK3 kept the
// values (an SDK3 example scene's spawnOrder 2 agrees with SDK2's default Random).
// docs/protocol/vrchat-movement-avatars.md §4.2
enum class VrcSpawnOrder : std::int32_t {
    First      = 0, // spawns[0]
    Sequential = 1, // spawns[counter], counter = (counter + 1) % len, starts at 0
    Random     = 2, // spawns[uniform int in [0, len)]
    Demo       = 3, // spawns[0]
};

// VRC_SceneDescriptor.spawnOrientation. Same provenance as VrcSpawnOrder.
// docs/protocol/vrchat-movement-avatars.md §4.2, §4.3
enum class VrcSpawnOrientation : std::int32_t {
    Default                   = 0, // take the spawn transform's rotation
    AlignPlayerWithSpawnPoint = 1, // take the spawn transform's rotation
    AlignRoomWithSpawnPoint   = 2, // centre the VR playspace on the spawn
};

// VRC_SceneDescriptor.ObjectBehaviourAtRespawnHeight: what happens to pickups below RespawnHeightY.
// Same provenance as VrcSpawnOrder. docs/protocol/vrchat-movement-avatars.md §4.2
enum class VrcRespawnHeightBehaviour : std::int32_t {
    Respawn = 0,
    Destroy = 1,
};

// PipelineManager.contentType. docs/protocol/vrchat-movement-avatars.md §4.1
enum class VrcPipelineManagerContentType : std::int32_t {
    Avatar = 0,
    World  = 1,
};

// Bit mask; TypeTreeNode.meta_flag. Other bits are not covered here.
// docs/protocol/unity-assetbundle.md §3.6, §4.2
enum class MetaFlag : std::int32_t {
    AlignBytes = 0x4000, // after reading this node's value, pad to 4-byte boundary (relative to SerializedFile start).
                         // On an Array node (or the Array child of a vector / map node) the padding comes after the whole array
};

// Unity's built-in string table: a concatenation of NUL-terminated strings; each value is
// the cumulative byte offset. Used when bit 31 (0x80000000) of TypeTreeNode.type_offset or
// name_offset is set; the value is offset & 0x7FFFFFFF. Entries after Hash128 are not
// listed (TODO pin the 2022.3 list). Enumerator names are the string made into an
// identifier (C++ keywords get a trailing _, PPtr<X> -> PPtr_X, spaces -> _,
// Type* -> TypePtr); the exact string is the comment. All 109 confirmed.
// docs/protocol/unity-assetbundle.md §3.6
enum class CommonString : std::uint32_t {
    AABB                        = 0,      // "AABB"
    AnimationClip               = 5,      // "AnimationClip"
    AnimationCurve              = 19,     // "AnimationCurve"
    AnimationState              = 34,     // "AnimationState"
    Array                       = 49,     // "Array"
    Base                        = 55,     // "Base"
    BitField                    = 60,     // "BitField"
    bitset                      = 69,     // "bitset"
    bool_                       = 76,     // "bool"
    char_                       = 81,     // "char"
    ColorRGBA                   = 86,     // "ColorRGBA"
    Component                   = 96,     // "Component"
    data                        = 106,    // "data"
    deque                       = 111,    // "deque"
    double_                     = 117,    // "double"
    dynamic_array               = 124,    // "dynamic_array"
    FastPropertyName            = 138,    // "FastPropertyName"
    first                       = 155,    // "first"
    float_                      = 161,    // "float"
    Font                        = 167,    // "Font"
    GameObject                  = 172,    // "GameObject"
    Generic_Mono                = 183,    // "Generic Mono"
    GradientNEW                 = 196,    // "GradientNEW"
    GUID                        = 208,    // "GUID"
    GUIStyle                    = 213,    // "GUIStyle"
    int_                        = 222,    // "int"
    list                        = 226,    // "list"
    long_long                   = 231,    // "long long"
    map                         = 241,    // "map"
    Matrix4x4f                  = 245,    // "Matrix4x4f"
    MdFour                      = 256,    // "MdFour"
    MonoBehaviour               = 263,    // "MonoBehaviour"
    MonoScript                  = 277,    // "MonoScript"
    m_ByteSize                  = 288,    // "m_ByteSize"
    m_Curve                     = 299,    // "m_Curve"
    m_EditorClassIdentifier     = 307,    // "m_EditorClassIdentifier"
    m_EditorHideFlags           = 331,    // "m_EditorHideFlags"
    m_Enabled                   = 349,    // "m_Enabled"
    m_ExtensionPtr              = 359,    // "m_ExtensionPtr"
    m_GameObject                = 374,    // "m_GameObject"
    m_Index                     = 387,    // "m_Index"
    m_IsArray                   = 395,    // "m_IsArray"
    m_IsStatic                  = 405,    // "m_IsStatic"
    m_MetaFlag                  = 416,    // "m_MetaFlag"
    m_Name                      = 427,    // "m_Name"
    m_ObjectHideFlags           = 434,    // "m_ObjectHideFlags"
    m_PrefabInternal            = 452,    // "m_PrefabInternal"
    m_PrefabParentObject        = 469,    // "m_PrefabParentObject"
    m_Script                    = 490,    // "m_Script"
    m_StaticEditorFlags         = 499,    // "m_StaticEditorFlags"
    m_Type                      = 519,    // "m_Type"
    m_Version                   = 526,    // "m_Version"
    Object                      = 536,    // "Object"
    pair                        = 543,    // "pair"
    PPtr_Component              = 548,    // "PPtr<Component>"
    PPtr_GameObject             = 564,    // "PPtr<GameObject>"
    PPtr_Material               = 581,    // "PPtr<Material>"
    PPtr_MonoBehaviour          = 596,    // "PPtr<MonoBehaviour>"
    PPtr_MonoScript             = 616,    // "PPtr<MonoScript>"
    PPtr_Object                 = 633,    // "PPtr<Object>"
    PPtr_Prefab                 = 646,    // "PPtr<Prefab>"
    PPtr_Sprite                 = 659,    // "PPtr<Sprite>"
    PPtr_TextAsset              = 672,    // "PPtr<TextAsset>"
    PPtr_Texture                = 688,    // "PPtr<Texture>"
    PPtr_Texture2D              = 702,    // "PPtr<Texture2D>"
    PPtr_Transform              = 718,    // "PPtr<Transform>"
    Prefab                      = 734,    // "Prefab"
    Quaternionf                 = 741,    // "Quaternionf"
    Rectf                       = 753,    // "Rectf"
    RectInt                     = 759,    // "RectInt"
    RectOffset                  = 767,    // "RectOffset"
    second                      = 778,    // "second"
    set                         = 785,    // "set"
    short_                      = 789,    // "short"
    size                        = 795,    // "size"
    SInt16                      = 800,    // "SInt16"
    SInt32                      = 807,    // "SInt32"
    SInt64                      = 814,    // "SInt64"
    SInt8                       = 821,    // "SInt8"
    staticvector                = 827,    // "staticvector"
    string                      = 840,    // "string"
    TextAsset                   = 847,    // "TextAsset"
    TextMesh                    = 857,    // "TextMesh"
    Texture                     = 866,    // "Texture"
    Texture2D                   = 874,    // "Texture2D"
    Transform                   = 884,    // "Transform"
    TypelessData                = 894,    // "TypelessData"
    UInt16                      = 907,    // "UInt16"
    UInt32                      = 914,    // "UInt32"
    UInt64                      = 921,    // "UInt64"
    UInt8                       = 928,    // "UInt8"
    unsigned_int                = 934,    // "unsigned int"
    unsigned_long_long          = 947,    // "unsigned long long"
    unsigned_short              = 966,    // "unsigned short"
    vector                      = 981,    // "vector"
    Vector2f                    = 988,    // "Vector2f"
    Vector3f                    = 997,    // "Vector3f"
    Vector4f                    = 1006,   // "Vector4f"
    m_ScriptingClassIdentifier  = 1015,   // "m_ScriptingClassIdentifier"
    Gradient                    = 1042,   // "Gradient"
    TypePtr                     = 1051,   // "Type*"
    int2_storage                = 1057,   // "int2_storage"
    int3_storage                = 1070,   // "int3_storage"
    BoundsInt                   = 1083,   // "BoundsInt"
    m_CorrespondingSourceObject = 1093,   // "m_CorrespondingSourceObject"
    m_PrefabInstance            = 1121,   // "m_PrefabInstance"
    m_PrefabAsset               = 1138,   // "m_PrefabAsset"
    FileSize                    = 1152,   // "FileSize"
    Hash128                     = 1161,   // "Hash128"
};

// Index into VertexData.m_Channels (Unity 2018+ 14-channel layout). Pre-2018 meshes have
// fewer than 14 channels and are not covered (TODO). docs/protocol/unity-assetbundle.md §6.7.1
enum class VertexChannel : std::uint8_t {
    Vertex       = 0,      // position; padded to 3 components
    Normal       = 1,      // padded to 3 components
    Tangent      = 2,      // w = 1.0 when dimension < 4
    Color        = 3,      // a = 1.0 when dimension < 4
    TexCoord0    = 4,      // UV set 0
    TexCoord1    = 5,      // UV set 1
    TexCoord2    = 6,      // UV set 2
    TexCoord3    = 7,      // UV set 3
    TexCoord4    = 8,      // UV set 4
    TexCoord5    = 9,      // UV set 5
    TexCoord6    = 10,     // UV set 6
    TexCoord7    = 11,     // UV set 7
    BlendWeight  = 12,     // up to 4 weights; if fewer weights than indices, the missing one is max(1 - sum, 0); absent -> weight[0] = 1
    BlendIndices = 13,     // up to 4 bone indices into SkinnedMeshRenderer.m_Bones
};

// ChannelInfo.format, Unity 2019+ numbering. Components use the file order.
// Pre-2019 numbering differs and is not covered (TODO). docs/protocol/unity-assetbundle.md §6.7.2
enum class VertexFormat : std::uint8_t {
    Float   = 0,      // 4 bytes, IEEE f32
    Float16 = 1,      // 2 bytes, IEEE half
    UNorm8  = 2,      // 1 byte, b / 255
    SNorm8  = 3,      // 1 byte, max(b / 127, -1)
    UNorm16 = 4,      // 2 bytes, v / 65535
    SNorm16 = 5,      // 2 bytes, max(v / 32767, -1)
    UInt8   = 6,      // 1 byte, integer value as float
    SInt8   = 7,      // 1 byte, integer value as float
    UInt16  = 8,      // 2 bytes, integer value as float
    SInt16  = 9,      // 2 bytes, integer value as float
    UInt32  = 10,     // 4 bytes, integer value as float
    SInt32  = 11,     // 4 bytes, integer value as float
};

// Mesh.m_IndexFormat. docs/protocol/unity-assetbundle.md §6.7
enum class IndexFormat : std::int32_t {
    UInt16 = 0,      // 2-byte indices
    UInt32 = 1,      // 4-byte indices
};

// SubMesh.topology. docs/protocol/unity-assetbundle.md §6.7
enum class GfxPrimitiveType : std::int32_t {
    Triangles     = 0,      // triangle list
    TriangleStrip = 1,      // converted to a list; degenerate triangles skipped, odd triangles flipped
    Quads         = 2,      // each quad split into (0,1,2) and (0,2,3)
    Lines         = 3,      // no triangles
    LineStrip     = 4,      // no triangles
    Points        = 5,      // no triangles
};

// Bit mask on a 4-bit field: (CompressedMesh.m_UVInfo >> (4 * k)) & 0xF for UV set k in 0..8.
// When m_UVInfo == 0: UV0 is 2 floats per vertex from item 0, and UV1 is 2 floats per vertex
// from item 2 * vertex_count if m_UV.m_NumItems >= 4 * vertex_count.
// docs/protocol/unity-assetbundle.md §6.7.3
enum class UVInfoNibble : std::uint8_t {
    DimensionMask = 3,      // dimension = 1 + (nibble & 3)
    ChannelExists = 4,      // UV set k is present in m_UV, packed after the previous present sets
};

// Texture2D.m_TextureFormat. A subset of Unity's values; not listed: RGB9e5Float (22),
// PVRTC (30..33) and ATC (35, 36). ASTC HDR names (66..71) come from
// docs/protocol/unity-assetbundle.md §6.8.
enum class TextureFormat : std::int32_t {
    Alpha8             = 1,      // 1 B/px -> (255,255,255,a)
    ARGB4444           = 2,      // 2 B/px LE, nibbles A=12 R=8 G=4 B=0
    RGB24              = 3,      // 3 B/px
    RGBA32             = 4,      // 4 B/px
    ARGB32             = 5,      // 4 B/px, A first
    RGB565             = 7,      // 2 B/px LE, R=15..11 G=10..5 B=4..0
    R16                = 9,      // 2 B/px LE, top byte -> R
    DXT1               = 10,     // BC1, 8-byte 4x4 blocks
    DXT3               = 11,     // BC2, 16-byte blocks
    DXT5               = 12,     // BC3, 16-byte blocks
    RGBA4444           = 13,     // 2 B/px LE, nibbles R=12 G=8 B=4 A=0
    BGRA32             = 14,     // 4 B/px
    RHalf              = 15,     // 2 B/px half
    RGHalf             = 16,     // 4 B/px
    RGBAHalf           = 17,     // 8 B/px
    RFloat             = 18,     // 4 B/px f32
    RGFloat            = 19,     // 8 B/px
    RGBAFloat          = 20,     // 16 B/px
    BC6H               = 24,     // 16-byte blocks
    BC7                = 25,     // 16-byte blocks
    BC4                = 26,     // 8-byte blocks
    BC5                = 27,     // 16-byte blocks
    DXT1Crunched       = 28,     // Crunch; Unity's crunch fork if engine >= Unity 2017.3 or unknown, else original crunch
    DXT5Crunched       = 29,     // Crunch; same selection as 28
    ETC_RGB4           = 34,     // ETC1, 8-byte blocks
    EAC_R              = 41,     // 8-byte blocks
    EAC_R_SIGNED       = 42,     // 8-byte blocks
    EAC_RG             = 43,     // 16-byte blocks
    EAC_RG_SIGNED      = 44,     // 16-byte blocks
    ETC2_RGB           = 45,     // 8-byte blocks
    ETC2_RGBA1         = 46,     // 8-byte blocks
    ETC2_RGBA8         = 47,     // 16-byte blocks
    ASTC_RGB_4x4       = 48,     // 16-byte 4x4 blocks
    ASTC_RGB_5x5       = 49,     // 16-byte 5x5 blocks
    ASTC_RGB_6x6       = 50,     // 16-byte 6x6 blocks
    ASTC_RGB_8x8       = 51,     // 16-byte 8x8 blocks
    ASTC_RGB_10x10     = 52,     // 16-byte 10x10 blocks
    ASTC_RGB_12x12     = 53,     // 16-byte 12x12 blocks
    ASTC_RGBA_4x4      = 54,     // 16-byte 4x4 blocks
    ASTC_RGBA_5x5      = 55,     // 16-byte 5x5 blocks
    ASTC_RGBA_6x6      = 56,     // 16-byte 6x6 blocks
    ASTC_RGBA_8x8      = 57,     // 16-byte 8x8 blocks
    ASTC_RGBA_10x10    = 58,     // 16-byte 10x10 blocks
    ASTC_RGBA_12x12    = 59,     // 16-byte 12x12 blocks
    RG16               = 62,     // 2 B/px
    R8                 = 63,     // 1 B/px
    ETC_RGB4Crunched   = 64,     // always Unity's crunch fork
    ETC2_RGBA8Crunched = 65,     // always Unity's crunch fork
    ASTC_HDR_4x4       = 66,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 4x4 blocks
    ASTC_HDR_5x5       = 67,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 5x5 blocks
    ASTC_HDR_6x6       = 68,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 6x6 blocks
    ASTC_HDR_8x8       = 69,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 8x8 blocks
    ASTC_HDR_10x10     = 70,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 10x10 blocks
    ASTC_HDR_12x12     = 71,     // [uncertain] notes §6.8 give only the range 66 … 71, not each name; 16-byte 12x12 blocks
    RG32               = 72,     // 4 B/px, high byte of each u16 LE
    RGB48              = 73,     // 6 B/px, high byte of each u16 LE
    RGBA64             = 74,     // 8 B/px, high byte of each u16 LE
};

// CapsuleCollider.m_Direction, default 1. TODO source: not cited by the page, and
// docs/protocol/unity-assetbundle.md has no collider section.
enum class CapsuleDirection : std::int32_t {
    X = 0,      // capsule axis along local X
    Y = 1,      // capsule axis along local Y (default when absent)
    Z = 2,      // capsule axis along local Z
};

// m_PathID of a PPtr<Mesh> into the external file "unity default resources".
// [uncertain] all values: single source, not named by the page; no test vector.
enum class BuiltinMeshPathID : std::int64_t {
    Cube     = 10202,  // [uncertain] built-in cube mesh
    Cylinder = 10206,  // [uncertain] built-in cylinder mesh
    Sphere   = 10207,  // [uncertain] built-in sphere mesh
    Capsule  = 10208,  // [uncertain] built-in capsule mesh
    Plane    = 10209,  // [uncertain] built-in plane mesh
    Quad     = 10210,  // [uncertain] built-in quad mesh
};

// GenericBinding.customType. Names from AssetRipper BindingCustomType.cs. A subset.
// docs/protocol/unity-assetbundle.md §6
enum class BindingCustomType : std::uint8_t {
    None             = 0,   // attribute is a Transform property (typeID 4) or the CRC-32 of a property path
                            // [uncertain] the path hash of the same binding is a CRC-32
    Transform        = 4,   // euler rotation curve (typeID 4, attribute 4)
    AnimatorMuscle   = 8,   // humanoid muscle / root curve (typeID 95)
    BlendShape       = 20,  // SkinnedMeshRenderer blend shape (typeID 137)
    Renderer         = 21,  // material slot; a PPtr curve
    RendererMaterial = 22,  // material property
    SpriteRenderer   = 23,
    MonoBehaviour    = 24,
    Light            = 25,
    RendererShadows  = 26,
    ParticleSystem   = 27,
    RectTransform    = 28,
};

// ---------------------------------------------------------------------------------------
// Fixed-size structs (all in file order: SerializedFile object data)
// ---------------------------------------------------------------------------------------

#pragma pack(push, 1)

// Unity's PPtr<T>, since v14. docs/protocol/unity-assetbundle.md §1
struct UnityPPtr {                       // 0x0C bytes
    std::int32_t m_FileID;               // 0x00 0 = this file; n = externals[n-1], resolved by basename
    std::int64_t m_PathID;               // 0x04 0 = null reference
};
static_assert(sizeof(UnityPPtr) == 0x0C);
static_assert(offsetof(UnityPPtr, m_PathID) == 0x04);

// Unity's PPtr<T>, through v13 (m_PathID is i32 before v14). docs/protocol/unity-assetbundle.md §1
struct UnityPPtrV1 {                     // 0x08 bytes
    std::int32_t m_FileID;               // 0x00 as UnityPPtr
    std::int32_t m_PathID;               // 0x04 as UnityPPtr
};
static_assert(sizeof(UnityPPtrV1) == 0x08);
static_assert(offsetof(UnityPPtrV1, m_PathID) == 0x04);

// Unity's AABB. docs/protocol/unity-assetbundle.md §6.7
struct UnityAABB {                       // 0x18 bytes
    float m_Center[3];                   // 0x00 x, y, z; default 0 if absent
    float m_Extent[3];                   // 0x0C half-size; default 0 if absent
};
static_assert(sizeof(UnityAABB) == 0x18);
static_assert(offsetof(UnityAABB, m_Extent) == 0x0C);

// Mesh.m_SubMeshes element. Fields read by name; offsets from
// docs/protocol/unity-assetbundle.md §6.7.
struct SubMesh {                         // 0x30 bytes
    std::uint32_t firstByte;             // 0x00 required. Byte offset into the index buffer
    std::uint32_t indexCount;            // 0x04 required
    std::int32_t  topology;              // 0x08 GfxPrimitiveType; default 0
    std::uint32_t baseVertex;            // 0x0C TODO whether it is added to indices
    std::uint32_t firstVertex;           // 0x10
    std::uint32_t vertexCount;           // 0x14
    UnityAABB     localAABB;             // 0x18
};
static_assert(sizeof(SubMesh) == 0x30);
static_assert(offsetof(SubMesh, indexCount)  == 0x04);
static_assert(offsetof(SubMesh, topology)    == 0x08);
static_assert(offsetof(SubMesh, baseVertex)  == 0x0C);
static_assert(offsetof(SubMesh, firstVertex) == 0x10);
static_assert(offsetof(SubMesh, vertexCount) == 0x14);
static_assert(offsetof(SubMesh, localAABB)   == 0x18);

// VertexData.m_Channels element; bytes only (no byte order). docs/protocol/unity-assetbundle.md §6.7.1
struct ChannelInfo {                     // 0x04 bytes
    std::uint8_t stream;                 // 0x00 stream index
    std::uint8_t offset;                 // 0x01 byte offset within one vertex of that stream
    VertexFormat format;                 // 0x02
    std::uint8_t dimension;              // 0x03 bits 3-0 component count (the engine masks with 0x0F [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0x91B90]); 0 = channel absent.
                                         // High nibble seen as 3 on Float16 channels stored with 4 components (byte 0x34) [uncertain]
};
static_assert(sizeof(ChannelInfo) == 0x04);
static_assert(offsetof(ChannelInfo, offset)    == 0x01);
static_assert(offsetof(ChannelInfo, format)    == 0x02);
static_assert(offsetof(ChannelInfo, dimension) == 0x03);

// BlendShapeData.vertices element. docs/protocol/unity-assetbundle.md §6.7
struct BlendShapeVertex {                // 0x28 bytes
    float         vertex[3];             // 0x00 position delta
    float         normal[3];             // 0x0C normal delta
    float         tangent[3];            // 0x18 tangent delta
    std::uint32_t index;                 // 0x24 target vertex
};
static_assert(sizeof(BlendShapeVertex) == 0x28);
static_assert(offsetof(BlendShapeVertex, normal)  == 0x0C);
static_assert(offsetof(BlendShapeVertex, tangent) == 0x18);
static_assert(offsetof(BlendShapeVertex, index)   == 0x24);

// BlendShapeData.shapes element (a frame), including its trailing alignment.
// docs/protocol/unity-assetbundle.md §6.7
struct MeshBlendShape {                  // 0x0C bytes
    std::uint32_t firstVertex;           // 0x00 first entry in BlendShapeData.vertices
    std::uint32_t vertexCount;           // 0x04
    std::uint8_t  hasNormals;            // 0x08 bool, non-zero = true
    std::uint8_t  hasTangents;           // 0x09 bool, non-zero = true
    std::uint8_t  pad_0A[2];             // 0x0A alignment to 4
};
static_assert(sizeof(MeshBlendShape) == 0x0C);
static_assert(offsetof(MeshBlendShape, vertexCount) == 0x04);
static_assert(offsetof(MeshBlendShape, hasNormals)  == 0x08);
static_assert(offsetof(MeshBlendShape, hasTangents) == 0x09);
static_assert(offsetof(MeshBlendShape, pad_0A)      == 0x0A);

// Renderer.m_StaticBatchInfo. docs/protocol/unity-assetbundle.md §6.5
struct StaticBatchInfo {                 // 0x04 bytes
    std::uint16_t firstSubMesh;          // 0x00 default 0
    std::uint16_t subMeshCount;          // 0x02 0 = not statically batched
};
static_assert(sizeof(StaticBatchInfo) == 0x04);
static_assert(offsetof(StaticBatchInfo, subMeshCount) == 0x02);

// Texture2D.m_TextureSettings. Fields read by name; offsets from
// docs/protocol/unity-assetbundle.md §6.8.
struct GLTextureSettings {               // 0x18 bytes
    std::int32_t m_FilterMode;           // 0x00 default 1
    std::int32_t m_Aniso;                // 0x04 default 1
    float        m_MipBias;              // 0x08 default 0
    std::int32_t m_WrapU;                // 0x0C default 0
    std::int32_t m_WrapV;                // 0x10 default 0
    std::int32_t m_WrapW;                // 0x14 default 0
};
static_assert(sizeof(GLTextureSettings) == 0x18);
static_assert(offsetof(GLTextureSettings, m_Aniso)   == 0x04);
static_assert(offsetof(GLTextureSettings, m_MipBias) == 0x08);
static_assert(offsetof(GLTextureSettings, m_WrapU)   == 0x0C);
static_assert(offsetof(GLTextureSettings, m_WrapV)   == 0x10);
static_assert(offsetof(GLTextureSettings, m_WrapW)   == 0x14);

// UnityPropertySheet.m_TexEnvs value. docs/protocol/unity-assetbundle.md §6.10
struct UnityTexEnv {                     // 0x1C bytes
    UnityPPtr m_Texture;                 // 0x00
    float     m_Scale[2];                // 0x0C default (1, 1)
    float     m_Offset[2];               // 0x14 default (0, 0)
};
static_assert(sizeof(UnityTexEnv) == 0x1C);
static_assert(offsetof(UnityTexEnv, m_Scale)  == 0x0C);
static_assert(offsetof(UnityTexEnv, m_Offset) == 0x14);

// AssetBundle.m_Container value and AssetBundle.m_MainAsset. docs/protocol/unity-assetbundle.md §6.12
struct AssetInfo {                       // 0x14 bytes
    std::int32_t preloadIndex;           // 0x00 start in AssetBundle.m_PreloadTable
    std::int32_t preloadSize;            // 0x04 entry count
    UnityPPtr    asset;                  // 0x08 required
};
static_assert(sizeof(AssetInfo) == 0x14);
static_assert(offsetof(AssetInfo, preloadSize) == 0x04);
static_assert(offsetof(AssetInfo, asset)       == 0x08);

#pragma pack(pop)

// ---------------------------------------------------------------------------------------
// UnityFS archive (big-endian)
// ---------------------------------------------------------------------------------------

// docs/protocol/unity-assetbundle.md §2.5
// The payload of a block (blocks-info blob or data block) compressed with CompressionType::Lzma.
struct LzmaBlock {                                   // variable size; parse in member order
    std::uint8_t              props;                 // 0x00 lc + 9 * (lp + 5 * pb); must be < 225
    std::uint32_t             dict_size;             // 0x01 LE (unlike the BE container)
    std::vector<std::uint8_t> stream;                // 0x05 until end of block; raw LZMA1 stream. No 8-byte size field:
                                                     // the output length is the block's uncompressed size and must match exactly
};

// docs/protocol/unity-assetbundle.md §2.3
// BlocksInfo.blocks element: 0x0A bytes through archive v8, 0x12 bytes since archive v9.
struct StorageBlock {                                // variable size; parse in member order
    std::uint32_t                uncompressed_size;  // 0x00 BE; contribution to the concatenated stream
    std::uint32_t                compressed_size;    // 0x04 BE; bytes in the file; block must end within the file
    std::uint16_t                flags;              // 0x08 BE; StorageBlockFlags
    std::optional<std::uint64_t> offset;             // 0x0A BE; since archive v9. [uncertain] use unconfirmed (TODO); this header assumes
                                                     // blocks are contiguous from the data start
};

// docs/protocol/unity-assetbundle.md §2.3
// BlocksInfo.nodes element: 0x14 bytes + path.
struct DirectoryNode {                               // variable size; parse in member order
    std::int64_t  offset;                            // 0x00 BE; into the concatenated uncompressed block stream; negative is invalid
    std::int64_t  size;                              // 0x08 BE; negative is invalid
    std::uint32_t flags;                             // 0x10 BE; NodeFlags
    std::string   path;                              // 0x14 cstring; e.g. "CAB-<hash>", "CAB-<hash>.resS"
};

// docs/protocol/unity-assetbundle.md §2.3
// The decompressed blocks-info blob (BundleHeader.blocks_info); offsets from its start.
struct BlocksInfo {                                  // variable size; parse in member order
    std::uint8_t               uncompressed_data_hash[16]; // 0x00
    std::vector<StorageBlock>  blocks;               // 0x10 BE i32 count, then count x StorageBlock
    std::vector<DirectoryNode> nodes;                // BE i32 count, then count x DirectoryNode; each node must lie inside
                                                     // the uncompressed stream
};

// docs/protocol/unity-assetbundle.md §2.1, §2.4
// The bundle file from offset 0: header, blocks-info, data blocks. The header is 0x32 bytes
// for "UnityFS", "5.x.x", "2022.3.22f1" (through flags).
struct BundleHeader {                                // variable size; parse in member order
    std::string   signature;                         // 0x00 cstring; "UnityFS". "UnityWeb" / "UnityRaw" since archive v6 use the
                                                     // same layout and add pad
    std::uint32_t version;                           // BE; archive format version: 6, 7, 8 (Unity 2022.3), 9. Below 6 is the
                                                     // legacy layout (out of scope)
    std::string   unity_version;                     // cstring; player version, usually "5.x.x"
    std::string   unity_revision;                    // cstring; engine revision, e.g. "2022.3.22f1"; selects the ArchiveFlags rule
                                                     // and the Unity 2019.4.15 alignment quirk (see pad)
    std::int64_t  size;                              // BE; declared bundle size
    std::uint32_t len_blocks_info;                   // BE; compressed_blocks_info_size: bytes of blocks_info in the file
    std::uint32_t uncompressed_blocks_info_size;     // BE; decompressed size of blocks_info
    std::uint32_t flags;                             // BE; ArchiveFlags
    std::optional<std::uint8_t> pad;                 // only if signature != "UnityFS". After pad (or after flags when absent):
                                                     // pad to 16-byte boundary (relative to file start) if archive v7+, or if the
                                                     // engine revision is Unity 2019.x and >= 2019.4.15 (UnityPy quirk for archive v6 files)
    std::vector<std::uint8_t> blocks_info;           // len_blocks_info bytes; here, unless flags & BlocksInfoAtTheEnd (0x80): then
                                                     // the file's last len_blocks_info bytes. Compressed with flags & 0x3F
                                                     // (CompressionType); decompresses to uncompressed_blocks_info_size bytes of
                                                     // BlocksInfo (above). Then pad to 16-byte boundary (relative to file start) if
                                                     // the new flag rule applies and flags & BlockInfoNeedPaddingAtStart (0x200)
    std::vector<std::vector<std::uint8_t>> data_blocks; // count = blocks_info.blocks.size(); StorageBlock payloads back to back, in
                                                     // table order, each compressed_size bytes compressed with its
                                                     // StorageBlock.flags & 0x3F (CompressionType). Decompressed and concatenated
                                                     // they form one stream, sliced by DirectoryNode into SerializedFiles
                                                     // (SerializedFileHeader, below) and raw resources (StreamingInfo)
};

// ---------------------------------------------------------------------------------------
// SerializedFile (the "CAB-*" node). Header BE; everything after it in file order.
// "version" in conditions below = SerializedFileHeader.version.
// ---------------------------------------------------------------------------------------

// docs/protocol/unity-assetbundle.md §3.1
// Offsets from the start of the SerializedFile node. 0x10 bytes through v8, 0x14 bytes
// v9-v21, 0x30 bytes since v22.
// Sanity check to tell a SerializedFile from a raw resource: length >= 16; version (BE at
// 0x08) in 1..=40; since v22, metadata_size = u32 at 0x14 and file_size = u64 at 0x18
// (needs >= 0x20 bytes), otherwise the u32s at 0x00 and 0x04; then metadata_size >= 13,
// file_size >= 29, and file_size equals the node length.
struct SerializedFileHeader {                        // variable size; parse in member order
    std::uint32_t metadata_size;                     // 0x00 BE; since v22: 0, superseded by metadata_size_v22
    std::uint32_t file_size;                         // 0x04 BE; since v22: 0, superseded by file_size_v22
    std::uint32_t version;                           // 0x08 BE; format generation; 22 for Unity 2022.3
    std::uint32_t data_offset;                       // 0x0C BE; since v22: 0, superseded by data_offset_v22. Must be <= file length
    std::optional<std::uint8_t> endian;              // 0x10 since v9. 0 = little-endian, non-zero = big-endian; applies to metadata
                                                     // and object data. Through v8 this byte is instead at file_size - metadata_size,
                                                     // and the metadata follows it there
    std::optional<std::array<std::uint8_t, 3>> reserved; // 0x11 since v9
    std::optional<std::uint32_t> metadata_size_v22;  // 0x14 BE; since v22 (field name metadata_size)
    std::optional<std::uint64_t> file_size_v22;      // 0x18 BE; since v22 (field name file_size)
    std::optional<std::uint64_t> data_offset_v22;    // 0x20 BE; since v22 (field name data_offset); absolute offset of object
                                                     // data within this file
    std::optional<std::uint64_t> unknown;            // 0x28 BE; since v22. TODO meaning unknown
};

// docs/protocol/unity-assetbundle.md §3.6
// One node of a TypeTreeBlob: 0x18 bytes through v18, 0x20 bytes since v19.
// TypeTree object encoding (docs/protocol/unity-assetbundle.md §4): an object's bytes
// (at data_offset + ObjectInfo.byte_start, ObjectInfo.byte_size long) are read by walking
// its type's TypeTree from the root. Leaf nodes are primitives chosen by type name (table
// below); a node whose first child is named "Array" is a vector (TypeTreeArray); a "map"
// node is a TypeTreeMap; any other node with children is a class whose fields are read in
// order; an unknown leaf with byte_size > 0 is read as byte_size raw bytes. After any node
// with meta_flag & MetaFlag::AlignBytes the stream is padded to a 4-byte boundary
// (relative to SerializedFile start).
//   type name                                  read
//   SInt8 / UInt8                              i8 / u8
//   char                                       u8 if the node's byte_size is 1, else u16
//                                              [uncertain] notes §4.1 say char is 2 bytes (AssetStudio)
//   short, SInt16                              i16
//   UInt16, unsigned short                     u16
//   int, SInt32                                i32
//   UInt32, unsigned int, Type*                u32
//   long long, SInt64                          i64
//   UInt64, unsigned long long, FileSize       u64
//   float / double                             f32 / f64
//   bool                                       u8, non-zero = true
//   string                                     AlignedString (children skipped)
//   TypelessData                               i32 size, then size bytes (children skipped)
struct TypeTreeNode {                                // variable size; parse in member order
    std::uint16_t version;                           // 0x00 node version
    std::uint8_t  level;                             // 0x02 depth; 0 = root
    std::uint8_t  type_flags;                        // 0x03 [uncertain] bit 0 believed IsArray; no reader uses it: arrays are
                                                     // detected by the type name "Array"
    std::uint32_t type_offset;                       // 0x04 type name. Bit 31 set: CommonString offset (value & 0x7FFFFFFF);
                                                     // clear: offset into TypeTreeBlob.string_buffer
    std::uint32_t name_offset;                       // 0x08 field name; same encoding as type_offset
    std::int32_t  byte_size;                         // 0x0C fixed size, -1 if variable
    std::int32_t  index;                             // 0x10 node index
    std::int32_t  meta_flag;                         // 0x14 MetaFlag
    std::optional<std::uint64_t> ref_type_hash;      // 0x18 since v19
};

// docs/protocol/unity-assetbundle.md §3.6
// Type tree of a UnitySerializedType, for v10 and since v12. 8 + num_nodes * (0x18 or
// 0x20) + len_string_buffer bytes. TODO since v23 nodes use a different
// TypeTreeNodeInfoHandler (notes §3.3); not reached by VRChat (v22).
struct TypeTreeBlob {                                // variable size; parse in member order
    std::int32_t              num_nodes;             // 0x00 node_count
    std::int32_t              len_string_buffer;     // 0x04 string_buffer_size
    std::vector<TypeTreeNode> nodes;                 // 0x08 count = num_nodes; pre-order flattening. Root must be level 0, no
                                                     // other level-0 node, and a level may grow by at most 1 per node
    std::vector<std::uint8_t> string_buffer;         // len_string_buffer bytes; NUL-terminated local strings
};

// docs/protocol/unity-assetbundle.md §3.7
// Type tree for v < 10 and v == 11: recursive, one node per call.
struct LegacyTypeTreeNode {                          // variable size; parse in member order
    std::string                     type_name;       // 0x00 cstring
    std::string                     name;            // cstring
    std::int32_t                    byte_size;
    std::optional<std::int32_t>     variable_count;  // only if version == 2
    std::optional<std::int32_t>     index;           // only if version != 3
    std::int32_t                    type_flags;
    std::int32_t                    version;
    std::optional<std::int32_t>     meta_flag;       // only if version != 3; MetaFlag
    std::vector<LegacyTypeTreeNode> children;        // i32 count, then count x LegacyTypeTreeNode
};

// docs/protocol/unity-assetbundle.md §3.3
// Unity's SerializedType (prefixed to keep names unique). Read in
// SerializedFileMetadata.types (ref type = false) and .ref_types (ref type = true).
struct UnitySerializedType {                         // variable size; parse in member order
    ClassID                     class_id;            // 0x00 i32; negative for script types through v15
    std::optional<std::uint8_t> is_stripped;         // 0x04 since v16
    std::optional<std::int16_t> script_type_index;   // since v17; -1 = none
    std::optional<std::array<std::uint8_t, 16>> script_id; // 16 bytes; since v13, only if (ref type && script_type_index >= 0)
                                                     // || (version < 16 && class_id < 0) || (version >= 16 && class_id == MonoBehaviour)
    std::optional<std::array<std::uint8_t, 16>> old_type_hash; // 16 bytes; since v13
    std::optional<std::variant<TypeTreeBlob, LegacyTypeTreeNode>> type_tree; // only if enable_type_tree; tag = version:
                                                     // 10 or >= 12 TypeTreeBlob, else LegacyTypeTreeNode. TODO since v23 (see TypeTreeBlob)
    std::optional<std::string>  class_name;          // cstring; only if enable_type_tree && ref type; since v21
    std::optional<std::string>  namespace_;          // cstring; same condition as class_name (field name namespace)
    std::optional<std::string>  assembly_name;       // cstring; same condition as class_name
    std::optional<std::vector<std::int32_t>> type_dependencies; // i32 count, then count x i32; only if enable_type_tree
                                                     // && !ref type; since v21
};

// docs/protocol/unity-assetbundle.md §3.4
// SerializedFileMetadata.objects element. 0x18 bytes after alignment for v22.
struct ObjectInfo {                                  // variable size; parse in member order
    std::int64_t                 path_id;            // 0x00 i64 if version >= 14 or big_id_enabled != 0, else i32
    std::int64_t                 byte_start;         // i64 since v22 (never negative), else u32. Relative to data_offset;
                                                     // data_offset + byte_start + byte_size must be <= file length
    std::uint32_t                byte_size;
    std::int32_t                 type_id;            // since v16: index into SerializedFileMetadata.types, and class_id comes from
                                                     // that type. Through v15: the type is found by matching
                                                     // UnitySerializedType.class_id == type_id (negative for scripts).
                                                     // [uncertain] notes §3.4 say type_id "equals classID" through v15;
                                                     // AssetStudio matches type_id instead of the u16 class_id
    std::optional<std::uint16_t> class_id;           // through v15
    std::optional<std::uint16_t> is_destroyed;       // through v10
    std::optional<std::int16_t>  script_type_index;  // since v11, through v16
    std::optional<std::uint8_t>  stripped;           // since v15, through v16
};

// docs/protocol/unity-assetbundle.md §3.2
// SerializedFileMetadata.script_types element. 8 bytes through v13, 12+ bytes since v14.
struct ScriptType {                                  // variable size; parse in member order
    std::int32_t local_serialized_file_index;        // 0x00 0 = this file, n = externals[n-1]; then pad to 4-byte boundary
                                                     // (relative to SerializedFile start) since v14
    std::int64_t local_identifier_in_file;           // i32 through v13, i64 since v14
};

// docs/protocol/unity-assetbundle.md §3.5
// SerializedFileMetadata.externals element (externals).
struct FileIdentifier {                              // variable size; parse in member order
    std::optional<std::string>  temp_empty;          // 0x00 cstring; since v6; usually ""
    std::optional<std::array<std::uint8_t, 16>> guid; // 16 bytes; since v5
    std::optional<std::int32_t> kind;                // since v5; docs/protocol lists 0 NonAsset, 1 DeprecatedCached,
                                                     // 2 SerializedAsset, 3 MetaAsset
    std::string                 path;                // cstring; e.g. "archive:/CAB-<hash>/CAB-<hash>". Resolved by basename,
                                                     // case-insensitive, against the bundle's SerializedFile nodes
};

// docs/protocol/unity-assetbundle.md §3.2
// Follows SerializedFileHeader (or, through v8, the endian byte; see SerializedFileHeader.endian).
// Object data is not part of it: it lies at data_offset + ObjectInfo.byte_start.
struct SerializedFileMetadata {                      // variable size; parse in member order
    std::optional<std::string>  unity_version;       // cstring; since v7; e.g. "2022.3.22f1"
    std::optional<std::int32_t> target_platform;     // since v8; BuildTarget (19 = StandaloneWindows64)
    std::optional<std::uint8_t> enable_type_tree;    // since v13; non-zero = true; older files assume true
    std::vector<UnitySerializedType> types;          // i32 count, then count x UnitySerializedType (ref type = false)
    std::optional<std::int32_t> big_id_enabled;      // since v7, through v13
    std::vector<ObjectInfo>     objects;             // i32 count, then count x ObjectInfo; before each element, pad to 4-byte
                                                     // boundary (relative to SerializedFile start) if version >= 14 and
                                                     // big_id_enabled == 0
    std::optional<std::vector<ScriptType>> script_types; // since v11; i32 count, then count x ScriptType
    std::vector<FileIdentifier> externals;           // i32 count, then count x FileIdentifier; UnityPPtr.m_FileID n -> externals[n-1]
    std::optional<std::vector<UnitySerializedType>> ref_types; // since v20; i32 count, then count x UnitySerializedType
                                                     // (ref type = true)
    std::optional<std::string>  user_information;    // cstring; since v5
};

// ---------------------------------------------------------------------------------------
// TypeTree composites (object data, file order). See TypeTreeNode for the walk.
// ---------------------------------------------------------------------------------------

// docs/protocol/unity-assetbundle.md §1, §4.1
// TypeTree type "string". 4 + len + padding bytes.
struct AlignedString {                               // variable size; parse in member order
    std::string data;                                // 0x00 i32 byte length, then UTF-8 bytes; then pad to 4-byte boundary
                                                     // (relative to SerializedFile start), always, regardless of meta_flag
};

// docs/protocol/unity-assetbundle.md §4.2
// A vector node: its first child is the "Array" node, whose children are "size" and "data".
template <typename Element>
struct TypeTreeArray {                               // variable size; parse in member order
    std::vector<Element> data;                       // 0x00 i32 count (child "size" of the Array node), then count x the child
                                                     // "data" subtree; then pad to 4-byte boundary (relative to SerializedFile
                                                     // start) if the Array node or its parent vector node has meta_flag & AlignBytes
};

// docs/protocol/unity-assetbundle.md §4.2
// A "map" node: node path map -> Array -> (size, pair).
template <typename Key, typename Value>
struct TypeTreeMap {                                 // variable size; parse in member order
    std::vector<std::pair<Key, Value>> entries;      // 0x00 i32 count, then count x (the "first" subtree, then the "second"
                                                     // subtree of the "pair" node); then pad to 4-byte boundary (relative to
                                                     // SerializedFile start) if the map node or its Array child has
                                                     // meta_flag & AlignBytes
};

// ---------------------------------------------------------------------------------------
// Engine versions and 6000.0 layout changes.
//
// A desktop client cache of 153 bundles (all archive v8, player version "5.x.x", size == file size):
//   Unity 2022.3.22f1      34 bundles  flags 0x243  Standalone  19 type trees  readable
//   Unity 2022.3.22f1-DWR   2 bundles  flags 0x243  Standalone   5 type trees  readable
//   Unity 6000.0.67f1-DWR 117 bundles  flags 0x4C0  unknown      unknown        protected (not readable)
// The 36 readable bundles were small prefab bundles; none held an Avatar object.
//
// Client files (Unity 6000.0.67f1-DWR) are uncompressed SerializedFile v22, platform 19, with
// enable_type_tree = 0, so they need known layouts. The stock 6000.0.67f1 release trees consume every
// object exactly for 80 of the 83 native classes present (MonoBehaviours not counted). The exceptions
// are three classes with one extra DWR bool each: Animator (m_NoDiscreteIntBindings),
// ParticleSystem (m_UsingLegacyAlignToDirection) and PlayerSettings (captureStartupLogsBaked, between
// insecureHttpOption and androidVulkanDenyFilterList [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0x11A3C48]).
// In Animator and PlayerSettings the field and its padding add 4 bytes. ParticleSystem and PlayerSettings
// are not modelled here.
//
// Layout changes from Unity 2022.3.22f1 to 6000.0.67f1 (classes modelled here unless noted):
//   GameObject, Transform, MeshFilter, Mesh, Material, AssetBundle, AnimationClip, AnimatorController,
//     Avatar, AudioClip, LODGroup, Rigidbody, Cloth, Camera                              none
//   Texture2D, Cubemap, Texture2DArray, Texture3D   m_ForcedFallbackFormat and m_DownscaleFallback removed
//   Texture2DArray                                  also adds m_MipsStripped after m_MipCount, and
//                                                   m_IgnoreMipmapLimit, m_MipmapLimitGroupName after m_IsReadable
//   MeshRenderer, SkinnedMeshRenderer, SpriteRenderer  three u8 after m_RayTraceProcedural
//                                                   (m_RayTracingAccelStructBuildFlagsOverride,
//                                                   m_RayTracingAccelStructBuildFlags, m_SmallMeshCulling), then align(4)
//   Light                                           m_Shape removed; m_ForceVisible, m_LightUnit,
//                                                   m_LuxAtDistance, m_EnableSpotReflector added at the end
//   Animator                                        m_AnimatePhysics after m_StabilizeFeet; DWR files add
//                                                   bool m_NoDiscreteIntBindings and align(4) at the end (0 in all 83 objects)
//   AudioSource                                     PPtr<AudioResource> m_Resource after m_audioClip
//   Colliders                                       PPtr<PhysicMaterial> renamed PPtr<PhysicsMaterial>; same bytes
//   Shader                                          m_EditorDataHash and m_Platforms removed from each pass;
//                                                   GUID m_AssetGUID (16 bytes) added at the end
//   CharacterController                             m_IsTrigger removed
// UnitySerializedType.old_type_hash identifies a layout: one hash meant one tree in the sample, and classes
// with the same layout in both engines share the hash (GameObject 86e34eb8ee7642b089fb98c9d81dd9b0,
// Transform 55ef5908c66860587f939791f59650e6, Mesh c18fd529f71dbfc0f9b3cdbfb98ea7cd).
// ---------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------
// Asset classes (object data, file order).
// TypeTree-driven: fields are located by name through the object's TypeTree, not at
// fixed positions, so these structs are models, not byte overlays, and carry no offsets.
// Member names are the TypeTree field names. The order shown is the Unity 2022.3 order
// from docs/protocol/unity-assetbundle.md §6 where known. Only selected fields are
// listed (TODO the rest, e.g. the tail fields of the renderers and AssetBundle, notes §9).
// Arrays are TypeTreeArray, strings AlignedString, bools u8 (non-zero = true); alignment
// follows each node's meta_flag. "Default" is the value used when the field is absent
// from the TypeTree; "required" fields must be present.
// ---------------------------------------------------------------------------------------

// Class 1. docs/protocol/unity-assetbundle.md §6.2
struct GameObject {
    std::vector<UnityPPtr> m_Component;              // required. TypeTreeArray; each entry is the "component" UnityPPtr
                                                     // (Unity 5.5+), or "second" of the legacy pair { first: classID, second }
    std::uint32_t          m_Layer;                  // default 0
    std::string            m_Name;                   // AlignedString
    std::uint16_t          m_Tag;                    // default 0
    std::uint8_t           m_IsActive;               // bool; default true
};

// Class 4; RectTransform (224) starts with the same fields. Unity space: left-handed, Y-up.
// docs/protocol/unity-assetbundle.md §6.3
struct Transform {
    UnityPPtr              m_GameObject;             // required
    float                  m_LocalRotation[4];       // required; quaternion x, y, z, w
    float                  m_LocalPosition[3];       // required
    float                  m_LocalScale[3];          // required
    std::vector<UnityPPtr> m_Children;               // TypeTreeArray; empty if absent
    UnityPPtr              m_Father;                 // null for roots; null if absent
};

// Class 33. docs/protocol/unity-assetbundle.md §6.4
struct MeshFilter {
    UnityPPtr m_GameObject;                          // required
    UnityPPtr m_Mesh;                                // required
};

// Shared base of MeshRenderer (23) and SkinnedMeshRenderer (137).
// docs/protocol/unity-assetbundle.md §6.5
struct Renderer {
    UnityPPtr              m_GameObject;             // required
    std::uint8_t           m_Enabled;                // bool; default true
    std::vector<UnityPPtr> m_Materials;              // TypeTreeArray; material i applies to submesh i
    StaticBatchInfo        m_StaticBatchInfo;
    UnityPPtr              m_StaticBatchRoot;
    std::int16_t           m_SortingOrder;           // default 0
};

// Class 23. docs/protocol/unity-assetbundle.md §6.5
struct MeshRenderer {
    Renderer  base;                                  // Renderer fields first
    UnityPPtr m_AdditionalVertexStreams;
};

// Class 137. docs/protocol/unity-assetbundle.md §6.6
struct SkinnedMeshRenderer {
    Renderer               base;                     // Renderer fields first
    std::int32_t           m_Quality;                // default 0
    std::uint8_t           m_UpdateWhenOffscreen;    // bool; default false
    UnityPPtr              m_Mesh;                   // required
    std::vector<UnityPPtr> m_Bones;                  // TypeTreeArray; parallel to Mesh.m_BindPose
    std::vector<float>     m_BlendShapeWeights;      // TypeTreeArray; 0..100 per blend-shape channel
    UnityPPtr              m_RootBone;
    UnityAABB              m_AABB;
};

// Mesh.m_Shapes.m_Channels element. docs/protocol/unity-assetbundle.md §6.7
struct MeshBlendShapeChannel {
    std::string   name;                              // AlignedString
    std::uint32_t nameHash;                          // CRC of the name
    std::int32_t  frameIndex;                        // first frame in BlendShapeData.shapes / fullWeights
    std::int32_t  frameCount;
};

// Mesh.m_Shapes. docs/protocol/unity-assetbundle.md §6.7
struct BlendShapeData {
    std::vector<BlendShapeVertex>      vertices;     // TypeTreeArray
    std::vector<MeshBlendShape>        shapes;       // TypeTreeArray; frames
    std::vector<MeshBlendShapeChannel> channels;     // TypeTreeArray
    std::vector<float>                 fullWeights;  // TypeTreeArray; frame weights indexed by frameIndex
};

// Mesh.m_VertexData (Unity 2018+). docs/protocol/unity-assetbundle.md §6.7.1
// Stream layout: streams are not serialized. stream_count = max(channel.stream) + 1;
// stream s has stride_s = sum(sizeof(format) * dimension) over its channels with
// dimension > 0; stream 0 starts at 0 and offset_{s+1} = align16(offset_s + vertex_count *
// stride_s). Component d of vertex v in a channel is at offset_stream + channel.offset +
// stride * v + sizeof(format) * d. The last byte of every used channel must lie inside the data.
struct VertexData {
    std::uint32_t             m_VertexCount;         // required; 0 = no vertex data
    std::vector<ChannelInfo>  m_Channels;            // required. TypeTreeArray; must be >= 14 entries, indexed by VertexChannel
    std::vector<std::uint8_t> m_DataSize;            // TypeTreeArray of bytes: interleaved vertex streams; empty when streamed via
                                                     // Mesh.m_StreamData
};

// CompressedMesh member. docs/protocol/unity-assetbundle.md §6.7.3
struct PackedFloatVector {
    std::uint32_t             m_NumItems;
    float                     m_Range;
    float                     m_Start;
    std::vector<std::uint8_t> m_Data;                // i32 byte length, then items of m_BitSize bits, LSB-first across bytes; must
                                                     // hold (start + count) * bits bits; then pad to 4-byte boundary (relative to
                                                     // SerializedFile start)
    std::uint8_t              m_BitSize;             // 0..=32. value = item * m_Range / (2^bits - 1) + m_Start; bits = 0 -> every
                                                     // value is m_Start; then pad to 4-byte boundary (relative to SerializedFile start)
};

// CompressedMesh member. docs/protocol/unity-assetbundle.md §6.7.3
struct PackedIntVector {
    std::uint32_t             m_NumItems;
    std::vector<std::uint8_t> m_Data;                // i32 byte length, then LSB-first bit packing as PackedFloatVector.m_Data;
                                                     // then pad to 4-byte boundary (relative to SerializedFile start)
    std::uint8_t              m_BitSize;             // 0..=32; 0 -> all items are 0; then pad to 4-byte boundary (relative to
                                                     // SerializedFile start)
};

// Mesh.m_CompressedMesh, used when Mesh.m_MeshCompression != 0. Field order from
// docs/protocol/unity-assetbundle.md §6.7.3 (Unity 5.0+ layout).
struct CompressedMesh {
    PackedFloatVector m_Vertices;                    // vertex_count = m_NumItems / 3; 3 floats per vertex
    PackedFloatVector m_UV;                          // split by m_UVInfo (UVInfoNibble)
    PackedFloatVector m_Normals;                     // (x, y) pairs; z = sqrt(1 - x^2 - y^2), or normalise (x, y, 0) if negative
    PackedFloatVector m_Tangents;                    // (x, y) pairs, z reconstructed as for normals
    PackedIntVector   m_Weights;                     // weight w / 31; a vertex ends when the running sum reaches 31, or after 3 weights
                                                     // (4th = (31 - sum) / 31, with one extra bone index)
    PackedIntVector   m_NormalSigns;                 // 0 -> negate normal z
    PackedIntVector   m_TangentSigns;                // [2i] 0 -> negate z; [2i+1] > 0 -> w = 1, else -1
    PackedFloatVector m_FloatColors;                 // RGBA, 4 floats per vertex
    PackedIntVector   m_BoneIndices;                 // consumed in step with m_Weights
    PackedIntVector   m_Triangles;                   // index buffer. If m_IndexFormat is UInt32 and m_NumItems / 2 == sum(indexCount),
                                                     // m_Data is read as raw u32 LE (AssetStudioMod #147 special case)
    std::uint32_t     m_UVInfo;                      // one UVInfoNibble per UV set
};

// Mesh.m_StreamData, Texture2D.m_StreamData. docs/protocol/unity-assetbundle.md §6.9
struct StreamingInfo {
    std::uint64_t offset;                            // byte offset within the resource node
    std::uint32_t size;                              // byte count; offset + size must lie in the node
    std::string   path;                              // AlignedString; e.g. "archive:/CAB-x/CAB-x.resS"; empty = not streamed. Matched
                                                     // by basename, case-insensitive, also trying the .resS, .resource and
                                                     // .assets.resS variants
};

// Class 43. docs/protocol/unity-assetbundle.md §6.7
struct Mesh {
    std::string                         m_Name;      // AlignedString
    std::vector<SubMesh>                m_SubMeshes; // TypeTreeArray
    BlendShapeData                      m_Shapes;
    std::vector<std::array<float, 16>>  m_BindPose;  // TypeTreeArray; each a Matrix4x4f object with exactly 16 float fields, kept in
                                                     // serialized order
    std::vector<std::uint32_t>          m_BoneNameHashes; // TypeTreeArray
    std::uint32_t                       m_RootBoneNameHash;
    std::vector<std::uint32_t>          m_VariableBoneCountWeights_m_Data; // field m_VariableBoneCountWeights.m_Data;
                                                     // TypeTreeArray of LE u32 words. When non-empty it overrides the
                                                     // BlendWeight/BlendIndices channels; decode as struct VariableBoneWeights (below)
    std::uint8_t                        m_MeshCompression; // non-zero -> geometry is in m_CompressedMesh. m_CompressedMesh can also
                                                     // carry the positions when m_VertexData has none (m_CompressedMesh.m_Vertices.m_NumItems > 0)
    IndexFormat                         m_IndexFormat; // i32
    std::vector<std::uint8_t>           m_IndexBuffer; // TypeTreeArray of bytes: raw indices in file order; submesh i uses
                                                     // [firstByte / indexSize, + indexCount)
    VertexData                          m_VertexData;
    CompressedMesh                      m_CompressedMesh;
    UnityAABB                           m_LocalAABB;
    StreamingInfo                       m_StreamData; // used when m_VertexData.m_DataSize is empty: vertex bytes come from the
                                                     // resource node
};

// One influence inside Mesh.m_VariableBoneCountWeights_m_Data. Little-endian u32 word.
// The managed form is BoneWeight1 { float weight; int boneIndex }. docs/protocol/unity-assetbundle.md §6.7.2
struct PackedBoneWeight {                            // 0x04 bytes
    std::uint16_t boneIndex;                         // 0x00 low half of the word
    std::uint16_t weight;                            // 0x02 high half; weight = value / 65535.0
};
static_assert(sizeof(PackedBoneWeight) == 0x04);
static_assert(offsetof(PackedBoneWeight, weight) == 0x02);

// Decoded layout of Mesh.m_VariableBoneCountWeights_m_Data (the raw LE u32 words) when it is not empty;
// it then overrides the BlendWeight/BlendIndices channels. Read by the engine's own reader
// [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0x49CA40, called @0x1176840]. Never seen non-empty in a file;
// that 2022.3.22f1 uses the same words is [uncertain] (identical type tree).
// firstWord[0] = vertexCount + 1; vertex v owns the influences for words firstWord[v]..firstWord[v+1]-1,
// counted from the start of m_Data. docs/protocol/unity-assetbundle.md §6.7.2
struct VariableBoneWeights {                         // variable size; a view over m_VariableBoneCountWeights_m_Data
    std::vector<std::uint32_t>    firstWord;         // vertexCount + 1 words: start index of each vertex's influences, plus an end sentinel
    std::vector<PackedBoneWeight> weights;           // firstWord[vertexCount] - firstWord[0] influences, in vertex order
};

// Class 28 (Unity 2022.2+ layout). Rows are stored bottom-up (Unity order).
// Unity 6000.0.67f1 drops the leading m_ForcedFallbackFormat / m_DownscaleFallback fields
// (neither is listed here); see the engine-version notes above the asset classes.
// docs/protocol/unity-assetbundle.md §6.8
struct Texture2D {
    std::string       m_Name;                        // AlignedString
    std::int32_t      m_Width;                       // required; 0..=65536
    std::int32_t      m_Height;                      // required; same bounds
    std::uint32_t     m_CompleteImageSize;           // all mips
    TextureFormat     m_TextureFormat;               // required; i32
    std::int32_t      m_MipCount;                    // default 1
    std::uint8_t      m_IsReadable;                  // bool; default false
    std::int32_t      m_ImageCount;                  // default 1
    std::int32_t      m_TextureDimension;            // default 2
    GLTextureSettings m_TextureSettings;
    std::int32_t      m_LightmapFormat;              // default 0
    std::int32_t      m_ColorSpace;                  // UnityEngine.TextureColorSpace: 0 linear, 1 sRGB; default 1
    std::vector<std::uint8_t> image_data;            // TypeTree field name "image data" (contains a space). i32 byte length, then
                                                     // inline pixels, LE regardless of the file order; empty when streamed
    StreamingInfo     m_StreamData;                  // pixel source when "image data" is empty
};

// Class 89. Six images, each with its full mip chain: face f starts at f * m_CompleteImageSize
// (checked by comparing mips on one uncompressed cubemap). Face order +X, -X, +Y, -Y, +Z, -Z = the
// values 0..5 of UnityEngine.CubemapFace, passed to the engine's native pixel setter unchanged
// [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0x9A460]. [uncertain] that serialized image i is face i
// (inferred from that, not checked against pixels). docs/protocol/unity-assetbundle.md §6.8
struct Cubemap {
    Texture2D              base;                     // Texture2D fields first; m_ImageCount = 6
    std::vector<UnityPPtr> m_SourceTextures;         // TypeTreeArray
};

// Class 187 [dump]. Texture3D (class 117) has the same fields in the same order.
// m_Format: the engine bounds it to 0..151 and maps it to a TextureFormat through a table
// [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0x9AAB0]; it is a GraphicsFormat number, not a TextureFormat.
// m_DataSize is all slices; UnityPy splits one slice (with its mips) as m_DataSize / m_Depth.
// Unity 6000.0.67f1 drops m_ForcedFallbackFormat / m_DownscaleFallback and adds m_MipsStripped after
// m_MipCount and m_IgnoreMipmapLimit / m_MipmapLimitGroupName after m_IsReadable (not listed here);
// see the engine-version notes above the asset classes. docs/protocol/unity-assetbundle.md §6.8
struct Texture2DArray {
    std::string       m_Name;                        // AlignedString
    std::int32_t      m_ForcedFallbackFormat;        // absent in 6000.0.67f1
    std::uint8_t      m_DownscaleFallback;           // bool; absent in 6000.0.67f1
    std::uint8_t      m_IsAlphaChannelOptional;      // bool
    std::int32_t      m_ColorSpace;
    std::int32_t      m_Format;                      // UnityEngine.Experimental.Rendering.GraphicsFormat number, not TextureFormat
    std::int32_t      m_Width;
    std::int32_t      m_Height;
    std::int32_t      m_Depth;                       // number of slices
    std::int32_t      m_MipCount;
    std::uint32_t     m_DataSize;                    // all slices; one slice with its mips = m_DataSize / m_Depth
    GLTextureSettings m_TextureSettings;
    std::int32_t      m_UsageMode;                   // TextureUsageMode
    std::uint8_t      m_IsReadable;                  // bool
    std::vector<std::uint8_t> image_data;            // as in Texture2D; i32 byte length, then inline pixels; empty when streamed
    StreamingInfo     m_StreamData;
};

// Material.m_SavedProperties. docs/protocol/unity-assetbundle.md §6.10
// Each member is a TypeTreeMap, or an array of pair { first, second } (see Material).
struct UnityPropertySheet {
    TypeTreeMap<std::string, UnityTexEnv>             m_TexEnvs; // name -> UnityTexEnv
    TypeTreeMap<std::string, std::int32_t>            m_Ints;    // name -> i32 (Unity 2021+)
    TypeTreeMap<std::string, float>                   m_Floats;  // name -> f32
    TypeTreeMap<std::string, std::array<float, 4>>    m_Colors;  // name -> ColorRGBA { r, g, b, a } f32
};

// Class 21 (Unity 2021.2.18+ layout). Property maps accept either a map or an array of
// pair { first, second }; keys are a string (Unity 2017+) or FastPropertyName { name }.
// docs/protocol/unity-assetbundle.md §6.10
struct Material {
    std::string              m_Name;                 // AlignedString
    UnityPPtr                m_Shader;               // required
    std::vector<std::string> m_ValidKeywords;        // TypeTreeArray of AlignedString; enabled keywords. Older files use the legacy
                                                     // whitespace-separated m_ShaderKeywords string instead
    std::vector<std::string> m_InvalidKeywords;      // TypeTreeArray of AlignedString
    std::int32_t             m_CustomRenderQueue;    // default -1 = shader default
    TypeTreeMap<std::string, std::string> stringTagMap; // string -> string
    UnityPropertySheet       m_SavedProperties;
};

// [uncertain] Class 48: only the name is listed, and its path is unconfirmed on a real bundle.
// docs/protocol/unity-assetbundle.md §6.11
struct Shader {
    std::optional<std::string> m_ParsedForm_m_Name;  // field m_ParsedForm.m_Name; AlignedString. [uncertain] tried first (Unity
                                                     // 5.5+ SerializedShader); path unconfirmed on a real bundle
    std::optional<std::string> m_Name;               // AlignedString; fallback when m_ParsedForm.m_Name is absent
};

// Class 142, the bundle's manifest object. docs/protocol/unity-assetbundle.md §6.12
struct AssetBundle {
    std::string                           m_Name;    // AlignedString
    std::vector<UnityPPtr>                m_PreloadTable; // TypeTreeArray
    TypeTreeMap<std::string, AssetInfo>   m_Container; // asset path -> AssetInfo
    AssetInfo                             m_MainAsset;
    std::uint32_t                         m_RuntimeCompatibility;
    std::string                           m_AssetBundleName; // AlignedString
    std::vector<std::string>              m_Dependencies; // TypeTreeArray of AlignedString
    std::uint8_t                          m_IsStreamedSceneAssetBundle; // bool; true for world (scene) bundles
};

// Fields common to BoxCollider (65), SphereCollider (135), CapsuleCollider (136) and
// MeshCollider (64), in this order. TODO source: not cited by the page, and
// docs/protocol/unity-assetbundle.md has no collider section.
struct Collider {
    UnityPPtr     m_GameObject;
    std::uint8_t  m_Enabled;                         // bool; default true
    std::uint8_t  m_IsTrigger;                       // bool; default false
    std::uint32_t m_ExcludeLayers;                   // BitField.m_Bits (or a bare integer); 0 if absent (Unity 2022+)
    std::uint32_t m_IncludeLayers;                   // same encoding as m_ExcludeLayers
};

// Class 65. TODO source (see Collider).
struct BoxCollider {
    Collider base;                                   // Collider fields first
    float    m_Size[3];                              // required; full extents, finite
    float    m_Center[3];                            // default 0
};

// Class 135. TODO source (see Collider).
struct SphereCollider {
    Collider base;                                   // Collider fields first
    float    m_Radius;                               // required, finite
    float    m_Center[3];                            // default 0
};

// Class 136. TODO source (see Collider).
struct CapsuleCollider {
    Collider         base;                           // Collider fields first
    float            m_Radius;                       // required
    float            m_Height;                       // required; total height including both caps
    CapsuleDirection m_Direction;                    // i32; default Y
    float            m_Center[3];                    // default 0
};

// Class 64. TODO source (see Collider).
struct MeshCollider {
    Collider     base;                               // Collider fields first
    UnityPPtr    m_Mesh;                             // required. If the external file is "unity default resources", m_PathID is a
                                                     // BuiltinMeshPathID
    std::uint8_t m_Convex;                           // bool; default false
};

// Light.m_Shadows. docs/protocol/unity-assetbundle.md §6
struct ShadowSettings {
    std::int32_t          m_Type;
    std::int32_t          m_Resolution;
    std::int32_t          m_CustomResolution;
    float                 m_Strength;
    float                 m_Bias;
    float                 m_NormalBias;
    float                 m_NearPlane;
    std::array<float, 16> m_CullingMatrixOverride;   // Matrix4x4f
    std::uint8_t          m_UseCullingMatrixOverride; // bool; then align(4)
};

// Light.m_BakingOutput. docs/protocol/unity-assetbundle.md §6
struct LightBakingOutput {
    std::int32_t probeOcclusionLightIndex;
    std::int32_t occlusionMaskChannel;
    std::int32_t lightmapBakeType;
    std::int32_t mixedLightingMode;
    std::uint8_t isBaked;                            // bool; then align(4)
};

// Class 108. Unity 6000.0.67f1 drops m_Shape and appends m_ForceVisible, m_LightUnit, m_LuxAtDistance
// and m_EnableSpotReflector (see the engine-version notes above the asset classes).
// docs/protocol/unity-assetbundle.md §6
struct Light {
    UnityPPtr         m_GameObject;
    std::uint8_t      m_Enabled;                     // bool; then align(4)
    std::int32_t      m_Type;                        // UnityEngine.LightType: 0 spot, 1 directional, 2 point, 3 rectangle, 4 disc
    std::int32_t      m_Shape;                        // absent in 6000.0.67f1
    float             m_Color[4];                    // r, g, b, a
    float             m_Intensity;
    float             m_Range;
    float             m_SpotAngle;
    float             m_InnerSpotAngle;
    float             m_CookieSize;
    ShadowSettings    m_Shadows;
    UnityPPtr         m_Cookie;
    std::uint8_t      m_DrawHalo;                    // bool; then align(4)
    LightBakingOutput m_BakingOutput;
    UnityPPtr         m_Flare;
    std::int32_t      m_RenderMode;
    std::uint32_t     m_CullingMask;                 // BitField.m_Bits: layer mask
    std::uint32_t     m_RenderingLayerMask;
    std::int32_t      m_Lightmapping;                // 2 in every light checked
    std::int32_t      m_LightShadowCasterMode;
    float             m_AreaSize[2];
    float             m_BounceIntensity;
    float             m_ColorTemperature;
    std::uint8_t      m_UseColorTemperature;         // bool; then align(4)
    float             m_BoundingSphereOverride[4];
    std::uint8_t      m_UseBoundingSphereOverride;         // bool
    std::uint8_t      m_UseViewFrustumForShadowCasterCull; // bool; then align(4)
};


// ---------------------------------------------------------------------------------------
// Avatar asset (class 90). TypeTree models like the classes above; the field list is the
// AssetStudio fallback for Unity >= 2018.2: prefer the bundle's TypeTree where present.
// docs/protocol/vrchat-movement-avatars.md §3.2 (AssetStudio Classes/Avatar.cs)
// ---------------------------------------------------------------------------------------

// Unity xform: translation, rotation, scale.
struct AvatarXform {
    float t[3];                                      // vec3
    float q[4];                                      // vec4 quaternion
    float s[3];                                      // vec3
};

struct AvatarLimit {
    float m_Min[3];                                  // radians
    float m_Max[3];                                  // radians
};

// Per-bone muscle frame. [uncertain] community reconstruction of the muscle -> rotation step (§3.4):
// per axis k (x twist, y, z): angle[k] = m * (m >= 0 ? m_Max[k] : -m_Min[k]) * m_Sgn[k];
// q = swing(z, y) then twist(x); localRot = m_PreQ * q * inverse(m_PostQ).
struct AvatarAxes {
    float       m_PreQ[4];
    float       m_PostQ[4];
    float       m_Sgn[3];
    AvatarLimit m_Limit;
    float       m_Length;
    std::uint32_t m_Type;
};

struct AvatarSkeletonNode {
    std::int32_t m_ParentId;
    std::int32_t m_AxesId;                           // index into Skeleton.m_AxesArray
};

struct AvatarSkeleton {
    std::vector<AvatarSkeletonNode> m_Node;          // TypeTreeArray
    std::vector<std::uint32_t>      m_ID;            // TypeTreeArray; CRC32 of the transform path, resolved by Avatar.m_TOS
    std::vector<AvatarAxes>         m_AxesArray;     // TypeTreeArray
};

struct AvatarSkeletonPose {
    std::vector<AvatarXform> m_X;                    // TypeTreeArray; one local transform per skeleton node
};

struct AvatarHand {
    std::vector<std::int32_t> m_HandBoneIndex;       // TypeTreeArray; 15 entries
};

struct AvatarHuman {
    AvatarXform               m_RootX;               // relates body position (centre of mass) to the hips [uncertain]
    AvatarSkeleton            m_Skeleton;            // humanoid sub-skeleton
    AvatarSkeletonPose        m_SkeletonPose;        // reference (T-pose) local transforms
    AvatarHand                m_LeftHand;
    AvatarHand                m_RightHand;
    std::vector<std::int32_t> m_HumanBoneIndex;      // human bone slot -> index into m_Skeleton, -1 if unmapped
    std::vector<float>        m_HumanBoneMass;
    float                     m_Scale;               // body position is normalised by this [uncertain]
    float                     m_ArmTwist;
    float                     m_ForeArmTwist;
    float                     m_UpperLegTwist;
    float                     m_LegTwist;
    float                     m_ArmStretch;
    float                     m_LegStretch;
    float                     m_FeetSpacing;
    std::uint8_t              m_HasLeftHand;         // bool
    std::uint8_t              m_HasRightHand;        // bool
    std::uint8_t              m_HasTDoF;             // bool
};

struct AvatarConstant {
    AvatarSkeleton            m_AvatarSkeleton;
    AvatarSkeletonPose        m_AvatarSkeletonPose;
    AvatarSkeletonPose        m_DefaultPose;
    std::vector<std::uint32_t> m_SkeletonNameIDArray;
    AvatarHuman               m_Human;
    std::vector<std::int32_t> m_HumanSkeletonIndexArray;        // human skeleton node -> avatar skeleton node
    std::vector<std::int32_t> m_HumanSkeletonReverseIndexArray;
    std::int32_t              m_RootMotionBoneIndex;
    AvatarXform               m_RootMotionBoneX;
    std::vector<std::uint8_t> root_motion_rest;      // TODO: then root-motion Skeleton, SkeletonPose and i32[] data; field names and
                                                     // order not in the note (types only). Read through the TypeTree
};

// Class 90, referenced by Animator (95) m_Avatar. Starts with the NamedObject m_Name.
struct Avatar {
    std::string                       m_Name;        // AlignedString
    std::uint32_t                     m_AvatarSize;
    AvatarConstant                    m_Avatar;
    TypeTreeMap<std::uint32_t, std::string> m_TOS;   // CRC32(path) -> transform path below the Animator's GameObject
};

#pragma pack(push, 1)

// One key of a streamed animation curve: a cubic that holds from this frame until the curve's next key:
// value(t) = ((c3 * x + c2) * x + c1) * x + c0, x = t - frame time. c1 is the out slope; a step has
// c3 = c2 = c1 = 0. In the client clips the cubic ends on the next key's c0 in 404,759 of 404,784 cases.
// Little-endian. docs/protocol/unity-assetbundle.md §6
struct StreamedKey {                                 // 0x14 bytes
    std::uint32_t curve_index;                       // 0x00 below AnimationClipData.m_StreamedClip_curveCount
    float         c3;                                // 0x04
    float         c2;                                // 0x08
    float         c1;                                // 0x0C
    float         c0;                                // 0x10 value at the key
};
static_assert(sizeof(StreamedKey) == 0x14);
static_assert(offsetof(StreamedKey, c3) == 0x04);
static_assert(offsetof(StreamedKey, c2) == 0x08);
static_assert(offsetof(StreamedKey, c1) == 0x0C);
static_assert(offsetof(StreamedKey, c0) == 0x10);

// One animated property of a clip's binding constant. Width in curves: Transform (typeID 4) attribute
// 1 position = 3, 2 rotation = 4, 3 scale = 3, 4 euler = 3; every other binding = 1. Confirmed.
// docs/protocol/unity-assetbundle.md §6
struct GenericBinding {                              // 0x1C bytes
    std::uint32_t     path;                          // 0x00 CRC-32 (zlib) of the UTF-8 transform path below the Animator,
                                                     // e.g. "Hips/Spine"; 0 = the Animator itself
    std::uint32_t     attribute;                     // 0x04 property selector; meaning depends on customType (see BindingCustomType)
    UnityPPtr         script;                        // 0x08 MonoScript for script properties
    ClassID           typeID;                        // 0x14 i32 class of the target component
    BindingCustomType customType;                    // 0x18 u8
    std::uint8_t      isPPtrCurve;                   // 0x19 1 = object reference curve; not counted in the clip's curves
    std::uint8_t      isIntCurve;                    // 0x1A
    std::uint8_t      isSerializeReferenceCurve;     // 0x1B
};
static_assert(sizeof(GenericBinding) == 0x1C);
static_assert(offsetof(GenericBinding, attribute)   == 0x04);
static_assert(offsetof(GenericBinding, script)      == 0x08);
static_assert(offsetof(GenericBinding, typeID)      == 0x14);
static_assert(offsetof(GenericBinding, customType)  == 0x18);
static_assert(offsetof(GenericBinding, isPPtrCurve) == 0x19);

#pragma pack(pop)

// One keyframe time of AnimationClipData.m_StreamedClip_data (a run of u32 words), with the curves that
// have a key there. All 231 client clips with a streamed clip parse to the last word this way. The
// first frame has time -FLT_MAX (the value before the clip starts); the last has time +infinity and
// key_count 0. A clip with no streamed curves has only the last frame. Little-endian.
// docs/protocol/unity-assetbundle.md §6
struct StreamedFrame {                               // variable size; parse in member order
    float                     time;                  // 0x00 seconds, never decreasing
    std::uint32_t             key_count;             // 0x04
    std::vector<StreamedKey>  keys;                  // key_count entries
};

// Clip inside OffsetPtr AnimationClip.m_MuscleClip.m_Clip. Confirmed. In all 350 clips,
// m_StreamedClip.curveCount + m_DenseClip.m_CurveCount + the constant count equals the sum of the
// widths of the non-PPtr bindings. [uncertain] curves are numbered streamed, then dense, then constant
// (serialized order, as AssetStudio reads it). docs/protocol/unity-assetbundle.md §6
struct AnimationClipData {
    std::vector<std::uint32_t> m_StreamedClip_data;  // TypeTreeArray of u32 words holding StreamedFrame records back to back
    std::uint16_t              m_StreamedClip_curveCount;
    std::uint16_t              m_StreamedClip_discreteCurveCount;
    std::int32_t               m_DenseClip_m_FrameCount;
    std::uint32_t              m_DenseClip_m_CurveCount;
    float                      m_DenseClip_m_SampleRate;
    float                      m_DenseClip_m_BeginTime;
    std::vector<float>         m_DenseClip_m_SampleArray; // TypeTreeArray
    std::vector<float>         m_ConstantClip_data;   // TypeTreeArray; one value per constant curve
};

// Class 95. Confirmed on 44 bundle objects, complete. docs/protocol/unity-assetbundle.md §6
struct Animator {
    UnityPPtr    m_GameObject;
    std::uint8_t m_Enabled;                          // bool; then align(4)
    UnityPPtr    m_Avatar;                           // Avatar (90) or null
    UnityPPtr    m_Controller;                       // AnimatorController (91) or AnimatorOverrideController (221)
    std::int32_t m_CullingMode;
    std::int32_t m_UpdateMode;
    std::uint8_t m_ApplyRootMotion;                  // bool
    std::uint8_t m_LinearVelocityBlending;           // bool
    std::uint8_t m_StabilizeFeet;                    // bool; then align(4)
    std::uint8_t m_HasTransformHierarchy;            // bool
    std::uint8_t m_AllowConstantClipSamplingOptimization; // bool
    std::uint8_t m_KeepAnimatorStateOnDisable;       // bool
    std::uint8_t m_WriteDefaultValuesOnDisable;      // bool
    std::optional<std::uint8_t> m_NoDiscreteIntBindings; // bool; engine 6000.0.67f1-DWR only, last field, then align(4).
                                                     // VRChat addition [disasm UnityPlayer.dll 6000.0.67f1-DWR: @0xB1F21C, @0xB20060]
};

// Class 91. Confirmed on 42 bundle objects. Top level only; read m_Controller through the type tree.
// An OffsetPtr node is transparent: its bytes are exactly those of its "data" child.
// docs/protocol/unity-assetbundle.md §6
struct AnimatorController {
    std::string               m_Name;                // AlignedString
    std::uint32_t             m_ControllerSize;
    std::vector<std::uint8_t> m_Controller;          // ControllerConstant: m_LayerArray, m_StateMachineArray, m_Values,
                                                     // m_DefaultValues (position, quaternion, scale, float, int, bool arrays).
                                                     // SPEC-GAP its nested types are not documented; raw TypeTree subtree
    TypeTreeMap<std::uint32_t, std::string> m_TOS;   // u32 hash -> string
    std::vector<UnityPPtr>    m_AnimationClips;      // TypeTreeArray
    std::vector<std::uint8_t> m_StateMachineBehaviourVectorDescription; // m_StateMachineBehaviourRanges,
                                                     // m_StateMachineBehaviourIndices; raw TypeTree subtree
    std::vector<UnityPPtr>    m_StateMachineBehaviours; // TypeTreeArray
    std::uint8_t              m_MultiThreadedStateMachine; // bool; then align(4)
};

// Class 74. Confirmed on 116 bundle clips and 234 client clips. In all of them m_FloatCurves is empty;
// built clips carry their animation in m_MuscleClip.m_Clip (see AnimationClipData).
// docs/protocol/unity-assetbundle.md §6
struct AnimationClip {
    std::string               m_Name;                // AlignedString
    std::uint8_t              m_Legacy;              // bool
    std::uint8_t              m_Compressed;          // bool
    std::uint8_t              m_UseHighQualityCurve; // bool; then align(4)
    std::vector<std::uint8_t> m_RotationCurves;      // TypeTreeArray of QuaternionCurve (element layout not documented); empty in the sample
    std::vector<std::uint8_t> m_CompressedRotationCurves; // TypeTreeArray of CompressedAnimationCurve (not documented)
    std::vector<std::uint8_t> m_EulerCurves;         // TypeTreeArray of Vector3Curve (not documented)
    std::vector<std::uint8_t> m_PositionCurves;      // TypeTreeArray of Vector3Curve (not documented)
    std::vector<std::uint8_t> m_ScaleCurves;         // TypeTreeArray of Vector3Curve (not documented)
    std::vector<std::uint8_t> m_FloatCurves;         // TypeTreeArray of FloatCurve (not documented); empty in all clips checked
    std::vector<std::uint8_t> m_PPtrCurves;          // TypeTreeArray of PPtrCurve (not documented)
    float                     m_SampleRate;
    std::int32_t              m_WrapMode;
    UnityAABB                 m_Bounds;
    std::uint32_t             m_MuscleClipSize;
    std::vector<std::uint8_t> m_MuscleClip;          // ClipMuscleConstant: m_DeltaPose, m_StartX, m_StopX, m_LeftFootStartX,
                                                     // m_RightFootStartX, m_AverageSpeed, m_Clip (AnimationClipData), m_StartTime,
                                                     // m_StopTime, ..., 11 bools from m_Mirror to m_HeightFromFeet; raw TypeTree subtree
    std::vector<GenericBinding> m_ClipBindingConstant_genericBindings; // TypeTreeArray
    std::vector<UnityPPtr>    m_ClipBindingConstant_pptrCurveMapping;   // TypeTreeArray; objects used by PPtr curves
    std::uint8_t              m_HasGenericRootTransform; // bool
    std::uint8_t              m_HasMotionFloatCurves;    // bool; then align(4)
    std::vector<std::uint8_t> m_Events;              // TypeTreeArray of AnimationEvent (not documented); raw TypeTree subtree
};

// AvatarMask.m_Elements element. docs/protocol/unity-assetbundle.md §6
struct TransformMaskElement {                        // variable size; parse in member order
    std::string m_Path;                              // AlignedString
    float       m_Weight;
};

// Class 319 [dump]. Complete. docs/protocol/unity-assetbundle.md §6
struct AvatarMask {
    std::string                       m_Name;        // AlignedString
    std::vector<std::uint32_t>        m_Mask;        // TypeTreeArray; [uncertain] one per humanoid body part, from AvatarMaskBodyPart's
                                                     // 13 parts: Root, Body, Head, LeftLeg, RightLeg, LeftArm, RightArm, LeftFingers,
                                                     // RightFingers, LeftFootIK, RightFootIK, LeftHandIK, RightHandIK
    std::vector<TransformMaskElement> m_Elements;    // TypeTreeArray
};

// AudioClip.m_Resource (class 83). The range is one FMOD sound bank: "FSB5", u32 version 1,
// u32 sample count 1 at 0x08, u32 mode at 0x18 (15 = Vorbis). Confirmed.
// docs/protocol/unity-assetbundle.md §6
struct StreamedResource {
    std::string   m_Source;                          // AlignedString; "archive:/CAB-<hash>/CAB-<hash>.resource"; resolve as StreamingInfo
    std::uint64_t m_Offset;                          // multiple of 16
    std::uint64_t m_Size;                            // u64 here, unlike StreamingInfo.size
};

// ---------------------------------------------------------------------------------------
// VRChat SDK MonoBehaviours (class 114). After the MonoBehaviour header (m_GameObject PPtr,
// m_Enabled u8 + align, m_Script PPtr, m_Name string). Identify the script through m_Script ->
// MonoScript m_ClassName / m_Namespace / m_AssemblyName, or by the TypeTree field names. The field
// set changes between SDK releases: read by name through the TypeTree, never by fixed offsets.
// ---------------------------------------------------------------------------------------

// VRCAvatarDescriptor serialized field names, in order, from an SDK3 avatar prefab
// (modular-avatar MinimalAvatarVRC.prefab). Only ViewPosition (Vector3) matters for rendering: its y is
// the prefab eye height; avatarScale = targetEyeHeight / ViewPosition.y applied as the root localScale
// (target eye height clamped 0.1-100 m by Udon, 0.2-5 m by the menu). [uncertain] with the avatarEyeHeight
// player property in mm: scale = (avatarEyeHeight / 1000) / ViewPosition.y.
// docs/protocol/vrchat-movement-avatars.md §3.1
inline constexpr const char* kVrcAvatarDescriptorFields[] = {
    "Name", "ViewPosition", "Animations", "ScaleIPD", "lipSync", "lipSyncJawBone", "lipSyncJawClosed",
    "lipSyncJawOpen", "VisemeSkinnedMesh", "MouthOpenBlendShapeName", "VisemeBlendShapes", "unityVersion",
    "portraitCameraPositionOffset", "portraitCameraRotationOffset", "networkIDs", "customExpressions",
    "expressionsMenu", "expressionParameters", "enableEyeLook", "customEyeLookSettings",
    "customizeAnimationLayers", "baseAnimationLayers", "specialAnimationLayers", "AnimationPreset",
    "animationHashSet", "autoFootsteps", "autoLocomotion", "collider_head", "collider_torso",
    "collider_footR", "collider_footL", "collider_handR", "collider_handL",
    // the note writes the last eight as collider_finger{Index,Middle,Ring,Little}{L,R}; [uncertain] this expansion order
    "collider_fingerIndexL", "collider_fingerIndexR", "collider_fingerMiddleL", "collider_fingerMiddleR",
    "collider_fingerRingL", "collider_fingerRingR", "collider_fingerLittleL", "collider_fingerLittleR",
};

// VRC_SceneDescriptor (VRC.SDKBase; SDK3 subclass VRCSceneDescriptor in VRC.SDK3.Components /
// VRCSDK3.dll [uncertain]). One per world (VRC_SceneDescriptor.Instance). Fields 1-13 in order from a
// Unity 2022.3.22f1 SDK3 scene (VRCLightVolumes Example.unity), the example values in comments.
// [uncertain] the byte encoding of fields 1-7 is derived from Unity rules, not dumped from a .vrcw;
// whether world bundles carry TypeTrees at all is open.
// Spawn: spawns[i] is a PPtr<Transform> in the same file (m_FileID 0 [uncertain]); compose m_LocalPosition,
// m_LocalRotation, m_LocalScale up the m_Father chain. Player forward is +Z, up +Y. Selection (ClientSim
// GetSpawnPoint): empty or spawns[0] null -> no spawn; First, Demo or a remote player -> spawns[0]; else per
// VrcSpawnOrder. spawnRadius then offsets randomly (distribution unspecified). Example spawn:
// m_LocalPosition {0, 0.5, -0.058}, m_LocalRotation {-0, 1, -0, 0.0000029504295} (180 degree yaw).
// docs/protocol/vrchat-movement-avatars.md §4.1-§4.3
struct VrcSceneDescriptor {
    std::vector<UnityPPtr>    spawns;                // 1  i32 count, then PPtr<Transform> each (12 bytes); example 1 entry
    float                     spawnRadius;           // 2  0 = exact
    VrcSpawnOrder             spawnOrder;            // 3  i32; example 2
    VrcSpawnOrientation       spawnOrientation;      // 4  i32; example 0
    UnityPPtr                 ReferenceCamera;       // 5  PPtr<GameObject>; its Camera gives far clip and clear colour
                                                     //    (ClientSim clamps near clip to 0.01-0.05)
    float                     RespawnHeightY;        // 6  example -10 (SDK2 default -100); below it the player respawns
    VrcRespawnHeightBehaviour ObjectBehaviourAtRespawnHeight; // 7 i32; example 0
    std::uint8_t              ForbidUserPortals;     // 8  bool; example 0
    std::uint32_t             interactThruLayers;    // 9  LayerMask bits; example 0
    std::uint8_t              autoSpatializeAudioSources; // 10 bool; example 0
    float                     gravity[3];            // 11 example (0, -9.81, 0)
    std::vector<std::uint8_t> layerCollisionArr;     // 12 bool[], 32 x 32 = 1024
    std::int32_t              capacity;              // 13 example 0
    std::uint8_t              contentSex;            // 14 bool
    std::uint8_t              contentViolence;       // 15 bool
    std::uint8_t              contentGore;           // 16 bool
    std::uint8_t              contentOther;          // 17 bool
    std::uint8_t              releasePublic;         // 18 bool
    std::string               unityVersion;          // 19 AlignedString; example "2022.3.22f1"
    std::vector<std::uint8_t> udonProducts;          // 20 array, example []; element type TODO, raw TypeTree subtree
    std::string               Name;                  // 21 AlignedString; obsolete
    std::uint8_t              NSFW;                  // 22 bool; obsolete
    float                     SpawnPosition[3];      // 23 Vector3, example (0, 0, 0); legacy, not the spawn
    UnityPPtr                 SpawnLocation;         // 24 PPtr<Transform>, example null; legacy
    float                     DrawDistance;          // 25
    std::uint8_t              useAssignedLayers;     // 26 bool
    std::vector<UnityPPtr>    DynamicPrefabs;        // 27 PPtr array; deprecated
    std::vector<UnityPPtr>    DynamicMaterials;      // 28 PPtr array; deprecated
    std::vector<std::uint8_t> lightmap_fields;       // 29-31 LightMapsNear, LightMapsFar, LightMode: types TODO, raw TypeTree subtrees
    std::vector<std::uint8_t> render_fields;         // 32-52 RenderAmbient*, RenderFog*, RenderHaloStrength, RenderFlare*,
                                                     //   RenderCustomReflection, RenderDefaultReflection*, RenderReflection*, RenderSkybox:
                                                     //   snapshot of RenderSettings (RenderAmbientProbe is 27 x f32); names and types
                                                     //   TODO, raw TypeTree subtrees
    std::vector<std::pair<std::int32_t, UnityPPtr>> NetworkIDs; // 53 array of (id, GameObject) pairs; [uncertain] id type i32
    float                     portraitCameraPositionOffset[3]; // 54 Vector3
    float                     portraitCameraRotationOffset[4]; // 55 Quaternion x, y, z, w
    std::optional<std::vector<std::uint8_t>> PlayerPersistence; // 56 newer SDKs only; type TODO, raw TypeTree subtree
    std::optional<std::vector<std::uint8_t>> NavigationAreas;   // 57 newer SDKs only; type TODO, raw TypeTree subtree
    // SDK2 also had VoiceFalloffRangeNear/Far, UpdateTimeInMS (Range(33, 150), default 33),
    // UseCustomVoiceFalloffRange, and spawns at another position.
};

// PipelineManager, on the same GameObject as the scene descriptor (or the avatar root).
// docs/protocol/vrchat-movement-avatars.md §4.1
struct PipelineManager {
    std::string         blueprintId;                 // AlignedString; wrld_... or avtr_...
    VrcPipelineManagerContentType contentType;                 // i32
};
} // namespace unityfs
