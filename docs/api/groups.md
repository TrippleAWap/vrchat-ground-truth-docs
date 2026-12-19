# Groups

Group Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/groups` { #op-get-groups }

**Search Group**  
`operationId: searchGroups` · auth: auth cookie

Searches Groups by name or shortCode

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `query` | string |  | Query to search for, can be either Group Name or Group shortCode |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `n` | integer |  | The number of objects to return. — default `60` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedGroup`](schemas/j-l.md#schema-limitedgroup)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups` { #op-post-groups }

**Create Group**  
`operationId: createGroup` · auth: auth cookie

Creates a Group and returns a Group object. **Requires VRC+ Subscription.**

*Request body* (`application/json`) (required) — [`CreateGroupRequest`](schemas/a-c.md#schema-creategrouprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  | default `` |
| `description` | string |  |  |
| `iconId` | string |  | default `` |
| `joinState` | [`GroupJoinState`](schemas/g-i.md#schema-groupjoinstate) |  |  |
| `name` | string | ✓ |  |
| `privacy` | [`GroupPrivacy`](schemas/g-i.md#schema-groupprivacy) |  |  |
| `roleTemplate` | [`GroupRoleTemplate`](schemas/g-i.md#schema-grouproletemplate) | ✓ |  |
| `shortCode` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/roleTemplates` { #op-get-groups-roletemplates }

**Get Group Role Templates**  
`operationId: getGroupRoleTemplates` · auth: auth cookie

Obtain predefined templates for group roles

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRoleTemplatesResponse`](schemas/g-i.md#schema-grouproletemplatesresponse) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/strictsearch` { #op-get-groups-strictsearch }

**Search Groups Strictly**  
`operationId: searchGroupsStrict` · auth: auth cookie

Returns the groups whose short code matches the query. A query of the form `shortCode.discriminator` matches the one group carrying both.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `query` | string | ✓ | A group short code, optionally followed by a full stop and a discriminator. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LimitedGroup`](schemas/j-l.md#schema-limitedgroup)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}` { #op-delete-groups-groupid }

**Delete Group**  
`operationId: deleteGroup` · auth: auth cookie

Deletes a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `hardDelete` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}` { #op-get-groups-groupid }

**Get Group by ID**  
`operationId: getGroup` · auth: auth cookie

Returns a single Group by ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `includeRoles` | boolean |  | Include roles for the Group object. Defaults to false. |
| `purpose` | string |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}` { #op-put-groups-groupid }

**Update Group**  
`operationId: updateGroup` · auth: auth cookie

Updates a Group and returns it.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) — [`UpdateGroupRequest`](schemas/s-u.md#schema-updategrouprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  | default `` |
| `description` | string |  |  |
| `iconId` | string |  | default `` |
| `joinState` | [`GroupJoinState`](schemas/g-i.md#schema-groupjoinstate) |  |  |
| `languages` | string[] |  | 3 letter language code |
| `links` | string[] |  |  |
| `name` | string |  |  |
| `nameplateId` | string |  | default `` |
| `rules` | string |  |  |
| `shortCode` | string |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Group`](schemas/g-i.md#schema-group) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/announcement` { #op-delete-groups-groupid-announcement }

**Delete Group Announcement**  
`operationId: deleteGroupAnnouncement` · auth: auth cookie

Deletes the announcement for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/announcement` { #op-get-groups-groupid-announcement }

**Get Group Announcement**  
`operationId: getGroupAnnouncements` · auth: auth cookie

Returns the announcement for a Group. If no announcement has been made, then it returns **empty object**. If an announcement exists, then it will always return all fields except `imageId` and `imageUrl` which may be null.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupAnnouncement`](schemas/g-i.md#schema-groupannouncement) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/announcement` { #op-post-groups-groupid-announcement }

**Create Group Announcement**  
`operationId: createGroupAnnouncement` · auth: auth cookie

Creates an Announcement for a Group. Warning: This will also remove all announcements. To make proper announcements, use the posts endpoint instead

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateGroupAnnouncementRequest`](schemas/a-c.md#schema-creategroupannouncementrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `sendNotification` | boolean |  | Send notification to group members. — default `False` |
| `text` | string | ✓ | Announcement text |
| `title` | string | ✓ | Announcement title |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupAnnouncement`](schemas/g-i.md#schema-groupannouncement) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/auditLogTypes` { #op-get-groups-groupid-auditlogtypes }

**Get Group Audit Log Entry Types**  
`operationId: getGroupAuditLogEntryTypes` · auth: auth cookie

Returns a list of audit log entry types for which the group has entries.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupAuditLogType`](schemas/g-i.md#schema-groupauditlogtype)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/auditLogs` { #op-get-groups-groupid-auditlogs }

**Get Group Audit Logs**  
`operationId: getGroupAuditLogs` · auth: auth cookie

Returns a list of audit logs for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `startDate` | string (date-time) |  | The start date of the search range. |
| `endDate` | string (date-time) |  | The end date of the search range. |
| `actorIds` | string[] |  | Filter by the users who performed the action. |
| `eventTypes` | [`GroupAuditLogType`](schemas/g-i.md#schema-groupauditlogtype)[] |  | Filter by event type. |
| `targetIds` | string[] |  | Filter by the IDs the actions were taken on. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedGroupAuditLogList`](schemas/p-r.md#schema-paginatedgroupauditloglist) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/bans` { #op-get-groups-groupid-bans }

**Get Group Bans**  
`operationId: getGroupBans` · auth: auth cookie

Returns a list of banned users for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/bans` { #op-post-groups-groupid-bans }

**Ban Group Member**  
`operationId: banGroupMember` · auth: auth cookie

Bans a user from a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`BanGroupMemberRequest`](schemas/a-c.md#schema-bangroupmemberrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember) |
| `400` | Bad request error response when banning a user | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/bans/{userId}` { #op-delete-groups-groupid-bans-userid }

**Unban Group Member**  
`operationId: unbanGroupMember` · auth: auth cookie

Unbans a user from a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/block` { #op-post-groups-groupid-block }

**Block Group**  
`operationId: blockGroup` · auth: auth cookie

Blocks a Group for the current user. To unblock a group, call kickGroupMember (DELETE /groups/{groupId}/members/{userId}).

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Bad request error response when banning a user | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to block a group you already have blocked. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/galleries` { #op-post-groups-groupid-galleries }

**Create Group Gallery**  
`operationId: createGroupGallery` · auth: auth cookie

Creates a gallery for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateGroupGalleryRequest`](schemas/a-c.md#schema-creategroupgalleryrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  | Description of the gallery. |
| `membersOnly` | boolean |  | Whether the gallery is members only. — default `False` |
| `name` | string | ✓ | Name of the gallery. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToManage` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToSubmit` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToView` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupGallery`](schemas/g-i.md#schema-groupgallery) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/galleries/{groupGalleryId}` { #op-delete-groups-groupid-galleries-groupgalleryid }

**Delete Group Gallery**  
`operationId: deleteGroupGallery` · auth: auth cookie

Deletes a gallery for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupGalleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ | Must be a valid group gallery ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/galleries/{groupGalleryId}` { #op-get-groups-groupid-galleries-groupgalleryid }

**Get Group Gallery Images**  
`operationId: getGroupGalleryImages` · auth: auth cookie

Returns a list of images for a Group gallery.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupGalleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ | Must be a valid group gallery ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `v` | integer |  | Response version. `2` wraps the images in a paginated object. |
| `approved` | boolean |  | If specified, only returns images that have been approved or not approved. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a list of GroupGalleryImage objects, wrapped in a paginated object when `v` is `2`. | [`GroupGalleryImage`](schemas/g-i.md#schema-groupgalleryimage)[] \| [`GroupGalleryImageList`](schemas/g-i.md#schema-groupgalleryimagelist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/galleries/{groupGalleryId}` { #op-put-groups-groupid-galleries-groupgalleryid }

**Update Group Gallery**  
`operationId: updateGroupGallery` · auth: auth cookie

Updates a gallery for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupGalleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ | Must be a valid group gallery ID. |

*Request body* (`application/json`) — [`UpdateGroupGalleryRequest`](schemas/s-u.md#schema-updategroupgalleryrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  | Description of the gallery. |
| `membersOnly` | boolean |  | Whether the gallery is members only. — default `False` |
| `name` | string |  | Name of the gallery. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToManage` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToSubmit` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToView` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupGallery`](schemas/g-i.md#schema-groupgallery) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/galleries/{groupGalleryId}/images` { #op-post-groups-groupid-galleries-groupgalleryid-images }

**Add Group Gallery Image**  
`operationId: addGroupGalleryImage` · auth: auth cookie

Adds an image to a Group gallery.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupGalleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ | Must be a valid group gallery ID. |

*Request body* (`application/json`) (required) — [`AddGroupGalleryImageRequest`](schemas/a-c.md#schema-addgroupgalleryimagerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupGalleryImage`](schemas/g-i.md#schema-groupgalleryimage) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/galleries/{groupGalleryId}/images/{groupGalleryImageId}` { #op-delete-groups-groupid-galleries-groupgalleryid-images-groupgalleryimageid }

**Delete Group Gallery Image**  
`operationId: deleteGroupGalleryImage` · auth: auth cookie

Deletes an image from a Group gallery.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupGalleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ | Must be a valid group gallery ID. |
| `groupGalleryImageId` | [`GroupGalleryImageID`](schemas/g-i.md#schema-groupgalleryimageid) | ✓ | Must be a valid group gallery image ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to delete a submission to a group's gallery when the user does not have permission to do so. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/instances` { #op-get-groups-groupid-instances }

**Get Group Instances**  
`operationId: getGroupInstances` · auth: auth cookie

Returns a list of group instances

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupInstance`](schemas/g-i.md#schema-groupinstance)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/invites` { #op-get-groups-groupid-invites }

**Get Group Invites Sent**  
`operationId: getGroupInvites` · auth: auth cookie

Returns a list of members that have been invited to the Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/invites` { #op-post-groups-groupid-invites }

**Invite User to Group**  
`operationId: createGroupInvite` · auth: auth cookie

Sends an invite to a user to join the group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateGroupInviteRequest`](schemas/a-c.md#schema-creategroupinviterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `confirmOverrideBlock` | boolean |  | default `True` |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Bad request error response when creating a group invite. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Forbidden error response when creating a group invite. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/invites` { #op-put-groups-groupid-invites }

**Decline Invite from Group**  
`operationId: declineGroupInvite` · auth: auth cookie

Declines an invite to the user from a group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) — [`DeclineGroupInviteRequest`](schemas/d-f.md#schema-declinegroupinviterequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `block` | boolean |  | default `False` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Bad request error response when declining a group invite. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/invites/{userId}` { #op-delete-groups-groupid-invites-userid }

**Delete User Invite**  
`operationId: deleteGroupInvite` · auth: auth cookie

Deletes an Group invite sent to a User

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Bad request error response when deleting a group invite | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/join` { #op-post-groups-groupid-join }

**Join Group**  
`operationId: joinGroup` · auth: auth cookie

Join a Group by ID and returns the member object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `confirmOverrideBlock` | boolean |  | Manually override the failure that would occur if the user has blocked the group. |

*Request body* (`application/json`) — [`JoinGroupRequest`](schemas/j-l.md#schema-joingrouprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `inviteId` | string |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember) |
| `400` | Error response when trying to join a group that the user is already a member of. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/leave` { #op-post-groups-groupid-leave }

**Leave Group**  
`operationId: leaveGroup` · auth: auth cookie

Leave a group by ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | — |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/members` { #op-get-groups-groupid-members }

**List Group Members**  
`operationId: getGroupMembers` · auth: auth cookie

Returns a List of all **other** Group Members. This endpoint will never return the user calling the endpoint. Information about the user calling the endpoint must be found in the `myMember` field of the Group object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `sort` | [`GroupSearchSort`](schemas/g-i.md#schema-groupsearchsort) |  | The sort order of Group Member results |
| `roleId` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid) |  | Only returns members with a specific groupRoleId |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember)[] |
| `400` | Error response when trying to search list of users with an invalid request. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/members/search` { #op-get-groups-groupid-members-search }

**Search Group Members**  
`operationId: searchGroupMembers` · auth: auth cookie

Search for members in the group by displayName.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `query` | string | ✓ | Filter for member displayName. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | object |
| `400` | Error response when trying to search list of users with an invalid request. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/members/{userId}` { #op-delete-groups-groupid-members-userid }

**Kick Group Member**  
`operationId: kickGroupMember` · auth: auth cookie

Kicks a Group Member from the Group. The current user must have the "Remove Group Members" permission. Also used for unblocking groups.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/members/{userId}` { #op-get-groups-groupid-members-userid }

**Get Group Member**  
`operationId: getGroupMember` · auth: auth cookie

Returns a GroupMember.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single GroupMember object, or `null` when the user is not a member of the group. | [`GroupMember`](schemas/g-i.md#schema-groupmember) \| null |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/members/{userId}` { #op-put-groups-groupid-members-userid }

**Update Group Member**  
`operationId: updateGroupMember` · auth: auth cookie

Updates a Group Member

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) — [`UpdateGroupMemberRequest`](schemas/s-u.md#schema-updategroupmemberrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isSubscribedToAnnouncements` | boolean |  |  |
| `isSubscribedToEventAnnouncements` | boolean |  |  |
| `managerNotes` | string |  |  |
| `visibility` | [`GroupUserVisibility`](schemas/g-i.md#schema-groupuservisibility) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/members/{userId}/roles/{groupRoleId}` { #op-delete-groups-groupid-members-userid-roles-grouproleid }

**Remove Role from GroupMember**  
`operationId: removeGroupMemberRole` · auth: auth cookie

Removes a Role from a Group Member

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `groupRoleId` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid) | ✓ | Must be a valid group role ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRoleIDList`](schemas/g-i.md#schema-grouproleidlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/members/{userId}/roles/{groupRoleId}` { #op-put-groups-groupid-members-userid-roles-grouproleid }

**Add Role to GroupMember**  
`operationId: addGroupMemberRole` · auth: auth cookie

Adds a Role to a Group Member

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `groupRoleId` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid) | ✓ | Must be a valid group role ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRoleIDList`](schemas/g-i.md#schema-grouproleidlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/nameplate/image` { #op-delete-groups-groupid-nameplate-image }

**Delete Group Nameplate Image**  
`operationId: deleteGroupNameplateImage` · auth: auth cookie

Removes the group's nameplate image and resets its anchor to `centered`. A group without one answers the same.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupNameplate`](schemas/g-i.md#schema-groupnameplate) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/nameplate/image` { #op-get-groups-groupid-nameplate-image }

**Get Group Nameplate Image**  
`operationId: getGroupNameplateImage` · auth: auth cookie

Returns the group's nameplate image and its anchor.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupNameplate`](schemas/g-i.md#schema-groupnameplate) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/nameplate/image` { #op-post-groups-groupid-nameplate-image }

**Upload Group Nameplate Image**  
`operationId: uploadGroupNameplateImage` · auth: auth cookie

Sets the group's nameplate image and its anchor.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`multipart/form-data`) (required) — [`UploadGroupNameplateImageRequest`](schemas/s-u.md#schema-uploadgroupnameplateimagerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |
| `nameplateAnchor` | [`GroupNameplateAnchor`](schemas/g-i.md#schema-groupnameplateanchor) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupNameplate`](schemas/g-i.md#schema-groupnameplate) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/permissions` { #op-get-groups-groupid-permissions }

**List Group Permissions**  
`operationId: getGroupPermissions` · auth: auth cookie

Returns a List of all possible/available permissions for a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupPermission`](schemas/g-i.md#schema-grouppermission)[] |
| `400` | Error response when trying to search list of users with an invalid request. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/posts` { #op-get-groups-groupid-posts }

**Get posts from a Group**  
`operationId: getGroupPosts` · auth: auth cookie

Get posts from a Group

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `publicOnly` | boolean |  | See public posts only. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | object |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/posts` { #op-post-groups-groupid-posts }

**Create a post in a Group**  
`operationId: addGroupPost` · auth: auth cookie

Create a post in a Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateGroupPostRequest`](schemas/a-c.md#schema-creategrouppostrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `roleIds` | [`GroupRoleIDList`](schemas/g-i.md#schema-grouproleidlist) |  |  |
| `sendNotification` | boolean | ✓ | Send notification to group members. — default `False` |
| `text` | string | ✓ | Post text |
| `title` | string | ✓ | Post title |
| `visibility` | [`GroupPostVisibility`](schemas/g-i.md#schema-grouppostvisibility) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupPost`](schemas/g-i.md#schema-grouppost) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/posts/{notificationId}` { #op-delete-groups-groupid-posts-notificationid }

**Delete a Group post**  
`operationId: deleteGroupPost` · auth: auth cookie

Delete a Group post

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` |  | [`Success`](schemas/s-u.md#schema-success) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/posts/{notificationId}` { #op-put-groups-groupid-posts-notificationid }

**Edits a Group post**  
`operationId: updateGroupPost` · auth: auth cookie

Edits a Group post

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `notificationId` | [`NotificationID`](schemas/m-o.md#schema-notificationid) | ✓ | Must be a valid notification ID. |

*Request body* (`application/json`) (required) — [`CreateGroupPostRequest`](schemas/a-c.md#schema-creategrouppostrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `roleIds` | [`GroupRoleIDList`](schemas/g-i.md#schema-grouproleidlist) |  |  |
| `sendNotification` | boolean | ✓ | Send notification to group members. — default `False` |
| `text` | string | ✓ | Post text |
| `title` | string | ✓ | Post title |
| `visibility` | [`GroupPostVisibility`](schemas/g-i.md#schema-grouppostvisibility) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupPost`](schemas/g-i.md#schema-grouppost) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` |  | [`Success`](schemas/s-u.md#schema-success) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/representation` { #op-put-groups-groupid-representation }

**Update Group Representation**  
`operationId: updateGroupRepresentation` · auth: auth cookie

Updates whether the user is representing the group. When `isRepresenting` is set to `true`, this flag will be set to `false` for all other groups

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`UpdateGroupRepresentationRequest`](schemas/s-u.md#schema-updategrouprepresentationrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isRepresenting` | boolean | ✓ | Whether the user is representing the group. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/requests` { #op-delete-groups-groupid-requests }

**Cancel Group Join Request**  
`operationId: cancelGroupRequest` · auth: auth cookie

Cancels a request sent to join the group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | — |
| `400` | You can't cancel a join request if you didn't request to join․ | — |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/requests` { #op-get-groups-groupid-requests }

**Get Group Join Requests**  
`operationId: getGroupRequests` · auth: auth cookie

Returns a list of members that have requested to join the Group.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `blocked` | boolean |  | See blocked join requests |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupMember`](schemas/g-i.md#schema-groupmember)[] |
| `400` | Bad request error response when responding to a group join request | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/requests/{userId}` { #op-put-groups-groupid-requests-userid }

**Respond Group Join request**  
`operationId: respondGroupJoinRequest` · auth: auth cookie

Responds to a Group Join Request with Accept/Deny

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Request body* (`application/json`) (required) — [`RespondGroupJoinRequest`](schemas/p-r.md#schema-respondgroupjoinrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `action` | [`GroupJoinRequestAction`](schemas/g-i.md#schema-groupjoinrequestaction) | ✓ |  |
| `block` | boolean |  | Whether to block the user from requesting again |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | — |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/roles` { #op-get-groups-groupid-roles }

**Get Group Roles**  
`operationId: getGroupRoles` · auth: auth cookie

Returns a Group Role by ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRole`](schemas/g-i.md#schema-grouprole)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/roles` { #op-post-groups-groupid-roles }

**Create GroupRole**  
`operationId: createGroupRole` · auth: auth cookie

Create a Group role.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateGroupRoleRequest`](schemas/a-c.md#schema-creategrouprolerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `isAddedOnJoin` | boolean |  | default `False` |
| `isSelfAssignable` | boolean |  | default `False` |
| `name` | string | ✓ |  |
| `permissions` | [`GroupPermissions`](schemas/g-i.md#schema-grouppermissions)[] |  |  |
| `requiresPurchase` | boolean |  | default `False` |
| `requiresTwoFactor` | boolean |  | default `False` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRole`](schemas/g-i.md#schema-grouprole) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when the caller is not a member of the group, or may not create a role with `requiresPurchase` set. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/roles/{groupRoleId}` { #op-delete-groups-groupid-roles-grouproleid }

**Delete Group Role**  
`operationId: deleteGroupRole` · auth: auth cookie

Deletes a Group Role by ID and returns the remaining roles.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupRoleId` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid) | ✓ | Must be a valid group role ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRole`](schemas/g-i.md#schema-grouprole)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/groups/{groupId}/roles/{groupRoleId}` { #op-put-groups-groupid-roles-grouproleid }

**Update Group Role**  
`operationId: updateGroupRole` · auth: auth cookie

Updates a group role by ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `groupRoleId` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid) | ✓ | Must be a valid group role ID. |

*Request body* (`application/json`) — [`UpdateGroupRoleRequest`](schemas/s-u.md#schema-updategrouprolerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `isAddedOnJoin` | boolean |  |  |
| `isSelfAssignable` | boolean |  |  |
| `name` | string |  |  |
| `order` | integer |  |  |
| `permissions` | [`GroupPermissions`](schemas/g-i.md#schema-grouppermissions)[] |  |  |
| `requiresTwoFactor` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupRole`](schemas/g-i.md#schema-grouprole)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/groups/{groupId}/transfer` { #op-delete-groups-groupid-transfer }

**Cancel Group Transfer**  
`operationId: cancelGroupTransfer` · auth: auth cookie

Cancel a Group Transfer.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `400` | Error response when trying to cancel a transfer for a group without a pending transfer. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/groups/{groupId}/transfer` { #op-get-groups-groupid-transfer }

**Get Group Transferability**  
`operationId: getGroupTransferability` · auth: auth cookie

Returns the transferability of the group to a given user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `transferTargetId` | [`UserID`](schemas/s-u.md#schema-userid) |  | The UserID of the prospective transferee. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupTransferable`](schemas/g-i.md#schema-grouptransferable) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to perform operations on a group you are not member of. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/groups/{groupId}/transfer` { #op-post-groups-groupid-transfer }

**Initiate or Accept Group Transfer**  
`operationId: initiateOrAcceptGroupTransfer` · auth: auth cookie

To initiate, must be logged in as the current owner and specify the transferTargetId in the body. To accept, must be logged in as the user targeted by a pending transfer, no body is required.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) — [`TransferGroupRequest`](schemas/s-u.md#schema-transfergrouprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `transferTargetId` | [`UserID`](schemas/s-u.md#schema-userid) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to transfer a group to an ineligible target user. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
