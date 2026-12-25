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
//          EasyAntiCheat/EOS internals (vrchat-eac.hpp). Also covered: InitV3 (0xF5 magic), the
//          HTTP-style token Init, TCP framing and the WebSocket connect URL, the reliability
//          defaults and RTT/resend rules, DeliveryMode and StatusCode.
// Order:   big-endian throughout; every multi-byte member is marked BE. Fixed structs hold the
//          raw wire bytes (byte-swap BE members on a little-endian host); variable structs hold
//          decoded values. No alignment or padding: commands follow each other back to back,
//          each command's `length` gives its size. Offsets in Cmd* structs count from the start
//          of the command, so the common PhotonCommandHeader is always 0x00..0x0B.
//          Strings: only the Init AppId (one byte per UTF-16 code unit, low byte kept).
// Sources: docs/protocol/photon-transport.md (decompiles L 4.1.1.6 and M 4.1.8.14 of
//          Photon3Unity3D, AutoDruid/photon-parser test vectors), docs/protocol/photon-deep-transport.md,
//          docs/protocol/client-behavior.md §2.3, §5 (VRChat GCM datagram encryption, token Init),
//          docs/protocol/captures/ (eac-photon-plaintext.txt, op231-op226-flow-2026-12-07.md).
// Notes:   Datagram forms: plain (flags 0x00) = PhotonPacketHeader (12 bytes) + command_count
//          commands; CRC (flags 0xCC) = PhotonPacketHeader with crc (16 bytes) + commands;
//          encrypted (flags 0x01) = PhotonEncryptedDatagramHeader (7 bytes) + cipher envelope,
//          which decrypts to PhotonEncryptedDatagramInner (command_count, sent_time, commands).
//          Command = PhotonCommandHeader (12) + type-specific extra header + payload. A Send*
//          payload (types 6, 7, 11, 14, or a reassembled 8/15 message) = PhotonMessageHeader
//          (F3, type, bit 7 = encrypted) + body (photon-messages.hpp).
//          Handshake: C->S Connect (peer id -1, channel FF, flags 1, seq 1, 32-byte ConnectParams);
//          S->C Ack(seq 1) + VerifyConnect (channel FF, assigned peer id N, echoed params);
//          C->S Ack(VerifyConnect) + SendReliable (channel 0, seq 1) carrying the Init "F3 00 ...";
//          randomized sequence numbers, if enabled, are applied after the Init is queued;
//          S->C Ack + SendReliable (channel 0) "F3 01 ..." InitResponse: session established;
//          C->S Ack + ServerTime (channel FF); then optional ExchangeKeys (F3 06, op 0),
//          Authenticate, ... With datagram encryption the client switches only after the
//          server's first 0x01 datagram.
//          Sequencing: each channel has its own reliable, reliable-unsequenced and unreliable
//          counters; the unsequenced group number (type 11) is per peer. Receive order: reliable
//          sequenced messages strictly in order; unreliable sequenced messages once the reliable
//          stream has caught up with them; reliable-unsequenced and unsequenced messages on
//          arrival, with duplicate filtering. Randomized sequence numbers (EncryptionMode 11, and
//          12/13 when enabled) shift the counters after VerifyConnect (rule on
//          TransportEncryptionMode).
//          Delivery classes (DeliveryMode: command if it fits / if it needs fragmenting, flags):
//          Reliable: 6 SendReliable / 8 SendFragment, flags 1. Unreliable: 7 SendUnreliable /
//          8 SendFragment sent reliably, flags 0 (1 if fragmented). Unsequenced: 11
//          SendUnsequenced / 15 SendFragmentUnsequenced (reliable), flags 2 (3 if fragmented).
//          ReliableUnsequenced: 14 SendReliableUnsequenced / 15 SendFragmentUnsequenced, flags 3.
//          Reassembly: each slice is its own reliable command with its own reliable seq; the
//          receiver validates each fragment, collects all slices into a buffer of the message's
//          total length, then delivers it: type 8 in reliable order, type 15 as soon as complete.
//          WebSocket (WSS): per docs/protocol/photon-transport.md §10.2 (decompiled client) each WS
//          binary message carries one bare "F3 <type> body" message: no eNet datagram or command
//          headers, no CRC, no datagram encryption, and no Init unless a token is used. [uncertain]
// TODO:    open questions:
//          1. GCM key, AAD and nonce are not confirmed against a VRChat capture. This header
//             follows client-behavior.md §5.2 (raw secret1, AAD = header || nonce, a session
//             counter); photon-transport.md §9.3 still lists the layout as TODO;
//             photon-deep-transport.md §6.2 says the nonce is "built from the channel + sequence
//             counters", which contradicts client-behavior.md §5.2.
//          2. photon-deep-transport.md §6.2 says Secret1/Secret2 are "AES-GCM keys for the two
//             directions". Here secret1 is the single AES key (both directions) and secret2 only
//             the CBC-mode HMAC key.
//          3. photon-deep-transport.md §6.1 calls ExchangeKeys "op 250"; here it is
//             InternalOperationRequest op 0, which agrees with photon-transport.md §8.1.
//          4. The Ack2 family (17/18/19) and the feature flags are described only in
//             photon-deep-transport.md §4.1 (17 has since been seen from the client). If a VRChat server negotiated Ack2, a client that ignores these acks would see
//             its reliable commands time out. Needs a capture.
//          5. Meaning of message magic 0xFD.
//          6. EncryptionMode 12 is assumed to behave like 13, but there is no confirmed constant
//             for it, and Photon Realtime has it commented out.
//          7. The fragment validation on PhotonFragmentHeader is stricter than the decompile:
//             number >= count is rejected (photon-transport.md §3 says >); it also requires
//             start + number == reliable_seq and count <= total_length. Fine for spec-following
//             servers; not checked against VRChat traffic.
//          8. InitResponse body layout (the client ignores it).
//          9. Command type 13 (SendUnreliableProcessed) semantics.
//          10. InitV3 (0xF5 magic, InitV3Flags) and the HTTP-style token Init layouts come only
//              from photon-transport.md §6; not checked against a capture.
//          11. VRChat's NameServer/Master legs reportedly use WSS (photon-deep-transport.md §7):
//              confirm whether VRChat's servers accept UDP for those legs.
//          12. The legacy Init (PhotonInitMessage) has no real example bytes: the only vector
//              (photon-transport.md §11 V7) is constructed, so there is no example for it. Same
//              for CmdConnect (V5) and the CRC datagram (V6). Needs a captured Init.
// History: 2026-12-24 resolved randomized sequence numbers (mode 13 always adds secret1[i%len] to the
//                     reliable, ack and unsequenced counters and both receive trackers) and the GCM fragment
//                     length (mtu - 72); corrected the EncryptionMode 13 notes [disasm 2026.4.1]
//          2026-12-21 moved the overview and open questions of photon-transport.md into Notes and TODO
//          (the .md page is deleted; the docs site renders this header)
//          2026-12-21 added DeliveryMode, PhotonStatusCode, InitV3Flags, PhotonFeatureFlags,
//                     PhotonInitV3Message, PhotonTokenInitRequest, PhotonTcpFrame / PhotonTcpPing,
//                     PhotonWebSocketConnect and kReliabilityDefaults; Ack2 (17) recorded as sent by the
//                     VRChat client [seen:3] with a bit_cast check; secret2 disagreement recorded
//          2026-12-21 converted from photon-transport.md to a plain C++ header; no layout changes.
//          2026-12-19 created as docs/formats/photon-transport.md.
#pragma once
#include <array>    // example checks
#include <bit>      // example checks
#include <cstddef>  // offsetof
#include <cstdint>
#include <optional>
#include <string>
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
    Ack2                    = 17, // CT_EG_ACK_2. ACK2, window-advancing ack, feature-flagged (PhotonFeatureFlags::Ack2). Sent by the VRChat
                                  // client on the game server [seen:3] (captures/eac-photon-plaintext.txt) in the CmdAck layout: channel of the
                                  // acked command, flags 0, reserved 4, length 20; ack2_example below. Server-side Ack2 and the
                                  // window semantics: TODO
    Ack2Unsequenced         = 18, // CT_EG_ACK_2_UNSEQUENCED. ACK2 for unsequenced. [uncertain] listed in photon-deep-transport.md §4.1 only; layout TODO
    Ack2Null                = 19, // CT_EG_ACK_2_NULL. Empty ACK2. [uncertain] listed in photon-deep-transport.md §4.1 only; layout TODO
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

// docs/protocol/photon-transport.md §5, §6.2, §10.1
// Byte 0 of a Send* payload (or of a TCP message after the 7-byte frame).
enum class PhotonMessageMagic : std::uint8_t {
    F3 = 0xF3, // normal Photon message
    F4 = 0xF4, // TCP only: accepted by the L 4.1.1.6 receiver, rejected by M 4.1.8.14. TODO meaning
    F5 = 0xF5, // InitV3; PhotonInitV3Message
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
// Randomized sequence numbers: with mode 13 the VRChat client ALWAYS applies them (not optional).
// After VerifyConnect and once the Init is queued, for channel index i (app channels 0..n-1, then
// the control channel last), r = secret1[i % len(secret1)] is ADDED to the channel's incoming
// reliable, outgoing reliable, highest-received-ack and outgoing reliable-unsequenced counters, and
// to the "completely received" counter of both receive trackers
// [disasm 2026.4.1: @0xA3CE6A4, @0xA3CCA1C, @0xA3E1C7C]. HIST-4.1: mode 11 SET those counters to r.
enum class TransportEncryptionMode : std::uint8_t {
    PayloadEncryption                   = 0,  // no datagram cipher; secret1 is used directly as the payload AES key; PhotonPayloadEncryptedMessage
    DatagramEncryption                  = 10, // through R4 (photon-codes-reference.md §9). PhotonCbcHmacEnvelope (secret1 AES, secret2 HMAC); no sequence randomization
    DatagramEncryptionRandomSequence    = 11, // PhotonCbcHmacEnvelope; sequence counters SET to secret1[i % len]
    DatagramEncryptionGCMRandomSequence = 12, // [uncertain] assumed to behave like 13; no confirmed constant, commented out in Photon Realtime
    DatagramEncryptionGCM               = 13, // since R5; VRChat default (op231 response key 0 = Byte 13, captures/op231-op226-flow-2026-12-07.md). PhotonGcmEnvelope (secret1 raw AES-256 key); sequence counters always INCREMENTED by secret1[i % len] (see above). [uncertain] key and AAD not confirmed against a VRChat capture
};

// docs/protocol/photon-deep-transport.md §4.1, §4.2; docs/protocol/photon-transport.md §10.1
// Photon.Client.DeliveryMode, and the FV_* command class constants. Also byte 6 of a TCP frame (M).
enum class DeliveryMode : std::uint8_t {
    Unreliable            = 0, // FV_UNRELIABLE; command type 7
    Reliable              = 1, // FV_RELIABLE; command type 6 (8 when fragmented)
    UnreliableUnsequenced = 2, // FV_UNRELIABLE_UNSEQUENCED; command type 11
    ReliableUnsequenced   = 3, // FV_RELIBALE_UNSEQUENCED (sic); command type 14 (15 when fragmented)
};

// docs/protocol/photon-deep-transport.md §4.1
// Feature flags negotiated in the handshake. Where they sit on the wire: TODO.
enum class PhotonFeatureFlags : std::uint8_t {
    Ack2               = 1, // Ack2FeatureFlag; enables command types 17-19
    ReliableSendWindow = 2, // ReliableSendWindowFeatureFlag
    FeatureFlagsLow    = 3, // FeatureFlagsLow (= 1 | 2)
};

// Bit mask; docs/protocol/photon-transport.md §6.2; docs/protocol/photon-deep-transport.md §3
// PhotonInitV3Message.flags. Whether VRChat ever uses InitV3: TODO (photon-deep-transport.md §9).
enum class InitV3Flags : std::uint16_t {
    NoFlags    = 0,
    Encryption = 0x0001, // payload encryption requested; "InitV3 with encryption is not implemented yet" (the client throws)
    IPv6       = 0x0002, // client on IPv6
    ReleaseSdk = 0x0004, // release (non-debug) SDK build
};

// docs/protocol/photon-deep-transport.md §8
// Client-side transport status (Photon StatusCode), reported to the application; not sent on the
// wire. The DisconnectByServer* codes come from PhotonDisconnectReason 1-3 and other values.
enum class PhotonStatusCode : std::int16_t {
    SecurityExceptionOnConnect      = 1022,
    ExceptionOnConnect              = 1023,
    Connect                         = 1024,
    Disconnect                      = 1025,
    Exception                       = 1026,
    SendError                       = 1030,
    ExceptionOnReceive              = 1039,
    TimeoutDisconnect               = 1040, // a reliable command ran out of resends or DisconnectTimeout (photon-transport.md §7)
    DisconnectByServerTimeout       = 1041,
    DisconnectByServerUserLimit     = 1042,
    DisconnectByServerLogic         = 1043,
    DisconnectByServerReasonUnknown = 1044,
    EncryptionEstablished           = 1048,
    EncryptionFailedToEstablish     = 1049,
    ServerAddressInvalid            = 1050,
    DnsExceptionOnConnect           = 1051,
};

// docs/protocol/photon-transport.md §7 (M = 4.1.8.14 unless noted); docs/protocol/photon-deep-transport.md §4.3
// Client defaults that shape the wire traffic. Rules:
//   RTT sample on Ack: sample = now - acked_sent_time; M: if < 0 or > 10000 use rtt * 4. For every acked
//   command except ServerTime: if sample >= 0 { var -= var/4; rtt += (sample - rtt)/8; then
//   var += (sample - rtt)/4 if sample was >= the OLD rtt, else var -= (sample - rtt)/4 } (C# integer
//   division; the second step uses the updated rtt). After that, an acked Connect with sample >= 0
//   overwrites rtt = sample; M: if sample <= 15, rtt 15 and var 5.
//   First send: roundTripTimeout = min(rtt + 4*var, 400) (L: no min); timeoutTime = now + 10000.
//   Resend: due when now > sentTime + roundTripTimeout; if sentCount <= QuickResendAttempts and fewer than
//   25 commands in flight the timeout is kept, else doubled; sentCount++. Due with sentCount > 7 or
//   now > timeoutTime: StatusCode TimeoutDisconnect, Disconnect (unsequenced, reserved 2). Resends stop in a
//   datagram when fewer than 80 bytes remain below the MTU. Ack removal matches (reliable_seq, channel,
//   unsequenced). [uncertain] VRChat's Photon 5.1.17 values: photon-deep-transport.md §4.3 repeats 10000 / 200 /
//   5 / 50 and adds a 50 ms service interval, all marked uncertain.
struct ReliabilityDefaults {
    std::uint16_t mtu;                     // MaximumTransferUnit
    std::uint8_t  channel_count;           // ChannelCount (application channels)
    std::uint16_t disconnect_timeout_ms;   // DisconnectTimeout
    std::uint8_t  sent_count_allowance;    // SentCountAllowance
    std::uint8_t  quick_resend_attempts;   // QuickResendAttempts (max 4)
    std::uint16_t initial_resend_time_max; // InitialResendTimeMax, ms (M only)
    std::uint16_t time_ping_interval_ms;   // TimePingInterval
    std::uint8_t  send_window_size;        // SendWindowSize (M only)
    std::uint8_t  command_buffer_size;     // commandBufferSize (warningSize also 100)
    std::uint16_t initial_rtt_ms;          // initial roundTripTime: M 200, L 300
    std::uint8_t  initial_rtt_variance;    // initial variance: M 5, L 0
};
inline constexpr ReliabilityDefaults kReliabilityDefaultsM{1200, 2, 10000, 7, 0, 400, 1000, 50, 100, 200, 5};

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
//   GCM (mode 13):                  mtu - 72 (= 12 cmd + 20 fragment + 35 envelope + 5 inner)  (1128 at MTU 1200)
//                                   [disasm 2026.4.1: GetFragmentLength @0xA3D1F14, Encryptor::calculateFragmentLength @0xEEBDA90]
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
// Legacy Init, sent as SendReliable on channel 0 (fragmented if needed). With a PhotonToken set
// (VRChat's Master and Game legs) PhotonTokenInitRequest replaces it.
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
                                                      //   (client-behavior.md §5.1). VRChat's op231 response carries only keys 0 (Byte 13) and 1
                                                      //   (ByteArray 32) [seen:1] (captures/op231-op226-flow-2026-12-07.md). [uncertain]
                                                      //   photon-deep-transport.md §6.2 calls secret1/secret2 "the AES-GCM keys for the two
                                                      //   directions"; the capture and the library code disagree with it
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

// PhotonMessageMagic::F5, C->S; docs/protocol/photon-transport.md §6.2 (M PeerBase.WriteInitV3)
// Replaces PhotonInitMessage when the internal UseInitV3 flag is set (default false). Framed like the
// legacy Init (first SendReliable on channel 0). [uncertain] whether servers expect it inside type 6.
struct PhotonInitV3Message {                     // variable size; parse in member order
    PhotonMessageMagic         magic;            // 0x00 0xF5
    InitV3Flags                flags;            // 0x01 u16 BE, bit mask
    std::uint8_t               protocol;         // 0x03 16 or 18 (decimal, unlike the legacy 6 / 8)
    std::uint8_t               client_version[4];// 0x04 v0..v3
    std::uint8_t               client_sdk_id_shifted; // 0x08
    std::uint8_t               zero;             // 0x09 0
    std::string                app_id;           // 0x0A u8 length (<= 255), then UTF-8. Empty AppId -> "Master" (legacy uses "LoadBalancing")
    std::vector<std::uint8_t>  token;            // u16 BE length, then bytes; length 0 if no byte[] token
    std::vector<std::uint8_t>  custom_init;      // rest: Dictionary<byte,object> with type code, Protocol16/18 (key 0 = CustomInitData if any)
};

// C->S Init when a PhotonToken is set; docs/protocol/photon-transport.md §6.1 (M PeerBase.WriteInitRequest),
// docs/protocol/client-behavior.md §2.3 (VRChat, Romantic S3-FIRST-CAPTURE.md §2.4(b))
// ASCII request head, then the token. VRChat: with AuthOnce the Master and Game connects carry the op231
// token here and send no auth operation; the server answers with an Authenticate (op 230) response.
// VRChat values seen: clientversion=5.1.17.0, protocol=GpBinaryV18, sid=31, Content-Length 5679, sent as 6
// SendFragment commands. Example head:
//   POST /?init=&app=<AppId>&clientversion=5.1.17.0&protocol=GpBinaryV18&sid=31& HTTP/1.1\r\n
//   Host: <host:port>\r\nContent-Length: 5679\r\n\r\n
// Body begins 07 AC 2C: Protocol18 String (0x07), varuint length 5676, then 5676 bytes of base64 text
// (decoding as a P18 String is the note's arithmetic).
struct PhotonTokenInitRequest {                  // variable size; parse in member order
    std::string               app_id;            // query "init=&app=<AppId>&": pairs written key=value& in this order, no URL escaping, trailing &
    std::string               client_version;    // query "clientversion=", e.g. 5.1.17.0
    std::string               protocol;          // query "protocol=", GpBinaryV16 or GpBinaryV18
    std::uint8_t              sid;               // query "sid=", decimal ClientSdkIdShifted. VRChat 31 = 15 << 1 | 1: bit 0 set, where
                                                 //   photon-transport.md §6.1 writes | 0. [uncertain] meaning of bit 0 (perhaps "release SDK")
    bool                      ipv6;              // appends "&IPv6" (giving "&&IPv6") when the server address is IPv6
    std::string               host;              // "Host: <serverAddress>" header
    std::vector<std::uint8_t> token;             // Content-Length bytes: the token serialized with the active protocol
};

// One message on a raw TCP connection (ConnectionProtocol Tcp, DoFraming); docs/protocol/photon-transport.md §10.1
// No fragmentation over TCP. The Init uses the same frame with channel 0, mode 1 (FB <len> 00 01).
struct PhotonTcpFrame {                          // variable size; parse in member order
    std::uint8_t              magic;             // 0x00 0xFB
    std::int32_t              length;            // 0x01 BE; total length including this 7-byte header
    std::uint8_t              channel_id;        // 0x05
    DeliveryMode              delivery;          // 0x06 M: DeliveryMode; L: 1 reliable / 0 unreliable
    std::vector<std::uint8_t> message;           // 0x07 PhotonMessageHeader + body (magic F3; L also accepts F4)
};

// TCP ping; docs/protocol/photon-transport.md §10.1. A leading 0xF0 means ping. RTT = now - echo; the
// server time offset is taken from the first result. M also handles an incoming F3 07 01 (InternalOperationResponse
// Ping) at once instead of queueing it.
#pragma pack(push, 1)
struct PhotonTcpPing {                           // C->S, 0x05 bytes
    std::uint8_t magic;                          // 0x00 0xF0
    std::int32_t client_time;                    // 0x01 BE
};
static_assert(sizeof(PhotonTcpPing) == 0x05);
static_assert(offsetof(PhotonTcpPing, client_time) == 0x01);
struct PhotonTcpPingReply {                      // S->C, 0x09 bytes
    std::uint8_t magic;                          // 0x00 0xF0
    std::int32_t server_time;                    // 0x01 BE
    std::int32_t client_time_echo;               // 0x05 BE
};
static_assert(sizeof(PhotonTcpPingReply) == 0x09);
static_assert(offsetof(PhotonTcpPingReply, server_time)      == 0x01);
static_assert(offsetof(PhotonTcpPingReply, client_time_echo) == 0x05);
#pragma pack(pop)

// WebSocket connect (ConnectionProtocol WebSocket 4 / WebSocketSecure 5, DoFraming false);
// docs/protocol/photon-transport.md §10.2; docs/protocol/photon-deep-transport.md §3, §7
// Each binary WS message is one bare PhotonMessageHeader + body: no eNet commands, no CRC, no 7-byte frame.
// Ping = InternalOperationRequest op 1 {1: i32 clientTime}; response op 1 {1: clientTimeEcho, 2: serverTime}.
// While Connecting, the first ping response completes the init (PingUsedAsInit). An Init message is sent
// only when a PhotonToken is set (&xInit= in the URL, token as the first message).
// VRChat NameServer / Master: WebSocketSecure on 443, URL query ?libversion=5.1.17.0&app=bf0942f7…, upgrade
// headers Upgrade: websocket, Sec-WebSocket-Version: 13, Sec-WebSocket-Key, Sec-WebSocket-Protocol, client id
// websocket-sharp/1.0; TLS by the Mono / BouncyCastle stack. (Disagreement on WSS vs UDP: vrchat-join.hpp.)
struct PhotonWebSocketConnect {
    std::string                url;              // <serverAddress>/?libversion=<ver>&sid=<sdkIdShifted>[&app=<AppId>][&IPv6][&xInit=]
    std::string                subprotocol;      // Sec-WebSocket-Protocol: GpBinaryV16 or GpBinaryV18
    std::optional<std::vector<std::uint8_t>> init_token; // first message, only with &xInit=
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


namespace ack2_example { // VRChat client, captures/eac-photon-plaintext.txt line [18953], inner plaintext offset 0x05
constexpr std::array<std::uint8_t, 0x14> bytes{
    0x11, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x82, 0x8C, 0x95, 0xF4, 0x97};
constexpr auto v = std::bit_cast<CmdAck>(bytes);
static_assert(v.header.command_type == PhotonCommandType::Ack2);
static_assert(v.header.channel_id == 0x00);
static_assert(v.header.flags == 0x00);
static_assert(v.header.reserved == 0x04);         // client
static_assert(v.header.length == 0x14000000);     // BE: decoded 20
static_assert(v.header.reliable_seq == 0);
static_assert(v.acked_seq == static_cast<std::int32_t>(0x82000000)); // BE: decoded 0x82, the incoming event's reliable_seq
static_assert(v.acked_sent_time == static_cast<std::int32_t>(0x97F4958C)); // BE: 8C 95 F4 97
} // namespace ack2_example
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
