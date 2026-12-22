// Format:  VRChat join sequence as state machines: (1) one Photon peer connection (transport
//          connection states, values from the Photon.Client library), (2) the datagram-encryption
//          latch on that connection, (3) the overall launch -> in-room join across the Photon
//          NameServer, Master and GameServer, with the op 226 gate (return code 32752). Also the
//          server endpoints each leg uses, the failure codes per step, and the first traffic after
//          a join. Message layouts are not repeated here: they are in photon-transport.hpp,
//          photon-messages.hpp, vrchat-events.hpp and vrchat-eac.hpp.
// Covers:  the desktop (Windows) retail client of 2026-12 (VRChat build 1936, Unity
//          6000.0.67f1-DWR, Photon client library 5.1.17.0); iOS differences are noted per
//          state/event. "HIST-2021" marks the 2021-22 bot-era flow. Out of scope: the REST calls
//          (login, 2FA, /instances, /travel token, /auth/user/eos/token: REST API headers), EAC
//          internals (vrchat-eac.hpp), the server-side webhook and AuthCookie (not observable on
//          the wire; see the Joining state).
// Order:   no wire data of its own. State and event enums are std::uint8_t.
// Sources: docs/protocol/vrchat-join-sequence.md (phases 0-5, failure table, iOS),
//          docs/protocol/client-behavior.md §2, §4, §5.3, §6, §7,
//          docs/protocol/runtime-capture-2026-12-04.md (client log join order),
//          docs/protocol/vrchat-eac.md (op 226 gate, 32752, timing),
//          docs/protocol/captures/op231-op226-flow-2026-12-07.md,
//          docs/protocol/photon-deep-transport.md §1, §5, docs/protocol/photon-transport.md §2, §6.3, §7,
//          docs/protocol/photon-serialization.md §6.1, §6.2, docs/protocol/photon-wire-reference-2026-12-06.md,
//          docs/protocol/vrchat-photon.md §1, §2.1, §6.11.
// History: 2026-12-21 created from the notes above.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include "photon-messages.hpp"  // photon_msg::PhotonErrorCode, PhotonOperationCode, PhotonConnectionProtocol
#include "vrchat-events.hpp"    // vrc_events::VrcEventCode

namespace vrc_join {

// =======================================================================================
// Machine 1: one Photon peer connection (transport level)
// =======================================================================================

// Photon.Client ConnectionStateValue (ConnectionStateValue.cs in the readable mobile decompile,
// com.vrchat.mobile_v2026.4.10100). Values are the library's.
// docs/protocol/photon-deep-transport.md §5
enum class PhotonConnectionState : std::uint8_t {
    Disconnected                  = 0, // initial; also after a closed connection
    Connecting                    = 1, // socket opening / Connect command queued
    Connected                     = 3, // VerifyConnect received; Init (photon_transport::PhotonInitMessage) queued
    Disconnecting                 = 4, // Disconnect command sent by the client
    AcknowledgingDisconnect       = 5, // TODO no note says what leads here (see table)
    Zombie                        = 6, // reliable resend limit or disconnect timeout hit
    ConnectingHandleVerifyConnect = 7, // waiting for VerifyConnect (R5 library only; the 4.1.8.14 decompile in
                                       // photon-transport.md §2.2 handles VerifyConnect in Connecting)
};

// Photon.Client PeerStateValue (PeerStateValue.cs): the application-level state reported
// beside PhotonConnectionState. Values are the library's.
// Order in docs/protocol/photon-deep-transport.md §5: Connected (3) -> Init / InitResponse ->
// InitializingApplication (10) while op 231 / op 226 run. TODO: no transition table; the notes
// give only that ordering. The socket adds PhotonSocketState (Disconnected, Connecting,
// Connected, Disconnecting; values TODO).
// docs/protocol/photon-deep-transport.md §5
enum class PhotonPeerState : std::uint8_t {
    Disconnected            = 0,
    Connecting              = 1,
    Connected               = 3,
    Disconnecting           = 4,
    InitializingApplication = 10,
};

enum class PhotonConnectionEvent : std::uint8_t {
    ConnectCalled,          // client opens the socket and queues CmdConnect (channel 0xFF, reliable_seq 1)
    ConnectSent,            // CmdConnect sent (UDP)
    VerifyConnectReceived,  // CmdVerifyConnect arrived: peer id assigned; Init queued on channel 0
    DisconnectCalled,       // client sends CmdDisconnect (reliable when Connected, else unsequenced)
    LocalClose,             // client closes the socket after its Disconnect
    ResendLimitExceeded,    // a reliable command was resent more than SentCountAllowance (7) times or
                            // DisconnectTimeout (10000 ms) passed: StatusCode TimeoutDisconnect (1040)
    ServerDisconnect,       // CmdDisconnect from the server (reason in its reserved byte)
};

struct PhotonConnectionTransition { PhotonConnectionState from; PhotonConnectionEvent on; PhotonConnectionState to; };

// Observed transitions. Pairs not listed: unknown (the notes describe no default handling).
inline constexpr std::array<PhotonConnectionTransition, 8> kPhotonConnectionTransitions{{
    // photon-deep-transport.md §5 ("socket open -> CT_CONNECT"); photon-transport.md §6.3
    {PhotonConnectionState::Disconnected,                  PhotonConnectionEvent::ConnectCalled,         PhotonConnectionState::Connecting},
    // photon-deep-transport.md §5 lists 7 between CT_CONNECT and VerifyConnect.
    // [uncertain] that sending Connect is what moves 1 -> 7: inferred from that ordering only
    {PhotonConnectionState::Connecting,                    PhotonConnectionEvent::ConnectSent,           PhotonConnectionState::ConnectingHandleVerifyConnect},
    // photon-deep-transport.md §5
    {PhotonConnectionState::ConnectingHandleVerifyConnect, PhotonConnectionEvent::VerifyConnectReceived, PhotonConnectionState::Connected},
    // photon-transport.md §2.2 (decompile M 4.1.8.14 EnetPeer.ExecuteCommand case 3)
    {PhotonConnectionState::Connecting,                    PhotonConnectionEvent::VerifyConnectReceived, PhotonConnectionState::Connected},
    // photon-transport.md §7 (M EnetPeer.SendOutgoingCommands): state Zombie, then Disconnect
    // sent unsequenced with reserved byte 2
    {PhotonConnectionState::Connected,                     PhotonConnectionEvent::ResendLimitExceeded,   PhotonConnectionState::Zombie},
    // photon-transport.md §2.4: Disconnect is sent reliable when Connected. [uncertain] that the
    // state passes through Disconnecting: from the state's name
    {PhotonConnectionState::Connected,                     PhotonConnectionEvent::DisconnectCalled,      PhotonConnectionState::Disconnecting},
    // photon-transport.md §2.4 "client sends it then closes locally". [uncertain] target state
    {PhotonConnectionState::Disconnecting,                 PhotonConnectionEvent::LocalClose,            PhotonConnectionState::Disconnected},
    // photon-transport.md §2.4, §7: from Zombie the Disconnect goes out with reserved 2, then the
    // client closes. [uncertain] target state
    {PhotonConnectionState::Zombie,                        PhotonConnectionEvent::LocalClose,            PhotonConnectionState::Disconnected},
}};
// TODO: ServerDisconnect (CmdDisconnect from the server, photon-transport.md §2.4 maps its reserved
// byte to StatusCode DisconnectByServer*) leads to Disconnected or AcknowledgingDisconnect; no note
// says which, so it is not in the table and AcknowledgingDisconnect is unreachable below.

constexpr bool reachable(PhotonConnectionState s) {
    std::array<PhotonConnectionState, 7> seen{PhotonConnectionState::Disconnected};  // initial; size = number of states
    std::size_t n = 1;
    for (std::size_t i = 0; i < n; ++i) {
        if (seen[i] == s) return true;
        for (const auto& t : kPhotonConnectionTransitions) {
            bool known = t.from != seen[i];
            for (std::size_t j = 0; j < n && !known; ++j) known = seen[j] == t.to;
            if (!known) seen[n++] = t.to;
        }
    }
    return false;
}
constexpr bool can_leave(PhotonConnectionState s) {
    for (const auto& t : kPhotonConnectionTransitions) if (t.from == s) return true;
    return false;
}
static_assert(reachable(PhotonConnectionState::Connecting) && reachable(PhotonConnectionState::Connected) &&
              reachable(PhotonConnectionState::Disconnecting) && reachable(PhotonConnectionState::Zombie) &&
              reachable(PhotonConnectionState::ConnectingHandleVerifyConnect));
// Documents the gap: no documented transition reaches AcknowledgingDisconnect (TODO above).
static_assert(!reachable(PhotonConnectionState::AcknowledgingDisconnect));
static_assert(can_leave(PhotonConnectionState::Disconnected) && can_leave(PhotonConnectionState::Connecting) &&
              can_leave(PhotonConnectionState::ConnectingHandleVerifyConnect) &&
              can_leave(PhotonConnectionState::Connected) && can_leave(PhotonConnectionState::Disconnecting) &&
              can_leave(PhotonConnectionState::Zombie));

// =======================================================================================
// Machine 2: datagram-encryption latch on a UDP connection (mode 13, GCM)
// =======================================================================================

// The client's "datagram encrypted connection" flag. Set only on the receive path
// (EnetPeer.ReceiveIncomingCommands). No numeric values in the notes; ours.
// docs/protocol/client-behavior.md §5.3; docs/protocol/photon-transport.md §9
enum class DatagramCipherState : std::uint8_t {
    Plain,      // initial: Connect, VerifyConnect, acks and the fragmented Init are plain (flag 0x00)
    Encrypted,  // every outgoing datagram is photon_transport::PhotonGcmEnvelope; plain incoming dropped
};

enum class DatagramCipherEvent : std::uint8_t {
    EncryptedDatagramReceived, // first datagram with header flags == 0x01 that decrypts
    PlainDatagramReceived,     // header flags 0x00 or 0xCC
    BadTagReceived,            // GCM tag check failed
    Disconnect,                // Disconnect() clears the flag
};

struct DatagramCipherTransition { DatagramCipherState from; DatagramCipherEvent on; DatagramCipherState to; };

inline constexpr std::array<DatagramCipherTransition, 5> kDatagramCipherTransitions{{
    // client-behavior.md §5.3: capture shows the first client-encrypted datagram 9.76 ms after the
    // first server-encrypted one (Romantic S3-FIRST-CAPTURE §2.4(a))
    {DatagramCipherState::Plain,     DatagramCipherEvent::EncryptedDatagramReceived, DatagramCipherState::Encrypted},
    // client-behavior.md §5.3 (plain datagrams accepted before the latch)
    {DatagramCipherState::Plain,     DatagramCipherEvent::PlainDatagramReceived,     DatagramCipherState::Plain},
    // photon-transport.md §9: after the latch, plain datagrams are a protocol error and dropped
    {DatagramCipherState::Encrypted, DatagramCipherEvent::PlainDatagramReceived,     DatagramCipherState::Encrypted},
    // client-behavior.md §5.3: Photon 5.1.17 "skip over corrupted incoming datagrams", no disconnect
    {DatagramCipherState::Encrypted, DatagramCipherEvent::BadTagReceived,            DatagramCipherState::Encrypted},
    // client-behavior.md §5.3 (Romantic S3-STATIC-PRESTEPS §1.3): Disconnect clears the bit
    {DatagramCipherState::Encrypted, DatagramCipherEvent::Disconnect,                DatagramCipherState::Plain},
}};
static_assert([] {
    bool enc_reached = false, plain_left = false, enc_left = false;
    for (const auto& t : kDatagramCipherTransitions) {
        if (t.from == DatagramCipherState::Plain && t.to == DatagramCipherState::Encrypted) enc_reached = plain_left = true;
        if (t.from == DatagramCipherState::Encrypted && t.to == DatagramCipherState::Plain) enc_left = true;
    }
    return enc_reached && plain_left && enc_left;
}());

// =======================================================================================
// Servers and endpoints
// =======================================================================================

// The three Photon servers a join passes through.
// docs/protocol/photon-deep-transport.md §1; docs/protocol/client-behavior.md §2.1
enum class PhotonServerRole : std::uint8_t {
    NameServer, // ns.photonengine.io (regional ns-<region>.photonengine.io). HIST-2021 bots: ns.exitgames.com
    Master,     // region load balancer, e.g. GCSC1144.exitgames.com, gctok1018.exitgames.com (from op 231 key 230)
    GameServer, // from the op 226 #1 response key 230
};

// Photon Cloud port numbers. Realtime 5 defaults and the alternative-UDP rewrite
// (5058 -> 27000, 5055 -> 27001, 5056 -> 27002) from photon-serialization.md §6.1 and
// photon-transport.md §10.2.
enum class PhotonCloudPort : std::uint16_t {
    NameServerUdp    = 5058,  // "old" preset; rewritten to 27000
    MasterUdp        = 5055,  // "old" preset; rewritten to 27001. [uncertain] Realtime's XML comments swap Master / Game
    GameUdp          = 5056,  // "old" preset; rewritten to 27002. [uncertain] same swap
    NameServerUdpAlt = 27000,
    MasterUdpAlt     = 27001,
    GameUdpAlt       = 27002, // VRChat GameServer traffic seen here (vrchat-eac.md, client-behavior.md §2.2)
    NameServerTcp    = 4533,
    MasterTcp        = 4530,
    GameTcp          = 4531,
    NameServerWs     = 9093,  // Realtime 4; Realtime 5 NS WS = 80
    MasterWs         = 9090,
    GameWs           = 9091,
    NameServerWss    = 19093, // Realtime 4; Realtime 5 NS WSS = 443
    MasterWss        = 19090,
    GameWss          = 19091,
    Https            = 443,   // Realtime 5 NameServer WSS port; VRChat NameServer / Master per runtime capture
};

// One server leg: which transport the client uses to reach it.
struct ServerEndpoint {
    PhotonServerRole                     role;
    photon_msg::PhotonConnectionProtocol protocol;
    std::uint16_t                        port;
};

// [uncertain] The notes disagree on how VRChat reaches the NameServer and Master:
// (1) runtime-capture-2026-12-04.md (heap + log of the retail client, "?libversion=5.1.17.0&app=bf0942f7"
//     in a wss:// URL, websocket-sharp/1.0), photon-deep-transport.md §1 and
//     photon-wire-reference-2026-12-06.md: NameServer and Master over WebSocketSecure :443.
// (2) client-behavior.md §2.1-§2.3 (Romantic S3-FIRST-CAPTURE, a UDP packet capture): NameServer UDP
//     27000, Master UDP 27001 (e.g. gctok1018.exitgames.com:27001) with the token-carrying HTTP-style Init.
// The op 231 capture (op231-op226-flow-2026-12-07.md) returns the Master as "GCSC1144.exitgames.com:5055",
// a UDP-preset port, which fits (2) after the 5055 -> 27001 rewrite. Both may be true for different
// builds or AuthMode settings (AuthOnceWss: NameServer over WSS, then ExpectedProtocol, which VRChat sends
// as 0 = Udp; photon-serialization.md §6.2). TODO settle with one capture of all three legs.
inline constexpr std::array<ServerEndpoint, 3> kEndpointsRuntimeCapture{{
    {PhotonServerRole::NameServer, photon_msg::PhotonConnectionProtocol::WebSocketSecure, 443},
    {PhotonServerRole::Master,     photon_msg::PhotonConnectionProtocol::WebSocketSecure, 443},
    {PhotonServerRole::GameServer, photon_msg::PhotonConnectionProtocol::Udp,             27002}, // also :27001 seen
}};
inline constexpr std::array<ServerEndpoint, 3> kEndpointsClientBehavior{{
    {PhotonServerRole::NameServer, photon_msg::PhotonConnectionProtocol::Udp, 27000},
    {PhotonServerRole::Master,     photon_msg::PhotonConnectionProtocol::Udp, 27001},
    {PhotonServerRole::GameServer, photon_msg::PhotonConnectionProtocol::Udp, 27002},
}};

// Identity constants VRChat sends on the NameServer leg (op 231; photon_msg::OpAuthenticateParams).
// docs/protocol/captures/op231-op226-flow-2026-12-07.md; docs/protocol/vrchat-photon.md §1;
// docs/protocol/runtime-capture-2026-12-04.md; docs/protocol/vrchat-mitm-2026-12-06.md
inline constexpr std::string_view kPhotonAppId = "bf0942f7-9935-4192-b359-f092fa85bef1"; // never rotated since 2020
inline constexpr std::string_view kPhotonClientLibVersion = "5.1.17.0";                  // NameServer URL ?libversion=
// Op 231 key 220 AppVersion, "Release_<build>_<photonVersion>". "Release_1936_2.5" [seen:2]: op 231
// capture 2026-12-07 and a heap scan 2026-12-05 (vrchat-eac.md); REST X-GameServer-Version is
// "Release_1936" on the same build (vrchat-mitm-2026-12-06.md). Older values: "Release_1626_2.5"
// (Harmonyasha Operations.md, vrchat-photon.md §2.2), HIST-2021 "Release_2018_server_944_2.5".
// NOT the op 226 gate: a reimplemented client sending the identical string still got 32752 (vrchat-eac.md).
inline constexpr std::string_view kPhotonAppVersionBuild1936 = "Release_1936_2.5";

// =======================================================================================
// Machine 3: the whole join, launch -> in room (desktop client)
// =======================================================================================

// Our names; the client's own state machine (VRCFlowNetworkManager, also on iOS) has no recovered
// numeric values. One state per wait point in docs/protocol/vrchat-join-sequence.md phases 0-5.
enum class JoinState : std::uint8_t {
    LoggedOut,               // initial: client launched
    LoggedIn,                // Phase 0 done: REST auth cookie (authcookie_...) held; desktop: EOS AntiCheat
                             // session begun (vrc_eac::EacSessionState::SessionActive) before any Photon traffic.
                             // iOS: no EOS / EAC; integrity token from Apple attestation instead ([uncertain]
                             // App Attest / DeviceCheck, not in managed code)
    NameServerAuthenticating,// Phase 2: op 231 sent to the NameServer, waiting for its response. The custom-auth
                             // webhook runs here and stamps the server-side AuthCookie (EAC / integrity bit)
    MasterConnecting,        // Phase 3: connecting to the Master with the op 231 token (key 221), waiting for the
                             // server's Authenticate response (no client auth op: token in the Init)
    OnMaster,                // Phase 3: "OnConnectedToMaster"
    Matchmaking,             // Phase 3: op 226 JoinGame #1 {255, 215=1} sent, waiting for key 230
    GameServerConnecting,    // Phase 4: connecting to the GameServer (UDP), token in the Init
    GameServerAuthenticated, // Phase 4: op 231 response received on the GameServer (keys 223, 221) [seen:4]
    Joining,                 // Phase 4: op 226 JoinGame #2 sent; the "Network" plugin's BeforeJoin decides
    InRoom,                  // Phase 5: op 226 #2 returned 0
    Leaving,                 // op 254 Leave sent (no parameters)
};

enum class JoinEvent : std::uint8_t {
    RestLoginOk,          // Phase 0: GET /auth/user (Basic, or POST /auth/steam on desktop; iOS also Sign in with
                          // Apple) + 2FA if asked; then GET /auth/user/eos/token -> EOS login -> BeginSession (desktop)
    Op231Sent,            // op 231 AuthenticateOnce, full form (photon_msg::OpAuthenticateParams), payload-encrypted
                          // after ExchangeKeys when over UDP (client-behavior.md §2.2)
    Op231Ok,              // NameServer op 231 response, return code 0, keys 230 Address, 221 Token, 192 EncryptionData,
                          // 225, 196, 245 (photon_msg::AuthResponseParams); client disconnects and reconnects
    Op231AuthFailed,      // return code 32767 InvalidAuthentication or 32755 CustomAuthenticationFailed: disconnect,
                          // no retry, surface to the user
    MasterAuthResponse,   // Master answers the token Init with an Authenticate response (return code 0)
    RegionMismatch,       // instance ~region(<r>) differs from the connected Master's region: drop the
                          // connection, EAC EndSession -> BeginSession, new NameServer op 231 for that region
    Op226FirstSent,       // op 226 #1 on the Master: exactly {255 location, 215 = 1}
    Op226FirstOk,         // op 226 #1 response, return code 0, key 230 = GameServer address
    GameServerAuthResponse, // GameServer answers the token Init with an op 231 response (return code 0)
    TicketExpired,        // return code 32753 AuthenticationTicketExpired on a token-auth leg
    Op226SecondSent,      // op 226 #2 (vrc_events::VrcJoinGameRequest); travel-token JWE in key 248[2]
    Op226SecondOk,        // op 226 #2 response, return code 0 (photon_msg::JoinResponseParams): actor number,
                          // plugin "Network" version "1"
    Op226PluginRejected,  // op 226 #2 return code 32752 PluginReportedError, empty debug message (the plugin's
                          // Fail("")): the server-side AuthCookie EAC / integrity bit is not set
    Op226JoinFailed,      // op 226 #2 other failure: 32746-32750 join races, 32751 PluginMismatch, 32765 GameFull, ...
    AuthEventReceived,    // Photon event 223 AuthEvent: key 221 replaces the stored token (any server)
    Op254Sent,            // op 254 Leave, zero parameters (world change or quit)
    LeftGameServer,       // GameServer connection closed after Leave; reconnect to the Master
};

struct JoinTransition { JoinState from; JoinEvent on; JoinState to; };

// Observed transitions. Pairs not listed: unknown. Return codes not listed in kJoinFailures have no
// documented handling (TODO).
inline constexpr std::array<JoinTransition, 20> kJoinTransitions{{
    // vrchat-join-sequence.md Phase 0 [capture 2026-12-06]
    {JoinState::LoggedOut,                JoinEvent::RestLoginOk,            JoinState::LoggedIn},
    // vrchat-join-sequence.md Phase 2; op231-op226-flow-2026-12-07.md (op 231 request, 7 params)
    {JoinState::LoggedIn,                 JoinEvent::Op231Sent,              JoinState::NameServerAuthenticating},
    // op231-op226-flow-2026-12-07.md (op 231 response, 6 params); client-behavior.md §2.2 (DisconnectToReconnect)
    {JoinState::NameServerAuthenticating, JoinEvent::Op231Ok,                JoinState::MasterConnecting},
    // client-behavior.md §2.2, §6 (LoadBalancingClient OnOperationResponse: disconnect, no retry).
    // [uncertain] target: the REST session is still valid, so LoggedIn
    {JoinState::NameServerAuthenticating, JoinEvent::Op231AuthFailed,        JoinState::LoggedIn},
    // client-behavior.md §2.3 (TokenForInit, no auth op on Master); runtime-capture log "OnConnectedToMaster"
    {JoinState::MasterConnecting,         JoinEvent::MasterAuthResponse,     JoinState::OnMaster},
    // client-behavior.md §6 (32753 -> new NameServer AuthOnce); vrchat-join-sequence.md failure table
    {JoinState::MasterConnecting,         JoinEvent::TicketExpired,          JoinState::LoggedIn},
    // runtime-capture-2026-12-04.md "join state machine order" (log: "Switching to network region",
    // EAC EndSession -> BeginSession, then OnCustomAuthenticationResponse)
    {JoinState::OnMaster,                 JoinEvent::RegionMismatch,         JoinState::NameServerAuthenticating},
    // op231-op226-flow-2026-12-07.md (op 226 #1, 2 params); client-behavior.md §2.3
    {JoinState::OnMaster,                 JoinEvent::Op226FirstSent,         JoinState::Matchmaking},
    // client-behavior.md §2.3: response carries 230 (Master session 0.88 s, 12/13 frames). [uncertain]
    // vrchat-photon.md §2.1 / vrchat-join-sequence.md SPEC-GAP: the response shape was not captured decoded
    {JoinState::Matchmaking,              JoinEvent::Op226FirstOk,           JoinState::GameServerConnecting},
    // photon-wire-reference-2026-12-06.md inventory (op 231 response IN on the GameServer channel, 4x);
    // photon-deep-events.md §3 (retail_op231_resp_0.hex: keys 223 Int 0, 221)
    {JoinState::GameServerConnecting,     JoinEvent::GameServerAuthResponse, JoinState::GameServerAuthenticated},
    // client-behavior.md §6 (32753 -> new NameServer AuthOnce)
    {JoinState::GameServerConnecting,     JoinEvent::TicketExpired,          JoinState::LoggedIn},
    // op231-op226-flow-2026-12-07.md (op 226 #2, 8 params); client-behavior.md §2.5
    {JoinState::GameServerAuthenticated,  JoinEvent::Op226SecondSent,        JoinState::Joining},
    // photon-deep-events.md §4.2 (op226_IN_3_t32199.hex); op231-op226-flow-2026-12-07.md ("fully joined")
    {JoinState::Joining,                  JoinEvent::Op226SecondOk,          JoinState::InRoom},
    // vrchat-eac.md "op226 gate"; vrchat-join-sequence.md Phase 4. What the client does next:
    // client-behavior.md §6 2021 log "Resetting game flow ... [SkipLogin, TryAlternateInstance]".
    // [uncertain] target (2021 behaviour; current behaviour not captured)
    {JoinState::Joining,                  JoinEvent::Op226PluginRejected,    JoinState::LoggedIn},
    // client-behavior.md §6, §7 F30 (2021 log). [uncertain] target, as above
    {JoinState::Joining,                  JoinEvent::Op226JoinFailed,        JoinState::LoggedIn},
    // vrchat-join-sequence.md Phase 5 item 4; client-behavior.md §4 (223 -> replace token)
    {JoinState::InRoom,                   JoinEvent::AuthEventReceived,      JoinState::InRoom},
    {JoinState::OnMaster,                 JoinEvent::AuthEventReceived,      JoinState::OnMaster},
    // client-behavior.md §2.7 (Harmonyasha Operations.md: op 254 with no params)
    {JoinState::InRoom,                   JoinEvent::Op254Sent,              JoinState::Leaving},
    // client-behavior.md §2.7: world switch is Game -> Master -> Game, no NameServer hop, no op 231;
    // capture: old Game session's last frame 20:26:48.518, Master connect 23 ms later
    {JoinState::Leaving,                  JoinEvent::LeftGameServer,         JoinState::MasterConnecting},
    // vrchat-photon.md §2.1: op 231 once per session, "not repeated on world change"; one VoxTrace
    // capture had two op 231 in one session (client-behavior.md §2.2). [uncertain] that a second
    // op 231 always means a region change
    {JoinState::OnMaster,                 JoinEvent::Op231Sent,              JoinState::NameServerAuthenticating},
}};
// TODO pairs seen but not understood:
//  - InRoom + event 2 ExecutiveMessage ("expect a disconnect", client-behavior.md §4): where the client
//    goes after the server drops it is not recorded.
//  - InRoom + GameServer timeout (PhotonConnectionState::Zombie): no automatic reconnect inside
//    LoadBalancingClient, "the app decides" (client-behavior.md §6); VRChat's choice not recorded.
//  - Matchmaking + op 226 #1 failure: no capture.
//  - Rejoin (op 226 with JoinMode 3, ReconnectAndRejoin): VRChat rooms use PlayerTtl 0, rejoin not seen.

constexpr bool reachable(JoinState s) {
    std::array<JoinState, 11> seen{JoinState::LoggedOut};  // initial state; size = number of states
    std::size_t n = 1;
    for (std::size_t i = 0; i < n; ++i) {
        if (seen[i] == s) return true;
        for (const auto& t : kJoinTransitions) {
            bool known = t.from != seen[i];
            for (std::size_t j = 0; j < n && !known; ++j) known = seen[j] == t.to;
            if (!known) seen[n++] = t.to;
        }
    }
    return false;
}
constexpr bool can_leave(JoinState s) {
    for (const auto& t : kJoinTransitions) if (t.from == s) return true;
    return false;
}
static_assert(reachable(JoinState::LoggedIn) && reachable(JoinState::NameServerAuthenticating) &&
              reachable(JoinState::MasterConnecting) && reachable(JoinState::OnMaster) &&
              reachable(JoinState::Matchmaking) && reachable(JoinState::GameServerConnecting) &&
              reachable(JoinState::GameServerAuthenticated) && reachable(JoinState::Joining) &&
              reachable(JoinState::InRoom) && reachable(JoinState::Leaving));
static_assert(can_leave(JoinState::LoggedOut) && can_leave(JoinState::LoggedIn) &&
              can_leave(JoinState::NameServerAuthenticating) && can_leave(JoinState::MasterConnecting) &&
              can_leave(JoinState::OnMaster) && can_leave(JoinState::Matchmaking) &&
              can_leave(JoinState::GameServerConnecting) && can_leave(JoinState::GameServerAuthenticated) &&
              can_leave(JoinState::Joining) && can_leave(JoinState::InRoom) && can_leave(JoinState::Leaving));

// When the instance travel token (JWE for op 226 #2 key 248[2]) is fetched: the notes disagree.
// [uncertain] vrchat-join-sequence.md Phase 1: before the NameServer (POST /travel/{loc}/request, then
// GET /travel/{loc}/token). client-behavior.md §2.4 (Harmonyasha Operations.md): between op 226 #1 and #2,
// "a couple of hundred milliseconds apart". runtime-capture-2026-12-04.md log: "Requesting join token" right
// after OnConnectedToMaster, before the region switch. All agree it precedes JoinEvent::Op226SecondSent and is
// fresh per join (never reused). It is a REST call, so it is not a JoinEvent here.

// Return codes per step and what they mean, as a lookup.
// docs/protocol/vrchat-join-sequence.md "Failure-branch quick reference"; docs/protocol/client-behavior.md §2.2, §6
struct JoinFailure {
    JoinState                 state;  // where it is returned
    photon_msg::PhotonErrorCode code; // OperationResponse return_code
    JoinEvent                 event;  // event it raises in kJoinTransitions
};
inline constexpr std::array<JoinFailure, 13> kJoinFailures{{
    {JoinState::NameServerAuthenticating, photon_msg::PhotonErrorCode::CustomAuthenticationFailed,     JoinEvent::Op231AuthFailed},  // bad / expired authcookie, webhook reject
    {JoinState::NameServerAuthenticating, photon_msg::PhotonErrorCode::InvalidAuthentication,          JoinEvent::Op231AuthFailed},  // 32767
    {JoinState::NameServerAuthenticating, photon_msg::PhotonErrorCode::InvalidRegion,                  JoinEvent::Op231AuthFailed},  // mapped to a DisconnectCause; [uncertain] grouped with auth failures
    {JoinState::NameServerAuthenticating, photon_msg::PhotonErrorCode::MaxCcuReached,                  JoinEvent::Op231AuthFailed},  // as InvalidRegion
    {JoinState::MasterConnecting,         photon_msg::PhotonErrorCode::AuthenticationTicketExpired,    JoinEvent::TicketExpired},    // 32753: re-run NameServer op 231
    {JoinState::GameServerConnecting,     photon_msg::PhotonErrorCode::AuthenticationTicketExpired,    JoinEvent::TicketExpired},
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::PluginReportedError,            JoinEvent::Op226PluginRejected}, // 32752: THE live-join blocker
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::PluginMismatch,                 JoinEvent::Op226JoinFailed},  // 32751
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::JoinFailedPeerAlreadyJoined,    JoinEvent::Op226JoinFailed},  // 32750
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::JoinFailedFoundInactiveJoiner,  JoinEvent::Op226JoinFailed},  // 32749
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::JoinFailedWithRejoinerNotFound, JoinEvent::Op226JoinFailed},  // 32748
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::JoinFailedFoundExcludedUserId,  JoinEvent::Op226JoinFailed},  // 32747
    {JoinState::Joining,                  photon_msg::PhotonErrorCode::JoinFailedFoundActiveJoiner,    JoinEvent::Op226JoinFailed},  // 32746
}};

// What is proven about the 32752 gate (vrchat-eac.md 2026-12-05; vrchat-join-sequence.md Phase 4):
//  - NOT anything the client sends: op 231 params, op 226 params, hwid, AppVersion, the travel token
//    (a real 1425-byte JWE, version 2) and REST headers byte-matched to a passing retail client on the
//    same account and machine still got 32752.
//  - Per connection, not per account: retail in-world on the same account does not help another connection.
//  - Decided before any event 66 (first event 66 ~3.9 s after the op 226 #2 response).
//  - A bare retail VRChat.exe launched without start_protected_game.exe and without the EAC kernel driver
//    passed (2026-12-05 later): a genuine EOS AntiCheat session under the account's EOS ProductUserId,
//    established before op 231, makes the webhook stamp the AuthCookie valid.
//  - No client-visible AuthCookie key in any op 231 response.
//  - iOS: same plugin gate and return code; the bit comes from Apple attestation, not EAC ([uncertain]
//    where iOS submits its integrity token, REST or Photon: not captured).

// =======================================================================================
// First traffic after op 226 #2 succeeds (Phase 5), in the order the notes give
// =======================================================================================

enum class PostJoinDirection : std::uint8_t { ServerToClient, ClientToServer };

struct PostJoinStep {
    PostJoinDirection        dir;
    vrc_events::VrcEventCode code;   // VRChat event code (raised with op 253 C->S, EventData code S->C)
};

// [uncertain] order: reconstructed from several sources (client-behavior.md §2.6, vrchat-photon.md §6.11,
// vrchat-join-sequence.md Phase 5); only "34 right after join" and "66 ~3.9 s after join" are timed.
// Before these: the op 226 response, then Photon event 255 Join for self (photon_msg).
inline constexpr std::array<PostJoinStep, 9> kPostJoinSequence{{
    {PostJoinDirection::ClientToServer, vrc_events::VrcEventCode::RateLimitTable}, // {244: 34}, no 245, exactly once
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::RateLimitTable}, // the table (VrcRateLimitTable)
    {PostJoinDirection::ClientToServer, vrc_events::VrcEventCode::Instantiate},    // 202 {0:"VRCPlayer", 4:view ids, 6:time, 7:id}
    {PostJoinDirection::ClientToServer, vrc_events::VrcEventCode::SyncRequest},    // 3 with 252 = [one actor already in the room]
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::Moderation},     // 33/20 request player mods; joiner replies 33/20
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::SnapshotIn},     // 24 chunks, sender 0, once
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::JoinWorld},      // 20, sender 0 (maybe 51 OnLoaded)
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::AntiCheat},      // 66 loop starts ~3.9 s after join (desktop only)
    {PostJoinDirection::ServerToClient, vrc_events::VrcEventCode::PhysBonesPermissions}, // then steady state: 60, 8, 12, 13, 1, 42
}};
// PhotonEncryptorPlugin.dll (egencrypt2 / egdecrypt2) loads only on the GameServer connection, i.e. after
// op 226 passes: a reliable "in room" signal (vrchat-join-sequence.md Phase 5; photon-deep-transport.md §6.3).
//
// HIST-2021 join (bots): ConnectToRegionMaster(region), SetCustomProperties on the Master, then OpJoinRoom
// with CreateIfNotExists, IsOpen, IsVisible = true, EmptyRoomTtl 0, DeleteNullProperties, PublishUserId
// false; room "wrld_<uuid>:785" without tags and MaxPlayers = capacity * 2 (vrchat-photon.md §2.1, §3).
// Order inferred from coroutine names in a 2026 RE write-up (vrchat-photon.md §6.11), [uncertain] era:
// connect -> Authenticate/AuthenticateOnce -> AuthEvent 223 -> JoinLobby/JoinRoom/CreateRoom -> 202 -> 3 -> 4/5.

} // namespace vrc_join

// Example: client log lines of one real join, in order (runtime-capture-2026-12-04.md; client-behavior.md
// §2.5), mapped to JoinState:
//   "Destination set: <location>"                      LoggedIn (REST GET /instances/<location> follows)
//   "Beginning room transition" -> "OnLeftRoom"         Leaving -> MasterConnecting
//   "OnConnectedToMaster" (current region, e.g. usw)    OnMaster
//   "Requesting join token"                             OnMaster (REST /travel)
//   "Switching to network region <r>"                   RegionMismatch -> NameServerAuthenticating
//   "OnCustomAuthenticationResponse"                    Op231Ok -> MasterConnecting
//   "OnConnectedToMaster" (target) -> "Entering Room"   OnMaster
//   "Joining or Creating Room: <world name>"            Op226FirstSent / Op226SecondSent
//   "Successfully joined room"                          InRoom
//   "Spent <s> entering world." / "OnPlayerJoined <name> (<usr>)"
