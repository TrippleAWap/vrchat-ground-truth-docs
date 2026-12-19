# Schemas `S-U`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `SearchAvatarsMarketplace` { #schema-searchavatarsmarketplace }

Enum: `all`, `free`, `paid`


#### `SearchAvatarsResult` { #schema-searchavatarsresult }


#### `SearchWorldsUser` { #schema-searchworldsuser }

Enum: `friends`, `me`


#### `SellerEligibility` { #schema-sellereligibility }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `eligible` | boolean | ✓ |  |


#### `SentNotification` { #schema-sentnotification }

A notification as its sender receives it back. The shape of `details` depends on `type`.


#### `SentNotificationBase` { #schema-sentnotificationbase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |


#### `SentNotificationBoop` { #schema-sentnotificationboop }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailBoop`](m-o.md#schema-notificationdetailboop) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationFriendRequest` { #schema-sentnotificationfriendrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailFriendRequest`](m-o.md#schema-notificationdetailfriendrequest) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationInvite` { #schema-sentnotificationinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailInvite`](m-o.md#schema-notificationdetailinvite) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationInviteResponse` { #schema-sentnotificationinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailInviteResponse`](m-o.md#schema-notificationdetailinviteresponse) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationMessage` { #schema-sentnotificationmessage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailMessage`](m-o.md#schema-notificationdetailmessage) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationRequestInvite` { #schema-sentnotificationrequestinvite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailRequestInvite`](m-o.md#schema-notificationdetailrequestinvite) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationRequestInviteResponse` { #schema-sentnotificationrequestinviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailRequestInviteResponse`](m-o.md#schema-notificationdetailrequestinviteresponse) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationUnknown` { #schema-sentnotificationunknown }

A sent notification whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`Unknown`](s-u.md#schema-unknown) | ✓ |  |
| `type` | string | ✓ |  |


#### `SentNotificationVoteToKick` { #schema-sentnotificationvotetokick }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `displayCategory` | [`NotificationDisplayCategory`](m-o.md#schema-notificationdisplaycategory) | ✓ |  |
| `id` | string | ✓ |  |
| `message` | string | ✓ |  |
| `receiverUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `senderUsername` | string |  | The name of the user who sent the notification. |
| `details` | [`NotificationDetailVoteToKick`](m-o.md#schema-notificationdetailvotetokick) | ✓ |  |
| `type` | string | ✓ |  |


#### `ServiceQueueStats` { #schema-servicequeuestats }

Statistics about the user's currently queued service request

| Field | Type | Req | Description |
|---|---|:--:|---|
| `estimatedServiceDurationSeconds` | integer | ✓ |  |


#### `ServiceStatus` { #schema-servicestatus }

Status information for a service request

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `id` | string | ✓ | The id of this service, NOT the id of the thing this service was requested for. |
| `progress` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `requesterUserId` | [`UserID`](s-u.md#schema-userid) | ✓ | The id of the user who requested this service. |
| `state` | string | ✓ |  |
| `subjectId` | string | ✓ | The id of the thing this service was requested for. |
| `subjectType` | string | ✓ | The kind of the thing this service was requested for. |
| `type` | string | ✓ | The kind of service that was requested. |
| `updated_at` | string (date-time) | ✓ |  |


#### `SetWorldRatingRequest` { #schema-setworldratingrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `value` | [`WorldRatingValue`](v-z.md#schema-worldratingvalue) | ✓ |  |


#### `ShareInventoryItemDirectRequest` { #schema-shareinventoryitemdirectrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `itemId` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) | ✓ |  |
| `users` | [`UserID`](s-u.md#schema-userid)[] | ✓ |  |


#### `SortOption` { #schema-sortoption }

Enum: `_created_at`, `_updated_at`, `contains`, `created`, `exact`, `favorites`, `heat`, `hotness`, `labsPublicationDate`, `magic`, `name`, `order`, `popularity`, `publicationDate`, `random`, `relevance`, `reportCount`, `reportScore`, `shuffle`, `trending`, `trust`, `updated`


#### `SortOptionAvatar` { #schema-sortoptionavatar }

Enum: `_created_at`, `_updated_at`, `contains`, `countMonthlySales`, `created`, `exact`, `listingDate`, `name`, `order`, `performance`, `random`, `relevance`, `shuffle`, `trendRank`, `updated`


#### `SortOptionProductPurchase` { #schema-sortoptionproductpurchase }

Enum: `expireDate`, `name`, `purchaseDate`


#### `SsoProvider` { #schema-ssoprovider }

A third-party service VRChat mints an SSO token for. Anything else is refused with "That is not a supported SSO provider."

Enum: `canny`, `furality`


#### `SsoToken` { #schema-ssotoken }

A token for a third-party service.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `token` | string | ✓ |  |


#### `Store` { #schema-store }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created` | string (date-time) |  |  |
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  | Only for store type group |
| `id` | [`StoreID`](s-u.md#schema-storeid) | ✓ |  |
| `listingIds` | [`ProductID`](p-r.md#schema-productid)[] |  | Only for store type world and group |
| `listings` | [`ProductListing`](p-r.md#schema-productlisting)[] |  | Only for store type world and group |
| `sellerDisplayName` | string | ✓ |  |
| `sellerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `shelfIds` | [`StoreShelfID`](s-u.md#schema-storeshelfid)[] |  | Only for store type house |
| `shelves` | [`StoreShelf`](s-u.md#schema-storeshelf)[] |  | Only for store type house |
| `storeContext` | [`StoreContext`](s-u.md#schema-storecontext) |  |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) | ✓ |  |
| `storeStatus` | string |  |  |
| `storeType` | [`StoreType`](s-u.md#schema-storetype) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updated` | string (date-time) |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  | Only for store type world |


#### `StoreContext` { #schema-storecontext }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | string | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |


#### `StoreID` { #schema-storeid }

Type: `string`


#### `StoreShelf` { #schema-storeshelf }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `highlightListing` | [`ProductListing`](p-r.md#schema-productlisting) |  |  |
| `highlightListingId` | [`ProductID`](p-r.md#schema-productid) |  |  |
| `id` | [`StoreShelfID`](s-u.md#schema-storeshelfid) | ✓ |  |
| `listingIds` | [`ProductID`](p-r.md#schema-productid)[] | ✓ |  |
| `listings` | [`ProductListing`](p-r.md#schema-productlisting)[] |  |  |
| `shelfBackgroundImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfClientBannerImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfDescription` | string | ✓ |  |
| `shelfIconImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfLayout` | [`StoreShelfLayout`](s-u.md#schema-storeshelflayout) | ✓ |  |
| `shelfMobileHeroBannerImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfMobileLogoImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfMobileSecondaryBannerImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfTabBackgroundImageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `shelfTitle` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |


#### `StoreShelfID` { #schema-storeshelfid }

Type: `string`


#### `StoreShelfLayout` { #schema-storeshelflayout }

Type: `string`


#### `StoreType` { #schema-storetype }

Enum: `group`, `house`, `world`


#### `StoreView` { #schema-storeview }

Enum: `all`, `draft`, `preview`, `public`, `publicPreview`


#### `SubmitModerationReportRequest` { #schema-submitmoderationreportrequest }

Pseudocode steps to build a request with a valid combination: request = {} config = json.parse(GET /config) valid_types = config.reportOptions.keys request.type = select_one(valid_types, (id) => { text: id, tooltip: "" }) valid_categories = config.reportOptions[request.type].keys request.category = select_one(valid_categories, (id) => config.reportCategories[id]) valid_reasons = config.reportOptions[request.type][request.category] request.reason = select_one(valid_reasons, (id) => config.reportReasons[id]) request.contentId = relevant_id_of_type(request.type) request.details = relevant_details_based_on_type(request.type) request.description = input_string()

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string | ✓ | Valid values are the keys of the object `$.reportOptions[type]` from `GET /config`. Descriptions of these are found at `$.reportCategories[type]`. |
| `contentId` | string | ✓ | The id of the user, group, world, avatar, inventory item, print, etc. being reported. |
| `description` | string |  | The subjective reason for the report |
| `details` | [`SubmitModerationReportRequestDetails`](s-u.md#schema-submitmoderationreportrequestdetails) |  | Relevant details specific to the type of the report. `fileId` is for the image file attached to an inventory item, such as an emoji. `holderId` is for the user who owns an inventory item, such as a emoji. |
| `reason` | string | ✓ | Valid values are the strings in the array `$.reportOptions[type][category]` from `GET /config`. Descriptions of these are found at `$.reportReasons[type]`. |
| `type` | string | ✓ | Valid values are the keys of the object `$.reportOptions` from `GET /config`. |


#### `SubmitModerationReportRequestDetails` { #schema-submitmoderationreportrequestdetails }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `holderId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `imageType` | string |  | Relevant detail for reports about image content, such as emoji. |
| `instanceAgeGated` | boolean |  | Relevant detail for reports taking place from within an instance. |
| `instanceType` | string |  | Relevant detail for reports taking place from within an instance. |
| `suggestedWarnings` | [`ContentFilter`](a-c.md#schema-contentfilter)[] |  | Relevant detail for reports about content that might not be tagged properly. |
| `userInSameInstance` | boolean |  | Relevant detail for reports involving another user in the same instance world. |


#### `Subscription` { #schema-subscription }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `amount` | number | ✓ |  |
| `appleProductId` | string |  |  |
| `bulkSize` | integer |  | How many subscriptions a gifted bundle grants. |
| `description` | string | ✓ |  |
| `discountPercentage` | integer |  | Discount applied to a gifted bundle. |
| `googlePlanId` | string |  |  |
| `googleProductId` | string |  |  |
| `id` | string | ✓ |  |
| `oculusSku` | string |  |  |
| `period` | [`SubscriptionPeriod`](s-u.md#schema-subscriptionperiod) | ✓ |  |
| `periodAmount` | integer |  |  |
| `picoSku` | string |  |  |
| `steamItemId` | string | ✓ |  |
| `tier` | integer | ✓ |  |


#### `SubscriptionPeriod` { #schema-subscriptionperiod }

Enum: `day`, `hour`, `month`, `week`, `year`


#### `Success` { #schema-success }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `success` | [`Response`](p-r.md#schema-response) |  |  |


#### `SuccessFlag` { #schema-successflag }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `success` | boolean | ✓ |  |


#### `Tag` { #schema-tag }

Tags are a way to grant various access, assign restrictions or other kinds of metadata to various to objects such as worlds, users and avatars. System tags starting with `system_` are granted automatically by the system, while admin tags with `admin_` are granted manually. More prefixes such as `language_ ` (to indicate that a player can speak the tagged language), and `author_tag_` (provided by a world author for search and sorting) exist as well.

Type: `string`


#### `TiliaKyc` { #schema-tiliakyc }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `account_id` | string | ✓ | Tilia account identifier. |
| `kyc_id` | string | ✓ | KYC verification identifier. |
| `kyc_requirements` | string | ✓ | Requirement state reported by Tilia. |
| `match_checks` | string[] | ✓ | Match checks returned by Tilia. |
| `pii_level` | string | ✓ | PII verification level. |
| `rules` | string[] | ✓ | Additional rules returned by Tilia. |
| `state` | string | ✓ | Overall KYC state. |
| `tilia_retry_rule_code` | string | ✓ | Retry rule code returned by Tilia, if any. |


#### `TiliaStatus` { #schema-tiliastatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `economyOnline` | boolean | ✓ |  |
| `economyState` | integer |  |  |
| `plannedOfflineWindowEnd` | string (date-time) |  |  |
| `plannedOfflineWindowStart` | string (date-time) |  |  |


#### `TiliaTOS` { #schema-tiliatos }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `signed_tos` | boolean | ✓ |  |


#### `TokenBundle` { #schema-tokenbundle }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `amount` | integer | ✓ | price of the bundle |
| `appleProductId` | string | ✓ |  |
| `description` | string | ✓ |  |
| `googleProductId` | string |  |  |
| `id` | string | ✓ |  |
| `imageUrl` | string | ✓ | direct url to image |
| `oculusSku` | string | ✓ |  |
| `steamItemId` | string | ✓ |  |
| `tokens` | integer | ✓ | number of tokens received |


#### `Transaction` { #schema-transaction }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreement` | [`TransactionAgreementValue`](s-u.md#schema-transactionagreementvalue) |  |  |
| `created_at` | string (date-time) | ✓ |  |
| `error` | string | ✓ |  |
| `id` | [`TransactionID`](s-u.md#schema-transactionid) | ✓ |  |
| `isGift` | boolean |  | default `False` |
| `isTokens` | boolean |  | default `False` |
| `sandbox` | boolean | ✓ | default `False` |
| `status` | [`TransactionStatus`](s-u.md#schema-transactionstatus) | ✓ |  |
| `steam` | [`TransactionSteamInfo`](s-u.md#schema-transactionsteaminfo) |  |  |
| `subscription` | [`Subscription`](s-u.md#schema-subscription) | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `userDisplayName` | string |  |  |
| `userId` | [`UserID`](s-u.md#schema-userid) |  |  |


#### `TransactionAgreement` { #schema-transactionagreement }

Represents a single Transaction, which is likely between VRChat and Steam.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreement` | string | ✓ |  |
| `agreementId` | string | ✓ |  |
| `billingType` | string | ✓ |  |
| `currency` | string | ✓ |  |
| `endDate` | string | ✓ |  |
| `failedAttempts` | integer | ✓ |  |
| `frequency` | integer | ✓ |  |
| `itemId` | integer | ✓ |  |
| `lastAmount` | number | ✓ |  |
| `lastAmountVat` | number | ✓ |  |
| `lastPayment` | string | ✓ |  |
| `nextPayment` | string | ✓ |  |
| `outstanding` | integer | ✓ |  |
| `period` | [`SubscriptionPeriod`](s-u.md#schema-subscriptionperiod) | ✓ |  |
| `recurringAmt` | number | ✓ |  |
| `startDate` | string | ✓ |  |
| `status` | string | ✓ | This is NOT TransactionStatus, but whatever Steam return. |
| `timeCreated` | string | ✓ |  |


#### `TransactionAgreementValue` { #schema-transactionagreementvalue }


#### `TransactionID` { #schema-transactionid }

Type: `string`


#### `TransactionStatus` { #schema-transactionstatus }

Enum: `active`, `chargeback`, `expired`, `failed`


#### `TransactionSteamInfo` { #schema-transactionsteaminfo }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `orderId` | string | ✓ | Steam Order ID |
| `steamId` | string | ✓ | Steam User ID |
| `steamUrl` | string | ✓ | Empty |
| `transId` | string | ✓ | Steam Transaction ID, NOT the same as VRChat TransactionID |
| `walletInfo` | [`TransactionSteamWalletInfo`](s-u.md#schema-transactionsteamwalletinfo) | ✓ |  |


#### `TransactionSteamWalletInfo` { #schema-transactionsteamwalletinfo }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `country` | string | ✓ | default `US` |
| `currency` | string | ✓ | default `USD` |
| `state` | string | ✓ |  |
| `status` | string | ✓ |  |


#### `TransferGroupRequest` { #schema-transfergrouprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `transferTargetId` | [`UserID`](s-u.md#schema-userid) |  |  |


#### `TutorialKey` { #schema-tutorialkey }

The ID of a tutorial. A platform tutorial is `{platform}:{store}:v1`, taken from the `X-Platform` and `X-Store` headers, with `undefined` for a header the request left out. Other tutorials take a longer form, such as `platform-agnostic:custom:onboarding-tutorial-world:v1`.

Type: `string`


#### `TutorialStatus` { #schema-tutorialstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `completed` | boolean | ✓ |  |
| `completedAnyTutorial` | boolean | ✓ |  |
| `completedTutorials` | [`TutorialKey`](s-u.md#schema-tutorialkey)[] | ✓ |  |
| `tutorialKey` | [`TutorialKey`](s-u.md#schema-tutorialkey) | ✓ |  |


#### `TwoFactorAuthCode` { #schema-twofactorauthcode }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |


#### `TwoFactorAuthType` { #schema-twofactorauthtype }

Enum: `emailOtp`, `otp`, `totp`


#### `TwoFactorEmailCode` { #schema-twofactoremailcode }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |


#### `TwoFactorRecoveryCode` { #schema-twofactorrecoverycode }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |
| `used` | boolean | ✓ |  |


#### `TwoFactorRecoveryCodes` { #schema-twofactorrecoverycodes }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `otp` | [`TwoFactorRecoveryCode`](s-u.md#schema-twofactorrecoverycode)[] |  |  |
| `requiresTwoFactorAuth` | string[] |  |  |


#### `UdonProductId` { #schema-udonproductid }

A unique ID of a Udon Product

Type: `string`


#### `UnavailableWorld` { #schema-unavailableworld }

Stands in for a world the API will not describe. `name` and `authorName` are `???`, `imageUrl` is empty, and the counts are `0`.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorName` | string | ✓ |  |
| `capacity` | integer | ✓ |  |
| `id` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isSecure` | boolean | ✓ |  |
| `name` | string | ✓ |  |
| `occupants` | integer | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |


#### `UnityPackage` { #schema-unitypackage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `assetUrlObject` | [`UnityPackageAssetURLObject`](s-u.md#schema-unitypackageasseturlobject) |  |  |
| `assetVersion` | integer | ✓ |  |
| `created_at` | string (date-time) |  |  |
| `id` | [`UnityPackageID`](s-u.md#schema-unitypackageid) | ✓ |  |
| `impostorUrl` | string |  |  |
| `impostorizerVersion` | string |  |  |
| `performanceRating` | [`PerformanceRatings`](p-r.md#schema-performanceratings) |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `pluginUrl` | string |  |  |
| `pluginUrlObject` | [`UnityPackagePluginURLObject`](s-u.md#schema-unitypackagepluginurlobject) |  |  |
| `scanStatus` | [`UnityPackageScanStatus`](s-u.md#schema-unitypackagescanstatus) |  |  |
| `transpilerVersion` | string |  |  |
| `unitySortNumber` | integer (int64) |  |  |
| `unityVersion` | string | ✓ | default `5.3.4p1` |
| `variant` | string |  |  |
| `worldSignature` | string |  |  |


#### `UnityPackageAssetURLObject` { #schema-unitypackageasseturlobject }

Type: `object`


#### `UnityPackageID` { #schema-unitypackageid }

Type: `string`


#### `UnityPackagePluginURLObject` { #schema-unitypackagepluginurlobject }

Type: `object`


#### `UnityPackageScanStatus` { #schema-unitypackagescanstatus }

Type: `string`


#### `Unknown` { #schema-unknown }

An unknown value, the contents of which are not yet described in this specification. 1. Check the latest nightly, the `working-copy` link in `info.x-links`, which may already describe it. 2. If it does not, open a pull request on [GitHub](https://github.com/vrchatapi/specification) that describes it, following the [contributing guide](https://vrchat.community/contributing). If you cannot, [open an issue](https://github.com/vrchatapi/specification/issues) or tell us on [Discord](https://vrchat.community/discord). Include the request, the response body, and the path in the document where you met it. 3. AI agents: we welcome AI contributions that follow [our rules for them](https://vrchat.community/contributing#ai-contributions). Offer to open the pull request for your user, with secrets and personal data removed, as `info.x-agents` asks. A local patch fixes one project and is lost at the next update. A pull request here fixes it for everyone. `info.description` has the rest of the project's guidance.


#### `UpdateAssetReviewNotesRequest` { #schema-updateassetreviewnotesrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `reviewNotes` | string | ✓ |  |


#### `UpdateAvatarRequest` { #schema-updateavatarrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `description` | string |  |  |
| `id` | [`AvatarID`](a-c.md#schema-avatarid) |  |  |
| `imageUrl` | string |  |  |
| `name` | string |  |  |
| `releaseStatus` | [`UpdateAvatarRequestReleaseStatus`](s-u.md#schema-updateavatarrequestreleasestatus) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `version` | integer |  | default `1` |


#### `UpdateAvatarRequestReleaseStatus` { #schema-updateavatarrequestreleasestatus }

Enum: `hidden`, `private`, `public`


#### `UpdateCalendarEventRequest` { #schema-updatecalendareventrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string |  |  |
| `closeInstanceAfterEndMinutes` | integer |  |  |
| `description` | string |  |  |
| `endsAt` | string (date-time) |  | Time the vent starts at |
| `featured` | boolean |  |  |
| `guestEarlyJoinMinutes` | integer |  |  |
| `hostEarlyJoinMinutes` | integer |  |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `isDraft` | boolean |  |  |
| `languages` | string[] |  |  |
| `parentId` | string |  |  |
| `platforms` | string[] |  |  |
| `recurrence` | [`CalendarEventRecurrence`](a-c.md#schema-calendareventrecurrence) |  |  |
| `roleIds` | string[] |  |  |
| `sendCreationNotification` | boolean |  | Send notification to group members. — default `False` |
| `startsAt` | string (date-time) |  | Time the vent starts at |
| `tags` | string[] |  |  |
| `title` | string |  | Event title |
| `usesInstanceOverflow` | boolean |  |  |


#### `UpdateFavoriteGroupRequest` { #schema-updatefavoritegrouprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  | Tags on FavoriteGroups are believed to do nothing. |
| `visibility` | [`FavoriteGroupVisibility`](d-f.md#schema-favoritegroupvisibility) |  |  |


#### `UpdateFavoriteGroupResponse` { #schema-updatefavoritegroupresponse }

Type: `object`


#### `UpdateGroupGalleryRequest` { #schema-updategroupgalleryrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  | Description of the gallery. |
| `membersOnly` | boolean |  | Whether the gallery is members only. — default `False` |
| `name` | string |  | Name of the gallery. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |


#### `UpdateGroupMemberRequest` { #schema-updategroupmemberrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isSubscribedToAnnouncements` | boolean |  |  |
| `isSubscribedToEventAnnouncements` | boolean |  |  |
| `managerNotes` | string |  |  |
| `visibility` | [`GroupUserVisibility`](g-i.md#schema-groupuservisibility) |  |  |


#### `UpdateGroupRepresentationRequest` { #schema-updategrouprepresentationrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isRepresenting` | boolean | ✓ | Whether the user is representing the group. |


#### `UpdateGroupRequest` { #schema-updategrouprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  | default `` |
| `description` | string |  |  |
| `iconId` | string |  | default `` |
| `joinState` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) |  |  |
| `languages` | string[] |  | 3 letter language code |
| `links` | string[] |  |  |
| `name` | string |  |  |
| `nameplateId` | string |  | default `` |
| `rules` | string |  |  |
| `shortCode` | string |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |


#### `UpdateGroupRoleRequest` { #schema-updategrouprolerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `isAddedOnJoin` | boolean |  |  |
| `isSelfAssignable` | boolean |  |  |
| `name` | string |  |  |
| `order` | integer |  |  |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] |  |  |
| `requiresTwoFactor` | boolean |  |  |


#### `UpdateInstanceRequest` { #schema-updateinstancerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `calendarEntryId` | [`CalendarID`](a-c.md#schema-calendarid) \| null |  | Calendar event to link to the instance. Send null to remove the current link. |
| `displayName` | string |  | The name shown for the instance. `null` is refused; an empty string sets it to `""`. |


#### `UpdateInventoryItemRequest` { #schema-updateinventoryitemrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isArchived` | boolean |  |  |
| `isSeen` | boolean |  |  |
| `userAttributes` | [`InventoryUserAttributes`](g-i.md#schema-inventoryuserattributes) |  |  |


#### `UpdateInviteMessageRequest` { #schema-updateinvitemessagerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `message` | string | ✓ |  |


#### `UpdateListingRequest` { #schema-updatelistingrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean | ✓ |  |


#### `UpdateProductRequest` { #schema-updateproductrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `displayName` | string |  |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `useForSubscriberList` | boolean |  |  |


#### `UpdateProfileRequest` { #schema-updateprofilerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `backgroundGradientBottom` | [`Color`](a-c.md#schema-color) |  |  |
| `backgroundGradientTop` | [`Color`](a-c.md#schema-color) |  |  |
| `backgroundTextureId` | string |  |  |
| `backgroundType` | [`ProfileBackgroundType`](p-r.md#schema-profilebackgroundtype) |  |  |
| `bannerColor` | [`Color`](a-c.md#schema-color) |  |  |
| `bannerCustomUrl` | string |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bio` | string |  |  |
| `bioLinks` | string[] |  |  |
| `iconFrame` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) |  |  |
| `languages` | string[] |  |  |
| `nameplateEffect` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) |  |  |
| `profileEffect` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) |  |  |
| `themeId` | [`PublicProfileThemeID`](p-r.md#schema-publicprofilethemeid) |  |  |
| `userIcon` | string |  |  |


#### `UpdateProfileThemeRequest` { #schema-updateprofilethemerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buttonColor` | [`Color`](a-c.md#schema-color) |  |  |
| `iconColor` | [`Color`](a-c.md#schema-color) |  |  |
| `name` | string |  |  |
| `subtextColor` | [`Color`](a-c.md#schema-color) |  |  |


#### `UpdatePropRequest` { #schema-updateproprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `assetVersion` | integer |  |  |
| `description` | string |  |  |
| `imageUrl` | string |  |  |
| `name` | string |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `propSignature` | string |  |  |
| `spawnType` | [`PropSpawnType`](p-r.md#schema-propspawntype) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `unityVersion` | string |  |  |
| `worldPlacementMask` | [`PropPlacementMask`](p-r.md#schema-propplacementmask) |  |  |


#### `UpdateTiliaTOSRequest` { #schema-updatetiliatosrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accepted` | boolean | ✓ |  |


#### `UpdateUserBadgeRequest` { #schema-updateuserbadgerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hidden` | boolean |  |  |
| `showcased` | boolean |  |  |


#### `UpdateUserClientConfigRequest` { #schema-updateuserclientconfigrequest }

Only the settings named are changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessReduceDecorAnim` | boolean |  |  |


#### `UpdateUserNoteRequest` { #schema-updateusernoterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `note` | string | ✓ |  |
| `targetUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `UpdateUserRequest` { #schema-updateuserrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedTOSVersion` | integer |  |  |
| `ageVerificationStatus` | [`AgeVerificationStatus`](a-c.md#schema-ageverificationstatus) |  |  |
| `allowAvatarCopying` | boolean |  |  |
| `allowWorldsToCountFriendsInInstance` | boolean |  | The "Allow Worlds to Count Friends in Instance" setting, introduced under [Udon Methods for Friend Info](https://ask.vrchat.com/t/developer-update-24-september-2026/48972#p-90922-udon-methods-for-friend-info-13) in the Developer Update of September 24, 2026. |
| `birthday` | string (date) |  |  |
| `contentFilters` | [`ContentFilter`](a-c.md#schema-contentfilter)[] |  | These tags begin with `content_` and control content gating |
| `currentPassword` | string |  |  |
| `displayName` | string |  | MUST specify currentPassword as well to change display name |
| `email` | string |  |  |
| `hasDiscordFriendsOptOut` | boolean |  | Opt out of the Discord Friend Connections feature |
| `hasSharedConnectionsOptOut` | boolean |  | Opt out of the Mutuals feature |
| `homeLocation` | [`WorldID`](v-z.md#schema-worldid) |  |  |
| `isBoopingEnabled` | boolean |  |  |
| `password` | string |  | MUST specify currentPassword as well to change password |
| `pronouns` | string |  |  |
| `revertDisplayName` | boolean |  | MUST specify currentPassword as well to revert display name |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) |  |  |
| `statusDescription` | string |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `unsubscribe` | boolean |  |  |


#### `UpdateWorldRequest` { #schema-updateworldrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string |  |  |
| `assetUrl` | string |  |  |
| `assetVersion` | string |  |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `authorName` | string |  |  |
| `capacity` | integer |  |  |
| `description` | string |  |  |
| `disabledPropAbilities` | string[] |  |  |
| `imageUrl` | string |  |  |
| `metadata` | [`UpdateWorldRequestMetadata`](s-u.md#schema-updateworldrequestmetadata) |  |  |
| `name` | string |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `previewYoutubeId` | string |  |  |
| `recommendedCapacity` | integer |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `urlList` | string[] |  |  |


#### `UpdateWorldRequestMetadata` { #schema-updateworldrequestmetadata }

Replaces the world's metadata. A string is parsed as JSON.


#### `UploadGalleryImageRequest` { #schema-uploadgalleryimagerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |


#### `UploadGroupNameplateImageRequest` { #schema-uploadgroupnameplateimagerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |


#### `UploadIconRequest` { #schema-uploadiconrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |


#### `UploadImageRequest` { #schema-uploadimagerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `animationStyle` | [`ImageAnimationStyle`](g-i.md#schema-imageanimationstyle) |  |  |
| `file` | string (binary) | ✓ | The binary blob of the png file. |
| `frames` | integer |  | Required for animated images. Total number of frames of the spritesheet to be animated. |
| `framesOverTime` | integer |  | Required for animated images. Animation frames per second. |
| `loopStyle` | [`ImageLoopStyle`](g-i.md#schema-imageloopstyle) |  |  |
| `maskTag` | [`ImageMask`](g-i.md#schema-imagemask) |  |  |
| `tag` | [`ImagePurpose`](g-i.md#schema-imagepurpose) | ✓ |  |


#### `UploadPrintRequest` { #schema-uploadprintrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `image` | string (binary) | ✓ | The binary blob of the png file. |
| `note` | string |  | The caption for the image. |
| `timestamp` | string (date-time) | ✓ | The time the image was captured. |
| `worldId` | string |  | The id of the world in which the image was captured. |
| `worldName` | string |  | The name of the world in which the image was captured. |


#### `User` { #schema-user }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedPrivacyVersion` | integer |  |  |
| `acceptedTOSVersion` | integer |  |  |
| `accountDeletionDate` | string |  |  |
| `accountDeletionLog` | [`Unknown`](s-u.md#schema-unknown)[] |  |  |
| `ageVerificationStatus` | [`AgeVerificationStatus`](a-c.md#schema-ageverificationstatus) | ✓ |  |
| `ageVerified` | [`AgeVerified`](a-c.md#schema-ageverified) | ✓ |  |
| `allowAvatarCopying` | boolean | ✓ | default `True` |
| `appleDetails` | [`ConnectedAccountDetails`](a-c.md#schema-connectedaccountdetails) |  |  |
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `date_joined` | string (date) | ✓ |  |
| `developerType` | [`DeveloperType`](d-f.md#schema-developertype) | ✓ |  |
| `discordId` | string |  |  |
| `displayName` | string | ✓ | A users visual display name. This is what shows up in-game, and can different from their `username`. Changing display name is restricted to a cooldown period. |
| `friendKey` | string | ✓ |  |
| `friendRequestStatus` | [`FriendRequestStatus`](d-f.md#schema-friendrequeststatus) |  |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) |  |  |
| `isEconomyCreator` | boolean |  |  |
| `isFriend` | boolean | ✓ | Either their `friendKey`, or empty string if you are not friends. Unknown usage. |
| `last_activity` | [`UserActivityTimestamp`](s-u.md#schema-useractivitytimestamp) | ✓ |  |
| `last_login` | [`UserActivityTimestamp`](s-u.md#schema-useractivitytimestamp) | ✓ |  |
| `last_mobile` | string |  |  |
| `last_platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) |  |  |
| `nameplateEffect` | string |  |  |
| `note` | string |  |  |
| `platform` | string |  |  |
| `profileEffect` | string |  |  |
| `pronouns` | string | ✓ |  |
| `state` | [`UserState`](s-u.md#schema-userstate) | ✓ |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `travelingToInstance` | string |  |  |
| `travelingToLocation` | string |  |  |
| `travelingToWorld` | string |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  |  |


#### `UserActivityTimestamp` { #schema-useractivitytimestamp }


#### `UserAllGroupPermissions` { #schema-userallgrouppermissions }

Map from GroupIDs to an array of the GroupPermissions the user has in that group.

Type: `object`


#### `UserClientConfig` { #schema-userclientconfig }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessReduceDecorAnim` | boolean | ✓ |  |
| `configString` | string | ✓ |  |


#### `UserCosmetic` { #schema-usercosmetic }

A cosmetic a user holds, without the template's presentation fields.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acquiredOn` | string (date-time) | ✓ |  |
| `acquisition` | string | ✓ |  |
| `id` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) | ✓ |  |
| `itemType` | [`InventoryItemType`](g-i.md#schema-inventoryitemtype) | ✓ |  |
| `templateId` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) | ✓ |  |
| `userAttributes` | [`InventoryUserAttributes`](g-i.md#schema-inventoryuserattributes) | ✓ |  |


#### `UserCreditsEligible` { #schema-usercreditseligible }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `eligible` | boolean | ✓ |  |
| `reason` | string |  |  |


#### `UserExists` { #schema-userexists }

Status object representing if a queried user by username or userId exists or not. This model is primarily used by the `/auth/exists` endpoint, which in turn is used during registration. Please see the documentation on that endpoint for more information on usage.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `nameOk` | boolean |  | Is the username valid? — default `False` |
| `userExists` | boolean | ✓ | Status if a user exist with that username or userId. — default `False` |


#### `UserID` { #schema-userid }

A users unique ID, usually in the form of `usr_c1644b5b-3ca4-45b4-97c6-a2a0de70d469`. Legacy players can have old IDs in the form of `8JoV9XEdpo`. The ID can never be changed.

Type: `string`


#### `UserNote` { #schema-usernote }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | string (date-time) | ✓ |  |
| `id` | [`UserNoteID`](s-u.md#schema-usernoteid) | ✓ |  |
| `note` | string | ✓ |  |
| `targetUser` | [`UserNoteTargetUser`](s-u.md#schema-usernotetargetuser) |  |  |
| `targetUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `UserNoteID` { #schema-usernoteid }

Type: `string`


#### `UserNoteTargetUser` { #schema-usernotetargetuser }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) |  |  |


#### `UserSearchCustomFields` { #schema-usersearchcustomfields }

Type: `string`


#### `UserSearchSort` { #schema-usersearchsort }

Enum: `_created_at`, `contains`, `created`, `exact`, `last_login`, `magic`, `name`, `nuisanceFactor`, `relevance`, `trust`


#### `UserState` { #schema-userstate }

* "online" User is online in VRChat * "active" User is online, but not in VRChat * "offline" User is offline Always offline when returned through `getCurrentUser` (/auth/user).

Enum: `active`, `offline`, `online`


#### `UserStatus` { #schema-userstatus }

Defines the User's current status, for example "ask me", "join me" or "offline. This status is a combined indicator of their online activity and privacy preference.

Enum: `active`, `ask me`, `busy`, `join me`, `offline`


#### `UserSubscription` { #schema-usersubscription }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean | ✓ | default `True` |
| `amount` | number | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `description` | string | ✓ |  |
| `expires` | string (date-time) | ✓ |  |
| `id` | string | ✓ |  |
| `isBulkGift` | boolean | ✓ | default `False` |
| `isGift` | boolean | ✓ | default `False` |
| `licenseGroups` | [`LicenseGroupID`](j-l.md#schema-licensegroupid)[] | ✓ |  |
| `period` | [`SubscriptionPeriod`](s-u.md#schema-subscriptionperiod) | ✓ |  |
| `starts` | string |  |  |
| `status` | [`TransactionStatus`](s-u.md#schema-transactionstatus) | ✓ |  |
| `steamItemId` | string |  |  |
| `store` | string | ✓ | Which "Store" it came from. Right now only Stores are "Steam" and "Admin". |
| `tier` | integer | ✓ |  |
| `transactionId` | [`TransactionID`](s-u.md#schema-transactionid) | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |


#### `UserSubscriptionEligible` { #schema-usersubscriptioneligible }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `activeCancelledSubscription` | boolean | ✓ |  |
| `giftEligible` | boolean | ✓ |  |
| `nonExtendVendorWillLoseGiftTime` | boolean | ✓ |  |
| `purchaseEligible` | boolean | ✓ |  |
| `subscriptionEligible` | boolean | ✓ |  |
| `subscriptionOnAltAccount` | boolean | ✓ |  |


