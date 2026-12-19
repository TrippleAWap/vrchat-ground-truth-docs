# Users

Users Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/ageVerification/status` { #op-get-ageverification-status }

**Get Age Verification Status**  
`operationId: getAgeVerificationStatus` · auth: auth cookie

Get the currently authenticated user's age verification status.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`AgeVerificationStatusResult`](schemas/a-c.md#schema-ageverificationstatusresult) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/profile/theme` { #op-post-profile-theme }

**Create Profile Theme**  
`operationId: createProfileTheme` · auth: auth cookie

Creates a profile theme owned by the current user. `updateProfile` selects it by `themeId`, and its response lists the user's themes.

*Request body* (`application/json`) (required) — [`CreateProfileThemeRequest`](schemas/a-c.md#schema-createprofilethemerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buttonColor` | [`Color`](schemas/a-c.md#schema-color) | ✓ |  |
| `iconColor` | [`Color`](schemas/a-c.md#schema-color) | ✓ |  |
| `name` | string | ✓ |  |
| `subtextColor` | [`Color`](schemas/a-c.md#schema-color) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single ProfileTheme object. | [`ProfileTheme`](schemas/p-r.md#schema-profiletheme) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/profile/theme/{themeId}` { #op-delete-profile-theme-themeid }

**Delete Profile Theme**  
`operationId: deleteProfileTheme` · auth: auth cookie

Deletes a profile theme owned by the current user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `themeId` | [`ProfileThemeID`](schemas/p-r.md#schema-profilethemeid) | ✓ | Must be a valid profile theme ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The profile theme was changed. | string |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/profile/theme/{themeId}` { #op-put-profile-theme-themeid }

**Update Profile Theme**  
`operationId: updateProfileTheme` · auth: auth cookie

Updates a profile theme owned by the current user. Properties left out keep their value.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `themeId` | [`ProfileThemeID`](schemas/p-r.md#schema-profilethemeid) | ✓ | Must be a valid profile theme ID. |

*Request body* (`application/json`) — [`UpdateProfileThemeRequest`](schemas/s-u.md#schema-updateprofilethemerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buttonColor` | [`Color`](schemas/a-c.md#schema-color) |  |  |
| `iconColor` | [`Color`](schemas/a-c.md#schema-color) |  |  |
| `name` | string |  |  |
| `subtextColor` | [`Color`](schemas/a-c.md#schema-color) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The profile theme was changed. | string |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/profile/{userId}` { #op-get-profile-userid }

**Get Public Profile**  
`operationId: getPublicProfile` · auth: auth cookie

Get a user's public profile information.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `asSelf` | boolean |  | Include the properties VRChat shows a user on their own profile. Ignored for any other user. |
| `withGroupsAndWorlds` | boolean |  | Include `groups`, `publicWorlds`, `totalPublicWorldsCount` and `worldFavoriteLists` in the response. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PublicProfile`](schemas/p-r.md#schema-publicprofile) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/profile/{userId}` { #op-put-profile-userid }

**Update Profile**  
`operationId: updateProfile` · auth: auth cookie

Update a user's profile. `pronouns`, `status` and `statusDescription` are written through `updateUser` instead.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`UpdateProfileRequest`](schemas/s-u.md#schema-updateprofilerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `backgroundGradientBottom` | [`Color`](schemas/a-c.md#schema-color) |  |  |
| `backgroundGradientTop` | [`Color`](schemas/a-c.md#schema-color) |  |  |
| `backgroundTextureId` | string |  |  |
| `backgroundType` | [`ProfileBackgroundType`](schemas/p-r.md#schema-profilebackgroundtype) |  |  |
| `bannerColor` | [`Color`](schemas/a-c.md#schema-color) |  |  |
| `bannerCustomUrl` | string |  |  |
| `bannerType` | [`BannerType`](schemas/a-c.md#schema-bannertype) |  |  |
| `bio` | string |  |  |
| `bioLinks` | string[] |  |  |
| `iconFrame` | [`InventoryTemplateID`](schemas/g-i.md#schema-inventorytemplateid) |  |  |
| `languages` | string[] |  |  |
| `nameplateEffect` | [`InventoryTemplateID`](schemas/g-i.md#schema-inventorytemplateid) |  |  |
| `profileEffect` | [`InventoryTemplateID`](schemas/g-i.md#schema-inventorytemplateid) |  |  |
| `themeId` | [`PublicProfileThemeID`](schemas/p-r.md#schema-publicprofilethemeid) |  |  |
| `userIcon` | string |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PublicProfile`](schemas/p-r.md#schema-publicprofile) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/profile/{userId}/private` { #op-get-profile-userid-private }

**Get Private Profile**  
`operationId: getPrivateProfile` · auth: auth cookie

Get profile information visible to the currently authenticated user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns profile data visible to the authenticated user. | [`PrivateProfile`](schemas/p-r.md#schema-privateprofile) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/userNotes` { #op-get-usernotes }

**Get User Notes**  
`operationId: getUserNotes` · auth: auth cookie

Get recently updated user notes

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserNote`](schemas/s-u.md#schema-usernote)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/userNotes` { #op-post-usernotes }

**Update User Note**  
`operationId: updateUserNote` · auth: auth cookie

Updates the currently authenticated user's note on a user

*Request body* (`application/json`) (required) — [`UpdateUserNoteRequest`](schemas/s-u.md#schema-updateusernoterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `note` | string | ✓ |  |
| `targetUserId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | An empty `note` clears the note and returns a string in place of the `UserNote`. | [`UserNote`](schemas/s-u.md#schema-usernote) \| string |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/userNotes/{userNoteId}` { #op-get-usernotes-usernoteid }

**Get User Note**  
`operationId: getUserNote` · auth: auth cookie

Get a particular user note

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userNoteId` | [`UserNoteID`](schemas/s-u.md#schema-usernoteid) | ✓ | Must be a valid user note ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserNote`](schemas/s-u.md#schema-usernote) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users` { #op-get-users }

**Search All Users**  
`operationId: searchUsers` · auth: auth cookie · ✅ **capture-confirmed**

Search and list any users by text query

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `search` | string |  | Searches by `displayName`. Will return empty array if search query is empty or missing. |
| `developerType` | string |  | Active user by developer type, none for normal users and internal for moderators |
| `sort` | [`UserSearchSort`](schemas/s-u.md#schema-usersearchsort) |  | The order to return users in. |
| `customFields` | [`UserSearchCustomFields`](schemas/s-u.md#schema-usersearchcustomfields) |  | A comma-separated list of field names. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `isInternalVariant` | boolean |  | Not quite sure what this actually does (exists on the website but doesn't seem to be used) |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedUserSearch`](schemas/j-l.md#schema-limitedusersearch)[] |
| `400` | Error response when trying to search list of users with an invalid request. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}` { #op-get-users-userid }

**Get User by ID**  
`operationId: getUser` · auth: auth cookie · ✅ **capture-confirmed**

Get public user information about a specific user using their ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Requesting your own ID returns your full `CurrentUser` record, carrying the private fields (`emailVerified`, `steamDetails`, `twoFactorAuthEnabled`, …) that never appear in responses for another user. | [`CurrentUser`](schemas/a-c.md#schema-currentuser) \| [`User`](schemas/s-u.md#schema-user) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/users/{userId}` { #op-put-users-userid }

**Update User Info**  
`operationId: updateUser` · auth: auth cookie

Update a users information such as the email and birthday.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`UpdateUserRequest`](schemas/s-u.md#schema-updateuserrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedTOSVersion` | integer |  |  |
| `ageVerificationStatus` | [`AgeVerificationStatus`](schemas/a-c.md#schema-ageverificationstatus) |  |  |
| `allowAvatarCopying` | boolean |  |  |
| `allowWorldsToCountFriendsInInstance` | boolean |  | The "Allow Worlds to Count Friends in Instance" setting, introduced under [Udon Methods for Friend Info](https://ask.vrchat.com/t/developer-update-24-september-2026/48972#p-90922-udon-methods-for-friend-info-13) in the Developer Update of September 24, 2026. |
| `birthday` | string (date) |  |  |
| `contentFilters` | [`ContentFilter`](schemas/a-c.md#schema-contentfilter)[] |  | These tags begin with `content_` and control content gating |
| `currentPassword` | string |  |  |
| `displayName` | string |  | MUST specify currentPassword as well to change display name |
| `email` | string |  |  |
| `hasDiscordFriendsOptOut` | boolean |  | Opt out of the Discord Friend Connections feature |
| `hasSharedConnectionsOptOut` | boolean |  | Opt out of the Mutuals feature |
| `homeLocation` | [`WorldID`](schemas/v-z.md#schema-worldid) |  |  |
| `isBoopingEnabled` | boolean |  |  |
| `password` | string |  | MUST specify currentPassword as well to change password |
| `pronouns` | string |  |  |
| `revertDisplayName` | boolean |  | MUST specify currentPassword as well to revert display name |
| `status` | [`UserStatus`](schemas/s-u.md#schema-userstatus) |  |  |
| `statusDescription` | string |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `unsubscribe` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `400` | Error response when a user attempts to change a property without supplying their current password. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when updating a user other than yourself. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/users/{userId}/addTags` { #op-post-users-userid-addtags }

**Add User Tags**  
`operationId: addTags` · auth: auth cookie

Adds tags to the user's profile

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`ChangeUserTagsRequest`](schemas/a-c.md#schema-changeusertagsrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `400` | Error response when a user attempts to add an invalid, restricted, or duplicate tag to their profile, attempts to add tags above the limit for their profile, or attempts to remove invalid, restricted, or absent tag from their profile. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/users/{userId}/badges/{badgeId}` { #op-put-users-userid-badges-badgeid }

**Update User Badge**  
`operationId: updateBadge` · auth: auth cookie

Updates a user's badge

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `badgeId` | [`BadgeID`](schemas/a-c.md#schema-badgeid) | ✓ | Must be a valid badge ID. |

*Request body* (`application/json`) (required) — [`UpdateUserBadgeRequest`](schemas/s-u.md#schema-updateuserbadgerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hidden` | boolean |  |  |
| `showcased` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The user's badge is updated. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying get group instances of another user. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The user does not have the badge. | — |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/clientConfig` { #op-get-users-userid-clientconfig }

**Get User Client Config**  
`operationId: getUserClientConfig` · auth: auth cookie

Get the client settings VRChat stores against a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserClientConfig`](schemas/s-u.md#schema-userclientconfig) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/users/{userId}/clientConfig` { #op-put-users-userid-clientconfig }

**Update User Client Config**  
`operationId: updateUserClientConfig` · auth: auth cookie

Update the client settings VRChat stores against a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`UpdateUserClientConfigRequest`](schemas/s-u.md#schema-updateuserclientconfigrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessReduceDecorAnim` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserClientConfig`](schemas/s-u.md#schema-userclientconfig) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/feedback` { #op-get-users-userid-feedback }

**Get User Feedback**  
`operationId: getUserFeedback` · auth: auth cookie · **DEPRECATED**

Get user's submitted feedback. VRChat staff note that [moderation reports](https://vrchat.community/reference/get-moderation-reports) replace the feedback system in [Feedback deprecated](https://github.com/vrchatapi/specification/issues/535), December 5, 2025.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `contentId` | string |  | Filter for particular content submitted, e.g., a groupId, userId, avatarId, etc. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Feedback`](schemas/d-f.md#schema-feedback)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups` { #op-get-users-userid-groups }

**Get User Groups**  
`operationId: getUserGroups` · auth: auth cookie

Get user's public groups

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedUserGroups`](schemas/j-l.md#schema-limitedusergroups)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups/invited` { #op-get-users-userid-groups-invited }

**Get User Group Invited**  
`operationId: getInvitedGroups` · auth: auth cookie

Returns a list of Groups the user has been invited to.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups/permissions` { #op-get-users-userid-groups-permissions }

**Get user's permissions for all joined groups.**  
`operationId: getUserAllGroupPermissions` · auth: auth cookie

Returns a mapping of GroupIDs to arrays of GroupPermissions.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupIds` | string |  | Comma-separated (no spaces!) list of GroupIDs to retrieve permissions for. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The group permissions the user has for every joined group. | [`UserAllGroupPermissions`](schemas/s-u.md#schema-userallgrouppermissions) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups/represented` { #op-get-users-userid-groups-represented }

**Get user's current represented group**  
`operationId: getUserRepresentedGroup` · auth: auth cookie

Returns the current group that the user is currently representing

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`RepresentedGroup`](schemas/p-r.md#schema-representedgroup) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups/requested` { #op-get-users-userid-groups-requested }

**Get User Group Requests**  
`operationId: getUserGroupRequests` · auth: auth cookie

Returns a list of Groups the user has requested to be invited into.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/groups/userblocked` { #op-get-users-userid-groups-userblocked }

**Get User Group Blocks**  
`operationId: getBlockedGroups` · auth: auth cookie

Returns a list of Groups the user has blocked.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/instances/groups` { #op-get-users-userid-instances-groups }

**Get User Group Instances**  
`operationId: getUserGroupInstances` · auth: auth cookie

Returns a list of group instances for a user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | object |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying get group instances of another user. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/instances/groups/{groupId}` { #op-get-users-userid-instances-groups-groupid }

**Get User Group Instances for a specific Group**  
`operationId: getUserGroupInstancesForGroup` · auth: auth cookie

Returns a list of a group's instances for a user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | object |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying get group instances of another user. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/mutuals` { #op-get-users-userid-mutuals }

**Get User Mutuals**  
`operationId: getMutuals` · auth: auth cookie

Gets the counts of mutuals between the logged in user and the specified user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Mutuals`](schemas/m-o.md#schema-mutuals) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/mutuals/friends` { #op-get-users-userid-mutuals-friends }

**Get User Mutual Friends**  
`operationId: getMutualFriends` · auth: auth cookie

Gets a list of mutual friends between the logged in user and the specified user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`MutualFriend`](schemas/m-o.md#schema-mutualfriend)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/mutuals/groups` { #op-get-users-userid-mutuals-groups }

**Get User Mutual Groups**  
`operationId: getMutualGroups` · auth: auth cookie

Gets a list of mutual groups between the logged in user and the specified user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedUserGroups`](schemas/j-l.md#schema-limitedusergroups)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/users/{userId}/persist` { #op-delete-users-userid-persist }

**Delete All User Persistence Data**  
`operationId: deleteAllUserPersistenceData` · auth: auth cookie

Deletes all of the user's persistence data for every world.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The user's persistence data for all worlds is deleted. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/users/{userId}/removeTags` { #op-post-users-userid-removetags }

**Remove User Tags**  
`operationId: removeTags` · auth: auth cookie

Removes tags from the user's profile

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`ChangeUserTagsRequest`](schemas/a-c.md#schema-changeusertagsrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `400` | Error response when a user attempts to add an invalid, restricted, or duplicate tag to their profile, attempts to add tags above the limit for their profile, or attempts to remove invalid, restricted, or absent tag from their profile. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/users/{userId}/tutorial` { #op-delete-users-userid-tutorial }

**Clear User Tutorials**  
`operationId: clearUserTutorials` · auth: auth cookie

Clears every tutorial the user completed on a platform, whatever `X-Platform` and `X-Store` name, and returns the current user. Tutorials of other kinds, such as `platform-agnostic:custom:onboarding-tutorial-world:v1`, stay completed.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Header parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `X-Platform` | string |  | The platform the tutorial belongs to. `standalonewindows`, `android` and `ios` are kept; any other value is recorded as `null`. |
| `X-Store` | string |  | The store the tutorial belongs to, recorded as sent. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | A user can clear only their own tutorials. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/tutorial` { #op-get-users-userid-tutorial }

**Get User Tutorial Status**  
`operationId: getUserTutorialStatus` · auth: auth cookie

Gets the status of completed or outstanding tutorials for the specified user. `tutorialKey` and `completed` describe the tutorial named by `X-Platform` and `X-Store`.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Header parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `X-Platform` | string |  | The platform the tutorial belongs to. `standalonewindows`, `android` and `ios` are kept; any other value is recorded as `null`. |
| `X-Store` | string |  | The store the tutorial belongs to, recorded as sent. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`TutorialStatus`](schemas/s-u.md#schema-tutorialstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/users/{userId}/tutorial` { #op-post-users-userid-tutorial }

**Complete User Tutorial**  
`operationId: completeUserTutorial` · auth: auth cookie

Marks the tutorial named by `X-Platform` and `X-Store` completed, and returns the current user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Header parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `X-Platform` | string |  | The platform the tutorial belongs to. `standalonewindows`, `android` and `ios` are kept; any other value is recorded as `null`. |
| `X-Store` | string |  | The store the tutorial belongs to, recorded as sent. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | A user can complete only their own tutorials. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/users/{userId}/{worldId}/persist` { #op-delete-users-userid-worldid-persist }

**Delete User Persistence**  
`operationId: deleteUserPersistence` · auth: auth cookie

Deletes the user's persistence data for a given world

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The user's persistence data for the given world is deleted. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when querying another user's persistence data. The body carries only a message string, without the nested `error` object every other response in this description uses. | [`BareError`](schemas/a-c.md#schema-bareerror) |
| `404` | The user does not have persistence data for the given world. | — |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/{worldId}/persist/exists` { #op-get-users-userid-worldid-persist-exists }

**Check User Persistence Exists**  
`operationId: checkUserPersistenceExists` · auth: auth cookie

Checks whether the user has persistence data for a given world

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The user has persistence data for the given world. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when querying another user's persistence data. The body carries only a message string, without the nested `error` object every other response in this description uses. | [`BareError`](schemas/a-c.md#schema-bareerror) |
| `404` | The user does not have persistence data for the given world. | — |

---
### <span class="http-method http-get">GET</span> `/users/{username}/name` { #op-get-users-username-name }

**Get User by Username**  
`operationId: getUserByName` · auth: auth cookie · **DEPRECATED** · ✅ **capture-confirmed**

Get public user information about a specific user using their name. VRChat no longer returns the usernames of other users, and this endpoint now requires admin credentials. [See issue by Tupper for more information](https://github.com/pypy-vrc/VRCX/issues/429).

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `username` | string | ✓ | Username of the user |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Requesting your own ID returns your full `CurrentUser` record, carrying the private fields (`emailVerified`, `steamDetails`, `twoFactorAuthEnabled`, …) that never appear in responses for another user. | [`CurrentUser`](schemas/a-c.md#schema-currentuser) \| [`User`](schemas/s-u.md#schema-user) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing Administrator credentials. | [`Error`](schemas/d-f.md#schema-error) |

---
