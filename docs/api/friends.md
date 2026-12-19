# Friends

Friends Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth/user/friends` { #op-get-auth-user-friends }

**List Friends**  
`operationId: getFriends` · auth: auth cookie · ✅ **capture-confirmed**

List information about friends.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offline` | boolean |  | Returns *only* offline users if true, returns only online and active users if false |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedUserFriend`](schemas/j-l.md#schema-limiteduserfriend)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/auth/user/friends/{userId}` { #op-delete-auth-user-friends-userid }

**Unfriend**  
`operationId: unfriend` · auth: auth cookie

Unfriend a user by ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Error response when trying to unfriend someone who is not a friend. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/user/{userId}/friendRequest` { #op-delete-user-userid-friendrequest }

**Delete Friend Request**  
`operationId: deleteFriendRequest` · auth: auth cookie

Deletes an outgoing pending friend request to another user. To delete an incoming friend request, use the `deleteNotification` endpoint instead.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when trying to delete a non-existent friend-request. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/user/{userId}/friendRequest` { #op-post-user-userid-friendrequest }

**Send Friend Request**  
`operationId: friend` · auth: auth cookie

Send a friend request to another user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `400` | Bad request error response when sending a friend request | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |
| `429` | Error response when sending friend requests faster than the account is allowed to. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/friendStatus` { #op-get-user-userid-friendstatus }

**Check Friend Status**  
`operationId: getFriendStatus` · auth: auth cookie

Retrieve if the user is currently a friend with a given user, if they have an outgoing friend request, and if they have an incoming friend request. The proper way to receive and accept friend request is by checking if the user has an incoming `Notification` of type `friendRequest`, and then accepting that notification.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FriendStatus`](schemas/d-f.md#schema-friendstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/users/{userId}/boop` { #op-post-users-userid-boop }

**Send Boop**  
`operationId: boop` · auth: auth cookie

Send a boop to another user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`BoopRequest`](schemas/a-c.md#schema-booprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `emojiId` | [`EmojiID`](schemas/d-f.md#schema-emojiid) |  |  |
| `emojiVersion` | integer |  |  |
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Error response when trying to unfriend someone who is not a friend. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
