# Binary format reference

The canonical spec for the enums, structures and byte layouts of VRChat's Photon
traffic and Unity asset bundles, written as **plain C++20 headers**, one per layer.
The headers are the source of truth; each page here explains its header and shows it
in full under *Definitions*.

- **Fixed-size records** are `#pragma pack(push, 1)` structs with a hex offset comment on
  every member, plus `static_assert(sizeof)` and one `static_assert(offsetof)` per member,
  so the compiler checks every offset. They hold the raw wire bytes: big-endian members
  are marked `BE` and must be byte-swapped after a `memcpy`.
- **Variable-size records** are complete models in wire order: `std::vector`,
  `std::string`, `std::optional` and `std::variant` members hold the decoded values, and
  each comment says how the member is stored (`u8 count, then count x Item`,
  `varint (LEB128, unsigned, max 5 bytes)`, `only if …`, `since …`).
- **Enums** are `enum class Name : <fixed-width type>`. Bit masks say "Bit mask" and are
  held in raw integer members that name the enum.
- **Examples** come from real captures only. Where a fixed struct has real bytes, a
  `std::bit_cast` check asserts every decoded value at compile time.

Only standard fixed-width types are used (`std::uint32_t`, `float`, …), so the headers
import into IDA (IDAClang) and translate line by line into ImHex, 010 Editor or Kaitai.

Every value is one grep away:

```sh
rg '^enum class '        docs/formats      # every enum
rg '^(struct|union) '    docs/formats      # every structure
```

`docs/protocol/` keeps the narrative, the investigation history and the dated
captures these headers are distilled from. When a header and a note there
disagree, the header is meant to be right; if it isn't, fix it and cite the
new source.

## Headers, bottom of the stack up

| Header | Namespace | Page | Covers |
|--------|-----------|------|--------|
| [`photon-transport.hpp`](photon-transport.hpp) | `photon_transport` | [Photon framing & commands](photon-transport.md) | eNet-style reliable UDP: datagram header, commands, fragmentation, Init handshake, encryption envelope |
| [`photon-serialization.hpp`](photon-serialization.hpp) | `photon_ser` | [Photon value encoding](photon-serialization.md) | Protocol16 and Protocol18 value encodings, type codes, custom types |
| [`photon-messages.hpp`](photon-messages.hpp) | `photon_msg` | [Photon messages](photon-messages.md) | OperationRequest / OperationResponse / Event bodies, every Photon code enum, per-operation parameter sets |
| [`vrchat-movement.hpp`](vrchat-movement.hpp) | `vrc_movement` | [VRChat movement](vrchat-movement.md) | Movement, IK and avatar-parameter bit packing; the object-sync header |
| [`vrchat-events.hpp`](vrchat-events.hpp) | `vrc_events` | [VRChat events](vrchat-events.md) | VRChat event codes and their payloads, moderation, player properties |
| [`unity-assetbundle.hpp`](unity-assetbundle.hpp) | `unityfs` | [Unity AssetBundle layout](unity-assetbundle.md) | UnityFS bundles, SerializedFile, TypeTree, the main asset classes |

A higher layer `#include`s the lower one when it uses its types
(`photon-messages.hpp` → `photon-transport.hpp`, `vrchat-events.hpp` →
`vrchat-movement.hpp`) instead of redefining them.

## Status markers

Unmarked = confirmed (matches a capture or a test vector). Anything else is marked in the
comment:

| Marker | Meaning |
|--------|---------|
| `[uncertain] <why>` | Inferred, single source, or sources disagree (both values given). |
| `TODO <what>` | Unknown, with what is missing. |
| `[seen:N]` | Observed with this meaning in N captures. |
| `NOT <idea>: <how>` | A ruled-out hypothesis, so nobody repeats the test. |
| `since` / `through` | First / last version (VRChat era or build, Unity or file version) that has it. |

VRChat layouts that changed keep the base name for the current layout and `<Name>V1` for
the historical one (`through HIST-2021`).

## Checking

Every header must compile on its own and together, with warnings as errors:

```sh
tools/check_headers.sh        # clang++ and g++, -std=c++20 -Wall -Wextra -Wpedantic -Werror
```

CI runs the same check before building the site.

EasyAntiCheat/EOS internals are out of scope for these pages; see
`docs/protocol/vrchat-eac.md`.
