// Format:  Photon reliable-UDP transport (a modified eNet): the datagram that carries every
//          Photon message between a client and the Photon NameServer, Master and Game servers.
//          Lowest layer; the message bodies it carries are in photon-messages.hpp.
// Covers:  datagram header (plain, CRC, encrypted), the 12-byte command header and every
//          command, fragmentation, the 2-byte F3 message header inside Send* payloads, the
//          legacy Init / InitResponse, payload encryption with Diffie-Hellman ExchangeKeys, and
//          the two datagram-encryption envelopes (CBC+HMAC, GCM). Versions are Photon .NET
//          client library builds: Photon3Unity3D 4.1.1.6 ("L") and 4.1.8.14 ("M") decompiles,
//          as read in docs/protocol/photon-transport.md. VRChat's own build (Photon 5.1.17) is
//          not confirmed against all of it; see the [uncertain] marks.
//          Out of scope: GpBinary value encoding (photon-serialization.hpp); OperationRequest /
//          OperationResponse / Event / DisconnectReason bodies and the Photon code enums
//          (photon-messages.hpp); VRChat event payloads (vrchat-events.hpp, vrchat-movement.hpp);
//          EasyAntiCheat/EOS internals; InitV3 (0xF5 magic) and the HTTP-style token Init
//          (TODO, layouts only in docs/protocol/photon-transport.md §6); TCP and WebSocket
//          framing (TODO, see docs/protocol/photon-transport.md §10).
// Order:   big-endian throughout; every multi-byte member is marked BE. Fixed structs hold the
//          raw wire bytes (byte-swap BE members on a little-endian host); variable structs hold
//          decoded values. No alignment or padding: commands follow each other back to back,
//          each command's `length` gives its size. Offsets in Cmd* structs count from the start
//          of the command, so the common PhotonCommandHeader is always 0x00..0x0B.
//          Strings: only the Init AppId (one byte per UTF-16 code unit, low byte kept).
// Sources: docs/protocol/photon-transport.md (decompiles L 4.1.1.6 and M 4.1.8.14 of
//          Photon3Unity3D, AutoDruid/photon-parser test vectors), docs/protocol/photon-deep-transport.md,
//          docs/protocol/client-behavior.md §5 (VRChat GCM datagram encryption).
// History: 2026-12-21 converted from photon-transport.md to a plain C++ header; no layout changes.
//          2026-12-19 created as docs/formats/photon-transport.md.
#pragma once
#include <array>    // example checks
#include <bit>      // example checks
#include <cstddef>  // offsetof
#include <cstdint>
#include <optional>
#include <vector>

namespace photon_transport {

// ---------------------------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------------------------

// docs/protocol/photon-transport.md §1.1
// Datagram header byte 2. Any other value is rejected (UnknownDatagramFlags).
enum class PhotonDatagramFlags : std::uint8_t {
    Plain     = 0x00, // PhotonPacketHeader, 12 bytes; commands at offset 12
    Encrypted = 0x01, // PhotonEncryptedDatagramHeader (7 bytes cleartext) + cipher envelope
    Crc       = 0xCC, // PhotonPacketHeader with crc, 16 bytes; commands at offset 16
};

// docs/protocol/photon-transport.md §2; types 17-19: docs/protocol/photon-deep-transport.md §4.1
// Command header byte 0. Header size by type: 16 for 7 and 11, 32 for 8 and 15, 12 for all
// others. A command whose `length` is below its header size, or runs past the end of the
// datagram, is a decode error.
enum class PhotonCommandType : std::uint8_t {
    None                    = 0,  // CT_NONE. Unused; decoded as CmdUnknown
    Ack                     = 1,  // both. Acknowledges a reliable sequenced command; CmdAck
    Connect                 = 2,  // C->S. Opens the connection; CmdConnect
    VerifyConnect           = 3,  // S->C. Server accepts, assigns the peer id; CmdVerifyConnect
    Disconnect              = 4,  // both. Ends the connection; reason in header.reserved; CmdDisconnect
    Ping                    = 5,  // C->S (client behaviour documented; server side TODO). Empty reliable keep-alive / RTT probe; CmdPing
    SendReliable            = 6,  // both. Reliable sequenced message; CmdSendReliable
    SendUnreliable          = 7,  // Unreliable sequenced message; CmdSendUnreliable
    SendFragment            = 8,  // One slice of a reliable sequenced message; CmdSendFragment
    Unknown9                = 9,  // TODO name. [uncertain] named only by a third-party dissector; not produced by the Photon client; decoded as CmdUnknown
    Unknown10               = 10, // TODO name. [uncertain] named only by a third-party dissector; decoded as CmdUnknown
    SendUnsequenced         = 11, // Unreliable unsequenced message; CmdSendUnsequenced
    ServerTime              = 12, // C->S. CT_EG_SERVERTIME. Empty reliable request; its ack gives the server clock; CmdServerTime
    SendUnreliableProcessed = 13, // CT_EG_SEND_UNRELIABLE_PROCESSED. TODO semantics: constant exists, no known sender; decoded as CmdUnknown and ignored
    SendReliableUnsequenced = 14, // CT_EG_SEND_RELIABLE_UNSEQUENCED. Reliable, delivered on arrival; CmdSendReliableUnsequenced
    SendFragmentUnsequenced = 15, // CT_EG_SEND_FRAGMENT_UNSEQUENCED. Slice of a reliable-unsequenced message; CmdSendFragmentUnsequenced
    AckUnsequenced          = 16, // CT_EG_ACK_UNSEQUENCED. Acknowledges a reliable unsequenced command; CmdAckUnsequenced
    Ack2                    = 17, // CT_EG_ACK_2. [uncertain] listed in photon-deep-transport.md §4.1 only; decoded as CmdUnknown
    Ack2Unsequenced         = 18, // CT_EG_ACK_2_UNSEQUENCED. [uncertain] same as 17
    Ack2Null                = 19, // CT_EG_ACK_2_NULL. [uncertain] same as 17
};

// Bit mask; docs/protocol/photon-transport.md §1.3, §2
// Command header byte 2. Combinations in use: 0 unreliable (7, Ack 1/16), 1 reliable
// (2, 4, 5, 6, 8, 12), 2 unreliable unsequenced (11, and Disconnect when not connected or on
// timeout), 3 reliable unsequenced (14, 15).
enum class PhotonCommandFlags : std::uint8_t {
    Reliable    = 0x01, // must be acked; resent until acked
    Unsequenced = 0x02, // not ordered; uses the unsequenced counter/window. Selects Ack type 16 vs 1 when acking
};

// docs/protocol/photon-transport.md §2.4
// The `reserved` byte of a Disconnect command. Any other value from the server maps to
// ServerUnknown(b).
enum class PhotonDisconnectReason : std::uint8_t {
    ServerLogic     = 1, // server: disconnect by server logic
    ServerTimeout   = 2, // server: timeout. The client also writes 2 when it disconnects after a reliable command times out
    ServerUserLimit = 3, // server: user limit reached
    ClientDefault   = 4, // the client's default reserved byte (CLIENT_RESERVED_BYTE), written on a normal client Disconnect
};

// docs/protocol/photon-transport.md §5
// Byte 0 of a Send* payload. The legacy InitV3 magic 0xF5 is not covered (TODO).
enum class PhotonMessageMagic : std::uint8_t {
    F3 = 0xF3, // normal Photon message
    FD = 0xFD, // TODO meaning unknown
};

// docs/protocol/photon-transport.md §5 (EgMessageType)
// Bits 6-0 of message byte 1; bit 7 (0x80, ENCRYPTED_BIT) marks a payload-encrypted body, see
// PhotonPayloadEncryptedMessage. Bodies: photon-messages.hpp.
enum class PhotonMessageType : std::uint8_t {
    Init                      = 0, // C->S, first reliable message on channel 0; PhotonInitMessage
    InitResponse              = 1, // S->C; body ignored; completes the session; PhotonInitResponse
    Operation                 = 2, // C->S, OperationRequest
    OperationResponse         = 3, // S->C
    Event                     = 4, // S->C
    DisconnectReason          = 5, // S->C, before a disconnect
    InternalOperationRequest  = 6, // C->S, ExchangeKeys (op 0); PhotonExchangeKeysRequest
    InternalOperationResponse = 7, // S->C, ExchangeKeys reply; PhotonExchangeKeysResponse
    Message                   = 8, // S->C, one serialized object
    RawMessage                = 9, // S->C, raw bytes
};

// docs/protocol/photon-transport.md §6.1
// Init byte 3 (minor protocol version; byte 2 is always 1).
enum class InitSerializationProtocol : std::uint8_t {
    GpBinaryV16 = 6, // Protocol16 (1.6)
    GpBinaryV18 = 8, // Protocol18 (1.8)
};

// docs/protocol/photon-transport.md §9; docs/protocol/client-behavior.md §5.1
// EncryptionData key 0 (param 192), and op 231 key 193; photon-messages.hpp uses it as
// photon_msg::PhotonEncryptionMode. Names for 11 and 12: TODO (commented out in Photon Realtime R5;
// docs/protocol/photon-codes-reference.md §9). Any other value is a setup error.
// Randomized sequence numbers (11, and 12/13 when enabled): after VerifyConnect, for channel
// index i (app channels 0..n-1, then the control channel last), r = secret1[i % len(secret1)].
// Mode 11 SETS the channel's incoming reliable, outgoing reliable and outgoing
// reliable-unsequenced counters to r; modes 12/13 ADD r. TODO photon-transport.md §9.3 says
// highestReceivedAck is adjusted too (not covered). [uncertain] whether VRChat's Photon 5.1.17
// applies randomization at all.
enum class TransportEncryptionMode : std::uint8_t {
    PayloadEncryption                   = 0,  // no datagram cipher; secret1 is used directly as the payload AES key; PhotonPayloadEncryptedMessage
    DatagramEncryption                  = 10, // through R4 (photon-codes-reference.md §9). PhotonCbcHmacEnvelope (secret1 AES, secret2 HMAC); no sequence randomization
    DatagramEncryptionRandomSequence    = 11, // PhotonCbcHmacEnvelope; sequence counters SET to secret1[i % len]
    DatagramEncryptionGCMRandomSequence = 12, // [uncertain] assumed to behave like 13; no confirmed constant, commented out in Photon Realtime
    DatagramEncryptionGCM               = 13, // since R5; VRChat default. PhotonGcmEnvelope (secret1 raw AES-256 key); sequence counters INCREMENTED by secret1[i % len] when randomization is enabled. [uncertain] key and AAD not confirmed against a VRChat capture
};

// ---------------------------------------------------------------------------------------------
// Fixed-size structs
// ---------------------------------------------------------------------------------------------

#pragma pack(push, 1)

// docs/protocol/photon-transport.md §9.1
// Cleartext header of an encrypted datagram (flags == Encrypted), followed by the envelope
// (PhotonCbcHmacEnvelope or PhotonGcmEnvelope), which decrypts to PhotonEncryptedDatagramInner.
// Once the first encrypted datagram has arrived, a plain datagram is a protocol error and every
// outgoing datagram is encrypted.
struct PhotonEncryptedDatagramHeader {     // 0x07 bytes
    std::int16_t        peer_id;           // 0x00 BE; as PhotonPacketHeader::peer_id
    PhotonDatagramFlags flags;             // 0x02 always Encrypted (0x01)
    std::int32_t        challenge;         // 0x03 BE; checked BEFORE decryption
};
static_assert(sizeof(PhotonEncryptedDatagramHeader) == 0x07);
static_assert(offsetof(PhotonEncryptedDatagramHeader, flags)     == 0x02);
static_assert(offsetof(PhotonEncryptedDatagramHeader, challenge) == 0x03);

// docs/protocol/photon-transport.md §1.3, §4
// Channels: ids 0..channel_count-1 (default 2) are application channels; 0xFF is the control
// channel used by Connect, Disconnect, Ping and ServerTime. A command on any other channel is
// dropped (UnknownChannel), but still acked if reliable. Each channel has its own counters:
// outgoing reliable seq (types 2, 4, 5, 6, 8, 12; pre-incremented, first value 1), outgoing
// reliable-unsequenced seq (types 14, 15; separate counter), outgoing unreliable seq (type 7).
// Every incoming command with the Reliable flag is acked, duplicates included.
struct PhotonCommandHeader {               // 0x0C bytes
    PhotonCommandType command_type;        // 0x00
    std::uint8_t      channel_id;          // 0x01 app channel 0..n-1, or 0xFF = control
    std::uint8_t      flags;               // 0x02 PhotonCommandFlags
    std::uint8_t      reserved;            // 0x03 client writes 4 on every command; servers send 0. On Disconnect: PhotonDisconnectReason
    std::int32_t      length;              // 0x04 BE; whole command including this header and any extra header
    std::int32_t      reliable_seq;        // 0x08 BE; per-channel reliable sequence number; meaning per command type (see each Cmd*)
};
static_assert(sizeof(PhotonCommandHeader) == 0x0C);
static_assert(offsetof(PhotonCommandHeader, channel_id)   == 0x01);
static_assert(offsetof(PhotonCommandHeader, flags)        == 0x02);
static_assert(offsetof(PhotonCommandHeader, reserved)     == 0x03);
static_assert(offsetof(PhotonCommandHeader, length)       == 0x04);
static_assert(offsetof(PhotonCommandHeader, reliable_seq) == 0x08);

// PhotonCommandType::Ack, both; docs/protocol/photon-transport.md §2.3
// Acks go first in the next outgoing datagram, then resends, then a Ping if one is due, then
// each channel's reliable and unreliable queues (app channels first, then 0xFF). At most 255
// commands per datagram.
struct CmdAck {                            // 0x14 bytes
    PhotonCommandHeader header;            // 0x00 type 1; channel = channel of the acked command; flags 0; reserved 4 (client) / 0 (server seen); length 20; reliable_seq 0
    std::int32_t        acked_seq;         // 0x0C BE; reliable_seq of the acked command
    std::int32_t        acked_sent_time;   // 0x10 BE; sent_time of the datagram that carried the acked command; the sender uses it as an RTT sample
};
static_assert(sizeof(CmdAck) == 0x14);
static_assert(offsetof(CmdAck, acked_seq)       == 0x0C);
static_assert(offsetof(CmdAck, acked_sent_time) == 0x10);

// PhotonCommandType::AckUnsequenced; docs/protocol/photon-transport.md §2.3
// Used when the acked command had the Unsequenced flag.
struct CmdAckUnsequenced {                 // 0x14 bytes
    PhotonCommandHeader header;            // 0x00 type 16; otherwise as CmdAck
    std::int32_t        acked_seq;         // 0x0C BE; reliable-unsequenced number of the acked command
    std::int32_t        acked_sent_time;   // 0x10 BE; as CmdAck
};
static_assert(sizeof(CmdAckUnsequenced) == 0x14);
static_assert(offsetof(CmdAckUnsequenced, acked_seq)       == 0x0C);
static_assert(offsetof(CmdAckUnsequenced, acked_sent_time) == 0x10);

// PhotonCommandType::Connect, C->S; docs/protocol/photon-transport.md §2.1
// Channel 0xFF, flags 1, reliable_seq 1 on a fresh connection.
struct CmdConnect {                        // 0x2C bytes
    PhotonCommandHeader header;                // 0x00 length 44
    std::uint8_t        zero[2];               // 0x0C 00 00 (where VerifyConnect puts the peer id); ignored on decode
    std::uint16_t       mtu;                   // 0x0E BE; default 1200 (04 B0)
    std::uint32_t       window_size;           // 0x10 BE; 32768 (0x8000)
    std::uint32_t       channel_count;         // 0x14 BE; app channels (default 2); the control channel is not counted
    std::uint32_t       incoming_bandwidth;    // 0x18 BE; 0
    std::uint32_t       outgoing_bandwidth;    // 0x1C BE; 0
    std::uint32_t       throttle_interval;     // 0x20 BE; 5000 ms
    std::uint32_t       throttle_acceleration; // 0x24 BE; 2
    std::uint32_t       throttle_deceleration; // 0x28 BE; 2
};
static_assert(sizeof(CmdConnect) == 0x2C);
static_assert(offsetof(CmdConnect, zero)                  == 0x0C);
static_assert(offsetof(CmdConnect, mtu)                   == 0x0E);
static_assert(offsetof(CmdConnect, window_size)           == 0x10);
static_assert(offsetof(CmdConnect, channel_count)         == 0x14);
static_assert(offsetof(CmdConnect, incoming_bandwidth)    == 0x18);
static_assert(offsetof(CmdConnect, outgoing_bandwidth)    == 0x1C);
static_assert(offsetof(CmdConnect, throttle_interval)     == 0x20);
static_assert(offsetof(CmdConnect, throttle_acceleration) == 0x24);
static_assert(offsetof(CmdConnect, throttle_deceleration) == 0x28);

// PhotonCommandType::Disconnect, both; docs/protocol/photon-transport.md §2.4
// Channel 0xFF, no body.
struct CmdDisconnect {                     // 0x0C bytes
    PhotonCommandHeader header;            // 0x00 reserved = PhotonDisconnectReason. Client: flags 1 with the next control reliable seq when connected, otherwise flags 2 and seq 0. On a local timeout: flags 2, reserved 2
};
static_assert(sizeof(CmdDisconnect) == 0x0C);

// PhotonCommandType::Ping, C->S (server side TODO); docs/protocol/photon-transport.md §2.5
// Channel 0xFF, flags 1, no body.
struct CmdPing {                           // 0x0C bytes
    PhotonCommandHeader header;            // 0x00 sent when connected, nothing is in flight, and no ack has arrived for ping_interval_ms (default 1000)
};
static_assert(sizeof(CmdPing) == 0x0C);

// PhotonCommandType::ServerTime, C->S; docs/protocol/photon-transport.md §2.5
// Channel 0xFF, flags 1, no body.
struct CmdServerTime {                     // 0x0C bytes
    PhotonCommandHeader header;            // 0x00 sent once after InitResponse. When it is acked with RTT sample s <= rtt:
                                           //      server_time_offset = serverSentTime + s/2 - now, where serverSentTime is the
                                           //      header sent_time of the datagram that carried the ack. Otherwise it is requested again
};
static_assert(sizeof(CmdServerTime) == 0x0C);

// docs/protocol/photon-transport.md §3
// At command offset 0x0C of types 8 and 15.
// Sending: a message longer than the fragment length is split into
// fragment_count = ceil(len / fragment_length) slices, each its own reliable command with its own
// reliable seq; slice n has reliable_seq = start_sequence_number + n. Fragment length by cipher:
//   none (plain or CRC):            mtu - 12 - 36                              (1152 at MTU 1200)
//   CBC+HMAC (modes 10/11):         n = mtu/16*16; n -= 48 - (mtu - n); n - 56 (1096 at MTU 1200)
//   GCM (modes 12/13):              mtu - 12 - 20 - 35 - 5                     (1128 at MTU 1200)
//                                   [uncertain] SPEC-GAP in client-behavior.md §5.3, formula not confirmed
// When a cipher is installed the encrypted fragment length is used from the start, even before
// encryption turns on, so the fragments still fit after the switch.
// Receiving: a fragment is rejected (error, nothing stored) unless fragment_count >= 1,
// 0 <= fragment_number < fragment_count, 0 <= total_length <= max_message_size (16 MiB),
// 0 <= fragment_offset < total_length, fragment_offset + slice_len <= total_length,
// fragment_count <= total_length, and start_sequence_number + fragment_number == reliable_seq.
// A later fragment whose count or total disagrees with the first one is rejected too.
// [uncertain] stricter than the decompile (photon-transport.md §3 rejects number > count, not >=,
// and has neither of the last two checks); not checked against VRChat traffic.
// When all fragment_count slices have arrived their byte total must equal total_length; each
// slice is copied to fragment_offset in a buffer of total_length bytes. Type 8 messages are
// delivered in reliable order at start_sequence_number and use up fragment_count sequence
// numbers; type 15 messages are delivered as soon as they are complete.
struct PhotonFragmentHeader {              // 0x14 bytes
    std::int32_t start_sequence_number;    // 0x00 BE; reliable_seq of fragment 0
    std::int32_t fragment_count;           // 0x04 BE; total number of fragments (not "remaining")
    std::int32_t fragment_number;          // 0x08 BE; 0-based index; must equal reliable_seq - start_sequence_number
    std::int32_t total_length;             // 0x0C BE; length of the reassembled message
    std::int32_t fragment_offset;          // 0x10 BE; byte offset of this slice in the message (fragment_number x fragment_length on send)
};
static_assert(sizeof(PhotonFragmentHeader) == 0x14);
static_assert(offsetof(PhotonFragmentHeader, fragment_count)  == 0x04);
static_assert(offsetof(PhotonFragmentHeader, fragment_number) == 0x08);
static_assert(offsetof(PhotonFragmentHeader, total_length)    == 0x0C);
static_assert(offsetof(PhotonFragmentHeader, fragment_offset) == 0x10);

// docs/protocol/photon-transport.md §5
// First bytes of every Send* payload or reassembled message.
struct PhotonMessageHeader {               // 0x02 bytes
    PhotonMessageMagic magic;              // 0x00 0xF3
    std::uint8_t       type;               // 0x01 bits 6-0 PhotonMessageType; bit 7 (0x80) body payload-encrypted
};
static_assert(sizeof(PhotonMessageHeader) == 0x02);
static_assert(offsetof(PhotonMessageHeader, type) == 0x01);

// PhotonMessageType::Init, C->S; docs/protocol/photon-transport.md §6.1
// Legacy Init, sent as SendReliable on channel 0 (fragmented if needed). The HTTP-style token
// Init replaces this message; its layout is in docs/protocol/photon-transport.md §6.1 (TODO here).
struct PhotonInitMessage {                       // 0x29 bytes
    PhotonMessageMagic        magic;             // 0x00 0xF3
    PhotonMessageType         type;              // 0x01 0x00 (Init)
    std::uint8_t              protocol_major;    // 0x02 1
    InitSerializationProtocol protocol_minor;    // 0x03
    std::uint8_t              client_sdk_id_shifted; // 0x04 ClientSdkId << 1; default id 15 -> 0x1E
    std::uint8_t              version_hi;        // 0x05 ((v0 << 4) | (v1 & 0x0F)) & 0x7F; bit 7 = IPv6 server address
    std::uint8_t              version_2;         // 0x06 v2
    std::uint8_t              version_3;         // 0x07 v3
    std::uint8_t              zero;              // 0x08 0
    char                      app_id[32];        // 0x09 fixed 32 bytes, NUL-padded / truncated; low byte of each UTF-16 code unit. Empty -> "LoadBalancing"
};
static_assert(sizeof(PhotonInitMessage) == 0x29);
static_assert(offsetof(PhotonInitMessage, type)                  == 0x01);
static_assert(offsetof(PhotonInitMessage, protocol_major)        == 0x02);
static_assert(offsetof(PhotonInitMessage, protocol_minor)        == 0x03);
static_assert(offsetof(PhotonInitMessage, client_sdk_id_shifted) == 0x04);
static_assert(offsetof(PhotonInitMessage, version_hi)            == 0x05);
static_assert(offsetof(PhotonInitMessage, version_2)             == 0x06);
static_assert(offsetof(PhotonInitMessage, version_3)             == 0x07);
static_assert(offsetof(PhotonInitMessage, zero)                  == 0x08);
static_assert(offsetof(PhotonInitMessage, app_id)                == 0x09);

#pragma pack(pop)

// ---------------------------------------------------------------------------------------------
// Datagrams and commands with variable-length data
// ---------------------------------------------------------------------------------------------

// docs/protocol/photon-transport.md §1.1, §1.2
// Plain datagram (flags Plain or Crc): 12 bytes, or 16 with the CRC, then the commands.
struct PhotonPacketHeader {                      // variable size; parse in member order
    std::int16_t                  peer_id;       // 0x00 BE; client sends -1 (FFFF) before VerifyConnect (-2 with enable_server_tracing), then the assigned id.
                                                 //      The client does not check it on incoming datagrams (servers send 0)
    PhotonDatagramFlags           flags;         // 0x02 Plain or Crc (Encrypted uses PhotonEncryptedDatagramHeader)
    std::uint8_t                  command_count; // 0x03 number of commands. 0 or > 100 is logged, then parsed anyway
    std::int32_t                  sent_time;     // 0x04 BE; sender's ms clock, wrapping. Echoed in acks
    std::int32_t                  challenge;     // 0x08 BE; random per connection, 0..2^31. The server echoes it; on mismatch the datagram is rejected (ChallengeMismatch)
    std::optional<std::uint32_t>  crc;           // 0x0C BE; only if flags == Crc (off by default). Reflected CRC-32, poly 0xEDB88320 (reflected form),
                                                 //      init 0xFFFFFFFF, no final XOR (= bitwise NOT of CRC-32/IEEE), over the whole datagram with
                                                 //      bytes 0x0C..0x0F (this field) zeroed. Check value: photon_crc("123456789") = 0x340BC6D9
    std::vector<std::vector<std::uint8_t>> commands; // 0x0C or 0x10; count = command_count; each is one command, PhotonCommandHeader + rest,
                                                 //      header.length bytes; layout Cmd* by command_type. Bytes after the last command are ignored
};

// docs/protocol/photon-transport.md §9.1; docs/protocol/client-behavior.md §5.2
// Plaintext inside a datagram-encryption envelope: 5 bytes + commands.
struct PhotonEncryptedDatagramInner {            // variable size; parse in member order
    std::uint8_t                  command_count; // 0x00 as PhotonPacketHeader::command_count
    std::int32_t                  sent_time;     // 0x01 BE; as PhotonPacketHeader::sent_time
    std::vector<std::vector<std::uint8_t>> commands; // 0x05 count = command_count; same encoding as PhotonPacketHeader::commands
};

// PhotonCommandType::VerifyConnect, S->C; docs/protocol/photon-transport.md §2.2
// Channel 0xFF. 12 + 2 + n bytes (n = 30 seen, giving 44).
struct CmdVerifyConnect {                        // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 server sent flags 1, reliable_seq 0 in vector V1 (photon-transport.md §11); the client acks it
    std::int16_t                  peer_id;       // 0x0C BE; assigned peer id. Adopted only while the local id is -1 or -2
    std::vector<std::uint8_t>     params;        // 0x0E until end of command (header.length - 14 bytes); echo of CmdConnect offsets 0x0E..0x2B.
                                                 //      Kept but not interpreted. The VRChat capture in client-behavior.md §5.3 shows window 229376 here
};

// PhotonCommandType::SendReliable, both; docs/protocol/photon-transport.md §2, §4
// Flags 1. 12 + n bytes.
struct CmdSendReliable {                         // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq = next outgoing reliable seq of the channel. Delivered strictly in order (in_reliable_seq + 1).
                                                 //      Send window: on an app channel held while reliable_seq >= lowest_unacked + send_window_size (default 50);
                                                 //      the control channel and unsequenced commands are exempt
    std::vector<std::uint8_t>     payload;       // 0x0C until end of command (header.length - 12 bytes); one message: PhotonMessageHeader + body (photon-messages.hpp)
};

// PhotonCommandType::SendUnreliable; docs/protocol/photon-transport.md §2, §4
// Flags 0. 16 + n bytes.
struct CmdSendUnreliable {                       // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq = channel's current outgoing reliable seq (not incremented). Waits until the
                                                 //      reliable stream reaches it; dropped if older than the last delivered unreliable seq
    std::int32_t                  unreliable_seq; // 0x0C BE; per-channel, pre-incremented
    std::vector<std::uint8_t>     payload;       // 0x10 until end of command (header.length - 16 bytes); one message: PhotonMessageHeader + body
};

// PhotonCommandType::SendUnsequenced; docs/protocol/photon-transport.md §2, §4
// Flags 2. 16 + n bytes.
struct CmdSendUnsequenced {                      // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq 0
    std::int32_t                  group;         // 0x0C BE; per-PEER (not per-channel) unsequenced group number, pre-incremented, wrapping.
                                                 //      Receiver: 128-slot window (4 x u32 bitmap, slot = group mod 128)
    std::vector<std::uint8_t>     payload;       // 0x10 until end of command (header.length - 16 bytes); one message: PhotonMessageHeader + body
};

// PhotonCommandType::SendReliableUnsequenced; docs/protocol/photon-transport.md §2, §4
// Flags 3. 12 + n bytes.
struct CmdSendReliableUnsequenced {              // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq = next outgoing reliable-unsequenced number of the channel. Delivered on arrival;
                                                 //      duplicates filtered by a "completely received" counter plus a set
    std::vector<std::uint8_t>     payload;       // 0x0C until end of command (header.length - 12 bytes); one message: PhotonMessageHeader + body
};

// PhotonCommandType::SendFragment; docs/protocol/photon-transport.md §3
// Flags 1. 32 + n bytes. Also carries Unreliable messages that need fragmenting (sent reliably).
struct CmdSendFragment {                         // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq = start_sequence_number + fragment_number (sequenced counter)
    PhotonFragmentHeader          fragment;      // 0x0C
    std::vector<std::uint8_t>     data;          // 0x20 until end of command (header.length - 32 bytes); slice of the message
};

// PhotonCommandType::SendFragmentUnsequenced; docs/protocol/photon-transport.md §3
// Flags 3. 32 + n bytes. Used for Unsequenced and ReliableUnsequenced messages that need fragmenting.
struct CmdSendFragmentUnsequenced {              // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 reliable_seq from the reliable-unsequenced counter (separate number space from type 8)
    PhotonFragmentHeader          fragment;      // 0x0C
    std::vector<std::uint8_t>     data;          // 0x20 until end of command (header.length - 32 bytes); slice of the message
};

// PhotonCommandType 0, 9, 10, 13, 17+; docs/protocol/photon-transport.md §2
struct CmdUnknown {                              // variable size; parse in member order
    PhotonCommandHeader           header;        // 0x00 any unhandled command_type
    std::vector<std::uint8_t>     data;          // 0x0C until end of command (header.length - 12 bytes); kept raw and skipped by length;
                                                 //      the receiver ignores it (still acked if the Reliable flag is set)
};

// PhotonMessageType::InitResponse, S->C; docs/protocol/photon-transport.md §5
// The first message the client dispatches after the Init.
struct PhotonInitResponse {                      // variable size; parse in member order
    PhotonMessageMagic            magic;         // 0x00 0xF3
    PhotonMessageType             type;          // 0x01 0x01. Never decrypted. Seeing it marks the session established and queues ServerTime
    std::vector<std::uint8_t>     body;          // 0x02 until end of message; TODO layout unknown, the client ignores it
};

// docs/protocol/photon-transport.md §8.3
// 2 + 16*k bytes. Payload encryption is skipped once datagram encryption is active.
struct PhotonPayloadEncryptedMessage {           // variable size; parse in member order
    PhotonMessageMagic            magic;         // 0x00 0xF3
    std::uint8_t                  type;          // 0x01 PhotonMessageType | 0x80
    std::vector<std::uint8_t>     ciphertext;    // 0x02 until end of message, 16*k bytes. AES-CBC, IV = 16 zero bytes, PKCS7, over the body
                                                 //      WITHOUT the 2-byte header; decrypts to the body (photon-messages.hpp).
                                                 //      Key = SHA-256(DH shared secret) after ExchangeKeys, or secret1 used directly
                                                 //      for TransportEncryptionMode 0 (16/24/32 bytes)
};

// PhotonMessageType::InternalOperationRequest, C->S; docs/protocol/photon-transport.md §8.1, §8.2
// Op code 0, reliable, channel 0, not encrypted. Diffie-Hellman parameters:
//   prime: RFC 2409 First Oakley Group, 768-bit, 96 bytes big-endian
//          (FFFFFFFF FFFFFFFF C90FDAA2 ... A63A3620 FFFFFFFF FFFFFFFF); generator 22;
//   secret: 160 random bits from a CSPRNG, not zero;
//   public key g^x mod p and shared secret y^x mod p: big-endian, no leading zero bytes;
//   a server key y is rejected unless 1 < y < p-1;
//   payload AES key = SHA-256(shared) (32 bytes), see PhotonPayloadEncryptedMessage.
struct PhotonExchangeKeysRequest {               // variable size; parse in member order
    PhotonMessageHeader           header;        // 0x00 F3 06
    std::vector<std::uint8_t>     request;       // 0x02 until end of message; OperationRequest (photon_msg::PhotonOperationRequest, photon-messages.hpp),
                                                 //      op code 0; parameter 1 = byte[] client DH public key
};

// PhotonMessageType::InternalOperationResponse, S->C; docs/protocol/photon-transport.md §8.1
struct PhotonExchangeKeysResponse {              // variable size; parse in member order
    PhotonMessageHeader           header;        // 0x00 F3 07
    std::vector<std::uint8_t>     response;      // 0x02 until end of message; OperationResponse (photon_msg::PhotonOperationResponse, photon-messages.hpp),
                                                 //      op code 0; return code must be 0; parameter 1 = byte[] server DH public key (non-empty), else setup error
};

// docs/protocol/photon-transport.md §9; docs/protocol/client-behavior.md §5.1
// Not a byte layout: a Dictionary<byte,object> or Hashtable, param 192 (EncryptionData) of the
// Authenticate response (photon-messages.hpp), values encoded per photon-serialization.hpp.
// Members are dictionary entries, by key.
struct TransportEncryptionData {
    TransportEncryptionMode                  mode;    // key 0: byte
    std::vector<std::uint8_t>                secret1; // key 1: byte[], required. AES key (32 bytes for GCM); also the seed for randomized sequence numbers
    std::optional<std::vector<std::uint8_t>> secret2; // key 2: byte[], only if present. HMAC-SHA256 key for modes 10/11; unused for GCM
};

// TransportEncryptionMode 10/11; docs/protocol/photon-transport.md §9.2
// 7 + 16 + 16*k + 32 bytes (minimum body 64). Not checked against a capture.
// Max inner plaintext at MTU 1200: 1135 bytes.
struct PhotonCbcHmacEnvelope {                   // variable size; parse in member order
    PhotonEncryptedDatagramHeader header;        // 0x00 cleartext
    std::uint8_t                  iv[16];        // 0x07 fresh random IV per datagram
    std::vector<std::uint8_t>     ciphertext;    // 0x17 until 32 bytes before end of datagram, 16*k bytes. AES-CBC (key = secret1, 16/24/32 bytes),
                                                 //      PKCS7; decrypts to PhotonEncryptedDatagramInner
    std::uint8_t                  hmac[32];      // last 32 bytes of the datagram. HMAC-SHA256 (key = secret2) over bytes [0 .. end-32)
                                                 //      (header + IV + ciphertext). Checked before decryption
};

// TransportEncryptionMode 12/13; docs/protocol/client-behavior.md §5.2 (photon-transport.md §9.3 lists it as TODO)
// [uncertain] key and AAD not confirmed against a VRChat capture.
// 7 + 12 + n + 16 bytes (overhead 35). Max inner plaintext at MTU 1200: 1165 bytes.
struct PhotonGcmEnvelope {                       // variable size; parse in member order
    PhotonEncryptedDatagramHeader header;        // 0x00 cleartext; authenticated (part of the AAD)
    std::uint8_t                  nonce[12];     // 0x07 cleartext, BE counter. Client: one 96-bit big-endian counter per auth session, CSPRNG start,
                                                 //      +1 per datagram, NOT reset across Master/Game connections. Receivers use the nonce from the wire.
                                                 //      [uncertain] photon-deep-transport.md §6.2 says it is built from the channel + sequence counters
    std::vector<std::uint8_t>     ciphertext;    // 0x13 until 16 bytes before end of datagram, n = plaintext length. AES-256-GCM, key = the 32 raw
                                                 //      secret1 bytes; decrypts to PhotonEncryptedDatagramInner
    std::uint8_t                  tag[16];       // last 16 bytes of the datagram. GCM tag; AAD = header (7 bytes) || nonce (12 bytes)
};

// ---------------------------------------------------------------------------------------------
// Example checks: real bytes from docs/protocol/photon-transport.md §11 (AutoDruid/photon-parser
// test captures, Albion Online server). Little-endian host; BE members asserted as raw values.
// ---------------------------------------------------------------------------------------------

namespace cmd_ack_example { // §11 V1 (session_test.go payload1), command 1 at datagram offset 0x0C
constexpr std::array<std::uint8_t, 0x14> bytes{
    0x01, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x2E};
constexpr auto v = std::bit_cast<CmdAck>(bytes);
static_assert(v.header.command_type == PhotonCommandType::Ack);
static_assert(v.header.channel_id == 0xFF);
static_assert(v.header.flags == 0x00);
static_assert(v.header.reserved == 0x00);         // server
static_assert(v.header.length == 0x14000000);     // BE: bytes 00 00 00 14, decoded 20
static_assert(v.header.reliable_seq == 0);
static_assert(v.acked_seq == 0x01000000);         // BE: decoded 1 (the client's Connect)
static_assert(v.acked_sent_time == 0x2E000000);   // BE: decoded 46
} // namespace cmd_ack_example

namespace verify_connect_header_example { // §11 V1, command 2 header at datagram offset 0x20
constexpr std::array<std::uint8_t, 0x0C> bytes{
    0x03, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00, 0x2C, 0x00, 0x00, 0x00, 0x00};
constexpr auto v = std::bit_cast<PhotonCommandHeader>(bytes);
static_assert(v.command_type == PhotonCommandType::VerifyConnect);
static_assert(v.channel_id == 0xFF);
static_assert(v.flags == 0x01);                   // Reliable
static_assert(v.reserved == 0x00);
static_assert(v.length == 0x2C000000);            // BE: decoded 44
static_assert(v.reliable_seq == 0);
} // namespace verify_connect_header_example

namespace send_reliable_header_example { // §11 V4 (session_test.go TestParseSessionv16)
constexpr std::array<std::uint8_t, 0x0C> bytes{
    0x06, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x5E, 0x00, 0x00, 0x00, 0x12};
constexpr auto v = std::bit_cast<PhotonCommandHeader>(bytes);
static_assert(v.command_type == PhotonCommandType::SendReliable);
static_assert(v.channel_id == 0x00);
static_assert(v.flags == 0x01);
static_assert(v.reserved == 0x00);
static_assert(v.length == 0x5E000000);            // BE: decoded 94
static_assert(v.reliable_seq == 0x12000000);      // BE: decoded 18
} // namespace send_reliable_header_example

namespace message_header_example { // §11 V4, command offset 0x0C
constexpr std::array<std::uint8_t, 0x02> bytes{0xF3, 0x84};
constexpr auto v = std::bit_cast<PhotonMessageHeader>(bytes);
static_assert(v.magic == PhotonMessageMagic::F3);
static_assert((v.type & 0x7F) == static_cast<std::uint8_t>(PhotonMessageType::Event));
static_assert((v.type & 0x80) == 0x80);           // payload-encrypted
} // namespace message_header_example

} // namespace photon_transport

// Example: docs/protocol/photon-transport.md §11 V1, a real capture (Albion Online server -> client,
// AutoDruid/photon-parser internal/session/session_test.go payload1). One plain datagram, 0x4C
// bytes, carrying an Ack and a VerifyConnect.
//   PhotonPacketHeader
//   00  00 00                      peer_id          0 (server side; not checked)
//   02  00                         flags            Plain, no CRC
//   03  02                         command_count    2
//   04  16 28 80 6B                sent_time        0x1628806B
//   08  48 74 8C 42                challenge        0x48748C42 (must equal the client's)
//   CmdAck
//   0C  01 FF 00 00                header           Ack, channel 0xFF, flags 0, reserved 0 (server)
//   10  00 00 00 14                header.length    20
//   14  00 00 00 00                header.reliable_seq 0
//   18  00 00 00 01                acked_seq        1 (the client's Connect)
//   1C  00 00 00 2E                acked_sent_time  46 (client sent_time of the Connect datagram)
//   CmdVerifyConnect
//   20  03 FF 01 00                header           VerifyConnect, channel 0xFF, flags 1 (reliable: client acks seq 0), reserved 0
//   24  00 00 00 2C                header.length    44
//   28  00 00 00 00                header.reliable_seq 0
//   2C  D7 A1                      peer_id          0xD7A1 (adopted; written in later headers)
//   2E  04 B0 00 00 80 00 00 00    params           echo of CmdConnect 0x0E..0x2B: mtu 1200, window_size 32768,
//       00 02 00 00 00 00 00 00                     channel_count 2, incoming_bandwidth 0, outgoing_bandwidth 0,
//       00 00 00 00 13 88 00 00                     throttle_interval 5000, throttle_acceleration 2,
//       00 02 00 00 00 02                           throttle_deceleration 2
//
// Example: docs/protocol/photon-transport.md §11 V4, a real capture (AutoDruid/photon-parser
// TestParseSessionv16). One CmdSendReliable, 94 bytes; command and message headers only.
//   00  06 00 01 00                header           SendReliable, channel 0, flags 1, reserved 0
//   04  00 00 00 5E                header.length    94
//   08  00 00 00 12                header.reliable_seq 18
//   0C  F3 84                      PhotonMessageHeader  magic F3, type 0x84 = Event (4) | encrypted
//   0E  F5 26 3E 06 6F 00 DD 1C …  payload rest     80-byte AES-CBC ciphertext (5 blocks) = 94 - 12 - 2
