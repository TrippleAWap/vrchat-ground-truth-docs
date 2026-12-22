// Format:  Photon value serialization ("GpBinary"): how one Photon value (scalar, string,
//          array, Hashtable, Dictionary, custom type, or nested operation/event) is encoded.
//          Sits between the transport (photon-transport.hpp, namespace photon_transport) and
//          the message layer (photon-messages.hpp, namespace photon_msg).
// Covers:  Protocol16 (GpBinaryV16, Init version bytes 01 06) and Protocol18 (GpBinaryV18,
//          Init version bytes 01 08). VRChat uses Protocol18 (docs/protocol/vrchat-photon.md §1);
//          Protocol16 is documented for completeness. Custom-type registries: PUN2, and VRChat
//          HIST-2021 (older client build); CURRENT VRChat registry is TODO.
//          Out of scope: the UDP commands carrying the bytes (photon-transport.hpp); the
//          F3 <msgType> envelope, top-level OperationRequest / OperationResponse / EventData /
//          DisconnectMessage bodies and every Photon code enum (photon-messages.hpp); VRChat
//          payloads carried inside these values (vrchat-events.hpp, vrchat-movement.hpp).
// Order:   Protocol16: every multi-byte integer, float and double is big-endian; lengths and
//          counts are i16 BE (max 32767) except byte[] and the legacy 'n' int[] (i32 BE);
//          negative counts are an error. Protocol18: every fixed-width multi-byte scalar (i16,
//          u16, f32, f64, also inside arrays) is little-endian; lengths and counts are varint
//          (LEB128, unsigned, no zigzag, max 5 bytes = u32); int and long values are zigzag
//          varints or one of the compact 1-/2-byte forms; the parameter-table count is one u8.
//          Custom-type payloads are opaque bytes whose byte order is set by the registered
//          codec; every known codec (PhotonCustomTypeCode) is big-endian in both protocols.
//          Strings: UTF-8 with a byte-length prefix, no terminator; invalid UTF-8 is an error.
//          f32/f64 are IEEE-754 bit patterns. No alignment or padding anywhere.
//          Protocol18 varint: 7 bits per byte, least-significant group first, bit 0x80 = more
//          bytes follow; readers stop after 5 bytes for 32-bit and 10 bytes for 64-bit values;
//          overflow is an error. Zigzag: enc32(v) = (v << 1) ^ (v >> 31),
//          enc64(v) = (v << 1) ^ (v >> 63), dec(u) = (u >> 1) ^ -(u & 1).
//          Members of variable records hold decoded values (byte order already applied).
// Sources: docs/protocol/photon-serialization.md (research spec from public open-source
//          Photon/PUN code; source keys SE-P16, SE-P18, R-P16, R-P18, T-P18, K-P18, DLL, PUN-CT
//          are listed there), docs/protocol/photon-codes-reference.md,
//          docs/protocol/vrchat-photon.md §1-1.1. No captures: none of the sources has hex
//          test vectors for these encodings.
// Notes:   A typed value is a u8 type code followed by its payload; an untyped value is the
//          payload alone. Payload = scalar bytes | length/count prefix + elements (untyped or
//          typed) | container header (Dictionary key/value types, array element type, custom
//          code) + body. Nested messages = type code (P16 'q'/'p'/'e', P18 0x18/0x19/0x1A) +
//          message body (the same layout as the top-level body in photon-messages.hpp).
//          Containers, Protocol16 vs Protocol18:
//            Hashtable   'h'  i16 n, n x (typed k, typed v)    0x15  varint n, n x (typed k, typed v)
//            Dictionary  'D'  kT vT i16 n, entries             0x14  header, varint n, entries
//            object[]    'z'  i16 n, n x typed                 0x17  varint n, n x typed
//            T[]         'y'  i16 n, elemT, n x untyped        0x40 | elemCode, varint n, n x untyped
//            custom      'c'  code, i16 len, bytes             0x13 code / 0x80 + code, varint len, bytes
//          Protocol18 varint examples: 0 = 00, 127 = 7F, 128 = 80 01, 300 = AC 02,
//          16384 = 80 80 01. Custom-type payloads (vectors, quaternions, players) are big-endian
//          in both protocols because the registered codecs write them that way.
// TODO:    open questions:
//          1. P18 OperationResponse return_code byte order: LE here, consistent with
//             photon-serialization.md §3.8, [uncertain]; photon-codes-reference.md §2 says i16 BE.
//             Every captured response cited has return code 0, which does not distinguish.
//             Confirm with a non-zero return code capture (e.g. the failing op226 with 32752).
//          2. P18 DisconnectMessage code byte order: assumed LE; the only source (SE-P18) reads BE.
//          3. FloatZero / DoubleZero (32 / 33) on write: readers accept them; whether the official
//             library emits them is uncertain.
//          4. Slim custom upper bound 228 vs 227: writers only produce 128..227; readers accept up
//             to 228 (photon-serialization.md §3.3). [uncertain]
//          5. P18 array-of-array Dictionary value headers (40 ...): treated as an invalid
//             dictionary value type because the two public sources disagree (§3.6). Verify
//             against the official DLL.
//          6. P16 dynamic marker 0x2A in Dictionary[] headers: 0 and 0x2A are accepted everywhere;
//             the SE-P16 reference treats only 0 as dynamic in DictionaryArray. Writers emit 0.
//          7. Debug message empty-string asymmetry: P16 encodes an empty debug message as null
//             (2A), P18 as 07 00, so P16 cannot distinguish an empty message from a missing one.
//             Matches §2.5 for P16; P18 behaviour for empty strings is not specified there.
//          8. Null Hashtable keys: a writer can emit a null key, but readers drop null-key entries
//             (matches SE-P16), so encode-then-decode is lossy for such tables.
//          9. photon-codes-reference.md §3 lists only 128 CustomTypeSlim; photon-serialization.md
//             §3.3 treats it as the range 128..228; this header follows §3.3.
//          10. VRChat custom types (CURRENT): whether the current client still registers 'd'
//              Vector2 and 'e' Vector4, and which Quaternion order it uses
//              (docs/protocol/vrchat-photon.md §1.1, HIST-2021 only).
//          11. No real example bytes: every hex dump in photon-serialization.md §7 is derived by
//              hand from the rules, not captured, so there are no examples or bit_cast checks.
//              Add one from a capture.
// History: 2026-12-21 P18TypeCode Int1_ / Int2_ / L1_ / L2_ renamed Int1Neg / Int2Neg / L1Neg / L2Neg (the
//                     trailing underscore collides in C# and Go); Photon names kept in the comments
//          2026-12-21 moved the overview and open questions of photon-serialization.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 converted from photon-serialization.md to a plain C++ header; no layout changes
//
// Typed vs untyped: a typed value is a type-code byte + payload (P16TypedValue /
// P18TypedValue). An untyped value is the payload alone; it appears where a container
// header already fixed the type (array elements, fixed-type Dictionary keys/values).
//
// Modelling choice for recursion: a typed value's payload can itself be a container of
// typed values (Hashtable, object[], Dictionary, nested operation). P16TypedValue and
// P18TypedValue therefore keep the type code plus the payload as raw bytes; the payload's
// layout is the struct the type-code enum names (P16Hashtable, P18String, ...). This keeps
// the header standard C++ with no cyclic std::variant, and every container struct below
// still models its own elements completely.
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace photon_ser {

// ---------------------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------------------

// docs/protocol/photon-serialization.md §2.1 (Protocol16.GpType enum)
// ASCII-letter type codes. Payload widths are big-endian. Any other byte is an error
// ("unknown type code").
enum class P16TypeCode : std::uint8_t {
    Unknown           = 0,   // read as null. In a Dictionary header: "object" (each key/value typed). Never written as a value
    Null              = 42,  // '*' 0x2A. No payload. Also accepted as "object" in a Dictionary header; writers only emit 0 there
    Dictionary        = 68,  // 'D'. P16Dictionary
    StringArray       = 97,  // 'a'. P16StringArray
    Byte              = 98,  // 'b'. u8
    Custom            = 99,  // 'c'. P16Custom
    Double            = 100, // 'd'. f64 BE
    EventData         = 101, // 'e'. nested event, P16OperationRequestValue layout
    Float             = 102, // 'f'. f32 BE
    Hashtable         = 104, // 'h'. P16Hashtable
    Integer           = 105, // 'i'. i32 BE
    Short             = 107, // 'k'. i16 BE
    Long              = 108, // 'l'. i64 BE
    IntegerArray      = 110, // 'n'. legacy int[]: P16LegacyIntArray. Read only; writers use 'y' + 'i'
    Boolean           = 111, // 'o'. u8; reader: any non-zero is true; writer emits 0/1
    OperationResponse = 112, // 'p'. nested response, P16OperationResponseValue
    OperationRequest  = 113, // 'q'. nested request, P16OperationRequestValue
    String            = 115, // 's'. P16String
    ByteArray         = 120, // 'x'. P16ByteArray
    Array             = 121, // 'y'. typed array: P16TypedArray
    ObjectArray       = 122, // 'z'. P16ObjectArray
};

// docs/protocol/photon-serialization.md §3.3, §3.4 (writer selection)
// Payload widths are little-endian. Typed array codes are 0x40 OR element code
// (0x43 = 0x40 OR Byte). Codes 1, 22, 35..63, 65, 72, 75..82, 86..127 and 229..255 are not
// defined; readers return an error.
//
// Typed int writer selection (long uses the same ranges with codes LongZero / L1 / L2 /
// L1Neg / L2Neg / CompressedLong):
//   0              -> IntZero (1E)
//   1..255         -> Int1 (0B) + u8
//   256..65535     -> Int2 (0D) + u16 LE
//   -255..-1       -> Int1Neg (0C) + u8 of -v
//   -65535..-256   -> Int2Neg (0E) + u16 LE of -v
//   anything else  -> CompressedInt (09) + zigzag varint
// Other typed scalars: byte 0 = ByteZero (22), else 03 + u8; short 0 = ShortZero (1D), else
// 04 + i16 LE; bool = BooleanTrue (1C) / BooleanFalse (1B); float / double = 05 / 06 + LE bits
// (see FloatZero). Readers accept every form above for the matching type, so round trips are
// canonical, not byte-identical.
enum class P18TypeCode : std::uint8_t {
    Unknown             = 0,    // only valid in a Dictionary header: "object" (each key/value typed). Not a value code
    Boolean             = 2,    // u8, non-zero = true. Writers use 27/28 when typed; 2 is written only as a fixed Dictionary value type
    Byte                = 3,    // u8. Typed writer uses 34 for 0
    Short               = 4,    // i16 LE. Typed writer uses 29 for 0
    Float               = 5,    // f32 LE
    Double              = 6,    // f64 LE
    String              = 7,    // P18String
    Null                = 8,    // no payload
    CompressedInt       = 9,    // zigzag varint (signed, 32-bit, max 5 bytes)
    CompressedLong      = 10,   // zigzag varint (signed, 64-bit, max 10 bytes)
    Int1                = 11,   // u8 b; value = +b
    Int1Neg             = 12,   // u8 b; value = -b (Photon name Int1_)
    Int2                = 13,   // u16 LE u; value = +u
    Int2Neg             = 14,   // u16 LE u; value = -u (Photon name Int2_)
    L1                  = 15,   // u8 b; long value = +b
    L1Neg               = 16,   // u8 b; long value = -b (Photon name L1_)
    L2                  = 17,   // u16 LE u; long value = +u
    L2Neg               = 18,   // u16 LE u; long value = -u (Photon name L2_)
    Custom              = 19,   // full custom form: P18Custom
    Dictionary          = 20,   // P18Dictionary
    Hashtable           = 21,   // P18Hashtable
    ObjectArray         = 23,   // P18ObjectArray
    OperationRequest    = 24,   // nested request, P18OperationRequestValue
    OperationResponse   = 25,   // nested response, P18OperationResponseValue
    EventData           = 26,   // nested event, P18OperationRequestValue layout
    BooleanFalse        = 27,   // no payload; false
    BooleanTrue         = 28,   // no payload; true
    ShortZero           = 29,   // no payload; (short)0
    IntZero             = 30,   // no payload; 0
    LongZero            = 31,   // no payload; 0L
    FloatZero           = 32,   // no payload; 0.0f. Always read. [uncertain] whether writers emit it (see TODO in the top comment)
    DoubleZero          = 33,   // no payload; 0.0. Always read. [uncertain] whether writers emit it, as FloatZero
    ByteZero            = 34,   // no payload; (byte)0
    Array               = 0x40, // 64. array of arrays: P18ArrayOfArrays
    BooleanArray        = 0x42, // 66. P18BooleanArray
    ByteArray           = 0x43, // 67. P18ByteArray
    ShortArray          = 0x44, // 68. P18FixedWidthArray, element i16 LE
    FloatArray          = 0x45, // 69. P18FixedWidthArray, element f32 LE
    DoubleArray         = 0x46, // 70. P18FixedWidthArray, element f64 LE
    StringArray         = 0x47, // 71. P18StringArray
    CompressedIntArray  = 0x49, // 73. P18CompressedIntArray, int[]
    CompressedLongArray = 0x4A, // 74. P18CompressedIntArray layout, long[]
    CustomTypeArray     = 0x53, // 83. P18CustomTypeArray
    DictionaryArray     = 0x54, // 84. P18DictionaryArray
    HashtableArray      = 0x55, // 85. P18HashtableArray
    CustomTypeSlim      = 0x80, // 128. first of the range 0x80..0xE4 (128..228): slim custom form,
                                // custom code = value - 128: P18CustomSlim. Writers emit 128..227
                                // (code < 100). [uncertain] readers accept up to 228 per
                                // photon-serialization.md §3.3; photon-codes-reference.md §3 lists only 128
    CustomTypeSlimMax   = 0xE4, // 228. [uncertain] last slim code readers accept by default (see CustomTypeSlim)
};

// docs/protocol/photon-serialization.md §5 (PUN2), docs/protocol/vrchat-photon.md §1.1 (HIST-2021)
// The custom code carried by P16Custom / P18Custom / P18CustomSlim. PUN registers W/V/Q/P;
// HIST-2021 VRChat registers V/Q/P/d/e. A custom code with no registered codec is carried as
// raw bytes. VRChat's own view of these codes is VrcCustomTypeCode in vrchat-events.hpp
// (namespace vrc_events).
enum class PhotonCustomTypeCode : std::uint8_t {
    Player     = 80,  // 'P' 0x50. PhotonPlayer. PUN and HIST-2021 VRChat
    Quaternion = 81,  // 'Q' 0x51. PhotonQuaternion. [uncertain] component order differs by registry:
                      // PUN w,x,y,z; HIST-2021 VRChat x,y,z,w; CURRENT TODO
    Vector3    = 86,  // 'V' 0x56. PhotonVector3. PUN and HIST-2021 VRChat
    PunVector2 = 87,  // 'W' 0x57. PhotonVector2. PUN only
    VrcVector2 = 100, // 'd' 0x64. PhotonVector2. HIST-2021 VRChat. [uncertain] TODO whether the CURRENT
                      // client still registers it. Code >= 100, so P18 writes the full form 13 64 ...
    VrcVector4 = 101, // 'e' 0x65. PhotonVector4. HIST-2021 VRChat. [uncertain] CURRENT status TODO.
                      // P18 full form 13 65 ...
};

// docs/protocol/photon-serialization.md §1 (SerializationProtocol enum)
// No wire byte; the std::uint8_t underlying type is notional. The protocol is announced by
// the two version bytes in the Init command (photon-transport.hpp, namespace
// photon_transport, enum InitSerializationProtocol).
enum class PhotonSerializationProtocol : std::uint8_t {
    Protocol16 = 0, // GpBinaryV16. Init version bytes 01 06
    Protocol18 = 1, // GpBinaryV18. Init version bytes 01 08. VRChat uses this
};

// ---------------------------------------------------------------------------------------
// Custom-type payloads (fixed size, big-endian in both protocols)
// ---------------------------------------------------------------------------------------

#pragma pack(push, 1)

// docs/protocol/photon-serialization.md §5; docs/protocol/vrchat-photon.md §1.1
// Custom code 'W' (PUN) or 'd' (HIST-2021 VRChat). Any other payload length is an error.
struct PhotonVector2 {                 // 0x08 bytes
    std::uint32_t x;                   // 0x00 BE float
    std::uint32_t y;                   // 0x04 BE float
};
static_assert(sizeof(PhotonVector2) == 0x08);
static_assert(offsetof(PhotonVector2, y) == 0x04);

// docs/protocol/photon-serialization.md §5
// Custom code 'V'.
struct PhotonVector3 {                 // 0x0C bytes
    std::uint32_t x;                   // 0x00 BE float
    std::uint32_t y;                   // 0x04 BE float
    std::uint32_t z;                   // 0x08 BE float
};
static_assert(sizeof(PhotonVector3) == 0x0C);
static_assert(offsetof(PhotonVector3, y) == 0x04);
static_assert(offsetof(PhotonVector3, z) == 0x08);

// docs/protocol/vrchat-photon.md §1.1
// Custom code 'e' (HIST-2021 VRChat only). [uncertain] CURRENT use TODO.
struct PhotonVector4 {                 // 0x10 bytes
    std::uint32_t x;                   // 0x00 BE float
    std::uint32_t y;                   // 0x04 BE float
    std::uint32_t z;                   // 0x08 BE float
    std::uint32_t w;                   // 0x0C BE float
};
static_assert(sizeof(PhotonVector4) == 0x10);
static_assert(offsetof(PhotonVector4, y) == 0x04);
static_assert(offsetof(PhotonVector4, z) == 0x08);
static_assert(offsetof(PhotonVector4, w) == 0x0C);

// docs/protocol/photon-serialization.md §5 (PUN); docs/protocol/vrchat-photon.md §1.1 (HIST-2021)
// Custom code 'Q'. [uncertain] component order differs between PUN (Wxyz, default) and
// HIST-2021 VRChat (Xyzw); which order the CURRENT VRChat client uses is TODO.
struct PhotonQuaternion {              // 0x10 bytes
    std::uint32_t c0;                  // 0x00 BE float. PUN: w. HIST-2021 VRChat: x
    std::uint32_t c1;                  // 0x04 BE float. PUN: x. HIST-2021 VRChat: y
    std::uint32_t c2;                  // 0x08 BE float. PUN: y. HIST-2021 VRChat: z
    std::uint32_t c3;                  // 0x0C BE float. PUN: z. HIST-2021 VRChat: w
};
static_assert(sizeof(PhotonQuaternion) == 0x10);
static_assert(offsetof(PhotonQuaternion, c1) == 0x04);
static_assert(offsetof(PhotonQuaternion, c2) == 0x08);
static_assert(offsetof(PhotonQuaternion, c3) == 0x0C);

// docs/protocol/photon-serialization.md §5
// Custom code 'P'.
struct PhotonPlayer {                  // 0x04 bytes
    std::int32_t actor_number;         // 0x00 BE. Photon actor number
};
static_assert(sizeof(PhotonPlayer) == 0x04);

#pragma pack(pop)

// ---------------------------------------------------------------------------------------
// Protocol16 (all multi-byte values BE)
// ---------------------------------------------------------------------------------------

// docs/protocol/photon-serialization.md §2.2
struct P16TypedValue {                         // variable size; parse in member order
    P16TypeCode               type_code;       // 0x00
    std::vector<std::uint8_t> payload;         // 0x01 layout selected by type_code (the struct
                                               // P16TypeCode names); its length follows from that
                                               // layout, no separate prefix. Empty for Null / Unknown
};

// docs/protocol/photon-serialization.md §2.1-2.2
// Typed form: 73 + this.
struct P16String {
    std::string text;                          // 0x00 i16 BE byte length (0..32767; negative = error),
                                               // then UTF-8 bytes, no terminator
};

// docs/protocol/photon-serialization.md §2.1
// Typed form: 78 + this.
struct P16ByteArray {
    std::vector<std::uint8_t> data;            // 0x00 i32 BE byte count (negative = error), then raw bytes
};

// docs/protocol/photon-serialization.md §2.1
// Typed form: 6E + this. Read only; the writer emits int[] as P16TypedArray with element 'i'.
struct P16LegacyIntArray {
    std::vector<std::int32_t> items;           // 0x00 i32 BE count, then count x i32 BE
};

// docs/protocol/photon-serialization.md §2.1, §2.3
// Typed form: 61 + this. The reader also accepts 79 count 73 ... (typed array of 's') as string[].
struct P16StringArray {
    std::vector<P16String> items;              // 0x00 i16 BE count, then count x untyped P16String
};

// docs/protocol/photon-serialization.md §2.1-2.2
// Typed form: 7A + this.
struct P16ObjectArray {
    std::vector<P16TypedValue> items;          // 0x00 i16 BE count, then count x P16TypedValue
};

// docs/protocol/photon-serialization.md §2.1-2.2
// Typed form: 68 + this. Entry order is preserved (decoded Hashtable is a Vec).
struct P16Hashtable {
    std::vector<P16TypedValue> entries;        // 0x00 i16 BE count of entries, then 2 x count
                                               // P16TypedValue: key, value, key, value, ...
                                               // Entries whose key decodes to null are dropped on read
};

// docs/protocol/photon-serialization.md §2.4
// Typed form: 44 + this. Allowed header types (reader and writer): 0, 0x2A (read only),
// o b k i l f d s x a z h c. 'D' and 'y' are rejected (Protocol16 cannot nest Dictionary or
// arrays directly; nest through object). Writers reject a null key.
struct P16Dictionary {                         // variable size; parse in member order
    P16TypeCode                key_type;       // 0x00 0 or 0x2A = object (keys typed)
    P16TypeCode                value_type;     // 0x01 0 or 0x2A = object (values typed)
    std::vector<P16TypedValue> entries;        // 0x02 i16 BE count of entries, then count x (key, value):
                                               // each is a typed P16TypedValue if its header type is
                                               // object, else the untyped payload of that type (then
                                               // type_code = the header type, not on the wire).
                                               // Null-key entries are dropped on read
};

// docs/protocol/photon-serialization.md §2.3
// Typed form: 79 + this. Element payloads by element_type:
//   'b': count bytes (byte[]); 'o': count bytes, non-zero = true (bool[]).
//   'k', 'i', 'l', 'f', 'd': count x i16/i32/i64/f32/f64 BE. 'i' is how the writer encodes int[].
//   's': count x P16String (read as string[]).
//   'h': count x P16Hashtable (Hashtable[]).
//   'c': count x (i16 BE len, bytes[len]) for the one custom code in the header.
//   'D': count x (i16 BE entry count, entries) sharing the one header (Dictionary[]).
//   'a', 'z', 'x', 'y': array of arrays; each element is the untyped payload of that code
//     ('y' elements repeat count + element type, without the leading 79). An empty array of
//     arrays is written with element type 'z'.
struct P16TypedArray {                                     // variable size; parse in member order
    std::int16_t                         num_items;        // 0x00 i16 BE element count
    P16TypeCode                          element_type;     // 0x02 type of every element
    std::optional<PhotonCustomTypeCode>  custom_code;      // 0x03 only if element_type == 'c'
    std::optional<P16TypeCode>           key_type;         // only if element_type == 'D'
    std::optional<P16TypeCode>           value_type;       // only if element_type == 'D'
    std::vector<std::vector<std::uint8_t>> items;          // count = num_items; each the untyped payload
                                                           // of element_type, raw (list above)
};

// docs/protocol/photon-serialization.md §2.6
// Typed form: 63 + this. Untyped (fixed Dictionary type 'c'): same layout.
struct P16Custom {                             // variable size; parse in member order
    PhotonCustomTypeCode      custom_code;     // 0x00
    std::vector<std::uint8_t> payload;         // 0x01 i16 BE byte length, then bytes; decoded by the
                                               // registered codec (PhotonVector3, ...), else kept raw
};

// docs/protocol/photon-serialization.md §2.5
// One entry of P16ParameterTable. Parameter codes: photon-messages.hpp (namespace photon_msg).
struct P16Parameter {                          // variable size; parse in member order
    std::uint8_t  code;                        // 0x00 parameter code
    P16TypedValue value;                       // 0x01
};

// docs/protocol/photon-serialization.md §2.5
struct P16ParameterTable {
    std::vector<P16Parameter> params;          // 0x00 i16 BE count, then count x P16Parameter; empty = 00 00
};

// docs/protocol/photon-serialization.md §2.5
// Nested value form: 71 (request) or 65 (EventData) + this. Identical to the top-level body
// in photon-messages.hpp (namespace photon_msg).
struct P16OperationRequestValue {              // variable size; parse in member order
    std::uint8_t      code;                    // 0x00 operation code ('q') or event code ('e')
    P16ParameterTable params;                  // 0x01
};

// docs/protocol/photon-serialization.md §2.5
// Nested value form: 70 + this.
struct P16OperationResponseValue {             // variable size; parse in member order
    std::uint8_t               code;           // 0x00 operation code answered
    std::int16_t               return_code;    // 0x01 BE. 0 = Ok
    std::optional<std::string> debug_message;  // 0x03 typed value: 2A = absent, or 73 + P16String.
                                               // Writer emits 2A for null AND empty string
    P16ParameterTable          params;         // P16ParameterTable: i16 BE count, then count x P16Parameter
};

// ---------------------------------------------------------------------------------------
// Protocol18 (fixed-width multi-byte scalars LE; lengths and counts varint)
// ---------------------------------------------------------------------------------------

// docs/protocol/photon-serialization.md §3.3
struct P18TypedValue {                         // variable size; parse in member order
    P18TypeCode               type_code;       // 0x00
    std::vector<std::uint8_t> payload;         // 0x01 layout selected by type_code (the struct or
                                               // scalar P18TypeCode names); its length follows from
                                               // that layout, no separate prefix. Empty for the
                                               // zero-payload codes (Null, 1B..22)
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 07 + this.
struct P18String {
    std::string text;                          // 0x00 varint (LEB128, unsigned, max 5 bytes) byte
                                               // length, not zigzag; then UTF-8 bytes
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 43 + this.
struct P18ByteArray {
    std::vector<std::uint8_t> data;            // 0x00 varint (LEB128, unsigned, max 5 bytes) byte count,
                                               // then raw bytes
};

// docs/protocol/photon-serialization.md §3.5
// Typed form: 42 + this.
struct P18BooleanArray {
    std::vector<std::uint8_t> values;          // 0x00 varint (LEB128, unsigned, max 5 bytes) count of
                                               // booleans, then (count + 7) / 8 bytes; element i =
                                               // byte i/8, bit 1 << (i%8) (LSB first). Unused high
                                               // bits of the last byte are written 0, ignored on read.
                                               // Decoded: one entry per boolean, 0 or 1
};

// docs/protocol/photon-serialization.md §3.3
// Typed forms 44 / 45 / 46 + this.
struct P18FixedWidthArray {
    std::variant<std::vector<std::int16_t>,    // 0x00 tag = type code: 44 short[] (i16 LE),
                 std::vector<float>,           //      45 float[] (f32 LE), 46 double[] (f64 LE).
                 std::vector<double>> items;   //      varint (LEB128, unsigned, max 5 bytes) count,
                                               //      then count x element
};

// docs/protocol/photon-serialization.md §3.3
// Typed forms 49 / 4A + this.
struct P18CompressedIntArray {
    std::variant<std::vector<std::int32_t>,    // 0x00 tag = type code: 49 int[], 4A long[].
                 std::vector<std::int64_t>> items; //   varint (LEB128, unsigned, max 5 bytes) count,
                                               //      then count x zigzag varint (signed; 32-bit for
                                               //      49, 64-bit for 4A). No Int1/Int2 compact forms
                                               //      inside arrays
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 47 + this.
struct P18StringArray {
    std::vector<P18String> items;              // 0x00 varint (LEB128, unsigned, max 5 bytes) count,
                                               // then count x untyped P18String
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 17 + this.
struct P18ObjectArray {
    std::vector<P18TypedValue> items;          // 0x00 varint (LEB128, unsigned, max 5 bytes) count,
                                               // then count x P18TypedValue
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 40 + this. Same layout as P18ObjectArray; the reader does not check that
// elements are arrays.
struct P18ArrayOfArrays {
    std::vector<P18TypedValue> items;          // 0x00 varint (LEB128, unsigned, max 5 bytes) count,
                                               // then count x P18TypedValue (normally an array)
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 15 + this.
struct P18Hashtable {
    std::vector<P18TypedValue> entries;        // 0x00 varint (LEB128, unsigned, max 5 bytes) count of
                                               // entries, then 2 x count P18TypedValue: key, value, ...
                                               // Null-key entries are dropped on read
};

// docs/protocol/photon-serialization.md §3.3
// Typed form: 55 + this.
struct P18HashtableArray {
    std::vector<P18Hashtable> items;           // 0x00 varint (LEB128, unsigned, max 5 bytes) number of
                                               // tables, then count x untyped P18Hashtable body
};

// docs/protocol/photon-serialization.md §3.6
// 2 bytes, or more when nested. Key types (reader accepts all; writer emits the first code
// of each): byte 03/22, short 04/1D, float 05/20, double 06/21, string 07,
// int 09/0B/0C/0D/0E/1E, long 0A/0F/10/11/12/1F. Bool is not a valid key type.
// Value types: every key type plus bool 02/1B/1C (writer 02), custom 13 or slim 80..E4,
// 15, 17, 42, 43, 44, 45, 46, 47, 49, 4A, 53, 54, 55, and 14 (nested).
// [uncertain] 40 (array of arrays) is rejected because the public sources disagree (§3.6);
// TODO verify against the official DLL.
// A header whose key AND value types both have zero-width payloads (1B..22) is rejected as
// a resource-exhaustion guard.
struct P18DictionaryHeader {                           // variable size; parse in member order
    P18TypeCode                      key_type;         // 0x00 0 = object, or a key type (above)
    P18TypeCode                      value_type;       // 0x01 0 = object, or a value type (above);
                                                       //      0x14 = nested header follows
    std::vector<P18DictionaryHeader> nested;           // 0x02 only if value_type == Dictionary (0x14):
                                                       // exactly one nested header, recursively; else
                                                       // empty. A vector because std::optional<Self>
                                                       // does not compile
};

// docs/protocol/photon-serialization.md §3.6
// Typed form: 14 + this. Untyped payloads by header type:
//   bool 02                 u8 0/1
//   byte 03                 u8
//   short 04                i16 LE
//   int 09, long 0A         zigzag varint (signed; no compact forms)
//   float 05, double 06     f32 / f64 LE
//   zero codes 1B..22       nothing (value is the constant)
//   0B..12                  same payload as the typed compact form
//   custom 13               u8 code + varint (LEB128, unsigned, max 5 bytes) len + bytes
//   slim 80+c               varint (LEB128, unsigned, max 5 bytes) len + bytes (code is implied)
//   14 (nested)             a full P18Dictionary INCLUDING its own header; must equal the
//                           nested header declared by the outer one
//   any container           its body without the type byte
struct P18Dictionary {                         // variable size; parse in member order
    P18DictionaryHeader        header;         // 0x00 key/value types
    std::vector<P18TypedValue> entries;        // varint (LEB128, unsigned, max 5 bytes) count of
                                               // entries, then count x (key, value): typed
                                               // P18TypedValue if the header type is 0, else the
                                               // untyped payload (table above; then type_code = the
                                               // header type, not on the wire). Null-key entries
                                               // dropped on read; writer rejects null keys
};

// docs/protocol/photon-serialization.md §3.6
// Typed form: 54 + this. Header comes BEFORE the count.
struct P18DictionaryArray {                                // variable size; parse in member order
    P18DictionaryHeader                     header;        // 0x00 shared by every dictionary
    std::vector<std::vector<P18TypedValue>> items;         // varint (LEB128, unsigned, max 5 bytes)
                                                           // number of dictionaries, then per dictionary:
                                                           // varint (LEB128, unsigned, max 5 bytes) entry
                                                           // count, then entries as in P18Dictionary
                                                           // (key, value, ...)
};

// docs/protocol/photon-serialization.md §3.7
// Typed form: 13 + this. The writer uses it for codes >= 100; readers accept it for any code.
struct P18Custom {                             // variable size; parse in member order
    PhotonCustomTypeCode      custom_code;     // 0x00
    std::vector<std::uint8_t> payload;         // 0x01 varint (LEB128, unsigned, max 5 bytes) byte length,
                                               // then bytes; decoded by the registered codec, else raw
};

// docs/protocol/photon-serialization.md §3.3, §3.7
// The typed form itself: the type code carries the custom code.
struct P18CustomSlim {                         // variable size; parse in member order
    std::uint8_t              type_code;       // 0x00 0x80 + custom code (PhotonCustomTypeCode);
                                               // written for custom codes 0..99
    std::vector<std::uint8_t> payload;         // 0x01 varint (LEB128, unsigned, max 5 bytes) byte length,
                                               // then custom payload
};

// docs/protocol/photon-serialization.md §3.7
// Typed form: 53 + this.
struct P18CustomTypeArray {                                // variable size; parse in member order
    std::uint32_t                          num_items;      // 0x00 varint (LEB128, unsigned, max 5 bytes)
                                                           // element count
    PhotonCustomTypeCode                   custom_code;    // u8, shared by every element
    std::vector<std::vector<std::uint8_t>> items;          // count = num_items; each varint (LEB128,
                                                           // unsigned, max 5 bytes) len, then len bytes
};

// docs/protocol/photon-serialization.md §3.8
// One entry of P18ParameterTable. Parameter codes: photon-messages.hpp (namespace photon_msg).
struct P18Parameter {                          // variable size; parse in member order
    std::uint8_t  code;                        // 0x00 parameter code
    P18TypedValue value;                       // 0x01
};

// docs/protocol/photon-serialization.md §1, §3.8
struct P18ParameterTable {
    std::vector<P18Parameter> params;          // 0x00 u8 count (max 255; writer errors above), then
                                               // count x P18Parameter; empty = 00
};

// docs/protocol/photon-serialization.md §3.8
// Nested value form: 18 (request) or 1A (EventData) + this.
struct P18OperationRequestValue {              // variable size; parse in member order
    std::uint8_t      code;                    // 0x00 operation code (18) or event code (1A)
    P18ParameterTable params;                  // 0x01
};

// docs/protocol/photon-serialization.md §3.8
// Nested value form: 19 + this.
struct P18OperationResponseValue {             // variable size; parse in member order
    std::uint8_t               code;           // 0x00 operation code answered
    std::int16_t               return_code;    // 0x01 LE. 0 = Ok. [uncertain] byte order: LE per
                                               // docs/protocol/photon-serialization.md §3.8, i16 BE per
                                               // docs/protocol/photon-codes-reference.md §2; every
                                               // captured response cited has return code 0. TODO
                                               // confirm with a non-zero return code capture
    std::optional<std::string> debug_message;  // 0x03 typed value: 08 = absent (null), or 07 + P18String;
                                               // an empty string is 07 00
    P18ParameterTable          params;         // P18ParameterTable: u8 count, then count x P18Parameter
};

} // namespace photon_ser

// No example bytes: docs/protocol/photon-serialization.md §7 says its test vectors are
// derived by hand from the rules, not captured, and no capture of these encodings is cited.
