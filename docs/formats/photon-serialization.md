# Photon value serialization (Protocol16 / Protocol18)

How a single Photon value (scalar, string, array, `Hashtable`, `Dictionary`,
custom type, or nested operation/event) is encoded as bytes, in both of Photon's
"GpBinary" serialization protocols: **Protocol16** (GpBinaryV16, big-endian, fixed
widths) and **Protocol18** (GpBinaryV18, little-endian, varints). VRChat uses
Protocol18 (`docs/protocol/vrchat-photon.md` §1); Protocol16 is documented for
completeness. This page sits between the transport and the message layer:
the eNet-style UDP commands that carry the bytes are in
[photon-transport.md](photon-transport.md); the `F3 <msgType>` envelope, the top-level
OperationRequest / OperationResponse / EventData / DisconnectMessage bodies, and every
Photon code enum (operation, parameter, event, return codes) are in
[photon-messages.md](photon-messages.md). VRChat payloads carried *inside* these values
are in [vrchat-events.md](vrchat-events.md) and [vrchat-movement.md](vrchat-movement.md).

## Conventions

- [photon-serialization.hpp](photon-serialization.hpp) (namespace `photon_ser`) is the
  source of truth; this page only explains it. It is plain C++20 and compiles on its own.
- Byte order: Protocol16 is big-endian; Protocol18 fixed-width scalars are little-endian;
  custom-type payloads are big-endian. Fixed structs hold raw wire bytes and mark every
  big-endian member `BE`; variable records hold decoded values, and their comments give
  the encoding.
- Status markers in comments: unmarked = confirmed by the cited source; `[uncertain]
  <why>`; `TODO <what is missing>`; `[seen:N]` = observed in N captures; `NOT <idea>:
  <how it was ruled out>`.

## Overview

A **typed** value is a `u8` type code followed by its payload; an **untyped** value is the
payload alone and appears where a container header already fixed the type (array
elements, fixed-type Dictionary keys/values).

```
typed value      := u8 typeCode, payload(typeCode)
payload          := scalar bytes
                  | length/count prefix, elements (untyped or typed)
                  | container header (dictionary key/value types, array element type,
                    custom code), body
nested messages  := typeCode (P16 q/p/e, P18 0x18/0x19/0x1A), message body
                    (same layout as the top-level body in photon-messages.md)

Protocol16                          Protocol18
  Hashtable  'h'  i16 n, n x (typed k, typed v)     0x15  varint n, n x (typed k, typed v)
  Dictionary 'D'  kT vT i16 n, entries              0x14  header, varint n, entries
  object[]   'z'  i16 n, n x typed                  0x17  varint n, n x typed
  T[]        'y'  i16 n, elemT, n x untyped         0x40 OR elemCode, varint n, n x untyped
  custom     'c'  code, i16 len, bytes              0x13 code / 0x80+code, varint len, bytes
```

The two protocols differ mainly in byte order and in how numbers are sized:

| | Protocol16 | Protocol18 |
|---|---|---|
| Multi-byte scalars | big-endian | little-endian |
| Lengths / counts | `i16` BE (`byte[]` and legacy int[]: `i32` BE) | varint (LEB128, unsigned, max 5 bytes) |
| `int` / `long` | fixed 4 / 8 bytes | zigzag varint, or a compact 1-/2-byte form |
| Parameter-table count | `i16` BE | `u8` |

Protocol18 varints carry 7 bits per byte, least-significant group first, with bit `0x80`
meaning more bytes follow. For example 0 = `00`, 127 = `7F`, 128 = `80 01`,
300 = `AC 02`, 16384 = `80 80 01`. Signed `int`/`long` values are zigzag-mapped first
(formula in the header).

Custom-type payloads (vectors, quaternions, players) are big-endian in **both**
protocols, because the registered codecs write them that way.

## Definitions

```cpp
--8<-- "docs/formats/photon-serialization.hpp"
```

## Open questions

1. **P18 OperationResponse `return_code` byte order.** The header gives it as LE,
   consistent with `docs/protocol/photon-serialization.md` §3.8, and marks it
   `[uncertain]`. `docs/protocol/photon-codes-reference.md` §2 says `i16 BE`. Every
   captured response cited so far has return code 0, which does not distinguish. TODO:
   confirm with a non-zero return code capture (e.g. the failing op226 with 32752).
2. **P18 DisconnectMessage code byte order.** Assumed LE; the only source (SE-P18) reads
   BE. Uncertain; see [photon-messages.md](photon-messages.md).
3. **FloatZero / DoubleZero (32 / 33) on write.** Readers accept them. Whether the
   official library emits them is uncertain.
4. **Slim custom upper bound 228 vs 227.** Writers only produce 128..227; readers accept
   up to 228. Uncertain (doc §3.3).
5. **P18 array-of-array Dictionary value headers (`40 ...`).** The header treats `0x40`
   as an invalid dictionary value type because the two public sources disagree
   (doc §3.6). TODO: verify against the official DLL.
6. **P16 dynamic marker `0x2A` in Dictionary[] headers.** The header accepts 0 and 0x2A
   everywhere; the SE-P16 reference treats only 0 as dynamic in DictionaryArray.
   Writers emit 0.
7. **Debug message empty-string asymmetry.** P16 encodes an empty debug message as
   null (`2A`), P18 as `07 00`, so P16 cannot distinguish an empty message from a
   missing one. Matches doc §2.5 for P16; P18 behaviour for empty strings is not
   specified in the doc.
8. **Null Hashtable keys.** A writer can emit a null key, but readers drop null-key
   entries (matches SE-P16), so encode-then-decode is lossy for such tables.
9. **`photon-codes-reference.md` §3 lists only `128 CustomTypeSlim`.**
   `photon-serialization.md` §3.3 treats it as the range 128..228; the header follows
   §3.3.
10. **VRChat custom types (CURRENT).** Whether the current client still registers
    `'d'` Vector2, `'e'` Vector4, and which Quaternion order it uses, is TODO
    (`docs/protocol/vrchat-photon.md` §1.1, HIST-2021 only).
11. **No real example bytes.** Every hex dump in `docs/protocol/photon-serialization.md`
    §7 is derived by hand from the rules, not captured, so the header has no example or
    `bit_cast` checks. TODO: add one from a capture.
