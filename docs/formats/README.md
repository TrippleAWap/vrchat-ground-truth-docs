# Binary format reference

The canonical spec for the enums, structures and byte layouts of VRChat's Photon
traffic and Unity asset bundles, written as **C++ definitions**: `enum class` for enums, packed `struct`s
whose member comments start with the byte offset, wire byte order in the type
name (`be32`, `le16`), and `VAR(...)` for variable-size members. The vocabulary
is [`include/format_prelude.hpp`](include/format_prelude.hpp). The blocks are
real C++ (every offset/size comment can be checked with a `static_assert`), so you
can paste them into ImHex, IDA, Ghidra or 010 Editor.

Each page follows one fixed layout (Conventions → Overview → Enums → Structures
→ Worked example → Open questions), so any value is one
grep away:

```sh
rg '^### enum '   docs/formats      # every enum
rg '^### struct ' docs/formats      # every structure
```

`docs/protocol/` keeps the narrative, the investigation history and the dated
captures these pages are distilled from. When a page here and a note there
disagree, this page is meant to be right; if it isn't, fix it here and cite the
new source.

## Pages, bottom of the stack up

| Page | Covers |
|------|--------|
| [`photon-transport.md`](photon-transport.md) | eNet-style reliable UDP: datagram header, commands, fragmentation, Init handshake, encryption envelope |
| [`photon-serialization.md`](photon-serialization.md) | Protocol16 and Protocol18 value encodings, type codes, custom types |
| [`photon-messages.md`](photon-messages.md) | OperationRequest / OperationResponse / Event bodies, every Photon code enum, per-operation parameter sets |
| [`vrchat-events.md`](vrchat-events.md) | VRChat event codes and their payloads, moderation, player properties |
| [`vrchat-movement.md`](vrchat-movement.md) | Movement, IK and avatar-parameter bit packing |
| [`unity-assetbundle.md`](unity-assetbundle.md) | UnityFS bundles, SerializedFile, TypeTree, the main asset classes (meshes, textures, materials, colliders) |

## Status tags

Unmarked = confirmed (matches a capture or a test vector). Anything else is marked inline in the comment: `[uncertain]`
(inferred, single source, or sources disagree — with the reason) or `TODO`
(unknown — with what is missing). VRChat values that changed over time are
split into a current type and a `…Hist2021` type.

EasyAntiCheat/EOS internals are out of scope for these pages; see
`docs/protocol/vrchat-eac.md`.
