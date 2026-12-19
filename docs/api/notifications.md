# Notifications

Notifications Docs

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth/user/notifications` { #op-get-auth-user-notifications }

**List Notifications**  
`operationId: getNotifications` · auth: auth cookie · ✅ **capture-confirmed**

Retrieve all of the current user's notifications.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `type` | string |  | Only send notifications of this type (can use `all` for all). This parameter no longer does anything, and is deprecated. |
| `sent` | boolean |  | Return notifications sent by the user. Must be false or omitted. |
| `hidden` | boolean |  | Whether to return hidden or non-hidden notifications. True only allowed on type `friendRequest`. |
| `after` | string |  | Only return notifications sent after this Date. Ignored if type is `friendRequest`. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/notifications/clear` { #op-put-auth-user-notifications-clear }

**Clear All Notifications**  
`operationId: clearNotifications` · auth: auth cookie

Clear **all** notifications.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/auth/user/notifications/{notificationId}` { #op-get-auth-user-notifications-notificationid }

**Show notification**  
`operationId: getNotification` · auth: auth cookie

Get a notification by notification `not_` ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/notifications/{notificationId}/accept` { #op-put-auth-user-notifications-notificationid-accept }

**Accept Friend Request**  
`operationId: acceptFriendRequest` · auth: auth cookie

Accept a friend request by notification `frq_` ID. Friend requests can be found using the NotificationsAPI `getNotifications` by filtering of type `friendRequest`.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when trying to accept a non-existent friend request. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/notifications/{notificationId}/hide` { #op-put-auth-user-notifications-notificationid-hide }

**Delete Notification**  
`operationId: deleteNotification` · auth: auth cookie

Delete a notification.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Response from successfully hiding a notification. | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/auth/user/notifications/{notificationId}/see` { #op-put-auth-user-notifications-notificationid-see }

**Mark Notification As Read**  
`operationId: markNotificationAsRead` · auth: auth cookie

Mark a notification as seen.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/notifications` { #op-delete-notifications }

**Delete All NotificationV2s**  
`operationId: deleteAllNotificationV2s` · auth: auth cookie

Delete all of the current user's notifications.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/notifications` { #op-get-notifications }

**List NotificationV2s**  
`operationId: getNotificationV2s` · auth: auth cookie

Retrieve all of the current user's notifications.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `limit` | integer |  | The maximum number of notifications to get. The route returns no more than one page, and takes no offset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a list of NotificationV2 objects. | [`NotificationV2`](schemas/m-o.md#schema-notificationv2)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/notifications/{notificationId}` { #op-delete-notifications-notificationid }

**Delete NotificationV2**  
`operationId: deleteNotificationV2` · auth: auth cookie

Delete a specific notification

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Error response when trying to perform an invalid operations on a notification. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/notifications/{notificationId}` { #op-get-notifications-notificationid }

**Get NotificationV2**  
`operationId: getNotificationV2` · auth: auth cookie · **DEPRECATED**

Get a specific notification. Appears to require admin credentials by default. Expect a 403 Forbidden error response for normal users.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single NotificationV2 object. | [`NotificationV2`](schemas/m-o.md#schema-notificationv2) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing Administrator credentials. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/notifications/{notificationId}/reply` { #op-post-notifications-notificationid-reply }

**Reply NotificationV2**  
`operationId: replyNotificationV2` · auth: auth cookie

Reply to a specific notification

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Request body* (`application/json`) (required) — [`ReplyNotificationV2Request`](schemas/p-r.md#schema-replynotificationv2request)


*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single NotificationV2 object. | [`NotificationV2`](schemas/m-o.md#schema-notificationv2) |
| `400` | Error response when trying to perform an invalid operations on a notification. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/notifications/{notificationId}/respond` { #op-post-notifications-notificationid-respond }

**Respond NotificationV2**  
`operationId: respondNotificationV2` · auth: auth cookie

Respond to a specific notification

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Request body* (`application/json`) (required) — [`RespondNotificationV2Request`](schemas/p-r.md#schema-respondnotificationv2request)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `responseData` | string |  | default `` |
| `responseType` | [`NotificationV2ResponseType`](schemas/m-o.md#schema-notificationv2responsetype) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single NotificationV2 object. | [`NotificationV2`](schemas/m-o.md#schema-notificationv2) |
| `400` | Error response when trying to perform an invalid operations on a notification. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/notifications/{notificationId}/see` { #op-post-notifications-notificationid-see }

**Acknowledge NotificationV2**  
`operationId: acknowledgeNotificationV2` · auth: auth cookie

Acknowledge a specific notification

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single NotificationV2 object. | [`NotificationV2`](schemas/m-o.md#schema-notificationv2) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
