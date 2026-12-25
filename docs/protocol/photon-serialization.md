# Photon serialization (Protocol16 / Protocol18) and the Realtime/LoadBalancing operation layer

Status: research spec, written from public open-source code and then checked against the Photon client 5.1.17.0 in the VRChat 2026.4.1 build (iOS). Nothing here was taken from live traffic, and no Photon or VRChat server was contacted.

Scope: the byte layout of Photon's two "GpBinary" serialization protocols, the message envelope that carries OperationRequest, OperationResponse and EventData, and the Photon Realtime (LoadBalancing) layer built on top: the connection flow, operation, parameter, event and error codes, and AuthenticationValues and RaiseEventOptions encoding. The ENet-style UDP transport (headers, commands, acks, fragments, CRC, encryption) is **out of scope** and belongs in a separate transport doc. VRChat-specific event codes and payloads are also out of scope.

## Confidence tags

Every claim has a tag:

- `[confirmed: KEY]` means the claim was read directly in source code. KEY points to a URL in [Sources](#sources). Where two or more independent implementations agree, all of them are listed.
- `[disasm 2026.4.1: Method @0xRVA]` means the claim was read in the machine code of that VRChat build. Where it disagrees with an open-source reimplementation, it wins.
- `[uncertain]` means the claim is inferred, the sources disagree, or no source was found.
- `TODO` marks a known gap and says what is missing.

Hex dumps marked **derived** were built by hand (with a small script) from the rules below. No source supplied them, so treat them as self-consistency checks, not ground truth. None of the sources read contained hex test vectors for these encodings.

---

## 1. The two protocols at a glance

| | Protocol16 ("GpBinaryV16") | Protocol18 ("GpBinaryV18") |
|---|---|---|
| `SerializationProtocol` enum value | `GpBinaryV16 = 0` | `GpBinaryV18 = 1` | 
| Version bytes (sent in Init) | `01 06` | `01 08` |
| Multi-byte scalar endianness | **big-endian** | **little-endian** |
| Lengths/counts | fixed: i16 BE (byte[] uses i32 BE) | unsigned LEB128 varint ("compressed uint32") |
| int / long | fixed 4 / 8 bytes BE | zig-zag varint, plus compact 1- and 2-byte forms |
| Parameter-table count | i16 BE | **1 byte** |
| Type-code space | ASCII letters (`'i'`=0x69, `'s'`=0x73, ...) | small integers 2..34, arrays 0x40\|x, slim custom 0x80+code |

Sources for the table: enum `[confirmed: DLL]`. Version bytes `[confirmed: SE-P16, SE-P18]`. P16 big-endian `[confirmed: SE-P16, R-P16]`. P18 little-endian `[confirmed: T-P18, K-P18, R-P18]` (see the endianness note in 3.1). P18 parameter count is 1 byte `[confirmed: T-P18, SE-P18, R-P18]`.

---

## 2. Protocol16 (GpBinary v1.6)

All multi-byte numbers are **big-endian** (network order) `[confirmed: SE-P16, R-P16]`. Floats and doubles are IEEE-754 bit patterns, byte-reversed on little-endian hosts so the wire order is BE `[confirmed: SE-P16]`.

### 2.1 Type codes

`[confirmed: DLL (Protocol16.GpType enum), SE-P16]`

| Code | Hex | ASCII | Type | Payload after the type byte |
|---:|---|---|---|---|
| 0 | 0x00 | - | Unknown | Read as null; also the "dynamic type" marker in Dictionary headers |
| 42 | 0x2A | `*` | Null | none |
| 68 | 0x44 | `D` | Dictionary<K,V> | see 2.4 |
| 97 | 0x61 | `a` | string[] | i16 count, then count × (i16 len + UTF-8) |
| 98 | 0x62 | `b` | byte (u8) | 1 byte |
| 99 | 0x63 | `c` | Custom | u8 customCode, i16 len, len bytes |
| 100 | 0x64 | `d` | double | 8 bytes BE |
| 101 | 0x65 | `e` | EventData | u8 code + ParameterTable |
| 102 | 0x66 | `f` | float | 4 bytes BE |
| 104 | 0x68 | `h` | Hashtable | i16 count, count × (typed key, typed value) |
| 105 | 0x69 | `i` | int (i32) | 4 bytes BE |
| 107 | 0x6B | `k` | short (i16) | 2 bytes BE |
| 108 | 0x6C | `l` | long (i64) | 8 bytes BE |
| 110 | 0x6E | `n` | int[] (legacy) | **i32** count, count × i32 BE (read only; writers use `y`+`i`, see 2.3) |
| 111 | 0x6F | `o` | bool | 1 byte; reader treats `> 0` as true, writer emits 0/1 |
| 112 | 0x70 | `p` | OperationResponse | see 2.5 |
| 113 | 0x71 | `q` | OperationRequest | see 2.5 |
| 115 | 0x73 | `s` | string | i16 byte-length (max 32767), UTF-8 bytes, no NUL |
| 120 | 0x78 | `x` | byte[] | **i32** length BE, then bytes |
| 121 | 0x79 | `y` | Array (typed) | see 2.3 |
| 122 | 0x7A | `z` | object[] | i16 count, count × typed value |

Notes:
- The reader treats both 0 and 42 as null `[confirmed: SE-P16]`.
- An empty string has length 0 and no bytes. A negative length is an error `[confirmed: SE-P16]`.
- There is no native ushort, sbyte, uint, ulong or char. Unknown CLR types fall back to registered custom types, otherwise serialization throws `[confirmed: SE-P16]`.
- `object[]` and `List<object>` both serialize as `z`. An `int[]` is written with the optimized `y` + `i` form `[confirmed: SE-P16]`.

### 2.2 Value encoding rules

- A "typed" value is the type byte followed by the payload. An "untyped" value is the payload alone, used where the type is already known (array elements, dictionaries with a fixed key or value type, OperationResponse fields) `[confirmed: SE-P16]`.
- Writers emit `null` as `2A` when typed. An untyped null writes nothing, and dictionaries with a fixed type reject null `[confirmed: SE-P16]`.

### 2.3 Typed arrays (`y` = 0x79)

Layout: `79 | i16 count | u8 elementType | elements...` `[confirmed: SE-P16]`

What the elements look like depends on `elementType`:
- A simple type (`b k i l f d o s h z ...`) means count × untyped element. For example, a bool[] is count × 1 byte and a string[] is count × (i16 len + bytes) `[confirmed: SE-P16]`.
- `i` (0x69) uses the same untyped i32 BE path. The writer's optimized int[] form is `79 count 69 <count×4 bytes>` `[confirmed: SE-P16]`.
- `x` (0x78), meaning byte[][], is count × (i32 len + bytes) `[confirmed: SE-P16]`.
- `y` (0x79), a nested array, is count × (i16 count + u8 type + elements), recursively and without repeating the leading `y` `[confirmed: SE-P16]`.
- `c` (0x63), a custom-type array, is `u8 customCode`, then count × (i16 len + len bytes) `[confirmed: SE-P16]`.
- `D` (0x44), a Dictionary array, is a dictionary header (key type, value type) once, then count × (i16 entryCount + entries) `[confirmed: SE-P16]`.

### 2.4 Dictionary (`D` = 0x44)

Layout: `44 | u8 keyType | u8 valueType | i16 count | count × (key, value)` `[confirmed: SE-P16]`

- A keyType or valueType of `0x00` (or `0x2A`) means "object": each key or value then carries its own type byte. Otherwise keys and values are written untyped `[confirmed: SE-P16]`.
- Caveat: SE-P16's DictionaryArray reader (`y` + `D`) treats only `0x00` as dynamic (it tests `keyTypeCode > 0`), so a `0x2A` there would be misread. Writers only emit `0x00` `[confirmed: SE-P16]`. The official reader does the same `[disasm 2026.4.1: DeserializeDictionaryArray @0xA3EBA48]`.
- The Protocol16 reader **rejects** `D` or `y` as the key or value type ("protocol 1.6 does not support nesting Dictionary or Arrays into Dictionary keys/values"). The writer can still emit a nested dictionary header when the value type is a Dictionary, so in practice nest only through `object` (0) `[confirmed: SE-P16]`.
- Entries whose key deserializes to null are skipped `[confirmed: SE-P16]`.

### 2.5 OperationRequest / OperationResponse / EventData bodies (P16)

The ParameterTable is `i16 count | count × (u8 key, typed value)` `[confirmed: SE-P16, R-P16]`. An empty or null table is `00 00` `[confirmed: SE-P16]`.

| Message | Body layout (no leading type byte at top level) |
|---|---|
| OperationRequest | `u8 opCode` + ParameterTable `[confirmed: SE-P16]` |
| OperationResponse | `u8 opCode` + `i16 returnCode BE` + typed debugMessage (`2A` if null or empty, else `73 len utf8`) + ParameterTable `[confirmed: SE-P16, R-P16]` |
| EventData | `u8 eventCode` + ParameterTable `[confirmed: SE-P16]` |
| DisconnectMessage | `i16 code` + typed debugMessage + ParameterTable `[confirmed: SE-P16]` |

When nested as a value, these take the type bytes `q` (0x71), `p` (0x70) and `e` (0x65) `[confirmed: SE-P16]`. (Note: when the debug message is non-empty, the ServerEmus *writer* omits the `0x73` type byte, but its own reader and RecToon's reader both expect a typed value. Implement it typed `[confirmed: R-P16]`. The official P16 writer has the same omission and the official reader expects a typed value `[disasm 2026.4.1: SerializeOperationResponse @0xA3E6F10, DeserializeOperationResponse @0xA3E7154]`. It does no harm there because a client never sends responses.)

### 2.6 Custom types (P16)

Layout: `63 | u8 customCode | i16 length BE | length bytes` `[confirmed: SE-P16]`. If the code isn't registered, the reader returns the raw bytes `[confirmed: SE-P16]`.

---

## 3. Protocol18 (GpBinary v1.8)

### 3.1 Endianness

Fixed-width short, ushort (the Int2/Long2 payloads), float and double, including their arrays, are **little-endian** `[confirmed: T-P18, K-P18, R-P18]` `[disasm 2026.4.1: ReadInt16 @0xA3ECC6C, WriteInt16 @0xA3EC1C4, ReadUShort @0xA3EF144]`.

> Conflict: ServerEmus/Plugin.Photon (and its ancestor FakePhoton) write P18 shorts, ushorts, floats and doubles through `*Big` helpers, and those helpers really do byte-reverse (`BinaryPrimitives.ReverseEndianness` / `WriteSingleBigEndian`) `[confirmed: SE-EXT]`. Neither project is self-consistent. SE-P18 reads scalar float and double with plain `ReadSingle`/`ReadDouble` (LE), but reads shorts, ushorts and short/float/double arrays BE `[confirmed: SE-P18]`. FakePhoton likewise reads scalar floats LE and float arrays BE. Three independent implementations that parse or serve real Photon clients (two Albion Online traffic parsers and one Rec Room server emulator) all use LE. **Use LE.**

Custom-type *payloads* are opaque bytes, so their inner endianness is whatever the registered serializer chooses. PUN's Vector2/3, Quaternion and Player serializers use `Protocol.Serialize(float|int)`, which is **big-endian** even when they're carried inside Protocol18 (see 5) `[confirmed: PUN-CT, FP-PROTO, SE-PROTO]`.

### 3.2 Varints and zig-zag

- **Compressed uint32/uint64:** unsigned LEB128. Each byte carries 7 bits, least significant group first, and bit 0x80 means "more bytes follow". Writers loop `while v > 0x7F { out(v & 0x7F | 0x80); v >>= 7 } out(v)` `[confirmed: SE-P18, T-P18]`. Readers stop after 5 bytes for 32-bit values (shift 35) and 10 bytes for 64-bit values (shift 70) `[confirmed: T-P18]`.
- **Zig-zag:** `enc32(v) = (v << 1) ^ (v >> 31)`, `enc64(v) = (v << 1) ^ (v >> 63)`, `dec(u) = (u >> 1) ^ -(u & 1)` `[confirmed: SE-P18, T-P18]`.
- Every length and count (string, byte[], arrays, Hashtable, Dictionary, object[], custom length) is a compressed **uint32 without zig-zag** `[confirmed: T-P18, SE-P18]`. The parameter-table count is the exception: it is a single byte.

### 3.3 Type codes

`[confirmed: DLL (Protocol18.GpType enum), T-TYPE, SE-P18]`

| Code | Hex | Name | Payload after type byte |
|---:|---|---|---|
| 0 | 0x00 | Unknown | "dynamic" marker in Dictionary headers only |
| 2 | 0x02 | Boolean | 1 byte (0/1). Writers use 27/28 when typed; 2 appears only as a fixed dictionary type, and readers accept it |
| 3 | 0x03 | Byte | 1 byte |
| 4 | 0x04 | Short | i16 LE |
| 5 | 0x05 | Float | f32 LE |
| 6 | 0x06 | Double | f64 LE |
| 7 | 0x07 | String | varuint byte-length + UTF-8 |
| 8 | 0x08 | Null | none |
| 9 | 0x09 | CompressedInt | zig-zag varint32 |
| 10 | 0x0A | CompressedLong | zig-zag varint64 |
| 11 | 0x0B | Int1 | u8, value = +b |
| 12 | 0x0C | Int1_ (negative) | u8, value = −b |
| 13 | 0x0D | Int2 | u16 LE, value = +u |
| 14 | 0x0E | Int2_ (negative) | u16 LE, value = −u |
| 15 | 0x0F | L1 (Long1) | u8 → long +b |
| 16 | 0x10 | L1_ | u8 → long −b |
| 17 | 0x11 | L2 | u16 LE → long +u |
| 18 | 0x12 | L2_ | u16 LE → long −u |
| 19 | 0x13 | Custom | u8 customCode, varuint len, bytes |
| 20 | 0x14 | Dictionary | see 3.6 |
| 21 | 0x15 | Hashtable | varuint count, count × (typed key, typed value) |
| 23 | 0x17 | ObjectArray | varuint count, count × typed value |
| 24 | 0x18 | OperationRequest | u8 opCode + ParameterTable |
| 25 | 0x19 | OperationResponse | u8 opCode, i16 LE returnCode, typed debugMsg, ParameterTable |
| 26 | 0x1A | EventData | u8 code + ParameterTable |
| 27 | 0x1B | BooleanFalse | none (value `false`) |
| 28 | 0x1C | BooleanTrue | none (value `true`) |
| 29 | 0x1D | ShortZero | none (`(short)0`) |
| 30 | 0x1E | IntZero | none (`0`) |
| 31 | 0x1F | LongZero | none (`0L`) |
| 32 | 0x20 | FloatZero | none (`0f`) |
| 33 | 0x21 | DoubleZero | none (`0d`) |
| 34 | 0x22 | ByteZero | none (`(byte)0`) |
| 64 | 0x40 | Array (array-of-arrays) | varuint count, count × typed value (each an array) |
| 66 | 0x42 | BooleanArray | varuint count, bit-packed bytes (3.5) |
| 67 | 0x43 | ByteArray | varuint len + bytes |
| 68 | 0x44 | ShortArray | varuint count, count × i16 LE |
| 69 | 0x45 | FloatArray | varuint count, count × f32 LE |
| 70 | 0x46 | DoubleArray | varuint count, count × f64 LE |
| 71 | 0x47 | StringArray | varuint count, count × (varuint len + UTF-8) |
| 73 | 0x49 | CompressedIntArray | varuint count, count × zig-zag varint32 |
| 74 | 0x4A | CompressedLongArray | varuint count, count × zig-zag varint64 |
| 83 | 0x53 | CustomTypeArray | varuint count, u8 customCode, count × (varuint len + bytes) |
| 84 | 0x54 | DictionaryArray | dict header (key/value types), varuint count, count × dict body |
| 85 | 0x55 | HashtableArray | varuint count, count × Hashtable body (untyped) |
| 128..228 | 0x80..0xE4 | CustomTypeSlim | customCode = type − 128; varuint len + bytes |

Notes:
- Typed array codes are `0x40 | elementCode`, for example `0x40|0x03 = 0x43` for ByteArray and `0x40|0x13 = 0x53` for CustomTypeArray `[confirmed: SE-P18 (WriteArrayType ORs 0x40)]`.
- Code 1 and codes 22, 35..63, 65, 72 and 75..82 are undefined. Readers throw on them `[confirmed: T-P18]`.
- Slim range: writers use the slim form only for `customCode < 100`, so 128..227 `[confirmed: SE-P18]`. The T-P18 (`MaxSlimCustomTypeCode = 228`), SE-P18 and ZP readers accept 128..**228** inclusive `[confirmed: T-P18, SE-P18, ZP]`. R-P18 has no upper bound and treats any code >= 128 as slim `[confirmed: R-P18]`. The official library has the same pair of bounds: the writer uses the slim form for codes up to 99, the reader takes `0x80..0xE4` as slim `[disasm 2026.4.1: WriteCustomType @0xA3F1850, Read @0xA3EC394]`. So 228 (custom code 100) is readable but never written. Codes 229..255 are unassigned.

### 3.4 Writer selection rules (compact forms)

Taken from ServerEmus `WriteCompressedInt32/64`, `WriteByte`, `WriteInt16` and `WriteBoolean` `[confirmed: SE-P18]`. The reader side for all these codes is `[confirmed: T-P18, R-P18]`.

**int (typed):**
- `0` is written as `1E`.
- `1..255` is written as `0B b`.
- `256..65535` is written as `0D u16LE`.
- `-1..-255` is written as `0C (−v)`.
- `-256..-65535` is written as `0E u16LE(−v)`.
- Anything else is written as `09 zigzag-varint`.

**long (typed):** same rules, using codes `1F`, `0F`, `11`, `10`, `12` and `0A`.

**Other scalars (typed):**
- byte: `0` is written as `22`, otherwise `03 b`.
- short: `0` is written as `1D`, otherwise `04 i16LE`.
- bool: `true` is written as `1C` and `false` as `1B`. Untyped, a bool is 1 byte (0/1).
- float and double: the ServerEmus writer always emits `05` / `06`. The official library does the same and never emits `20`/`21` (FloatZero/DoubleZero) `[disasm 2026.4.1: WriteSingle @0xA3F15A8, WriteDouble @0xA3F16FC]`. **Readers must accept 20/21.**

**Untyped values** (dictionary with a fixed type, array elements):
- int and long use the plain zig-zag varint (no Int1/Int2 forms).
- byte is a raw byte.
- short is i16 LE (SE-P18 itself writes it BE, see 3.1).

`[confirmed: SE-P18]` for the structure. Endianness follows 3.1.

**CLR type to code mapping for typed writes:**
- int → CompressedInt family; long → CompressedLong family.
- int[] → 73; long[] → 74; bool[] → 66; byte[] → 67; short[] → 68; float[] → 69; double[] → 70; string[] → 71.
- object[] → 23; Hashtable[] → 85; Dictionary[] → 84; T[][] → 64; any other T[] → 83 (custom).

`[confirmed: SE-P18]`

### 3.5 BooleanArray bit packing

`42 | varuint count | ceil(count/8) bytes`. Element *i* lives in byte `i/8`, bit `1 << (i%8)` (LSB first). The last byte is partial and only emitted if `count % 8 != 0` `[confirmed: SE-P18, T-P18]`.

### 3.6 Dictionary (0x14) and DictionaryArray (0x54)

Header: `u8 keyType | u8 valueType`, where `0x00` means "object" (each key or value carries its own type byte) `[confirmed: SE-P18, T-P18, R-P18]`.

Key-type rules:
- Allowed key types are byte, short, float, double, string, int and long, in any of their compact variants `[confirmed: T-P18]`.
- Writers use the base code (int key → `09`, long → `0A`, byte → `03`, short → `04`, float → `05`, double → `06`, string → `07`) `[confirmed: SE-P18]`.

Value-type rules and header extensions:
- If valueType is `0x14` (Dictionary), a nested header (keyType, valueType, ...) follows recursively `[confirmed: SE-P18, T-P18]`.
- If the value is an array of arrays, the writer emits `0x40` once per extra array depth, then `(elemCode | 0x40)` `[confirmed: SE-P18]`. The reader (`GetDictArrayType`) reads `0x40` bytes until a non-0x40 byte appears, then treats it as the element code `[confirmed: T-P18]`.
  > Mismatch: ServerEmus emits the innermost byte as `elemCode|0x40`, while Triky313 maps the innermost byte through `GetClrArrayType(code)` and adds one array rank per 0x40. The official reader treats the innermost byte as an array code, so `40 47` is `string[][]` `[disasm 2026.4.1: @0xA3F014C]`, and the official writer emits exactly that `[disasm 2026.4.1: WriteArrayType @0xA3F3B9C]`. After such a header the reader resets the value type to 0, so each value is typed and starts with its own `40` `[disasm 2026.4.1: ReadDictionaryType @0xA3EFB78, WriteArrayInArray @0xA3F1F34]`.

Body: `varuint count | count × (key, value)`. Each key and value is typed only if its header type was 0 `[confirmed: SE-P18, T-P18]`.

DictionaryArray: `54 | header | varuint arrayCount | arrayCount × (varuint count + entries)` `[confirmed: SE-P18, T-P18]`. RecToon's reader orders this as count first, then header, which conflicts with the other two. Header first is correct `[disasm 2026.4.1: ReadDictionaryArray @0xA3EE7FC, WriteDictionaryArray @0xA3F2680]`.

### 3.7 Custom types (P18)

- Full form: `13 | u8 code | varuint len | len bytes` `[confirmed: SE-P18, T-P18]`.
- Slim form: `(0x80 + code) | varuint len | len bytes`, used when `code < 100` `[confirmed: SE-P18, T-P18]`.
- Untyped (inside a container with a fixed type): `u8 code | varuint len | bytes` `[confirmed: SE-P18]`.
- Array: `53 | varuint count | u8 code | count × (varuint len | bytes)` `[confirmed: SE-P18, T-P18, R-P18]`.

### 3.8 OperationRequest / OperationResponse / EventData bodies (P18)

ParameterTable: `u8 count | count × (u8 key, typed value)`. Empty is `00` `[confirmed: SE-P18, T-P18, R-P18, K-P18]`.

| Message | Body layout |
|---|---|
| OperationRequest | `u8 opCode` + ParameterTable `[confirmed: SE-P18, T-P18]` |
| OperationResponse | `u8 opCode` + `i16 LE returnCode` + typed debugMessage (`08` null, or `07 varuint len utf8`) + ParameterTable `[confirmed: SE-P18, T-P18, R-P18]`. The official writer emits `08` for an empty string as well `[disasm 2026.4.1: @0xA3F306C]` |
| EventData | `u8 code` + ParameterTable `[confirmed: SE-P18, T-P18]` |
| DisconnectMessage | `i16 LE code` + typed debugMessage + ParameterTable (1-byte count) `[disasm 2026.4.1: DeserializeDisconnectMessage @0xA3EFA18 calls Protocol18.ReadInt16]`. SE-P18 reads the code BE, which is wrong for this build. |

Reader and writer details of the official library:
- Strings longer than 32767 UTF-8 bytes throw on write; there is no such check on read `[disasm 2026.4.1: WriteString @0xA3EC23C, ReadString @0xA3EDB88]`.
- The parameter count is written as the low byte of the real count, with no check for more than 255 `[disasm 2026.4.1: WriteParameterTable @0xA3F2E44]`.
- `ByteArraySlice` and `ArraySegment<byte>` have no type code of their own. Both are written as `0x43` ByteArray `[disasm 2026.4.1: WriteByteArraySlice @0xA3F10C8, WriteArraySegmentByte @0xA3F114C]`. On read, a `0x43` parameter becomes a pooled `ByteArraySlice` only when the deserialization flag AllowPooledByteArray (1) is set; the bytes are the same `[disasm 2026.4.1: ReadParameterDictionary @0xA3EF69C]`.
- Hashtable and Dictionary entries whose key decodes to null are dropped `[disasm 2026.4.1: @0xA3EDCC8, @0xA3F0234]`.

Nested type bytes: `18` (request), `19` (response) and `1A` (event) `[confirmed: SE-P18]`.

---

## 4. Message envelope (shared by P16 and P18)

Inside a reliable or unreliable transport command payload, one Photon message is laid out as:

```
F3 | msgType (bit 7 = encrypted) | body...
```

- `0xF3` is the "signal"/magic byte `[confirmed: R-P18, R-P16]`. The client also accepts `0xFD` and treats it the same way; any other first byte is logged as an unknown magic byte and the message is dropped `[disasm 2026.4.1: DeserializeMessageAndCallback @0xA3DBC88]`. One P18 parser skips validating it `[confirmed: K-DEC]`.
- `msgType & 0x7F` gives the EgMessageType. `0x80` set means the body is encrypted, for example `0x83` is an encrypted OperationResponse `[confirmed: R-P18 (masks 0x7F), K-DEC (MSG_ENCRYPTED = 131)]`.

EgMessageType `[confirmed: DLL, R-P18]`:

| Value | Name | Body |
|---:|---|---|
| 0 | Init | Not an operation body. See [photon-transport.md](photon-transport.md), section 6.1 |
| 1 | InitResponse | The client never reads the body. Receiving the type is what completes the connection `[disasm 2026.4.1: OnInitResponse @0xA3DB8B4]` |
| 2 | Operation | OperationRequest body |
| 3 | OperationResponse | OperationResponse body |
| 4 | Event | EventData body |
| 5 | DisconnectReason | DisconnectMessage body |
| 6 | InternalOperationRequest | OperationRequest body (e.g. key exchange, ping) |
| 7 | InternalOperationResponse | OperationResponse body |
| 8 | Message | One typed value of the active protocol, handed to the application as an object `[disasm 2026.4.1: @0xA3DBC88]` |
| 9 | RawMessage | Raw bytes, handed over without deserialization `[disasm 2026.4.1: @0xA3DBC88]` |

`InitV3Flags`: NoFlags 0, EncryptionFlag 1, IPv6Flag 2, ReleaseSdkFlag 4 `[confirmed: DLL]`.

`PhotonCodes`: operation codes InitEncryption = 0 and Ping = 1; parameter keys ClientKey = 1, ModeKey = 2 and ServerKey = 1 `[disasm 2026.4.1: PhotonCodes static constructor @0xA3DA7E0]`. They are used with message types 6 and 7 only, so they do not clash with the Realtime operation codes.

ConnectionProtocol (also sent as the byte in ExpectedProtocol param 195): Udp 0, Tcp 1, WebSocket 4, WebSocketSecure 5 `[confirmed: DLL]`.
DeliveryMode: Unreliable 0, Reliable 1, UnreliableUnsequenced 2, ReliableUnsequenced 3 `[confirmed: DLL]`. This is a client-side send option, not serialized in the message.

---

## 5. PUN custom types

These are registered by PUN2 (`CustomTypes.Register`). Payloads are fixed-length and use **big-endian** floats and ints via `Protocol.Serialize` `[confirmed: PUN-CT, FP-PROTO, SE-PROTO]`.

| Type | Code | Payload |
|---|---|---|
| Vector2 | `'W'` = 87 (0x57) | x, y: 2 × f32 BE (8 bytes) |
| Vector3 | `'V'` = 86 (0x56) | x, y, z: 3 × f32 BE (12 bytes) |
| Quaternion | `'Q'` = 81 (0x51) | **w, x, y, z**: 4 × f32 BE (16 bytes) |
| Player (PhotonPlayer) | `'P'` = 80 (0x50) | ActorNumber: i32 BE (4 bytes) |

Because each code is < 100, P18 writes them slim. For example Vector3 becomes `D6 0C <12 bytes>` (0x80 + 0x56 = 0xD6) `[confirmed by rules in SE-P18]`. In P16 the same Vector3 is `63 56 00 0C <12 bytes>`.

VRChat 2026.4.1 (iOS) registers exactly these four codes, W, V, Q and P `[disasm 2026.4.1: @0x13014FC]`.

---

## 6. Photon Realtime / LoadBalancing layer

Reference: PUN2 Photon Realtime 4.x (`LoadBalancingPeer.cs`, `LoadBalancingClient.cs`) `[confirmed: LBP, LBC]`. Differences in Realtime 5.1.15 are noted where they exist `[confirmed: R5-ENUMS, R5-PORTS, R5-CLIENT]`. The mirror ships PUN with `PunVersion = "2.2"` `[confirmed: PUN-NET]`. The exact Realtime 4 build number is not stated in the files read. TODO.

### 6.1 Servers, hosts, ports

| | Value |
|---|---|
| NameServer host (Realtime 4 / PUN2) | `ns.exitgames.com` `[confirmed: LBC]` |
| NameServer host (Realtime 5) | `ns.photonengine.io` `[confirmed: R5-CLIENT]` |
| NS port, Realtime 4 | UDP **5058**, TCP **4533**, WS **9093**, WSS **19093** `[confirmed: LBC]` |
| Alternative UDP ports | `UseAlternativeUdpPorts`: NS 27000. Incoming server addresses are rewritten `5058→27000`, `5055→27001`, `5056→27002` `[confirmed: LBC]` |
| Realtime 5 defaults | UDP NS 27000 / Master 27001 / Game 27002. TCP NS 4533. WS NS 80. WSS NS 443 `[confirmed: R5-PORTS]` |
| Realtime 5 "old" presets | UDP NS 5058 / Master 5055 / Game 5056. TCP 4533/4530/4531. WS 9093/9090/9091. WSS 19093/19090/19091 `[confirmed: R5-PORTS]`. (The XML comments in the same file swap Master and Game: "Master: 5056 or 27002, Game: 5055 or 27001". The code and the 5055→27001 rewrite suggest Master=5055 `[uncertain]`.) |
| Address format | UDP/TCP use `host:port`. WS uses `ws://host:port`. WSS uses `wss://host:port` `[confirmed: LBC]` |

The Master and GameServer addresses are **not** fixed. The previous server returns them in parameter 230 (Address) as a string `[confirmed: LBC]`.

### 6.2 Connection flow

1. **Connect to the NameServer.** When the transport reports Connect, the client sets `Server = NameServer` and clears any old token `[confirmed: LBC]`.
2. **(Optional) GetRegions (220).**
   - Request: `{224: appId (string)}`, sent reliable with **Encrypt = true** `[confirmed: LBP]`. That this needs a completed key exchange first is an inference `[uncertain]`.
   - Response: `{210: string[] regionCodes, 230: string[] serverAddresses}` (parallel arrays) `[confirmed: RH]`.
   - Return code 32767 means invalid authentication `[confirmed: LBC]`. The client then pings the regions (PhotonPing, out of scope).
3. **Authenticate (230) or AuthenticateOnce (231) on the NameServer.** See 6.3. A success response carries:
   - `230` Address (string): the master server address `[confirmed: LBC]`.
   - `221` Secret/Token (string): stored as `AuthValues.Token` `[confirmed: LBC]`.
   - `225` UserId (string), when the server assigns or confirms one `[confirmed: LBC]`.
   - `202` NickName (string) `[confirmed: LBC]`.
   - `192` EncryptionData (`Dictionary<byte,object>`; keys Mode=0, Secret1=1, Secret2=2 `[confirmed: R5-ENUMS]`), used for datagram encryption `[confirmed: LBC]`.
   - `245` Data (`Dictionary<string,object>`): the custom-auth service's response, if any `[confirmed: LBC]`.
   - The client then disconnects and connects to the master (`DisconnectToReconnect`) `[confirmed: LBC]`.
4. **Master server.**
   - Authenticate again using the token shortcut. In `Auth` mode this is op 230 `{221: token}`, plus `{211: true}` if lobby stats are wanted on the master. In `AuthOnce`/`AuthOnceWss` modes it is op **231** with `{221: token}` only, because `CallAuthenticate` picks the op from AuthMode on every server `[confirmed: LBC, LBP]`.
   - In AuthOnce modes, after this the client sends **ServerSettings (218)** with `{0: true}` only when lobby stats are enabled `[confirmed: LBC, LBP]`.
   - Optionally **JoinLobby (229)**.
   - Then **JoinGame (226)**, **CreateGame (227)** or **JoinRandomGame (225)**. A success response carries `230` (GameServer address) and `255` (room name, important for random or unnamed rooms). The client disconnects and reconnects to the GameServer `[confirmed: LBC]`.
5. **GameServer.**
   - Authenticate with the token.
   - On success, repeat JoinGame or CreateGame with `OnGameServer = true`. This adds `249` PlayerProperties (Hashtable that includes `255` PlayerName = nickname), `250` Broadcast = true, and the full room options (6.6) `[confirmed: LBC, LBP]`.
   - The join response carries `254` ActorNr (int, local actor), `252` ActorList (int[]), `249` PlayerProperties (Hashtable: `int actorNr → Hashtable props`) and `248` GameProperties (Hashtable) `[confirmed: LBC]`.
   - Then a **Join event (255)** arrives for self and for every later joiner.
6. **Leave (254)** on the GameServer leads to reconnecting to the master `[confirmed: LBC]`.
7. **Token refresh.** The server may send **AuthEvent (223)** with `{221: newToken}` at any time, and the client replaces its token `[confirmed: LBC]`.

AuthModeOption: `Auth` (Authenticate 230 on every server), `AuthOnce` (231 on the NameServer, then the token is reused), `AuthOnceWss` (NameServer over WSS, then switch to `ExpectedProtocol`) `[confirmed: LBP, LBC]`.

### 6.3 Authenticate / AuthenticateOnce parameters

**Token shortcut:** if `AuthValues.Token != null`, the client sends only `{221: token}`, plus `211: true` for Authenticate with lobby stats. It's sent unencrypted, since the token is already encrypted `[confirmed: LBP]`.

Otherwise the request carries the following parameters `[confirmed: LBP]`:

| Code | Name | Type | When |
|---:|---|---|---|
| 211 | LobbyStats | bool | Authenticate only, if lobby statistics are requested |
| 195 | ExpectedProtocol | byte (ConnectionProtocol) | AuthenticateOnce only |
| 193 | EncryptionMode | byte | AuthenticateOnce only. R4 values: PayloadEncryption 0, DatagramEncryption 10. R5 defines only PayloadEncryption 0 and DatagramEncryptionGCM 13; 10, 11 and 12 are commented out in R5 `[confirmed: LBC, R5-ENUMS]` |
| 220 | AppVersion | string | always |
| 224 | ApplicationId | string | always |
| 210 | Region | string | if a region code is set |
| 225 | UserId | string | if set |
| 217 | ClientAuthenticationType | byte | if AuthType != None (255) |
| 221 | Secret/Token | string | AuthenticateOnce only, if AuthType != None and a Token is present. In practice this is unreachable, because a token triggers the shortcut first |
| 216 | ClientAuthenticationParams | string | only if AuthType != None (for AuthenticateOnce, also only if there is no Token). URL query string (`k=v&k2=v2`, URI-escaped by `AddAuthParameter`) |
| 214 | ClientAuthenticationData | string, byte[] or `Dictionary<string,object>` | only if AuthType != None (for AuthenticateOnce, also only if there is no Token). POST body, if set |

Sending: the full form of both ops is sent reliable with `Encrypt = true`. The token shortcut is sent reliable and unencrypted `[confirmed: LBP]`. When AuthOnce uses DatagramEncryption, the expected protocol must be UDP or the client throws `[confirmed: LBP]`.

CustomAuthenticationType `[confirmed: LBP (R4), R5-ENUMS (R5)]`:
- Custom 0, Steam 1, Facebook 2, Oculus 3, PlayStation 4 (R5 name: PlayStation4), Xbox 5, Viveport 10, NintendoSwitch 11. All of these are present in the R4 mirror.
- Added in R5: PlayStation5 12, Epic 13, FacebookGaming 15.
- None 255 (`byte.MaxValue`).

### 6.4 Operation codes

`[confirmed: LBP]` (R5 changes: `[confirmed: R5-ENUMS]`)

| Code | Name | Notes |
|---:|---|---|
| 255 | Join | legacy Lite op (removed in R5) |
| 254 | Leave | `{233: true}` to become inactive; `{234: WebFlags.SendAuthCookie}` optional |
| 253 | RaiseEvent | see 6.7 |
| 252 | SetProperties | see 6.8 |
| 251 | GetProperties | |
| 250 | ExchangeKeysForEncryption | removed from R5 enum |
| 248 | ChangeGroups | `{239: byte[] remove, 238: byte[] add}`. Null means the key is omitted. An empty array means all groups `[uncertain on the empty-array semantic]` |
| 231 | AuthenticateOnce | |
| 230 | Authenticate | |
| 229 | JoinLobby | `{213: lobbyName, 212: (byte)lobbyType}`, omitted for the default lobby |
| 228 | LeaveLobby | no params |
| 227 | CreateGame | |
| 226 | JoinGame | |
| 225 | JoinRandomGame | |
| 222 | FindFriends | `{1: string[] userIds, [2: int FindFriendsOptions.ToIntFlags()]}`. Response `{1: bool[] online, 2: string[] roomIds}` `[confirmed: LBP, LBC]` |
| 221 | GetLobbyStats | |
| 220 | GetRegions | |
| 219 | WebRpc | removed from R5 enum |
| 218 | ServerSettings | `{0: bool receiveLobbyStats}` |
| 217 | GetGameList | `{213: name, 212: 2 (SqlLobby), 245: sqlQuery}`. Only for SqlLobby |

### 6.5 Parameter codes

`[confirmed: LBP]`. "R5" marks entries that were added or renamed in Realtime 5 `[confirmed: R5-ENUMS]`.

| Code | Name(s) | Typical type |
|---:|---|---|
| 255 | RoomName | string |
| 254 | ActorNr | int |
| 253 | TargetActorNr | int |
| 252 | ActorList | int[] |
| 251 | Properties | Hashtable |
| 250 | Broadcast | bool |
| 249 | PlayerProperties | Hashtable |
| 248 | GameProperties | Hashtable |
| 247 | Cache | byte (EventCaching) |
| 246 | ReceiverGroup | byte |
| 245 | Data / CustomEventContent | any |
| 244 | Code | byte (event code) |
| 241 | CleanupCacheOnLeave | bool |
| 240 | Group | byte |
| 239 | Remove / PublishUserId | byte[] / bool |
| 238 | Add | byte[] / string[] (ExpectedUsers) |
| 237 | SuppressRoomEvents | bool |
| 236 | EmptyRoomTTL | int (ms) |
| 235 | PlayerTTL | int (ms; -1 = forever) |
| 234 | EventForward | byte (WebFlags) |
| 233 | IsInactive / IsComingBack | bool |
| 232 | CheckUserOnJoin | bool |
| 231 | ExpectedValues | Hashtable (CAS) |
| 230 | Address | string (or string[] in GetRegions) |
| 229 | PeerCount | int / int[] |
| 228 | GameCount | int / int[] |
| 227 | MasterPeerCount | int |
| 225 | UserId | string |
| 224 | ApplicationId | string |
| 223 | Position / MatchMakingType | int / byte |
| 222 | GameList | Hashtable (name → props) |
| 221 | Secret (R4) / Token (R5) | string |
| 220 | AppVersion | string |
| 218 | Info | |
| 217 | ClientAuthenticationType | byte |
| 216 | ClientAuthenticationParams | string |
| 215 | JoinMode | byte (Default 0, CreateIfNotExists 1, JoinOrRejoin 2, RejoinOnly 3) |
| 214 | ClientAuthenticationData | string / byte[] / Dictionary |
| 213 | LobbyName | string |
| 212 | LobbyType | byte (Default 0, SqlLobby 2, AsyncRandomLobby 3) |
| 211 | LobbyStats | bool / data |
| 210 | Region | string / string[] (also AzureNodeInfo in R4) |
| 209 | UriPath (also AzureLocalNodeId in R4) | string |
| 208 | WebRpcParameters (also AzureMasterNodeId in R4) | |
| 207 | WebRpcReturnCode | |
| 206 | WebRpcReturnMessage | |
| 205 | CacheSliceIndex | int |
| 204 | Plugins | string[] |
| 203 | MasterClientId | int |
| 202 | NickName | string |
| 201 | PluginName | string |
| 200 | PluginVersion | string |
| 196 | Cluster (in both the R4 mirror and R5) | string |
| 195 | ExpectedProtocol | byte |
| 194 | CustomInitData | |
| 193 | EncryptionMode | byte |
| 192 | EncryptionData | Dictionary<byte,object> |
| 191 | RoomOptionFlags | int (bitmask, 6.6) |
| 190 | Ticket (R5) | |
| 189 | MatchmakingGroupId (R5) | |
| 188 | AllowRepeats (R5) | |
| 2 | FindFriendsResponseRoomIdList / FindFriendsOptions (both in the R4 mirror and R5) | string[] / int |
| 1 | FindFriendsRequestList / FindFriendsResponseOnlineList | |
| 0 | (ServerSettings: receiveLobbyStats) | bool |

The "Typical type" column was assembled from how LBP and LBC build and read each parameter. Types not stated there are `[uncertain]`.

### 6.6 Room options encoding (CreateGame / JoinGame with CreateIfNotExists, on the GameServer)

These parameters are built by `RoomOptionsToOpParameters` `[confirmed: LBP]`:

- `248` GameProperties (Hashtable):
  - `253` IsOpen (bool) and `254` IsVisible (bool).
  - `250` PropsListedInLobby (string[], `[]` if none).
  - The custom string-keyed props, merged in.
  - `255` MaxPlayers (byte) if > 0.
  - `249` CleanupCacheOnLeave = false, only if it's disabled.
- `241` CleanupCacheOnLeave (bool).
- `232` CheckUserOnJoin = true. PUN2 always sends this.
- `235` PlayerTTL (int) if > 0 or == −1.
- `236` EmptyRoomTTL (int) if > 0.
- `237` SuppressRoomEvents = true, if set.
- `204` Plugins (string[]), if set.
- `239` PublishUserId = true, if set.
- `191` RoomOptionFlags (int):
  - CheckUserOnJoin 0x01
  - DeleteCacheOnLeave 0x02
  - SuppressRoomEvents 0x04
  - PublishUserId 0x08
  - DeleteNullProps 0x10
  - BroadcastPropsChangeToAll 0x20
  - SuppressPlayerInfo 0x40 (R5 only) `[confirmed: R5-ENUMS]`

  PUN2 always sets only 0x01 (CheckUserOnJoin, in a non-SERVERSDK build). It sets 0x02 when `CleanupCacheOnLeave` is true and 0x20 when `BroadcastPropsChangeToAll` is true. Both default to true, so default room options give `191 = 0x23` `[confirmed: LBP]`.

Other room-entry parameters:
- `255` RoomName (if non-empty).
- `213`/`212` lobby (on create, if the lobby has a name).
- `238` ExpectedUsers (string[]).
- On the GameServer: `249` PlayerProperties plus `250` Broadcast=true.
- JoinGame adds `215` JoinMode: 1 when CreateIfNotExists, 3 when RejoinOnly.

All of these are sent reliable `[confirmed: LBP]`.

JoinRandomOrCreate also uses op 225. It sends the JoinRandomGame parameters below plus `215` JoinMode = 1, `255` RoomName (if set) and the room options. The create-room GameProperties go under `251` instead of `248`, because `248` is the filter in this op `[confirmed: LBP]`.

JoinRandomGame sends `[confirmed: LBP]`:
- `248` expected properties (Hashtable, including `255` MaxPlayers as a byte).
- `223` MatchmakingMode (byte; FillRoom 0, SerialMatching 1, RandomMatching 2), only if not FillRoom.
- `213`/`212` lobby.
- `245` SQL filter.
- `238` ExpectedUsers.

GamePropertyKey `[confirmed: LBP]`:
- MaxPlayers 255, IsVisible 254, IsOpen 253, PlayerCount 252, Removed 251.
- PropsListedInLobby 250, CleanupCacheOnLeave 249, MasterClientId 248.
- ExpectedUsers 247, PlayerTtl 246, EmptyRoomTtl 245.
- R5 adds MaxPlayersInt 243 `[confirmed: R5-ENUMS]`.

ActorProperties: PlayerName 255 (R5 name: NickName), IsInactive 254, UserId 253 `[confirmed: LBP, R5-ENUMS]`.

WebFlags (the `234` EventForward byte): HttpForward 0x01, SendAuthCookie 0x02, SendSync 0x04, SendState 0x08 `[confirmed: WEBRPC]`.

### 6.7 RaiseEvent (253) / RaiseEventOptions encoding

`OpRaiseEvent(eventCode, content, options, sendOptions)` builds its parameters as follows `[confirmed: LBP]`:

1. If `CachingOption != DoNotCache`: `247` Cache = (byte)CachingOption.
2. Then branch on the caching option:
   - SliceSetIndex, SlicePurgeIndex or SlicePurgeUpToIndex (11, 12, 13), or SliceIncreaseIndex or RemoveFromRoomCacheForActorsLeft (10, 7): the client sends **immediately**, with only `247` (no `244` Code and no `245` Data). The CacheSliceIndex (205) line is commented out in this version.
   - RemoveFromRoomCache (6): adds `252` TargetActors (int[]) if set.
   - Every other option adds the **first match** of:
     - `252` ActorList = TargetActors (int[]), if non-null;
     - otherwise `240` Group = InterestGroup (byte), if != 0;
     - otherwise `246` ReceiverGroup = (byte)Receivers, if != Others(0).

     It also adds `234` EventForward = WebhookFlags (byte) if HttpForward is set.
3. `244` Code = (byte)eventCode.
4. `245` Data = content, if non-null.

`SequenceChannel` and the reliability and encryption settings are transport-level `SendOptions` and are not serialized as parameters `[confirmed: LBP]`.

ReceiverGroup: Others 0, All 1, MasterClient 2 `[confirmed: LBP]`.

EventCaching `[confirmed: LBP]`:
- DoNotCache 0, MergeCache 1, ReplaceCache 2, RemoveCache 3.
- AddToRoomCache 4, AddToRoomCacheGlobal 5, RemoveFromRoomCache 6, RemoveFromRoomCacheForActorsLeft 7.
- SliceIncreaseIndex 10, SliceSetIndex 11, SlicePurgeIndex 12, SlicePurgeUpToIndex 13.

On receive, the EventData carries `254` (sender ActorNr) and `245` (CustomData), read through `EventData.Sender` and `EventData.CustomData`. `SenderKey` and `CustomDataKey` exist as instance fields in the official DLL `[confirmed: DLL]`. The ServerEmus reimplementation defines them as the constants 254 and 245 `[confirmed: SE-EVT]`. SE-P18 also special-cases key 254 when it reads events, accepting an int in type 9, 11, 12, 13, 14 or 30. The official defaults are 254 and 245 as well, with `sender` starting at -1 `[disasm 2026.4.1: EventData constructor @0xA3E7498]`. The official P18 event reader has the same special case for the sender key `[disasm 2026.4.1: DeserializeEventData @0xA3EF4B4]`.

### 6.8 SetProperties (252)

| Target | Parameters |
|---|---|
| Actor | `{251: Hashtable props, 254: int actorNr, 250: true, [231: expected Hashtable], [234: webflags byte]}` |
| Room | `{251: props, 250: true, [231], [234]}` |

Both are sent reliable `[confirmed: LBP]`. Custom-property helpers strip non-string keys, and byte keys are reserved for well-known properties `[confirmed: LBP]`.

### 6.9 Event codes

`[confirmed: LBP]`

| Code | Name | Parameters read by LBC |
|---:|---|---|
| 255 | Join | `254` actor, `249` PlayerProperties (Hashtable), `252` ActorList (int[], meaningful when actor == self) |
| 254 | Leave | `254` actor, `233` IsInactive (bool, optional), `203` MasterClientId (int, optional new master) |
| 253 | PropertiesChanged (alias SetProperties) | `253` TargetActorNr (0 = room), `251` Properties |
| 251 | ErrorInfo | `218` Info (string) `[confirmed: R5-ERRINFO, R5-ENUMS]`. The R4 LBC ignores this event |
| 250 | CacheSliceChanged | |
| 230 | GameList | `222` GameList (Hashtable name→props) |
| 229 | GameListUpdate | `222` |
| 228 | QueueState | |
| 227 | Match | |
| 226 | AppStats | `229` PeerCount, `228` GameCount, `227` MasterPeerCount (ints) |
| 224 | LobbyStats | `213` string[] names, `212` byte[] types, `229` int[] peers, `228` int[] rooms |
| 223 | AuthEvent | `221` new token (string) |
| 220 | CommandEvent (R5 only) | `[confirmed: R5-ENUMS]` |
| 210 | AzureNodeInfo (R4 only) | |

The parameters column was read from `OnEvent` in LBC `[confirmed: LBC]`, except for ErrorInfo, which comes from the R5 `ErrorInfo.cs`. For the Join event, the actor number is read from `EventData.Sender` (param 254) `[confirmed: LBC]`.

### 6.10 Error / return codes (OperationResponse.ReturnCode, i16)

`[confirmed: LBP]`. R5 additions: `[confirmed: R5-ENUMS]`.

| Value | Name |
|---:|---|
| 0 | Ok |
| −1 | InternalServerError |
| −2 | InvalidOperation / InvalidOperationCode |
| −3 | OperationNotAllowedInCurrentState |
| 32767 (0x7FFF) | InvalidAuthentication |
| 32766 | GameIdAlreadyExists |
| 32765 | GameFull |
| 32764 | GameClosed |
| 32763 | AlreadyMatched |
| 32762 | ServerFull |
| 32761 | UserBlocked |
| 32760 | NoRandomMatchFound |
| 32758 | GameDoesNotExist |
| 32757 | MaxCcuReached |
| 32756 | InvalidRegion |
| 32755 | CustomAuthenticationFailed |
| 32753 (0x7FF1) | AuthenticationTicketExpired |
| 32752 | PluginReportedError |
| 32751 | PluginMismatch |
| 32750 | JoinFailedPeerAlreadyJoined |
| 32749 | JoinFailedFoundInactiveJoiner |
| 32748 | JoinFailedWithRejoinerNotFound |
| 32747 | JoinFailedFoundExcludedUserId |
| 32746 | JoinFailedFoundActiveJoiner |
| 32745 | HttpLimitReached |
| 32744 | ExternalHttpCallFailed |
| 32743 | OperationLimitReached (R5) |
| 32742 | SlotError |
| 32741 | InvalidEncryptionParameters |

32759, 32754 and 32763 are not in the error-code table of the 2026.4.1 client, which otherwise holds the values above from 32767 to 32741 and 0, -1, -2, -3 `[decomp 2026.4.1: Assembly-CSharp, obfuscated ErrorCode class]`. If a server sends one of them, the client has no name for it. The R5 ErrorCode class drops `AlreadyMatched` (32763) and the `InvalidOperationCode` alias `[confirmed: R5-ENUMS]`.

LBC behaviour on Authenticate failure: it maps 32767, 32755, 32756, 32757, −3 and 32753 to DisconnectCause values, then disconnects `[confirmed: LBC]`.

---

## 7. Test vectors

None of the sources provide hex test vectors. All dumps below are **derived** by applying sections 2 to 5 (script-generated), and are not captured traffic. The verifier re-derived every vector in 7.1 to 7.4 by hand, and rechecked the varint, zig-zag and float ones with a script. All of them match.

### 7.1 Protocol18 scalars

| Value | Bytes (typed) |
|---|---|
| int 0 | `1E` |
| int 1 | `0B 01` |
| int 200 | `0B C8` |
| int 300 | `0D 2C 01` |
| int −1 | `0C 01` |
| int −300 | `0E 2C 01` |
| int 70000 | `09 E0 C5 08` (zig-zag 140000) |
| int −70000 | `09 DF C5 08` (zig-zag 139999) |
| int 2147483647 | `09 FE FF FF FF 0F` |
| float 1.0 | `05 00 00 80 3F` |
| byte 0 / bool true / bool false | `22` / `1C` / `1B` |
| string "hi" | `07 02 68 69` |

varuint examples: 0→`00`, 127→`7F`, 128→`80 01`, 300→`AC 02`, 16384→`80 80 01`.
Zig-zag examples: 0→0, −1→1, 1→2, −2→3, int.MinValue→`FF FF FF FF 0F`.

### 7.2 Protocol18 containers

- `int[] {1,2}` gives `49 02 02 04`.
- `byte[] {AA,BB}` gives `43 02 AA BB`.
- `bool[] {T,F,T,T,F,F,F,F,T}` gives `42 09 0D 01`.
- `Hashtable {(byte)255: "bob"}` gives `15 01 03 FF 07 03 62 6F 62`.
- PUN `Vector3(1,2,3)` (slim custom) gives `D6 0C 3F 80 00 00 40 00 00 00 40 40 00 00`.

### 7.3 Protocol18 messages

RaiseEvent request `{244: (byte)7, 245: "hi"}`:
```
F3 02 FD  02  F4 03 07  F5 07 02 68 69
^  ^  ^op ^n  ^Code=byte 7  ^Data="hi"
```
OperationResponse to JoinGame (226), ok, no debug message, `{254: 5}`:
```
F3 03 E2  00 00  08  01  FE 0B 05
```

### 7.4 Protocol16 equivalents

- RaiseEvent request: `F3 02 FD 00 02 F4 62 07 F5 73 00 02 68 69`.
- OperationResponse 226 ok, `{254: int 5}`: `F3 03 E2 00 00 2A 00 01 FE 69 00 00 00 05`.
- float 1.0: `66 3F 80 00 00`.
- `int[] {1,2}`: `79 00 02 69 00 00 00 01 00 00 00 02`.
- `byte[] {AA,BB}`: `78 00 00 00 02 AA BB`.
- `Hashtable {(byte)255: "bob"}`: `68 00 01 62 FF 73 00 03 62 6F 62`.
- `Dictionary<string,int> {"a":1}`: `44 73 69 00 01 00 01 61 00 00 00 01`.
- Vector3(1,2,3): `63 56 00 0C 3F 80 00 00 40 00 00 00 40 40 00 00`.

---

## 8. Encoding and decoding notes

- A decoded value should carry only its logical type, not the *wire type* (for example Int1 vs CompressedInt): the encoder picks the compact form, so round-trips are canonical rather than byte-identical.
- Hashtable entries should be kept in wire order on decode. Photon's .NET Hashtable order is not specified, so order must never be relied on semantically.
- Unknown type codes should be rejected and every length bounded against the remaining buffer. SE-P16 checks `length <= Available` for custom types, and T-P18 throws on short reads through `ReadExactly`/`checked` casts `[confirmed: SE-P16, T-P18]`.
- Lengths come from untrusted peers, so both codecs should be fuzzed.

## 9. Gaps / TODO

1. The exact Realtime 4 build of the LBP and LBC mirror. Only the PUN version (2.2) is known. It matters only for history: the current client uses Realtime 5.
2. Error codes 32759 and 32754. They are absent from the public SDK sources read here and from the 2026.4.1 client, so they are either retired or server-only. A Photon Server SDK would settle it.

What VRChat uses (protocol, auth mode, custom types) is in [photon-deep-transport.md](photon-deep-transport.md) and [photon-transport.md](photon-transport.md).

## Sources

Tag keys used above, with the GitHub URLs read (commit SHA prefix at time of reading):

| Key | URL | What it is |
|---|---|---|
| DLL | https://github.com/StumbleTTAdmin/097SG/blob/main/Photon3Unity3D.cs (940c97fe19) | IL2CPP signature dump of Photon3Unity3D.dll. Enums only (GpType for P16 and P18, EgMessageType, ConnectionProtocol, etc.) |
| SE-P16 | https://github.com/ServerEmus/Plugin.Photon/blob/main/Plugin.Photon/Protocols/Protocol16_OLD.cs (0f36a18edd) | Full P16 serializer and deserializer (C#, server emulator) |
| SE-P18 | https://github.com/ServerEmus/Plugin.Photon/blob/main/Plugin.Photon/Protocols/Protocol18.cs | Full P18 serializer and deserializer (C#). Its endianness for scalars is disputed (3.1) |
| SE-PROTO | https://github.com/ServerEmus/Plugin.Photon/blob/main/Plugin.Photon/Protocols/Protocol.cs | `Protocol.Serialize(short/int)` BE helpers |
| FP-PROTO | https://github.com/disctty/FakePhoton/blob/main/FakePhotonLib/Protocols/Protocol.cs (4531821274) | `Protocol.Serialize(float)` BE helper |
| T-P18 | https://github.com/Triky313/AlbionOnline-StatisticsAnalysis/blob/main/src/StatisticsAnalysisTool.Protocol18/Protocol18Deserializer.cs (8ad2067d96) | P18 deserializer used against live Albion traffic |
| T-TYPE | https://github.com/Triky313/AlbionOnline-StatisticsAnalysis/blob/main/src/StatisticsAnalysisTool.Protocol18/Protocol18Type.cs | P18 type-code enum |
| K-P18 | https://github.com/Kazxye/Loot-Logger-Albion-Online/blob/main/core/protocol18.py (5954a923e5) | Python P18 reader (`struct '<h' '<H' '<f' '<d'`) |
| K-DEC | https://github.com/Kazxye/Loot-Logger-Albion-Online/blob/main/core/photon_decoder.py | Message-type dispatch, encrypted = 131 |
| R-P18 | https://github.com/BongiornoND/RecToon/blob/main/2023/photon/protocol18.js (9e8e7ffa7b) | JS P18 reader and writer plus message envelope (0xF3, EgMessageType) |
| R-P16 | https://github.com/BongiornoND/RecToon/blob/main/2023/photon/protocol16.js | JS P16 reader and writer (BE) |
| ZP | https://github.com/Zpayer/KMP/blob/main/ExitGames.Client.Photon/Protocol18.js | Partial JS port. Used only for the slim range 128..228 |
| LBP | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonRealtime/Code/LoadbalancingPeer.cs (bfd8463ed9) | PUN2 / Realtime 4 LoadBalancingPeer: op, param, event and error codes, Op* builders, enums, AuthenticationValues |
| LBC | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonRealtime/Code/LoadBalancingClient.cs | Connection flow, NS host and ports, response and event handling |
| RH | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonRealtime/Code/RegionHandler.cs | GetRegions response parsing |
| PUN-CT | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonUnityNetworking/Code/CustomTypes.cs | PUN custom types W/V/Q/P |
| R5-ENUMS | https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/Enums.cs (fb3da5b6af) | Realtime 5.1.15 codes |
| R5-PORTS | https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/ProtocolPorts.cs | Realtime 5 port presets |
| R5-CLIENT | https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/RealtimeClient.cs | `NameServerHost = "ns.photonengine.io"` |
| R5-ERRINFO | https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/master/Assets/Photon/PhotonRealtime/Code/ErrorInfo.cs | ErrorInfo event reads `ParameterCode.Info` (218) as a string (added by the verifier) |
| WEBRPC | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonRealtime/Code/WebRpc.cs | WebFlags constants (added by the verifier) |
| PUN-NET | https://github.com/ModU-VR-Org/RoleplayU/blob/master/Assets/Photon/PhotonUnityNetworking/Code/PhotonNetwork.cs | `PunVersion = "2.2"` (added by the verifier) |
| SE-EXT | https://github.com/ServerEmus/Plugin.Photon/tree/main/Plugin.Photon/Extensions (ReaderExtension.cs, WriterExtension.cs) | Definitions of the `*Big` helpers (added by the verifier) |
| SE-EVT | https://github.com/ServerEmus/Plugin.Photon/blob/main/Plugin.Photon/Datas/EventData.cs | `SenderKey = 254`, `CustomDataKey = 245` (added by the verifier) |

Official docs referenced by the SDK comments (not fetched): https://doc.photonengine.com/en-us/realtime/current/reference/matchmaking-and-lobby and https://doc.photonengine.com/en-us/realtime/current/reference/custom-authentication

## Verification notes

An independent verifier re-read every cited source file on 2026-11-21, fetching each one with `gh api`, and checked each byte-level claim, constant and code against it. No Photon or VRChat server was contacted.

**Confirmed unchanged:**
- Enums: the P16 and P18 GpType enums (DLL, SE-P16, T-TYPE), EgMessageType, InitV3Flags, ConnectionProtocol, DeliveryMode and SerializationProtocol.
- Version bytes `01 06` and `01 08`.
- Protocol16: the big-endian layouts, the i16 counts, the i32 counts for byte[] and `n`, the typed debug message, and the SE-P16 writer omitting `0x73`.
- Protocol18:
  - varint and zig-zag code, including the 5-byte and 10-byte reader limits;
  - compact-int selection rules and the 1-byte parameter count;
  - bit-packed bool arrays and the custom, slim and custom-array layouts;
  - DictionaryArray order: header then count in SE-P18 and T-P18, count then header in R-P18.
- The envelope: `0xF3`, then `msgType & 0x7F`.
- PUN custom types W, V, Q and P, with BE payloads and Quaternion order w, x, y, z.
- All values of OperationCode, ParameterCode, EventCode, ErrorCode, GamePropertyKey, ActorProperties, EventCaching, ReceiverGroup, JoinMode, MatchmakingMode and LobbyType.
- NameServer hosts and every port number, from the R4 LBC and the R5 ProtocolPorts. One quirk: in the R5 source, the WSS-default preset method sets NameServer to `433`, while the field initializer uses 443. 433 looks like a typo in the source.
- The RaiseEvent parameter-building branches and the SetProperties layouts.
- Every test vector in section 7, all re-derived.

**Changed:**
- 3.1: SE-P18 is itself inconsistent. It writes float and double BE but reads the scalars LE. The `*Big` helpers were confirmed to byte-reverse.
- 3.3: R-P18 does not bound the slim range at 228; it accepts any code >= 128. The 228 bound comes from T-P18, SE-P18 and ZP.
- 3.8: the P18 DisconnectMessage layout is now filled in from SE-P18.
- 6.2: in AuthOnce modes, the master and game server re-auth uses op 231, not 230. The claim that GetRegions needs encryption already established was downgraded to `[uncertain]`.
- 6.3, encryption: the full Authenticate/AuthenticateOnce form is sent with `Encrypt = true`, not `IsEncryptionAvailable`.
- 6.3, parameters: clarified when 221, 216 and 214 are sent.
- 6.3, EncryptionMode: R5 defines only 0 and 13. Value 10 is commented out in R5 too.
- 6.3, auth types: Viveport 10 and NintendoSwitch 11 are already in the R4 mirror, so they are not R5 additions.
- 6.4 and 6.5: FindFriends also sends `2` FindFriendsOptions (int). Cluster 196 and FindFriendsOptions 2 also exist in R4, so they are not R5-only.
- 6.6, RoomOptionFlags: "PUN2 always sets 0x20, 0x02 and 0x01" was wrong. Only 0x01 is unconditional. 0x02 and 0x20 follow options that default to true, which gives 0x23 by default.
- 6.6, additions: R5's SuppressPlayerInfo 0x40, JoinRandomOrCreate parameters, and the WebFlags values.
- 6.7: SenderKey/CustomDataKey = 254/245 is confirmed in the SE reimplementation.
- 6.9: ErrorInfo (251) carries `218` Info as a string, confirmed from the R5 ErrorInfo.cs. This resolves a TODO.
- 6.10: noted that R5 omits AlreadyMatched and InvalidOperationCode.
- 2.4: added the SE-P16 DictionaryArray reader caveat about `0x2A`.
- 6 (intro): the R4 mirror is identified as PUN 2.2.

**Settled later by disassembly of the 2026.4.1 client (Photon 5.1.17.0):** P18 scalar endianness, FloatZero and DoubleZero never written, the 227/228 slim bounds, array-of-array dictionary headers, DictionaryArray order, the DisconnectMessage code, PhotonCodes values, the Init layout, and the EventData key defaults. The tags in the sections above give the method addresses.

**Still open:** the two items in section 9.
