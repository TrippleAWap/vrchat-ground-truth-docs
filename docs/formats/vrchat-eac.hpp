// Format:  VRChat's EasyAntiCheat (EOS AntiCheat) message relay over Photon: event 66 on the
//          GameServer connection. Server -> client is an EventData with code 66, client -> server
//          is op 253 RaiseEvent with param 244 = 66; both carry one opaque EOS AntiCheat blob in
//          param 245. Also the first bytes of that blob as captured, the EOS AntiCheat call order
//          on the client, and the session state that call order implies. Sits above
//          photon-messages.hpp (photon_msg) and vrchat-events.hpp (vrc_events::VrcEventCode).
// Covers:  the retail desktop client (Windows, VRChat build 1936 era, Unity 6000.0.67f1-DWR),
//          captures of 2026-12-05 and 2026-12-07; the EOS AntiCheat API surface VRChat links
//          (EacApiCall) and the two desktop attestation tiers (join vs continuous). iOS/Android/
//          Quest have no EAC and no event 66; their attestation is in vrchat-auth.hpp
//          (docs/protocol/vrchat-join-sequence.md "iOS join flow").
//          The EAC/EOS client internals the blob is built from -- its AES-256-GCM crypto, the EOS SDK
//          ProtectMessage envelope, the decrypted module, the dispatch VM and the kernel driver -- are
//          in vrchat-eac-module.hpp (vrc_eac_module). Out of scope here: what the protected plaintext
//          means, Epic's backend validation, the EOS JSON control packets beyond their names, the
//          server-side AuthCookie that gates op 226 (no wire form: see vrchat-join.hpp), the REST call
//          that mints the EOS token (GET /auth/user/eos/token, REST headers).
// Order:   Photon parts as in photon-messages.hpp (Protocol18). The blob is opaque bytes; the
//          few blob fields named below are read as single bytes, so no byte order is claimed.
// Sources: docs/protocol/vrchat-eac.md, docs/protocol/captures/eac-photon-plaintext.txt
//          (PhotonEncryptorPlugin.dll egencrypt2/egdecrypt2 plaintext, 6 outgoing + 3 incoming
//          datagrams of one session, 2026-12-05), docs/protocol/photon-wire-reference-2026-12-06.md
//          ("Event 66"), docs/protocol/photon-deep-events.md §2 (event 66),
//          docs/protocol/vrchat-join-sequence.md (Phase 5);
//          retail GameAssembly.dll (Steam, build 1936 era, sha256 5dd5f237...): the EOS AntiCheat
//          function surface VRChat links (plaintext P/Invoke name strings; the il2cpp metadata is
//          encrypted so names/RVAs are not available, but the EOS_AntiCheat* symbols are readable);
//          openvrc docs/EAC_NEXT_STEPS.md (TrippleAWap/openvrc, pt4-pt9 live donor experiments,
//          2026-12-04..07): the controlled tests that pin the op 226 gate as per-connection.
// History: 2026-12-26 documented the EAC/EOS client internals (AES-256-GCM message crypto, the decrypted
//          module, the dispatch VM and the kernel driver) in a new header vrchat-eac-module.hpp
//          (vrc_eac_module). 2026-12-23 CORRECTED the join tier from account/PUID-scoped to PER-CONNECTION, and moved
//          the donor-relay failure from tier 2 to tier 1 (op 226 32752): openvrc's pt8 concurrent test
//          proved a separate process cannot inherit another process's EAC validity even on the same
//          account. 2026-12-23 earlier: added the EOS AntiCheat API surface VRChat uses (EacApiCall) and
//          the two attestation tiers (join vs continuous ClientAuthStatus); 2026-12-21 created.
//
// Capture format (eac-photon-plaintext.txt): each line is one datagram's inner plaintext
// (photon_transport::PhotonEncryptedDatagramInner). blobAt = offset of the EAC blob in that
// plaintext; ctx = 64 bytes starting 24 bytes before the blob (so longer messages are cut
// off). Bytes after a command's `length` are stale buffer contents, not part of the datagram.
#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "photon-transport.hpp"  // PhotonCommandHeader, for the capture check
#include "vrchat-events.hpp"     // vrc_events::VrcEventCode::AntiCheat (66)

namespace vrc_eac {

// ---------------------------------------------------------------------------------------
// EOS AntiCheat client session (state machine)
// ---------------------------------------------------------------------------------------

// The client's EOS AntiCheat session as implied by the order of EOS SDK calls captured on the
// retail client. No state variable was read from the binary: these are our names, no values.
// docs/protocol/vrchat-eac.md "The EAC handshake (captured live)", "EOS AntiCheat call flow";
// docs/protocol/runtime-capture-2026-12-04.md (EndSession -> BeginSession on a region switch)
enum class EacSessionState : std::uint8_t {
    NoPlatform,      // initial: before EOS_Platform_Create
    PlatformCreated, // EOS platform exists (product_id a4a57ff548934dbeba0cc7c62cdf9f34)
    ConnectLoggedIn, // EOS_Connect_Login done: credential type 9, token = VRChat-minted EOS JWT
                     // (aud/iss "VrcEosProvider", ~60 s lifetime) for the account being joined
    SessionActive,   // EOS_AntiCheatClient_BeginSession (Mode = ClientServer) returned success
};

enum class EacSessionEvent : std::uint8_t {
    PlatformCreate,           // EOS_Platform_Create
    ConnectLogin,             // EOS_Connect_Login (+ EOS_Connect_CreateUser if the account has no product user)
    BeginSession,             // AddNotifyMessageToServer, AddNotifyClientIntegrityViolated, then BeginSession
    EndSession,               // EOS AntiCheat EndSession: on a Photon region switch
    ReceiveMessageFromServer, // event 66 arrived; blob fed to EOS_AntiCheatClient_ReceiveMessageFromServer,
                              // which triggers MessageToServer -> op 253 {244: 66, 245: blob}
};

struct EacSessionTransition { EacSessionState from; EacSessionEvent on; EacSessionState to; };

// Observed transitions. Pairs not listed: unknown (no capture shows them).
inline constexpr std::array<EacSessionTransition, 6> kEacSessionTransitions{{
    // vrchat-eac.md handshake call order
    {EacSessionState::NoPlatform,      EacSessionEvent::PlatformCreate,           EacSessionState::PlatformCreated},
    // vrchat-eac.md handshake call order; "EOS AntiCheat call flow" (credential type 9)
    {EacSessionState::PlatformCreated, EacSessionEvent::ConnectLogin,             EacSessionState::ConnectLoggedIn},
    // vrchat-eac.md: "AntiCheat Session Begin: Success" before op 231
    {EacSessionState::ConnectLoggedIn, EacSessionEvent::BeginSession,             EacSessionState::SessionActive},
    // vrchat-eac.md: ~69 ReceiveMessageFromServer <-> ~70 MessageToServer in the first ~15 s
    {EacSessionState::SessionActive,   EacSessionEvent::ReceiveMessageFromServer, EacSessionState::SessionActive},
    // runtime-capture-2026-12-04.md "join state machine order": EndSession -> BeginSession on a
    // region switch. [uncertain] that EndSession returns to ConnectLoggedIn (the EOS login is
    // not seen again before the new BeginSession, so it is assumed to persist)
    {EacSessionState::SessionActive,   EacSessionEvent::EndSession,               EacSessionState::ConnectLoggedIn},
    {EacSessionState::ConnectLoggedIn, EacSessionEvent::EndSession,               EacSessionState::ConnectLoggedIn},
}};
// The last row: [uncertain] EndSession without an active session; listed only so the table is
// total for EndSession. TODO drop it if a capture shows EndSession only from SessionActive.
// AddNotifyClientIntegrityViolated never fired in the captures (the retail process is genuine);
// it is the local half of the continuous-attestation tier described under EacApiCall below. On a
// GameServer disconnect the session is not seen to end (2026-12-05 capture).

constexpr bool eac_reachable(EacSessionState s) {
    std::array<EacSessionState, 4> seen{EacSessionState::NoPlatform};  // initial state; size = number of states
    std::size_t n = 1;
    for (std::size_t i = 0; i < n; ++i) {
        if (seen[i] == s) return true;
        for (const auto& t : kEacSessionTransitions) {
            bool known = t.from != seen[i];
            for (std::size_t j = 0; j < n && !known; ++j) known = seen[j] == t.to;
            if (!known) seen[n++] = t.to;
        }
    }
    return false;
}
constexpr bool eac_can_leave(EacSessionState s) {
    for (const auto& t : kEacSessionTransitions) if (t.from == s) return true;
    return false;
}
static_assert(eac_reachable(EacSessionState::PlatformCreated) &&
              eac_reachable(EacSessionState::ConnectLoggedIn) &&
              eac_reachable(EacSessionState::SessionActive));
static_assert(eac_can_leave(EacSessionState::NoPlatform) && eac_can_leave(EacSessionState::PlatformCreated) &&
              eac_can_leave(EacSessionState::ConnectLoggedIn) && eac_can_leave(EacSessionState::SessionActive));

// Names of the EOS AntiCheat login/session packets ("EOS-call JSON packets",
// {"name": "...", "id": N, ...}) in the order captured. Names only: the packet layout is out
// of scope. Values are positions in the captured order, not protocol values.
// docs/protocol/vrchat-eac.md "EOS AntiCheat call flow (exact, both ends)"
enum class EacControlPacket : std::uint8_t {
    Handshake                              = 0, // "handshake" (carries a timestamp)
    InitializeEos                          = 1, // "initialize_eos", productName=VRChat
    CreatePlatform                         = 2, // "create_platform", product_id a4a57ff548934dbeba0cc7c62cdf9f34,
                                                // client_id xyza78910ITit2HAPSDOzpe9gf8y9lAY
    AntiCheatClientAddNotifyMessageToServer = 3, // "AntiCheatClient_AddNotifyMessageToServer" (bind)
    BeginSession                           = 4, // "begin_session"
    ReceiveMessage                         = 5, // "receive_message", streamed for the whole session
};

// ---------------------------------------------------------------------------------------
// EOS AntiCheat API surface and the two attestation tiers (desktop only)
// ---------------------------------------------------------------------------------------

// The EOS AntiCheat functions VRChat links, grouped. Every name below is present in the retail
// GameAssembly.dll string table [confirmed: sha256 5dd5f237...] (these are the P/Invoke targets
// into EOSSDK-Win64-Shipping.dll). Semantics are the PUBLIC Epic EOS SDK contract, not RE'd here;
// this enum records WHICH calls VRChat uses, not a wire format (values are identifiers). The
// client half is what the captures show on the retail client (EacControlPacket / event 66); the
// server + peer halves are embedded too, because a VRChat instance's authority also runs the
// AntiCheat *server* role and clients additionally attest each other peer-to-peer.
enum class EacApiCall : std::uint8_t {
    // -- Client role (the joining client; drives EacSessionState) --
    ClientBeginSession,                 // EOS_AntiCheatClient_BeginSession (Mode = ClientServer)
    ClientEndSession,                   // EOS_AntiCheatClient_EndSession (region switch)
    ClientAddNotifyMessageToServer,     // outbound blob callback -> op 253 {244:66,245:blob}
    ClientReceiveMessageFromServer,     // inbound event-66 blob fed here
    ClientAddNotifyClientIntegrityViolated, // local tamper callback (never fired on genuine retail)
    ClientPollStatus,                   // poll the local client's anti-cheat status
    ClientProtectMessage,               // sign/seal an outbound gameplay message (+ GetProtectMessageOutputLength)
    ClientUnprotectMessage,             // verify/open an inbound protected message
    ClientRegisterPeer,                 // peer mesh: another client in the instance
    ClientUnregisterPeer,
    ClientAddNotifyMessageToPeer,       // outbound peer-to-peer anti-cheat blob
    ClientReceiveMessageFromPeer,       // inbound peer-to-peer anti-cheat blob
    ClientAddNotifyPeerActionRequired,  // a peer must be acted on (e.g. dropped)
    ClientAddNotifyPeerAuthStatusChanged, // a peer's auth status changed
    ClientGetModuleBuildId,             // EAC module build id
    ClientGetSystemRequirementStatus,   // host meets EAC system requirements
    ClientAddExternalIntegrityCatalog,  // register extra protected modules
    // -- Server role (instance authority / VRChat game server) --
    ServerBeginSession,                 // EOS_AntiCheatServer_BeginSession
    ServerRegisterClient,               // admit a client to the AntiCheat session (+ SetClientDetails,
                                        // SetClientNetworkState, SetGameSessionId, UnregisterClient)
    ServerReceiveMessageFromClient,     // inbound client blob (the op-253 the client sent)
    ServerAddNotifyMessageToClient,     // outbound blob -> event 66 to a client
    ServerAddNotifyClientAuthStatusChanged, // <-- the "fully attested" signal: the client's EAC auth
                                        // status reaching authenticated (vs invalid/timed-out)
    ServerAddNotifyClientActionRequired,// server told to act on a client (e.g. remove) on a violation
};

// The two attestation tiers (desktop). The op 226 gate and the continuous loop are DIFFERENT
// checks, which is why a borrowed/proxied session behaves as it does:
//
//  1. JOIN tier (one-shot): the op 231 custom-auth webhook stamps the AuthCookie "EAC-valid", and
//     op 226 passes iff it is stamped, else 32752. NO integrity field is in the op 231 params
//     (vrc_auth::PhotonCustomAuthQuery) -- the bit is set server-side. The webhook binds it to the
//     genuine client's OWN in-process EOS/EAC session (brought up via EOS_Connect_Login credential
//     type 9, the VrcEosProvider JWT, then EOS_AntiCheatClient_BeginSession) CORRELATED TO THAT SAME
//     PROCESS'S Photon/login connection. It is PER-CONNECTION, not per-account: proving the account's
//     EOS ProductUserId is EAC-valid elsewhere does NOT make a separate connection join-valid.
//     [confirmed: openvrc docs/EAC_NEXT_STEPS.md pt8 (2026-12-07) concurrent test -- with genuine
//     retail IN-WORLD on the account (PUID provably op 226-valid), a SEPARATE process pointed at the
//     same account, same donor and same IP STILL gets 32752; the account-level, donor-level and
//     live-pipeline theories are all eliminated in that test's table.] The EAC-emulator case that DOES
//     pass op 226 is a genuine VRChat.exe whose EOSSDK is a wrapper emulator (EOSSDK-Win64-Shipping.dll
//     + .real.dll) loaded IN-PROCESS while that same process makes the Photon join -- the same-process
//     binding still holds; the emulator only swaps the SDK, it does not move the session out of the
//     joining process.
//
//  2. CONTINUOUS tier ("fully attested"): after the join, the GameServer runs the event-66
//     ProtectMessage loop (client ReceiveMessageFromServer/MessageToServer vs server
//     ReceiveMessageFromClient/MessageToClient). Epic's backend validates the live integrity of
//     the CLIENT'S OWN PROCESS; the server learns the result through ClientAuthStatusChanged and
//     acts through ClientActionRequired; EAC disconnects a client that stops replying. event 66 is
//     POST-join -- it only flows once in-world (op 226 is rejected ~176 ms in, before any EAC message
//     is exchanged), so it is NOT the op 226 gate. This tier binds to the running process, not the account.
//
// Why a reimplemented client that relays EAC to an EXTERNAL donor over a socket (e.g. openvrc) is not
// attested: it fails at TIER 1 -- op 226 returns 32752 and it never joins. Its EOS/EAC session lives in
// the donor process, not in the process making the Photon join, so the per-connection/same-process
// binding is absent and the webhook never stamps the bit. (A hypothetical tier-1 bypass would then still
// hit the tier-2 process-binding wall above, but that is moot: the donor relay is already blocked at the
// join gate.) The retail client passes because its genuine process owns BOTH the in-process EOS/EAC
// session AND the Photon connection. [confirmed: openvrc docs/EAC_NEXT_STEPS.md pt8 full elimination
// table + co-process conclusion; event-66 post-join ordering confirmed empirically there. This CORRECTS
// an earlier draft of this block that called tier 1 account/PUID-scoped and placed the proxy failure at
// tier 2 -- the failure is at tier 1, and the binding is per-connection.]

// ---------------------------------------------------------------------------------------
// Fixed-size blob prefix
// ---------------------------------------------------------------------------------------

#pragma pack(push, 1)

// First 0x14 bytes of the param-245 blob, both directions, as captured. Blobs seen: 24, 48 and
// 372 bytes (eac-photon-plaintext.txt), 24 / 48 / 512 (photon-wire-reference-2026-12-06.md);
// "small (24-512 B), start with 0200" (vrchat-eac.md). Field names are ours.
// docs/protocol/captures/eac-photon-plaintext.txt (9 blobs, one session)
struct EacBlobPrefix {                 // 0x14 bytes
    std::uint8_t lead[2];              // 0x00 02 00 [seen:9]. photon-wire-reference calls it "version"
    std::uint8_t kind;                 // 0x02 TODO meaning: 0x03, 0x07, 0x0B, 0x47 [seen:9]; wire-reference also lists
                                       //      0x13, 0x23. photon-wire-reference calls it "<len>".
                                       //      NOT the blob length: 0x47 and 0x07 on 24-byte blobs, 0x03 on 48 and 372
    std::uint8_t unk_03;               // 0x03 00 [seen:9]
    std::uint8_t session_tag[2];       // 0x04 per-session tag: da 0d in all 9 blobs of this session; vrchat-eac.md lists
                                       //      4e73, 827b, 4122, da0d from different sessions.
                                       //      NOT a constant magic "19 58" (photon-wire-reference-2026-12-06.md): the
                                       //      captured session shows da 0d, and the tag differs per session
    std::uint8_t unk_06[14];           // 0x06 all zero [seen:9]. [uncertain] photon-wire-reference puts "six zero bytes,
                                       //      then an 8-byte counter/MAC" at 0x06; the captured blobs have 14 zeros here
};
static_assert(sizeof(EacBlobPrefix) == 0x14);
static_assert(offsetof(EacBlobPrefix, kind)        == 0x02);
static_assert(offsetof(EacBlobPrefix, unk_03)      == 0x03);
static_assert(offsetof(EacBlobPrefix, session_tag) == 0x04);
static_assert(offsetof(EacBlobPrefix, unk_06)      == 0x06);

#pragma pack(pop)

// ---------------------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------------------

// The whole param-245 blob. Relay it verbatim: EAC disconnects the client if it stops replying.
// It rides the EOS AntiCheat message channel (inbound via ReceiveMessageFromServer, outbound via the
// AddNotifyMessageToServer callback), not ProtectMessage. The EAC module protects its messages with
// AES-256-GCM (vrc_eac_module::EacCryptoTables) under a per-session key the EAC backend negotiates, so a
// blob cannot be forged offline. [uncertain] whether every blob is a full AEAD envelope: the 24-byte ones
// are too short for a 16-byte GCM tag after the 0x14 prefix. See vrc_eac_module for the module internals.
// docs/protocol/vrchat-eac.md; docs/protocol/photon-wire-reference-2026-12-06.md
struct EacBlob {                       // variable size; parse in member order
    EacBlobPrefix             prefix;  // 0x00
    std::vector<std::uint8_t> rest;    // 0x14 until end of blob; opaque EOS AntiCheat data (out of scope).
                                       //      [uncertain] seen:2: in the 48- and 372-byte blobs (kind 0x03) the u32 LE at
                                       //      0x18 equals blob length - 24 (0x18, 0x15C); 24-byte blobs end at 0x18
};

// vrc_events::VrcEventCode::AntiCheat (66), S->C, sender 0. Photon EventData F3 04 42 02.
// Starts ~3.9 s after the op 226 #2 response, only on the GameServer connection, and runs for
// the whole stay in the room. Reliable: SendReliable on channel 0 [seen:3].
// docs/protocol/captures/eac-photon-plaintext.txt (3 datagrams); docs/protocol/vrchat-eac.md
struct EacServerMessage {              // EventData parameters, wire order
    EacBlob      blob;                 // param 245 (Data), ByteArray (0x43), varuint length; 24 and 48 bytes seen.
                                       //   Fed to EOS_AntiCheatClient_ReceiveMessageFromServer
    std::int32_t sender;               // param 254 (ActorNr), Int; IntZero (fe 1e) = 0 = server [seen:2].
                                       //   photon-wire-reference-2026-12-06.md calls this 2nd param truncated/unknown;
                                       //   the egdecrypt2 capture settles it as key 254
};

// Op 253 RaiseEvent, C->S, the reply to each EacServerMessage (MessageToServer callback).
// Exactly 2 parameters; default receivers; reliable, SendReliable on channel 0 [seen:3].
// A 24-byte blob gives a 34-byte message (F3 02 FD 02 + 7 + 3 + 24).
// docs/protocol/captures/eac-photon-plaintext.txt (3 datagrams); docs/protocol/vrchat-eac.md
struct EacClientMessage {              // OperationRequest parameters, wire order
    vrc_events::VrcEventCode code;     // param 244 (Code), Byte 0x42 = 66 (AntiCheat)
    EacBlob                  blob;     // param 245 (Data), ByteArray (0x43), varuint length; 24 and 372 bytes seen
};

// Capture checks: command headers from eac-photon-plaintext.txt (real bytes; BE members
// asserted as raw values on a little-endian host).
namespace eac_incoming_command_example { // line [18336] DECRYPT, plaintext offset 5
constexpr std::array<std::uint8_t, 0x0C> bytes{
    0x06, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x80};
constexpr auto v = std::bit_cast<photon_transport::PhotonCommandHeader>(bytes);
static_assert(v.command_type == photon_transport::PhotonCommandType::SendReliable);
static_assert(v.channel_id == 0x00);
static_assert(v.flags == 0x01);                  // Reliable
static_assert(v.reserved == 0x00);               // server
static_assert(v.length == 0x2D000000);           // BE: decoded 45 = 12 + 33-byte message
static_assert(v.reliable_seq == static_cast<std::int32_t>(0x80000000)); // BE: decoded 0x80
} // namespace eac_incoming_command_example

namespace eac_outgoing_command_example { // line [18814] ENCRYPT, plaintext offset 5
constexpr std::array<std::uint8_t, 0x0C> bytes{
    0x06, 0x00, 0x01, 0x04, 0x00, 0x00, 0x00, 0x2E, 0x00, 0x00, 0x00, 0x87};
constexpr auto v = std::bit_cast<photon_transport::PhotonCommandHeader>(bytes);
static_assert(v.command_type == photon_transport::PhotonCommandType::SendReliable);
static_assert(v.flags == 0x01);
static_assert(v.reserved == 0x04);               // client
static_assert(v.length == 0x2E000000);           // BE: decoded 46 = 12 + 34-byte message
static_assert(v.reliable_seq == static_cast<std::int32_t>(0x87000000)); // BE: decoded 0x87
} // namespace eac_outgoing_command_example

namespace eac_blob_prefix_example { // line [18814] ENCRYPT, blob bytes 0x00..0x13
constexpr std::array<std::uint8_t, 0x14> bytes{
    0x02, 0x00, 0x47, 0x00, 0xDA, 0x0D, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
constexpr auto v = std::bit_cast<EacBlobPrefix>(bytes);
static_assert(v.lead[0] == 0x02 && v.lead[1] == 0x00);
static_assert(v.kind == 0x47);
static_assert(v.unk_03 == 0x00);
static_assert(v.session_tag[0] == 0xDA && v.session_tag[1] == 0x0D);
static_assert(v.unk_06[0] == 0x00 && v.unk_06[13] == 0x00);
} // namespace eac_blob_prefix_example

} // namespace vrc_eac

// Example: incoming event 66, docs/protocol/captures/eac-photon-plaintext.txt line [18336]
// (one datagram's inner plaintext, decrypted by egdecrypt2; session-specific values kept,
// they identify nothing).
//   00  01                         command_count          1 (PhotonEncryptedDatagramInner)
//   01  8C 95 F2 36                sent_time              0x8C95F236 (BE)
//   05  06 00 01 00                command header         SendReliable, channel 0, flags 1, reserved 0
//   09  00 00 00 2D                length                 45
//   0D  00 00 00 80                reliable_seq           0x80
//   11  F3 04                      PhotonMessageHeader    Event
//   13  42                         EventData.code         66 AntiCheat
//   14  02                         parameter count        2
//   15  F5 43 18                   key 245                ByteArray, 24 bytes:
//   18  02 00 0B 00 DA 0D            prefix               kind 0x0B, session tag da 0d
//   1E  00 … 00                      unk_06               14 zero bytes
//   2C  B1 AC 64 6B                  rest
//   30  FE 1E                      key 254                IntZero = sender 0 (server)
//
// Example: outgoing reply, same file line [18814] (ctx starts at plaintext offset 3)
//   05  06 00 01 04 00 00 00 2E 00 00 00 87    SendReliable, channel 0, reserved 4, length 46, seq 0x87
//   11  F3 02 FD 02                OperationRequest op 253 RaiseEvent, 2 parameters
//   15  F4 03 42                   key 244 Code           Byte 66
//   18  F5 43 18                   key 245 Data           ByteArray, 24 bytes
//   1B  02 00 47 00 DA 0D 00 … 00 15 7A 91 B7             EacBlob (kind 0x47)
//   (the 16 bytes after offset 0x33 in the line are stale buffer contents, past the command)
//
// Example: the client's acks in the same file (lines [18953], [19179], [19362]) are command
// type 17 (Ack2) in the CmdAck layout; see photon-transport.hpp PhotonCommandType::Ack2.
//   05  11 00 00 04 00 00 00 14 00 00 00 00    Ack2, channel 0, flags 0, reserved 4, length 20
//   11  00 00 00 82                acked_seq              0x82 (the incoming event of line [18949])
//   15  8C 95 F4 97                acked_sent_time        sent_time of that incoming datagram
