# VRChat Web API and Pipeline (client-facing subset)

Status: research spec, compiled 2026-11-21 from public sources only. No traffic was sent to VRChat or Photon.
Scope: the HTTPS JSON API at `api.vrchat.cloud/api/1` and the realtime "pipeline" WebSocket, as a
game client uses them. The Photon wire protocol is out of scope. Only the API-side handoff
(what token and room name go to Photon) is covered here.

Confidence tags:
- `[confirmed: <url>]`: stated in, or directly implemented by, the cited source.
- `[uncertain]`: inferred, historical, or from an emulator or third-party capture. Verify before you rely on it.
- `TODO`: a known gap.

Primary source revisions read:
- vrchatapi/specification @ `6542f51e` (OpenAPI 3.2.1, `info.version: 1.22.0`, committed 2026-11-18)
- vrchatapi/vrchat.community @ `9f7fe20b` (docs site source)
- vrcx-team/VRCX @ `e819c4e4`
- The latest *published* vrchatapi release is **1.24.0** (2026-12-12). Its `openapi.yaml` is byte-identical to the
  `docs/openapi.yaml` and generated `docs/api/**` pages in this repo, so those were not regenerated. The published
  spec carries 336 operations; the `specification` source HEAD has 354. The 18 that exist upstream but are absent
  from the published spec are listed in §9 with the reason each is withheld.

> Important: the specification is reverse-engineered by the community, not published by VRChat. Its
> own description says "the API can disagree with it, and some values are marked `Unknown`"
> [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/description.md].
> A Rust SDK generated from it exists (`vrchatapi-rust`) [confirmed: https://github.com/vrchatapi/vrchatapi-rust].

---

## 1. Transport basics

| Item | Value | Confidence |
|---|---|---|
| Base URL | `https://api.vrchat.cloud/api/1` | [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/openapi.yaml] (`servers[0].url`) |
| Alt hosts seen in the wild | `https://vrchat.com/api/1`, `https://www.vrchat.net/api/1` (older tools) | [uncertain] (historical code: https://github.com/pikkmin/PhotonAPI/blob/main/Examples/VRChat/ClientExtensions.cs) |
| Request body encoding | JSON. VRCX sends `Content-Type: application/json;charset=utf-8` | [confirmed: https://github.com/vrcx-team/VRCX/blob/master/src/services/request.js] |
| Cookie domain | Cookies are scoped to `api.vrchat.cloud`. VRCX reads them from the cookie jar for `https://api.vrchat.cloud` | [confirmed: https://github.com/vrcx-team/VRCX/blob/master/Dotnet/ImageCache.cs] |
| Pipeline WebSocket | `wss://pipeline.vrchat.cloud/` | [confirmed: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/websocket.mdx] |

### 1.1 User-Agent policy (required)

- Every request must send `User-Agent: <application-name>/<application-version> <contact_url>`
  [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/description.md].
- The docs site gives this example (contact info separated by `; `):
  `User-Agent: example/4.2.67 example@vrchat.community; https://discord.gg/vrchat; https://github.com/vrchatapi/vrchat.community`
  [confirmed: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/shortlinks.mdx].
- The pipeline WebSocket also requires a proper User-Agent [confirmed: websocket.mdx above; also
  `VRChatRealtimeConfiguration.UserAgent` in https://github.com/vrchatapi/vrchatapi-csharp/blob/main/wrapper/VRChat.API.Realtime/VRChatRealtimeConfiguration.cs].
- VRCX sends `User-Agent: VRCX <version>` or `VRCX Nightly <version>` [confirmed: https://github.com/vrcx-team/VRCX/blob/master/Dotnet/Program.cs, `Dotnet/WebApi.cs`].

### 1.2 Other headers

| Header | Use | Confidence |
|---|---|---|
| `Authorization: Basic <b64>` | Only on the first `GET /auth/user` login (see section 2) | [confirmed: spec `authentication.yaml`] |
| `Cookie: auth=...; twoFactorAuth=...` | Session plus remembered-2FA | [confirmed: spec `securitySchemes.yaml`] |
| `X-Platform` | Platform for tutorial endpoints. Only `standalonewindows`, `android`, `ios` are stored; anything else is recorded as `null` | [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/parameters.yaml] |
| `X-Store` | Store name for tutorial keys (`{platform}:{store}:v1`) | [confirmed: spec `schemas/TutorialKey.yaml`] |
| Game-client build-identity headers (`X-Client-Version`, `X-GameServer-Version`, `X-Unity-Version`, `X-Store`, `X-VRC-Client-Framework`) + `User-Agent: VRC.Core.BestHTTP` | Sent by the official client on **every** request. Optional for a web/login token; **mandatory** for a client-derived (cookie-jar) token (see §2.5). Values MITM-confirmed (`vrchat-mitm-2026-12-06.md`) | [confirmed] |
| `X-MacAddress` | Per-install hwid (40-char sha1 hex). Required with a client-derived token; must equal the `macAddress` claim in that session's `twoFactorAuth` JWT (see §2.5) | [confirmed: shape] |

### 1.3 Legacy `apiKey` query parameter

- The official game client used to append `?apiKey=JlE5Jldo5Jibnk5O5hTx6XVqsJu4WJ26&organization=vrchat` to API
  calls. VRCX's log parser contains a 2021-10-03 game log line showing this
  [confirmed (historical): https://github.com/vrcx-team/VRCX/blob/master/Dotnet/LogWatcher.cs, around line 905].
- `/config` → `clientApiKey` is described as "apiKey to be used for all other requests"
  [confirmed: spec `schemas/APIConfig.yaml`; `paths/miscellaneous.yaml`].
- The current spec has no `apiKey` query parameter on any operation (grep of `parameters.yaml`).
  VRCX does not send one either. It is probably not required today [uncertain]. Where it is used, its value is
  `GET /config` → `clientApiKey`.

### 1.4 Error envelope

```json
{ "error": { "message": "\"Missing Credentials\"", "status_code": 401 } }
```
- `Error = { error: Response }` and `Response = { message?: string, status_code: int (required, >=100), waf_code?: int }`
  [confirmed: spec `schemas/Error.yaml`, `schemas/Response.yaml`].
- In the 401 example, `message` is a JSON string that contains literal quote characters
  [confirmed: spec `responses/MissingCredentialsError.yaml`].
- `waf_code` example: `15028` (registration not allowed) [confirmed: spec `responses/authentication/RegistrationNotAllowedError.yaml`].
- Success envelope: `{ "success": { "message": ..., "status_code": 200 } }` [confirmed: spec `schemas/Success.yaml`].
- VRCX also handles errors of the form `{ "error": "<string>", "status_code": n }` (string `error`)
  [confirmed: https://github.com/vrcx-team/VRCX/blob/master/src/services/request.js, `$throw(data.status_code || status, data.error, ...)`]. Accept both forms.

### 1.5 Rate limits

- VRChat publishes no numbers. 429s "can happen at any time and must not be treated as consistent or predictable"
  [confirmed: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/faq.mdx].
- Required behavior: exponential backoff (1s, 2s, 4s, 8s, ...), aggressive caching, and never repeated un-metered
  requests [confirmed: faq.mdx]. "On a 429, back off rather than retrying" [confirmed: spec description.md].
- Some endpoints have dedicated 429 shapes, for example friend requests (`responses/friends/FriendRateLimitError.yaml`) and invite
  message updates (`responses/invite/InviteMessageUpdateRateLimitError.yaml`) [confirmed: spec].
- Session limit: each Basic-auth login creates a new session. The session count is limited and undisclosed, so persist and
  reuse the `auth` cookie [confirmed: spec `paths/authentication.yaml` `/auth/user` description].
- `Retry-After` header: the game client's `VRC.Core` HTTP layer does **not** read it. In the iOS
  2026.4.1 binary the `Retry-After` string literal is referenced only by the bundled Sentry, .NET
  and websocket-sharp libraries, never by the `VRC.Core` request path; the client's own backoff is
  the fixed schedule in §6, not server-driven [disasm 2026.4.1: xref of the `Retry-After` literal].
  The server does send it, but only as `Retry-After: 0` on the 429s seen, although the next request was
  still limited [confirmed live: token-capability-probe-2026-12-18.md §3]. Do not use it as the wait time;
  back off instead.

---

## 2. Authentication flow

Security schemes [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/securitySchemes.yaml]:

| Scheme | Kind | Name |
|---|---|---|
| `authCookie` | apiKey in cookie | `auth` |
| `authHeader` | HTTP basic | `Authorization` |
| `twoFactorAuthCookie` | apiKey in cookie | `twoFactorAuth` |

### 2.1 Step 1: `GET /auth/user` (login and get the current user)

- Security alternatives: `authHeader` alone, OR `authHeader + twoFactorAuthCookie`, OR `authCookie` [confirmed: spec].
- If a valid `auth` cookie is present, no login happens and the CurrentUser comes back. Otherwise the server logs in with
  `Authorization` and sets the `auth` cookie. "The `auth` cookie will only be sent once." [confirmed: spec].
- Basic credential format: `base64(urlencode(username) ":" urlencode(password))`. Each part is URL-encoded on its own,
  and only then are they joined with `:` [confirmed: spec]. VRCX implements this as
  `btoa(`${encodeURIComponent(username)}:${encodeURIComponent(password)}`)`
  [confirmed: https://github.com/vrcx-team/VRCX/blob/master/src/stores/auth.js, line ~787]. Use JS
  `encodeURIComponent` semantics: unreserved set `A-Z a-z 0-9 - _ . ! ~ * ' ( )`, everything else percent-encoded as UTF-8 with uppercase hex.
- 200 response body is `oneOf` [confirmed: spec `responses/authentication/CurrentUserLoginResponse.yaml`]:
  - `CurrentUser` (full object, see section 3.1), or
  - `RequiresTwoFactorAuth`: `{ "requiresTwoFactorAuth": [ <TwoFactorAuthType>... ] }`, where
    `TwoFactorAuthType ∈ { "emailOtp", "otp", "totp" }` [confirmed: spec `schemas/RequiresTwoFactorAuth.yaml`, `schemas/TwoFactorAuthType.yaml`].
  - To tell them apart, check for the `requiresTwoFactorAuth` key. VRCX does exactly this
    [confirmed: VRCX `src/stores/auth.js` `handleCurrentUserUpdate`].
- `Set-Cookie` example: `auth=authcookie_00000000-0000-0000-0000-000000000000; Expires=Tue, 01 Jan 2030 00:00:00 GMT; Path=/; HttpOnly`
  [confirmed: spec]. The `auth` cookie value has the prefix `authcookie_` followed by a UUID [confirmed: same example; also websocket.mdx `authToken=authcookie_...`].
  Even in the 2FA-required case the server sets an `auth` cookie, which the 2FA verify calls need (they are secured by
  `authCookie`) [uncertain: inferred from the security requirements of the verify endpoints].
- 401 → `MissingCredentialsError` [confirmed: spec].

### 2.2 Step 2: second factor (only if `requiresTwoFactorAuth` is present)

All of these are `POST`, JSON body `{ "code": "<string>" }` (required), security `authCookie` [confirmed: spec `paths/authentication.yaml`, `requests/TwoFactorAuthCode.yaml`, `requests/TwoFactorEmailCode.yaml`]:

| Path | When | Response body |
|---|---|---|
| `/auth/twofactorauth/totp/verify` | list contains `totp` (authenticator app, 6 digits [uncertain on digit count]) | `Verify2FAResult { verified: bool (req), enabled?: bool default true }` |
| `/auth/twofactorauth/otp/verify` | recovery code (`otp`) | `Verify2FAResult` |
| `/auth/twofactorauth/emailotp/verify` | list contains `emailOtp` | `Verify2FAEmailCodeResult { verified: bool (req) }` |

- A successful verify sets `Set-Cookie: twoFactorAuth=<opaque, three dot-separated segments; spec placeholder lengths 36.246.43 chars>; Expires=...; Path=/; HttpOnly`.
  This "can be used to bypass the 2FA requirement for future logins on the same device" [confirmed: spec
  `responses/authentication/Verify2FAResponse.yaml`, `Verify2FAEmailCodeResponse.yaml`]. The dotted shape suggests a JWT
  [uncertain].
- VRCX priority: if `emailOtp` is in the list, prompt for the email code. Otherwise prompt for TOTP, with OTP as a fallback
  [confirmed: VRCX `src/stores/auth.js`].
- After verification, call `GET /auth/user` again (cookie only) to get the CurrentUser [uncertain: standard SDK flow, not spelled out in spec].

### 2.3 Session upkeep

| Method/Path | Purpose | Notes |
|---|---|---|
| `GET /auth` | Verify the auth token | → `{ ok: bool, token: string }`, both required [confirmed: spec `schemas/VerifyAuthTokenResult.yaml`]. VRCX uses `token` as the pipeline token [confirmed: VRCX `src/services/websocket.js`]. |
| `PUT /logout` | Invalidate the session | [confirmed: spec] |
| `POST /auth/device/code`, `POST /auth/device/status` | Device-code login (newer) | `createDeviceCode` (security `{}` or `authCookie`) → `DeviceCode { deviceCode, expiresIn:int, interval:int, userCode, verificationUrl, verificationUrlComplete }` (all required). Spec example: `{"deviceCode":"dc_gTCSGMaSlmuq5Yr7smfMVJrn3Ugp2seK","expiresIn":300,"interval":5,"userCode":"U4RQANX4","verificationUrl":"https://vrchat.com/home/device","verificationUrlComplete":"https://vrchat.com/home/device?code=U4RQANX4&source=app"}`. A logged-in user approves it via `POST /auth/device/approve`. `checkDeviceCode` (security `[]`) takes body `{ "deviceCode": "<string>" }` and returns `oneOf { status: "pending" } | { user: CurrentUser }`; once approved it sets `Set-Cookie: auth=authcookie_...; Max-Age=31556952; Path=/; Expires=...; HttpOnly; SameSite=Lax` [confirmed: spec `paths/authentication.yaml`, `schemas/DeviceCode*.yaml`, `responses/authentication/DeviceCode*Response.yaml`]. Units of `expiresIn`/`interval` (seconds, OAuth-device-flow style) [uncertain]. VRCX types match: `{deviceCode, verificationUrlComplete, interval, expiresIn}` and `{user?}` [confirmed: https://github.com/vrcx-team/VRCX/blob/master/src/api/auth.ts]. |
| `GET /auth/user/twofactorauth/otp` | List recovery codes | [confirmed: spec] |
| `GET /auth/user/eos/token` | EOS ID token for the EOS platform | → `{ token: "eyJ..." }`. `HS256` JWT, `aud`/`iss` = `VrcEosProvider`, payload `{ id: usr_..., displayName, nonce, iat, exp }`, **60 s lifetime**. No body, no query; the `nonce` is server-generated. `POST` to the same path is `405`, and `/auth/eos/token` does **not** exist (`400` empty body — this is what made it look unimplemented). Mint it immediately before use. **Client-only**: it works solely in client mode (UA `VRC.Core.BestHTTP` + a client-derived token); a web-mode request gets `400 "This is not a web-accessible endpoint"` (§2.5, `token-capability-probe-2026-12-18.md`). [confirmed: captured from the retail client's memory (il2cpp string table `auth/user/eos/token`), then called by hand: `{"token":"eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."}`] |

### 2.4 Login with Steam (third-party login)

| Step | Detail |
|---|---|
| Ticket | Steamworks API initialised with app id **438100** (`SteamAppId`; the retail client logs `initialized Steam connection - AppID: 438100`). `ISteamUser::GetAuthSessionTicket(buf, cb, &len, NULL)` (no identity), then wait for `GetAuthSessionTicketResponse_t` (callback 163) with `k_EResultOK`. Keep the ticket alive (no `CancelAuthTicket`, no `SteamAPI_Shutdown`) until the server has answered. |
| Request | `POST /auth/steam`, JSON body `{ "steamTicket": "<ticket bytes as upper-case hex>" }`. No `Authorization` header, no `auth` cookie. |
| Response | Sets `Set-Cookie: auth=authcookie_...` like a Basic login; `GET /auth/user` (cookie only) then returns the `CurrentUser`. |
| Second factor / extra step | The retail client's `VRC.Core.APIUser.ThirdPartyLogin` also handles a second factor (HTTP 402 or the `requiresTwoFactorAuth` shape) and a 202 "continue" (`ApiAuthContinue`) result [confirmed: IDA, response handling]. Not observed live — the confirming login went straight to a session. |

[confirmed live 2026-12-04: a third-party request built as above and the desktop client's "Log in with Steam" both
logged in with a real ticket on the first request.] The retail client's third-party login is a cookie-less `POST auth/<provider>` of the
provider token [confirmed: IDA, method shape]; the path and body key come from the live request, since the client's
string literals are encrypted. `GetAuthTicketForWebApi` tickets were not tried.

---

### 2.5 Client-derived vs web-derived `auth` tokens

The `auth` cookie value looks identical either way (`authcookie_<uuid>`), but the server
records **how** a session was minted and gates later requests on it. There are two classes.

**Web / login token** — minted by `GET /auth/user` with `Authorization: Basic` (§2.1), by
Steam login (§2.4), or by device-code (§2.3). This is what VRCX and the `vrchatapi` SDKs
produce. It is portable: any request that sends a valid `User-Agent` plus
the `auth` cookie is accepted. No build-identity headers are needed.

**Client-derived token** — minted *inside the running VRChat game client* and written to its
own cookie jar at `%LOCALAPPDATA%Low\VRChat\VRChat\Cookies\Library` (a .NET `BinaryWriter`
cookie store: `u32 version`, `u32 count`, then per cookie `u32 record-version`, 7-bit-length
strings for name/value, 33 bytes of three DateTimes + is-session, `str domain`, `str path`, 2
flag bytes). The server marks this session as client-bound.

**How the class is assigned: by the login's `User-Agent`, at mint time.** "Client-derived" is
not a distinct key or crypto path — it is the *same* login endpoint, tagged by the UA it was
born under. A controlled A/B login test (same account, fresh Basic-auth `GET /auth/user` per
arm) showed a login sent as `VRC.Core.BestHTTP` mints a **client-derived** session and any
other UA mints a **web-derived** one — the two arms differed only in the UA. The hwid plays no
part: a client session minted having sent *no* `X-MacAddress` at all is still client-stamped and
can still mint an EOS token. [confirmed 2026-12-18, `token-capability-probe-2026-12-18.md` §5.]

**The request-time gate is likewise driven entirely by the `User-Agent`** [confirmed live 2026-12-18, full probe in
`token-capability-probe-2026-12-18.md`]. The server classifies every request into a *mode* and
requires the token class to match it:

- `User-Agent: VRC.Core.BestHTTP` ⟹ **client mode** ⟹ needs a **client-derived** token.
  A web token here → `400 "Using a web-derived token in client"`.
- any other `User-Agent` ⟹ **web mode** ⟹ needs a **web-derived** token. A client token here
  → `400 "Using a client-derived token outside of client"`.

The gate is bidirectional and keys on **nothing but the UA**. The build-identity headers
(`X-Platform`, `X-Client-Version`, `X-GameServer-Version`, `X-Unity-Version`, `X-Store`,
`X-VRC-Client-Framework`) and **`X-MacAddress` are not part of it**: a client token works in
client mode with *no* `X-*` headers at all, and with a wrong or empty `X-MacAddress`. So the
hwid *is* embedded in the client session's `twoFactorAuth` JWT (`macAddress` = 40-char sha1;
the web session's is empty), but the REST layer does **not** check the `X-MacAddress` header
against it. (The build headers are still required by *specific* version-gated endpoints such as
the `/travel` join family — §4 — just not for the token-class gate.)

**Capability difference — `/auth/user/eos/token` is client-only.** Of every endpoint tested,
exactly one behaves differently by class: the EOS ID-token mint (§2.3). In client mode with a
client token it returns the token; a web-mode request is refused outright with
`400 "This is not a web-accessible endpoint"`. Everything else (`/auth/user`, `/users`,
`/worlds`, `/avatars`, `/favorites`, friends, notifications, `/config`…) is identical 200/200.

**Rate limits are the same — a single shared bucket, not per class.** Live A/B ramps on the
same account show the limiter is keyed on the account/IP, not the token class: whichever class
ramps first drains the bucket and the other then 429s almost immediately, while a fresh bucket
lets *either* class do 50–60 reads with no 429. `Retry-After: 0`, refills in tens of seconds.
There is no per-class rate advantage. [details + caveats in the probe doc.]

**Why the EOS gap matters.** The lone capability gap — the EOS token being client-only —
is the one that counts: the EOS token is the entry to the EOS/EAC stack, so a headless
web/login session (username+password or Steam) **cannot mint one**; only a client-minted
session in client mode can. That is another face of the op226/EAC client-attestation gate
(`vrchat-join-sequence.md`), not a way around it. A client-derived
cookie otherwise confers no extra trust or access to a replayer — it only constrains which UA
you must send.

Sources: build-identity header values MITM-confirmed 2026-12-06 (`vrchat-mitm-2026-12-06.md`);
`token-capability-probe-2026-12-18.md`.

---

## 3. Endpoints a game client needs

All of the following require `authCookie` unless noted. Paging params: `n` (int, 1..100, default 60), `offset` (int >= 0)
[confirmed: spec `parameters.yaml` `number`/`offset`].

### 3.1 Current user

- `GET /auth/user` → `CurrentUser`. Fields include (spec order, alphabetical): `id`, `username`, `displayName`,
  `currentAvatar` (AvatarID), `currentAvatarImageUrl`, `currentAvatarThumbnailImageUrl`, `currentAvatarTags`,
  `fallbackAvatar`, `friends[]`, `onlineFriends[]`, `activeFriends[]`, `offlineFriends[]`, `friendKey`, `homeLocation`,
  `location`, `worldId`, `instanceId`, `travelingToLocation/World/Instance`, `queuedInstance`, `presence`,
  `status`, `statusDescription`, `tags[]`, `last_platform`, `platform`, `twoFactorAuthEnabled`, ...
  [confirmed: spec `schemas/CurrentUser.yaml`].
- `authToken` in CurrentUser is only present for newly registered accounts (`/auth/register`) [confirmed: spec].
- `presence` (`CurrentUserPresence`): `avatarThumbnail`, `displayName`, `groups`, `id`, `instance`, `instanceType`,
  `isRejoining`, `platform`, `status`, `travelingToInstance`, `travelingToWorld`, `world`, ... [confirmed: spec `schemas/CurrentUserPresence.yaml`].
  The official client does not write presence through a dedicated REST call. There is no `PUT /visits`
  or `PUT /joins` literal in the iOS 2026.4.1 binary. Location is registered through the `/travel`
  family (§4): the client posts `POST travel/{location}/request`, then keeps the registration alive
  with a `POST travel/{location}/refresh` coroutine every 30 s while a current location exists
  [disasm 2026.4.1: travel refresh coroutine @0x1902B74, reads `"Could not refresh room because: "`].
  So presence/location is kept current server-side by the travel calls [uncertain: inferred from the
  refresh loop; the server-side mapping to CurrentUser.`location` is not visible client-side].

### 3.2 Users and friends

| Method | Path | operationId | Notes |
|---|---|---|---|
| GET | `/users/{userId}` | getUser | public user info [confirmed] |
| GET | `/users` | searchUsers | [confirmed] |
| GET | `/users/{username}/name` | getUserByName | [confirmed] |
| GET | `/auth/user/friends` | getFriends | `offset`, `n`, `offline` (true = only offline; false = online+active) [confirmed] |
| GET | `/user/{userId}/friendStatus` | getFriendStatus | note singular `/user/` [confirmed] |
| POST/DELETE | `/user/{userId}/friendRequest` | friend / deleteFriendRequest | [confirmed] |
| DELETE | `/auth/user/friends/{userId}` | unfriend | [confirmed] |
| GET | `/auth/user/notifications` | getNotifications | v1 notifications [confirmed] |
| GET | `/notifications` | getNotificationV2s | v2 [confirmed] |
| POST | `/invite/{userId}` | inviteUser | [confirmed] |
| POST | `/requestInvite/{userId}` | requestInvite | [confirmed] |
| POST | `/invite/myself/to/{worldId}:{instanceId}` | inviteMyselfTo | [confirmed] |

All rows are [confirmed: https://github.com/vrchatapi/specification/tree/main/openapi/components/paths (users.yaml, friends.yaml, notifications.yaml, invite.yaml)].

ID formats [confirmed: spec schemas `UserID`, `WorldID`, `AvatarID`, `FileID`, `UnityPackageID`]:

| Kind | Example | Note |
|---|---|---|
| User | `usr_00000000-0000-0000-0000-000000000000` | Legacy users have 10-char IDs like `8JoV9XEdpo` that never change |
| World | `wrld_4432ea9b-729c-46e3-8eaf-846aa0a37fdd` | can be `"offline"` on user profiles |
| Avatar | `avtr_912d66a4-4714-43b8-8407-7de2cafbf55b` | |
| File | `file_ce35d830-e20a-4df0-a6d4-5aaef4508044` | |
| UnityPackage | `unp_52b12c39-4163-457d-a4a9-630e7aff1bff` | |
| Group | `grp_...` | [confirmed: websocket.mdx examples] |
| Notification | `not_...` | [confirmed: websocket.mdx examples] |

### 3.3 Worlds

- `GET /worlds/{worldId}` (getWorld): security `[]`, so it works unauthenticated. Unauthenticated callers get `0` for some fields,
  `instances` is always empty, and `unityPackages` is empty. Authenticate to get asset URLs [confirmed: spec `paths/worlds.yaml`, `schemas/World.yaml`].
- `GET /worlds` (searchWorlds), `/worlds/active`, `/worlds/recent`, `/worlds/favorites`. Spec asset filters on `searchWorlds`:
  `platform`, `noplatform`, `maxUnityVersion`, `minUnityVersion`, `releaseStatus` (`public|private|hidden|all`, default `public`)
  [confirmed: spec `paths/worlds.yaml`, `parameters.yaml`, `schemas/ReleaseStatus.yaml`]. The spec does NOT list
  `maxAssetVersion`/`minAssetVersion` on any world operation (they appear only inline on `GET /avatars` in `paths/avatars.yaml`)
  [confirmed: grep of spec]. The historical (2021-10-03) game log line in VRCX LogWatcher.cs shows the official client sending
  `releaseStatus=public&maxUnityVersion=2019.4.31f1&minUnityVersion=5.5.0f1&maxAssetVersion=4&minAssetVersion=0&platform=standalonewindows`
  to `/worlds` anyway [confirmed (historical): https://github.com/vrcx-team/VRCX/blob/master/Dotnet/LogWatcher.cs line 905]; whether
  the server still honours the asset-version filters on worlds is [uncertain].
- `GET /worlds/{worldId}/{instanceId}` (getWorldInstance) → instance [confirmed].
- `World` key fields: `id`, `name`, `authorId`, `authorName`, `capacity`, `recommendedCapacity`, `version`,
  `releaseStatus`, `tags[]`, `imageUrl`, `thumbnailImageUrl`, `unityPackages[]`, `instances` (tuples
  `[InstanceID, occupantCount:int, languageRatio]`), `occupants`, `udonProducts`, `urlList`,
  `defaultContentSettings` [confirmed: spec `schemas/World.yaml`].

`UnityPackage` [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/UnityPackage.yaml]:

| Field | Type | Example / note |
|---|---|---|
| `id` (req) | UnityPackageID | `unp_...` |
| `platform` (req) | Platform string | `standalonewindows`, `android`, `ios`, `web`, `""`; historically odd values like `2019.2.4-801-Release` or `unknownplatform` [confirmed: `schemas/Platform.yaml`] |
| `unityVersion` (req) | string | `2022.3.6f1` (default `5.3.4p1`) |
| `assetVersion` (req) | int >= 0 | `4` |
| `assetUrl` | string or null | `https://api.vrchat.cloud/api/1/file/file_cd0caa7b-69ba-4715-8dfe-7d667a9d2537/65/file` |
| `assetUrlObject` | object | spec example is `{}`; the parallel `Avatar.assetUrlObject` is documented as deprecated and "always empty" |
| `unitySortNumber` | int64 | `20180414000` |
| `variant` | string | `standard` is the default the client compares against. The loader reads `platform`, `unityVersion`, `assetUrl`, `variant` and `worldSignature` per package [decomp 2026.4.1: ApiWorld.ReadUnityPackage @0xEAC6D4C] |
| `worldSignature` | string or null | base64, example `AHiPAWerwCpeYrxDthF5TU2SdUWEWnm43UAn8PKRXlS8k8tVRQ==`. The bytes decode to 37: `00`, then 36 more; inner layout unknown. The client exposes it as `ApiWorld.BundleSignature` [uncertain: the only signature field of a world package]. See "World signature" below |
| `impostorUrl`, `impostorizerVersion` | | avatar impostors |
| `performanceRating` | enum | `Excellent, Good, Medium, Poor, VeryPoor, None` |
| `scanStatus` | enum (incomplete) | `failed, passed, unscanned` |
| `pluginUrl`, `pluginUrlObject`, `created_at`, `transpilerVersion` | | |

Likely bundle selection [uncertain: derived, not from a source]: filter `unityPackages` by
`platform == "standalonewindows"` (or the target platform), then choose the highest `unitySortNumber`/`assetVersion` that the client's
loader supports. Some packages may differ by `variant` (default `variant == "standard"`).

World signature: before it activates a world, the scene loader calls
`UdonManager.ResetWorldSignatureVerification()` and then `EnableWorldSignatureVerification(key)` with a public
key taken from the bundle's download handle [disasm 2026.4.1: world scene loader @0x2D8D140]. From then on each
Udon program asset is checked once: its `serializedSignature` must verify against its program bytes
with that key. Success, failure and skip are counted separately. With verification off every program is
skipped and allowed [disasm 2026.4.1: UdonManager.VerifySignature @0xB7B39AC, EnableWorldSignatureVerification
@0xB7B06C4]. SPEC-GAP: whether that key comes from `worldSignature`. The link between the API field and the
download handle was not traced; it runs through the bundle-protection path, whose decryption key the
client receives from VRChat's servers at runtime rather than from the download, so there is nothing in
the bytes to document here.

Analysis gate (confirmed client-side): before a world finishes loading, the client waits on a
content-analysis result at `GET /analysis/{fileId}/{versionId}/{standard|security}` — it logs
`"Waiting for analysis to complete for world"` and uses the literals `standard` and `security`
[disasm 2026.4.1: world-load path @0x27D1604]. Avatars have an equivalent: the client requires an
`AnalysisReport` to download any avatar "that is neither local nor an impostor" (literals
`impostorUrl`, `not_an_impostor`) [disasm 2026.4.1]. The `/analysis/{..}/{..}/{..}` path family is
not in the published spec.

### 3.4 Avatars

| Method | Path | Notes |
|---|---|---|
| GET | `/avatars/{avatarId}` | `assetUrl` is present only on this specific endpoint, not from `/avatars` search [confirmed: spec `schemas/Avatar.yaml`] |
| PUT | `/avatars/{avatarId}/select` | switch into avatar [confirmed] |
| PUT | `/avatars/{avatarId}/selectFallback` | [confirmed] |
| GET | `/users/{userId}/avatar` | getOwnAvatar [confirmed] |

`Avatar` fields: `id`, `name`, `authorId`, `authorName`, `assetUrl`, `unityPackageUrl`, `unityPackages[]` (minItems 1),
`imageUrl`, `thumbnailImageUrl`, `releaseStatus`, `tags`, `performance`, `styles`, `version`, ... [confirmed: spec].
How the official client learns *other players'* avatar asset URLs in an instance (via Photon user properties)
The shoya-go emulator puts an `avatarDict` (with `assetUrl` and `unityPackages`) in Photon user data [uncertain: https://github.com/CyberFlameGO/shoya-go/blob/master/models/photon.go].

### 3.5 Instances

| Method | Path | operationId | Notes |
|---|---|---|---|
| GET | `/instances/{worldId}:{instanceId}` | getInstance | security `{}` or `authCookie`. An invalid instanceId returns the literal JSON `null` [confirmed]. The path carries the **full location descriptor** `worldId:instanceId~group(..)~groupAccessType(..)~region(..)` verbatim, not just `worldId:instanceId` [capture 2026-12-04, runtime-capture-2026-12-04.md] |
| GET | `/instances/s/{shortName}` | getInstanceByShortName | security `authCookie` [confirmed] |
| GET | `/instances/{worldId}:{instanceId}/shortName` | getShortName | → `{ secureName: string (req, e.g. "7eavhhng"), shortName: string or null (e.g. "02u7yz8j") }` [confirmed] |
| POST | `/instances` | createInstance | body `CreateInstanceRequest` (req: `worldId`, `type`, `region`) [confirmed] |
| DELETE | `/instances/{worldId}:{instanceId}` | closeInstance | `hardClose`, `closedAt` query [confirmed] |
| GET | `/instances/{loc}/join` | (not in spec) | Superseded — **not** the join-token source. The join token comes from the `/travel/{location}` API (§4, confirmed in the 2026-12-04 heap capture); no `/instances/{loc}/join` path appeared |

All [confirmed] rows: https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/instances.yaml

`Instance` key fields: `id`, `location`, `instanceId`, `worldId`, `world`, `name`, `type`, `region`, `photonRegion`,
`ownerId`, `nonce`, `secureName`, `shortName`, `capacity`, `recommendedCapacity`, `n_users`, `userCount`, `full`,
`hasCapacityForYou`, `canRequestInvite`, `strict`, `ageGate`, `queueEnabled`, `queueSize`, `platforms`,
`clientNumber`, `gameServerVersion`, `permanent`, `closedAt`, `hardClose`, `contentSettings`, `tags`, `users` [confirmed: spec `schemas/Instance.yaml`].

Enums [confirmed: spec]:
- `InstanceType`: `public | hidden | friends | private | group`.
- `Region`: `us | use | usw | usx | eu | jp | unknown` (default `us`). `CreateInstanceRequestRegion` allows only `us | use | eu | jp`.

#### 3.5.1 Location / instance ID grammar

`LocationID = WorldID ":" InstanceID`, or a sentinel. Sentinels: `""`, `"offline"`, `"private"`, `"traveling"`
(also `"traveling:traveling"`; VRCX also accepts `"offline:offline"`, `"private:private"`, and anything starting with `local`)
[confirmed: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/instances.mdx; https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/locationParser.js].

`InstanceID = name ( "~" tag )*`, where `tag = key [ "(" value ")" ]`. The canonical order is
`name`, then one of `friends(u) | hidden(u) | private(u) | group(g)~groupAccessType(t)`, then `ageGate`, `canRequestInvite`,
`region(r)`, `nonce(n)` [confirmed: instances.mdx]. Note that VRCX's builder emits
`~private(u)~canRequestInvite` *before* `~region` and puts `~strict` after region. See the vectors below.

| Type | Fragment | Confidence |
|---|---|---|
| Public | (none) | [confirmed: instances.mdx] |
| Friends+ | `~hidden(<userId>)` | [confirmed] |
| Friends | `~friends(<userId>)` | [confirmed] |
| Invite+ | `~private(<userId>)~canRequestInvite` | [confirmed] |
| Invite | `~private(<userId>)` | [confirmed] |
| Group Public | `~group(<groupId>)~groupAccessType(public)` | [confirmed] |
| Group+ | `~group(<groupId>)~groupAccessType(plus)` | [confirmed] |
| Group Members | `~group(<groupId>)~groupAccessType(members)` | [confirmed] |
| 18+ | `~ageGate` | [confirmed] |
| Region | `~region(us|use|eu|jp)`; default `us` (US West, San José). `use` = Washington D.C., `eu` = Amsterdam, `jp` = Tokyo | [confirmed] |
| Nonce | `~nonce(<key>)`. Locks non-public instances against guessing. Absent on public instances | [confirmed] |
| Strict | `~strict` | [confirmed: VRCX parser] |

`name` is typically a 1..5 digit number (examples `12345`, `26691`, `67890`). VRCX picks a random integer from 1 to
100000 and pads it with zeros to 5 digits [confirmed: VRCX `useNewInstanceBuilder.js` line 227]. The range the server uses is [uncertain].
VRChat said in May 2024 that it eventually intends to replace this format with a UUID-like system [confirmed: instances.mdx callout, citing https://ask.vrchat.com/t/developer-update-2-may-2024/24284].

Parser rules, from VRCX `parseLocation` [confirmed: locationParser.js]:
1. Split on the first `:`. The left side is worldId. If there is no `:`, the whole string is the worldId.
2. Strip any `&shortName=...` suffix (that is a URL artifact, not part of the ID).
3. Split instanceId on `~`. Element 0 is `name`. For each later element: `key = s[..indexOf('(')]` and
   `value = s[indexOf('(')+1 .. lastIndexOf(')')]`.
4. accessType precedence: `private` (→ invite+ if `canRequestInvite`, else invite) > `friends` > `hidden` (friends+) > `group` > public.

Test vectors (strings copied from the cited sources):

```text
# spec schemas/LocationID.yaml example
wrld_4432ea9b-729c-46e3-8eaf-846aa0a37fdd:12345~hidden(usr_00000000-0000-0000-0000-000000000000)~region(eu)~nonce(27e8414a-59a0-4f3d-af1f-f27557eb49a2)
  -> worldId=wrld_4432ea9b-..., name=12345, hidden=usr_00000000-..., region=eu, nonce=27e8414a-..., access=friends+

# VRCX useNewInstanceBuilder tests (buildLegacyInstanceTag), base name=12345 userId=usr_test
12345~region(us)                                           (public, US West)
12345~region(use)                                          (public, US East)
12345~hidden(usr_test)~region(us)                          (friends+)
12345~friends(usr_test)~region(us)                         (friends)
12345~private(usr_test)~canRequestInvite~region(us)        (invite+)
12345~private(usr_test)~region(us)                         (invite)
12345~group(grp_abc)~groupAccessType(plus)~region(us)
12345~group(grp_abc)~groupAccessType(members)~ageGate~region(us)
12345~private(usr_test)~region(us)~strict
```
Source for the VRCX vectors: https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/__tests__/instance.test.js
(`buildLegacyInstanceTag`, lines 20-111; the function lives in `src/shared/utils/instance.js` and is used by
`src/components/dialogs/NewInstanceDialog/useNewInstanceBuilder.js`). Note from the same tests: `ageGate: true` alone on a
non-group instance yields plain `12345~region(us)` (line 77), and `strict: true` on a public instance is likewise dropped (line 101).
Parser vectors: `src/shared/utils/__tests__/locationParser.test.js` (e.g. `wrld_abc:12345~private(usr_owner)~canRequestInvite`).
VRCX's builder omits `~nonce`. When `POST /instances` is used, the server picks the ID: the client's request body
has no name or ID field [capture 2026-12-06: vrchat-mitm-2026-12-06.md].

### 3.6 Files (asset download)

Model: a File (`file_...`) has `versions[]`. Each `FileVersion { version:int (req), status (req), created_at (req), deleted?, file?: FileData, delta?: FileData, signature?: FileData }`.
`FileData { category, fileName, md5?, sizeInBytes, status, uploadId, url }`. `FileStatus ∈ {complete, none, queued, waiting}`.
`FileDataType ∈ {file, delta, signature}` [confirmed: spec `schemas/File*.yaml`].

| Method | Path | Notes |
|---|---|---|
| GET | `/file/{fileId}` | File metadata including `versions`, `extension`, `mimeType` [confirmed] |
| GET | `/file/{fileId}/{versionId}` | Downloads the version's data. "Version 0 is always when the file was created. The real data is usually in version 1 and up." Files may lack an extension, so append `extension` yourself [confirmed: spec `paths/files.yaml`] |
| GET | `/file/{fileId}/{versionId}/file` | The form used in `assetUrl` values (`.../file/file_cd0caa7b-.../65/file`) [confirmed as URL shape: spec `UnityPackage.assetUrl` example]. A GET on it is not modelled in the spec. The client follows redirects automatically: the BestHTTP `HTTPRequest` constructor sets `MaxRedirects = int.MaxValue` [disasm 2026.4.1: HTTPRequest ctor @0xE64D2A0, field +0xA0 = 0x7fffffff], so a 302 to a CDN is transparent to it |
| GET | `/file/{fileId}/{versionId}/{file\|delta\|signature}/status` | upload status (upload side only) [confirmed] |
| GET | `/image/{fileId}/{version}/{size}` | Resized image. VRCX rewrites `/file/<id>/<v>/file` into `/image/<id>/<v>/<128\|256\|64>` [confirmed: https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/__tests__/common.test.js]. Not in the spec |

- Downloads need the `auth` cookie. VRCX attaches cookies for `api.vrchat.cloud` URLs [confirmed: VRCX `Dotnet/ImageCache.cs`].
- `signature` and `delta` are rsync signature and delta blobs: their MIME types are `application/x-rsync-signature`
  and `application/x-rsync-delta` [confirmed: spec `schemas/MIMEType.yaml`]. A client only needs `file`.
- Response content type: the spec only says `image/*` binary for this endpoint. The `mimeType` stored for a bundle
  file is `application/x-world`, `application/x-avatar` or `application/x-prop` [confirmed: spec
  `schemas/MIMEType.yaml`]. That the download response repeats it is [uncertain].
- Redirect: the spec notes "VRChat uses 302 Redirect to Cloudfront" on its `/css/app.css` and `/js/app.js`
  operations [confirmed: spec `paths/miscellaneous.yaml`]. For files, VRCX allows the image hosts
  `api.vrchat.cloud`, `files.vrchat.cloud`, `d348imysud55la.cloudfront.net` and `assets.vrchat.com`, and adds the
  auth cookie only for `api.vrchat.cloud` [confirmed: VRCX `Dotnet/ImageCache.cs`]. The client also plays news
  videos straight from `https://files.vrchat.cloud/hls/...` [confirmed: client log]. So the likely flow is: send the
  cookie to `api.vrchat.cloud`, follow the redirect to one of the CDN hosts, and send no cookie there [uncertain:
  no capture of a file redirect].
- `/config` → `whiteListedAssetUrls` lists the hosts allowed to serve avatar assets [confirmed: spec `APIConfig.yaml`].

### 3.7 `/config` and `/time`

- `GET /config`: security `[]` (no auth) → `APIConfig` [confirmed: spec `paths/miscellaneous.yaml`].
  "The response carries decoy properties: plausible-looking names VRChat rerolls at random as deliberate obfuscation."
  Parse leniently (`additionalProperties: true`) [confirmed: spec `schemas/APIConfig.yaml`].
- VRCX treats a 403 on `config` as a special case [confirmed: VRCX request.js line ~129]. VRCX tells the user that
  VRChat blocks most VPNs, so a 403 here means the source IP is blocked [confirmed: VRCX `en.json` `vpn_in_use`].
- Fields relevant to a client [confirmed: spec APIConfig.yaml; defaults are as listed in the spec]:

| Field | Type | Spec note / default |
|---|---|---|
| `clientApiKey` | string | "apiKey to be used for all other requests" |
| `photonNameserverOverrides` | string[] | When non-empty the client picks **one entry at random** as the Photon nameserver host; empty → `ns.photonengine.io`. The chosen host then drives region pinging (`BestRegionCache`). The same list is also consulted by `VRCCertificatePolicy` as an allowed-host set [disasm 2026.4.1: nameserver select @0x2880A44; VRCCertificatePolicy @0x2137454] |
| `photonPublicKeys` | string[] | Consumed by `VRCCertificatePolicy` as input to a certificate/public-key check on the Photon connection [disasm 2026.4.1: @0x2137924]. Exact use not elaborated here |
| `publicKey` | string | "Public key, hex encoded" |
| `homeWorldId`, `hubWorldId`, `tutorialWorldId`, `timeOutWorldId` | WorldID | |
| `defaultAvatar` | AvatarID | |
| `clientBPSCeiling` | int | 18432 in the community API spec; the client's built-in fallback is 24576. Outgoing bandwidth ceiling; clamped to [2048, 65536] before use [disasm 2026.4.1: NetworkUpdateRates static ctor @0x214EA78] |
| `clientReservedPlayerBPS` | int | default 7168. Clamped to [0, `clientBPSCeiling`] [disasm 2026.4.1] |
| `clientDisconnectTimeout` | int | default 30000. Written to `PhotonPeer.DisconnectTimeout` (Photon ms) [disasm 2026.4.1: VRCFlowManagerVRC @0x282C7C4, field +0x54] |
| `clientSentCountAllowance` | int | default 15. Written to `PhotonPeer.SentCountAllowance`/`MaxResends` (lib default 15, `PhotonPeer` ctor @0xA3E0804) [disasm 2026.4.1: field +0x4C] |
| `clientQR` | int | default 1. Written to `PhotonPeer.QuickResendAttempts`; the setter clamps it to [1, 4] [disasm 2026.4.1: field +0x48, setter @0xA3E01F0] |
| `clientUseLegacyNetFormat` | bool | default false [disasm 2026.4.1: @0x282C7C4] |
| `clientMaxDatagrams` | int | Written to a static on `PhotonHandler` [disasm 2026.4.1] |
| `clientUseAck2` | bool | default true [disasm 2026.4.1] |
| `clientNet{In,Out,Dispatch}Thread*` | | Thread tuning; `clientNetDispatchThread` has a `"Mobile"` sibling key [disasm 2026.4.1] |
| `updateRateMsMaximum/Minimum/Normal/UdonManual` | int | Feed the `VRC.Core.Networking.NetworkUpdateRates` table; see the update-rate note after this table for the mapping, clamps and how they drive the Photon send rate [disasm 2026.4.1: @0x214FC64] |
| `useReliableUdpForVoice` | bool | |
| `voiceMaxPlaybackSourcesPC/Mobile` | int | |
| `websocketMaxFriendsRefreshDelay` | int | default 900 |
| `websocketQuickReconnectTime` | int | default 2 |
| `websocketReconnectMaxDelay` | int | default 2 |
| `minSupportedClientBuildNumber` | object | |
| `sdkUnityVersion` | string | |
| `whiteListedAssetUrls`, `imageHostUrlList`, `stringHostUrlList`, `urlList` | string[] | allowed hosts |
| `player-url-resolver-version`, `player-url-resolver-sha1` | string | youtube-dl version/hash for the video player |
| `constants.INSTANCE.POPULATION_BRACKETS` | object | |
| `disableEventStream`, `disableUdon`, `disableSteamNetworking`, ... | bool | feature flags |

**Update-rate mapping (confirmed).** The `updateRateMs*` fields populate a `VRC.Core.Networking.NetworkUpdateRates`
value with seven int fields. Each key is loaded with the field's own static value as its default
[disasm 2026.4.1: loader @0x214FC64, static ctor @0xB56A18C]:

| Key | Default (ms) | Static offset |
|---|---|---|
| `updateRateMsUdonManual` | 50 | 0x00 |
| `updateRateMsMinimum` | 50 | 0x04 |
| `updateRateMsNormal` | 200 | 0x08 |
| `updateRateMsDesktop` | the loaded `Normal` value (static 200) | 0x0C |
| `updateRateMsMobile` | 200 | 0x10 |
| `updateRateMsVR` | 50 | 0x14 |
| `updateRateMsMaximum` | 2000 | 0x18 |

Clamps applied on load:
`updateRateMsMaximum ∈ [200, 60000]`; `Minimum ∈ [0, Maximum]`; each of Normal/Desktop/Mobile/VR/UdonManual
`∈ [Minimum, Maximum]`; `maxQueuedCommands ∈ [20, 4096]`. The client then passes `1000 / UpdateRateMSMinimum`
to `PhotonNetwork.SendRate` and `SerializationRate` (so the default 50 ms minimum → **20 Hz**), logging
`"Can not set the OnSerialize rate higher than the overall SendRate"` if they disagree
[disasm 2026.4.1: @0x2FFC808, @0x2FFC92C]. This confirms the 20 Hz avatar-parameter rate reported in
client-behavior.md §3. **iOS build caveat:** these are the iOS 2026.4.1 defaults; a desktop build may ship
different numbers, and the live values come from `/config` regardless.

- `GET /time` returns a bare JSON string (not an object) holding the server time, UTC, no milliseconds, e.g. `"2021-08-20T12:38:42+00:00"` [confirmed: spec `responses/system/SystemTimeResponse.yaml`].
- `GET /health`, `GET /visits` (online user count) are unauthenticated utility endpoints [confirmed: operationIds in spec].

---

## 4. Joining an instance: API → Photon handoff

This section collects what public sources say. Everything here is about *what values* a client presents. The
Photon transport itself belongs in a separate doc.

1. Name-server custom auth. VRChat's Photon uses Photon Custom Authentication (`AuthType = Custom`) with two auth
   parameters: `token = <auth cookie value>` and `user = <userId>`.
   - An open-source Photon client (repo last committed 2020-06-26) sets `AuthValues.AuthType = Custom`, `AddAuthParameter("token", authCookie)`,
     and `AddAuthParameter("user", userID)` [uncertain/historical: https://github.com/pikkmin/PhotonAPI/blob/main/Examples/VRChat/ClientExtensions.cs, `SetAuthentication`].
   - The shoya-go API emulator (2022) implements the matching server side, `GET /photon/ns?token=..&user=..`. It validates the auth cookie,
     checks that it belongs to `user`, and returns `{"ResultCode":1}` on success, `2` on auth failure, and `3` for invalid params. That matches
     Photon's custom-auth webhook contract [uncertain: emulator, https://github.com/CyberFlameGO/shoya-go/blob/master/services/api/photon_routes.go].
   - Photon custom auth in general: the client adds parameters, Photon forwards them to the app's web service, and that service replies with a
     ResultCode and UserId [confirmed: https://doc.photonengine.com/realtime/current/connection-and-authentication/authentication/custom-authentication].
   - Historical app values (2020 or earlier): AppId `bf0942f7-9935-4192-b359-f092fa85bef1`, AppVersion `Release_2018_server_944_2.5`,
     nameserver `ns.exitgames.com` [uncertain/stale: pikkmin/PhotonAPI `Examples/VRChat/Program.cs`].
     **Current (2026-12-04 capture):** AppId is unchanged `bf0942f7-9935-4192-b359-f092fa85bef1`; Photon client
     library `5.1.17.0`; nameserver is now `ns.photonengine.io`/`ns-usw.photonengine.io` over **WSS** (not
     `ns.exitgames.com`, not UDP) [capture 2026-12-04, runtime-capture-2026-12-04.md]. The Photon `AppVersion`
     (op param 220) was `Release_1936_2.5` for client `2026.4.2p1-1954--Release`: the game server version
     (`X-GameServer-Version: Release_1936`) plus `_2.5` [capture 2026-12-06: vrchat-mitm-2026-12-06.md; the `_2.5`
     literal is in the 2026.4.1 client]. The number changes with server releases. `/config.photonNameserverOverrides` behaviour is now
     **confirmed client-side**: when the list is non-empty the client picks **one entry at random** as the
     nameserver host, otherwise it uses `ns.photonengine.io`; the chosen host then drives region pinging
     (`BestRegionCache`) [disasm 2026.4.1: @0x2880A44].
   - **Two distinct tokens** [capture 2026-12-04]: the custom-auth `token` param here is the VRChat `auth`
     **cookie** (`authcookie_<uuid>`), confirmed on the wire — *not* a JWT. The JWT is a separate **join**
     token carried in Photon `JoinRoom` op 226 param 248 (item 2). Earlier notes conflated the two.
2. Instance join token. Before joining a room, the client calls the API to get a signed join token:
   - The emulator models `GET /instances/{worldId}:{instanceId}/join` → `{"canModerateInstance": false, "token": "<JWT>", "version": 1}`.
     A comment says the official API always returns `canModerateInstance: false` [uncertain: https://github.com/CyberFlameGO/shoya-go/blob/master/services/api/instance_routes.go].
     The emulator's JWT claims are `joinId` (`join_<uuid>`), `userId`, `session`, `ip`, `platform`, `location`, `canModerateInstance`,
     `worldAuthorId`, `worldCapacity`, `worldName`, `worldTags`, `instanceOwnerId`, `aud: "VRChatNetworking"`, `iss: "VRChat"`, and `exp` = now + 1h
     [uncertain: emulator `models/instance.go`. This is shoya-go's guess, and the real token is opaque to the client].
   - A 2026 capture analysis reports that Photon `JoinRoom` (op 226) parameter `248` is a dict containing an `eyJ...` (JWT/JWE)
     string plus boolean flags, and that parameter `255` is the room name = the full location string, e.g. `wrld_...:26691~private(usr_...)~region(us)`
     [uncertain: https://github.com/Leetfs/VoxTrace/blob/main/docs/PHOTON.md, section "JoinRoom（226）"]. The same doc lists parameter `249` (user settings:
     `inVRMode`, `avatarEyeHeight`, `avatarHipHeight`, `groupOnNameplate`, `showSocialRank`, `useImpostorAsFallback`), `215` (small int), and `250` (bool).
   - The `/join` endpoint is not in vrchatapi/specification, and the spec has no `photon`/`token` join operation (grep done).
   - **Family confirmed [capture 2026-12-04]:** the join token comes from the **`/travel/{location}` API**, not
     `/instances/{loc}/join`. A `travel/{worldId}:{instanceId}~tags` path is present in the client heap (the full
     location descriptor is the path param). The sequence is `POST /travel/{loc}/request` then
     `GET /travel/{loc}/token` → a JWE for Photon room property key 2.
     - **Sub-path spelling now CONFIRMED by live MITM capture [2026-12-06]:** it is exactly
       `POST /api/1/travel/{location}/request` (`Content-Length: 0` → `200 {"success":{…}}`) followed by
       `GET /api/1/travel/{location}/token` (`Content-Length: 0` → `200`, gzip JSON = the token). Preceded by
       `POST /api/1/instances` when the client creates the instance. `{location}` is the full
       `wrld_…:<n>~<tags>~region(..)` descriptor, URL-encoded. The cert pin was defeated to capture this —
       see `vrchat-mitm-2026-12-06.md` (supersedes the "MITM impossible" note).
     - **Refresh cadence (confirmed client-side).** A third sub-route, `POST travel/{location}/refresh`, is
       driven by a coroutine that runs every **30 s** while a current location exists. On a failed refresh
       (logs `"Could not refresh room because: "`) it retries on an exponential backoff starting at 1 s and
       doubling while under 30 s (1, 2, 4, 8, 16, 32), resetting to the 30 s steady cadence on success
       [disasm 2026.4.1: refresh coroutine @0x1902B74, backoff @0x18A51EC, reset @0x18A5354]. The `request`
       and `token` calls carry an optional `?shortName=` query [disasm 2026.4.1: @0x1906300, @0x18B0AB4;
       `token` reads back `version`, `token`, `shortName`]. This refresh loop is how the client keeps its
       presence/location alive (see §3.1); there is no `PUT /visits`/`/joins` literal in the 2026.4.1 build.
3. Room name = location string (`worldId:instanceId`) [uncertain, but corroborated by VoxTrace param 255 and by
   pikkmin `JoinRoom(RoomID)` using it as `RoomName`]. The Photon region comes from `~region(..)`/`Instance.photonRegion`.
4. The emulator (`/photon/validateJoin?jwt=..&roomId=..`) has the Photon plugin validate the join token against the room and
   return user properties (`user`, `avatarDict`, `favatarDict`, `ip`, `time`, `valid`, plus `worldCapacity/worldAuthor/instanceCreator` on create)
   [uncertain: emulator]. That is server-side and is listed here only to explain what the token is for.

Search terms that came up empty in public code: `getPhotonToken`, `/auth/photon` (GitHub code search, 2026-11-21).

---

## 5. Pipeline WebSocket (realtime events)

### 5.1 Connect

```
wss://pipeline.vrchat.cloud/?authToken=authcookie_<uuid>
```
- Query param `authToken` = the `auth` cookie value. The connection is receive-only, and sending is undefined behavior. Multiple concurrent connections
  all receive the same messages. A proper User-Agent is required [confirmed: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/websocket.mdx].
- The official JS SDK uses `searchParams.set("authToken", token)` [confirmed: https://github.com/vrchatapi/vrchatapi-javascript/blob/main/src/websocket.ts].
- VRCX instead gets the token from `GET /auth` → `token` and connects with `?auth=<token>` [confirmed: VRCX `src/services/websocket.js` line ~75].
  Both names are in shipping use, by the SDKs and by VRCX, so the server accepts both [uncertain: from that use, not tested here]. Prefer `authToken` (documented).
- The server closes the socket with an error frame if the token's IP differs from the IP that obtained it [confirmed: websocket.mdx].
- Reconnect: VRCX waits 5 s after close. Close codes 1000/1001 count as graceful. After an unexpected close it refetches notifications and
  friends [confirmed: VRCX websocket.js].
- Reconnect timing in the **official client** (confirmed from the iOS 2026.4.1 pipeline code, `Transmtn`/`WebTransMtn`):
  the `/config` websocket values are in **seconds**. On a reconnect the client first waits a random
  `0 .. max(1000, websocketReconnectMaxDelay × 1000)` ms (client default `websocketReconnectMaxDelay = 2`)
  [disasm 2026.4.1]. `websocketQuickReconnectTime` (client default 5 s) is a window during which friends data is
  **not** refetched after a reconnect [disasm 2026.4.1: @0x1DAB9AC]. `websocketMaxFriendsRefreshDelay`
  (client default 300 s) bounds a friends refetch scheduled after a random `4 .. max(5, N)` s. A failed *initial*
  connect backs off `min(previousDelay + attempt × 1000, 100000)` ms; the connect timeout is 10 s
  [disasm 2026.4.1: @0x29523FC].
- VRCX drops a frame identical to the previous one ("pls no spam"), which suggests the server sometimes sends duplicates [confirmed: VRCX websocket.js].
- Ping/keepalive: the official C# realtime wrapper sends a text frame every 30 s (first after 30 s) built from
  `HeartbeatMessage { Type = "heartbeat", Connected = true, Nonce = Guid.NewGuid().ToString() }`, serialized with
  `JsonSerializer.Serialize(heartbeat)` and no visible naming options, i.e. likely `{"Type":"heartbeat","Connected":true,"Nonce":"<guid>"}`
  [confirmed as SDK behaviour: https://github.com/vrchatapi/vrchatapi-csharp/blob/main/wrapper/VRChat.API.Realtime/VRChatRealtimeClient.cs
  (`SetupHeartbeatTimer`, `SendHeartbeatAsync`, rev `04e682bc`), `wrapper/VRChat.API.Realtime/Messages/HeartbeatMessage.cs`]. This contradicts
  websocket.mdx ("receive-only, sending is undefined behavior"); whether the server reads it, and the exact key casing it expects, is [uncertain].
  VRCX and the JS SDK send nothing; rely on WebSocket-level ping/pong plus reconnect.
  The C# wrapper builds its URL as `<EndpointURL minus trailing '/'>/?authToken=<AuthToken>` [confirmed: same file, line ~420].
- **The official game client sends no application heartbeat on the pipeline** (confirmed, iOS 2026.4.1). The `Transmtn`
  pipeline code has no outbound heartbeat frame; instead it *monitors server pings* and declares the socket stale on
  silence. Constants: `PingIntervalSeconds = 15`, `MissedPingAllowance = 3`, `MinStaleThresholdSeconds = 30`; the stale
  threshold is `max(30, 3 × observed interval)`, falling back to 45 s if no ping has been seen; the check runs once a
  second starting 30 s after connect [disasm 2026.4.1: @0xECDDCBC, @0x29233C0]. A half-open reconnect requires ≥3 pings
  first, applies 0–15 s jitter, and uses a cooldown of `min(60 × n, 600)` s that clears after 600 s of stable
  connection [disasm 2026.4.1: @0x2921B84]. So the game client, unlike the C# SDK, relies on server→client pings, not a
  `heartbeat` text frame. The client sends the session token as the cookie `authToken` on connect [disasm 2026.4.1].

### 5.2 Frame format (double-encoded JSON)

Each text frame is a JSON object `{ "type": <string>, "content": <string> }`. `content` is itself a JSON document serialized to a
string, so you parse it a second time. The exceptions are `see-notification` and `hide-notification`, whose `content` is a bare notification ID,
and `clear-notification`, which has no content [confirmed: websocket.mdx; spec `schemas/Websocket*Encoded.yaml` use
`contentMediaType: application/json` and `x-vrchat-double-encoding-type`].

Error frames: `{ "err": <string>, ...extra }`, for example
`{"err":"authToken doesn't correspond with an active session","authToken":"{authToken}","ip":"{ipAddress}"}` or `{"err":"Error finding user {userId}"}`
[confirmed: websocket.mdx; spec `schemas/WebsocketMessageError.yaml`].

Example frame, a byte-exact rendering of the documented `friend-offline` shape with the zero UUID (constructed, not captured):
```text
{"type":"friend-offline","content":"{\"userId\":\"usr_00000000-0000-0000-0000-000000000000\",\"platform\":\"\"}"}
```
After the second parse: `{"userId":"usr_00000000-0000-0000-0000-000000000000","platform":""}`.

Robust decode (matches VRCX): `outer = parse(frame)`. If `outer.err` is present, it is an error frame. Otherwise, if `content` is a string, try
`parse(content)`. If that fails, keep the raw string (that covers the see/hide cases).

### 5.3 Message types

Discriminator list from spec `schemas/WebsocketMessage.yaml` [confirmed], with content fields from the spec and websocket.mdx [confirmed]:

| type | content (after decode) |
|---|---|
| `friend-online` | `userId`, `platform`, `location`, `canRequestInvite`, `user` (User). `world` is empty on orange/red status or in private worlds |
| `friend-active` | `userid` (sic, lowercase in websocket.mdx; spec `WebsocketFriendActive.yaml` says `userId`, all three fields required; accept both), `platform` (`"web"`), `user` |
| `friend-offline` | `userId`, `platform` (`""`) |
| `friend-location` | `userId`, `location`, `travelingToLocation`, `worldId` (`"private"` when hidden), `canRequestInvite`, `user`. All required in spec |
| `friend-update` | `userId`, `user` |
| `friend-add` | `userId`, `user` |
| `friend-delete` | `userId` |
| `user-update` | `userId`, `user` (a reduced object: `bio`, `currentAvatar`, `currentAvatarImageUrl`, `currentAvatarThumbnailImageUrl`, `displayName`, `fallbackAvatar`, `id`, `profilePicOverride`, `status`, `statusDescription`, `tags`, `userIcon`, `username`) |
| `user-location` | `userId`, `user`, `location`, `instance` (location without the worldId), `travelingToLocation` |
| `user-badge-assigned` / `user-badge-unassigned` | `badge` / `badgeId` |
| `notification` | Notification object (`id`, `type`, `senderUserId`, `details`...). Detail schemas: invite, inviteResponse, requestInvite, requestInviteResponse, boop, voteToKick (spec `WebsocketNotificationDetail*`) |
| `response-notification` | `notificationId`, `receiverId`, `responseId` |
| `see-notification` / `hide-notification` | bare `not_...` ID string |
| `clear-notification` | (none) |
| `notification-v2` | NotificationV2 (`id`, `version: 2`, `type`, `category`, `isSystem`, `ignoreDND`, `senderUserId`, `receiverUserId`, `title`, `message`, `link`, `responses[]`, `expiresAt`, `expiryAfterSeen`, `requireSeen`, `seen`, `canDelete`, `createdAt`, `updatedAt`...) |
| `notification-v2-update` | `id`, `version`, `updates{}` |
| `notification-v2-delete` | `ids[]`, `version` |
| `group-joined` / `group-left` | `groupId` |
| `group-member-updated` | `member` (GroupLimitedMember) |
| `group-role-updated` | `role` (GroupRole) |
| `instance-queue-joined` | `instanceLocation`, `position` |
| `instance-queue-ready` | `instanceLocation`, `expiry` (datetime) |
| `instance-closed` | `instanceLocation` (req). VRCX notes worldName/groupName/hardClose as TODO |
| `content-refresh` | `contentType`, `fileId`, `itemId`, `itemType`, `actionType` |
| `modified-image-update` | `fileId`, `pixelSize`, `versionNumber`, `needsProcessing` |
| `economy-update` | docs: `dirtyPurchases`. VRCX reads `walletBalance` |

Observed in VRCX but not in the spec discriminator [confirmed as handled: VRCX websocket.js]:
`instance-queue-position` (`instanceLocation`, `position`, `queueSize`) and `instance-queue-left` (`instanceLocation`).
VRCX also deletes `content.user.state` before using the `user` object [confirmed: VRCX websocket.js].

#### 5.3.1 Message types the official client handles (decomp)

The iOS 2026.4.1 pipeline (`Transmtn.Api` constructor) registers handlers for exactly these `type` strings; an
unregistered type is logged as `"Unprocessable message type: "` and dropped [disasm 2026.4.1: @0xECC767C]:

```text
user-update  user-location  friend-location  friend-online  friend-active  friend-offline
friend-update  friend-add  friend-delete  user  friend  group-joined  group-left
group-member-updated  group-role-updated  instance-queue-joined  instance-queue-ready
instance-queue-position  instance-closed  content-refresh  inventory-share  notification
notification-v2  notification-v2-update  notification-v2-delete  see-notification
hide-notification  seeNotification  hideNotification  economy-update  challenge-update
challenges-complete
```

Differences from the §5.3 table and the VRCX set:
- Registered but **not** in the spec discriminator: `user`, `friend`, `inventory-share`, `challenge-update`,
  `challenges-complete`, and camelCase `seeNotification`/`hideNotification` (alongside the hyphenated forms).
  `instance-queue-position` (seen in VRCX) **is** registered here.
- In the spec table but **not** registered by this client build: `user-badge-assigned`/`user-badge-unassigned`,
  `response-notification`, `clear-notification`, `modified-image-update`, and `instance-queue-left`.
- Selected content fields seen in the handlers: `inventory-share` → `fromUserId`, `itemId`, `fromDisplayName`,
  `cloneToken`; `economy-update` → `walletBalance`, `dirtyPurchases`, `purchaseToken`, `isGift`, `giftBuyerId`,
  `giftListingId` (this confirms VRCX's `walletBalance` read); the queue events → `instanceLocation`, `position`,
  `queueSize`, `expiry`; `content-refresh` → `contentType` plus either `itemType`/`itemId`/`actionType` or
  `fileId`/`actionType` [disasm 2026.4.1: route registration @0xECC767C].

Enumerations [confirmed: websocket.mdx]:
- platform: `""`, `standalonewindows`, `android`, `web`, others possible (e.g. `ios`).
- contentRefresh.contentType: `gallery, icon, emoji, print, prints, sticker, inventory, avatar, world`. actionType: `created, deleted, add, delete`.

---

## 6. Suggested minimal client sequence

Derived, not taken from one source; each step cites the sections above.

1. `GET /config` (no auth): cache `clientApiKey`, `photon*`, world IDs, and `whiteListedAssetUrls` (section 3.7).
2. `GET /auth/user` with the saved `auth`/`twoFactorAuth` cookies. On 401, retry with Basic auth. If the response has `requiresTwoFactorAuth`, POST to the matching verify endpoint, then `GET /auth/user` again (section 2).
3. Connect to the pipeline with `authToken` = the auth cookie (section 5).
4. Resolve the target: `GET /instances/{worldId}:{instanceId}` → `photonRegion`, `capacity`, `world`. `GET /worlds/{worldId}` → `unityPackages` for the platform → download `assetUrl` with the cookie (section 3).
5. Get the join token: `POST /travel/{location}/request` then `GET /travel/{location}/token` (§4), connect to the Photon nameserver with custom auth `token`/`user`, and join the room named by the location string. While in the world, keep the registration alive with `POST /travel/{location}/refresh` every 30 s (§4).

---

## 7. Gaps / TODO

- `photonPublicKeys` feeds `VRCCertificatePolicy` (§3.7). Its exact certificate check is not described here.
- `GET /file/{id}/{v}/file` for a bundle: the redirect target host, any signed query on it, and the response
  content type (§3.6). Client logs, the client's HTTP cache (empty) and public docs were checked. One response header dump
  would settle it.
- `worldSignature`: the layout of its 37 bytes, and whether it supplies the Udon verification key (§3.3).
- Numeric rate limits. None are published; the only measurement is in §2.5. `Retry-After` is sent as `0` and is no help (§1.5).
- ~~Client-derived vs web-derived token limits.~~ **Answered 2026-12-18** (`token-capability-probe-2026-12-18.md`): the auth gate is the `User-Agent` alone (not build headers / `X-MacAddress`); the only capability difference is `/auth/user/eos/token` (client-only); rate limits are a single shared account/IP bucket, not per class. Still open: concurrent-**session** caps per class (untested), and whether the `/travel` join family differs by class (needs a live instance target).
- Whether the pipeline server needs/reads the C# SDK's `heartbeat` frame. The **game client** sends no application
  heartbeat and instead monitors server→client pings (§5.1); the websocket reconnect values in `/config` are in
  **seconds** (§5.1, resolved).
- Which endpoints *require* the build-identity headers. The token-class gate does **not** (it keys on the `User-Agent` only — §2.5); but `/travel/*` is documented to reject requests lacking `X-Platform` / `X-Client-Version` ("Invalid platform", "client too old" — §4). A full map of which endpoints enforce the build headers is untested.
- How presence/location is written by the official client: **resolved client-side** — the `/travel` family plus its
  30 s `refresh` loop (§3.1, §4), not a `PUT /visits`/`/joins`. The exact server-side mapping onto CurrentUser
  `location`/`presence` is not visible from the client.
- No captured HTTP or WebSocket hex dumps were found in public sources. The vectors in this doc are spec examples or constructed values.

## 8. Test vectors

Basic auth header value. These are computed by applying the spec formula `base64(urlencode(u):urlencode(p))` with JS `encodeURIComponent` semantics, so they are derived, not taken from a source:

| username | password | pre-base64 | `Authorization` |
|---|---|---|---|
| `alice` | `hunter2` | `alice:hunter2` | `Basic YWxpY2U6aHVudGVyMg==` |
| `user@example.com` | `p@ss:w0rd` | `user%40example.com:p%40ss%3Aw0rd` | `Basic dXNlciU0MGV4YW1wbGUuY29tOnAlNDBzcyUzQXcwcmQ=` |

Hex of the second pre-base64 string (ASCII):
```text
75 73 65 72 25 34 30 65 78 61 6d 70 6c 65 2e 63 6f 6d 3a 70 25 34 30 73 73 25 33 41 77 30 72 64
```

Cookie examples (spec): `auth=authcookie_00000000-0000-0000-0000-000000000000`. The `twoFactorAuth` value has three `.`-separated segments (spec placeholder: 36, 246 and 43 `x` characters).
Location strings and file URLs: see sections 3.5.1 and 3.6.
2FA-required body, built from the schema (no literal example exists in the spec): `{"requiresTwoFactorAuth":["totp","otp"]}`, or `{"requiresTwoFactorAuth":["emailOtp"]}`.

---

## 9. Operations not in the published spec

The published spec (`docs/openapi.yaml`, release 1.24.0, 336 operations) is built from the
`vrchatapi/specification` source (HEAD 354 operations) with redocly decorators `remove-x-internal` and
`vrchat/remove-x-deleted`. These 18 operationIds exist upstream but are deliberately filtered out, so they are
**not** added to `docs/openapi.yaml`. Reason per operation [confirmed: source tree + release build config,
cross-checked against the decorator tags; counts 336 + 7 internal + 9 deleted + 2 unreleased = 354]:

| operationId | Method / path | Why withheld |
|---|---|---|
| `createPermission` | POST `/permissions` | `x-internal` (admin-only) |
| `deletePermission` | DELETE `/permissions/{permissionId}` | `x-internal` |
| `updatePermission` | PUT `/permissions/{permissionId}` | `x-internal` |
| `getPermissions` | GET `/permissions` | `x-internal` |
| `getAdminTransaction` | GET `/admin/transactions/{transactionId}` | `x-internal` (also deprecated) |
| `getAdminTransactions` | GET `/admin/transactions` | `x-internal` |
| `searchActiveUsers` | GET `/users/active` | `x-internal` (deprecated) |
| `getBalanceEarnings` | (economy) | `x-deleted` 2026-07-31 |
| `getTiliaStatus` | (economy) | `x-deleted` 2026-07-31 |
| `getTiliaTos` | (economy) | `x-deleted` 2026-07-31 |
| `getSellerEligibility` | (economy) | `x-deleted` 2026-08-08 |
| `updateTiliaTos` | (economy) | `x-deleted` 2026-08-08 |
| `getUserCreditsEligible` | (economy) | `x-deleted` 2026-08-08 |
| `getPropPublishStatus` | (props) | `x-deleted` 2026-08-08 |
| `publishProp` | (props) | `x-deleted` 2026-08-08 |
| `unpublishProp` | (props) | `x-deleted` 2026-08-08 |
| `getLicenses` | GET `/licenses` | Unreleased: added to source HEAD **after** 1.24.0 was tagged |
| `getWorldFeedback` | GET `/worlds/{worldId}/{versionId}/feedback` | Unreleased: added after 1.24.0 |

(`approveGroupGalleryImage`, PUT `/groups/{groupId}/galleries/{groupGalleryId}/images/{groupGalleryImageId}`, is
commented out in the source and is in neither count.) None of these should be hand-added to the published spec:
the internal and deleted ones are intentionally filtered, and the unreleased pair will arrive in a future release
through normal regeneration.

## 10. Endpoints the game client uses

Path literals read from the iOS 2026.4.1 client binary (`ApiModel`/`API` call sites and path-building methods).
This is the client's view: it shows which REST paths the game actually calls, and which of them are **absent from
the community spec**. Paths are given as the client builds them (relative to `/api/1`). "In spec" means a matching
operation exists in the published spec. Build caveat: iOS 2026.4.1; a desktop build may add or drop some.

Used by the client **and absent from the published spec**:

| Method / path (client-built) | Caller (disasm RVA) | Note |
|---|---|---|
| POST `auth/user/moderations/contest` | `ApiModeration.ContestModeration` @0xEA7CCD4 | contest a moderation |
| GET `auth/user/moderations` | `LocalFetchAll` @0xEA7CA24 | |
| POST `auth/user/moderations/…` | `SafetyCenterService.SubmitAppeal` @0xEB28CF8 | appeal |
| GET `auth/user/playermoderated` | `FetchAllAgainstMe` @0xEA7F764 | mods against me |
| PUT `auth/user/mergeToken` | `API.GenerateMergeCode` @0xEA0406C | account merge |
| `auth/discord/v2/*`, `auth/google/v3/*`, `auth/steam/callback`, `auth/stepupauth/` | `APIUser`, `VerifyStepUpAuthCode` | third-party login/link/unlink; step-up auth |
| POST `economy/gift/check` | @0xEA86720 | |
| POST `economy/productPurchaseStatus` | @0xEA86FC0 | |
| POST `economy/subscription/cancel` | @0xEA8BAF4, @0xEA8C09C | info + cancel |
| GET `economy/transactions/` | @0xEA991CC | |
| GET `groups/discover` | @0xEB22F74 | |
| GET `groups/short/{code}` | @0xEAF3390 | |
| PUT `groups/{id}/member/post/{…}` | `SetLastPostReadAt` @0xEAF7A54 | |
| POST `instances/publicsByPopulation` | @0xEB2655C | |
| POST / DELETE `instances/{loc}/queue` | `APIQueue` @0xEA8DF04 / @0xEA8E368 | join/leave instance queue |
| POST `instances/{loc}/announce` | @0xEAEDC70 | `title`, `message`, `imageId`, `imageVersion` |
| POST `inventory/cloning/use` | @0xEA3779C | `token` |
| PUT `inventory/global/seen` | @0xEB27A88 | |
| GET `leaderboard/{current,previous}`, GET/POST `leaderboard/anonymize` | @0xEA39500, @0xEA38CA0, @0xEA3A5C0 | |
| GET `licenses` | @0xEA3C0C8 | `licenseHolderId`, `forId`, `forType`, `forAction`, `isActive`; matches the unreleased `getLicenses` (§9) |
| POST `moderations` / DELETE `moderations/{id}` | @0xEA7C278 / @0xEA7C828 | via `ApiModel` |
| POST `promo/{…}/redeem` | @0xEAAAA4C | |
| GET `profile/{id}/groupsAndWorlds` | @0xEB2A40C | |
| GET `users/{id}/platforms` | @0xEABE1FC | |
| POST `travel/{loc}/request`, GET `travel/{loc}/token`, POST `travel/{loc}/refresh` | @0x1906300, @0x18B0AB4, @0x1902B74 | instance join-token family (§4) |
| GET `analysis/{file}/{version}/{standard\|security}` | @0x27D1604 | content-analysis gate (§3.3) |
| GET `worlds/for-you`, `user/{id}/economy/eligibility/credits`, `user/gift/drop/activate` | (various) | |

Used by the client **and present in the published spec** (confirmed call sites, not exhaustive): `config`, `time`,
`auth`, `auth/register`, `auth/user` (+ `accountStanding`, `avatarmoderations`, `friends`,
`interestsAndPreferences`, `notifications`, `playermoderations`, `subscription`), `auth/twofactorauth/*`,
`avatars` (+ `favorites`, `{id}/select`, `{id}/selectFallback`), `economy/{licenses/active, purchases, store}`,
`favorites`, `file`, `files`, `groups` (+ `join`, `leave`, `members`, `roles`, `galleries`, `posts`), `infoPush`,
`instances` (+ `{loc}/shortName`), `inventory`, `invite/*`, `requestInvite/*`, `logout`, `notifications`, `prints`,
`products`, `profile`, `users`, `users/{id}/{groups, clientConfig, persist, tutorial}`, `worlds` (+ `active`,
`favorites`, `recent`). No `visits` or `joins` path literal exists in this build (see §3.1). Sensitive endpoints
(EOS, attestation, admin-file tooling) are intentionally **not** detailed here.

---

## Sources

- VRChat API OpenAPI spec (community): https://github.com/vrchatapi/specification (rev `6542f51e`)
  - https://github.com/vrchatapi/specification/blob/main/openapi/openapi.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/description.md
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/securitySchemes.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/authentication.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/instances.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/files.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/paths/miscellaneous.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/APIConfig.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/UnityPackage.yaml
  - https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/WebsocketMessage.yaml
- Docs site source (vrchat.community): https://github.com/vrchatapi/vrchat.community (rev `9f7fe20b`)
  - Instances guide: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/instances.mdx
  - Websocket guide: https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/websocket.mdx
  - FAQ (rate limits): https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/faq.mdx
  - Short links (UA example): https://github.com/vrchatapi/vrchat.community/blob/main/content/docs/(guides)/shortlinks.mdx
- Official community SDKs: https://github.com/vrchatapi/vrchatapi-javascript/blob/main/src/websocket.ts ,
  https://github.com/vrchatapi/vrchatapi-csharp/blob/main/wrapper/VRChat.API.Realtime/VRChatRealtimeConfiguration.cs ,
  https://github.com/vrchatapi/vrchatapi-rust
- VRCX (rev `e819c4e4`): https://github.com/vrcx-team/VRCX
  - https://github.com/vrcx-team/VRCX/blob/master/src/stores/auth.js
  - https://github.com/vrcx-team/VRCX/blob/master/src/api/auth.ts
  - https://github.com/vrcx-team/VRCX/blob/master/src/services/websocket.js
  - https://github.com/vrcx-team/VRCX/blob/master/src/services/request.js
  - https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/locationParser.js
  - https://github.com/vrcx-team/VRCX/blob/master/Dotnet/LogWatcher.cs
- shoya-go API emulator (2022, uncertain fidelity): https://github.com/CyberFlameGO/shoya-go (mirror of https://gitlab.com/george/shoya-go)
  - https://github.com/CyberFlameGO/shoya-go/blob/master/services/api/photon_routes.go
  - https://github.com/CyberFlameGO/shoya-go/blob/master/services/api/instance_routes.go
  - https://github.com/CyberFlameGO/shoya-go/blob/master/models/instance.go
  - https://github.com/CyberFlameGO/shoya-go/blob/master/models/photon.go
- Historical Photon client (last commit 2020-06-26, stale): https://github.com/pikkmin/PhotonAPI/tree/main/Examples/VRChat
- VoxTrace Photon capture notes (2026): https://github.com/Leetfs/VoxTrace/blob/main/docs/PHOTON.md
- VRChat Photon community docs: https://github.com/vrchatphoton/vrchatphoton.github.io
- Photon custom authentication (vendor docs): https://doc.photonengine.com/realtime/current/connection-and-authentication/authentication/custom-authentication
- Official C# realtime client (heartbeat): https://github.com/vrchatapi/vrchatapi-csharp/blob/main/wrapper/VRChat.API.Realtime/VRChatRealtimeClient.cs ,
  https://github.com/vrchatapi/vrchatapi-csharp/blob/main/wrapper/VRChat.API.Realtime/Messages/HeartbeatMessage.cs
- VRCX instance-tag tests: https://github.com/vrcx-team/VRCX/blob/master/src/shared/utils/__tests__/instance.test.js
- Client binary: VRChat iOS **2026.4.1** (bundle `2026.4.10100`, arm64 IL2CPP). Cited as `[disasm 2026.4.1: … @0xRVA]`
  for disassembled method bodies and `[decomp 2026.4.1: <type>]` for recovered type/offset/const facts. Used for
  §1.5, §3.1, §3.3, §3.6, §3.7, §4, §5.1, §5.3.1, §10. Method bodies were read with a disassembler; type layouts and
  constants from the IL2CPP metadata. No traffic was sent and the game was not launched.

---

## Verification notes

Independent re-check on 2026-11-21 against local shallow clones of vrchatapi/specification @ `6542f51`, vrchatapi/vrchat.community @ `9f7fe20`,
vrcx-team/VRCX @ `e819c4e`, plus `gh api` reads of vrchatapi-javascript (`src/websocket.ts` @ `c6f67945`), vrchatapi-csharp (realtime wrapper @ `04e682bc`),
CyberFlameGO/shoya-go (last commit 2022-06-30), pikkmin/PhotonAPI (last commit 2020-06-26), Leetfs/VoxTrace `docs/PHOTON.md` (@ `2d12ea60`, 2026-10-24).
No traffic was sent to VRChat or Photon.

Re-checked and found correct (no change): base URL; OpenAPI `3.2.1` / `info.version 1.22.0`; User-Agent rule and docs example; `X-Platform`/`X-Store`
semantics and `TutorialKey` format; security schemes (`auth`, `twoFactorAuth`, basic); `/auth/user` security alternatives, session-limit text and the
`base64(urlencode(username):urlencode(password))` rule; VRCX `btoa(encodeURIComponent...)` at `src/stores/auth.js:787` and emailOtp-first priority
(`auth.js:819`); `RequiresTwoFactorAuth`/`TwoFactorAuthType` enum; the three verify paths, `{code}` bodies, `Verify2FAResult`/`Verify2FAEmailCodeResult`;
cookie examples; `Error`/`Response`/`Success` envelopes, `"Missing Credentials"` quoting, `waf_code 15028`; VRCX string-error handling (`request.js:213-214`);
both dedicated 429 response files; FAQ rate-limit text; paging `n` 1..100 default 60; every operationId and path in sections 3.2-3.6; ID examples; `Region`,
`CreateInstanceRequestRegion`, `InstanceType`, `ReleaseStatus`, `FileStatus`, `FileDataType`, `PerformanceRatings`, `UnityPackageScanStatus` enums;
`UnityPackage` fields/examples; `World.instances` tuple shape and "empty when unauthenticated" notes; `getInstance` "null" note; `InstanceShortNameResponse`
examples; `CreateInstanceRequest` required fields; `FileVersion`/`FileData` fields; `/config` field types and defaults (18432, 7168, 30000, 15, 1, 900, 2, 2)
and the "decoy properties" text; instance-ID ordering, fragment table, region hosts, sentinels; VRCX parser behaviour; all VRCX builder vectors;
VRCX `/image/<id>/<v>/<size>` rewrite tests; websocket URL, receive-only text, IP-mismatch and outage error frames; `WebsocketMessage` discriminator
list (29 types) and content fields; VRCX `?auth=` with `GET /auth` token, 5 s reconnect, 1000/1001 graceful, duplicate-frame drop,
`delete content.user.state`, `instance-queue-position`/`-left`, `walletBalance`; JS SDK `authToken` param; shoya-go `/photon/ns` ResultCodes 1/2/3, `/join`
response and JWT claims (`aud VRChatNetworking`, `iss VRChat`, exp +1h); pikkmin `AuthType=Custom` + `token`/`user` params, AppId/AppVersion/nameserver;
VoxTrace op 226 params 255/248/249/215/250 (VoxTrace calls the 248 string a JWE); both Basic-auth test vectors and the hex dump (recomputed with
`base64`/`od` and Node `encodeURIComponent`).

Changed:
1. Section 3.3: the doc claimed `maxAssetVersion`/`minAssetVersion` are spec world-search parameters. They are not. Only `GET /avatars` lists them,
   inline in `paths/avatars.yaml`. Added `noplatform` and the `releaseStatus` default, and marked server support for asset-version filters on worlds [uncertain].
2. Section 3.3 UnityPackage table: "`assetUrlObject` always `{}`" overstated the source. Reworded: the spec gives only an example `{}`, and "always empty" is said of `Avatar.assetUrlObject`.
3. Section 3.5.1: the VRCX vector source path was wrong (no `__tests__` under `NewInstanceDialog`). The tests are in
   `src/shared/utils/__tests__/instance.test.js`. Added two edge cases from the same file and the parser-test file.
4. Section 2.3: resolved the device-code TODO from the spec: `DeviceCode` schema and example, `checkDeviceCode` request and response, the approve endpoint, and the `Set-Cookie` example.
5. Section 2.2 / 8: added the spec's `twoFactorAuth` placeholder segment lengths (36.246.43).
6. Section 3.7: added the `/time` example and format note.
7. Section 4 and Sources: pikkmin/PhotonAPI is dated 2020 (last commit 2020-06-26), not 2021. Corrected all mentions.
8. Section 5.3: `friend-active` uses `userid` in websocket.mdx but `userId` in spec `WebsocketFriendActive.yaml`. Noted both.
9. Section 5.1: resolved part of the keepalive TODO. The official C# wrapper sends a `heartbeat` text frame every 30 s. This conflicts with the docs'
   "receive-only" statement, so server-side use is [uncertain].

The items still open are listed in section 7.
Two spec paths not covered by the doc that may matter later: `GET /users/{userId}/clientConfig` ("client settings VRChat stores against a user") and `/auth/verifyLoginPlace`.
