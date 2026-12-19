# Authentication

Authentication Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth` { #op-get-auth }

**Verify Auth Token**  
`operationId: verifyAuthToken` · auth: auth cookie · ✅ **capture-confirmed**

Verify whether the currently provided Auth Token is valid.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns wether a provided auth token is valid or not. | [`VerifyAuthTokenResult`](schemas/v-z.md#schema-verifyauthtokenresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/confirmEmail` { #op-get-auth-confirmemail }

**Confirm Email**  
`operationId: confirmEmail` · auth: None (public)

Confirms the email address for a user

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Target user for which to verify email. |
| `verify_email` | string | ✓ | Token to verify email. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `302` |  | — |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/device/approve` { #op-post-auth-device-approve }

**Approve Device Code**  
`operationId: approveDeviceAuth` · auth: auth cookie · ✅ **capture-confirmed**

Approves a device code from `createDeviceCode`, logging the device that created it in as the current user.

*Request body* (`application/json`) (required) — [`DeviceAuthApproveRequest`](schemas/d-f.md#schema-deviceauthapproverequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `userCode` | string | ✓ | The `userCode` of the device code to approve. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The device code is approved, and the device that created it can now log in with `checkDeviceCode`. | [`DeviceAuthApproveResponse`](schemas/d-f.md#schema-deviceauthapproveresponse) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when no unexpired device code has this `userCode`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/device/code` { #op-post-auth-device-code }

**Create Device Code**  
`operationId: createDeviceCode` · auth: None *or* auth cookie · ✅ **capture-confirmed**

Creates a code that logs this device in once a logged-in user approves it with `approveDeviceAuth`. `checkDeviceCode` returns the user and sets the `auth` cookie once it is approved.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a new device code. | [`DeviceCode`](schemas/d-f.md#schema-devicecode) |

---
### <span class="http-method http-get">GET</span> `/auth/device/info` { #op-get-auth-device-info }

**Get Device Code Info**  
`operationId: getDeviceAuthInfo` · auth: auth cookie

Returns where a device code was created, for the person about to approve it with `approveDeviceAuth`.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userCode` | string | ✓ | The `userCode` of a device code. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns where the device code was created. | [`DeviceAuthInfo`](schemas/d-f.md#schema-deviceauthinfo) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when no unexpired device code has this `userCode`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/device/status` { #op-post-auth-device-status }

**Check Device Code**  
`operationId: checkDeviceCode` · auth: None (public) · ✅ **capture-confirmed**

Returns whether a device code from `createDeviceCode` has been approved. Once it is, the response logs this device in as the user who approved it.

*Request body* (`application/json`) (required) — [`CheckDeviceCodeRequest`](schemas/a-c.md#schema-checkdevicecoderequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `deviceCode` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns whether the device code has been approved. | [`DeviceCodeStatus`](schemas/d-f.md#schema-devicecodestatus) |
| `400` | Error response when the device code is missing, not a string, unknown or expired. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/exists` { #op-get-auth-exists }

**Check User Exists**  
`operationId: checkUserExists` · auth: None *or* auth cookie

Checks if a user by a given `username`, `displayName` or `email` exist. This is used during registration to check if a username has already been taken, during change of displayName to check if a displayName is available, and during change of email to check if the email is already used. In the later two cases the `excludeUserId` is used to exclude oneself, otherwise the result would always be true. It is **REQUIRED** to include **AT LEAST** `username`, `displayName` **or** `email` query parameter. Although they can be combined - in addition with `excludeUserId` (generally to exclude yourself) -…

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `email` | string |  | Filter by email. |
| `displayName` | string |  | Filter by displayName. |
| `username` | string |  | Filter by Username. |
| `excludeUserId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Exclude by UserID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a response if a user exists or not. | [`UserExists`](schemas/s-u.md#schema-userexists) |
| `400` | Error response when missing at least 1 of the required parameters. | [`Error`](schemas/d-f.md#schema-error) |
| `429` | Error response when checking for users faster than the caller is allowed to. Carries no body. | — |

---
### <span class="http-method http-put">PUT</span> `/auth/password` { #op-put-auth-password }

**Reset Password**  
`operationId: resetPassword` · auth: None (public)

Sends a password recovery email.

*Request body* (`application/json`) (required) — [`ResetPasswordRequest`](schemas/p-r.md#schema-resetpasswordrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `email` | string | ✓ | The address to send the password recovery email to. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a success message, whether or not the address belongs to an account. | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Error response when the request has no `email`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/register` { #op-post-auth-register }

**Register User Account**  
`operationId: registerUserAccount` · auth: None (public) · **DEPRECATED**

Register a new user account. Automated creation of accounts has no legitimate public third-party use case, and would violate ToS §13.2: *By using the Platform, you agree not to: i. [...] use the Platform in a manner inconsistent with individual human usage* This endpoint is documented in the interest of completeness.

*Request body* (`application/json`) (required) — [`RegisterUserAccountRequest`](schemas/p-r.md#schema-registeruseraccountrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedTOSVersion` | integer | ✓ | The most recent version of the TOS |
| `captchaCode` | string | ✓ | Captcha code |
| `day` | string | ✓ | Birth day of month |
| `email` | string | ✓ | Email address |
| `month` | string | ✓ | Birth month of year |
| `password` | string | ✓ | Password |
| `subscribe` | boolean | ✓ | Whether to receive promotional emails |
| `username` | string | ✓ | Display Name / Username (Username is a sanitized version) |
| `year` | string | ✓ | Birth year |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) \| [`RequiresTwoFactorAuth`](schemas/p-r.md#schema-requirestwofactorauth) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Registration is refused on this host. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/auth/twofactorauth` { #op-delete-auth-twofactorauth }

**Disable 2FA**  
`operationId: disable2FA` · auth: auth cookie

Disables 2FA for the currently logged in account

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Disable2FAResult`](schemas/d-f.md#schema-disable2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/twofactorauth/emailotp/verify` { #op-post-auth-twofactorauth-emailotp-verify }

**Verify 2FA email code**  
`operationId: verify2FAEmailCode` · auth: auth cookie · ✅ **capture-confirmed**

Finishes the login sequence with an 2FA email code.

*Request body* (`application/json`) (required) — [`TwoFactorEmailCode`](schemas/s-u.md#schema-twofactoremailcode)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Verify2FAEmailCodeResult`](schemas/v-z.md#schema-verify2faemailcoderesult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/twofactorauth/otp/verify` { #op-post-auth-twofactorauth-otp-verify }

**Verify 2FA code with Recovery code**  
`operationId: verifyRecoveryCode` · auth: auth cookie

Finishes the login sequence with an OTP (One Time Password) recovery code for accounts with 2FA-protection enabled.

*Request body* (`application/json`) (required) — [`TwoFactorAuthCode`](schemas/s-u.md#schema-twofactorauthcode)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Verify2FAResult`](schemas/v-z.md#schema-verify2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/auth/twofactorauth/totp/pending` { #op-delete-auth-twofactorauth-totp-pending }

**Cancel pending enabling of time-based 2FA codes**  
`operationId: cancelPending2FA` · auth: auth cookie

Cancels the sequence for enabling time-based 2FA.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Disable2FAResult`](schemas/d-f.md#schema-disable2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/twofactorauth/totp/pending` { #op-post-auth-twofactorauth-totp-pending }

**Enable time-based 2FA codes**  
`operationId: enable2FA` · auth: auth cookie

Begins the sequence for enabling time-based 2FA.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Pending2FAResult`](schemas/p-r.md#schema-pending2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/twofactorauth/totp/pending/verify` { #op-post-auth-twofactorauth-totp-pending-verify }

**Verify Pending 2FA code**  
`operationId: verifyPending2FA` · auth: auth cookie

Finishes sequence for enabling time-based 2FA.

*Request body* (`application/json`) (required) — [`TwoFactorAuthCode`](schemas/s-u.md#schema-twofactorauthcode)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Verify2FAResult`](schemas/v-z.md#schema-verify2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/twofactorauth/totp/verify` { #op-post-auth-twofactorauth-totp-verify }

**Verify 2FA code**  
`operationId: verify2FA` · auth: auth cookie · ✅ **capture-confirmed**

Finishes the login sequence with a normal 2FA-generated code for accounts with 2FA-protection enabled.

*Request body* (`application/json`) (required) — [`TwoFactorAuthCode`](schemas/s-u.md#schema-twofactorauthcode)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Verify2FAResult`](schemas/v-z.md#schema-verify2faresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user` { #op-get-auth-user }

**Login and/or Get Current User Info**  
`operationId: getCurrentUser` · auth: `Authorization` header *or* `Authorization` header + 2FA cookie *or* auth cookie · ✅ **capture-confirmed**

This endpoint does the following two operations: 1) Checks if you are already logged in by looking for a valid `auth` cookie. If you are have a valid auth cookie then no additional auth-related actions are taken. If you are **not** logged in then it will log you in with the `Authorization` header and set the `auth` cookie. The `auth` cookie will only be sent once. 2) If logged in, this function will also return the CurrentUser object containing detailed information about the currently logged in user. The auth string after `Authorization: Basic {string}` is a base64-encoded string of the userna…

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) \| [`RequiresTwoFactorAuth`](schemas/p-r.md#schema-requirestwofactorauth) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/accountStanding` { #op-get-auth-user-accountstanding }

**Get Account Standing**  
`operationId: getAccountStanding` · auth: auth cookie

Returns the current user's account standing and the sanctions on their account.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the current user's account standing. | [`AccountStanding`](schemas/a-c.md#schema-accountstanding) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/auth/user/avatarmoderations` { #op-delete-auth-user-avatarmoderations }

**Delete Global Avatar Moderation**  
`operationId: deleteGlobalAvatarModeration` · auth: auth cookie

Globally unmoderates an avatar.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `targetAvatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |
| `avatarModerationType` | [`AvatarModerationType`](schemas/a-c.md#schema-avatarmoderationtype) | ✓ | The avatar moderation type associated with the avatar. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single OkStatus2 object | [`OkStatus2`](schemas/m-o.md#schema-okstatus2) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/avatarmoderations` { #op-get-auth-user-avatarmoderations }

**Get Global Avatar Moderations**  
`operationId: getGlobalAvatarModerations` · auth: auth cookie

Returns list of globally moderated avatars.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns list of globally blocked avatars with timestamps | [`AvatarModeration`](schemas/a-c.md#schema-avatarmoderation)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/user/avatarmoderations` { #op-post-auth-user-avatarmoderations }

**Create Global Avatar Moderation**  
`operationId: createGlobalAvatarModeration` · auth: auth cookie

Globally moderates an avatar.

*Request body* (`application/json`) (required) — [`CreateAvatarModerationRequest`](schemas/a-c.md#schema-createavatarmoderationrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarModerationType` | [`AvatarModerationType`](schemas/a-c.md#schema-avatarmoderationtype) | ✓ |  |
| `targetAvatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`AvatarModerationCreated`](schemas/a-c.md#schema-avatarmoderationcreated) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/interestsAndPreferences` { #op-get-auth-user-interestsandpreferences }

**Get Interests and Preferences**  
`operationId: getInterestsAndPreferences` · auth: auth cookie

Returns the interests and preferences the current user has turned on.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InterestsAndPreferences`](schemas/g-i.md#schema-interestsandpreferences) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/interestsAndPreferences` { #op-put-auth-user-interestsandpreferences }

**Update Interests and Preferences**  
`operationId: updateInterestsAndPreferences` · auth: auth cookie

Turns interests and preferences on with `true` and off with `false`. A key the body leaves out keeps its value.

*Request body* (`application/json`) (required) — [`InterestsAndPreferences`](schemas/g-i.md#schema-interestsandpreferences)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `Anime` | boolean |  |  |
| `Art` | boolean |  |  |
| `Avatars` | boolean |  |  |
| `BigGroup` | boolean |  |  |
| `Explore` | boolean |  |  |
| `Fantasy` | boolean |  |  |
| `Fashion` | boolean |  |  |
| `FindAvatars` | boolean |  |  |
| `Furries` | boolean |  |  |
| `Horror` | boolean |  |  |
| `LanguageLearning` | boolean |  |  |
| `MeetPeople` | boolean |  |  |
| `Music` | boolean |  |  |
| `Mystery` | boolean |  |  |
| `SciFi` | boolean |  |  |
| `SmallGroup` | boolean |  |  |
| `Surprise` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | The body is not a JSON object. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/user/resendEmail` { #op-post-auth-user-resendemail }

**Resend Email Confirmation**  
`operationId: resendEmailConfirmation` · auth: auth cookie

Requests a resend of pending email address confirmation email

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/twofactorauth/otp` { #op-get-auth-user-twofactorauth-otp }

**Get 2FA Recovery codes**  
`operationId: getRecoveryCodes` · auth: auth cookie

Gets the OTP (One Time Password) recovery codes for accounts with 2FA-protection enabled.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the two factor recovery codes | [`TwoFactorRecoveryCodes`](schemas/s-u.md#schema-twofactorrecoverycodes) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/verifyLoginPlace` { #op-get-auth-verifyloginplace }

**Verify Login Place**  
`operationId: verifyLoginPlace` · auth: None (public)

Verifies a login attempt for a user

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter by UserID. |
| `token` | string | ✓ | Token to verify login attempt. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `302` |  | — |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/logout` { #op-put-logout }

**Logout**  
`operationId: logout` · auth: auth cookie · ✅ **capture-confirmed**

Invalidates the login session.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/moderationReports` { #op-get-moderationreports }

**Get Moderation Reports**  
`operationId: getModerationReports` · auth: auth cookie

Get submitted moderation reports

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `reportingUserId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter for moderation reports. |
| `status` | string |  | Filter for moderation reports. One of: `closed`... |
| `type` | string |  | Filter for moderation reports. One of: `avatar`, `group`, `user`, `world`... |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedModerationReportList`](schemas/p-r.md#schema-paginatedmoderationreportlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing Administrator credentials. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/moderationReports` { #op-post-moderationreports }

**Submit Moderation Report**  
`operationId: submitModerationReport` · auth: auth cookie

Submit a moderation report

*Request body* (`application/json`) (required) — [`SubmitModerationReportRequest`](schemas/s-u.md#schema-submitmoderationreportrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string | ✓ | Valid values are the keys of the object `$.reportOptions[type]` from `GET /config`. Descriptions of these are found at `$.reportCategories[type]`. |
| `contentId` | string | ✓ | The id of the user, group, world, avatar, inventory item, print, etc. being reported. |
| `description` | string |  | The subjective reason for the report |
| `details` | [`SubmitModerationReportRequestDetails`](schemas/s-u.md#schema-submitmoderationreportrequestdetails) |  | Relevant details specific to the type of the report. `fileId` is for the image file attached to an inventory item, such as an emoji. `holderId` is for the user who owns an inventory item, such as a emoji. |
| `reason` | string | ✓ | Valid values are the strings in the array `$.reportOptions[type][category]` from `GET /config`. Descriptions of these are found at `$.reportReasons[type]`. |
| `type` | string | ✓ | Valid values are the keys of the object `$.reportOptions` from `GET /config`. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ModerationReport`](schemas/m-o.md#schema-moderationreport) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/moderationReports/{moderationReportId}` { #op-delete-moderationreports-moderationreportid }

**Delete Moderation Report**  
`operationId: deleteModerationReport` · auth: auth cookie

Delete a moderation report

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `moderationReportId` | [`ModerationReportID`](schemas/m-o.md#schema-moderationreportid) | ✓ | The moderation report id. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SuccessFlag`](schemas/s-u.md#schema-successflag) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing Administrator credentials. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/oauth/redirectCode` { #op-get-oauth-redirectcode }

**Get OAuth Redirect Code**  
`operationId: getOAuthRedirectCode` · auth: auth cookie

Generate a short-lived OAuth redirect code for the current session.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Return a short-lived redirect code for the current session. | [`OAuthRedirectCode`](schemas/m-o.md#schema-oauthredirectcode) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/sso/{provider}` { #op-get-sso-provider }

**Get SSO Token**  
`operationId: getSsoToken` · auth: auth cookie

Generate a token for the specified third-party service.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `provider` | [`SsoProvider`](schemas/s-u.md#schema-ssoprovider) | ✓ | The third-party service to mint a token for. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Return a token for the service. | [`SsoToken`](schemas/s-u.md#schema-ssotoken) |
| `400` | Error response when the requested SSO provider is unsupported. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/users/{userId}/delete` { #op-put-users-userid-delete }

**Delete User**  
`operationId: deleteUser` · auth: auth cookie

Deletes the account with given ID. Normal users only have permission to delete their own account. Account deletion is 14 days from this request, and will be cancelled if you do an authenticated request with the account afterwards. **VRC+ NOTE:** Despite the 14-days cooldown, any VRC+ subscription will be cancelled **immediately**. **METHOD NOTE:** Despite this being a Delete action, the method type required is PUT.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
