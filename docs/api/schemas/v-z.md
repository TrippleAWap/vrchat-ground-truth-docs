# Schemas `V-Z`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `Verify2FAEmailCodeResult` { #schema-verify2faemailcoderesult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `verified` | boolean | ✓ |  |


#### `Verify2FAResult` { #schema-verify2faresult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `enabled` | boolean |  | default `True` |
| `verified` | boolean | ✓ |  |


#### `VerifyAuthTokenResult` { #schema-verifyauthtokenresult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ok` | boolean | ✓ |  |
| `token` | string | ✓ |  |


#### `WebsocketClearNotification` { #schema-websocketclearnotification }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `type` | string | ✓ |  |


#### `WebsocketContentRefresh` { #schema-websocketcontentrefresh }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actionType` | [`WebsocketContentRefreshActionType`](v-z.md#schema-websocketcontentrefreshactiontype) | ✓ |  |
| `contentType` | [`WebsocketContentRefreshContentType`](v-z.md#schema-websocketcontentrefreshcontenttype) | ✓ |  |
| `fileId` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `itemId` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) | ✓ |  |
| `itemType` | [`InventoryItemType`](g-i.md#schema-inventoryitemtype) | ✓ |  |


#### `WebsocketContentRefreshActionType` { #schema-websocketcontentrefreshactiontype }

Enum: `add`, `created`, `delete`, `deleted`


#### `WebsocketContentRefreshContentType` { #schema-websocketcontentrefreshcontenttype }

Type: `string`


#### `WebsocketContentRefreshEncoded` { #schema-websocketcontentrefreshencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketEconomyUpdate` { #schema-websocketeconomyupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `dirtyPurchases` | boolean | ✓ |  |


#### `WebsocketEconomyUpdateEncoded` { #schema-websocketeconomyupdateencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendActive` { #schema-websocketfriendactive }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendActiveEncoded` { #schema-websocketfriendactiveencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendAdd` { #schema-websocketfriendadd }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendAddEncoded` { #schema-websocketfriendaddencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendDelete` { #schema-websocketfrienddelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendDeleteEncoded` { #schema-websocketfrienddeleteencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendLocation` { #schema-websocketfriendlocation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canRequestInvite` | boolean | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `travelingToLocation` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |


#### `WebsocketFriendLocationEncoded` { #schema-websocketfriendlocationencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendOffline` { #schema-websocketfriendoffline }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendOfflineEncoded` { #schema-websocketfriendofflineencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendOnline` { #schema-websocketfriendonline }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canRequestInvite` | boolean | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendOnlineEncoded` { #schema-websocketfriendonlineencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketFriendUpdate` { #schema-websocketfriendupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketFriendUpdateEncoded` { #schema-websocketfriendupdateencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketGroupJoined` { #schema-websocketgroupjoined }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |


#### `WebsocketGroupJoinedEncoded` { #schema-websocketgroupjoinedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketGroupLeft` { #schema-websocketgroupleft }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |


#### `WebsocketGroupLeftEncoded` { #schema-websocketgroupleftencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketGroupMemberUpdated` { #schema-websocketgroupmemberupdated }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `member` | [`GroupMemberLimitedUser`](g-i.md#schema-groupmemberlimiteduser) | ✓ |  |


#### `WebsocketGroupMemberUpdatedEncoded` { #schema-websocketgroupmemberupdatedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketGroupRoleUpdated` { #schema-websocketgrouproleupdated }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `role` | [`GroupRole`](g-i.md#schema-grouprole) | ✓ |  |


#### `WebsocketGroupRoleUpdatedEncoded` { #schema-websocketgrouproleupdatedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketHideNotification` { #schema-websockethidenotification }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketInstanceClosed` { #schema-websocketinstanceclosed }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceLocation` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |


#### `WebsocketInstanceClosedEncoded` { #schema-websocketinstanceclosedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketInstanceQueueJoined` { #schema-websocketinstancequeuejoined }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceLocation` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `position` | integer | ✓ |  |


#### `WebsocketInstanceQueueJoinedEncoded` { #schema-websocketinstancequeuejoinedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketInstanceQueueReady` { #schema-websocketinstancequeueready }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `expiry` | string (date-time) | ✓ |  |
| `instanceLocation` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |


#### `WebsocketInstanceQueueReadyEncoded` { #schema-websocketinstancequeuereadyencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketMessage` { #schema-websocketmessage }

A message received over the websocket. The shape of `content` depends on `type`.


#### `WebsocketMessageError` { #schema-websocketmessageerror }

A websocket message, which indicates that some sort of error has occurred

| Field | Type | Req | Description |
|---|---|:--:|---|
| `err` | string | ✓ |  |


#### `WebsocketMessageUnknown` { #schema-websocketmessageunknown }

A websocket message whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | [`Unknown`](s-u.md#schema-unknown) |  |  |
| `type` | string | ✓ |  |


#### `WebsocketMessageUntyped` { #schema-websocketmessageuntyped }

A websocket message whose `type` is unknown or missing


#### `WebsocketModifiedImageUpdate` { #schema-websocketmodifiedimageupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `needsProcessing` | boolean | ✓ |  |
| `pixelSize` | number | ✓ |  |
| `versionNumber` | number | ✓ |  |


#### `WebsocketModifiedImageUpdateEncoded` { #schema-websocketmodifiedimageupdateencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotification` { #schema-websocketnotification }

A notification delivered over the websocket. The shape of `details` depends on `type`.


#### `WebsocketNotificationDetailBoop` { #schema-websocketnotificationdetailboop }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailBoop`](m-o.md#schema-notificationdetailboop) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationDetailInvite` { #schema-websocketnotificationdetailinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailInvite`](m-o.md#schema-notificationdetailinvite) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationDetailInviteResponse` { #schema-websocketnotificationdetailinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailInviteResponse`](m-o.md#schema-notificationdetailinviteresponse) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationDetailRequestInvite` { #schema-websocketnotificationdetailrequestinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailRequestInvite`](m-o.md#schema-notificationdetailrequestinvite) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationDetailRequestInviteResponse` { #schema-websocketnotificationdetailrequestinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailRequestInviteResponse`](m-o.md#schema-notificationdetailrequestinviteresponse) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationDetailVoteToKick` { #schema-websocketnotificationdetailvotetokick }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailVoteToKick`](m-o.md#schema-notificationdetailvotetokick) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationEncoded` { #schema-websocketnotificationencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationUnknown` { #schema-websocketnotificationunknown }

A notification whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) |  | Not included in notification objects received from the REST API |
| `seen` | boolean |  | Not included in notification objects received from the Websocket API — default `False` |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`Unknown`](s-u.md#schema-unknown) |  |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationV2Delete` { #schema-websocketnotificationv2delete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | [`NotificationID`](m-o.md#schema-notificationid)[] | ✓ |  |
| `version` | integer | ✓ |  |


#### `WebsocketNotificationV2DeleteEncoded` { #schema-websocketnotificationv2deleteencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationV2Encoded` { #schema-websocketnotificationv2encoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketNotificationV2Update` { #schema-websocketnotificationv2update }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |
| `updates` | object | ✓ |  |
| `version` | integer | ✓ |  |


#### `WebsocketNotificationV2UpdateEncoded` { #schema-websocketnotificationv2updateencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketResponseNotification` { #schema-websocketresponsenotification }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `notificationId` | string | ✓ |  |
| `receiverId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `responseId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketResponseNotificationEncoded` { #schema-websocketresponsenotificationencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketSeeNotification` { #schema-websocketseenotification }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketUserBadgeAssigned` { #schema-websocketuserbadgeassigned }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `badge` | [`Badge`](a-c.md#schema-badge) | ✓ |  |


#### `WebsocketUserBadgeAssignedEncoded` { #schema-websocketuserbadgeassignedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketUserBadgeUnassigned` { #schema-websocketuserbadgeunassigned }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `badgeId` | [`BadgeID`](a-c.md#schema-badgeid) | ✓ |  |


#### `WebsocketUserBadgeUnassignedEncoded` { #schema-websocketuserbadgeunassignedencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketUserLocation` { #schema-websocketuserlocation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instance` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `travelingToLocation` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `user` | [`User`](s-u.md#schema-user) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketUserLocationEncoded` { #schema-websocketuserlocationencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketUserUpdate` { #schema-websocketuserupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `user` | [`WebsocketUserUpdateUser`](v-z.md#schema-websocketuserupdateuser) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `WebsocketUserUpdateEncoded` { #schema-websocketuserupdateencoded }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | string | ✓ |  |
| `type` | string | ✓ |  |


#### `WebsocketUserUpdateUser` { #schema-websocketuserupdateuser }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bio` | string | ✓ |  |
| `currentAvatar` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `currentAvatarImageUrl` | string | ✓ |  |
| `currentAvatarThumbnailImageUrl` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `fallbackAvatar` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `profilePicOverride` | string | ✓ |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `userIcon` | string | ✓ |  |
| `username` | string | ✓ |  |


#### `World` { #schema-world }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string | ✓ | The author's account of how AI was used in the world. Empty when the author gave none. |
| `authorIconUrl` | string |  |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `capacity` | integer | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `defaultContentSettings` | [`InstanceContentSettings`](g-i.md#schema-instancecontentsettings) |  |  |
| `description` | string | ✓ |  |
| `disabledPropAbilities` | string[] |  |  |
| `favorites` | integer |  | default `0` |
| `featured` | boolean | ✓ | default `False` |
| `heat` | integer | ✓ | default `0` |
| `id` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `instances` | Unknown[][] |  | Will always be an empty list when unauthenticated. |
| `isHypeTrainEligible` | boolean |  |  |
| `labsPublicationDate` | string | ✓ |  |
| `major_updated_at` | string (date-time) | ✓ |  |
| `name` | string | ✓ |  |
| `namespace` | string |  |  |
| `occupants` | integer |  | Will always be `0` when unauthenticated. — default `0` |
| `organization` | string | ✓ | default `vrchat` |
| `popularity` | integer | ✓ | default `0` |
| `previewYoutubeId` | string |  |  |
| `privateOccupants` | integer |  | Will always be `0` when unauthenticated. — default `0` |
| `publicOccupants` | integer |  | Will always be `0` when unauthenticated. — default `0` |
| `publicationDate` | string | ✓ |  |
| `recommendedCapacity` | integer | ✓ |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `slimInstances` | [`WorldSlimInstance`](v-z.md#schema-worldsliminstance)[] |  |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) |  |  |
| `supportedPlatforms` | [`Platform`](p-r.md#schema-platform)[] | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `udonProducts` | [`UdonProductId`](s-u.md#schema-udonproductid)[] |  |  |
| `unityPackages` | [`UnityPackage`](s-u.md#schema-unitypackage)[] |  | Empty if unauthenticated. |
| `updated_at` | string (date-time) | ✓ |  |
| `urlList` | string[] |  |  |
| `version` | integer | ✓ | default `0` |
| `visits` | integer | ✓ | default `0` |


#### `WorldFavoriteList` { #schema-worldfavoritelist }

A world favorite group as a public profile lists it, with a sample of its worlds' thumbnails.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `count` | integer | ✓ |  |
| `id` | [`FavoriteGroupID`](d-f.md#schema-favoritegroupid) | ✓ |  |
| `name` | string | ✓ |  |
| `thumbnails` | string[] | ✓ |  |


#### `WorldID` { #schema-worldid }

WorldID be "offline" on User profiles if you are not friends with that user.

Type: `string`


#### `WorldMetadata` { #schema-worldmetadata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `metadata` | [`WorldMetadataValue`](v-z.md#schema-worldmetadatavalue) | ✓ |  |


#### `WorldMetadataArray` { #schema-worldmetadataarray }

Type: `Unknown[]`


#### `WorldMetadataObject` { #schema-worldmetadataobject }

Type: `object`


#### `WorldMetadataValue` { #schema-worldmetadatavalue }


#### `WorldPublishStatus` { #schema-worldpublishstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canPublish` | boolean | ✓ | default `True` |


#### `WorldRating` { #schema-worldrating }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `value` | [`WorldRatingValue`](v-z.md#schema-worldratingvalue) \| null | ✓ |  |


#### `WorldRatingValue` { #schema-worldratingvalue }

Enum: `dislike`, `like`


#### `WorldSlimInstance` { #schema-worldsliminstance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `gameServerVersion` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `languageRatio` | [`InstanceLanguageRatio`](g-i.md#schema-instancelanguageratio) | ✓ |  |
| `n_users` | integer | ✓ |  |


