# Schemas `D-F`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `DeclineGroupInviteRequest` { #schema-declinegroupinviterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `block` | boolean |  | default `False` |


#### `DefaultEmojiID` { #schema-defaultemojiid }

A default emoji.

Type: `string`


#### `DeveloperType` { #schema-developertype }

"none" User is a normal user "trusted" Unknown "internal" Is a VRChat Developer "moderator" Is a VRChat Moderator Staff can hide their developerType at will.

Enum: `internal`, `moderator`, `none`, `trusted`


#### `DeviceAuthApproveRequest` { #schema-deviceauthapproverequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `userCode` | string | ✓ | The `userCode` of the device code to approve. |


#### `DeviceAuthApproveResponse` { #schema-deviceauthapproveresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `success` | boolean | ✓ |  |


#### `DeviceAuthInfo` { #schema-deviceauthinfo }

Where and when a device code was created.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | integer | ✓ |  |
| `geolocation` | [`DeviceAuthInfoGeolocation`](d-f.md#schema-deviceauthinfogeolocation) | ✓ |  |


#### `DeviceAuthInfoGeolocation` { #schema-deviceauthinfogeolocation }

The approximate location of the device that created the code.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `city` | string | ✓ |  |
| `country` | string | ✓ |  |
| `region` | string | ✓ |  |
| `regionCode` | string | ✓ |  |


#### `DeviceCode` { #schema-devicecode }

A code that logs the device that created it in, once a logged-in user approves it with `approveDeviceAuth`.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `deviceCode` | string | ✓ | Identifies this login attempt to `checkDeviceCode`. |
| `expiresIn` | integer | ✓ |  |
| `interval` | integer | ✓ |  |
| `userCode` | string | ✓ | Identifies this login attempt to `getDeviceAuthInfo` and `approveDeviceAuth`. |
| `verificationUrl` | string (uri) | ✓ |  |
| `verificationUrlComplete` | string (uri) | ✓ | `verificationUrl` with the code already filled in. |


#### `DeviceCodeApproved` { #schema-devicecodeapproved }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `user` | [`CurrentUser`](a-c.md#schema-currentuser) | ✓ |  |


#### `DeviceCodePending` { #schema-devicecodepending }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `status` | string | ✓ |  |


#### `DeviceCodeStatus` { #schema-devicecodestatus }


#### `Disable2FAResult` { #schema-disable2faresult }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `removed` | boolean | ✓ |  |


#### `DiscordDetails` { #schema-discorddetails }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `global_name` | string |  |  |
| `id` | [`DiscordID`](d-f.md#schema-discordid) |  |  |


#### `DiscordID` { #schema-discordid }

https://discord.com/developers/docs/reference#snowflakes

Type: `string`


#### `DynamicContentRow` { #schema-dynamiccontentrow }

A row of content. The fields depend on `type`.


#### `DynamicContentRowAvatars` { #schema-dynamiccontentrowavatars }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `platform` | string | ✓ | Usually "ThisPlatformSupported", but can also be other values such as "all" or platform specific identifiers. |
| `anyStyle` | string[] |  |  |
| `anyTag` | string[] |  |  |
| `marketplace` | string |  |  |
| `maxPrice` | integer |  |  |
| `minPrice` | integer |  |  |
| `notag` | string[] |  |  |
| `params` | [`DynamicContentRowParams`](d-f.md#schema-dynamiccontentrowparams) | ✓ |  |
| `primaryStyle` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `sortHeading` | [`DynamicContentRowSortHeading`](d-f.md#schema-dynamiccontentrowsortheading) | ✓ |  |
| `sortOrder` | [`OrderOption`](m-o.md#schema-orderoption) | ✓ |  |
| `sortOwnership` | [`DynamicContentRowSortOwnership`](d-f.md#schema-dynamiccontentrowsortownership) | ✓ |  |
| `style` | string |  |  |
| `tag` | string |  | Tag to filter content for this row. Not a `Tag`: that type forbids the empty string, which this field uses for a row that is not tag-filtered. |
| `type` | string | ✓ |  |


#### `DynamicContentRowBase` { #schema-dynamiccontentrowbase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `platform` | string | ✓ | Usually "ThisPlatformSupported", but can also be other values such as "all" or platform specific identifiers. |


#### `DynamicContentRowEvents` { #schema-dynamiccontentrowevents }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `platform` | string | ✓ | Usually "ThisPlatformSupported", but can also be other values such as "all" or platform specific identifiers. |
| `categories` | string[] | ✓ |  |
| `featuredResults` | [`DynamicContentRowResultsInclusion`](d-f.md#schema-dynamiccontentrowresultsinclusion) | ✓ |  |
| `minimumInterestCount` | integer | ✓ |  |
| `minimumRemainingMinutes` | integer | ✓ |  |
| `nonFeaturedResults` | string | ✓ |  |
| `params` | [`DynamicContentRowParams`](d-f.md#schema-dynamiccontentrowparams) | ✓ |  |
| `personalizedResults` | [`DynamicContentRowResultsInclusion`](d-f.md#schema-dynamiccontentrowresultsinclusion) | ✓ |  |
| `scope` | [`DynamicContentRowScope`](d-f.md#schema-dynamiccontentrowscope) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `type` | string | ✓ |  |
| `upcomingOffsetMinutes` | integer | ✓ |  |


#### `DynamicContentRowInstances` { #schema-dynamiccontentrowinstances }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `platform` | string | ✓ | Usually "ThisPlatformSupported", but can also be other values such as "all" or platform specific identifiers. |
| `groupPool` | string |  |  |
| `minOccupants` | integer | ✓ |  |
| `mode` | [`InstanceDiscoveryMode`](g-i.md#schema-instancediscoverymode) | ✓ |  |
| `n` | integer | ✓ |  |
| `params` | [`DynamicContentRowParams`](d-f.md#schema-dynamiccontentrowparams) | ✓ |  |
| `region` | [`InstanceRegion`](g-i.md#schema-instanceregion) \| null | ✓ |  |
| `type` | string | ✓ |  |
| `worldPool` | [`InstanceDiscoveryWorldPool`](g-i.md#schema-instancediscoveryworldpool) |  |  |


#### `DynamicContentRowParams` { #schema-dynamiccontentrowparams }

Type: `object`


#### `DynamicContentRowResultsInclusion` { #schema-dynamiccontentrowresultsinclusion }

Type: `string`


#### `DynamicContentRowScope` { #schema-dynamiccontentrowscope }

Type: `string`


#### `DynamicContentRowSortHeading` { #schema-dynamiccontentrowsortheading }

Type: `string`


#### `DynamicContentRowSortOwnership` { #schema-dynamiccontentrowsortownership }

Type: `string`


#### `DynamicContentRowWorlds` { #schema-dynamiccontentrowworlds }

A row of worlds, which has no `type`, or a row whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `platform` | string | ✓ | Usually "ThisPlatformSupported", but can also be other values such as "all" or platform specific identifiers. |
| `avatarSpecific` | boolean |  |  |
| `bannersTag` | string |  |  |
| `index` | integer |  |  |
| `shortName` | [`LocalizableString`](j-l.md#schema-localizablestring) \| null |  |  |
| `sortHeading` | [`DynamicContentRowSortHeading`](d-f.md#schema-dynamiccontentrowsortheading) | ✓ |  |
| `sortOrder` | [`OrderOption`](m-o.md#schema-orderoption) | ✓ |  |
| `sortOwnership` | [`DynamicContentRowSortOwnership`](d-f.md#schema-dynamiccontentrowsortownership) | ✓ |  |
| `tag` | string |  | Tag to filter content for this row. Not a `Tag`: that type forbids the empty string, which this field uses for a row that is not tag-filtered. |
| `type` | string |  |  |


#### `EarningsMetrics` { #schema-earningsmetrics }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `breakdown` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `sellerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `totals` | [`EarningsMetricsTotals`](d-f.md#schema-earningsmetricstotals) | ✓ |  |


#### `EarningsMetricsTotals` { #schema-earningsmetricstotals }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `otpEarnings` | integer | ✓ |  |
| `otpPurchaseCount` | integer | ✓ |  |
| `subscriberEarnings` | integer | ✓ |  |
| `subscriberMonths` | integer | ✓ |  |
| `totalEarnings` | integer | ✓ |  |


#### `EconomyAccount` { #schema-economyaccount }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accountActivatedOn` | string (date-time) | ✓ |  |
| `accountId` | integer | ✓ |  |
| `accountSellerRegisteredOn` | string (date-time) |  |  |
| `accountSellerStatus` | string |  |  |
| `blocked` | boolean | ✓ |  |
| `canEarn` | boolean |  |  |
| `canPayout` | boolean |  |  |
| `canSpend` | boolean | ✓ |  |
| `limits` | [`EconomyAccountLimits`](d-f.md#schema-economyaccountlimits) |  |  |
| `skrillEmail` | string |  |  |
| `source` | string | ✓ |  |
| `tiliaId` | string |  |  |
| `tiliaType` | string |  |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `EconomyAccountLimits` { #schema-economyaccountlimits }

Returned only when `getLimits` is set.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buyingTokenMaxPerDay` | integer | ✓ |  |
| `buyingTokenRemainingAllowed` | integer | ✓ |  |


#### `EconomyBalances` { #schema-economybalances }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `balance` | integer | ✓ |  |
| `earnings` | integer |  |  |
| `standard` | integer | ✓ |  |


#### `EconomyPayout` { #schema-economypayout }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `paymentAmountTokens` | integer | ✓ |  |
| `paymentAmountUsd` | integer | ✓ |  |
| `paymentCreated` | string (date-time) | ✓ |  |
| `paymentOutId` | integer | ✓ |  |
| `paymentPlatform` | string | ✓ |  |
| `paymentPlatformCode` | integer | ✓ |  |
| `paymentStatus` | string | ✓ |  |
| `paymentStatusCode` | integer | ✓ |  |
| `paymentUpdated` | string (date-time) | ✓ |  |
| `platformPaymentGuid` | string |  |  |
| `platformPaymentMethod` | string |  |  |
| `reversalDate` | string (date-time) |  |  |
| `reversalReason` | string |  |  |
| `reversalReasonCode` | integer |  |  |
| `reversalTransactionId` | integer |  |  |
| `transactionId` | integer | ✓ |  |


#### `EconomyPayoutEligibility` { #schema-economypayouteligibility }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `issue` | string | ✓ |  |
| `okBalance` | boolean | ✓ |  |
| `okFrequency` | boolean | ✓ |  |
| `okNotOngoing` | boolean | ✓ |  |
| `okStanding` | boolean | ✓ |  |


#### `EconomyPayoutList` { #schema-economypayoutlist }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `payouts` | [`EconomyPayout`](d-f.md#schema-economypayout)[] | ✓ |  |


#### `EconomyPayoutStatus` { #schema-economypayoutstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accountId` | integer | ✓ |  |
| `activePayout` | [`EconomyPayout`](d-f.md#schema-economypayout) \| null |  |  |
| `activePayoutCancellable` | boolean | ✓ |  |
| `activePayoutTiliaAmount` | integer | ✓ |  |
| `earningsBalance` | integer | ✓ |  |
| `eligibility` | [`EconomyPayoutEligibility`](d-f.md#schema-economypayouteligibility) | ✓ |  |
| `payoutEligible` | boolean | ✓ |  |
| `tiliaId` | string | ✓ |  |


#### `EconomyStatus` { #schema-economystatus }

Whether the economy is accepting requests.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `economyOnline` | boolean | ✓ |  |
| `economyState` | integer | ✓ |  |


#### `EditPrintRequest` { #schema-editprintrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `image` | string (binary) | ✓ | The binary blob of the png file. |
| `note` | string |  | The caption for the image. |


#### `EmojiID` { #schema-emojiid }

A default emoji, or the FileID of an uploaded one.


#### `EquipInventoryItemRequest` { #schema-equipinventoryitemrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `equipSlot` | [`InventoryEquipSlot`](g-i.md#schema-inventoryequipslot) | ✓ |  |


#### `Error` { #schema-error }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `error` | [`Response`](p-r.md#schema-response) |  |  |


#### `Favorite` { #schema-favorite }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ | MUST be either AvatarID, UserID or WorldID. |
| `id` | [`FavoriteID`](d-f.md#schema-favoriteid) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `type` | [`FavoriteType`](d-f.md#schema-favoritetype) | ✓ |  |


#### `FavoriteGroup` { #schema-favoritegroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string | ✓ |  |
| `id` | [`FavoriteGroupID`](d-f.md#schema-favoritegroupid) | ✓ |  |
| `name` | string | ✓ |  |
| `ownerDisplayName` | string | ✓ |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `type` | [`FavoriteType`](d-f.md#schema-favoritetype) | ✓ |  |
| `visibility` | [`FavoriteGroupVisibility`](d-f.md#schema-favoritegroupvisibility) | ✓ |  |


#### `FavoriteGroupContents` { #schema-favoritegroupcontents }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favorites` | [`FavoriteGroupContentsItem`](d-f.md#schema-favoritegroupcontentsitem)[] | ✓ |  |
| `totalCount` | integer | ✓ |  |


#### `FavoriteGroupContentsItem` { #schema-favoritegroupcontentsitem }

A favorite alongside the object it points at. The object appears under a property named for the favorite's type.


#### `FavoriteGroupContentsItemAvatar` { #schema-favoritegroupcontentsitemavatar }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |
| `avatar` | [`Avatar`](a-c.md#schema-avatar) |  |  |
| `type` | string | ✓ |  |


#### `FavoriteGroupContentsItemBase` { #schema-favoritegroupcontentsitembase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |


#### `FavoriteGroupContentsItemFriend` { #schema-favoritegroupcontentsitemfriend }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |
| `type` | string | ✓ |  |


#### `FavoriteGroupContentsItemUnknown` { #schema-favoritegroupcontentsitemunknown }

A favorite whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |
| `type` | string | ✓ |  |


#### `FavoriteGroupContentsItemVRCPlusWorld` { #schema-favoritegroupcontentsitemvrcplusworld }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |
| `type` | string | ✓ |  |


#### `FavoriteGroupContentsItemWorld` { #schema-favoritegroupcontentsitemworld }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ |  |
| `id` | string | ✓ |  |
| `tags` | string[] | ✓ |  |
| `type` | string | ✓ |  |
| `world` | [`FavoriteGroupWorld`](d-f.md#schema-favoritegroupworld) |  |  |


#### `FavoriteGroupID` { #schema-favoritegroupid }

Type: `string`


#### `FavoriteGroupLimits` { #schema-favoritegrouplimits }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatar` | integer | ✓ |  |
| `friend` | integer | ✓ |  |
| `vrcPlusWorld` | integer | ✓ |  |
| `world` | integer | ✓ |  |


#### `FavoriteGroupList` { #schema-favoritegrouplist }

A user's favorite groups of one type, with the limits that apply to them.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteGroups` | [`FavoriteGroupSummary`](d-f.md#schema-favoritegroupsummary)[] | ✓ |  |
| `maxFavoriteGroups` | integer |  | Only returned when the owner is the currently authenticated user. |
| `maxFavoritesPerGroup` | integer |  | Only returned when the owner is the currently authenticated user. |


#### `FavoriteGroupSummary` { #schema-favoritegroupsummary }

A favorite group as listed for one favorite type.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `displayName` | string | ✓ |  |
| `id` | [`FavoriteGroupID`](d-f.md#schema-favoritegroupid) | ✓ |  |
| `name` | string | ✓ |  |
| `numFavorites` | integer | ✓ |  |
| `visibility` | [`FavoriteGroupVisibility`](d-f.md#schema-favoritegroupvisibility) | ✓ |  |


#### `FavoriteGroupVisibility` { #schema-favoritegroupvisibility }

Enum: `friends`, `private`, `public`


#### `FavoriteGroupWorld` { #schema-favoritegroupworld }


#### `FavoriteID` { #schema-favoriteid }

Type: `string`


#### `FavoriteLimits` { #schema-favoritelimits }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `defaultMaxFavoriteGroups` | integer | ✓ |  |
| `defaultMaxFavoritesPerGroup` | integer | ✓ |  |
| `maxFavoriteGroups` | [`FavoriteGroupLimits`](d-f.md#schema-favoritegrouplimits) | ✓ |  |
| `maxFavoritesPerGroup` | [`FavoriteGroupLimits`](d-f.md#schema-favoritegrouplimits) | ✓ |  |


#### `FavoriteName` { #schema-favoritename }

Type: `string`


#### `FavoriteType` { #schema-favoritetype }

Enum: `avatar`, `friend`, `vrcPlusWorld`, `world`


#### `FavoritedWorld` { #schema-favoritedworld }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string |  | The author's account of how AI was used in the world. Empty when the author gave none. |
| `authorId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `authorName` | string | ✓ |  |
| `capacity` | integer | ✓ |  |
| `created_at` | string (date-time) |  |  |
| `defaultContentSettings` | [`InstanceContentSettings`](g-i.md#schema-instancecontentsettings) |  |  |
| `description` | string |  |  |
| `disabledPropAbilities` | string[] |  |  |
| `favoriteGroup` | string |  |  |
| `favoriteId` | [`FavoriteID`](d-f.md#schema-favoriteid) |  |  |
| `favorites` | integer |  | default `0` |
| `featured` | boolean |  | default `False` |
| `heat` | integer |  | default `0` |
| `id` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isHypeTrainEligible` | boolean |  |  |
| `labsPublicationDate` | string |  |  |
| `major_updated_at` | string (date-time) |  |  |
| `name` | string | ✓ |  |
| `occupants` | integer |  | default `0` |
| `organization` | string |  | default `vrchat` |
| `popularity` | integer |  | default `0` |
| `previewYoutubeId` | string |  |  |
| `publicationDate` | string |  |  |
| `recommendedCapacity` | integer |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) |  |  |
| `supportedPlatforms` | [`Platform`](p-r.md#schema-platform)[] |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `udonProducts` | [`UdonProductId`](s-u.md#schema-udonproductid)[] |  |  |
| `unityPackages` | [`UnityPackage`](s-u.md#schema-unitypackage)[] |  |  |
| `updated_at` | string (date-time) |  |  |
| `urlList` | string[] |  |  |
| `version` | integer |  |  |
| `visits` | integer |  | default `0` |


#### `Feedback` { #schema-feedback }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `commenterId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `commenterName` | string | ✓ |  |
| `contentAuthorId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `contentAuthorName` | string | ✓ |  |
| `contentId` | string | ✓ |  |
| `contentName` | string |  |  |
| `contentType` | string | ✓ |  |
| `contentVersion` | integer | ✓ |  |
| `description` | string |  |  |
| `id` | [`FeedbackID`](d-f.md#schema-feedbackid) | ✓ |  |
| `reason` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `type` | string | ✓ |  |


#### `FeedbackID` { #schema-feedbackid }

Type: `string`


#### `File` { #schema-file }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `animationStyle` | [`ImageAnimationStyle`](g-i.md#schema-imageanimationstyle) |  |  |
| `extension` | string | ✓ |  |
| `frames` | integer |  | The number of frames for animated spritesheet images. |
| `framesOverTime` | integer |  | The frames per second for animated spritesheet images. |
| `id` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `loopStyle` | [`ImageLoopStyle`](g-i.md#schema-imageloopstyle) |  |  |
| `maskTag` | [`ImageMask`](g-i.md#schema-imagemask) |  |  |
| `mimeType` | [`MIMEType`](m-o.md#schema-mimetype) | ✓ |  |
| `modifiedThumbnailFileName` | string |  |  |
| `name` | string | ✓ |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `versions` | [`FileVersion`](d-f.md#schema-fileversion)[] | ✓ |  |


#### `FileAnalysis` { #schema-fileanalysis }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarStats` | [`FileAnalysisAvatarStats`](d-f.md#schema-fileanalysisavatarstats) | ✓ |  |
| `created_at` | string (date-time) |  |  |
| `encryptionKey` | string |  |  |
| `fileSize` | integer | ✓ |  |
| `performanceRating` | [`PerformanceRatings`](p-r.md#schema-performanceratings) |  |  |
| `success` | boolean | ✓ |  |
| `uncompressedSize` | integer | ✓ |  |


#### `FileAnalysisAvatarStats` { #schema-fileanalysisavatarstats }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `animatorCount` | integer | ✓ |  |
| `audioSourceCount` | integer | ✓ |  |
| `blendShapeCount` | integer | ✓ |  |
| `boneCount` | integer | ✓ |  |
| `bounds` | number[] | ✓ |  |
| `cameraCount` | integer |  |  |
| `clothCount` | integer | ✓ |  |
| `constraintCount` | integer | ✓ |  |
| `constraintDepth` | integer | ✓ |  |
| `contactCount` | integer | ✓ |  |
| `customExpressions` | boolean | ✓ |  |
| `customizeAnimationLayers` | boolean | ✓ |  |
| `enableEyeLook` | boolean | ✓ |  |
| `lightCount` | integer | ✓ |  |
| `lineRendererCount` | integer | ✓ |  |
| `lipSync` | integer | ✓ |  |
| `materialCount` | integer | ✓ |  |
| `materialSlotsUsed` | integer | ✓ |  |
| `meshCount` | integer | ✓ |  |
| `meshIndices` | integer | ✓ |  |
| `meshParticleMaxPolygons` | integer | ✓ |  |
| `meshPolygons` | integer | ✓ |  |
| `meshVertices` | integer | ✓ |  |
| `particleCollisionEnabled` | boolean | ✓ |  |
| `particleSystemCount` | integer | ✓ |  |
| `particleTrailsEnabled` | boolean | ✓ |  |
| `physBoneColliderCount` | integer | ✓ |  |
| `physBoneCollisionCheckCount` | integer | ✓ |  |
| `physBoneComponentCount` | integer | ✓ |  |
| `physBoneTransformCount` | integer | ✓ |  |
| `physicsColliders` | integer | ✓ |  |
| `physicsRigidbodies` | integer | ✓ |  |
| `raycastCount` | integer |  |  |
| `skinnedMeshCount` | integer | ✓ |  |
| `skinnedMeshIndices` | integer | ✓ |  |
| `skinnedMeshPolygons` | integer | ✓ |  |
| `skinnedMeshVertices` | integer | ✓ |  |
| `totalClothVertices` | integer | ✓ |  |
| `totalIndices` | integer | ✓ |  |
| `totalMaxParticles` | integer | ✓ |  |
| `totalPolygons` | integer | ✓ |  |
| `totalTextureUsage` | integer | ✓ |  |
| `totalVertices` | integer | ✓ |  |
| `trailRendererCount` | integer | ✓ |  |
| `writeDefaultsUsed` | boolean | ✓ |  |


#### `FileData` { #schema-filedata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | [`FileDataCategory`](d-f.md#schema-filedatacategory) | ✓ |  |
| `fileName` | string | ✓ |  |
| `md5` | string |  |  |
| `sizeInBytes` | integer | ✓ |  |
| `status` | [`FileStatus`](d-f.md#schema-filestatus) | ✓ |  |
| `uploadId` | string | ✓ | default `` |
| `url` | string | ✓ |  |


#### `FileDataCategory` { #schema-filedatacategory }

Enum: `multipart`, `queued`, `simple`


#### `FileDataType` { #schema-filedatatype }

Enum: `delta`, `file`, `signature`


#### `FileID` { #schema-fileid }

Type: `string`


#### `FileStatus` { #schema-filestatus }

Enum: `complete`, `none`, `queued`, `waiting`


#### `FileUploadURL` { #schema-fileuploadurl }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `url` | string | ✓ |  |


#### `FileVersion` { #schema-fileversion }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `deleted` | boolean |  | Usually only present if `true` — default `True` |
| `delta` | [`FileData`](d-f.md#schema-filedata) |  |  |
| `file` | [`FileData`](d-f.md#schema-filedata) |  |  |
| `signature` | [`FileData`](d-f.md#schema-filedata) |  |  |
| `status` | [`FileStatus`](d-f.md#schema-filestatus) | ✓ |  |
| `version` | integer | ✓ | Incremental version counter, can only be increased. — default `0` |


#### `FileVersionUploadStatus` { #schema-fileversionuploadstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `etags` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ | Unknown |
| `fileName` | string | ✓ |  |
| `maxParts` | integer | ✓ |  |
| `nextPartNumber` | integer | ✓ |  |
| `parts` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `uploadId` | string | ✓ |  |


#### `FinishFileDataUploadRequest` { #schema-finishfiledatauploadrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `etags` | string[] |  | Array of ETags uploaded. |
| `maxParts` | string | ✓ | Always a zero in string form, despite how many parts uploaded. — default `0` — **deprecated** |
| `nextPartNumber` | string | ✓ | Always a zero in string form, despite how many parts uploaded. — default `0` — **deprecated** |


#### `FollowCalendarEventRequest` { #schema-followcalendareventrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isFollowing` | boolean | ✓ |  |


#### `FriendRequestStatus` { #schema-friendrequeststatus }

State of a friend request between the caller and this user. VRChat sends the string `"null"`, not JSON `null`.

Type: `string`


#### `FriendStatus` { #schema-friendstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `incomingRequest` | boolean | ✓ | default `False` |
| `isFriend` | boolean | ✓ | default `False` |
| `outgoingRequest` | boolean | ✓ | default `False` |


#### `FrontendVariant` { #schema-frontendvariant }

Enum: `internal`, `public`


