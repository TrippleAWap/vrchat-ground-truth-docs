# Schemas `P-R`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `PaginatedCalendarEventList` { #schema-paginatedcalendareventlist }

An offset-based list of CalendarEvents

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hasNext` | boolean |  | Whether there are more results after this page. |
| `results` | [`CalendarEvent`](a-c.md#schema-calendarevent)[] |  |  |
| `totalCount` | integer |  | The total number of results that the query would return if there were no pagination. |


#### `PaginatedGroupAuditLogList` { #schema-paginatedgroupauditloglist }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hasNext` | boolean |  | Whether there are more results after this page. |
| `results` | [`GroupAuditLog`](g-i.md#schema-groupauditlog)[] |  |  |
| `totalCount` | integer |  | The total number of results that the query would return if there were no pagination. |


#### `PaginatedModerationReportList` { #schema-paginatedmoderationreportlist }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hasNext` | boolean |  | Whether there are more results after this page. |
| `results` | [`ModerationReport`](m-o.md#schema-moderationreport)[] |  | The list of moderation reports. |
| `totalCount` | integer |  | The total number of results that the query would return if there were no pagination. |


#### `PastDisplayName` { #schema-pastdisplayname }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string | ✓ |  |
| `reverted` | boolean | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |


#### `Pending2FAResult` { #schema-pending2faresult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `qrCodeDataUrl` | string | ✓ |  |
| `secret` | string | ✓ |  |


#### `PerformanceLimiterInfo` { #schema-performancelimiterinfo }

Info about the performance limits on a platform

| Field | Type | Req | Description |
|---|---|:--:|---|
| `maxSeats` | integer | ✓ | Maximum amount of seats. -1 means no limit. |


#### `PerformanceRatings` { #schema-performanceratings }

Avatar Performance ratings.

Enum: `Excellent`, `Good`, `Medium`, `None`, `Poor`, `VeryPoor`


#### `Permission` { #schema-permission }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`PermissionData`](p-r.md#schema-permissiondata) |  | Specific values afforded the user by this permission |
| `description` | string |  |  |
| `displayName` | string |  |  |
| `id` | [`PermissionID`](p-r.md#schema-permissionid) | ✓ |  |
| `name` | string | ✓ |  |
| `ownerDisplayName` | string | ✓ |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `type` | string |  |  |


#### `PermissionData` { #schema-permissiondata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `badges` | [`BadgeID`](a-c.md#schema-badgeid)[] |  | Badges afforded the user by this permission |
| `max` | integer |  | Maximum value afforded the user by this permission |
| `maxFavoriteGroups` | [`PermissionDataMaxFavoriteGroups`](p-r.md#schema-permissiondatamaxfavoritegroups) |  | Maximum favorite groups afforded the user by this permission |
| `maxFavoritesPerGroup` | [`PermissionDataMaxFavoritesPerGroup`](p-r.md#schema-permissiondatamaxfavoritespergroup) |  | Maximum favorites per group afforded the user by this permission |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  | Tags afforded the user by this permission |


#### `PermissionDataMaxFavoriteGroups` { #schema-permissiondatamaxfavoritegroups }

Type: `object`


#### `PermissionDataMaxFavoritesPerGroup` { #schema-permissiondatamaxfavoritespergroup }

Type: `object`


#### `PermissionID` { #schema-permissionid }

Type: `string`


#### `Platform` { #schema-platform }

This is normally `android`, `ios`, `standalonewindows`, `web`, or the empty value ``, but also supposedly can be any random Unity version such as `2019.2.4-801-Release` or `2019.2.2-772-Release` or even `unknownplatform`.

Type: `string`


#### `PlatformBuildInfo` { #schema-platformbuildinfo }

Build information for a platform

| Field | Type | Req | Description |
|---|---|:--:|---|
| `minBuildNumber` | integer | ✓ | Minimum build number required for the platform |
| `redirectionAddress` | string |  | Redirection URL for updating the app |


#### `PlatformHistoryItem` { #schema-platformhistoryitem }

A platform the user was recorded on, and when.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isMobile` | boolean |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) \| null |  |  |
| `recorded` | string (date-time) |  |  |


#### `PlayerModeration` { #schema-playermoderation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created` | string (date-time) | ✓ |  |
| `id` | [`PlayerModerationID`](p-r.md#schema-playermoderationid) | ✓ |  |
| `sourceDisplayName` | string | ✓ |  |
| `sourceUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `targetDisplayName` | string | ✓ |  |
| `targetUserId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `type` | [`PlayerModerationType`](p-r.md#schema-playermoderationtype) | ✓ |  |


#### `PlayerModerationID` { #schema-playermoderationid }

Type: `string`


#### `PlayerModerationType` { #schema-playermoderationtype }

Enum: `block`, `hideAvatar`, `interactOff`, `interactOn`, `mute`, `muteChat`, `showAvatar`, `unmute`, `unmuteChat`


#### `Print` { #schema-print }

Info about a print

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `createdAt` | string (date-time) | ✓ |  |
| `files` | [`PrintFiles`](p-r.md#schema-printfiles) | ✓ |  |
| `id` | [`PrintID`](p-r.md#schema-printid) | ✓ |  |
| `note` | string | ✓ |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `timestamp` | string (date-time) | ✓ |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `worldName` | string | ✓ |  |


#### `PrintFiles` { #schema-printfiles }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `image` | string |  | Link to file, e.g. https://api.vrchat.cloud/api/1/file/file_66fe782d-f2bd-4462-9761-1d766d7b2b26/1/file |


#### `PrintID` { #schema-printid }

Type: `string`


#### `PrivateProfile` { #schema-privateprofile }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `activity` | [`PrivateProfileActivity`](p-r.md#schema-privateprofileactivity) |  |  |
| `friendRequestStatus` | [`FriendRequestStatus`](d-f.md#schema-friendrequeststatus) |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) |  |  |
| `isFriend` | boolean |  |  |
| `note` | string |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) |  |  |
| `statusDescription` | string |  |  |


#### `PrivateProfileActivity` { #schema-privateprofileactivity }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) |  |  |
| `last_activity` | [`UserActivityTimestamp`](s-u.md#schema-useractivitytimestamp) |  |  |
| `last_login` | [`UserActivityTimestamp`](s-u.md#schema-useractivitytimestamp) |  |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `state` | [`UserState`](s-u.md#schema-userstate) |  |  |
| `travelingToInstance` | string |  |  |
| `travelingToLocation` | string |  |  |
| `travelingToWorld` | string |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  |  |


#### `Product` { #schema-product }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `archived` | boolean |  |  |
| `created` | string (date-time) |  |  |
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `groupAccess` | boolean |  | default `False` |
| `groupAccessRemove` | boolean |  | default `False` |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `groupRoleId` | [`GroupRoleID`](g-i.md#schema-grouproleid) |  |  |
| `id` | [`ProductID`](p-r.md#schema-productid) | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `imageUrl` | string |  |  |
| `parentListings` | [`ProductID`](p-r.md#schema-productid)[] | ✓ |  |
| `productType` | [`ProductType`](p-r.md#schema-producttype) | ✓ |  |
| `productTypeLabel` | string |  |  |
| `purchaseCount` | integer |  |  |
| `purchaseCountQuantity` | integer |  |  |
| `sellerDisplayName` | string | ✓ |  |
| `sellerId` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updated` | string (date-time) |  |  |
| `useForSubscriberList` | boolean |  | default `False` |


#### `ProductID` { #schema-productid }

Type: `string`


#### `ProductListing` { #schema-productlisting }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean | ✓ |  |
| `archived` | boolean |  |  |
| `attribution` | [`ProductListingAttribution`](p-r.md#schema-productlistingattribution) |  |  |
| `buyerRefundable` | boolean | ✓ |  |
| `collabUserDisplayName` | string |  |  |
| `collabUserId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `created` | string (date-time) |  |  |
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `duration` | integer |  |  |
| `durationType` | string |  |  |
| `groupIcon` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `groupName` | string |  |  |
| `hasAvatar` | boolean |  |  |
| `hasCompanion` | boolean |  |  |
| `hasInventory` | boolean |  |  |
| `hasUdon` | boolean |  |  |
| `hydratedProducts` | [`Product`](p-r.md#schema-product)[] |  |  |
| `id` | [`ProductID`](p-r.md#schema-productid) | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `imageUrl` | string |  |  |
| `listingType` | [`ProductListingType`](p-r.md#schema-productlistingtype) | ✓ |  |
| `listingVariants` | [`ProductListingVariant`](p-r.md#schema-productlistingvariant)[] |  |  |
| `permanent` | boolean |  |  |
| `priceTokens` | integer | ✓ |  |
| `productIds` | [`ProductID`](p-r.md#schema-productid)[] | ✓ |  |
| `productType` | [`ProductType`](p-r.md#schema-producttype) | ✓ |  |
| `productTypes` | string[] |  |  |
| `products` | [`ProductID`](p-r.md#schema-productid)[] |  | Product ids. The products themselves arrive in `hydratedProducts`. |
| `purchaseCount` | integer |  |  |
| `purchaseCountQuantity` | integer |  |  |
| `quantifiable` | boolean |  |  |
| `recurrable` | boolean |  |  |
| `refundable` | boolean |  |  |
| `sellerDisplayName` | string | ✓ |  |
| `sellerId` | string | ✓ |  |
| `soldByVrc` | boolean |  |  |
| `stackable` | boolean |  |  |
| `storeIds` | [`StoreID`](s-u.md#schema-storeid)[] |  |  |
| `subtitle` | string |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `updated` | string (date-time) |  |  |
| `vrcPlusDiscountPrice` | integer |  |  |
| `whenToExpire` | string (date-time) |  |  |


#### `ProductListingAttribution` { #schema-productlistingattribution }

Attribution shown alongside a listing.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `collaborationId` | string |  |  |
| `creator` | [`ProductListingAttributionCreator`](p-r.md#schema-productlistingattributioncreator) |  |  |
| `publisher` | [`ProductListingAttributionCreator`](p-r.md#schema-productlistingattributioncreator) \| null |  |  |


#### `ProductListingAttributionCreator` { #schema-productlistingattributioncreator }

The creator credited on a listing.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `customName` | string |  |  |
| `userId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |


#### `ProductListingType` { #schema-productlistingtype }

Enum: `duration`, `instant`, `permanent`, `subscription`


#### `ProductListingVariant` { #schema-productlistingvariant }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `effectiveFrom` | string (date-time) |  |  |
| `listingVariantId` | [`ProductListingVariantID`](p-r.md#schema-productlistingvariantid) \| null | ✓ |  |
| `nonRefundable` | boolean | ✓ |  |
| `quantity` | integer | ✓ |  |
| `sellerVariant` | boolean | ✓ |  |
| `unitPriceTokens` | integer | ✓ |  |


#### `ProductListingVariantID` { #schema-productlistingvariantid }

Type: `string`


#### `ProductPurchase` { #schema-productpurchase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buyerDisplayName` | string | ✓ |  |
| `buyerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `firstParty` | boolean |  |  |
| `isBuyer` | boolean | ✓ |  |
| `isGift` | boolean | ✓ |  |
| `isReceiver` | boolean | ✓ |  |
| `isSeller` | boolean | ✓ |  |
| `ledgerTransactionId` | integer |  |  |
| `listingCurrentlyAvailable` | boolean | ✓ |  |
| `listingDescription` | string |  |  |
| `listingDisplayName` | string | ✓ |  |
| `listingId` | [`ProductID`](p-r.md#schema-productid) | ✓ |  |
| `listingImageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `listingSubtitle` | string | ✓ |  |
| `listingType` | [`ProductListingType`](p-r.md#schema-productlistingtype) | ✓ |  |
| `products` | [`ProductPurchaseProduct`](p-r.md#schema-productpurchaseproduct)[] | ✓ |  |
| `purchaseActive` | boolean | ✓ |  |
| `purchaseContext` | [`ProductPurchaseContext`](p-r.md#schema-productpurchasecontext) | ✓ |  |
| `purchaseCurrentStatus` | string | ✓ |  |
| `purchaseDate` | string (date-time) | ✓ |  |
| `purchaseDuration` | integer |  |  |
| `purchaseDurationType` | string |  |  |
| `purchaseEndDate` | string (date-time) | ✓ |  |
| `purchaseFee` | integer |  |  |
| `purchaseId` | [`ProductPurchaseID`](p-r.md#schema-productpurchaseid) | ✓ |  |
| `purchaseLatest` | boolean | ✓ |  |
| `purchasePrice` | integer | ✓ |  |
| `purchaseQuantity` | integer | ✓ |  |
| `purchaseStartDate` | string (date-time) | ✓ |  |
| `purchaseToken` | object | ✓ |  |
| `purchaseType` | string | ✓ |  |
| `purchaseUnitPrice` | integer | ✓ |  |
| `purchaseValue` | integer |  |  |
| `receiverDisplayName` | string | ✓ |  |
| `receiverId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `recurrable` | boolean | ✓ |  |
| `refundable` | boolean | ✓ |  |
| `sellerDisplayName` | string | ✓ |  |
| `sellerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `stackable` | boolean | ✓ |  |
| `willRecur` | boolean | ✓ |  |


#### `ProductPurchaseContext` { #schema-productpurchasecontext }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `locationType` | string |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  |  |
| `worldName` | string |  |  |


#### `ProductPurchaseHistory` { #schema-productpurchasehistory }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `endDate` | string (date-time) | ✓ |  |
| `startDate` | string (date-time) | ✓ |  |
| `transactions` | [`ProductPurchaseRecord`](p-r.md#schema-productpurchaserecord)[] | ✓ |  |


#### `ProductPurchaseID` { #schema-productpurchaseid }

Type: `string`


#### `ProductPurchaseLocationType` { #schema-productpurchaselocationtype }

Enum: `client_avatar_marketplace`, `client_creator_store`, `client_group_store`, `client_world_component`, `client_world_store`, `undefined`, `web_any`, `web_avatar_marketplace`, `web_creator_store`, `web_group_store`, `web_world_store`


#### `ProductPurchaseProduct` { #schema-productpurchaseproduct }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string | ✓ |  |
| `id` | [`ProductID`](p-r.md#schema-productid) | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `licenseId` | string |  |  |
| `productType` | [`ProductType`](p-r.md#schema-producttype) | ✓ |  |


#### `ProductPurchaseRecord` { #schema-productpurchaserecord }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `amount` | integer | ✓ |  |
| `balance` | integer | ✓ |  |
| `date` | string (date-time) | ✓ |  |
| `fromUserDisplayName` | string | ✓ |  |
| `listingDisplayName` | string | ✓ |  |
| `listingType` | [`ProductListingType`](p-r.md#schema-productlistingtype) | ✓ |  |
| `platform` | string | ✓ | Where (first- or third-party) the purchase was made |
| `purchaseId` | [`ProductPurchaseID`](p-r.md#schema-productpurchaseid) | ✓ |  |
| `reason` | integer | ✓ |  |
| `reasonLabel` | string | ✓ |  |
| `transactionId` | integer | ✓ |  |
| `transactionLineId` | integer | ✓ |  |


#### `ProductType` { #schema-producttype }


#### `ProfileBackgroundType` { #schema-profilebackgroundtype }

Enum: `default`, `gradient`, `inventory`, `texture`


#### `ProfileGroup` { #schema-profilegroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `iconUrl` | string |  |  |
| `id` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `name` | string |  |  |


#### `ProfileGroups` { #schema-profilegroups }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `count` | integer |  |  |
| `list` | [`ProfileGroup`](p-r.md#schema-profilegroup)[] |  |  |


#### `ProfileRepresentedGroup` { #schema-profilerepresentedgroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerUrl` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `name` | string |  |  |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |
| `nameplateUrl` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |


#### `ProfileTheme` { #schema-profiletheme }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buttonColor` | [`Color`](a-c.md#schema-color) | ✓ |  |
| `iconColor` | [`Color`](a-c.md#schema-color) | ✓ |  |
| `id` | [`ProfileThemeID`](p-r.md#schema-profilethemeid) | ✓ |  |
| `name` | string | ✓ |  |
| `subtextColor` | [`Color`](a-c.md#schema-color) | ✓ |  |


#### `ProfileThemeID` { #schema-profilethemeid }

Type: `string`


#### `Prop` { #schema-prop }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `_created_at` | string (date-time) | ✓ |  |
| `_updated_at` | string (date-time) | ✓ |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `description` | string | ✓ |  |
| `id` | [`PropID`](p-r.md#schema-propid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `maxCountPerUser` | integer | ✓ | default `1` |
| `name` | string | ✓ |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `spawnType` | [`PropSpawnType`](p-r.md#schema-propspawntype) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `unityPackageUrl` | string | ✓ |  |
| `unityPackages` | [`PropUnityPackage`](p-r.md#schema-propunitypackage)[] | ✓ |  |
| `worldPlacementMask` | [`PropPlacementMask`](p-r.md#schema-propplacementmask) | ✓ |  |


#### `PropID` { #schema-propid }

Type: `string`


#### `PropPlacementMask` { #schema-propplacementmask }

Bitmask for restrictions on what world surfaces a prop may be summoned. 0: no restrictions 1: floors 2: walls 4: ceilings

Type: `integer`


#### `PropPublishStatus` { #schema-proppublishstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canPublish` | boolean |  | default `False` |


#### `PropSpawnType` { #schema-propspawntype }

How a prop is summoned and interacted with. 0: the prop fixed to some surface in the world 1: the prop is a pickup and may be held by users 2: ???

Type: `integer`


#### `PropUnityPackage` { #schema-propunitypackage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `propSignature` | string | ✓ |  |
| `unityVersion` | string | ✓ | default `2022.3.22f1` |
| `variant` | string | ✓ |  |


#### `PublicProfile` { #schema-publicprofile }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ageVerificationStatus` | [`AgeVerificationStatus`](a-c.md#schema-ageverificationstatus) |  |  |
| `ageVerified` | [`AgeVerified`](a-c.md#schema-ageverified) |  |  |
| `backgroundGradientBottom` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `backgroundGradientTop` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `backgroundTemplateId` | string |  |  |
| `backgroundTextureId` | string |  |  |
| `backgroundType` | [`ProfileBackgroundType`](p-r.md#schema-profilebackgroundtype) |  |  |
| `badges` | [`Badge`](a-c.md#schema-badge)[] |  |  |
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerCustomUrl` | string |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `bio` | string |  |  |
| `bioLinks` | string[] |  |  |
| `currentAvatar` | [`AvatarID`](a-c.md#schema-avatarid) |  |  |
| `currentAvatarAuthorName` | string |  |  |
| `currentAvatarImageUrl` | [`CurrentAvatarImageUrl`](a-c.md#schema-currentavatarimageurl) |  |  |
| `currentAvatarName` | string |  |  |
| `currentAvatarTags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `currentAvatarThumbnailImageUrl` | [`CurrentAvatarThumbnailImageUrl`](a-c.md#schema-currentavatarthumbnailimageurl) |  |  |
| `displayName` | string |  |  |
| `groups` | [`ProfileGroups`](p-r.md#schema-profilegroups) |  |  |
| `hasVrcPlus` | boolean |  |  |
| `iconFrame` | string |  |  |
| `iconType` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) |  |  |
| `isEconomyCreator` | boolean |  |  |
| `languages` | string[] |  |  |
| `nameplateEffect` | string |  |  |
| `profileEffect` | string |  |  |
| `pronouns` | string |  |  |
| `publicWorlds` | [`LimitedWorld`](j-l.md#schema-limitedworld)[] |  |  |
| `representedGroup` | [`ProfileRepresentedGroup`](p-r.md#schema-profilerepresentedgroup) \| null |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) |  |  |
| `statusDescription` | string |  |  |
| `themeButtonColor` | [`Color`](a-c.md#schema-color) |  |  |
| `themeIconColor` | [`Color`](a-c.md#schema-color) |  |  |
| `themeId` | [`PublicProfileThemeID`](p-r.md#schema-publicprofilethemeid) |  |  |
| `themeSubtextColor` | [`Color`](a-c.md#schema-color) |  |  |
| `themes` | [`ProfileTheme`](p-r.md#schema-profiletheme)[] |  |  |
| `totalPublicWorldsCount` | integer |  |  |
| `trustTags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `userIcon` | string |  |  |
| `worldFavoriteLists` | [`WorldFavoriteList`](v-z.md#schema-worldfavoritelist)[] |  | The owner's public world favorite groups. |


#### `PublicProfileThemeID` { #schema-publicprofilethemeid }


#### `PurchaseProductListingRequest` { #schema-purchaseproductlistingrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contextData` | object |  |  |
| `listingId` | [`ProductID`](p-r.md#schema-productid) | ✓ |  |
| `listingVariantId` | [`ProductListingVariantID`](p-r.md#schema-productlistingvariantid) |  |  |
| `quantity` | integer | ✓ | default `1` |
| `receiverId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `stackable` | boolean |  |  |
| `totalPrice` | integer | ✓ |  |


#### `Region` { #schema-region }

API/Photon region.

Enum: `eu`, `jp`, `unknown`, `us`, `use`, `usw`, `usx`


#### `RegisterUserAccountRequest` { #schema-registeruseraccountrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedTOSVersion` | integer | ✓ | The most recent version of the TOS |
| `captchaCode` | string | ✓ | Captcha code |
| `day` | string | ✓ | Birth day of month |
| `email` | string | ✓ | Email address |
| `month` | string | ✓ | Birth month of year |
| `password` | string | ✓ | Password |
| `subscribe` | boolean | ✓ | Whether to receive promotional emails |
| `username` | string | ✓ | Display Name / Username (Username is a sanitized version) |
| `year` | string | ✓ | Birth year |


#### `ReleaseStatus` { #schema-releasestatus }

Enum: `all`, `hidden`, `private`, `public`


#### `ReplyNotificationV2Request` { #schema-replynotificationv2request }

Type: `object`


#### `ReportCategory` { #schema-reportcategory }

A category used for reporting content

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  | The description of the report category |
| `ipsArticle` | string |  |  |
| `order` | integer |  |  |
| `text` | string | ✓ | The label of the report category |
| `title` | string |  | The title of the report category |
| `tooltip` | string | ✓ | The tooltip that describes the category |


#### `ReportReason` { #schema-reportreason }

A reason used for reporting users

| Field | Type | Req | Description |
|---|---|:--:|---|
| `policy` | string[] |  |  |
| `text` | string | ✓ | The label or name of the report reason |
| `tooltip` | string | ✓ | A brief explanation of what this reason entails |


#### `RepresentedGroup` { #schema-representedgroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  |  |
| `bannerUrl` | string |  |  |
| `description` | string |  |  |
| `discriminator` | [`GroupDiscriminator`](g-i.md#schema-groupdiscriminator) |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `iconId` | string |  |  |
| `iconUrl` | string |  |  |
| `isRepresenting` | boolean |  |  |
| `memberCount` | integer |  |  |
| `memberVisibility` | [`GroupUserVisibility`](g-i.md#schema-groupuservisibility) |  |  |
| `name` | string |  |  |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |
| `nameplateId` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `nameplateUrl` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `privacy` | [`GroupPrivacy`](g-i.md#schema-groupprivacy) |  |  |
| `shortCode` | [`GroupShortCode`](g-i.md#schema-groupshortcode) |  |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) |  |  |


#### `RequestInviteRequest` { #schema-requestinviterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `requestSlot` | integer |  |  |


#### `RequestInviteWithPhotoRequest` { #schema-requestinvitewithphotorequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`RequestInviteRequest`](p-r.md#schema-requestinviterequest) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |


#### `RequiresTwoFactorAuth` { #schema-requirestwofactorauth }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `requiresTwoFactorAuth` | [`TwoFactorAuthType`](s-u.md#schema-twofactorauthtype)[] | ✓ |  |


#### `ResetPasswordRequest` { #schema-resetpasswordrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `email` | string | ✓ | The address to send the password recovery email to. |


#### `RespondGroupJoinRequest` { #schema-respondgroupjoinrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `action` | [`GroupJoinRequestAction`](g-i.md#schema-groupjoinrequestaction) | ✓ |  |
| `block` | boolean |  | Whether to block the user from requesting again |


#### `RespondInviteWithPhotoRequest` { #schema-respondinvitewithphotorequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`InviteResponse`](g-i.md#schema-inviteresponse) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |


#### `RespondNotificationV2Request` { #schema-respondnotificationv2request }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `responseData` | string |  | default `` |
| `responseType` | [`NotificationV2ResponseType`](m-o.md#schema-notificationv2responsetype) | ✓ |  |


#### `Response` { #schema-response }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `message` | string |  |  |
| `status_code` | integer | ✓ |  |
| `waf_code` | integer |  |  |


#### `RewardBadge` { #schema-rewardbadge }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | string (date-time) | ✓ |  |
| `createdBy` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `description` | string | ✓ |  |
| `fileName` | string | ✓ |  |
| `hidden` | boolean | ✓ |  |
| `id` | [`BadgeID`](a-c.md#schema-badgeid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isLocalizationEnabled` | boolean | ✓ |  |
| `machineName` | string |  |  |
| `name` | string | ✓ |  |
| `type` | string | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |


#### `RewardRedemption` { #schema-rewardredemption }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`RewardRedemptionData`](p-r.md#schema-rewardredemptiondata) | ✓ |  |
| `type` | string | ✓ | One of `badge`, `item`, ... |


#### `RewardRedemptionData` { #schema-rewardredemptiondata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `badge` | [`RewardBadge`](p-r.md#schema-rewardbadge) |  |  |
| `item` | [`InventoryTemplate`](g-i.md#schema-inventorytemplate) |  |  |


#### `RewardRedemptionRequest` { #schema-rewardredemptionrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |


#### `RewardRedemptionResult` { #schema-rewardredemptionresult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `redeemedRewards` | [`RewardRedemption`](p-r.md#schema-rewardredemption)[] | ✓ |  |
| `redemptionCode` | string | ✓ |  |


#### `RouteNotImplemented` { #schema-routenotimplemented }

The body VRChat returns for a route it does not serve. The shape differs from every other error in this description: `error` is a string here, not an `Error` object with `message` and `status_code` inside it.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `error` | string | ✓ |  |
| `status_code` | integer | ✓ |  |


