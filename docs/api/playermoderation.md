# Playermoderation

There are two kinds of moderation here: player moderations, and moderations created through `createUserModeration`, such as an instance kick. PlayerModerations are user-generated actions towards others, such as muting them, blocking, or toggling interaction. Your global permission settings are stored locally on your computer. Only player-specific moderations (when you target a player, and allow them specifically to interact with you) are stored in the API. ## Implementation details There are three different user-targeted permission options: - Mode 1: interactOn/unmute/unblock - Mode 2: interactOff/mute/block - *Default setting* **Example:** Force On (`interactOn`) and Force Off (`interactOff`) always or never allow that person to interact with you. These are stored as PlayerModerations. When you select a player and select "Force On", it creates a playerModeration of type `interactOn`. **Important order:** 1. When switching between one mode from the other, e.g. "Force On" and "Force Off", **the previous playerModeration MUST first be deleted before creating the second.** The game sends these in sequence, first delete the old, then create the new. Attempting to create both `interactOn` and `interactOff` is UNDOCUMENTED behavior. 2. "Use Current Setting" **does not have it's own enum**. The game removes any previous playerModeration of same type. No playerModeration of either type means fallback to the global setting. ## Deprecation notice As of October 2022, `showAvatar` and `hideAvatar` has been moved to local storage. Sending these types to the API will result in a 200 OK response, but the API will **not** store them. More information is available on VRChat's official [documentation on Local Storage](https://docs.vrchat.com/docs/local-vrchat-storage).

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-delete">DELETE</span> `/auth/user/playermoderations` { #op-delete-auth-user-playermoderations }

**Clear All Player Moderations**  
`operationId: clearAllPlayerModerations` · auth: auth cookie

⚠️ **This will delete every single player moderation you've ever made.**

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Success response after e.g. clearing all player moderations. | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/playermoderations` { #op-get-auth-user-playermoderations }

**Search Player Moderations**  
`operationId: getPlayerModerations` · auth: auth cookie

Returns a list of all player moderations made by **you**. This endpoint does not have pagination, and will return *all* results. Use query parameters to limit your query if needed.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `type` | [`PlayerModerationType`](schemas/p-r.md#schema-playermoderationtype) |  | Must be one of PlayerModerationType. |
| `targetUserId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be valid UserID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PlayerModeration`](schemas/p-r.md#schema-playermoderation)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/auth/user/playermoderations` { #op-post-auth-user-playermoderations }

**Moderate User**  
`operationId: moderateUser` · auth: auth cookie

Moderate a user, e.g. unmute them or show their avatar. Please see the [Player Moderation docs](https://vrchatapi.github.io/docs/api/#tag--playermoderation) on what playerModerations are, and how they differ from staff moderations.

*Request body* (`application/json`) (required) — [`ModerateUserRequest`](schemas/m-o.md#schema-moderateuserrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `moderated` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |
| `type` | [`PlayerModerationType`](schemas/p-r.md#schema-playermoderationtype) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PlayerModeration`](schemas/p-r.md#schema-playermoderation) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/unplayermoderate` { #op-put-auth-user-unplayermoderate }

**Unmoderate User**  
`operationId: unmoderateUser` · auth: auth cookie

Removes a player moderation previously added through `moderateUser`. E.g if you previously have shown their avatar, but now want to reset it to default.

*Request body* (`application/json`) (required) — [`ModerateUserRequest`](schemas/m-o.md#schema-moderateuserrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `moderated` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |
| `type` | [`PlayerModerationType`](schemas/p-r.md#schema-playermoderationtype) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Success response after unmoderating a player moderation. | [`Success`](schemas/s-u.md#schema-success) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/user/{userId}/moderations` { #op-post-user-userid-moderations }

**Create User Moderation**  
`operationId: createUserModeration` · auth: auth cookie

With `type` `kick`, bans the user in the path from the instance given by `worldId` and `instanceId`. The user is not removed from the instance, but cannot join it again, even by invite.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`CreateUserModerationRequest`](schemas/a-c.md#schema-createusermoderationrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `expires` | string (date-time) |  |  |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) |  |  |
| `isPermanent` | boolean |  |  |
| `reason` | string | ✓ |  |
| `type` | [`CreateUserModerationRequestType`](schemas/a-c.md#schema-createusermoderationrequesttype) | ✓ |  |
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the ID of the created moderation. | [`CreateUserModerationResponse`](schemas/a-c.md#schema-createusermoderationresponse) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when the user in the path can't be moderated, such as when they aren't in the instance given by `worldId` and `instanceId`, either of those is missing, or the user is you. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
