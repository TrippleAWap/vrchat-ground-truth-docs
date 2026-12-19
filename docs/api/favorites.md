# Favorites

Favorites Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth/user/favoritelimits` { #op-get-auth-user-favoritelimits }

**Get Favorite Limits**  
`operationId: getFavoriteLimits` · auth: auth cookie

Return information about a specific Favorite.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FavoriteLimits`](schemas/d-f.md#schema-favoritelimits) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/favorite/group/{favoriteGroupType}/{favoriteGroupName}/{userId}` { #op-delete-favorite-group-favoritegrouptype-favoritegroupname-userid }

**Clear Favorite Group**  
`operationId: clearFavoriteGroup` · auth: auth cookie

Clear ALL contents of a specific favorite group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroupType` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ | The type of group to fetch, must be a valid FavoriteType. |
| `favoriteGroupName` | [`FavoriteName`](schemas/d-f.md#schema-favoritename) | ✓ | The name of the group to fetch, must be a name of a FavoriteGroup. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Success response after clearing a favorite group. | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/favorite/group/{favoriteGroupType}/{favoriteGroupName}/{userId}` { #op-get-favorite-group-favoritegrouptype-favoritegroupname-userid }

**Show Favorite Group**  
`operationId: getFavoriteGroup` · auth: auth cookie

Fetch information about a specific favorite group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroupType` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ | The type of group to fetch, must be a valid FavoriteType. |
| `favoriteGroupName` | [`FavoriteName`](schemas/d-f.md#schema-favoritename) | ✓ | The name of the group to fetch, must be a name of a FavoriteGroup. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FavoriteGroup`](schemas/d-f.md#schema-favoritegroup) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/favorite/group/{favoriteGroupType}/{favoriteGroupName}/{userId}` { #op-put-favorite-group-favoritegrouptype-favoritegroupname-userid }

**Update Favorite Group**  
`operationId: updateFavoriteGroup` · auth: auth cookie

Update information about a specific favorite group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroupType` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ | The type of group to fetch, must be a valid FavoriteType. |
| `favoriteGroupName` | [`FavoriteName`](schemas/d-f.md#schema-favoritename) | ✓ | The name of the group to fetch, must be a name of a FavoriteGroup. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`UpdateFavoriteGroupRequest`](schemas/s-u.md#schema-updatefavoritegrouprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  | Tags on FavoriteGroups are believed to do nothing. |
| `visibility` | [`FavoriteGroupVisibility`](schemas/d-f.md#schema-favoritegroupvisibility) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UpdateFavoriteGroupResponse`](schemas/s-u.md#schema-updatefavoritegroupresponse) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/favorite/groups` { #op-get-favorite-groups }

**List Favorite Groups**  
`operationId: getFavoriteGroups` · auth: auth cookie

Return a list of favorite groups owned by a user. Returns the same information as `getFavoriteGroups`.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `type` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) |  | Filter to a single favorite group type. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Target user to see information on, admin-only. |
| `ownerId` | string |  | The user whose favorite groups to return. Must be a user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FavoriteGroup`](schemas/d-f.md#schema-favoritegroup)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/favorites` { #op-get-favorites }

**List Favorites**  
`operationId: getFavorites` · auth: auth cookie

Returns a list of favorites.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `type` | string |  | The type of favorites to return, FavoriteType. |
| `tag` | [`Tag`](schemas/s-u.md#schema-tag) |  | Tags to include (comma-separated). Any of the tags needs to be present. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Favorite`](schemas/d-f.md#schema-favorite)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/favorites` { #op-post-favorites }

**Add Favorite**  
`operationId: addFavorite` · auth: auth cookie

Add a new favorite. Friend groups are named `group_0` through `group_3`. Avatar and World groups are named `avatars1` to `avatars4` and `worlds1` to `worlds4`. You cannot add people whom you are not friends with to your friends list. Destroying a friendship removes the person as favorite on both sides.

*Request body* (`application/json`) — [`AddFavoriteRequest`](schemas/a-c.md#schema-addfavoriterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ | Must be either AvatarID, WorldID or UserID. |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | Tags indicate which group this favorite belongs to. Adding multiple groups makes it show up in all. Removing it from one in that case removes it from all. |
| `type` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Favorite`](schemas/d-f.md#schema-favorite) |
| `400` | Error response when trying favorite someone or something when already having it/them favorited. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying favorite someone whom you are not friends with. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/favorites/groups/{favoriteGroupType}` { #op-get-favorites-groups-favoritegrouptype }

**List Favorite Groups By Type**  
`operationId: getFavoriteGroupsByType` · auth: auth cookie

List a user's favorite groups of one type.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroupType` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ | The type of group to fetch, must be a valid FavoriteType. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `ownerId` | string |  | The user whose favorite groups to return. Must be a user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FavoriteGroupList`](schemas/d-f.md#schema-favoritegrouplist) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/favorites/groups/{favoriteGroupType}/{favoriteGroupName}` { #op-get-favorites-groups-favoritegrouptype-favoritegroupname }

**List Favorite Group Contents**  
`operationId: getFavoriteGroupContents` · auth: auth cookie

List the favorites in a group, each alongside the object it points at.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroupType` | [`FavoriteType`](schemas/d-f.md#schema-favoritetype) | ✓ | The type of group to fetch, must be a valid FavoriteType. |
| `favoriteGroupName` | [`FavoriteName`](schemas/d-f.md#schema-favoritename) | ✓ | The name of the group to fetch, must be a name of a FavoriteGroup. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `ownerId` | string |  | The user whose favorite group to return. Must be a user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the favorites in a group, each alongside the object it points at. | [`FavoriteGroupContents`](schemas/d-f.md#schema-favoritegroupcontents) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/favorites/{favoriteId}` { #op-delete-favorites-favoriteid }

**Remove Favorite**  
`operationId: removeFavorite` · auth: auth cookie

Remove a favorite from your favorites list.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | [`FavoriteID`](schemas/d-f.md#schema-favoriteid) | ✓ | Must be a valid favorite ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Success response after removing a favorite. | [`Success`](schemas/s-u.md#schema-success) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
