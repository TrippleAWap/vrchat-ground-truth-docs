# Schemas `M-O`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `MIMEType` { #schema-mimetype }

Enum: `application/gzip`, `application/octet-stream`, `application/x-avatar`, `application/x-prop`, `application/x-rsync-delta`, `application/x-rsync-signature`, `application/x-world`, `image/bmp`, `image/gif`, `image/jpeg`, `image/jpg`, `image/png`, `image/svg+xml`, `image/tiff`, `image/webp`


#### `ModerateUserRequest` { #schema-moderateuserrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `moderated` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `type` | [`PlayerModerationType`](p-r.md#schema-playermoderationtype) | ✓ |  |


#### `ModerationID` { #schema-moderationid }

Type: `string`


#### `ModerationReport` { #schema-moderationreport }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string | ✓ | Valid values are the keys of the object `$.reportOptions[type]` from `GET /config`. Descriptions of these are found at `$.reportCategories[type]`. |
| `contentId` | string | ✓ |  |
| `contentName` | string | ✓ |  |
| `contentThumbnailImageUrl` | string | ✓ |  |
| `created` | string (date-time) | ✓ |  |
| `description` | string | ✓ | The subjective reason for the report |
| `evidenceRequired` | boolean | ✓ |  |
| `id` | [`ModerationReportID`](m-o.md#schema-moderationreportid) | ✓ |  |
| `reason` | string | ✓ | Valid values are the strings in the array `$.reportOptions[type][category]` from `GET /config`. Descriptions of these are found at `$.reportReasons[type]`. |
| `supportRequired` | boolean | ✓ |  |
| `type` | string | ✓ | Valid values are the keys of the object `$.reportOptions` from `GET /config`. |


#### `ModerationReportID` { #schema-moderationreportid }

Type: `string`


#### `MutualFriend` { #schema-mutualfriend }

User object received when querying mutual friends

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `displayName` | string | ✓ |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `nameplateEffect` | string |  |  |
| `profileEffect` | string |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |


#### `Mutuals` { #schema-mutuals }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `friends` | integer | ✓ | default `0` |
| `groups` | integer | ✓ | default `0` |


#### `Notification` { #schema-notification }

A notification. The shape of `details` depends on `type`.


#### `NotificationBase` { #schema-notificationbase }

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


#### `NotificationBoop` { #schema-notificationboop }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationDetailBoop` { #schema-notificationdetailboop }

Either inventoryItemId by itself, or emojiId with optional emojiVersion

| Field | Type | Req | Description |
|---|---|:--:|---|
| `emojiId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `emojiVersion` | integer |  |  |
| `inventoryItemId` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) |  |  |


#### `NotificationDetailFriendRequest` { #schema-notificationdetailfriendrequest }

Type: `object`


#### `NotificationDetailInvite` { #schema-notificationdetailinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `inviteMessage` | string |  |  |
| `worldId` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `worldName` | string | ✓ |  |


#### `NotificationDetailInviteResponse` { #schema-notificationdetailinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `inResponseTo` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |
| `responseMessage` | string | ✓ |  |


#### `NotificationDetailMessage` { #schema-notificationdetailmessage }

Type: `object`


#### `NotificationDetailRequestInvite` { #schema-notificationdetailrequestinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `platform` | [`Platform`](p-r.md#schema-platform) |  | TODO: Does this still exist? |
| `requestMessage` | string |  | Used when using InviteMessage Slot. |


#### `NotificationDetailRequestInviteResponse` { #schema-notificationdetailrequestinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `inResponseTo` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |
| `requestMessage` | string |  | Used when using InviteMessage Slot. |


#### `NotificationDetailVoteToKick` { #schema-notificationdetailvotetokick }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `initiatorUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `userToKickId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `NotificationDisplayCategory` { #schema-notificationdisplaycategory }

Type: `string`


#### `NotificationEmpty` { #schema-notificationempty }

A notification that carries no payload, serialized as `{}`. Constrained so it cannot also match a populated branch of the union it appears in.

Type: `object`


#### `NotificationFriendRequest` { #schema-notificationfriendrequest }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationID` { #schema-notificationid }

Type: `string`


#### `NotificationInvite` { #schema-notificationinvite }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationInviteResponse` { #schema-notificationinviteresponse }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationMessage` { #schema-notificationmessage }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationRequestInvite` { #schema-notificationrequestinvite }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationRequestInviteResponse` { #schema-notificationrequestinviteresponse }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationUnknown` { #schema-notificationunknown }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `NotificationV2` { #schema-notificationv2 }

A notification. The shape of `data` depends on `type`.


#### `NotificationV2Base` { #schema-notificationv2base }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canDelete` | boolean | ✓ |  |
| `category` | [`NotificationV2Category`](m-o.md#schema-notificationv2category) | ✓ |  |
| `createdAt` | string (date-time) | ✓ |  |
| `details` | [`NotificationV2DetailsBoop`](m-o.md#schema-notificationv2detailsboop) |  |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `displayData` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `expiresAt` | string (date-time) | ✓ |  |
| `expiryAfterSeen` | integer | ✓ |  |
| `id` | string | ✓ |  |
| `ignoreDND` | boolean | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isSystem` | boolean | ✓ |  |
| `link` | string | ✓ |  |
| `linkText` | string | ✓ |  |
| `linkTextKey` | string | ✓ |  |
| `message` | string | ✓ |  |
| `messageKey` | string |  |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `relatedNotificationsId` | string | ✓ |  |
| `requireSeen` | boolean | ✓ |  |
| `responses` | [`NotificationV2Response`](m-o.md#schema-notificationv2response)[] | ✓ |  |
| `seen` | boolean | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `senderUsername` | string | ✓ |  |
| `title` | string | ✓ |  |
| `titleKey` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `version` | integer | ✓ | default `2` |


#### `NotificationV2Category` { #schema-notificationv2category }

Type: `string`


#### `NotificationV2Data` { #schema-notificationv2data }


#### `NotificationV2DataBadgeEarned` { #schema-notificationv2databadgeearned }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `badgeDescription` | string | ✓ |  |
| `badgeId` | [`BadgeID`](a-c.md#schema-badgeid) | ✓ |  |
| `badgeName` | string | ✓ |  |


#### `NotificationV2DataBoop` { #schema-notificationv2databoop }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `boopingUserDisplayName` | string | ✓ |  |


#### `NotificationV2DataEventAnnouncement` { #schema-notificationv2dataeventannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ownerId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |
| `ownerName` | string | ✓ |  |
| `title` | string | ✓ |  |


#### `NotificationV2DataGroupAnnouncement` { #schema-notificationv2datagroupannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `announcementTitle` | string | ✓ |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |
| `groupName` | string | ✓ |  |


#### `NotificationV2DataGroupInformative` { #schema-notificationv2datagroupinformative }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |
| `groupName` | string | ✓ |  |
| `transferTargetDisplayName` | string |  |  |


#### `NotificationV2DataGroupInvite` { #schema-notificationv2datagroupinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupName` | string | ✓ |  |
| `managerUserDisplayName` | string | ✓ |  |


#### `NotificationV2DataGroupTransfer` { #schema-notificationv2datagrouptransfer }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupName` | string | ✓ |  |
| `ownerUserDisplayName` | string | ✓ |  |


#### `NotificationV2DetailsBoop` { #schema-notificationv2detailsboop }

Either inventoryItemId by itself, or emojiId with optional emojiVersion

| Field | Type | Req | Description |
|---|---|:--:|---|
| `emojiId` | [`EmojiID`](d-f.md#schema-emojiid) | ✓ |  |
| `emojiVersion` | integer | ✓ |  |
| `inventoryItemId` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) | ✓ |  |


#### `NotificationV2GroupAnnouncement` { #schema-notificationv2groupannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canDelete` | boolean | ✓ |  |
| `category` | [`NotificationV2Category`](m-o.md#schema-notificationv2category) | ✓ |  |
| `createdAt` | string (date-time) | ✓ |  |
| `details` | [`NotificationV2DetailsBoop`](m-o.md#schema-notificationv2detailsboop) |  |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `displayData` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `expiresAt` | string (date-time) | ✓ |  |
| `expiryAfterSeen` | integer | ✓ |  |
| `id` | string | ✓ |  |
| `ignoreDND` | boolean | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isSystem` | boolean | ✓ |  |
| `link` | string | ✓ |  |
| `linkText` | string | ✓ |  |
| `linkTextKey` | string | ✓ |  |
| `message` | string | ✓ |  |
| `messageKey` | string |  |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `relatedNotificationsId` | string | ✓ |  |
| `requireSeen` | boolean | ✓ |  |
| `responses` | [`NotificationV2Response`](m-o.md#schema-notificationv2response)[] | ✓ |  |
| `seen` | boolean | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `senderUsername` | string | ✓ |  |
| `title` | string | ✓ |  |
| `titleKey` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `version` | integer | ✓ | default `2` |
| `data` | [`NotificationV2DataGroupAnnouncement`](m-o.md#schema-notificationv2datagroupannouncement) | ✓ |  |
| `type` | string | ✓ |  |


#### `NotificationV2GroupInvite` { #schema-notificationv2groupinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canDelete` | boolean | ✓ |  |
| `category` | [`NotificationV2Category`](m-o.md#schema-notificationv2category) | ✓ |  |
| `createdAt` | string (date-time) | ✓ |  |
| `details` | [`NotificationV2DetailsBoop`](m-o.md#schema-notificationv2detailsboop) |  |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `displayData` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `expiresAt` | string (date-time) | ✓ |  |
| `expiryAfterSeen` | integer | ✓ |  |
| `id` | string | ✓ |  |
| `ignoreDND` | boolean | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isSystem` | boolean | ✓ |  |
| `link` | string | ✓ |  |
| `linkText` | string | ✓ |  |
| `linkTextKey` | string | ✓ |  |
| `message` | string | ✓ |  |
| `messageKey` | string |  |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `relatedNotificationsId` | string | ✓ |  |
| `requireSeen` | boolean | ✓ |  |
| `responses` | [`NotificationV2Response`](m-o.md#schema-notificationv2response)[] | ✓ |  |
| `seen` | boolean | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `senderUsername` | string | ✓ |  |
| `title` | string | ✓ |  |
| `titleKey` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `version` | integer | ✓ | default `2` |
| `data` | [`NotificationV2DataGroupInvite`](m-o.md#schema-notificationv2datagroupinvite) | ✓ |  |
| `type` | string | ✓ |  |


#### `NotificationV2Response` { #schema-notificationv2response }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | string | ✓ |  |
| `icon` | [`NotificationV2ResponseIcon`](m-o.md#schema-notificationv2responseicon) | ✓ |  |
| `text` | string | ✓ |  |
| `textKey` | string | ✓ |  |
| `type` | [`NotificationV2ResponseType`](m-o.md#schema-notificationv2responsetype) | ✓ |  |


#### `NotificationV2ResponseIcon` { #schema-notificationv2responseicon }

Type: `string`


#### `NotificationV2ResponseType` { #schema-notificationv2responsetype }

Type: `string`


#### `NotificationV2Type` { #schema-notificationv2type }

Type: `string`


#### `NotificationV2Unknown` { #schema-notificationv2unknown }

A notification whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canDelete` | boolean | ✓ |  |
| `category` | [`NotificationV2Category`](m-o.md#schema-notificationv2category) | ✓ |  |
| `createdAt` | string (date-time) | ✓ |  |
| `details` | [`NotificationV2DetailsBoop`](m-o.md#schema-notificationv2detailsboop) |  |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `displayData` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `expiresAt` | string (date-time) | ✓ |  |
| `expiryAfterSeen` | integer | ✓ |  |
| `id` | string | ✓ |  |
| `ignoreDND` | boolean | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isSystem` | boolean | ✓ |  |
| `link` | string | ✓ |  |
| `linkText` | string | ✓ |  |
| `linkTextKey` | string | ✓ |  |
| `message` | string | ✓ |  |
| `messageKey` | string |  |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `relatedNotificationsId` | string | ✓ |  |
| `requireSeen` | boolean | ✓ |  |
| `responses` | [`NotificationV2Response`](m-o.md#schema-notificationv2response)[] | ✓ |  |
| `seen` | boolean | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `senderUsername` | string | ✓ |  |
| `title` | string | ✓ |  |
| `titleKey` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `version` | integer | ✓ | default `2` |
| `data` | [`NotificationV2Data`](m-o.md#schema-notificationv2data) | ✓ |  |
| `type` | [`NotificationV2Type`](m-o.md#schema-notificationv2type) | ✓ |  |


#### `NotificationVoteToKick` { #schema-notificationvotetokick }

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
| `details` | string | ✓ | A JSON-encoded string. |
| `type` | string | ✓ |  |


#### `OAuthRedirectCode` { #schema-oauthredirectcode }

A short-lived code used to hand the current session to an OAuth redirect.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |


#### `OkStatus` { #schema-okstatus }

A status response consisting of solely a string description of whether the result of an operation was ok.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ok` | string | ✓ | The actual status itself — default `maybe?` |


#### `OkStatus2` { #schema-okstatus2 }

Another status response consisting of solely a string description of whether the result of an operation was ok.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `OK` | string | ✓ | The actual status itself |


#### `OrderOption` { #schema-orderoption }

Enum: `ascending`, `descending`


#### `OrderOptionShort` { #schema-orderoptionshort }

Enum: `asc`, `desc`


