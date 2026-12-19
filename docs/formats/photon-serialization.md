# Photon value serialization (Protocol16 / Protocol18)

How a single Photon value (scalar, string, array, `Hashtable`, `Dictionary`,
custom type, or nested operation/event) is encoded as bytes, in both of Photon's
"GpBinary" serialization protocols: **Protocol16** (GpBinaryV16, big-endian, fixed
widths) and **Protocol18** (GpBinaryV18, little-endian, varints). VRChat uses
Protocol18 (`docs/protocol/vrchat-photon.md` §1); Protocol16 is implemented for
completeness and tests. This page sits between the transport and the message layer:
the eNet-style UDP commands that carry the bytes are in
[photon-transport.md](photon-transport.md); the `F3 <msgType>` envelope, the top-level
OperationRequest / OperationResponse / EventData / DisconnectMessage bodies, and every
Photon code enum (operation, parameter, event, return codes) are in
[photon-messages.md](photon-messages.md). VRChat payloads carried *inside* these values
are in [vrchat-events.md](vrchat-events.md) and [vrchat-movement.md](vrchat-movement.md).

## Conventions

- **Protocol16:** every multi-byte integer, float and double is **big-endian**. Lengths
  and counts are fixed-width signed `i16` (max 32767), except `byte[]` and the legacy
  `n` int[] which use `i32`. Negative counts are an error.
- **Protocol18:** every fixed-width multi-byte scalar (`i16`, `u16`, `f32`, `f64`,
  including their arrays) is **little-endian**. Lengths and counts are unsigned LEB128
  `varint` (no zigzag, max `u32`). `int` and `long` values are zigzag `varint` or one of
  the compact 1-/2-byte forms. The parameter-table count is a single `u8`.
- **Custom-type payloads** are opaque bytes; their inner byte order is set by the
  registered codec, not by the protocol. Every codec in `custom.rs` is **big-endian**
  in both protocols.
- Strings are UTF-8 with a byte-length prefix, no terminator. Invalid UTF-8 is an error.
- `f32`/`f64` are IEEE-754 bit patterns.
- No alignment or padding anywhere.
- **Notation:** enums and structures are C++ definitions compiled after
  [`include/format_prelude.hpp`](include/format_prelude.hpp). Byte order is in the type
  name (`bei16` = signed big-endian i16, `lef32` = little-endian f32); structs are
  packed; a member comment starting with a hex offset (`// 0x01`) and `// size: N` are
  checked with `static_assert`. Variable-size or conditional members are
  `VAR(type, name, count-or-condition)`; `varint` is unsigned LEB128 and
  `zigzag_varint` its zigzag form. Members after the first `VAR` give wire order only.
  Status: unmarked = confirmed; otherwise `[uncertain]` or `TODO` inline.
- A **typed** value is `u8 typeCode` + payload (`struct P16TypedValue` /
  `struct P18TypedValue`). An **untyped** value is the payload
  alone; it appears where a container header already fixed the type (array elements,
  fixed-type dictionary keys/values).

Protocol18 varint rules (`crates/photon-proto/src/protocol18.rs:102`):

- `varint` (unsigned LEB128): 7 bits per byte, least-significant group first, bit
  `0x80` = more bytes follow. Readers stop after 5 bytes for 32-bit values and 10 bytes
  for 64-bit values; overflow is an error.
- zigzag: `enc32(v) = (v << 1) ^ (v >> 31)`, `enc64(v) = (v << 1) ^ (v >> 63)`,
  `dec(u) = (u >> 1) ^ -(u & 1)`.
- Examples (from `crates/photon-proto/tests/vectors.rs:84`): 0 = `00`, 127 = `7F`,
  128 = `80 01`, 300 = `AC 02`, 16384 = `80 80 01`.

## Overview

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

Decoders bound every count by the bytes left in the input and cap container nesting at
`CodecOptions::max_depth` (default 64), see `crates/photon-proto/src/codec.rs:34`.

## Enums

### enum P16TypeCode
Source: `crates/photon-proto/src/protocol16.rs:19`.

ASCII-letter type codes. Payload widths are big-endian. "count16" = `bei16` count,
"len32" = `bei32` length.

```cpp
enum class P16TypeCode : u8 {
    Unknown           = 0,   // read as null. In a Dictionary header: "object" (each key/value typed). Never written as a value
    Null              = 42,  // '*' 0x2A. No payload. Also accepted as "object" in a Dictionary header; writers only emit 0 there
    Dictionary        = 68,  // 'D'. struct P16Dictionary
    StringArray       = 97,  // 'a'. struct P16StringArray
    Byte              = 98,  // 'b'. u8
    Custom            = 99,  // 'c'. struct P16Custom
    Double            = 100, // 'd'. f64 BE
    EventData         = 101, // 'e'. nested event, struct P16OperationRequestValue layout
    Float             = 102, // 'f'. f32 BE
    Hashtable         = 104, // 'h'. struct P16Hashtable
    Integer           = 105, // 'i'. i32 BE
    Short             = 107, // 'k'. i16 BE
    Long              = 108, // 'l'. i64 BE
    IntegerArray      = 110, // 'n'. legacy int[]: struct P16LegacyIntArray. Read only; writers use 'y' + 'i'
    Boolean           = 111, // 'o'. u8; reader: any non-zero is true; writer emits 0/1
    OperationResponse = 112, // 'p'. nested response, struct P16OperationResponseValue
    OperationRequest  = 113, // 'q'. nested request, struct P16OperationRequestValue
    String            = 115, // 's'. struct P16String
    ByteArray         = 120, // 'x'. struct P16ByteArray
    Array             = 121, // 'y'. typed array: struct P16TypedArray
    ObjectArray       = 122, // 'z'. struct P16ObjectArray
};
```

Any other byte is an error ("unknown type code").

### enum P18TypeCode
Source: `crates/photon-proto/src/protocol18.rs:20`.

Payload widths are little-endian. Typed array codes are `0x40 OR elementCode`
(`0x43` = `0x40 OR Byte`).

```cpp
enum class P18TypeCode : u8 {
    Unknown             = 0,    // only valid in a Dictionary header: "object" (each key/value typed). Not a value code
    Boolean             = 2,    // u8, non-zero = true. Writers use 27/28 when typed; 2 is written only as a fixed Dictionary value type
    Byte                = 3,    // u8. Typed writer uses 34 for 0
    Short               = 4,    // i16 LE. Typed writer uses 29 for 0
    Float               = 5,    // f32 LE
    Double              = 6,    // f64 LE
    String              = 7,    // struct P18String
    Null                = 8,    // no payload
    CompressedInt       = 9,    // zigzag varint (32-bit)
    CompressedLong      = 10,   // zigzag varint (64-bit)
    Int1                = 11,   // u8 b; value = +b
    Int1_               = 12,   // u8 b; value = -b
    Int2                = 13,   // u16 LE u; value = +u
    Int2_               = 14,   // u16 LE u; value = -u
    L1                  = 15,   // u8 b; long value = +b
    L1_                 = 16,   // u8 b; long value = -b
    L2                  = 17,   // u16 LE u; long value = +u
    L2_                 = 18,   // u16 LE u; long value = -u
    Custom              = 19,   // full custom form: struct P18Custom
    Dictionary          = 20,   // struct P18Dictionary
    Hashtable           = 21,   // struct P18Hashtable
    ObjectArray         = 23,   // struct P18ObjectArray
    OperationRequest    = 24,   // nested request, struct P18OperationRequestValue
    OperationResponse   = 25,   // nested response, struct P18OperationResponseValue
    EventData           = 26,   // nested event, struct P18OperationRequestValue layout
    BooleanFalse        = 27,   // no payload; false
    BooleanTrue         = 28,   // no payload; true
    ShortZero           = 29,   // no payload; (short)0
    IntZero             = 30,   // no payload; 0
    LongZero            = 31,   // no payload; 0L
    FloatZero           = 32,   // [uncertain] no payload; 0.0f. Always read; written only if compact_float_zero (default off)
    DoubleZero          = 33,   // [uncertain] no payload; 0.0. Same rule as FloatZero
    ByteZero            = 34,   // no payload; (byte)0
    Array               = 0x40, // 64. array of arrays: struct P18ArrayOfArrays
    BooleanArray        = 0x42, // 66. struct P18BooleanArray
    ByteArray           = 0x43, // 67. struct P18ByteArray
    ShortArray          = 0x44, // 68. struct P18FixedWidthArray, element i16 LE
    FloatArray          = 0x45, // 69. struct P18FixedWidthArray, element f32 LE
    DoubleArray         = 0x46, // 70. struct P18FixedWidthArray, element f64 LE
    StringArray         = 0x47, // 71. struct P18StringArray
    CompressedIntArray  = 0x49, // 73. struct P18CompressedIntArray, int[]
    CompressedLongArray = 0x4A, // 74. struct P18CompressedIntArray layout, long[]
    CustomTypeArray     = 0x53, // 83. struct P18CustomTypeArray
    DictionaryArray     = 0x54, // 84. struct P18DictionaryArray
    HashtableArray      = 0x55, // 85. struct P18HashtableArray
    CustomTypeSlim      = 0x80, // 128. [uncertain] first of the range 0x80..0xE4 (128..228): slim custom form,
                                // custom code = value - 128: struct P18CustomSlim. Writers emit 128..227
                                // (code < 100); readers accept up to max_slim_custom_type (default 228)
    CustomTypeSlimMax   = 0xE4, // 228. [uncertain] last slim code readers accept by default (see CustomTypeSlim)
};
```

Codes 1, 22, 35..63, 65, 72, 75..82, 86..127 and 229..255 are not defined; readers
return an error.

Typed `int` writer selection (`crates/photon-proto/src/protocol18.rs:780`; `long` uses
the same ranges with codes 31/15/17/16/18/10, `protocol18.rs:801`):

| Value range | Bytes written |
|---|---|
| 0 | `1E` |
| 1..255 | `0B b` |
| 256..65535 | `0D` + `u16` LE |
| -255..-1 | `0C` + `u8` of -v |
| -65535..-256 | `0E` + `u16` LE of -v |
| anything else | `09` + zigzag `varint` |

Other typed scalars: `byte` 0 = `22`, else `03 b`; `short` 0 = `1D`, else `04` + `i16`
LE; `bool` = `1C` / `1B`; `float` / `double` = `05` / `06` + LE bits (see FloatZero).
Readers accept every form above for the matching type, so round trips are canonical,
not byte-identical.

### enum PhotonCustomTypeCode
Source: `crates/photon-proto/src/custom.rs:281`.

The custom code carried by `struct P16Custom` / `struct P18Custom` /
`struct P18CustomSlim`. Registries: `CustomTypeRegistry::pun()` registers
W/V/Q(w,x,y,z)/P; `CustomTypeRegistry::vrchat_legacy()` registers V/Q(x,y,z,w)/P/d/e
(`crates/photon-proto/src/custom.rs:214`, `custom.rs:232`). The default `Codec` registry
is empty: every custom value then decodes as raw bytes. (VRChat's own view of these
codes is `enum VrcCustomTypeCode` in [vrchat-events.md](vrchat-events.md).)

```cpp
enum class PhotonCustomTypeCode : u8 {
    Player     = 80,  // 'P' 0x50. struct PhotonPlayer. PUN and HIST-2021 VRChat
    Quaternion = 81,  // 'Q' 0x51. [uncertain] struct PhotonQuaternion. Component order differs by registry:
                      // PUN w,x,y,z; HIST-2021 VRChat x,y,z,w
    Vector3    = 86,  // 'V' 0x56. struct PhotonVector3. PUN and HIST-2021 VRChat
    PunVector2 = 87,  // 'W' 0x57. struct PhotonVector2. PUN only
    VrcVector2 = 100, // 'd' 0x64. [uncertain] struct PhotonVector2. HIST-2021 VRChat; TODO whether the CURRENT
                      // client still registers it. Code >= 100, so P18 writes the full form 13 64 ...
    VrcVector4 = 101, // 'e' 0x65. [uncertain] struct PhotonVector4. HIST-2021 VRChat; CURRENT status TODO.
                      // P18 full form 13 65 ...
};
```

### enum PhotonSerializationProtocol
Source: `crates/photon-proto/src/codec.rs:14`.

In-memory Rust enum `Protocol` (no wire byte; the `u8` below is notional). The protocol
is announced by the two version bytes in the Init command (see
[photon-transport.md](photon-transport.md), `enum InitSerializationProtocol` there).

```cpp
enum class PhotonSerializationProtocol : u8 {
    Protocol16 = 0, // GpBinaryV16. Init version bytes 01 06
    Protocol18 = 1, // GpBinaryV18. Init version bytes 01 08. Crate default; VRChat uses this
};
```

## Structures

### struct P16TypedValue
Source: `crates/photon-proto/src/protocol16.rs:215`.

Notation helper for "typed value" in the structures below.

```cpp
struct P16TypedValue {
    P16TypeCode type_code; // 0x00
    VAR(u8, payload, "layout selected by type_code; see enum P16TypeCode");
};
```

### struct P16String
Source: `crates/photon-proto/src/protocol16.rs:210`.

Typed form: `73` + this.

```cpp
struct P16String {
    bei16 len;           // 0x00  byte length of the UTF-8 data, 0..32767. Negative = error
    VAR(utf8, text, len); // UTF-8 text, no terminator
};
```

### struct P16ByteArray
Source: `crates/photon-proto/src/protocol16.rs:271`.

Typed form: `78` + this.

```cpp
struct P16ByteArray {
    bei32 len;          // 0x00  byte count. Negative = error
    VAR(u8, data, len); // raw bytes
};
```

### struct P16LegacyIntArray
Source: `crates/photon-proto/src/protocol16.rs:263`.

Typed form: `6E` + this. Read only; the writer emits int[] as `struct P16TypedArray`
with element `'i'`. Test vector: `crates/photon-proto/tests/vectors.rs:271`.

```cpp
struct P16LegacyIntArray {
    bei32 count;              // 0x00  element count
    VAR(bei32, items, count); // BE ints
};
```

### struct P16StringArray
Source: `crates/photon-proto/src/protocol16.rs:247`.

Typed form: `61` + this. The reader also accepts `79 count 73 ...` (typed array of
`'s'`) as string[].

```cpp
struct P16StringArray {
    bei16 count;                  // 0x00  element count
    VAR(P16String, items, count); // untyped strings
};
```

### struct P16ObjectArray
Source: `crates/photon-proto/src/protocol16.rs:276`.

Typed form: `7A` + this.

```cpp
struct P16ObjectArray {
    bei16 count;                      // 0x00  element count
    VAR(P16TypedValue, items, count); // each element is enum P16TypeCode + payload
};
```

### struct P16Hashtable
Source: `crates/photon-proto/src/protocol16.rs:376`.

Typed form: `68` + this. Entry order is preserved (`Hashtable` is a `Vec`).

```cpp
struct P16Hashtable {
    bei16 count;                            // 0x00  entry count
    VAR(P16TypedValue, entries, 2 * count); // key, value, key, value, ...; both typed.
                                            // Entries whose key decodes to null are dropped on read
};
```

### struct P16Dictionary
Source: `crates/photon-proto/src/protocol16.rs:239`.

Typed form: `44` + this. Allowed header types (reader and writer): 0, 0x2A (read only),
`o b k i l f d s x a z h c`. `'D'` and `'y'` are rejected (Protocol16 cannot nest
Dictionary or arrays directly; nest through object). Writers reject a null key.

```cpp
struct P16Dictionary {
    P16TypeCode key_type;   // 0x00  0 or 0x2A = object (keys typed)
    P16TypeCode value_type; // 0x01  0 or 0x2A = object (values typed)
    bei16 count;            // 0x02  entry count
    VAR(u8, entries, "count x (key, value)"); // each key/value is typed (P16TypedValue) if its header
                                              // type is object, else the untyped payload of that type.
                                              // Null-key entries are dropped on read
};
```

### struct P16TypedArray
Source: `crates/photon-proto/src/protocol16.rs:290`.

Typed form: `79` + this. Test vectors: `crates/photon-proto/tests/vectors.rs:287`,
`vectors.rs:293`. Element payloads by `element_type`:

- `'b'`: `count` bytes (byte[]); `'o'`: `count` bytes, non-zero = true (bool[]).
- `'k'`, `'i'`, `'l'`, `'f'`, `'d'`: `count` x `i16`/`i32`/`i64`/`f32`/`f64` BE.
  `'i'` is how the writer encodes int[].
- `'s'`: `count` x `struct P16String` (read as string[]).
- `'h'`: `count` x `struct P16Hashtable` (Hashtable[]).
- `'c'`: `count` x (`i16 len`, `bytes[len]`) for the one custom code in the header.
- `'D'`: `count` x (`i16 entryCount`, entries) sharing the one header (Dictionary[]).
- `'a'`, `'z'`, `'x'`, `'y'`: array of arrays; each element is the untyped payload of
  that code (`'y'` elements repeat count + element type, without the leading `79`).
  An empty array of arrays is written with element type `'z'`.

```cpp
struct P16TypedArray {
    bei16 count;              // 0x00  element count
    P16TypeCode element_type; // 0x02  type of every element
    VAR(PhotonCustomTypeCode, custom_code, "only if element_type == 'c'");
    VAR(P16TypeCode, key_type, "only if element_type == 'D'");
    VAR(P16TypeCode, value_type, "only if element_type == 'D'");
    VAR(u8, items, "count x untyped payload of element_type; see list above");
};
```

### struct P16Custom
Source: `crates/photon-proto/src/protocol16.rs:252`.

Typed form: `63` + this. Untyped (fixed Dictionary type `'c'`): same layout.

```cpp
struct P16Custom {
    PhotonCustomTypeCode custom_code; // 0x00
    bei16 len;                        // 0x01  payload length
    VAR(u8, payload, len);            // decoded by the registered codec, else kept raw
};
```

### struct P16ParameterTable
Source: `crates/photon-proto/src/protocol16.rs:425`.

Parameter codes: [photon-messages.md](photon-messages.md).

```cpp
struct P16ParameterTable {
    bei16 count; // 0x00  parameter count; empty = 00 00
    VAR(u8, params, "count x (u8 parameter code, P16TypedValue value)");
};
```

### struct P16OperationRequestValue
Source: `crates/photon-proto/src/protocol16.rs:447`.

Nested value form: `71` (request) or `65` (EventData, `protocol16.rs:463`) + this.
Identical to the top-level body in [photon-messages.md](photon-messages.md).

```cpp
struct P16OperationRequestValue {
    u8 code;                            // 0x00  operation code ('q') or event code ('e')
    VAR(P16ParameterTable, params);     // parameters
};
```

### struct P16OperationResponseValue
Source: `crates/photon-proto/src/protocol16.rs:454`.

Nested value form: `70` + this. Test vector: `crates/photon-proto/tests/vectors.rs:303`.

```cpp
struct P16OperationResponseValue {
    u8    code;        // 0x00  operation code answered
    bei16 return_code; // 0x01  0 = Ok
    VAR(P16TypedValue, debug_message); // 2A (null) or 73 + P16String.
                                       // Writer emits 2A for null AND empty string
    VAR(P16ParameterTable, params);    // parameters
};
```

### struct P18TypedValue
Source: `crates/photon-proto/src/protocol18.rs:338`.

Notation helper for "typed value" in the structures below.

```cpp
struct P18TypedValue {
    P18TypeCode type_code; // 0x00
    VAR(u8, payload, "layout selected by type_code; see enum P18TypeCode");
};
```

### struct P18String
Source: `crates/photon-proto/src/protocol18.rs:332`.

Typed form: `07` + this. Test vector: `crates/photon-proto/tests/vectors.rs:77`.

```cpp
struct P18String {
    VAR(varint, len);      // byte length, unsigned, not zigzag
    VAR(utf8, text, len);  // UTF-8 text
};
```

### struct P18ByteArray
Source: `crates/photon-proto/src/protocol18.rs:420`.

Typed form: `43` + this. Test vector: `crates/photon-proto/tests/vectors.rs:164`.

```cpp
struct P18ByteArray {
    VAR(varint, len);    // byte count
    VAR(u8, data, len);  // raw bytes
};
```

### struct P18BooleanArray
Source: `crates/photon-proto/src/protocol18.rs:415`.

Typed form: `42` + this. Test vector: `crates/photon-proto/tests/vectors.rs:170`.

```cpp
struct P18BooleanArray {
    VAR(varint, count);                   // number of booleans
    VAR(u8, bits, (count + 7) / 8);       // element i = byte i/8, bit 1 << (i%8) (LSB first).
                                          // Unused high bits of the last byte are written 0, ignored on read
};
```

### struct P18FixedWidthArray
Source: `crates/photon-proto/src/protocol18.rs:424`.

```cpp
struct P18FixedWidthArray {
    VAR(varint, count);                   // element count
    VAR(lei16, items, "count, if 44 short[]");
    VAR(lef32, items, "count, if 45 float[]");
    VAR(lef64, items, "count, if 46 double[]");
};
```

### struct P18CompressedIntArray
Source: `crates/photon-proto/src/protocol18.rs:440`.

Test vector: `crates/photon-proto/tests/vectors.rs:163`.

```cpp
struct P18CompressedIntArray {
    VAR(varint, count);                       // element count
    VAR(zigzag_varint, items, count);         // 32-bit for 49 int[], 64-bit for 4A long[]
                                              // (protocol18.rs:444). No Int1/Int2 compact forms inside arrays
};
```

### struct P18StringArray
Source: `crates/photon-proto/src/protocol18.rs:436`.

Typed form: `47` + this.

```cpp
struct P18StringArray {
    VAR(varint, count);           // element count
    VAR(P18String, items, count); // untyped strings
};
```

### struct P18ObjectArray
Source: `crates/photon-proto/src/protocol18.rs:388`.

Typed form: `17` + this.

```cpp
struct P18ObjectArray {
    VAR(varint, count);               // element count
    VAR(P18TypedValue, items, count); // each element is enum P18TypeCode + payload
};
```

### struct P18ArrayOfArrays
Source: `crates/photon-proto/src/protocol18.rs:407`.

Typed form: `40` + this. Same layout as `struct P18ObjectArray`; the reader does not
check that elements are arrays.

```cpp
struct P18ArrayOfArrays {
    VAR(varint, count);               // element count
    VAR(P18TypedValue, items, count); // each element is a typed value (normally an array)
};
```

### struct P18Hashtable
Source: `crates/photon-proto/src/protocol18.rs:495`.

Typed form: `15` + this. Test vector: `crates/photon-proto/tests/vectors.rs:172`.

```cpp
struct P18Hashtable {
    VAR(varint, count);                     // entry count
    VAR(P18TypedValue, entries, 2 * count); // key, value, key, value, ...; both typed.
                                            // Null-key entries are dropped on read
};
```

### struct P18HashtableArray
Source: `crates/photon-proto/src/protocol18.rs:469`.

Typed form: `55` + this.

```cpp
struct P18HashtableArray {
    VAR(varint, count);              // number of tables
    VAR(P18Hashtable, items, count); // untyped Hashtable bodies
};
```

### struct P18DictionaryHeader
Source: `crates/photon-proto/src/protocol18.rs:515`.

2 bytes, or more when nested. Key types (reader accepts all; writer emits the first code
of each): byte `03`/`22`, short `04`/`1D`, float `05`/`20`, double `06`/`21`, string
`07`, int `09`/`0B`/`0C`/`0D`/`0E`/`1E`, long `0A`/`0F`/`10`/`11`/`12`/`1F`. Bool is not
a valid key type.

Value types: every key type plus bool `02`/`1B`/`1C` (writer `02`), custom `13` or
slim `80..max_slim`, `15`, `17`, `42`, `43`, `44`, `45`, `46`, `47`, `49`, `4A`, `53`,
`54`, `55`, and `14` (nested). `40` (array of arrays) is rejected (see Open questions).
A header whose key **and** value types both have zero-width payloads (`1B`..`22`) is
rejected as a resource-exhaustion guard. Test vector:
`crates/photon-proto/tests/vectors.rs:339`.

```cpp
struct P18DictionaryHeader {
    P18TypeCode key_type;   // 0x00  0 = object, or a key type (above)
    P18TypeCode value_type; // 0x01  0 = object, or a value type (above); 0x14 = nested header follows
    VAR(P18DictionaryHeader, nested, "only if value_type == 0x14; recursive");
};
```

### struct P18Dictionary
Source: `crates/photon-proto/src/protocol18.rs:383`.

Typed form: `14` + this. Test vectors: `crates/photon-proto/tests/vectors.rs:183`,
`crates/photon-proto/tests/review.rs:14`. Untyped payloads
(`crates/photon-proto/src/protocol18.rs:883`):

| Header type | Untyped payload |
|---|---|
| bool `02` | `u8` 0/1 |
| byte `03` | `u8` |
| short `04` | `i16` LE |
| int `09`, long `0A` | zigzag `varint` (no compact forms) |
| float `05`, double `06` | `f32` / `f64` LE |
| zero codes `1B`..`22` | nothing (value is the constant) |
| `0B`..`12` | same payload as the typed compact form |
| custom `13` | `u8` code + `varint` len + bytes |
| slim `80+c` | `varint` len + bytes (code is implied) |
| `14` (nested) | a full `struct P18Dictionary` **including its own header**; must equal the nested header declared by the outer one |
| any container | its body without the type byte |

```cpp
struct P18Dictionary {
    VAR(P18DictionaryHeader, header); // key/value types
    VAR(varint, count);               // entry count
    VAR(u8, entries, "count x (key, value)"); // typed (P18TypedValue) if the header type is 0, else
                                              // untyped (table above). Null-key entries dropped on
                                              // read; writer rejects null keys
};
```

### struct P18DictionaryArray
Source: `crates/photon-proto/src/protocol18.rs:456`.

Typed form: `54` + this. Header comes **before** the count.

```cpp
struct P18DictionaryArray {
    VAR(P18DictionaryHeader, header); // shared by every dictionary
    VAR(varint, count);               // number of dictionaries
    VAR(u8, items, "count x (varint entry count, entries as in P18Dictionary)");
};
```

### struct P18Custom
Source: `crates/photon-proto/src/protocol18.rs:379`.

Typed form: `13` + this. The writer uses it for codes >= 100; readers accept it for
any code. Test vector: `crates/photon-proto/tests/vectors.rs:193`.

```cpp
struct P18Custom {
    PhotonCustomTypeCode custom_code; // 0x00
    VAR(varint, len);                 // payload length
    VAR(u8, payload, len);            // decoded by the registered codec, else raw
};
```

### struct P18CustomSlim
Source: `crates/photon-proto/src/protocol18.rs:477`.

Test vectors: `crates/photon-proto/tests/vectors.rs:173`, `vectors.rs:199`.

```cpp
struct P18CustomSlim {
    u8 type_code;          // 0x00  0x80 + custom_code; written for custom codes 0..99
    VAR(varint, len);      // payload length
    VAR(u8, payload, len); // custom payload
};
```

### struct P18CustomTypeArray
Source: `crates/photon-proto/src/protocol18.rs:448`.

Typed form: `53` + this. Test vector: `crates/photon-proto/tests/vectors.rs:211`.

```cpp
struct P18CustomTypeArray {
    VAR(varint, count);                            // element count
    VAR(PhotonCustomTypeCode, custom_code);        // shared by every element
    VAR(u8, items, "count x (varint len, u8 payload[len])");
};
```

### struct P18ParameterTable
Source: `crates/photon-proto/src/protocol18.rs:593`.

Parameter codes: [photon-messages.md](photon-messages.md).

```cpp
struct P18ParameterTable {
    u8 count; // 0x00  parameter count (max 255; writer errors above); empty = 00
    VAR(u8, params, "count x (u8 parameter code, P18TypedValue value)");
};
```

### struct P18OperationRequestValue
Source: `crates/photon-proto/src/protocol18.rs:615`.

Nested value form: `18` (request) or `1A` (EventData, `protocol18.rs:631`) + this.

```cpp
struct P18OperationRequestValue {
    u8 code;                        // 0x00  operation code (18) or event code (1A)
    VAR(P18ParameterTable, params); // parameters
};
```

### struct P18OperationResponseValue
Source: `crates/photon-proto/src/protocol18.rs:622`.

Nested value form: `19` + this. Test vector: `crates/photon-proto/tests/vectors.rs:223`.

```cpp
struct P18OperationResponseValue {
    u8    code;        // 0x00  operation code answered
    lei16 return_code; // 0x01  LITTLE-endian; 0 = Ok (byte order disputed by another doc, see Open questions 1)
    VAR(P18TypedValue, debug_message); // 08 (null) or 07 + P18String. Writer emits 08 only for None;
                                       // an empty string is 07 00
    VAR(P18ParameterTable, params);    // parameters
};
```

### struct PhotonVector2
Source: `crates/photon-proto/src/custom.rs:315`.

Custom code `'W'` (PUN) or `'d'` (HIST-2021 VRChat). Any other length is an error.

```cpp
struct PhotonVector2 { // size: 8
    bef32 x; // 0x00
    bef32 y; // 0x04
};
```

### struct PhotonVector3
Source: `crates/photon-proto/src/custom.rs:334`.

Custom code `'V'`. Test: `crates/photon-proto/src/custom.rs:485`.

```cpp
struct PhotonVector3 { // size: 12
    bef32 x; // 0x00
    bef32 y; // 0x04
    bef32 z; // 0x08
};
```

### struct PhotonVector4
Source: `crates/photon-proto/src/custom.rs:355`.

Custom code `'e'` (HIST-2021 VRChat only). [uncertain]: CURRENT use is TODO.

```cpp
struct PhotonVector4 { // size: 16  [uncertain] CURRENT use TODO
    bef32 x; // 0x00
    bef32 y; // 0x04
    bef32 z; // 0x08
    bef32 w; // 0x0C
};
```

### struct PhotonQuaternion
Source: `crates/photon-proto/src/custom.rs:378`.

Custom code `'Q'`. Order is chosen by `QuaternionCodec`
(`crates/photon-proto/src/custom.rs:412`). [uncertain]: which order the CURRENT VRChat
client uses is TODO.

```cpp
struct PhotonQuaternion { // size: 16  [uncertain] component order, see above
    bef32 c0; // 0x00  PUN (Wxyz, default): w. HIST-2021 VRChat (Xyzw): x
    bef32 c1; // 0x04  x / y
    bef32 c2; // 0x08  y / z
    bef32 c3; // 0x0C  z / w
};
```

### struct PhotonPlayer
Source: `crates/photon-proto/src/custom.rs:461`.

Custom code `'P'`. Test vector: `crates/photon-proto/tests/vectors.rs:211`.

```cpp
struct PhotonPlayer { // size: 4
    bei32 actor_number; // 0x00  Photon actor number
};
```

## Worked example

All dumps are `#[test]` vectors that encode and decode exactly
(`cargo test -p photon-proto --test vectors`, passing on this branch).

**Protocol18 Hashtable `{(byte)255: "bob"}`** —
`crates/photon-proto/tests/vectors.rs:172`:

```
15 01 03 FF 07 03 62 6F 62
```

| Bytes | Field | Meaning |
|---|---|---|
| `15` | type code | Hashtable (21) |
| `01` | `count` (varint) | 1 entry |
| `03 FF` | key, typed | Byte 255 (not 0, so `03` + byte, not `22`) |
| `07` | value type | String |
| `03` | `len` (varint) | 3 bytes |
| `62 6F 62` | `text` | "bob" |

**Protocol18 `Dictionary<string,int> {"a": 1}`** —
`crates/photon-proto/tests/vectors.rs:183`:

```
14 07 09 01 01 61 02
```

| Bytes | Field | Meaning |
|---|---|---|
| `14` | type code | Dictionary (20) |
| `07` | `key_type` | String, so keys are untyped |
| `09` | `value_type` | CompressedInt, so values are untyped zigzag varints |
| `01` | `count` | 1 entry |
| `01 61` | key | untyped string, len 1, "a" |
| `02` | value | zigzag(1) = 2 (no `0B` compact form when untyped) |

**Protocol18 PUN Vector3(1, 2, 3)** — `crates/photon-proto/tests/vectors.rs:173`:

```
D6 0C 3F 80 00 00 40 00 00 00 40 40 00 00
```

| Bytes | Field | Meaning |
|---|---|---|
| `D6` | `type_code` | CustomTypeSlim, 0xD6 - 0x80 = 0x56 = `'V'` `struct PhotonVector3` |
| `0C` | `len` (varint) | 12 bytes |
| `3F 80 00 00` | `x` | 1.0, **big-endian** (custom payload) |
| `40 00 00 00` | `y` | 2.0 BE |
| `40 40 00 00` | `z` | 3.0 BE |

**Protocol16 `Dictionary<string,int> {"a": 1}`** —
`crates/photon-proto/tests/vectors.rs:257`:

```
44 73 69 00 01 00 01 61 00 00 00 01
```

| Bytes | Field | Meaning |
|---|---|---|
| `44` | type code | `'D'` Dictionary |
| `73` | `key_type` | `'s'` String, keys untyped |
| `69` | `value_type` | `'i'` Integer, values untyped |
| `00 01` | `count` (i16 BE) | 1 entry |
| `00 01 61` | key | i16 len 1, "a" |
| `00 00 00 01` | value | i32 BE 1 |

**Protocol16 PUN Vector3(1, 2, 3)** — `crates/photon-proto/tests/vectors.rs:262`:

```
63 56 00 0C 3F 80 00 00 40 00 00 00 40 40 00 00
```

| Bytes | Field | Meaning |
|---|---|---|
| `63` | type code | `'c'` Custom |
| `56` | `custom_code` | `'V'` `struct PhotonVector3` |
| `00 0C` | `len` (i16 BE) | 12 bytes |
| `3F 80 00 00 ...` | payload | x, y, z = 1.0, 2.0, 3.0, f32 BE (same bytes as in P18) |

## Implementation map

| Item | Path |
|---|---|
| `enum P16TypeCode` | `crates/photon-proto/src/protocol16.rs:19` |
| P16 dictionary header type check | `crates/photon-proto/src/protocol16.rs:51` |
| P16 value to type code (writer) | `crates/photon-proto/src/protocol16.rs:105` |
| P16 reader / writer | `crates/photon-proto/src/protocol16.rs:142`, `protocol16.rs:509` |
| `enum P18TypeCode` | `crates/photon-proto/src/protocol18.rs:20` |
| `Protocol18Options` (FloatZero, slim bound, disconnect endianness) | `crates/photon-proto/src/protocol18.rs:73` |
| P18 varint / zigzag | `crates/photon-proto/src/protocol18.rs:102`..`144` |
| P18 dictionary key/value type tables | `crates/photon-proto/src/protocol18.rs:172`, `protocol18.rs:208` |
| P18 reader / writer | `crates/photon-proto/src/protocol18.rs:260`, `protocol18.rs:683` |
| P18 compact int / long writer | `crates/photon-proto/src/protocol18.rs:780`, `protocol18.rs:801` |
| P18 untyped writer | `crates/photon-proto/src/protocol18.rs:883` |
| `Value` model | `crates/photon-proto/src/value.rs:15` |
| `ValueType` (declared dictionary types) | `crates/photon-proto/src/value.rs:156` |
| `Hashtable`, `Dictionary`, `DictionaryArray`, `CustomArray` | `crates/photon-proto/src/value.rs:261`, `:350`, `:415`, `:426` |
| `enum PhotonCustomTypeCode` / registries | `crates/photon-proto/src/custom.rs:281`, `custom.rs:214`, `custom.rs:232` |
| `PhotonVector2` / `PhotonVector3` / `PhotonVector4` / `PhotonQuaternion` / `PhotonPlayer` | `crates/photon-proto/src/custom.rs:315`, `:334`, `:355`, `:378`, `:461` |
| `enum PhotonSerializationProtocol` (`Protocol`), `Codec`, `CodecOptions` | `crates/photon-proto/src/codec.rs:14`, `:53`, `:34` |
| Count bounding | `crates/photon-proto/src/cursor.rs:61` |
| Test vectors | `crates/photon-proto/tests/vectors.rs`, `crates/photon-proto/tests/review.rs` |
| Hex decoder example | `crates/photon-proto/examples/decodehex.rs` |

## Open questions

1. **P18 OperationResponse `return_code` byte order.** The code reads and writes it LE
   (`crates/photon-proto/src/protocol18.rs:625`, `:1098`), consistent with
   `docs/protocol/photon-serialization.md` §3.8. `docs/protocol/photon-codes-reference.md`
   §2 says `i16 BE`. Code wins here; every captured response cited so far has return code
   0, which does not distinguish. TODO: confirm with a non-zero return code capture
   (e.g. the failing op226 with 32752).
2. **P18 DisconnectMessage code byte order.** Default LE; `disconnect_code_big_endian`
   switches to BE (`crates/photon-proto/src/protocol18.rs:86`). Only source (SE-P18)
   reads BE. Uncertain; see [photon-messages.md](photon-messages.md).
3. **FloatZero / DoubleZero (32 / 33) on write.** Readers accept them; the writer emits
   them only with `compact_float_zero` (default off). Whether the official library emits
   them is uncertain.
4. **Slim custom upper bound 228 vs 227.** Writers only produce 128..227; readers accept
   up to `max_slim_custom_type` = 228 by default. Uncertain (doc §3.3).
5. **P18 array-of-array Dictionary value headers (`40 ...`).** The code rejects `0x40`
   as a dictionary value type (`crates/photon-proto/src/protocol18.rs:232`) because the
   two public sources disagree (doc §3.6). TODO: verify against the official DLL.
6. **P16 dynamic marker `0x2A` in Dictionary[] headers.** The code accepts 0 and 0x2A
   everywhere (`crates/photon-proto/src/protocol16.rs:45`); the SE-P16 reference treats
   only 0 as dynamic in DictionaryArray. Deliberate leniency; writers emit 0.
7. **Debug message empty-string asymmetry.** P16 writes `Some("")` as null (`2A`),
   P18 writes it as `07 00`, so a P16 round trip turns `Some("")` into `None`. Matches
   doc §2.5 for P16; P18 behaviour for empty strings is not specified in the doc.
8. **Null Hashtable keys.** `Hashtable::insert` accepts a `Null` key and both writers
   emit it, but both readers drop null-key entries
   (`crates/photon-proto/src/protocol16.rs:384`, `protocol18.rs:503`). Not a wire bug
   (matches SE-P16), but encode-then-decode is lossy for such tables.
9. **`photon-codes-reference.md` §3 lists only `128 CustomTypeSlim`.** The code (and
   `photon-serialization.md` §3.3) treat it as the range 128..228; this page follows the
   code.
10. **VRChat custom types (CURRENT).** Whether the current client still registers
    `'d'` Vector2, `'e'` Vector4, and which Quaternion order it uses, is TODO
    (`docs/protocol/vrchat-photon.md` §1.1, HIST-2021 only).
11. **`docs/formats/README.md` index** is not updated by this page; add an entry when
    the index exists.
