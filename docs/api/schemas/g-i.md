# Schemas `G-I`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `GlobalInventoryItem` { #schema-globalinventoryitem }

An inventory item flagged `global`. It belongs to no account, so it carries no holder, quantity or timestamps.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acquisition` | string | ✓ |  |
| `attribution` | [`GlobalInventoryItemAttribution`](g-i.md#schema-globalinventoryitemattribution) | ✓ |  |
| `collections` | string[] | ✓ |  |
| `defaultAttributes` | [`InventoryDefaultAttributes`](g-i.md#schema-inventorydefaultattributes) | ✓ |  |
| `description` | string | ✓ |  |
| `equipSlot` | [`InventoryEquipSlot`](g-i.md#schema-inventoryequipslot) | ✓ |  |
| `equipSlots` | [`InventoryEquipSlot`](g-i.md#schema-inventoryequipslot)[] | ✓ |  |
| `flags` | string[] | ✓ |  |
| `id` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isArchived` | boolean | ✓ |  |
| `isSeen` | boolean | ✓ |  |
| `itemType` | [`InventoryItemType`](g-i.md#schema-inventoryitemtype) | ✓ |  |
| `itemTypeLabel` | string | ✓ |  |
| `metadata` | [`InventoryMetadata`](g-i.md#schema-inventorymetadata) | ✓ |  |
| `name` | string | ✓ |  |
| `productId` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `templateId` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) | ✓ |  |
| `userAttributes` | [`InventoryDefaultAttributes`](g-i.md#schema-inventorydefaultattributes) | ✓ |  |
| `validateUserAttributes` | boolean | ✓ |  |


#### `GlobalInventoryItemAttribution` { #schema-globalinventoryitemattribution }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `creator` | [`GlobalInventoryItemAttributionCreator`](g-i.md#schema-globalinventoryitemattributioncreator) | ✓ |  |


#### `GlobalInventoryItemAttributionCreator` { #schema-globalinventoryitemattributioncreator }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `customName` | string | ✓ |  |
| `userId` | string | ✓ |  |


#### `Group` { #schema-group }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ageVerificationBetaCode` | string |  |  |
| `ageVerificationBetaSlots` | number |  |  |
| `ageVerificationSlotsAvailable` | boolean |  |  |
| `allowGroupJoinPrompt` | boolean |  |  |
| `badges` | string[] |  |  |
| `bannerId` | string |  |  |
| `bannerUrl` | string |  |  |
| `createdAt` | string (date-time) |  |  |
| `description` | string |  |  |
| `discriminator` | [`GroupDiscriminator`](g-i.md#schema-groupdiscriminator) |  |  |
| `galleries` | [`GroupGallery`](g-i.md#schema-groupgallery)[] |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `iconId` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `isVerified` | boolean |  | default `False` |
| `joinState` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) |  |  |
| `languages` | string[] |  |  |
| `lastPostCreatedAt` | string (date-time) |  |  |
| `links` | string[] |  |  |
| `memberCount` | integer |  |  |
| `memberCountSyncedAt` | string (date-time) |  |  |
| `membershipStatus` | [`GroupMemberStatus`](g-i.md#schema-groupmemberstatus) |  |  |
| `myMember` | [`GroupMyMember`](g-i.md#schema-groupmymember) \| null |  |  |
| `name` | string |  |  |
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) |  |  |
| `nameplateId` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `nameplateUrl` | string |  |  |
| `onlineMemberCount` | integer |  |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `privacy` | [`GroupPrivacy`](g-i.md#schema-groupprivacy) |  |  |
| `roles` | [`GroupRole`](g-i.md#schema-grouprole)[] |  | Only returned if ?includeRoles=true is specified. |
| `rules` | string |  |  |
| `shortCode` | [`GroupShortCode`](g-i.md#schema-groupshortcode) |  |  |
| `storeId` | [`StoreID`](s-u.md#schema-storeid) \| null |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `transferTargetId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |
| `updatedAt` | string (date-time) |  |  |


#### `GroupAccessType` { #schema-groupaccesstype }

Group access type when the instance type is "group"

Enum: `members`, `plus`, `public`


#### `GroupAnnouncement` { #schema-groupannouncement }

An announcement is stored as a group post, so `POST /groups/{groupId}/announcement` answers with the post fields below as well as the announcement ones.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |
| `createdAt` | string (date-time) |  |  |
| `editorId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) \| null |  |  |
| `id` | [`GroupAnnouncementID`](g-i.md#schema-groupannouncementid) \| null |  |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `imageUrl` | string |  |  |
| `roleIds` | [`GroupRoleIDList`](g-i.md#schema-grouproleidlist) |  |  |
| `text` | string |  |  |
| `title` | string |  |  |
| `updatedAt` | string (date-time) |  |  |
| `visibility` | string |  |  |


#### `GroupAnnouncementID` { #schema-groupannouncementid }

Type: `string`


#### `GroupAuditLog` { #schema-groupauditlog }

A group audit log entry. The shape of `data` depends on `eventType`.


#### `GroupAuditLogBase` { #schema-groupauditlogbase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |


#### `GroupAuditLogBooleanChange` { #schema-groupauditlogbooleanchange }

A boolean field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | boolean | ✓ |  |
| `old` | boolean | ✓ |  |


#### `GroupAuditLogDataEmpty` { #schema-groupauditlogdataempty }

Type: `object`


#### `GroupAuditLogDataGroupAnnouncement` { #schema-groupauditlogdatagroupannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the announcement author. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID attached to the announcement. |
| `sendNotification` | boolean | ✓ | Whether a notification was sent for this announcement. |
| `text` | string | ✓ | The text content of the announcement. |
| `title` | string | ✓ | The title of the announcement. |


#### `GroupAuditLogDataGroupCalendarEventCreate` { #schema-groupauditlogdatagroupcalendareventcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`CalendarEventAccess`](a-c.md#schema-calendareventaccess) | ✓ |  |
| `description` | string | ✓ | The description of the calendar event. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID for the event. |
| `title` | string | ✓ | The title of the calendar event. |
| `type` | string | ✓ | The type of calendar entry. |


#### `GroupAuditLogDataGroupCalendarEventDelete` { #schema-groupauditlogdatagroupcalendareventdelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`CalendarEventAccess`](a-c.md#schema-calendareventaccess) | ✓ |  |
| `description` | string | ✓ | The description of the calendar event. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID for the event. |
| `title` | string | ✓ | The title of the calendar event. |
| `type` | string | ✓ | The type of calendar entry. |
| `category` | string | ✓ | The category of the event. |
| `closeInstanceAfterEndMinutes` | integer | ✓ | Minutes after the event ends to close the instance. |
| `createdAt` | string (date-time) | ✓ | The creation timestamp. |
| `deletedAt` | string (date-time) | ✓ | The deletion timestamp. |
| `durationInMs` | integer | ✓ | The duration of the event in milliseconds. |
| `endsAt` | string (date-time) | ✓ | The end timestamp. |
| `featured` | boolean | ✓ | Whether the event is featured. |
| `guestEarlyJoinMinutes` | integer | ✓ | Minutes before the start that guests can join. |
| `hostEarlyJoinMinutes` | integer | ✓ | Minutes before the start that hosts can join. |
| `interestedUserCount` | integer | ✓ | The number of interested users. |
| `isDraft` | boolean | ✓ | Whether the event is a draft. |
| `languages` | string[] | ✓ | The languages for the event. |
| `occurrenceKind` | [`CalendarEventOccurrenceKind`](a-c.md#schema-calendareventoccurrencekind) | ✓ |  |
| `occurrenceModified` | string | ✓ |  |
| `ownerId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group that owns the event. |
| `platforms` | string[] | ✓ | The supported platforms. |
| `recurrence` | [`CalendarEventRecurrence`](a-c.md#schema-calendareventrecurrence) \| null | ✓ | The recurrence rule. |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | Group roles that may join this event. |
| `seriesId` | string | ✓ | The ID of the recurring series the event belongs to. |
| `shortCode` | string | ✓ | The short code. |
| `startsAt` | string (date-time) | ✓ | The start timestamp. |
| `tags` | string[] | ✓ | The event tags. |
| `updatedAt` | string (date-time) | ✓ | The last update timestamp. |
| `usesInstanceOverflow` | boolean | ✓ | Whether the event uses instance overflow. |


#### `GroupAuditLogDataGroupCreate` { #schema-groupauditlogdatagroupcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `bannerVersion` | integer |  |  |
| `description` | string | ✓ |  |
| `discoverability` | [`GroupAuditLogDataGroupCreateDiscoverability`](g-i.md#schema-groupauditlogdatagroupcreatediscoverability) | ✓ |  |
| `galleries` | [`GroupAuditLogDataGroupCreateGallery`](g-i.md#schema-groupauditlogdatagroupcreategallery)[] |  |  |
| `iconId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `iconVersion` | integer |  |  |
| `joinState` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) | ✓ |  |
| `name` | string | ✓ |  |
| `nameplateAnchor` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `ownerId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `privacy` | [`GroupPrivacy`](g-i.md#schema-groupprivacy) | ✓ |  |
| `rules` | string | ✓ |  |
| `shortCode` | string | ✓ |  |


#### `GroupAuditLogDataGroupCreateDiscoverability` { #schema-groupauditlogdatagroupcreatediscoverability }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isDiscoverableComputed` | boolean | ✓ |  |
| `isModerationDiscoverable` | boolean | ✓ |  |
| `isModerationDiscoverableReason` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `isOverrideDiscoverable` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `isOverrideDiscoverableReason` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |


#### `GroupAuditLogDataGroupCreateGallery` { #schema-groupauditlogdatagroupcreategallery }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The gallery description. |
| `membersOnly` | boolean | ✓ | Whether the gallery is members only. |
| `name` | string | ✓ | The gallery name. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs whose submissions are approved automatically. |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can manage the gallery. |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can submit to the gallery. |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can view the gallery. |
| `_created_at` | string (date-time) | ✓ |  |
| `_id` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) | ✓ |  |
| `_updated_at` | string (date-time) | ✓ |  |


#### `GroupAuditLogDataGroupGalleryCreate` { #schema-groupauditlogdatagroupgallerycreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The gallery description. |
| `membersOnly` | boolean | ✓ | Whether the gallery is members only. |
| `name` | string | ✓ | The gallery name. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs whose submissions are approved automatically. |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can manage the gallery. |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can submit to the gallery. |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can view the gallery. |


#### `GroupAuditLogDataGroupGalleryDelete` { #schema-groupauditlogdatagroupgallerydelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The gallery description. |
| `membersOnly` | boolean | ✓ | Whether the gallery is members only. |
| `name` | string | ✓ | The gallery name. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs whose submissions are approved automatically. |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can manage the gallery. |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can submit to the gallery. |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can view the gallery. |
| `createdAt` | string (date-time) | ✓ | The creation timestamp of the gallery. |
| `updatedAt` | string (date-time) | ✓ | The last update timestamp of the gallery. |


#### `GroupAuditLogDataGroupGalleryUpdate` { #schema-groupauditlogdatagroupgalleryupdate }

Carries only the fields the update changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `membersOnly` | [`GroupAuditLogBooleanChange`](g-i.md#schema-groupauditlogbooleanchange) |  |  |
| `name` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |


#### `GroupAuditLogDataGroupInstanceAnnouncement` { #schema-groupauditlogdatagroupinstanceannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `message` | string | ✓ | The announcement message. |
| `title` | string | ✓ | The announcement title. |


#### `GroupAuditLogDataGroupInstanceClose` { #schema-groupauditlogdatagroupinstanceclose }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupAccessType` | [`GroupAccessType`](g-i.md#schema-groupaccesstype) | ✓ |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that have access to the instance. |


#### `GroupAuditLogDataGroupInstanceCreate` { #schema-groupauditlogdatagroupinstancecreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `calendarEntryId` | [`CalendarID`](a-c.md#schema-calendarid) \| null | ✓ | The calendar entry ID if the instance was created from a calendar event. |
| `groupAccessType` | [`GroupAccessType`](g-i.md#schema-groupaccesstype) | ✓ |  |
| `roleIds` | [`GroupRoleIDList`](g-i.md#schema-grouproleidlist) \| null | ✓ | The role IDs that have access to the instance. |


#### `GroupAuditLogDataGroupInstanceModeration` { #schema-groupauditlogdatagroupinstancemoderation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ | The instance the target was kicked from or warned in. |


#### `GroupAuditLogDataGroupMemberRole` { #schema-groupauditlogdatagroupmemberrole }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `roleId` | [`GroupRoleID`](g-i.md#schema-grouproleid) | ✓ | The ID of the role that was assigned or unassigned. |
| `roleName` | string | ✓ | The name of the role that was assigned or unassigned. |


#### `GroupAuditLogDataGroupMemberUserUpdate` { #schema-groupauditlogdatagroupmemberuserupdate }

Carries only the fields the update changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `managerNotes` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |


#### `GroupAuditLogDataGroupPost` { #schema-groupauditlogdatagrouppost }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the post author. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID attached to the post. |
| `text` | string | ✓ | The text content of the post. |
| `title` | string | ✓ | The title of the post. |
| `visibility` | [`GroupPostVisibility`](g-i.md#schema-grouppostvisibility) | ✓ |  |


#### `GroupAuditLogDataGroupPostCreate` { #schema-groupauditlogdatagrouppostcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the post author. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID attached to the post. |
| `text` | string | ✓ | The text content of the post. |
| `title` | string | ✓ | The title of the post. |
| `visibility` | [`GroupPostVisibility`](g-i.md#schema-grouppostvisibility) | ✓ |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ | The role IDs that can see the post. |
| `sendNotification` | boolean | ✓ | Whether a notification was sent for this post. |


#### `GroupAuditLogDataGroupPostDelete` { #schema-groupauditlogdatagrouppostdelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the post author. |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ | The image file ID attached to the post. |
| `text` | string | ✓ | The text content of the post. |
| `title` | string | ✓ | The title of the post. |
| `visibility` | [`GroupPostVisibility`](g-i.md#schema-grouppostvisibility) | ✓ |  |
| `createdAt` | string (date-time) | ✓ | The creation timestamp of the post. |
| `editorId` | [`UserID`](s-u.md#schema-userid) \| null | ✓ | The ID of the user who last edited the post. |
| `imageUrl` | string (uri) | ✓ | The URL of the post image. |
| `roleIds` | [`GroupRoleIDList`](g-i.md#schema-grouproleidlist) | ✓ | The role IDs that could see the post. |
| `updatedAt` | string (date-time) | ✓ | The last update timestamp of the post. |


#### `GroupAuditLogDataGroupPostUpdate` { #schema-groupauditlogdatagrouppostupdate }

Carries only the fields the update changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `editorId` | [`GroupAuditLogUserIdChange`](g-i.md#schema-groupauditloguseridchange) |  |  |
| `text` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `title` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |


#### `GroupAuditLogDataGroupRole` { #schema-groupauditlogdatagrouprole }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The role description. |
| `isAddedOnJoin` | boolean | ✓ | Whether the role is automatically assigned on join. |
| `isSelfAssignable` | boolean | ✓ | Whether users can self-assign this role. |
| `name` | string | ✓ | The role name. |
| `order` | integer |  | The display order of the role. |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] | ✓ | The permissions assigned to this role. |
| `requiresPurchase` | boolean | ✓ | Whether the role requires a purchase. |
| `requiresTwoFactor` | boolean | ✓ | Whether the role requires two-factor authentication. |


#### `GroupAuditLogDataGroupRoleCreate` { #schema-groupauditlogdatagrouprolecreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The role description. |
| `isAddedOnJoin` | boolean | ✓ | Whether the role is automatically assigned on join. |
| `isSelfAssignable` | boolean | ✓ | Whether users can self-assign this role. |
| `name` | string | ✓ | The role name. |
| `order` | integer |  | The display order of the role. |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] | ✓ | The permissions assigned to this role. |
| `requiresPurchase` | boolean | ✓ | Whether the role requires a purchase. |
| `requiresTwoFactor` | boolean | ✓ | Whether the role requires two-factor authentication. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The group ID. |
| `lastUpdatedByUserId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who last updated the role. |


#### `GroupAuditLogDataGroupRoleDelete` { #schema-groupauditlogdatagrouproledelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ | The role description. |
| `isAddedOnJoin` | boolean | ✓ | Whether the role is automatically assigned on join. |
| `isSelfAssignable` | boolean | ✓ | Whether users can self-assign this role. |
| `name` | string | ✓ | The role name. |
| `order` | integer | ✓ | The display order of the role. |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] | ✓ | The permissions assigned to this role. |
| `requiresPurchase` | boolean | ✓ | Whether the role requires a purchase. |
| `requiresTwoFactor` | boolean | ✓ | Whether the role requires two-factor authentication. |
| `createdAt` | string (date-time) | ✓ | The creation timestamp of the role. |
| `defaultRole` | boolean | ✓ | Whether the role is the group's default role. |
| `isManagementRole` | boolean | ✓ | Whether the role is a management role. |


#### `GroupAuditLogDataGroupRoleUpdate` { #schema-groupauditlogdatagrouproleupdate }

Carries only the fields the update changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `isAddedOnJoin` | [`GroupAuditLogBooleanChange`](g-i.md#schema-groupauditlogbooleanchange) |  |  |
| `isSelfAssignable` | [`GroupAuditLogBooleanChange`](g-i.md#schema-groupauditlogbooleanchange) |  |  |
| `name` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `order` | [`GroupAuditLogIntegerChange`](g-i.md#schema-groupauditlogintegerchange) |  |  |
| `permissions` | [`GroupAuditLogStringListChange`](g-i.md#schema-groupauditlogstringlistchange) |  |  |
| `requiresTwoFactor` | [`GroupAuditLogBooleanChange`](g-i.md#schema-groupauditlogbooleanchange) |  |  |


#### `GroupAuditLogDataGroupUpdate` { #schema-groupauditlogdatagroupupdate }

Carries only the fields the update changed.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `allowGroupJoinPrompt` | [`GroupAuditLogBooleanChange`](g-i.md#schema-groupauditlogbooleanchange) |  |  |
| `bannerId` | [`GroupAuditLogFileIDChange`](g-i.md#schema-groupauditlogfileidchange) |  |  |
| `description` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `iconId` | [`GroupAuditLogFileIDChange`](g-i.md#schema-groupauditlogfileidchange) |  |  |
| `joinState` | [`GroupAuditLogJoinStateChange`](g-i.md#schema-groupauditlogjoinstatechange) |  |  |
| `languages` | [`GroupAuditLogStringListChange`](g-i.md#schema-groupauditlogstringlistchange) |  |  |
| `links` | [`GroupAuditLogStringListChange`](g-i.md#schema-groupauditlogstringlistchange) |  |  |
| `name` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `nameplateAnchor` | [`GroupAuditLogNameplateAnchorChange`](g-i.md#schema-groupauditlognameplateanchorchange) |  |  |
| `nameplateId` | [`GroupAuditLogNullableFileIDChange`](g-i.md#schema-groupauditlognullablefileidchange) |  |  |
| `nameplateVersion` | [`GroupAuditLogNullableIntegerChange`](g-i.md#schema-groupauditlognullableintegerchange) |  |  |
| `rules` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `shortCode` | [`GroupAuditLogStringChange`](g-i.md#schema-groupauditlogstringchange) |  |  |
| `tags` | [`GroupAuditLogStringListChange`](g-i.md#schema-groupauditlogstringlistchange) |  |  |


#### `GroupAuditLogDataUnknown` { #schema-groupauditlogdataunknown }

Type: `object`


#### `GroupAuditLogFileIDChange` { #schema-groupauditlogfileidchange }

A File ID field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `old` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |


#### `GroupAuditLogGroupAnnouncement` { #schema-groupauditloggroupannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupAnnouncement`](g-i.md#schema-groupauditlogdatagroupannouncement) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |


#### `GroupAuditLogGroupCalendarEventCreate` { #schema-groupauditloggroupcalendareventcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupCalendarEventCreate`](g-i.md#schema-groupauditlogdatagroupcalendareventcreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`CalendarID`](a-c.md#schema-calendarid) | ✓ |  |


#### `GroupAuditLogGroupCalendarEventDelete` { #schema-groupauditloggroupcalendareventdelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupCalendarEventDelete`](g-i.md#schema-groupauditlogdatagroupcalendareventdelete) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`CalendarID`](a-c.md#schema-calendarid) | ✓ |  |


#### `GroupAuditLogGroupCreate` { #schema-groupauditloggroupcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupCreate`](g-i.md#schema-groupauditlogdatagroupcreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |


#### `GroupAuditLogGroupGalleryCreate` { #schema-groupauditloggroupgallerycreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupGalleryCreate`](g-i.md#schema-groupauditlogdatagroupgallerycreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) | ✓ |  |


#### `GroupAuditLogGroupGalleryDelete` { #schema-groupauditloggroupgallerydelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupGalleryDelete`](g-i.md#schema-groupauditlogdatagroupgallerydelete) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) | ✓ |  |


#### `GroupAuditLogGroupGalleryUpdate` { #schema-groupauditloggroupgalleryupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupGalleryUpdate`](g-i.md#schema-groupauditlogdatagroupgalleryupdate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) | ✓ |  |


#### `GroupAuditLogGroupInstanceAnnouncement` { #schema-groupauditloggroupinstanceannouncement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupInstanceAnnouncement`](g-i.md#schema-groupauditlogdatagroupinstanceannouncement) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |


#### `GroupAuditLogGroupInstanceClose` { #schema-groupauditloggroupinstanceclose }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupInstanceClose`](g-i.md#schema-groupauditlogdatagroupinstanceclose) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |


#### `GroupAuditLogGroupInstanceCreate` { #schema-groupauditloggroupinstancecreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupInstanceCreate`](g-i.md#schema-groupauditlogdatagroupinstancecreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |


#### `GroupAuditLogGroupInstanceKick` { #schema-groupauditloggroupinstancekick }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupInstanceModeration`](g-i.md#schema-groupauditlogdatagroupinstancemoderation) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupInstanceWarn` { #schema-groupauditloggroupinstancewarn }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupInstanceModeration`](g-i.md#schema-groupauditlogdatagroupinstancemoderation) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupInviteCancel` { #schema-groupauditloggroupinvitecancel }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupInviteCreate` { #schema-groupauditloggroupinvitecreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberJoin` { #schema-groupauditloggroupmemberjoin }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberLeave` { #schema-groupauditloggroupmemberleave }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberRemove` { #schema-groupauditloggroupmemberremove }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberRoleAssign` { #schema-groupauditloggroupmemberroleassign }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupMemberRole`](g-i.md#schema-groupauditlogdatagroupmemberrole) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberRoleUnassign` { #schema-groupauditloggroupmemberroleunassign }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupMemberRole`](g-i.md#schema-groupauditlogdatagroupmemberrole) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupMemberUserUpdate` { #schema-groupauditloggroupmemberuserupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupMemberUserUpdate`](g-i.md#schema-groupauditlogdatagroupmemberuserupdate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupPostCreate` { #schema-groupauditloggrouppostcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupPostCreate`](g-i.md#schema-groupauditlogdatagrouppostcreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |


#### `GroupAuditLogGroupPostDelete` { #schema-groupauditloggrouppostdelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupPostDelete`](g-i.md#schema-groupauditlogdatagrouppostdelete) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |


#### `GroupAuditLogGroupPostUpdate` { #schema-groupauditloggrouppostupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupPostUpdate`](g-i.md#schema-groupauditlogdatagrouppostupdate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`NotificationID`](m-o.md#schema-notificationid) | ✓ |  |


#### `GroupAuditLogGroupRequestBlock` { #schema-groupauditloggrouprequestblock }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupRequestCreate` { #schema-groupauditloggrouprequestcreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupRequestReject` { #schema-groupauditloggrouprequestreject }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupRequestWithdraw` { #schema-groupauditloggrouprequestwithdraw }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupRoleCreate` { #schema-groupauditloggrouprolecreate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupRoleCreate`](g-i.md#schema-groupauditlogdatagrouprolecreate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupRoleID`](g-i.md#schema-grouproleid) | ✓ |  |


#### `GroupAuditLogGroupRoleDelete` { #schema-groupauditloggrouproledelete }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupRoleDelete`](g-i.md#schema-groupauditlogdatagrouproledelete) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupRoleID`](g-i.md#schema-grouproleid) | ✓ |  |


#### `GroupAuditLogGroupRoleUpdate` { #schema-groupauditloggrouproleupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupRoleUpdate`](g-i.md#schema-groupauditlogdatagrouproleupdate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupRoleID`](g-i.md#schema-grouproleid) | ✓ |  |


#### `GroupAuditLogGroupUpdate` { #schema-groupauditloggroupupdate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataGroupUpdate`](g-i.md#schema-groupauditlogdatagroupupdate) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |


#### `GroupAuditLogGroupUserBan` { #schema-groupauditloggroupuserban }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogGroupUserUnban` { #schema-groupauditloggroupuserunban }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataEmpty`](g-i.md#schema-groupauditlogdataempty) | ✓ |  |
| `eventType` | string | ✓ |  |
| `targetId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `GroupAuditLogID` { #schema-groupauditlogid }

Type: `string`


#### `GroupAuditLogIntegerChange` { #schema-groupauditlogintegerchange }

An integer field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | integer | ✓ |  |
| `old` | integer | ✓ |  |


#### `GroupAuditLogJoinStateChange` { #schema-groupauditlogjoinstatechange }

A join state field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) | ✓ |  |
| `old` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) | ✓ |  |


#### `GroupAuditLogNameplateAnchorChange` { #schema-groupauditlognameplateanchorchange }

A nameplate anchor before and after an update, `null` where the group had no nameplate image.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) \| null | ✓ |  |
| `old` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) \| null | ✓ |  |


#### `GroupAuditLogNullableFileIDChange` { #schema-groupauditlognullablefileidchange }

A File ID field's value before and after an update, `null` where the field was unset.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `old` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |


#### `GroupAuditLogNullableIntegerChange` { #schema-groupauditlognullableintegerchange }

An integer field's value before and after an update, `null` where the field was unset.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | integer | ✓ |  |
| `old` | integer | ✓ |  |


#### `GroupAuditLogStringChange` { #schema-groupauditlogstringchange }

A text field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | string | ✓ |  |
| `old` | string | ✓ |  |


#### `GroupAuditLogStringListChange` { #schema-groupauditlogstringlistchange }

A list field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | string[] | ✓ |  |
| `old` | string[] | ✓ |  |


#### `GroupAuditLogType` { #schema-groupauditlogtype }

The type of event that occurred. This is a string that is prefixed with the type of object that the event occurred on. For example, a group role update event would be prefixed with `group.role`.

Type: `string`


#### `GroupAuditLogUnknown` { #schema-groupauditlogunknown }

An event whose `eventType` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `actorDisplayName` | string | ✓ | The display name of the user who performed the action. |
| `actorId` | [`UserID`](s-u.md#schema-userid) | ✓ | The ID of the user who performed the action. |
| `created_at` | string (date-time) | ✓ | When the action was performed. |
| `description` | string | ✓ | A human-readable description of the event. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ | The ID of the group the entry belongs to. |
| `id` | [`GroupAuditLogID`](g-i.md#schema-groupauditlogid) | ✓ | The unique ID of this audit log entry. |
| `data` | [`GroupAuditLogDataUnknown`](g-i.md#schema-groupauditlogdataunknown) | ✓ |  |
| `eventType` | string | ✓ | The type of event that occurred. |
| `targetId` | string | ✓ |  |


#### `GroupAuditLogUserIdChange` { #schema-groupauditloguseridchange }

A user ID field's value before and after an update.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `new` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |
| `old` | [`UserID`](s-u.md#schema-userid) \| null | ✓ |  |


#### `GroupDiscriminator` { #schema-groupdiscriminator }

Type: `string`


#### `GroupGallery` { #schema-groupgallery }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | string (date-time) |  |  |
| `description` | string |  | Description of the gallery. |
| `id` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) |  |  |
| `membersOnly` | boolean |  | Whether the gallery is members only. — default `False` |
| `name` | string |  | Name of the gallery. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `updatedAt` | string (date-time) |  |  |


#### `GroupGalleryFileOrder` { #schema-groupgalleryfileorder }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | [`FileID`](d-f.md#schema-fileid)[] | ✓ |  |


#### `GroupGalleryFileOrderRequest` { #schema-groupgalleryfileorderrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `galleryId` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) | ✓ |  |
| `ids` | [`FileID`](d-f.md#schema-fileid)[] | ✓ |  |


#### `GroupGalleryID` { #schema-groupgalleryid }

Type: `string`


#### `GroupGalleryImage` { #schema-groupgalleryimage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `approved` | boolean |  | default `False` |
| `approvedAt` | string (date-time) |  |  |
| `approvedByUserId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `createdAt` | string (date-time) |  |  |
| `fileId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `galleryId` | [`GroupGalleryID`](g-i.md#schema-groupgalleryid) |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `id` | [`GroupGalleryImageID`](g-i.md#schema-groupgalleryimageid) |  |  |
| `imageUrl` | string (uri) |  |  |
| `submittedByUserId` | [`UserID`](s-u.md#schema-userid) |  |  |


#### `GroupGalleryImageID` { #schema-groupgalleryimageid }

Type: `string`


#### `GroupGalleryImageList` { #schema-groupgalleryimagelist }

A page of a group gallery's images.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `results` | [`GroupGalleryImage`](g-i.md#schema-groupgalleryimage)[] | ✓ |  |
| `totalCount` | integer | ✓ |  |


#### `GroupID` { #schema-groupid }

Type: `string`


#### `GroupInstance` { #schema-groupinstance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `memberCount` | integer | ✓ |  |
| `world` | [`World`](v-z.md#schema-world) | ✓ |  |


#### `GroupJoinRequestAction` { #schema-groupjoinrequestaction }

Enum: `accept`, `reject`


#### `GroupJoinState` { #schema-groupjoinstate }

Enum: `closed`, `invite`, `open`, `request`


#### `GroupMember` { #schema-groupmember }

May be null when attempting to retrieve group membership for a user who is not part of the group

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedByDisplayName` | string |  | Only missing when explicitly fetching own user. |
| `acceptedById` | string |  | Only missing when explicitly fetching own user. |
| `bannedAt` | string (date-time) |  | Only missing when explicitly fetching own user. |
| `createdAt` | string (date-time) |  | Only missing when explicitly fetching own user. |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) | ✓ |  |
| `hasJoinedFromPurchase` | boolean |  | Missing when explicitly fetching own user, or when group isn't linked to a purchase. |
| `id` | [`GroupMemberID`](g-i.md#schema-groupmemberid) | ✓ |  |
| `isRepresenting` | boolean | ✓ | Whether the user is representing the group. This makes the group show up above the name tag in-game. — default `False` |
| `isSubscribedToAnnouncements` | boolean |  | default `False` |
| `isSubscribedToEventAnnouncements` | boolean |  | Only missing when explicitly fetching own user. |
| `joinedAt` | string (date-time) |  |  |
| `lastPostReadAt` | string (date-time) |  |  |
| `mRoleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ |  |
| `managerNotes` | string |  | Only missing when explicitly fetching own user. |
| `membershipStatus` | [`GroupMemberStatus`](g-i.md#schema-groupmemberstatus) |  |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] | ✓ |  |
| `user` | [`GroupMemberLimitedUser`](g-i.md#schema-groupmemberlimiteduser) \| null |  |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `visibility` | string |  |  |


#### `GroupMemberID` { #schema-groupmemberid }

Type: `string`


#### `GroupMemberLimitedUser` { #schema-groupmemberlimiteduser }

Only visible via the /groups/:groupId/members endpoint, **not** when fetching a specific user.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `displayName` | string |  |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) |  |  |
| `nameplateEffect` | string |  |  |
| `profileEffect` | string |  |  |


#### `GroupMemberStatus` { #schema-groupmemberstatus }

Enum: `banned`, `inactive`, `invited`, `member`, `requested`, `userblocked`


#### `GroupMyMember` { #schema-groupmymember }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedByDisplayName` | string |  |  |
| `acceptedById` | string |  |  |
| `bannedAt` | string |  |  |
| `createdAt` | string (date-time) |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `has2FA` | boolean |  | default `False` |
| `hasJoinedFromPurchase` | boolean |  | default `False` |
| `id` | [`GroupMemberID`](g-i.md#schema-groupmemberid) |  |  |
| `isRepresenting` | boolean |  | default `False` |
| `isSubscribedToAnnouncements` | boolean |  | default `True` |
| `isSubscribedToEventAnnouncements` | boolean |  |  |
| `joinedAt` | string (date-time) |  |  |
| `lastPostReadAt` | string (date-time) |  |  |
| `mRoleIds` | string[] |  |  |
| `managerNotes` | string |  |  |
| `membershipStatus` | [`GroupMemberStatus`](g-i.md#schema-groupmemberstatus) |  |  |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] |  |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `userId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `visibility` | string |  |  |


#### `GroupNameplate` { #schema-groupnameplate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `nameplateAnchor` | [`GroupNameplateAnchor`](g-i.md#schema-groupnameplateanchor) | ✓ |  |
| `nameplateId` | [`FileID`](d-f.md#schema-fileid) \| null | ✓ |  |
| `nameplateUrl` | string | ✓ |  |


#### `GroupNameplateAnchor` { #schema-groupnameplateanchor }

Enum: `anchored`, `centered`


#### `GroupPermission` { #schema-grouppermission }

A permission that can be granted to a role in a group.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `allowedToAdd` | boolean |  | Whether the user is allowed to add this permission to a role. — default `False` |
| `dependsOn` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] |  | Other permission names this one is listed against. |
| `displayName` | string |  | The display name of the permission. |
| `help` | string |  | Human-readable description of the permission. |
| `isManagementPermission` | boolean |  | Whether this permission is a "management" permission. — default `False` |
| `name` | string |  | The name of the permission. |


#### `GroupPermissions` { #schema-grouppermissions }

Enum: `*`, `group-announcement-manage`, `group-audit-view`, `group-bans-manage`, `group-calendar-manage`, `group-data-manage`, `group-default-role-manage`, `group-galleries-manage`, `group-instance-age-gated-create`, `group-instance-announcement-create`, `group-instance-bypass-avatar-performance`, `group-instance-calendar-link`, `group-instance-join`, `group-instance-manage`, `group-instance-moderate`, `group-instance-open-create`, `group-instance-plus-create`, `group-instance-plus-portal`, `group-instance-plus-portal-unlocked`, `group-instance-public-create`, `group-instance-queue-priority`, `group-instance-restricted-create`, `group-invites-manage`, `group-members-manage`, `group-members-remove`, `group-members-viewall`, `group-roles-assign`, `group-roles-manage`


#### `GroupPost` { #schema-grouppost }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `createdAt` | string (date-time) |  |  |
| `editorId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `id` | [`NotificationID`](m-o.md#schema-notificationid) |  |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `imageUrl` | string |  |  |
| `roleIds` | [`GroupRoleIDList`](g-i.md#schema-grouproleidlist) |  |  |
| `text` | string |  |  |
| `title` | string |  |  |
| `updatedAt` | string (date-time) |  |  |
| `visibility` | [`GroupPostVisibility`](g-i.md#schema-grouppostvisibility) |  |  |


#### `GroupPostVisibility` { #schema-grouppostvisibility }

Enum: `group`, `public`


#### `GroupPrivacy` { #schema-groupprivacy }

Enum: `default`, `private`


#### `GroupRole` { #schema-grouprole }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | string (date-time) |  |  |
| `defaultRole` | boolean |  | default `False` |
| `description` | string |  |  |
| `groupId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `id` | [`GroupRoleID`](g-i.md#schema-grouproleid) |  |  |
| `isAddedOnJoin` | boolean |  | default `False` |
| `isManagementRole` | boolean |  | default `False` |
| `isSelfAssignable` | boolean |  | default `False` |
| `name` | string |  |  |
| `order` | integer |  |  |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] |  |  |
| `productId` | [`ProductID`](p-r.md#schema-productid) |  |  |
| `requiresPurchase` | boolean |  | default `False` |
| `requiresTwoFactor` | boolean |  | default `False` |
| `updatedAt` | string (date-time) |  |  |


#### `GroupRoleID` { #schema-grouproleid }

Type: `string`


#### `GroupRoleIDList` { #schema-grouproleidlist }

Type: `[`GroupRoleID`](g-i.md#schema-grouproleid)[]`


#### `GroupRoleTemplate` { #schema-grouproletemplate }

Enum: `default`, `managedFree`, `managedInvite`, `managedRequest`


#### `GroupRoleTemplateRole` { #schema-grouproletemplaterole }

A role a group role template creates alongside the everyone role.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ |  |
| `isAddedOnJoin` | boolean |  | default `False` |
| `name` | string | ✓ |  |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] | ✓ |  |


#### `GroupRoleTemplateValues` { #schema-grouproletemplatevalues }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `basePermissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] | ✓ |  |
| `description` | string | ✓ |  |
| `name` | string | ✓ |  |
| `roles` | [`GroupRoleTemplateRole`](g-i.md#schema-grouproletemplaterole)[] | ✓ |  |


#### `GroupRoleTemplatesResponse` { #schema-grouproletemplatesresponse }

Type: `object`


#### `GroupSearchSort` { #schema-groupsearchsort }

Enum: `joinedAt:asc`, `joinedAt:desc`


#### `GroupShortCode` { #schema-groupshortcode }

Type: `string`


#### `GroupTransferable` { #schema-grouptransferable }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `requirements` | [`GroupTransferableRequirements`](g-i.md#schema-grouptransferablerequirements) | ✓ |  |


#### `GroupTransferableRequirements` { #schema-grouptransferablerequirements }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `groupNotMonetized` | boolean | ✓ | default `False` |
| `hasVRCPlus` | boolean | ✓ | default `False` |
| `hasVerifiedEmail` | boolean | ✓ | default `False` |
| `targetCanOwnMoreGroups` | boolean | ✓ | default `False` |
| `targetIsGroupMember` | boolean | ✓ | default `False` |


#### `GroupUserVisibility` { #schema-groupuservisibility }

Enum: `friends`, `hidden`, `visible`


#### `HypeTrain` { #schema-hypetrain }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `campaignId` | string | ✓ |  |
| `cooldownSeconds` | integer | ✓ |  |
| `currentGiftCount` | integer | ✓ |  |
| `currentLevel` | integer | ✓ |  |
| `endDate` | string (date-time) | ✓ |  |
| `hypeTrainId` | [`HypeTrainID`](g-i.md#schema-hypetrainid) | ✓ |  |
| `levels` | [`HypeTrainLevel`](g-i.md#schema-hypetrainlevel)[] | ✓ |  |
| `startDate` | string (date-time) | ✓ |  |
| `totalGiftContributors` | integer | ✓ |  |
| `totalGiftGoal` | integer | ✓ |  |
| `totalGiftsFromYouCount` | integer | ✓ |  |


#### `HypeTrainID` { #schema-hypetrainid }

Type: `string`


#### `HypeTrainLevel` { #schema-hypetrainlevel }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `giftsNeededToUnlock` | integer | ✓ |  |
| `level` | integer | ✓ |  |
| `reached` | boolean | ✓ |  |


#### `ImageAnimationStyle` { #schema-imageanimationstyle }

Animation style for images.

Enum: `aura`, `bats`, `bees`, `bounce`, `cloud`, `confetti`, `crying`, `dislike`, `fire`, `idea`, `lasers`, `like`, `magnet`, `mistletoe`, `money`, `noise`, `orbit`, `pizza`, `rain`, `rotate`, `shake`, `snow`, `snowball`, `spin`, `splash`, `stop`, `zzz`


#### `ImageLoopStyle` { #schema-imageloopstyle }

Animation looping style for images.

Enum: `linear`, `pingpong`


#### `ImageMask` { #schema-imagemask }

Mask shape for images.

Enum: `circle`, `flower`, `heart`, `pow`, `square`, `star`


#### `ImagePurpose` { #schema-imagepurpose }

Indication of the purpose for uploading images.

Enum: `admin`, `avatargallery`, `avatarimage`, `bundle`, `emoji`, `emojianimated`, `gallery`, `icon`, `listinggallery`, `product`, `sticker`


#### `InfoPush` { #schema-infopush }

An item VRChat pushes to the client. The shape of `data` depends on `type`.


#### `InfoPushAccessoriesCategoryData` { #schema-infopushaccessoriescategorydata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `listingIds` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |


#### `InfoPushAvatarCategoryData` { #schema-infopushavatarcategorydata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentList` | [`DynamicContentRow`](d-f.md#schema-dynamiccontentrow) | ✓ |  |
| `imageUrl` | string | ✓ |  |


#### `InfoPushBannerData` { #schema-infopushbannerdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) |  |  |
| `onPressed` | [`InfoPushDataClickable`](g-i.md#schema-infopushdataclickable) \| null |  |  |


#### `InfoPushBase` { #schema-infopushbase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `clientMinVersion` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `createdAt` | string (date-time) | ✓ |  |
| `endDate` | string (date-time) |  |  |
| `experiment` | [`InfoPushExperiment`](g-i.md#schema-infopushexperiment) |  |  |
| `hash` | string | ✓ | Unknown usage, MD5 |
| `id` | string | ✓ |  |
| `isEnabled` | boolean | ✓ | default `True` |
| `priority` | integer | ✓ |  |
| `regions` | string[] |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `requireClientTags` | string[] |  |  |
| `startDate` | string (date-time) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |


#### `InfoPushCommand` { #schema-infopushcommand }

Enum: `CannedWorldSearch`, `OpenAccountUpgrade`, `OpenAvatarsMenu`, `OpenHelpArticle`, `OpenListingDetails`, `OpenSafetyMenu`, `OpenURL`, `OpenVRCPlusMenu`, `OpenVRChatStore`, `OpenWorldDetails`, `OpenWorldsMenu`, `event`, `scrollToShelf`


#### `InfoPushContent` { #schema-infopushcontent }

The results of a content shelf's `contentSource`, as its `responseType` names them.


#### `InfoPushContentCalendarEntries` { #schema-infopushcontentcalendarentries }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `nextCursor` | string | ✓ | Pass back as the `nextCursor` query parameter to read the page after this one. |
| `responseType` | string | ✓ |  |
| `results` | [`CalendarEvent`](a-c.md#schema-calendarevent)[] | ✓ |  |


#### `InfoPushContentInstances` { #schema-infopushcontentinstances }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `attributionId` | [`AttributionID`](a-c.md#schema-attributionid) | ✓ |  |
| `nextCursor` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `responseType` | string | ✓ |  |
| `results` | [`LimitedInstance`](j-l.md#schema-limitedinstance)[] | ✓ |  |


#### `InfoPushContentShelf` { #schema-infopushcontentshelf }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `clientMinVersion` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `createdAt` | string (date-time) | ✓ |  |
| `endDate` | string (date-time) |  |  |
| `experiment` | [`InfoPushExperiment`](g-i.md#schema-infopushexperiment) |  |  |
| `hash` | string | ✓ | Unknown usage, MD5 |
| `id` | string | ✓ |  |
| `isEnabled` | boolean | ✓ | default `True` |
| `priority` | integer | ✓ |  |
| `regions` | string[] |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `requireClientTags` | string[] |  |  |
| `startDate` | string (date-time) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `data` | [`InfoPushContentShelfData`](g-i.md#schema-infopushcontentshelfdata) | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushContentShelfData` { #schema-infopushcontentshelfdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentSource` | [`InfoPushDataContentSource`](g-i.md#schema-infopushdatacontentsource) | ✓ |  |
| `controls` | [`InfoPushDataControl`](g-i.md#schema-infopushdatacontrol)[] | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `onPressed` | [`InfoPushDataClickable`](g-i.md#schema-infopushdataclickable) \| null | ✓ |  |
| `presentation` | [`InfoPushDataPresentation`](g-i.md#schema-infopushdatapresentation) | ✓ |  |
| `schemaVersion` | integer | ✓ |  |
| `subtitle` | string | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `title` | string | ✓ |  |


#### `InfoPushContentUnknown` { #schema-infopushcontentunknown }

Content whose `responseType` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `nextCursor` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `responseType` | string | ✓ |  |
| `results` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |


#### `InfoPushData` { #schema-infopushdata }

The data of an item without `type`. Its fields depend on the item's tags.


#### `InfoPushDataArticle` { #schema-infopushdataarticle }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `content` | [`InfoPushDataArticleContent`](g-i.md#schema-infopushdataarticlecontent)[] |  |  |
| `embeddedLinkData` | [`InfoPushEmbeddedLink`](g-i.md#schema-infopushembeddedlink)[] |  |  |
| `jumpLinks` | string[] |  |  |
| `moreInfoLinks` | [`InfoPushEmbeddedLink`](g-i.md#schema-infopushembeddedlink)[] |  |  |
| `sectionLinks` | string[] |  |  |


#### `InfoPushDataArticleContent` { #schema-infopushdataarticlecontent }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | string |  |  |
| `imageUrl` | string |  |  |
| `onPressed` | [`InfoPushDataClickable`](g-i.md#schema-infopushdataclickable) |  |  |
| `text` | string |  |  |
| `title` | string |  |  |
| `videoUrl` | string |  |  |


#### `InfoPushDataCallToAction` { #schema-infopushdatacalltoaction }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `text` | string |  |  |


#### `InfoPushDataCategory` { #schema-infopushdatacategory }

A category of content. The fields depend on `type`.


#### `InfoPushDataCategoryArticles` { #schema-infopushdatacategoryarticles }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `ipsQuery` | [`InfoPushIpsQuery`](g-i.md#schema-infopushipsquery) | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushDataCategoryBase` { #schema-infopushdatacategorybase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |


#### `InfoPushDataCategoryGroups` { #schema-infopushdatacategorygroups }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `maxCells` | integer | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushDataCategoryUnknown` { #schema-infopushdatacategoryunknown }

A category whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushDataCategoryWorlds` { #schema-infopushdatacategoryworlds }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ids` | string[] | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `maxCells` | integer | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushDataClickable` { #schema-infopushdataclickable }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `parameters` | string[] |  | In case of OpenURL, this would contain the link. |
| `command` | [`InfoPushCommand`](g-i.md#schema-infopushcommand) | ✓ |  |


#### `InfoPushDataContentSource` { #schema-infopushdatacontentsource }

A ready-made request to an API route whose results the client shows. The fields depend on `kind`.


#### `InfoPushDataContentSourceBase` { #schema-infopushdatacontentsourcebase }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `computedParams` | [`InfoPushDataContentSourceComputedParams`](g-i.md#schema-infopushdatacontentsourcecomputedparams) | ✓ |  |
| `method` | string | ✓ |  |
| `pagination` | [`InfoPushDataContentSourcePagination`](g-i.md#schema-infopushdatacontentsourcepagination) \| null | ✓ |  |
| `paramModifiability` | [`InfoPushDataContentSourceParamModifiability`](g-i.md#schema-infopushdatacontentsourceparammodifiability) | ✓ |  |
| `schemaVersion` | integer | ✓ |  |


#### `InfoPushDataContentSourceCalendarDiscover` { #schema-infopushdatacontentsourcecalendardiscover }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `computedParams` | [`InfoPushDataContentSourceComputedParams`](g-i.md#schema-infopushdatacontentsourcecomputedparams) | ✓ |  |
| `method` | string | ✓ |  |
| `pagination` | [`InfoPushDataContentSourcePagination`](g-i.md#schema-infopushdatacontentsourcepagination) \| null | ✓ |  |
| `paramModifiability` | [`InfoPushDataContentSourceParamModifiability`](g-i.md#schema-infopushdatacontentsourceparammodifiability) | ✓ |  |
| `schemaVersion` | integer | ✓ |  |
| `endpoint` | string | ✓ |  |
| `kind` | string | ✓ |  |
| `params` | [`InfoPushDataContentSourceCalendarDiscoverParams`](g-i.md#schema-infopushdatacontentsourcecalendardiscoverparams) | ✓ |  |
| `responseType` | string | ✓ |  |
| `resultsField` | string | ✓ |  |


#### `InfoPushDataContentSourceCalendarDiscoverParams` { #schema-infopushdatacontentsourcecalendardiscoverparams }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `featuredResults` | [`CalendarEventDiscoveryInclusion`](a-c.md#schema-calendareventdiscoveryinclusion) | ✓ |  |
| `minimumInterestCount` | integer | ✓ |  |
| `requireLinkedInstance` | boolean | ✓ |  |
| `scope` | [`CalendarEventDiscoveryScope`](a-c.md#schema-calendareventdiscoveryscope) | ✓ |  |
| `upcomingOffsetMinutes` | integer | ✓ |  |
| `upcomingSort` | [`CalendarEventDiscoverySort`](a-c.md#schema-calendareventdiscoverysort) | ✓ |  |


#### `InfoPushDataContentSourceComputedParams` { #schema-infopushdatacontentsourcecomputedparams }

Type: `object`


#### `InfoPushDataContentSourceInstanceDiscover` { #schema-infopushdatacontentsourceinstancediscover }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `computedParams` | [`InfoPushDataContentSourceComputedParams`](g-i.md#schema-infopushdatacontentsourcecomputedparams) | ✓ |  |
| `method` | string | ✓ |  |
| `pagination` | [`InfoPushDataContentSourcePagination`](g-i.md#schema-infopushdatacontentsourcepagination) \| null | ✓ |  |
| `paramModifiability` | [`InfoPushDataContentSourceParamModifiability`](g-i.md#schema-infopushdatacontentsourceparammodifiability) | ✓ |  |
| `schemaVersion` | integer | ✓ |  |
| `attributionResponseField` | string | ✓ |  |
| `endpoint` | string | ✓ |  |
| `kind` | string | ✓ |  |
| `params` | [`InfoPushDataContentSourceInstanceDiscoverParams`](g-i.md#schema-infopushdatacontentsourceinstancediscoverparams) | ✓ |  |
| `responseType` | string | ✓ |  |
| `resultsField` | string | ✓ |  |


#### `InfoPushDataContentSourceInstanceDiscoverParams` { #schema-infopushdatacontentsourceinstancediscoverparams }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `anyWorldTag` | string[] |  |  |
| `boost` | [`InstanceDiscoveryBoost`](g-i.md#schema-instancediscoveryboost)[] |  |  |
| `capacityLimit` | [`InstanceDiscoveryCapacityLimit`](g-i.md#schema-instancediscoverycapacitylimit) |  |  |
| `groupHosted` | boolean |  |  |
| `maxOccupants` | integer |  |  |
| `minOccupants` | integer |  |  |
| `minSpotsLeft` | integer |  |  |
| `minSpread` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `mode` | [`InstanceDiscoveryMode`](g-i.md#schema-instancediscoverymode) |  |  |
| `n` | integer |  |  |
| `notWorldTag` | string[] |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid)[] |  |  |
| `worldPool` | [`InstanceDiscoveryWorldPool`](g-i.md#schema-instancediscoveryworldpool) |  |  |


#### `InfoPushDataContentSourcePagination` { #schema-infopushdatacontentsourcepagination }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `cursorParam` | string | ✓ |  |
| `cursorResponseField` | string | ✓ |  |
| `pageSize` | integer | ✓ |  |
| `pageSizeParam` | string | ✓ |  |
| `style` | string | ✓ |  |


#### `InfoPushDataContentSourceParamModifiability` { #schema-infopushdatacontentsourceparammodifiability }

Type: `object`


#### `InfoPushDataContentSourceParams` { #schema-infopushdatacontentsourceparams }

Type: `object`


#### `InfoPushDataContentSourceUnknown` { #schema-infopushdatacontentsourceunknown }

A content source whose `kind` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `computedParams` | [`InfoPushDataContentSourceComputedParams`](g-i.md#schema-infopushdatacontentsourcecomputedparams) | ✓ |  |
| `method` | string | ✓ |  |
| `pagination` | [`InfoPushDataContentSourcePagination`](g-i.md#schema-infopushdatacontentsourcepagination) \| null | ✓ |  |
| `paramModifiability` | [`InfoPushDataContentSourceParamModifiability`](g-i.md#schema-infopushdatacontentsourceparammodifiability) | ✓ |  |
| `schemaVersion` | integer | ✓ |  |
| `attributionResponseField` | string |  |  |
| `endpoint` | string | ✓ |  |
| `kind` | string | ✓ |  |
| `params` | [`InfoPushDataContentSourceParams`](g-i.md#schema-infopushdatacontentsourceparams) | ✓ |  |
| `responseType` | string | ✓ |  |
| `resultsField` | string | ✓ |  |


#### `InfoPushDataControl` { #schema-infopushdatacontrol }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `control` | string | ✓ |  |
| `display` | string | ✓ |  |
| `id` | string | ✓ |  |
| `kind` | [`InfoPushDataControlKind`](g-i.md#schema-infopushdatacontrolkind) | ✓ |  |
| `label` | [`LocalizedString`](j-l.md#schema-localizedstring) | ✓ |  |
| `options` | [`InfoPushDataControlOption`](g-i.md#schema-infopushdatacontroloption)[] | ✓ |  |
| `selection` | string | ✓ |  |


#### `InfoPushDataControlKind` { #schema-infopushdatacontrolkind }

Type: `string`


#### `InfoPushDataControlOption` { #schema-infopushdatacontroloption }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | string | ✓ |  |
| `label` | [`LocalizedString`](j-l.md#schema-localizedstring) | ✓ |  |
| `params` | [`InfoPushDataControlOptionParams`](g-i.md#schema-infopushdatacontroloptionparams) | ✓ |  |


#### `InfoPushDataControlOptionParams` { #schema-infopushdatacontroloptionparams }

Type: `object`


#### `InfoPushDataDeliveryBehavior` { #schema-infopushdatadeliverybehavior }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bypass24HourWindow` | boolean |  |  |
| `maxRedeliveryAttempts` | integer |  |  |
| `redeliverIfNoEngagement` | boolean |  |  |


#### `InfoPushDataDomain` { #schema-infopushdatadomain }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `domain` | string |  |  |


#### `InfoPushDataPresentation` { #schema-infopushdatapresentation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `layout` | [`InfoPushDataPresentationLayout`](g-i.md#schema-infopushdatapresentationlayout) | ✓ |  |
| `pinnedDescription` | string |  |  |
| `socialDisplay` | string |  |  |


#### `InfoPushDataPresentationLayout` { #schema-infopushdatapresentationlayout }

Type: `string`


#### `InfoPushDataPromotion` { #schema-infopushdatapromotion }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | string | ✓ |  |
| `impressions` | integer | ✓ |  |
| `notification` | [`InfoPushDataPromotionNotification`](g-i.md#schema-infopushdatapromotionnotification) | ✓ |  |
| `type` | string | ✓ |  |


#### `InfoPushDataPromotionNotification` { #schema-infopushdatapromotionnotification }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `body` | string | ✓ |  |
| `command` | string | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `parameter` | string |  |  |
| `title` | string | ✓ |  |


#### `InfoPushDataSearch` { #schema-infopushdatasearch }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `searchContent` | [`InfoPushDataSearchContent`](g-i.md#schema-infopushdatasearchcontent) |  |  |
| `searchInFields` | string |  |  |
| `searchQuery` | string |  |  |
| `searchTags` | string |  |  |
| `sortBy` | [`InfoPushDataSearchSortBy`](g-i.md#schema-infopushdatasearchsortby) |  |  |


#### `InfoPushDataSearchContent` { #schema-infopushdatasearchcontent }

Type: `string`


#### `InfoPushDataSearchSortBy` { #schema-infopushdatasearchsortby }

Type: `string`


#### `InfoPushDiscoveryCategoryData` { #schema-infopushdiscoverycategorydata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentList` | [`DynamicContentRow`](d-f.md#schema-dynamiccontentrow) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) |  |  |
| `rows` | integer | ✓ | Number of rows to render. |
| `thumbnailImageUrl` | string | ✓ |  |


#### `InfoPushEmbeddedLink` { #schema-infopushembeddedlink }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `parameters` | string[] |  |  |
| `command` | [`InfoPushCommand`](g-i.md#schema-infopushcommand) |  |  |
| `id` | string |  |  |
| `name` | string |  |  |


#### `InfoPushExperiment` { #schema-infopushexperiment }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `key` | string |  |  |
| `variant` | string |  |  |


#### `InfoPushHelpArticleData` { #schema-infopushhelparticledata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `article` | [`InfoPushDataArticle`](g-i.md#schema-infopushdataarticle) | ✓ |  |
| `description` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |


#### `InfoPushHelpTopicData` { #schema-infopushhelptopicdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `iconImageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `tooltipDescription` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `description` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `imageUrl` | string |  |  |
| `ipsQuery` | [`InfoPushIpsQuery`](g-i.md#schema-infopushipsquery) | ✓ |  |
| `isNew` | boolean | ✓ |  |
| `thumbnailImageUrl` | string |  |  |


#### `InfoPushIncludeTag` { #schema-infopushincludetag }

A `Tag`, or an empty string, which filters nothing.

Type: `string`


#### `InfoPushIpsQuery` { #schema-infopushipsquery }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `include` | string |  |  |
| `require` | string |  |  |


#### `InfoPushLoadingScreenBannerData` { #schema-infopushloadingscreenbannerdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `weight` | integer | ✓ |  |


#### `InfoPushMarketplacePageData` { #schema-infopushmarketplacepagedata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `iconImageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `tooltipDescription` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `categories` | [`InfoPushDataCategory`](g-i.md#schema-infopushdatacategory)[] | ✓ |  |
| `featuredAvatarCategoryId` | string |  |  |


#### `InfoPushOnboardingAvatarData` { #schema-infopushonboardingavatardata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorName` | string | ✓ |  |
| `avatarId` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `bannerImageUrl` | string | ✓ |  |
| `finalName` | string | ✓ |  |
| `iconImageUrl` | string | ✓ |  |
| `overrideName` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |


#### `InfoPushOtherData` { #schema-infopushotherdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `body` | string |  |  |
| `category` | string |  |  |
| `cta` | [`InfoPushDataCallToAction`](g-i.md#schema-infopushdatacalltoaction) |  |  |
| `deliveryBehavior` | [`InfoPushDataDeliveryBehavior`](g-i.md#schema-infopushdatadeliverybehavior) |  |  |
| `imageFileId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `imageUrl` | string |  |  |
| `mediaType` | string |  |  |
| `name` | string |  |  |
| `onPressed` | [`InfoPushDataClickable`](g-i.md#schema-infopushdataclickable) |  |  |
| `promotion` | [`InfoPushDataPromotion`](g-i.md#schema-infopushdatapromotion) |  |  |
| `showInWorldIds` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `template` | string |  |  |
| `title` | string |  |  |
| `videoFileId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `videoUrl` | string |  |  |


#### `InfoPushSearchData` { #schema-infopushsearchdata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `search` | [`InfoPushDataSearch`](g-i.md#schema-infopushdatasearch) | ✓ |  |


#### `InfoPushTileData` { #schema-infopushtiledata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `iconImageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `tooltipDescription` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |


#### `InfoPushUntyped` { #schema-infopushuntyped }

An item without `type`, or one whose `type` has no schema of its own.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `clientMinVersion` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `createdAt` | string (date-time) | ✓ |  |
| `endDate` | string (date-time) |  |  |
| `experiment` | [`InfoPushExperiment`](g-i.md#schema-infopushexperiment) |  |  |
| `hash` | string | ✓ | Unknown usage, MD5 |
| `id` | string | ✓ |  |
| `isEnabled` | boolean | ✓ | default `True` |
| `priority` | integer | ✓ |  |
| `regions` | string[] |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `requireClientTags` | string[] |  |  |
| `startDate` | string (date-time) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updatedAt` | string (date-time) | ✓ |  |
| `data` | [`InfoPushData`](g-i.md#schema-infopushdata) | ✓ |  |
| `type` | string |  |  |


#### `InfoPushUrlConsentScreenData` { #schema-infopushurlconsentscreendata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `disclaimerText` | string | ✓ |  |
| `domainList` | [`InfoPushDataDomain`](g-i.md#schema-infopushdatadomain)[] | ✓ |  |
| `worldTag` | string | ✓ |  |


#### `InfoPushVersionData` { #schema-infopushversiondata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `version` | string | ✓ |  |


#### `InfoPushWorldCategoryData` { #schema-infopushworldcategorydata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `iconImageUrl` | string | ✓ |  |
| `name` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `tooltipDescription` | [`LocalizableString`](j-l.md#schema-localizablestring) | ✓ |  |
| `contentList` | [`DynamicContentRow`](d-f.md#schema-dynamiccontentrow) | ✓ |  |
| `hoverToJoin` | boolean |  |  |
| `shortName` | [`LocalizableString`](j-l.md#schema-localizablestring) \| null |  |  |
| `thumbnailImageUrl` | string |  |  |


#### `Instance` { #schema-instance }

* `hidden` field is only present if InstanceType is `hidden` aka "Friends+", and is instance creator. * `friends` field is only present if InstanceType is `friends` aka "Friends", and is instance creator. * `private` field is only present if InstanceType is `private` aka "Invite" or "Invite+", and is instance creator.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`InstanceAccessType`](g-i.md#schema-instanceaccesstype) | ✓ |  |
| `active` | boolean |  | default `True` |
| `ageGate` | boolean |  |  |
| `calendarEntryId` | string |  |  |
| `canRequestInvite` | boolean |  | default `True` |
| `capacity` | integer |  |  |
| `categoryId` | [`InstanceCategoryID`](g-i.md#schema-instancecategoryid) \| null |  |  |
| `clientNumber` | string | ✓ | Always returns "unknown". — **deprecated** |
| `closedAt` | string (date-time) |  |  |
| `contentSettings` | [`InstanceContentSettings`](g-i.md#schema-instancecontentsettings) |  |  |
| `creationLanguages` | [`LanguageTag`](j-l.md#schema-languagetag)[] |  | The `languages` the instance was created with. |
| `creatorId` | [`UserID`](s-u.md#schema-userid) \| null |  |  |
| `description` | string |  |  |
| `disabledPropAbilities` | string[] |  |  |
| `displayName` | string |  |  |
| `displayVibeId` | [`InstanceVibeID`](g-i.md#schema-instancevibeid) \| null |  |  |
| `dominantLanguage` | [`LanguageTag`](j-l.md#schema-languagetag) \| null |  | Empty while the instance has no users. |
| `friends` | [`UserID`](s-u.md#schema-userid) |  |  |
| `full` | boolean | ✓ | default `False` |
| `gameServerVersion` | integer |  |  |
| `groupAccessType` | [`GroupAccessType`](g-i.md#schema-groupaccesstype) |  |  |
| `hardClose` | boolean |  |  |
| `hasCapacityForYou` | boolean |  |  |
| `hidden` | [`UserID`](s-u.md#schema-userid) |  |  |
| `hypeTrain` | [`InstanceHypeTrain`](g-i.md#schema-instancehypetrain) |  |  |
| `id` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `instancePersistenceEnabled` | boolean |  |  |
| `languageRatio` | [`InstanceLanguageRatio`](g-i.md#schema-instancelanguageratio) |  |  |
| `languages` | [`LanguageTag`](j-l.md#schema-languagetag)[] |  | The keys of languageRatio, ordered by their share of the instance. |
| `languagesIso639` | [`LanguageCode`](j-l.md#schema-languagecode)[] |  |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) | ✓ |  |
| `minimumAvatarPerformance` | string |  |  |
| `n_users` | integer | ✓ |  |
| `name` | string | ✓ |  |
| `nonce` | string |  |  |
| `ownerId` | [`InstanceOwnerId`](g-i.md#schema-instanceownerid) |  |  |
| `permanent` | boolean | ✓ | default `False` |
| `photonRegion` | [`Region`](p-r.md#schema-region) | ✓ |  |
| `platforms` | [`InstancePlatforms`](g-i.md#schema-instanceplatforms) | ✓ |  |
| `playerPersistenceEnabled` | boolean |  |  |
| `private` | [`UserID`](s-u.md#schema-userid) |  |  |
| `queueEnabled` | boolean | ✓ |  |
| `queueSize` | integer | ✓ |  |
| `recommendedCapacity` | integer | ✓ |  |
| `region` | [`InstanceRegion`](g-i.md#schema-instanceregion) | ✓ |  |
| `roleRestricted` | boolean |  |  |
| `secureName` | string | ✓ |  |
| `shortName` | string |  |  |
| `strict` | boolean | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | The tags array on Instances usually contain the language tags of the people in the instance. |
| `type` | [`InstanceType`](g-i.md#schema-instancetype) | ✓ |  |
| `userCount` | integer | ✓ |  |
| `userIcons` | string[] |  |  |
| `users` | [`LimitedUserInstance`](j-l.md#schema-limiteduserinstance)[] |  | The users field is present on instances created by the requesting user. |
| `vibeIds` | [`InstanceVibeID`](g-i.md#schema-instancevibeid)[] |  |  |
| `world` | [`World`](v-z.md#schema-world) | ✓ |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |


#### `InstanceAccessType` { #schema-instanceaccesstype }

`type`, `groupAccessType` and `canRequestInvite` folded into one value. \| `type` \| `groupAccessType` \| `canRequestInvite` \| `accessType` \| \| --- \| --- \| --- \| --- \| \| `public` \| \| \| `public` \| \| `friends` \| \| \| `friends` \| \| `hidden` \| \| \| `friendsPlus` \| \| `private` \| \| `false` \| `invite` \| \| `private` \| \| `true` \| `invitePlus` \| \| `group` \| `public` \| \| `groupPublic` \| \| `group` \| `plus` \| \| `groupPlus` \| \| `group` \| `members` \| \| `group` \|

Type: `string`


#### `InstanceCategory` { #schema-instancecategory }

A category an instance can be listed under.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `deleted` | boolean | ✓ |  |
| `iconUrl` | string | ✓ |  |
| `id` | [`InstanceCategoryID`](g-i.md#schema-instancecategoryid) | ✓ |  |
| `name` | string | ✓ |  |
| `order` | integer | ✓ |  |


#### `InstanceCategoryID` { #schema-instancecategoryid }

Type: `string`


#### `InstanceContentSettings` { #schema-instancecontentsettings }

Types of dynamic user content permitted in an instance

| Field | Type | Req | Description |
|---|---|:--:|---|
| `drones` | boolean |  | default `True` |
| `emoji` | boolean |  | default `True` |
| `pedestals` | boolean |  | default `True` |
| `prints` | boolean |  | default `True` |
| `props` | boolean |  | default `True` |
| `stickers` | boolean |  | default `True` |


#### `InstanceCount` { #schema-instancecount }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `asOf` | string (date-time) | ✓ |  |
| `events` | integer | ✓ |  |
| `friendIcons` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `friends` | integer | ✓ |  |
| `friendsEntryId` | string | ✓ | The ID of a `ContentShelf` entry, whose results `getInfoPushContent` returns. |
| `instances` | integer | ✓ |  |


#### `InstanceDiscovery` { #schema-instancediscovery }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `attributionId` | [`AttributionID`](a-c.md#schema-attributionid) | ✓ |  |
| `instances` | [`LimitedInstance`](j-l.md#schema-limitedinstance)[] | ✓ |  |


#### `InstanceDiscoveryBoost` { #schema-instancediscoveryboost }

Enum: `ALL`, `friends`, `myEvents`, `myFavoriteWorlds`, `myGroupEvents`, `myGroups`


#### `InstanceDiscoveryCapacityLimit` { #schema-instancediscoverycapacitylimit }

Enum: `hard`, `recommended`


#### `InstanceDiscoveryMode` { #schema-instancediscoverymode }

Enum: `active`, `match`, `population`, `random`


#### `InstanceDiscoveryPlatform` { #schema-instancediscoveryplatform }

Enum: `android`, `ios`, `standalonewindows`, `web`


#### `InstanceDiscoveryWorldPool` { #schema-instancediscoveryworldpool }

Type: `string`


#### `InstanceHypeTrain` { #schema-instancehypetrain }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `current` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |
| `history` | [`HypeTrain`](g-i.md#schema-hypetrain)[] | ✓ |  |
| `potentialTrain` | [`Unknown`](s-u.md#schema-unknown) \| null | ✓ |  |


#### `InstanceID` { #schema-instanceid }

InstanceID can be "offline" on User profiles if you are not friends with that user and "private" if you are friends and user is in private instance.

Type: `string`


#### `InstanceLanguageRatio` { #schema-instancelanguageratio }

Type: `object`


#### `InstanceOptions` { #schema-instanceoptions }

The categories an instance can be listed under and the vibes it can be tagged with.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `categories` | [`InstanceCategory`](g-i.md#schema-instancecategory)[] | ✓ |  |
| `vibes` | [`InstanceVibe`](g-i.md#schema-instancevibe)[] | ✓ |  |


#### `InstanceOwnerId` { #schema-instanceownerid }

A groupId if the instance type is "group", null if instance type is public, or a userId otherwise

Type: `string`


#### `InstancePlatforms` { #schema-instanceplatforms }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `android` | integer | ✓ |  |
| `ios` | integer |  |  |
| `standalonewindows` | integer | ✓ |  |


#### `InstanceRegion` { #schema-instanceregion }

Instance region


#### `InstanceShortNameResponse` { #schema-instanceshortnameresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `secureName` | string | ✓ |  |
| `shortName` | string |  |  |


#### `InstanceType` { #schema-instancetype }

Enum: `friends`, `group`, `hidden`, `private`, `public`


#### `InstanceVibe` { #schema-instancevibe }

A vibe an instance can be tagged with.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `deleted` | boolean | ✓ |  |
| `id` | [`InstanceVibeID`](g-i.md#schema-instancevibeid) | ✓ |  |
| `title` | string | ✓ |  |


#### `InstanceVibeID` { #schema-instancevibeid }

Type: `string`


#### `InterestsAndPreferences` { #schema-interestsandpreferences }

Interests and preferences the current user has turned on. A key is present only while its value is `true`.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `Anime` | boolean |  |  |
| `Art` | boolean |  |  |
| `Avatars` | boolean |  |  |
| `BigGroup` | boolean |  |  |
| `Explore` | boolean |  |  |
| `Fantasy` | boolean |  |  |
| `Fashion` | boolean |  |  |
| `FindAvatars` | boolean |  |  |
| `Furries` | boolean |  |  |
| `Horror` | boolean |  |  |
| `LanguageLearning` | boolean |  |  |
| `MeetPeople` | boolean |  |  |
| `Music` | boolean |  |  |
| `Mystery` | boolean |  |  |
| `SciFi` | boolean |  |  |
| `SmallGroup` | boolean |  |  |
| `Surprise` | boolean |  |  |


#### `Inventory` { #schema-inventory }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`InventoryItem`](g-i.md#schema-inventoryitem)[] | ✓ |  |
| `totalCount` | integer | ✓ |  |


#### `InventoryAsset` { #schema-inventoryasset }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | string |  |  |
| `frameCount` | integer |  |  |
| `framesPerSecond` | number |  |  |
| `loopCount` | integer |  |  |
| `totalDurationMs` | integer |  |  |
| `type` | string | ✓ |  |
| `url` | string | ✓ |  |


#### `InventoryConsumptionResults` { #schema-inventoryconsumptionresults }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `errors` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `inventoryItems` | [`InventoryItem`](g-i.md#schema-inventoryitem)[] | ✓ |  |
| `inventoryItemsCreated` | integer | ✓ |  |


#### `InventoryDefaultAttributes` { #schema-inventorydefaultattributes }

Type: `object`


#### `InventoryDefaultAttributesValue` { #schema-inventorydefaultattributesvalue }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `defaultValue` | string |  |  |
| `validator` | [`InventoryDefaultAttributesValueValidator`](g-i.md#schema-inventorydefaultattributesvaluevalidator) |  |  |


#### `InventoryDefaultAttributesValueValidator` { #schema-inventorydefaultattributesvaluevalidator }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `type` | string |  |  |


#### `InventoryDrop` { #schema-inventorydrop }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `dropExpiryDate` | string (date-time) | ✓ |  |
| `dropStatus` | [`InventoryDropStatus`](g-i.md#schema-inventorydropstatus) |  |  |
| `endDropDate` | string (date-time) | ✓ |  |
| `id` | [`InventoryDropID`](g-i.md#schema-inventorydropid) | ✓ |  |
| `isDisabled` | boolean | ✓ |  |
| `name` | string | ✓ |  |
| `notificationDetails` | [`InventoryNotificationDetails`](g-i.md#schema-inventorynotificationdetails) | ✓ |  |
| `startDropDate` | string (date-time) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `targetGroup` | string | ✓ |  |
| `templateIds` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid)[] | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |


#### `InventoryDropID` { #schema-inventorydropid }

Type: `string`


#### `InventoryDropStatus` { #schema-inventorydropstatus }

Type: `string`


#### `InventoryEquipSlot` { #schema-inventoryequipslot }

Type: `string`


#### `InventoryFlag` { #schema-inventoryflag }

Enum: `archivable`, `cloneable`, `consumable`, `equippable`, `global`, `global_visible`, `instantiatable`, `trashable`, `ugc`, `unique`, `vrc_plus_exclusive`


#### `InventoryItem` { #schema-inventoryitem }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acquisition` | string |  |  |
| `attribution` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `collections` | string[] | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `defaultAttributes` | [`InventoryDefaultAttributes`](g-i.md#schema-inventorydefaultattributes) | ✓ |  |
| `description` | string | ✓ |  |
| `equipSlot` | [`InventoryEquipSlot`](g-i.md#schema-inventoryequipslot) |  |  |
| `equipSlots` | [`InventoryEquipSlot`](g-i.md#schema-inventoryequipslot)[] |  |  |
| `expiryDate` | string (date-time) |  |  |
| `flags` | string[] | ✓ |  |
| `holderId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `id` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `isArchived` | boolean | ✓ |  |
| `isSeen` | boolean | ✓ |  |
| `itemType` | [`InventoryItemType`](g-i.md#schema-inventoryitemtype) | ✓ |  |
| `itemTypeLabel` | string | ✓ |  |
| `last_equipped` | [`InventoryItemLastEquipped`](g-i.md#schema-inventoryitemlastequipped) |  |  |
| `metadata` | [`InventoryMetadata`](g-i.md#schema-inventorymetadata) | ✓ |  |
| `name` | string | ✓ |  |
| `quantifiable` | boolean | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `templateId` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) | ✓ |  |
| `template_created_at` | string (date-time) | ✓ |  |
| `template_updated_at` | string (date-time) | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `userAttributes` | [`InventoryUserAttributes`](g-i.md#schema-inventoryuserattributes) | ✓ |  |
| `validateUserAttributes` | boolean | ✓ |  |


#### `InventoryItemID` { #schema-inventoryitemid }

Type: `string`


#### `InventoryItemLastEquipped` { #schema-inventoryitemlastequipped }

Type: `object`


#### `InventoryItemType` { #schema-inventoryitemtype }

Type: `string`


#### `InventoryMetadata` { #schema-inventorymetadata }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `animated` | boolean |  |  |
| `animationStyle` | string |  |  |
| `assetBundleId` | string |  |  |
| `assets` | [`InventoryAsset`](g-i.md#schema-inventoryasset)[] |  |  |
| `fileId` | string |  |  |
| `gradientEnd` | [`Color`](a-c.md#schema-color) |  |  |
| `gradientStart` | [`Color`](a-c.md#schema-color) |  |  |
| `imageUrl` | string |  |  |
| `inventoryItemsToInstantiate` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid)[] |  | Only in bundles |
| `maskTag` | string |  |  |
| `propId` | [`PropID`](p-r.md#schema-propid) |  |  |
| `propKind` | integer |  |  |
| `viewfinderBundleId` | string |  |  |


#### `InventoryNotificationDetails` { #schema-inventorynotificationdetails }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `body` | string | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `title` | string | ✓ |  |


#### `InventorySortOrder` { #schema-inventorysortorder }

Enum: `alphabetic`, `angry`, `happy`, `newest`, `newest_created`, `newest_template_created`, `newest_updated`, `oldest`, `oldest_created`, `oldest_template_created`, `oldest_updated`, `reverse-orthographic`


#### `InventorySpawn` { #schema-inventoryspawn }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `token` | string | ✓ |  |
| `version` | integer | ✓ |  |


#### `InventoryTemplate` { #schema-inventorytemplate }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `attribution` | [`ProductListingAttribution`](p-r.md#schema-productlistingattribution) \| null |  |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `collections` | string[] | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `defaultAttributes` | [`InventoryTemplateDefaultAttributes`](g-i.md#schema-inventorytemplatedefaultattributes) | ✓ |  |
| `description` | string | ✓ |  |
| `dropStatus` | [`InventoryDropStatus`](g-i.md#schema-inventorydropstatus) |  |  |
| `equipSlots` | string[] | ✓ |  |
| `flags` | string[] | ✓ |  |
| `id` | [`InventoryTemplateID`](g-i.md#schema-inventorytemplateid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `initialToggleState` | boolean |  |  |
| `itemType` | [`InventoryItemType`](g-i.md#schema-inventoryitemtype) | ✓ |  |
| `itemTypeLabel` | string | ✓ |  |
| `metadata` | [`InventoryMetadata`](g-i.md#schema-inventorymetadata) |  |  |
| `name` | string | ✓ |  |
| `notificationDetails` | [`InventoryNotificationDetails`](g-i.md#schema-inventorynotificationdetails) |  |  |
| `productId` | [`ProductID`](p-r.md#schema-productid) |  |  |
| `publishedListings` | [`ProductID`](p-r.md#schema-productid)[] |  |  |
| `status` | string |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `validateUserAttributes` | boolean | ✓ |  |


#### `InventoryTemplateDefaultAttributes` { #schema-inventorytemplatedefaultattributes }

Type: `object`


#### `InventoryTemplateID` { #schema-inventorytemplateid }

Type: `string`


#### `InventoryUserAttributes` { #schema-inventoryuserattributes }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `primaryColor` | string |  |  |
| `secondaryColor` | string |  |  |
| `trailColor` | string |  |  |


#### `InviteMessage` { #schema-invitemessage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `canBeUpdated` | boolean | ✓ | default `True` |
| `id` | [`InviteMessageID`](g-i.md#schema-invitemessageid) | ✓ |  |
| `message` | string | ✓ |  |
| `messageType` | [`InviteMessageType`](g-i.md#schema-invitemessagetype) | ✓ |  |
| `remainingCooldownMinutes` | integer | ✓ | Changes to 60 when updated, although probably server-side configurable. — default `0` |
| `slot` | integer | ✓ |  |
| `updatedAt` | [`ColonlessOffsetDateTime`](a-c.md#schema-colonlessoffsetdatetime) | ✓ |  |


#### `InviteMessageID` { #schema-invitemessageid }

Type: `string`


#### `InviteMessageType` { #schema-invitemessagetype }

Enum: `message`, `request`, `requestResponse`, `response`


#### `InviteRequest` { #schema-inviterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) | ✓ |  |
| `messageSlot` | integer |  |  |


#### `InviteResponse` { #schema-inviteresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `responseSlot` | integer | ✓ |  |


#### `InviteUserWithPhotoRequest` { #schema-inviteuserwithphotorequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `data` | [`InviteRequest`](g-i.md#schema-inviterequest) | ✓ |  |
| `image` | string (binary) | ✓ | The binary blob of the png file. |


