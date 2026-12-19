# Worlds

Worlds Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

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
### <span class="http-method http-get">GET</span> `/worlds` { #op-get-worlds }

**Search All Worlds**  
`operationId: searchWorlds` · auth: auth cookie

Search and list any worlds by query filters.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOption`](schemas/s-u.md#schema-sortoption) |  | The sort order of the results. |
| `user` | [`SearchWorldsUser`](schemas/s-u.md#schema-searchworldsuser) |  | Set to `me` for searching own worlds. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter by UserID. |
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
| `noplatform` | string |  | The platform the asset does not support. |
| `fuzzy` | boolean |  |  |
| `avatarSpecific` | boolean |  | Only search for avatar worlds. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedWorld`](schemas/j-l.md#schema-limitedworld)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/worlds` { #op-post-worlds }

**Create World**  
`operationId: createWorld` · auth: auth cookie

Create a new world. This endpoint requires `assetUrl` to be a valid File object with `.vrcw` file extension, and `imageUrl` to be a valid File object with an image file extension.

*Request body* (`application/json`) — [`CreateWorldRequest`](schemas/a-c.md#schema-createworldrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string |  |  |
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer |  |  |
| `authorId` | [`UserID`](schemas/s-u.md#schema-userid) |  |  |
| `authorName` | string |  |  |
| `capacity` | integer |  |  |
| `description` | string |  |  |
| `id` | [`WorldID`](schemas/v-z.md#schema-worldid) |  |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  |  |
| `releaseStatus` | [`CreateWorldRequestReleaseStatus`](schemas/a-c.md#schema-createworldrequestreleasestatus) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`World`](schemas/v-z.md#schema-world) |
| `400` | Error response when trying create a world without having the necessary Trust rank yet. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/active` { #op-get-worlds-active }

**List Active Worlds**  
`operationId: getActiveWorlds` · auth: auth cookie

Search and list currently Active worlds by query filters.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOption`](schemas/s-u.md#schema-sortoption) |  | The sort order of the results. |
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
| `noplatform` | string |  | The platform the asset does not support. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedWorld`](schemas/j-l.md#schema-limitedworld)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/favorites` { #op-get-worlds-favorites }

**List Favorited Worlds**  
`operationId: getFavoritedWorlds` · auth: auth cookie

Search and list favorited worlds by query filters.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOption`](schemas/s-u.md#schema-sortoption) |  | The sort order of the results. |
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
| `200` |  | [`FavoritedWorld`](schemas/d-f.md#schema-favoritedworld)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to see favorited worlds of another user without sufficient admin permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/recent` { #op-get-worlds-recent }

**List Recent Worlds**  
`operationId: getRecentWorlds` · auth: auth cookie

Search and list recently visited worlds by query filters.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `featured` | boolean |  | Filters on featured results. |
| `sort` | [`SortOption`](schemas/s-u.md#schema-sortoption) |  | The sort order of the results. |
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
| `200` |  | [`LimitedWorld`](schemas/j-l.md#schema-limitedworld)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to see recently visited worlds of another user without sufficient admin permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/worlds/{worldId}` { #op-delete-worlds-worldid }

**Delete World**  
`operationId: deleteWorld` · auth: auth cookie

Delete a world. Notice a world is never fully "deleted", only its ReleaseStatus is set to "hidden" and the linked Files are deleted. The WorldID is permanently reserved.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Unknown`](schemas/s-u.md#schema-unknown) \| null |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | The caller does not own the world. A world that does not exist answers the same. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/{worldId}` { #op-get-worlds-worldid }

**Get World by ID**  
`operationId: getWorld` · auth: None (public) · ✅ **capture-confirmed**

Get information about a specific World. Works unauthenticated but when so will always return `0` for certain fields.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`World`](schemas/v-z.md#schema-world) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/worlds/{worldId}` { #op-put-worlds-worldid }

**Update World**  
`operationId: updateWorld` · auth: auth cookie

Update information about a specific World.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Request body* (`application/json`) — [`UpdateWorldRequest`](schemas/s-u.md#schema-updateworldrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string |  |  |
| `assetUrl` | string |  |  |
| `assetVersion` | string |  |  |
| `authorId` | [`UserID`](schemas/s-u.md#schema-userid) |  |  |
| `authorName` | string |  |  |
| `capacity` | integer |  |  |
| `description` | string |  |  |
| `disabledPropAbilities` | string[] |  |  |
| `imageUrl` | string |  |  |
| `metadata` | [`UpdateWorldRequestMetadata`](schemas/s-u.md#schema-updateworldrequestmetadata) |  |  |
| `name` | string |  |  |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  |  |
| `previewYoutubeId` | string |  |  |
| `recommendedCapacity` | integer |  |  |
| `releaseStatus` | [`ReleaseStatus`](schemas/p-r.md#schema-releasestatus) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `urlList` | string[] |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`World`](schemas/v-z.md#schema-world) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | The caller does not own the world. A world that does not exist answers the same. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/worlds/{worldId}/addTags` { #op-post-worlds-worldid-addtags }

**Add World Tags**  
`operationId: addWorldTags` · auth: auth cookie

Adds tags to the world's profile

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Request body* (`application/json`) (required) — [`ChangeWorldTagsRequest`](schemas/a-c.md#schema-changeworldtagsrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`World`](schemas/v-z.md#schema-world) |
| `400` | Error response when a world owner attempts to add an invalid, restricted, or duplicate tag to a world's profile, attempts to add tags above the limit for its profile, or attempts to remove invalid, restricted, or absent tag from its profile. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/worlds/{worldId}/deleteTags` { #op-post-worlds-worldid-deletetags }

**Remove World Tags**  
`operationId: removeWorldTags` · auth: auth cookie

Remove tags from the world's profile. The path is `deleteTags`, not `removeTags` as the user equivalent uses.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Request body* (`application/json`) (required) — [`ChangeWorldTagsRequest`](schemas/a-c.md#schema-changeworldtagsrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`World`](schemas/v-z.md#schema-world) |
| `400` | Error response when a world owner attempts to add an invalid, restricted, or duplicate tag to a world's profile, attempts to add tags above the limit for its profile, or attempts to remove invalid, restricted, or absent tag from its profile. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing Administrator credentials. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/{worldId}/metadata` { #op-get-worlds-worldid-metadata }

**Get World Metadata**  
`operationId: getWorldMetadata` · auth: None (public)

Return a worlds custom metadata. This is currently believed to be unused. Metadata can be set with `updateWorld` and can be any arbitrary object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`WorldMetadata`](schemas/v-z.md#schema-worldmetadata) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/worlds/{worldId}/platform/{publishedPlatform}` { #op-delete-worlds-worldid-platform-publishedplatform }

**Delete World Platform**  
`operationId: deleteWorldPlatform` · auth: auth cookie

Deletes a world platform.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `publishedPlatform` | [`Platform`](schemas/p-r.md#schema-platform) | ✓ | A platform the world supports. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/worlds/{worldId}/publish` { #op-delete-worlds-worldid-publish }

**Unpublish World**  
`operationId: unpublishWorld` · auth: auth cookie

Unpublish a world.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/{worldId}/publish` { #op-get-worlds-worldid-publish }

**Get World Publish Status**  
`operationId: getWorldPublishStatus` · auth: auth cookie

Returns a worlds publish status.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`WorldPublishStatus`](schemas/v-z.md#schema-worldpublishstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/worlds/{worldId}/publish` { #op-put-worlds-worldid-publish }

**Publish World**  
`operationId: publishWorld` · auth: auth cookie

Publish a world. You can only publish one world per week.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | TODO | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/worlds/{worldId}/rating` { #op-delete-worlds-worldid-rating }

**Delete World Rating**  
`operationId: deleteWorldRating` · auth: auth cookie

Removes the rating the current user has given a world.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`WorldRating`](schemas/v-z.md#schema-worldrating) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/{worldId}/rating` { #op-get-worlds-worldid-rating }

**Get World Rating**  
`operationId: getWorldRating` · auth: auth cookie

Returns the rating the current user has given a world. `value` is `null` for a world they have not rated, and for a world ID no world carries.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`WorldRating`](schemas/v-z.md#schema-worldrating) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/worlds/{worldId}/rating` { #op-put-worlds-worldid-rating }

**Set World Rating**  
`operationId: setWorldRating` · auth: auth cookie

Rates a world as the current user, replacing any rating they gave it before.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |

*Request body* (`application/json`) (required) — [`SetWorldRatingRequest`](schemas/s-u.md#schema-setworldratingrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `value` | [`WorldRatingValue`](schemas/v-z.md#schema-worldratingvalue) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`WorldRating`](schemas/v-z.md#schema-worldrating) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/worlds/{worldId}/{instanceId}` { #op-get-worlds-worldid-instanceid }

**Get World Instance**  
`operationId: getWorldInstance` · auth: auth cookie · ✅ **capture-confirmed**

Returns a worlds instance.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
