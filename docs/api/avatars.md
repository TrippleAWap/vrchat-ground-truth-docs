# Avatars

Avatars Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/avatarStyles` { #op-get-avatarstyles }

**Get Avatar Styles**  
`operationId: getAvatarStyles` · auth: None *or* auth cookie

List avatar styles.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`AvatarStyle`](schemas/a-c.md#schema-avatarstyle)[] |

---
### <span class="http-method http-get">GET</span> `/avatars` { #op-get-avatars }

**Search Avatars**  
`operationId: searchAvatars` · auth: auth cookie

Search and list avatars by query filters. Without `marketplace`, you can only search your own or featured avatars.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOptionAvatar`](schemas/s-u.md#schema-sortoptionavatar) |  | The sort order of the results. |
| `user` | string |  | Set to `me` for searching own avatars. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter by UserID. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `order` | [`OrderOption`](schemas/m-o.md#schema-orderoption) |  | Result ordering |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `tag` | [`Tag`](schemas/s-u.md#schema-tag) |  | Tags to include (comma-separated). Any of the tags needs to be present. |
| `notag` | [`Tag`](schemas/s-u.md#schema-tag) |  | Tags to exclude (comma-separated). |
| `releaseStatus` | [`ReleaseStatus`](schemas/p-r.md#schema-releasestatus) |  | Filter by ReleaseStatus. |
| `maxUnityVersion` | string |  | The maximum Unity version supported by the asset. |
| `minUnityVersion` | string |  | The minimum Unity version supported by the asset. |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  | The platform the asset supports. |
| `isInternalVariant` | boolean |  | Not quite sure what this actually does (exists on the website but doesn't seem to be used) |
| `marketplace` | [`SearchAvatarsMarketplace`](schemas/s-u.md#schema-searchavatarsmarketplace) |  | Search avatars listed in the marketplace. |
| `search` | string |  | Text to search for. Requires `marketplace`. |
| `metadata` | boolean |  | Wrap the results in an AvatarList. |
| `minPrice` | integer |  |  |
| `maxPrice` | integer |  |  |
| `performanceAtLeast` | integer |  |  |
| `minAssetVersion` | integer |  |  |
| `maxAssetVersion` | integer |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a list of Avatar objects, wrapped in a paginated object when `metadata` is `true`. | [`SearchAvatarsResult`](schemas/s-u.md#schema-searchavatarsresult) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/avatars` { #op-post-avatars }

**Create Avatar**  
`operationId: createAvatar` · auth: auth cookie

Create an avatar. It's possible to optionally specify a ID if you want a custom one. Attempting to create an Avatar with an already claimed ID will result in a DB error.

*Request body* (`application/json`) — [`CreateAvatarRequest`](schemas/a-c.md#schema-createavatarrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `assetVersion` | string |  |  |
| `created_at` | [`LocalDateTime`](schemas/j-l.md#schema-localdatetime) |  |  |
| `description` | string |  |  |
| `id` | [`AvatarID`](schemas/a-c.md#schema-avatarid) |  |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  |  |
| `releaseStatus` | [`CreateAvatarRequestReleaseStatus`](schemas/a-c.md#schema-createavatarrequestreleasestatus) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `thumbnailImageUrl` | string |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `updated_at` | [`LocalDateTime`](schemas/j-l.md#schema-localdatetime) |  |  |
| `version` | integer |  | default `1` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar) |
| `400` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response when set featured to true without being an admin. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/avatars/favorites` { #op-get-avatars-favorites }

**List Favorited Avatars**  
`operationId: getFavoritedAvatars` · auth: auth cookie

Search and list favorited avatars by query filters.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOptionAvatar`](schemas/s-u.md#schema-sortoptionavatar) |  | The sort order of the results. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `order` | [`OrderOption`](schemas/m-o.md#schema-orderoption) |  | Result ordering |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `search` | string |  | Filters by world name. |
| `tag` | [`Tag`](schemas/s-u.md#schema-tag) |  | Tags to include (comma-separated). Any of the tags needs to be present. |
| `notag` | [`Tag`](schemas/s-u.md#schema-tag) |  | Tags to exclude (comma-separated). |
| `releaseStatus` | [`ReleaseStatus`](schemas/p-r.md#schema-releasestatus) |  | Filter by ReleaseStatus. |
| `maxUnityVersion` | string |  | The maximum Unity version supported by the asset. |
| `minUnityVersion` | string |  | The minimum Unity version supported by the asset. |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  | The platform the asset supports. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Target user to see information on, admin-only. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to see favorited avatars of another user without sufficient admin permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/avatars/impostor/queue/stats` { #op-get-avatars-impostor-queue-stats }

**Get Impostor Queue Stats**  
`operationId: getImpostorQueueStats` · auth: auth cookie

Gets service stats for queued impostor.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a Service Queue Stats. | [`ServiceQueueStats`](schemas/s-u.md#schema-servicequeuestats) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/avatars/licensed` { #op-get-avatars-licensed }

**List Licensed Avatars**  
`operationId: getLicensedAvatars` · auth: auth cookie

List licensed avatars.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/avatars/{avatarId}` { #op-delete-avatars-avatarid }

**Delete Avatar**  
`operationId: deleteAvatar` · auth: auth cookie

Delete an avatar. Notice an avatar is never fully "deleted", only its ReleaseStatus is set to "hidden" and the linked Files are deleted. The AvatarID is permanently reserved.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/avatars/{avatarId}` { #op-get-avatars-avatarid }

**Get Avatar**  
`operationId: getAvatar` · auth: auth cookie · ✅ **capture-confirmed**

Get information about a specific Avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/avatars/{avatarId}` { #op-put-avatars-avatarid }

**Update Avatar**  
`operationId: updateAvatar` · auth: auth cookie

Update information about a specific avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Request body* (`application/json`) — [`UpdateAvatarRequest`](schemas/s-u.md#schema-updateavatarrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `description` | string |  |  |
| `id` | [`AvatarID`](schemas/a-c.md#schema-avatarid) |  |  |
| `imageUrl` | string |  |  |
| `name` | string |  |  |
| `releaseStatus` | [`UpdateAvatarRequestReleaseStatus`](schemas/s-u.md#schema-updateavatarrequestreleasestatus) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `version` | integer |  | default `1` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/avatars/{avatarId}/impostor` { #op-delete-avatars-avatarid-impostor }

**Delete generated Impostor**  
`operationId: deleteImpostor` · auth: auth cookie

Delete generated Impostor for that avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The Impostors generated for that avatar are deleted. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/avatars/{avatarId}/impostor/enqueue` { #op-post-avatars-avatarid-impostor-enqueue }

**Enqueue Impostor generation**  
`operationId: enqueueImpostor` · auth: auth cookie

Enqueue Impostor generation for that avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ServiceStatus`](schemas/s-u.md#schema-servicestatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | VRChat refuses to enqueue an impostor for the avatar. An avatar that does not exist answers the same. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/avatars/{avatarId}/select` { #op-put-avatars-avatarid-select }

**Select Avatar**  
`operationId: selectAvatar` · auth: auth cookie

Switches into that avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/avatars/{avatarId}/selectFallback` { #op-put-avatars-avatarid-selectfallback }

**Select Fallback Avatar**  
`operationId: selectFallbackAvatar` · auth: auth cookie

Switches into that avatar as your fallback avatar.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `avatarId` | [`AvatarID`](schemas/a-c.md#schema-avatarid) | ✓ | Must be a valid avatar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CurrentUser`](schemas/a-c.md#schema-currentuser) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to select a fallback avatar that is missing the fallback tag. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/avatar` { #op-get-users-userid-avatar }

**Get Own Avatar**  
`operationId: getOwnAvatar` · auth: auth cookie

Get the current avatar for the user. This will return an error for any other user than the one logged in.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Avatar`](schemas/a-c.md#schema-avatar) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to see another users current avatar without sufficient admin permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
