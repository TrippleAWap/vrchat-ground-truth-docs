// Format:  VRChat login / token-attestation flow, every platform, from launch to the point where the
//          Photon join begins. Three transports take part before a world is entered: HTTPS to
//          api.vrchat.cloud (account login, 2FA, config, instance + travel token, per-platform
//          attestation-token endpoints), the pipeline WebSocket wss://pipeline.vrchat.cloud (realtime
//          events, opened with the same auth cookie), and the Photon NameServer op 231 custom-auth that
//          hands the account's integrity state to VRChat's webhook. The through-line is how each platform
//          ATTESTS: it proves account ownership, device/app integrity and (on store builds) entitlement,
//          all of which fold into one server-side AuthCookie integrity bit that gates Photon op 226.
// Covers:  the pre-join auth state machine and, per platform, which credential logs in and which provider
//          mints the integrity token. Desktop (standalone Windows, Steam) build 1936; iOS 2026.4.1
//          (com.vrchat.mobile_v2026.4.10100); Quest 2026.4.2p3-1956 (com.vrchat.oculus.quest); Android /
//          Google Play 2026.4.1p3-1939 (com.vrchat.mobile.playstore). Out of scope: the Photon connection
//          and in-room join states (vrchat-join.hpp, which this continues into at NameServerAuthenticating),
//          the Photon wire format (photon-transport.hpp, photon-messages.hpp), the pipeline message bodies
//          (vrchat-pipeline.hpp), the REST request/response schemas (vrchat-api.hpp), and EAC transport
//          internals (vrchat-eac.hpp). The account-credential half (username/password, Steam ticket) is
//          well attested; the device-integrity half is native per platform and is marked where inferred.
// Order:   no wire bytes of its own. State/event/provider enums are std::uint8_t with no wire meaning
//          (identifiers, like vrchat-join.hpp). Payload structs hold decoded values in the order sent;
//          each member comment gives the HTTP header name, query key or native call it maps to.
// Sources: docs/protocol/vrchat-join-sequence.md (Phase 0-2, iOS flow), docs/protocol/client-behavior.md
//          §1 (startup call sequence, headers), §2.4 (travel-token JWE), docs/protocol/vrchat-api.md §1-§3,
//          docs/protocol/vrchat-eac.md (EOS/EAC, the webhook, the 32752 gate),
//          docs/protocol/token-capability-probe-2026-12-18.md (auth-class by User-Agent),
//          docs/formats/vrchat-pipeline.hpp (pipeline connect URL);
//          Quest symbols: com.vrchat.oculus.quest 2026.4.2p3-1956 lib/arm64-v8a/libil2cpp.so
//          (sha256 936db781...), native exports ovr_* (Oculus Platform SDK);
//          Android symbols: com.vrchat.mobile.playstore 2026.4.1p3-1939 libil2cpp.so (sha256 5974a0bd...)
//          and base.apk classes.dex (com.vrchat.app.core.common.PlayIntegrityService, Google Play
//          Integrity StandardIntegrityManager);
//          iOS UnityFramework 2026.4.1 (sha256 4005f395..., Mach-O arm64; Il2CppInspector metadata.json for
//          names/addresses + ADA --no-anal decompile): the NativeAppAPI native-shell bridge, the integrity
//          bridge signatures + semantics (RVAs below), the op 231 auth-query builder VRCFlowNetworkManager
//          @ 0x028670B8, and the "ios" / auth-provider string constants;
//          iOS native shell VRChat.app/VRChat (25 MB Mach-O arm64): the Apple App Attest / Firebase App Check
//          symbols (FIRAppCheck, GACAppAttestProvider, GACAppCheckToken, DeviceCheck) and the REST path table.
// History: 2026-12-23 CORRECTED the desktop EAC join tier to PER-CONNECTION (was described as
//          server-side account/PUID state): the op 231 webhook binds the integrity bit to the genuine
//          client's own in-process EOS/EAC session, so an external donor relayed to a separate process
//          fails op 226 (openvrc EAC_NEXT_STEPS.md pt8). 2026-12-23 added kAttestationTraffic: the complete ordered message spine of attestation
//          (every REST/EOS/Oculus/native-bridge/pipeline/Photon/in-room step that feeds the op 226 gate),
//          tagged per platform with role and provenance; desktop is end-to-end captured, the one remaining
//          gap is the mobile op 231 carrier (param 216 vs 217). 2026-12-23 all four platforms confirmed to parity: Quest = Oculus device integrity from managed
//          Oculus.Platform (libovrplatformloader.so, no Java shell); Android = Google Play Integrity Standard
//          API in a Kotlin native shell (PlayIntegrityService.kt) bridged via UnitySendMessage; iOS = Apple
//          App Attest via Firebase App Check in the Swift shell; desktop = EAC/EOS. The native-shell bridge
//          (getAuthCookie/getAuthProvider/getIntegrityToken/getTwoFactorAuthCookie/ReceiveIntegrityToken)
//          exists on iOS+Android only. 2026-12-23 earlier: integrity-token transport narrowed to the op 231 webhook: ruled out the op 231 query
//          (param 216, VRCFlowNetworkManager @ 0x028670B8 = token/user/hwid/platform/unityVersion) and the
//          travel-token REST body, leaving op 231 AuthPostData (param 217) as best-supported; iOS attestation
//          CONFIRMED as Apple App Attest via Firebase App Check from the native-shell binary. 2026-12-23
//          earlier: ReceiveIntegrityToken semantics resolved (native passes "error" on failure, else the
//          token; completes UniTask<(bool,string)>) and attested-handshake orchestrator identified as
//          VRC.SDKInternal.VRChatTestProtocolClient, from a deeper iOS decompile; CORRECTED
//          "platform-integrity" -- it is a content-moderation report category, NOT the integrity-token
//          transport (an earlier same-day draft mislabeled it). 2026-12-23 earlier: created; Quest (Oculus)
//          and Android (Play Integrity) legs added from the 1956 and 1939 builds; desktop/iOS legs
//          consolidated from the notes; then NativeAppAPI native-shell bridge, the
//          RequestIntegrityToken/ReceiveIntegrityToken signatures, the confirmed "ios" platform literal and
//          the auth-provider set added from the iOS UnityFramework decompile.
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vrc_auth {

// =======================================================================================
// Platform, store and credential identity
// =======================================================================================

// The content/API platform the build reports (REST X-Platform header, and the op 231 param-216
// `platform=` field). This is the compatibility axis: a world/avatar carries SupportedPlatforms with
// these same buckets (vrc_api ApiUserPlatforms SupportsStandaloneWindows/SupportsAndroid/SupportsiOS).
// vrchat-join-sequence.md Phase 0 and "iOS join flow".
enum class Platform : std::uint8_t {
    StandaloneWindows,  // "standalonewindows" [confirmed string const in the decompile]
    Android,            // "android" [confirmed string const]; BOTH the Google Play phone build AND the
                        // Quest build report this one bucket. Quest vs phone is told apart by store +
                        // attestation provider, not by this value. [uncertain] that Quest sends "android"
                        // and not a Quest-only literal: not caught on the wire, inferred from Quest being
                        // an Android build grouped under the android content platform.
    IOS,                // "ios" [confirmed string const in the iOS UnityFramework metadata, alongside
                        // "standalonewindows" and "android"].
};

// Which app store the build came from (REST X-Store header). Decides the store SDK used for purchases and
// the native attestation provider. [uncertain] exact header strings: the X-Store header is known to exist
// (client-behavior.md §1.1) but its per-store literals are not captured. TODO exact values.
enum class Store : std::uint8_t {
    Steam,          // desktop via Steam; Steamworks session ticket available
    MetaHorizon,    // Quest, Meta Horizon Store; Oculus Platform SDK present (ovr_*)
    GooglePlay,     // Android phone; Google Play Billing + Play Integrity present
    AppleAppStore,  // iOS; StoreKit (UnityEngine.Purchasing.Apple)
    VrchatStandalone,  // [uncertain] the non-Steam desktop (web) build, if distinct
};

// How the account is proven at REST login (Phase 0). Independent of the device-integrity provider below:
// a Quest user still logs in with a VRChat account; Oculus/Google/Apple attest the device, they do not by
// themselves authenticate the account (native-account link is a separate, optional REST step).
enum class LoginCredential : std::uint8_t {
    UsernamePassword,    // GET/POST /auth/user, HTTP Basic <user:pass>. All platforms. [confirmed]
    SteamSessionTicket,  // POST /auth/steam with the hex Steamworks auth ticket. Desktop only. [confirmed]
    SavedAuthCookie,     // reuse a stored authcookie_<uuid> from a previous login (no credential prompt)
    SignInWithApple,     // iOS [uncertain]: named as a path in join-sequence.md, not confirmed from a capture
    NativeAccountLink,   // [uncertain] log in via a linked platform account through POST /auth/{provider}
                         // (vrc_api client endpoints LinkNativeAccount / GetNativeLinkedUser); primarily a
                         // LINK/attest step, not confirmed as a standalone primary login
};

// Second factor, only if /auth/user returns {"requiresTwoFactorAuth":[...]}; the client then
// POST /auth/twofactorauth/{method}/verify. Names are the {method} path segment. [confirmed: capture]
enum class SecondFactor : std::uint8_t {
    Totp,      // "totp"     authenticator app
    Otp,       // "otp"      one-time recovery code
    EmailOtp,  // "emailotp" code mailed to the account address
};

// The platform account provider, as the native shell reports it (NativeAppAPI.GetAuthProviderFromNativeApp)
// and as used for the native-link endpoints POST /auth/{provider}/... . Values are the literals present in
// the iOS UnityFramework metadata [confirmed: string constants]; which one is active is set by the build.
// Both "oculus" and "meta" appear (legacy Oculus vs Meta branding of the Quest provider).
enum class AuthProvider : std::uint8_t {
    Standalone,  // "standalonewindows"
    Steam,       // "steam"
    Oculus,      // "oculus"
    Meta,        // "meta"
    Viveport,    // "viveport" (HTC)
    Google,      // "google"
    Apple,       // "apple"
    Android,     // "android"
    Ios,         // "ios"
};

// =======================================================================================
// Device / app integrity attestation — the per-platform half of the op 226 gate
// =======================================================================================

// Every platform mints a device/app-integrity token a different way, but all of them feed ONE managed
// bridge, NativeAppAPI.RequestIntegrityToken(requestHash) -> ReceiveIntegrityToken(token) (same managed
// signatures across builds; vrchat-join-sequence.md "iOS join flow"). VRChat's server-side custom-auth
// webhook (Photon op 231, Phase 2 in vrchat-join.hpp) reads the resulting integrity state and stamps the
// session AuthCookie bit; the "Network" plugin's BeforeJoin rejects op 226 with return code 32752 if the
// bit is not set (vrchat-join.hpp kJoinFailures, vrchat-eac.md). So this enum is the attestation half of
// that gate, one value per platform.
enum class AttestationProvider : std::uint8_t {
    Unknown,
    EasyAntiCheatEos,     // Desktop. GET /auth/user/eos/token -> VrcEosProvider JWT (~60 s) ->
                          // EOS_Connect_Login (Type 9, resolves the account's EOS ProductUserId) ->
                          // EOS_AntiCheatClient_BeginSession, run IN the process that makes the Photon join;
                          // later the in-world event-66 loop. Two tiers (vrc_eac::EacApiCall): the op 231 webhook
                          // stamps the cookie join-valid (gates op 226 / 32752), then the continuous ProtectMessage
                          // loop keeps the client's OWN process attested (ClientAuthStatusChanged). The join tier is
                          // PER-CONNECTION, not per-account: the webhook binds the bit to the genuine client's own
                          // in-process EOS/EAC session correlated to that same process's connection, so an external
                          // donor relayed to a SEPARATE process fails op 226 even on an account proven EAC-valid
                          // elsewhere. [confirmed: vrchat-eac.md; EacApiCall surface from GameAssembly.dll; openvrc
                          // EAC_NEXT_STEPS.md pt8 concurrent test]
    AppleAppAttest,       // iOS. Apple App Attest (DCAppAttestService) routed through Firebase App Check, run
                          // in the native shell: the app main binary links FIRAppCheck and the App Attest
                          // provider GACAppAttestProvider (generateKey / attestKey:clientDataHash: /
                          // generateAssertion:clientDataHash:) plus DeviceCheck, and mints a GACAppCheckToken.
                          // The value handed to managed (ReceiveIntegrityToken) is that Firebase App Check
                          // token. [confirmed: native-shell symbols, VRChat.app/VRChat Mach-O] No EOS, no event-66.
    OculusDeviceIntegrity,// Quest. ovr_DeviceApplicationIntegrity_GetAttestationToken (Oculus Platform SDK,
                          // libovrplatformloader.so), preceded by the entitlement + user-proof chain below.
                          // Unlike iOS/Android, Quest has NO Java/native attestation shell: the token is
                          // minted from MANAGED Oculus.Platform P/Invoke, not via the NativeAppAPI bridge.
                          // [confirmed: 1956 libil2cpp.so ovr_* exports + VRChat.apk bundles
                          // libovrplatformloader.so, no Play Integrity / Firebase] [uncertain] whether it also
                          // replaces the desktop event-66 loop.
    GooglePlayIntegrity,  // Android phone. Google Play Integrity STANDARD API, run in the native shell: Kotlin
                          // com.vrchat.app.core.common.PlayIntegrityService (PlayIntegrityService.kt) calls
                          // StandardIntegrityManager#prepareIntegrityToken (PrepareIntegrityTokenRequest with a
                          // cloudProjectNumber) to get a StandardIntegrityTokenProvider, warms it up, then
                          // request(StandardIntegrityTokenRequest{requestHash}) -> the integrity token (a JWS);
                          // both standard and express token paths are present (requestExpressIntegrityToken).
                          // The shell bridges it to Unity via ReceiveIntegrityToken. Server reads it as the
                          // Moderation_PlayIntegrityVerdict. NOT Firebase App Check (no App Check classes in the
                          // dex, unlike iOS). [confirmed: 1939 base.apk classes.dex]
};

// Where the minted integrity token reaches VRChat. On every platform the integrity signal is consumed
// SERVER-SIDE by the Photon op 231 custom-auth webhook, not sent as a client-visible named field: desktop
// establishes the EOS/EAC session before Photon; mobile carries the native-minted token in the op 231
// custom-auth channel. It is NOT in the op 231 query (param 216) and NOT a travel-token REST field (see
// IntegrityTokenBridge for the ruling-out), so the best-supported carrier is op 231 AuthPostData (param 217).
enum class IntegritySubmission : std::uint8_t {
    ServerSideWebhook,  // the op 231 custom-auth webhook reads it server-side; no client-visible named field.
                        // Desktop: via the EOS/EAC session. Mobile: the native-minted token in op 231 auth data.
    RestEndpoint,       // [uncertain] ruled out for mobile: not a field of the travel-token REST body
    PhotonParam,        // [uncertain] the op 231 QUERY (param 216) -- ruled out: no integrity key there
    Unknown,
};

// The cross-platform managed bridge (NativeAPI.NativeAppAPI), confirmed signatures AND semantics from the
// iOS UnityFramework (rev UnityFramework 2026.4.1 sha256 4005f395..., ADA --no-anal decompile):
//   void RequestIntegrityToken(string requestHash, UniTaskCompletionSource<(bool ok, string token)>) @ 0x02F40C44
//   void ReceiveIntegrityToken(string integrityToken)                                                @ 0x02F42834
// RequestIntegrityToken stores the completion source on the NativeAppAPI singleton and relays requestHash to
// the native host shell; it does NOT mint the token itself (the body is a pure native relay) [xref 0x02F40C44].
// The shell mints the platform token asynchronously (Apple App Attest / Oculus / Play Integrity) and calls
// back ReceiveIntegrityToken, which completes the stored UniTask: the native side passes the literal string
// "error" to signal failure -> TrySetResult((false, "error")); any other value -> TrySetResult((true, token))
// [confirmed: ReceiveIntegrityToken @ 0x02F42834 compares its arg to StringLiteral 0x11B7C2B0 "error" and
// TrySetResults accordingly]. requestHash binds the token to a server challenge (on Android it is the Play
// Integrity StandardIntegrityTokenRequest.requestHash; on Quest the string arg to
// ovr_DeviceApplicationIntegrity_GetAttestationToken). The orchestrator that drives this bridge and awaits
// the (bool, string) result is VRC.SDKInternal.VRChatTestProtocolClient (VRChat's name for the attested-join
// handshake client) [confirmed: class present, methods BeeByte-obfuscated; RequestIntegrityToken is invoked
// indirectly via MethodInfo, no direct BL].
//
// Transport (narrowed to the op 231 webhook): the token is consumed SERVER-SIDE by VRChat's Photon custom-
// auth webhook, not sent to VRChat under a client-visible named field. Ruled out from static analysis:
//   - NOT the op 231 custom-auth QUERY (param 216): that query is exactly token/user/hwid/platform/
//     unityVersion with no integrity key [confirmed: the query is built by VRCFlowNetworkManager @ 0x028670B8,
//     which references only those five key literals; see PhotonCustomAuthQuery];
//   - NOT a field of the travel-token REST body (token/shortName/version only) [confirmed: built @ 0x018B0AB4];
//   - NOT serialized under the name "integrityToken": that literal (StringLiteral 0x11B7F208) has exactly two
//     code refs -- a ZLogger structured-log line and a class-init preload -- and no [JsonProperty]-attribute
//     generator reference, so it is a human-readable LOG field, not a wire key.
// Best-supported carrier: the op 231 custom-authentication POST DATA (ClientAuthenticationData, param 217) as
// an opaque value, which matches the desktop model (the integrity bit is established server-side via the EOS
// session and read by the webhook to gate op 226 with 32752). [uncertain] param 217 vs a runtime-named field:
// not disambiguated from static literals. TODO: a live mobile op 231 capture would settle param 216 vs 217.
// NOT "platform-integrity": that string (StringLiteral 0x11B83E40) is one of VRChat's content-moderation
// REPORT CATEGORIES (adult-nudity-and-sexual-content, hate-violence-and-endangerment, minor-safety,
// suicide-and-self-harm, platform-integrity, regulated-goods, copyright -- confirmed as a 7-entry string[]
// built together @ 0x0E38AAE8), NOT the integrity-token transport; an earlier draft of this header mislabeled
// it. Token bodies are platform-signed blobs, not decoded here.
struct IntegrityTokenBridge {
    std::string request_hash;  // RequestIntegrityToken arg; the server challenge the token must cover
    std::string token;         // ReceiveIntegrityToken arg (integrityToken); platform-signed attestation blob;
                               // the native shell passes the literal "error" instead to signal a mint failure
};

// Mobile native-shell bridge. On iOS and Android (NOT Quest, NOT desktop) the native app that hosts Unity --
// not the managed REST layer -- owns the session: it signs the account in and HANDS the managed layer the
// auth cookie, provider and integrity token. VRChat's managed code pulls them through NativeAPI.NativeAppAPI
// (method names un-obfuscated in the iOS UnityFramework). The native side exposes the matching methods and
// pushes results back with Unity's UnitySendMessage; the Android shell (Kotlin) confirms the concrete native
// names: getAuthCookie, getAuthProvider, getIntegrityToken, getTwoFactorAuthCookie, getTwoFactorAuthEnabled,
// getTwoFactorAuthEnabledDate, nativeApplicationUnload, ReceiveIntegrityToken [confirmed: 1939 classes.dex].
// Quest has no such shell -- it mints integrity from managed Oculus.Platform (ovr_*) directly. On desktop a
// null implementation logs "<name>() called but no native app API implementation is available".
enum class NativeShellCall : std::uint8_t {
    GetAuthCookieFromNativeApp,          // -> the authcookie_<uuid> the native shell already holds
    GetAuthProviderFromNativeApp,        // -> an AuthProvider value (the store account used to sign in)
    GetTwoFactorAuthCookieFromNativeApp, // -> the stored 2FA (twoFactorAuth) cookie
    RequestIntegrityToken,               // managed -> native: mint the device/app integrity token (above)
    ReceiveIntegrityToken,               // native -> managed: deliver the minted token
    GetAnalyticsSessionId,               // telemetry session id from the shell
    GetDeviceModel,                      // device model string
    GetSDKDirectConnectionIP,            // SDK direct-connection IP
    SetClientReady,                      // managed -> native: Unity is up
    RequestScreenOrientation,
    SetNativeLanguage,
    ShareFile,
    ExitToNativeApp,
    ClientMessage,                       // native <-> managed message channel
    ClientDisconnected,
    TravelStarted, TravelFinished,       // join lifecycle callbacks to the shell
    WorldLoadStarted, WorldLoadProgress, WorldLoadFinished,
};

// Quest-only attestation chain, in call order, Oculus Platform SDK native exports confirmed in the 1956
// libil2cpp.so. VRChat initialises the SDK, checks the user owns the app, reads the Meta identity, gets a
// signed nonce that proves that identity to VRChat's servers, then mints the app-integrity token.
enum class OculusAuthStep : std::uint8_t {
    InitializeStandalone,   // ovr_Platform_InitializeStandaloneOculus (+ ovr_UnityInitWrapperStandalone)
    CheckEntitlement,       // ovr_Entitlement_GetIsViewerEntitled: does this Meta account own VRChat
    GetLoggedInUser,        // ovr_User_GetLoggedInUser: the Meta user
    GetOrgScopedId,         // ovr_User_GetOrgScopedID / ovr_OrgScopedID_GetID: per-org stable user id
    GetUserProofNonce,      // ovr_User_GetUserProof -> ovr_UserProof_GetNonce: signed nonce proving the
                            // Meta account, submitted to VRChat to attest/link the identity
    GetAttestationToken,    // ovr_DeviceApplicationIntegrity_GetAttestationToken: the app-integrity token
                            // that becomes the AttestationProvider::OculusDeviceIntegrity input
};
// [confirmed: 1956 native exports] the symbols above are all present and linked. [uncertain] the exact
// ordering and which results are sent to which VRChat endpoint: the orchestrating C# is obfuscated
// (BeeByteObfuscator) and the managed strings sit in the encrypted global-metadata.dat, so the call graph
// is read from the un-obfuscated Oculus SDK surface, not from VRChat's own method names.

// Google Play Integrity request fields (Android phone), from the StandardIntegrityManager usage strings.
// [confirmed names: 1939 classes.dex] values are server-provided / opaque.
struct PlayIntegrityRequest {
    std::uint64_t cloud_project_number;  // PrepareIntegrityTokenRequest.cloudProjectNumber (Google Cloud project)
    std::string   request_hash;          // StandardIntegrityTokenRequest.requestHash (binds the token)
    std::string   integrity_token;       // the returned StandardIntegrityToken (a JWS); server reads it as
                                         // the "PlayIntegrityVerdict" (dex string Moderation_PlayIntegrityVerdict)
};

// =======================================================================================
// Per-platform profile: who logs in, what attests, where it came from
// =======================================================================================

struct PlatformProfile {
    Platform            platform;
    Store               store;
    LoginCredential     primary_login;   // the usual first-run credential for this build
    AttestationProvider attestation;
    IntegritySubmission submission;
    std::string_view    evidence;        // the concrete symbol/service that identifies the attestation leg
};

inline constexpr std::array<PlatformProfile, 4> kPlatformProfiles{{
    {Platform::StandaloneWindows, Store::Steam,         LoginCredential::SteamSessionTicket,
     AttestationProvider::EasyAntiCheatEos,    IntegritySubmission::ServerSideWebhook,
     "GET /auth/user/eos/token + EOS_AntiCheatClient_BeginSession"},                       // desktop [confirmed]
    {Platform::IOS,               Store::AppleAppStore, LoginCredential::UsernamePassword,
     AttestationProvider::AppleAppAttest,      IntegritySubmission::ServerSideWebhook,
     "Apple App Attest via Firebase App Check (GACAppAttestProvider/FIRAppCheck, native shell)"}, // iOS [confirmed sym]
    {Platform::Android,           Store::MetaHorizon,   LoginCredential::UsernamePassword,
     AttestationProvider::OculusDeviceIntegrity, IntegritySubmission::ServerSideWebhook,
     "ovr_DeviceApplicationIntegrity_GetAttestationToken (Quest, 1956)"},                  // Quest [confirmed sym]
    {Platform::Android,           Store::GooglePlay,    LoginCredential::UsernamePassword,
     AttestationProvider::GooglePlayIntegrity, IntegritySubmission::ServerSideWebhook,
     "com.vrchat.app.core.common.PlayIntegrityService (Play Integrity, 1939)"},            // Android phone [confirmed sym]
}};

// =======================================================================================
// HTTP payloads of the login legs (HTTPS to api.vrchat.cloud, BestHTTP + pinned key)
// =======================================================================================

// Build-identity headers, constant per build, on every REST request. The auth CLASS of the minted cookie
// is decided at mint time by the login User-Agent alone, nothing else (token-capability-probe-2026-12-18.md).
// client-behavior.md §1.1.
struct BuildIdentityHeaders {
    std::string user_agent;           // "User-Agent": decides client- vs web-class auth cookie at login
    std::string x_platform;           // "X-Platform": a Platform value above
    std::string x_client_version;     // "X-Client-Version"
    std::string x_gameserver_version; // "X-GameServer-Version"
    std::string x_unity_version;      // "X-Unity-Version": e.g. "6000.0.67f1-DWR" (desktop; -DWR suffix is a
                                      // desktop observation, [uncertain] on mobile)
    std::string x_store;              // "X-Store": a Store value above [uncertain] literals
    std::string x_vrc_client_framework; // "X-VRC-Client-Framework"
    std::string x_sdk_version;        // "X-SDK-Version"
    std::string x_vrc_auth_allow_roaming; // "X-VRC-Auth-Allow-Roaming": relax the auth token's source-IP
                                      // binding (a token is normally usable only from the IP that minted it;
                                      // the pipeline WS enforces this, vrchat-pipeline.hpp). [uncertain] exact semantics.
    std::string x_mac_address;        // "X-MacAddress": per-install hwid, 40 hex. SPEC-GAP derivation;
                                      // a stable random value is accepted (NOT the op 226 gate).
};

// Phase 0 login request. Credential rides in the Authorization header for the web path, or in the body for
// the Steam path. vrchat-join-sequence.md Phase 0.
struct LoginRequest {
    LoginCredential credential;              // which path
    std::string     authorization;           // "Authorization: Basic base64(user:pass)" for UsernamePassword
    std::optional<std::string> steam_ticket; // hex Steamworks auth ticket, body of POST /auth/steam
};

// Phase 0 login response is either the current user (success) or a 2FA challenge.
struct LoginResponse {
    bool                        ok;                 // true = user object returned, auth cookie set
    std::optional<std::string>  auth_cookie;        // "authcookie_<uuid>" set on success; NOT a JWT. This is
                                                    // the token reused by the pipeline WS and Photon op 231.
    std::vector<SecondFactor>   requires_two_factor; // non-empty => 2FA needed before the cookie is usable
};

// The attestation query VRChat hands to Photon's custom-auth webhook as op 231 ClientAuthenticationParams
// (param 216). A GET-style URL query, five fields in this exact order; NO EAC/EOS/nonce/integrity field
// travels here (the integrity bit is read server-side, not sent). [confirmed: desktop capture 2026-12-07,
// AND the mobile builder VRCFlowNetworkManager @ 0x028670B8 references exactly these five key literals
// (token/user/hwid/platform/unityVersion) and no integrity key -- so the mobile integrity token rides a
// separate op 231 channel (AuthPostData/param 217), see IntegrityTokenBridge]. Kept here because it is the
// auth payload; the op 231 params as a whole are in vrchat-join.hpp.
struct PhotonCustomAuthQuery {
    std::string token;         // "token=authcookie_<uuid>" — the Phase-0 auth cookie
    std::string user;          // "user=usr_<id>"
    std::string hwid;          // "hwid=<40 hex>"
    std::string platform;      // "platform=standalonewindows" (a Platform literal)
    std::string unity_version; // "unityVersion=6000.0.67f1-DWR"
};

// =======================================================================================
// Pre-join auth state machine (launch -> hand off to the Photon join)
// =======================================================================================

// One pass from a cold launch to the point vrchat-join.hpp takes over. Platform-specific legs are folded
// into PlatformAttesting/EntitlementChecking; the shared REST + pipeline + token legs are common. This is
// the "what happens, in order" spine; the per-leg detail is in the structs above and the cited notes.
enum class AuthState : std::uint8_t {
    Launched,              // process start; platform SDK not yet up
    PlatformInitializing,  // Steam / Oculus (ovr_Platform_InitializeStandaloneOculus) / Play / StoreKit init
    EntitlementChecking,   // store builds only: Quest ovr_Entitlement_GetIsViewerEntitled, etc.
    CredentialPrompt,      // need a credential (unless a SavedAuthCookie is present)
    RestLoggingIn,         // POST /auth/user or /auth/steam in flight
    TwoFactorPending,      // server asked for a SecondFactor; /auth/twofactorauth/{method}/verify
    LoggedIn,              // auth cookie held; GET /auth/user (current user) + GET /config done
    Attesting,             // mint the device-integrity token for this platform (AttestationProvider);
                           // desktop establishes the EOS/EAC session here, before any Photon traffic
    PipelineConnecting,    // open wss://pipeline.vrchat.cloud/?authToken=<auth cookie> (vrchat-pipeline.hpp)
    PipelineConnected,     // realtime event channel live (friends, notifications, instance queue)
    InstanceResolving,     // GET /instances/{loc}: world, capacity, ~region(<r>)
    TravelTokenFetching,   // POST /travel/{loc}/request then GET /travel/{loc}/token -> instance JWE
    ReadyToJoin,           // auth cookie + integrity established + instance JWE in hand
    HandoffToPhoton,       // continues at vrc_join::JoinState::NameServerAuthenticating (op 231)
    Failed,                // any leg failed (see AuthEvent)
};

enum class AuthEvent : std::uint8_t {
    Start,
    PlatformReady,
    PlatformInitFailed,
    Entitled,
    NotEntitled,           // store says this account does not own VRChat -> Failed
    HaveSavedCookie,       // skip the credential prompt
    SubmitCredential,
    LoginAccepted,
    LoginRejected,         // bad credential -> Failed (or back to CredentialPrompt)
    TwoFactorRequired,
    TwoFactorAccepted,
    TwoFactorRejected,
    ConfigLoaded,
    AttestationMinted,
    AttestationFailed,     // integrity token could not be minted -> op 226 would later 32752
    PipelineOpened,
    PipelineClosed,        // non-fatal; reconnect (vrchat-pipeline.hpp)
    InstanceResolved,
    InstanceUnavailable,   // content not on this platform ("...not available on your platform") -> Failed
    TravelTokenReceived,
    BeginPhotonJoin,
};

struct AuthTransition { AuthState from; AuthEvent on; AuthState to; };

// The happy path plus the fatal branches. The pipeline WS is opened in parallel with the account session
// in the real client; it is sequenced here after LoggedIn for a single linear spine and is not a join
// prerequisite (a join can proceed without it). [uncertain] exact ordering of Attesting vs PipelineConnecting
// vs InstanceResolving: desktop mints EOS at login time (join-sequence.md Phase 0), the others are ordered
// by dependency, not by a capture. HandoffToPhoton and Failed are terminal (no edge out): the first
// continues at vrc_join::JoinState::NameServerAuthenticating, the second ends the attempt.
inline constexpr std::array<AuthTransition, 24> kAuthTransitions{{
    {AuthState::Launched,             AuthEvent::Start,              AuthState::PlatformInitializing},
    {AuthState::PlatformInitializing, AuthEvent::PlatformReady,      AuthState::EntitlementChecking},
    {AuthState::PlatformInitializing, AuthEvent::PlatformInitFailed, AuthState::Failed},
    {AuthState::EntitlementChecking,  AuthEvent::Entitled,           AuthState::CredentialPrompt},
    {AuthState::EntitlementChecking,  AuthEvent::NotEntitled,        AuthState::Failed},
    {AuthState::CredentialPrompt,     AuthEvent::HaveSavedCookie,    AuthState::LoggedIn},
    {AuthState::CredentialPrompt,     AuthEvent::SubmitCredential,   AuthState::RestLoggingIn},
    {AuthState::RestLoggingIn,        AuthEvent::LoginAccepted,      AuthState::LoggedIn},
    {AuthState::RestLoggingIn,        AuthEvent::TwoFactorRequired,  AuthState::TwoFactorPending},
    {AuthState::RestLoggingIn,        AuthEvent::LoginRejected,      AuthState::Failed},
    {AuthState::TwoFactorPending,     AuthEvent::TwoFactorAccepted,  AuthState::LoggedIn},
    {AuthState::TwoFactorPending,     AuthEvent::TwoFactorRejected,  AuthState::Failed},
    {AuthState::LoggedIn,             AuthEvent::ConfigLoaded,       AuthState::Attesting},
    {AuthState::Attesting,            AuthEvent::AttestationMinted,  AuthState::PipelineConnecting},
    {AuthState::Attesting,            AuthEvent::AttestationFailed,  AuthState::Failed},
    {AuthState::PipelineConnecting,   AuthEvent::PipelineOpened,     AuthState::PipelineConnected},
    {AuthState::PipelineConnecting,   AuthEvent::PipelineClosed,     AuthState::InstanceResolving}, // non-fatal
    {AuthState::PipelineConnected,    AuthEvent::InstanceResolved,   AuthState::TravelTokenFetching},
    {AuthState::PipelineConnected,    AuthEvent::InstanceUnavailable,AuthState::Failed},
    {AuthState::InstanceResolving,    AuthEvent::InstanceResolved,   AuthState::TravelTokenFetching},
    {AuthState::InstanceResolving,    AuthEvent::InstanceUnavailable,AuthState::Failed},
    {AuthState::TravelTokenFetching,  AuthEvent::TravelTokenReceived,AuthState::ReadyToJoin},
    {AuthState::ReadyToJoin,          AuthEvent::BeginPhotonJoin,    AuthState::HandoffToPhoton},
    {AuthState::PipelineConnected,    AuthEvent::PipelineClosed,     AuthState::PipelineConnecting}, // reconnect
}};

// =======================================================================================
// The complete attestation traffic, in order — every message that feeds the op 226 gate
// =======================================================================================
// kAuthTransitions above is the abstract state machine; this is the concrete wire/bridge
// spine: each message that contributes to proving the session, from cold launch to
// "fully attested", across all transports and platforms. Read `platforms` to see which
// builds emit a step, `attests` for its role, `status` for provenance and certainty.
// Desktop is end-to-end CAPTURED (op231-op226-flow-2026-12-07.md); mobile integrity legs
// are confirmed from the build symbols; the single remaining gap is the mobile op 231
// carrier (param 216 vs 217), which needs a live mobile capture.

// Which builds send a given step. Bit mask; a step's `platforms` member holds an OR of these.
enum class PlatformBits : std::uint8_t {
    Desktop      = 0x01,  // standalone Windows / Steam — EAC-EOS
    IOS          = 0x02,  // Apple App Attest via Firebase App Check
    Quest        = 0x04,  // Oculus device integrity
    AndroidPhone = 0x08,  // Google Play Integrity
    AllMobile    = 0x0E,  // IOS | Quest | AndroidPhone
    All          = 0x0F,
};

enum class AttestTransport : std::uint8_t {
    HttpsRest,         // api.vrchat.cloud (BestHTTP, pinned key)
    EosBackend,        // EAC/EOS SDK <-> Epic Online Services backend (desktop)
    OculusPlatform,    // ovr_* managed P/Invoke <-> Oculus backend (Quest)
    NativeShellBridge, // NativeAppAPI / UnitySendMessage, managed <-> native host (iOS + Android only)
    PipelineWs,        // wss://pipeline.vrchat.cloud
    PhotonNameServer,  // Photon op 231 custom-auth — the webhook that stamps the integrity bit
    PhotonMaster,      // Photon op 226 #1 (matchmaking)
    PhotonGameServer,  // Photon op 226 #2 (the real join — the 32752 gate)
    PhotonInRoom,      // in-instance UDP: EAC event 66 / op 253 (the continuous tier)
};

enum class AttestDir : std::uint8_t {
    ClientToServer, ServerToClient, ManagedToNative, NativeToManaged, SdkToBackend,
};

// One message on the attestation path.
struct AttestStep {
    std::uint8_t     platforms;   // PlatformBits mask
    AttestTransport  transport;
    AttestDir        dir;
    std::string_view message;     // endpoint / op / native method
    std::string_view attests;     // its role in proving the session
    std::string_view status;      // provenance / certainty
};

inline constexpr std::array<AttestStep, 21> kAttestationTraffic{{
  // ---- device / account groundwork, before any Photon traffic ----
  {0x01, AttestTransport::HttpsRest,         AttestDir::ClientToServer,
   "GET /auth/user/eos/token", "desktop: fetch the VrcEosProvider JWT (~60 s) used to log into EOS",
   "[confirmed: vrchat-eac.md]"},
  {0x01, AttestTransport::EosBackend,        AttestDir::SdkToBackend,
   "EOS_Connect_Login (Type 9 = VrcEosProvider JWT)", "desktop: resolve the account's EOS ProductUserId (PUID)",
   "[confirmed: vrchat-eac.md]"},
  {0x01, AttestTransport::EosBackend,        AttestDir::SdkToBackend,
   "EOS_AntiCheatClient_BeginSession", "desktop: bring up the EAC-protected client session under that PUID",
   "[confirmed: GameAssembly.dll EacApiCall, vrc_eac]"},
  {0x0E, AttestTransport::NativeShellBridge, AttestDir::NativeToManaged,
   "getAuthCookie / getAuthProvider (UnitySendMessage)", "iOS+Android: native host hands Unity the signed-in cookie + provider",
   "[confirmed: 1939 classes.dex; iOS UnityFramework] Quest signs in managed"},

  // ---- REST account login (all platforms) ----
  {0x0F, AttestTransport::HttpsRest,         AttestDir::ClientToServer,
   "POST /auth/user (Basic) | POST /auth/steam (ticket)", "prove account ownership -> authcookie_<uuid>",
   "[confirmed: capture; Steam path desktop]"},
  {0x0F, AttestTransport::HttpsRest,         AttestDir::ClientToServer,
   "POST /auth/twofactorauth/{method}/verify", "clear 2FA if /auth/user returned requiresTwoFactorAuth",
   "[confirmed: capture] only if challenged"},
  {0x0F, AttestTransport::HttpsRest,         AttestDir::ClientToServer,
   "GET /auth/user ; GET /config", "confirm the cookie + load client config",
   "[confirmed: client-behavior.md §1]"},

  // ---- per-platform device/app-integrity mint ----
  {0x04, AttestTransport::OculusPlatform,    AttestDir::SdkToBackend,
   "ovr_Entitlement_GetIsViewerEntitled ; ovr_User_GetUserProof/GetNonce", "Quest: prove the Meta account owns VRChat + signed identity nonce",
   "[confirmed: 1956 ovr_* exports] order inferred"},
  {0x04, AttestTransport::OculusPlatform,    AttestDir::SdkToBackend,
   "ovr_DeviceApplicationIntegrity_GetAttestationToken", "Quest: mint the app-integrity token (managed, no shell)",
   "[confirmed: 1956 export]"},
  {0x02, AttestTransport::NativeShellBridge, AttestDir::ManagedToNative,
   "RequestIntegrityToken(requestHash)", "iOS: ask the shell for an App Attest / Firebase App Check token",
   "[confirmed: iOS UnityFramework @0x02F40C44]"},
  {0x02, AttestTransport::NativeShellBridge, AttestDir::NativeToManaged,
   "ReceiveIntegrityToken(FIRAppCheck token | \"error\")", "iOS: shell returns the App Check token (App Attest-backed)",
   "[confirmed: native-shell symbols + @0x02F42834]"},
  {0x08, AttestTransport::NativeShellBridge, AttestDir::ManagedToNative,
   "RequestIntegrityToken(requestHash)", "Android: ask the Kotlin PlayIntegrityService for a token",
   "[confirmed: 1939 classes.dex]"},
  {0x08, AttestTransport::NativeShellBridge, AttestDir::NativeToManaged,
   "ReceiveIntegrityToken(Play Integrity JWS | \"error\")", "Android: shell returns the StandardIntegrityToken",
   "[confirmed: 1939 classes.dex]"},

  // ---- pipeline + instance + travel token (all) ----
  {0x0F, AttestTransport::PipelineWs,        AttestDir::ClientToServer,
   "CONNECT wss://pipeline.vrchat.cloud/?authToken=<cookie>", "realtime channel on the same cookie (IP-bound); not a join prerequisite",
   "[confirmed: vrchat-pipeline.hpp]"},
  {0x0F, AttestTransport::HttpsRest,         AttestDir::ClientToServer,
   "GET /instances/{loc} ; POST /travel/{loc}/request ; GET /travel/{loc}/token", "resolve the instance + get the travel JWE",
   "[confirmed: client-behavior.md §2.4]"},

  // ---- Photon op 231 custom-auth: the webhook that stamps the integrity bit ----
  {0x0F, AttestTransport::PhotonNameServer,  AttestDir::ClientToServer,
   "op 231 REQUEST param 216 = token/user/hwid/platform/unityVersion", "hand the account + hwid to VRChat's custom-auth webhook",
   "[confirmed: capture 2026-12-07 + VRCFlowNetworkManager @0x028670B8]"},
  {0x0E, AttestTransport::PhotonNameServer,  AttestDir::ClientToServer,
   "op 231 REQUEST param 217 = integrity token (AuthPostData)", "mobile: carry the native-minted integrity token to the webhook",
   "[uncertain] best-supported carrier; param 216-vs-217 needs a live mobile capture; TODO"},
  {0x0F, AttestTransport::PhotonNameServer,  AttestDir::ServerToClient,
   "op 231 RESPONSE param 221 Secret, 245 {Token}, 192 EncryptionData", "webhook accepted: AuthCookie integrity bit now set server-side",
   "[confirmed: capture 2026-12-07]"},

  // ---- Photon op 226 join: the gate ----
  {0x0F, AttestTransport::PhotonMaster,      AttestDir::ClientToServer,
   "op 226 #1 (RoomName, JoinMode) -> Master", "matchmaking; returns the GameServer address",
   "[confirmed: capture]"},
  {0x0F, AttestTransport::PhotonGameServer,  AttestDir::ClientToServer,
   "op 226 #2 (8 params incl travel JWE) -> GameServer", "the real join; returnCode 0 iff the integrity bit is set, else 32752",
   "[confirmed: capture + vrchat-join.hpp kJoinFailures] THE GATE"},

  // ---- continuous tier (desktop), in-instance ----
  {0x01, AttestTransport::PhotonInRoom,      AttestDir::ClientToServer,
   "event 66 EAC ProtectMessage loop + op 253", "keep the client's OWN process attested; ClientAuthStatusChanged -> fully attested",
   "[confirmed: capture + vrc_eac] mobile: [uncertain] whether event 66 runs"},
}};

} // namespace vrc_auth
