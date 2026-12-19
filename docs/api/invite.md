# Invite

Invite Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-post">POST</span> `/invite/myself/to/{worldId}:{instanceId}` { #op-post-invite-myself-to-worldid-instanceid }

**Invite Myself To Instance**  
`operationId: inviteMyselfTo` · auth: auth cookie

Sends self an invite to an instance

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SentNotification`](schemas/s-u.md#schema-sentnotification) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/invite/{notificationId}/response` { #op-post-invite-notificationid-response }

**Respond Invite**  
`operationId: respondInvite` · auth: auth cookie

Respond to an invite or invite request without accepting it. `:notificationId` is the ID of the requesting notification. In case the notification being replied to is an invite, the `responseSlot` refers to a response message from the the `message` collection. In case the notification is an invite request, it will refer to one from the `requestResponse` collection instead.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Request body* (`application/json`) (required) — [`InviteResponse`](schemas/g-i.md#schema-inviteresponse)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `responseSlot` | integer | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `400` | Error response when trying to respond to an invite and something went wrong. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/invite/{notificationId}/response/photo` { #op-post-invite-notificationid-response-photo }

**Respond Invite with photo**  
`operationId: respondInviteWithPhoto` · auth: auth cookie

Respond with photo to an invite or invite request without accepting it. `:notificationId` is the ID of the requesting notification. In case the notification being replied to is an invite, the `responseSlot` refers to a response message from the the `message` collection. In case the notification is an invite request, it will refer to one from the `requestResponse` collection instead.'

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Request body* (`multipart/form-data`) (required) — [`RespondInviteWithPhotoRequest`](schemas/p-r.md#schema-respondinvitewithphotorequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`InviteResponse`](schemas/g-i.md#schema-inviteresponse) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `400` | Error response when trying to respond to an invite and something went wrong. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/invite/{userId}` { #op-post-invite-userid }

**Invite User**  
`operationId: inviteUser` · auth: auth cookie

Sends an invite to a user. Returns the Notification of type `invite` that was sent.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`InviteRequest`](schemas/g-i.md#schema-inviterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ |  |
| `messageSlot` | integer |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SentNotification`](schemas/s-u.md#schema-sentnotification) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to invite someone whom you are not friends with. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/invite/{userId}/photo` { #op-post-invite-userid-photo }

**Invite User with photo**  
`operationId: inviteUserWithPhoto` · auth: auth cookie

Sends an photo invite to a user. Returns the Notification of type `invite` that was sent.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`multipart/form-data`) (required) — [`InviteUserWithPhotoRequest`](schemas/g-i.md#schema-inviteuserwithphotorequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`InviteRequest`](schemas/g-i.md#schema-inviterequest) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SentNotification`](schemas/s-u.md#schema-sentnotification) |
| `403` | Error response when trying to invite someone whom you are not friends with. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/message/{userId}/{messageType}` { #op-get-message-userid-messagetype }

**List Invite Messages**  
`operationId: getInviteMessages` · auth: auth cookie

Returns a list of all the users Invite Messages. Admin Credentials are required to view messages of other users! Message type refers to a different collection of messages, used during different types of responses. * `message` = Message during a normal invite * `response` = Message when replying to a message * `request` = Message when requesting an invite * `requestResponse` = Message when replying to a request for invite

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `messageType` | [`InviteMessageType`](schemas/g-i.md#schema-invitemessagetype) | ✓ | The type of message to fetch, must be a valid InviteMessageType. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InviteMessage`](schemas/g-i.md#schema-invitemessage)[] |
| `400` | Error response when trying to update an Invite Message with an invalid slot number. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/message/{userId}/{messageType}/{slot}` { #op-delete-message-userid-messagetype-slot }

**Reset Invite Message**  
`operationId: resetInviteMessage` · auth: auth cookie

Resets a single Invite Message back to its original message, and then returns a list of all of them. Admin Credentials are required to update messages of other users! Resetting a message respects the rate-limit, so it is not possible to reset within the 60 minutes countdown. Resetting it does however not set the rate-limit to 60 like when editing it. It is possible to edit it right after resetting it. Trying to edit a message before the cooldown timer expires results in a 429 "Too Fast Error". Message type refers to a different collection of messages, used during different types of responses.…

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `messageType` | [`InviteMessageType`](schemas/g-i.md#schema-invitemessagetype) | ✓ | The type of message to fetch, must be a valid InviteMessageType. |
| `slot` | integer | ✓ | The message slot to fetch of a given message type. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InviteMessage`](schemas/g-i.md#schema-invitemessage)[] |
| `400` | Error response when trying to update an Invite Message with an invalid slot number. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when trying to reset an Invite Message whose slot doesn't exist. | [`Error`](schemas/d-f.md#schema-error) |
| `429` | Error response when trying to update an Invite Message before the cooldown has expired. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/message/{userId}/{messageType}/{slot}` { #op-get-message-userid-messagetype-slot }

**Get Invite Message**  
`operationId: getInviteMessage` · auth: auth cookie

Returns a single Invite Message. This returns the exact same information but less than `getInviteMessages`. Admin Credentials are required to view messages of other users! Message type refers to a different collection of messages, used during different types of responses. * `message` = Message during a normal invite * `response` = Message when replying to a message * `request` = Message when requesting an invite * `requestResponse` = Message when replying to a request for invite

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `messageType` | [`InviteMessageType`](schemas/g-i.md#schema-invitemessagetype) | ✓ | The type of message to fetch, must be a valid InviteMessageType. |
| `slot` | integer | ✓ | The message slot to fetch of a given message type. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InviteMessage`](schemas/g-i.md#schema-invitemessage) |
| `400` | Error response when trying to get an Invite Message with a negative slot number. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when trying to get an Invite Message with a too high slot number. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/message/{userId}/{messageType}/{slot}` { #op-put-message-userid-messagetype-slot }

**Update Invite Message**  
`operationId: updateInviteMessage` · auth: auth cookie

Updates a single Invite Message and then returns a list of all of them. Admin Credentials are required to update messages of other users! Updating a message automatically sets the cooldown timer to 60 minutes. Trying to edit a message before the cooldown timer expires results in a 429 "Too Fast Error". Message type refers to a different collection of messages, used during different types of responses. * `message` = Message during a normal invite * `response` = Message when replying to a message * `request` = Message when requesting an invite * `requestResponse` = Message when replying to a req…

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `messageType` | [`InviteMessageType`](schemas/g-i.md#schema-invitemessagetype) | ✓ | The type of message to fetch, must be a valid InviteMessageType. |
| `slot` | integer | ✓ | The message slot to fetch of a given message type. |

*Request body* (`application/json`) — [`UpdateInviteMessageRequest`](schemas/s-u.md#schema-updateinvitemessagerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `message` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InviteMessage`](schemas/g-i.md#schema-invitemessage)[] |
| `400` | Error response when trying to update an Invite Message with an invalid slot number. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing authorization to perform that action. | [`Error`](schemas/d-f.md#schema-error) |
| `429` | Error response when trying to update an Invite Message before the cooldown has expired. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/requestInvite/{userId}` { #op-post-requestinvite-userid }

**Request Invite**  
`operationId: requestInvite` · auth: auth cookie

Requests an invite from a user. Returns the Notification of type `requestInvite` that was sent.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`RequestInviteRequest`](schemas/p-r.md#schema-requestinviterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `requestSlot` | integer |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `403` | Error response when trying to invite someone whom you are not friends with. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/requestInvite/{userId}/photo` { #op-post-requestinvite-userid-photo }

**Request Invite with photo**  
`operationId: requestInviteWithPhoto` · auth: auth cookie

Requests with photo an invite from a user. Returns the Notification of type `requestInvite` that was sent.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`multipart/form-data`) — [`RequestInviteWithPhotoRequest`](schemas/p-r.md#schema-requestinvitewithphotorequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`RequestInviteRequest`](schemas/p-r.md#schema-requestinviterequest) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Notification`](schemas/m-o.md#schema-notification) |
| `403` | Error response when trying to invite someone whom you are not friends with. | [`Error`](schemas/d-f.md#schema-error) |

---
