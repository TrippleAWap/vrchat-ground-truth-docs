# Schemas `J-L`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `Jam` { #schema-jam }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) |  |  |
| `description` | string | ✓ |  |
| `id` | [`JamID`](j-l.md#schema-jamid) | ✓ |  |
| `isVisible` | boolean | ✓ |  |
| `moreInfo` | string | ✓ |  |
| `state` | string | ✓ | One of: - submissions_open - closed |
| `stateChangeDates` | [`JamStateChangeDates`](j-l.md#schema-jamstatechangedates) | ✓ |  |
| `submissionContentGateDate` | string (date-time) | ✓ |  |
| `submissionContentGated` | boolean | ✓ |  |
| `title` | string | ✓ |  |
| `type` | string | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |


#### `JamID` { #schema-jamid }

Type: `string`


#### `JamStateChangeDates` { #schema-jamstatechangedates }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `closed` | string (date-time) |  |  |
| `submissionsClosed` | string (date-time) |  |  |
| `submissionsOpened` | string (date-time) |  |  |
| `winnersSelected` | string (date-time) |  |  |


#### `JamSubmission` { #schema-jamsubmission }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentId` | string | ✓ | Either world ID or avatar ID |
| `created_at` | string (date-time) | ✓ |  |
| `description` | string | ✓ |  |
| `id` | [`JamSubmissionID`](j-l.md#schema-jamsubmissionid) | ✓ |  |
| `jamId` | [`JamID`](j-l.md#schema-jamid) | ✓ |  |
| `ratingsScore` | integer | ✓ |  |
| `submitterId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `JamSubmissionID` { #schema-jamsubmissionid }

Type: `string`


#### `JoinGroupRequest` { #schema-joingrouprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `inviteId` | string |  |  |


#### `LanguageCode` { #schema-languagecode }

Represents a spoken language, signed language, or the absence of linguistic content. Valid language codes and display names are the keys and values respectively in the `$.constants.LANGUAGE.SPOKEN_LANGUAGE_OPTIONS` object from `GET /config`.

Type: `string`


#### `LanguageTag` { #schema-languagetag }

A BCP-47 language tag.

Type: `string`


#### `License` { #schema-license }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `forAction` | [`LicenseAction`](j-l.md#schema-licenseaction) | ✓ |  |
| `forId` | string | ✓ | Either a AvatarID, LicenseGroupID, PermissionID or ProductID. This depends on the `forType` field. |
| `forName` | string | ✓ |  |
| `forType` | [`LicenseType`](j-l.md#schema-licensetype) | ✓ |  |


#### `LicenseAction` { #schema-licenseaction }

Enum: `have`, `wear`


#### `LicenseGroup` { #schema-licensegroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ |  |
| `id` | [`LicenseGroupID`](j-l.md#schema-licensegroupid) | ✓ |  |
| `licenses` | [`License`](j-l.md#schema-license)[] | ✓ |  |
| `name` | string | ✓ |  |


#### `LicenseGroupID` { #schema-licensegroupid }

Type: `string`


#### `LicenseType` { #schema-licensetype }

Enum: `avatar`, `licenseGroup`, `permission`, `product`


#### `LimitedGroup` { #schema-limitedgroup }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  |  |
| `bannerUrl` | string |  |  |
| `createdAt` | string (date-time) |  |  |
| `description` | string |  |  |
| `discriminator` | [`GroupDiscriminator`](g-i.md#schema-groupdiscriminator) |  |  |
| `galleries` | [`GroupGallery`](g-i.md#schema-groupgallery)[] |  |  |
| `iconId` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `isSearchable` | boolean |  |  |
| `memberCount` | integer |  |  |
| `membershipStatus` | [`GroupMemberStatus`](g-i.md#schema-groupmemberstatus) |  |  |
| `name` | string |  |  |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |
| `nameplateId` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `nameplateUrl` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `onlineMemberCount` | integer |  |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `rules` | string |  |  |
| `shortCode` | [`GroupShortCode`](g-i.md#schema-groupshortcode) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |


#### `LimitedInstance` { #schema-limitedinstance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`InstanceAccessType`](g-i.md#schema-instanceaccesstype) | ✓ |  |
| `active` | boolean | ✓ | default `True` |
| `calendarEntryId` | [`CalendarID`](a-c.md#schema-calendarid) \| null | ✓ |  |
| `capacity` | integer | ✓ |  |
| `categoryId` | [`InstanceCategoryID`](g-i.md#schema-instancecategoryid) \| null | ✓ |  |
| `creationLanguages` | [`LanguageTag`](j-l.md#schema-languagetag)[] | ✓ | The `languages` the instance was created with. |
| `description` | string | ✓ |  |
| `disabledPropAbilities` | string[] | ✓ |  |
| `displayName` | string |  |  |
| `displayVibeId` | [`InstanceVibeID`](g-i.md#schema-instancevibeid) \| null | ✓ |  |
| `dominantLanguage` | [`LanguageTag`](j-l.md#schema-languagetag) | ✓ | Empty while the instance has no users. |
| `friendIcons` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `friendOccupants` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `full` | boolean | ✓ | default `False` |
| `groupAccessType` | [`GroupAccessType`](g-i.md#schema-groupaccesstype) |  |  |
| `hasCapacityForYou` | boolean |  |  |
| `id` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `languageRatio` | [`InstanceLanguageRatio`](g-i.md#schema-instancelanguageratio) | ✓ |  |
| `languages` | [`LanguageTag`](j-l.md#schema-languagetag)[] | ✓ | The keys of languageRatio, ordered by their share of the instance. |
| `languagesIso639` | [`LanguageCode`](j-l.md#schema-languagecode)[] | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `minimumAvatarPerformance` | string | ✓ |  |
| `n_users` | integer | ✓ |  |
| `ownerIconUrl` | string | ✓ | The icon of the group `ownerId` names, or `null` when `ownerId` is. |
| `ownerId` | [`InstanceOwnerId`](g-i.md#schema-instanceownerid) | ✓ |  |
| `ownerName` | string | ✓ | The `name` of the group `ownerId` names, or `null` when `ownerId` is. |
| `permanent` | boolean | ✓ | default `False` |
| `photonRegion` | [`Region`](p-r.md#schema-region) | ✓ |  |
| `platforms` | [`InstancePlatforms`](g-i.md#schema-instanceplatforms) | ✓ |  |
| `queueEnabled` | boolean | ✓ |  |
| `queueSize` | integer | ✓ |  |
| `recommendedCapacity` | integer | ✓ |  |
| `region` | [`InstanceRegion`](g-i.md#schema-instanceregion) | ✓ |  |
| `roleRestricted` | boolean |  |  |
| `shortName` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | The tags array on Instances usually contain the language tags of the people in the instance. |
| `type` | [`InstanceType`](g-i.md#schema-instancetype) | ✓ |  |
| `userCount` | integer | ✓ |  |
| `userIcons` | string[] | ✓ |  |
| `vibeIds` | [`InstanceVibeID`](g-i.md#schema-instancevibeid)[] | ✓ |  |
| `world` | [`World`](v-z.md#schema-world) | ✓ |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |


#### `LimitedUnityPackage` { #schema-limitedunitypackage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `created_at` | string (date-time) | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `unityVersion` | string | ✓ |  |


#### `LimitedUserFriend` { #schema-limiteduserfriend }

User object received when querying your friends list

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `currentAvatarImageUrl` | [`CurrentAvatarImageUrl`](a-c.md#schema-currentavatarimageurl) |  |  |
| `developerType` | [`DeveloperType`](d-f.md#schema-developertype) | ✓ |  |
| `discordId` | [`DiscordID`](d-f.md#schema-discordid) |  |  |
| `displayName` | string | ✓ |  |
| `friendKey` | string | ✓ |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `isFriend` | boolean | ✓ |  |
| `last_activity` | string (date-time) | ✓ |  |
| `last_login` | string (date-time) | ✓ |  |
| `last_mobile` | string (date-time) | ✓ |  |
| `last_platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `location` | string | ✓ |  |
| `nameplateEffect` | string |  |  |
| `platform` | string | ✓ |  |
| `profileEffect` | string |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | <- Always empty. |


#### `LimitedUserGroups` { #schema-limitedusergroups }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  |  |
| `bannerUrl` | string |  |  |
| `description` | string |  |  |
| `discriminator` | [`GroupDiscriminator`](g-i.md#schema-groupdiscriminator) |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `iconId` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`GroupMemberID`](g-i.md#schema-groupmemberid) |  |  |
| `isRepresenting` | boolean |  |  |
| `lastPostCreatedAt` | string (date-time) |  |  |
| `lastPostReadAt` | string (date-time) |  |  |
| `memberCount` | integer |  |  |
| `memberVisibility` | [`GroupUserVisibility`](g-i.md#schema-groupuservisibility) |  |  |
| `mutualGroup` | boolean |  |  |
| `name` | string |  |  |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |
| `nameplateId` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `nameplateUrl` | string |  |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `privacy` | [`GroupPrivacy`](g-i.md#schema-groupprivacy) |  |  |
| `shortCode` | [`GroupShortCode`](g-i.md#schema-groupshortcode) |  |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) |  |  |


#### `LimitedUserInstance` { #schema-limiteduserinstance }

User object received when querying your own instance

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ageVerificationStatus` | [`AgeVerificationStatus`](a-c.md#schema-ageverificationstatus) | ✓ |  |
| `ageVerified` | [`AgeVerified`](a-c.md#schema-ageverified) | ✓ |  |
| `allowAvatarCopying` | boolean | ✓ |  |
| `bio` | string |  |  |
| `bioLinks` | string[] |  |  |
| `currentAvatarImageUrl` | [`CurrentAvatarImageUrl`](a-c.md#schema-currentavatarimageurl) |  |  |
| `currentAvatarTags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `currentAvatarThumbnailImageUrl` | [`CurrentAvatarThumbnailImageUrl`](a-c.md#schema-currentavatarthumbnailimageurl) |  |  |
| `date_joined` | string (date-time) | ✓ |  |
| `developerType` | [`DeveloperType`](d-f.md#schema-developertype) | ✓ |  |
| `displayName` | string | ✓ |  |
| `friendKey` | string | ✓ |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `imageUrl` | string |  |  |
| `isFriend` | boolean | ✓ |  |
| `last_activity` | string (date-time) | ✓ |  |
| `last_mobile` | string (date-time) |  |  |
| `last_platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `profilePicOverride` | string |  |  |
| `profilePicOverrideThumbnail` | string |  |  |
| `pronouns` | string | ✓ |  |
| `state` | [`UserState`](s-u.md#schema-userstate) |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `userIcon` | string |  |  |


#### `LimitedUserSearch` { #schema-limitedusersearch }

User object received when searching

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `developerType` | [`DeveloperType`](d-f.md#schema-developertype) | ✓ |  |
| `displayName` | string | ✓ |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `isFriend` | boolean | ✓ |  |
| `last_platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `nameplateEffect` | string |  |  |
| `profileEffect` | string |  |  |
| `pronouns` | string |  |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | <- Always empty. |


#### `LimitedWorld` { #schema-limitedworld }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `capacity` | integer | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `defaultContentSettings` | [`InstanceContentSettings`](g-i.md#schema-instancecontentsettings) |  |  |
| `disabledPropAbilities` | string[] |  |  |
| `favorites` | integer | ✓ | default `0` |
| `heat` | integer | ✓ | default `0` |
| `id` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isHypeTrainEligible` | boolean |  |  |
| `labsPublicationDate` | string | ✓ |  |
| `major_updated_at` | string (date-time) | ✓ |  |
| `name` | string | ✓ |  |
| `occupants` | integer | ✓ | default `0` |
| `organization` | string | ✓ | default `vrchat` |
| `pendingUpload` | boolean |  |  |
| `popularity` | integer | ✓ | default `0` |
| `previewYoutubeId` | string |  |  |
| `publicationDate` | string | ✓ |  |
| `recommendedCapacity` | integer |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) |  |  |
| `supportedPlatforms` | [`Platform`](p-r.md#schema-platform)[] | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `udonProducts` | [`UdonProductId`](s-u.md#schema-udonproductid)[] |  |  |
| `unityPackages` | [`LimitedUnityPackage`](j-l.md#schema-limitedunitypackage)[] | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `visits` | integer |  | default `0` |


#### `LocalDateTime` { #schema-localdatetime }

A date and time of the pattern `M/d/yyyy h:mm:ss tt` (see C Sharp `System.DateTime`)

Type: `string`


#### `LocalizableString` { #schema-localizablestring }


#### `LocalizedString` { #schema-localizedstring }

A string the client resolves through its localization table, falling back to `fallback` when the key is unknown.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fallback` | string | ✓ | The text to show when `key` cannot be resolved. |
| `key` | string | ✓ | The localization key. |


#### `LocationID` { #schema-locationid }

Represents a unique location, consisting of a world identifier and an instance identifier, or "offline" if the user is not on your friends list.

Type: `string`


