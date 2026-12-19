# Instances

Instances Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/instanceCategories` { #op-get-instancecategories }

**List Instance Categories**  
`operationId: getInstanceCategories` · auth: None *or* auth cookie

Returns the categories an instance can be listed under.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InstanceCategory`](schemas/g-i.md#schema-instancecategory)[] |

---
### <span class="http-method http-get">GET</span> `/instanceOptions` { #op-get-instanceoptions }

**Get Instance Options**  
`operationId: getInstanceOptions` · auth: auth cookie

Returns the categories an instance can be listed under and the vibes it can be tagged with, in one response.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single InstanceOptions object. | [`InstanceOptions`](schemas/g-i.md#schema-instanceoptions) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instanceVibes` { #op-get-instancevibes }

**List Instance Vibes**  
`operationId: getInstanceVibes` · auth: None *or* auth cookie

Returns the vibes an instance can be tagged with.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InstanceVibe`](schemas/g-i.md#schema-instancevibe)[] |

---
### <span class="http-method http-post">POST</span> `/instances` { #op-post-instances }

**Create Instance**  
`operationId: createInstance` · auth: auth cookie

Create an instance

*Request body* (`application/json`) (required) — [`CreateInstanceRequest`](schemas/a-c.md#schema-createinstancerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ageGate` | boolean |  | default `False` |
| `calendarEntryId` | string |  |  |
| `canRequestInvite` | boolean |  | Makes a private instance invite+. A friends instance is rejected. — default `False` |
| `categoryId` | [`InstanceCategoryID`](schemas/g-i.md#schema-instancecategoryid) |  |  |
| `closedAt` | string (date-time) |  | The time after which users won't be allowed to join the instance. This doesn't work for public instances. |
| `contentSettings` | [`InstanceContentSettings`](schemas/g-i.md#schema-instancecontentsettings) |  |  |
| `description` | string |  |  |
| `displayName` | string |  |  |
| `groupAccessType` | [`GroupAccessType`](schemas/g-i.md#schema-groupaccesstype) |  |  |
| `hardClose` | boolean |  | Currently unused, but will eventually be a flag to set if the closing of the instance should kick people. — default `False` |
| `instancePersistenceEnabled` | boolean |  |  |
| `inviteOnly` | boolean |  | default `False` |
| `languages` | [`LanguageTag`](schemas/j-l.md#schema-languagetag)[] |  | Returned as the instance's `creationLanguages`. |
| `minimumAvatarPerformance` | [`CreateInstanceRequestMinimumAvatarPerformance`](schemas/a-c.md#schema-createinstancerequestminimumavatarperformance) |  |  |
| `ownerId` | [`InstanceOwnerId`](schemas/g-i.md#schema-instanceownerid) |  |  |
| `playerPersistenceEnabled` | boolean |  |  |
| `queueEnabled` | boolean |  | default `False` |
| `region` | [`CreateInstanceRequestRegion`](schemas/a-c.md#schema-createinstancerequestregion) | ✓ |  |
| `roleIds` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  | Group roleIds that are allowed to join if the type is "group" and groupAccessType is "member" |
| `type` | [`InstanceType`](schemas/g-i.md#schema-instancetype) | ✓ |  |
| `vibeIds` | [`InstanceVibeID`](schemas/g-i.md#schema-instancevibeid)[] |  |  |
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/active` { #op-get-instances-active }

**List Active Instances**  
`operationId: getActiveInstances` · auth: auth cookie

Returns active instances, the most populated first.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of instances to return. |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/count` { #op-get-instances-count }

**Get Instance Count**  
`operationId: getInstanceCount` · auth: auth cookie

Returns instance and event counts as of `asOf`.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a single InstanceCount object. | [`InstanceCount`](schemas/g-i.md#schema-instancecount) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/discover` { #op-get-instances-discover }

**Discover Instances**  
`operationId: discoverInstances` · auth: auth cookie

Returns instances to discover, in an order that changes between requests.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of instances to return. |
| `region` | [`CreateInstanceRequestRegion`](schemas/a-c.md#schema-createinstancerequestregion) |  | Return only instances in this region. |
| `platform` | [`InstanceDiscoveryPlatform`](schemas/g-i.md#schema-instancediscoveryplatform) |  | The platform to discover instances for. |
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid)[] |  | Return only instances of these worlds. |
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid)[] |  | Return only instances of these groups. |
| `vibe` | [`InstanceVibeID`](schemas/g-i.md#schema-instancevibeid)[] |  |  |
| `category` | [`InstanceCategoryID`](schemas/g-i.md#schema-instancecategoryid) |  |  |
| `anyWorldTag` | string[] |  | Not every account may use it; the others are answered 403. |
| `boost` | [`InstanceDiscoveryBoost`](schemas/g-i.md#schema-instancediscoveryboost)[] |  | Only `GET /infoPush/{entryId}/content` accepts it; this route answers 400 to any value. |
| `capacityLimit` | [`InstanceDiscoveryCapacityLimit`](schemas/g-i.md#schema-instancediscoverycapacitylimit) |  | Not every account may use it; the others are answered 403. |
| `groupHosted` | boolean |  |  |
| `maxOccupants` | integer |  |  |
| `minOccupants` | integer |  |  |
| `minSpotsLeft` | integer |  | Not every account may use it; the others are answered 403. |
| `mode` | [`InstanceDiscoveryMode`](schemas/g-i.md#schema-instancediscoverymode) |  |  |
| `notWorldTag` | string[] |  | Not every account may use it; the others are answered 403. |
| `worldPool` | [`InstanceDiscoveryWorldPool`](schemas/g-i.md#schema-instancediscoveryworldpool) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InstanceDiscovery`](schemas/g-i.md#schema-instancediscovery) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | The account may not use one of the filters it passed. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/recent` { #op-get-instances-recent }

**List Recent Locations**  
`operationId: getRecentLocations` · auth: auth cookie

Returns a list of recently visited locations.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LocationID`](schemas/j-l.md#schema-locationid)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/s/{shortName}` { #op-get-instances-s-shortname }

**Get Instance By Short Name**  
`operationId: getInstanceByShortName` · auth: auth cookie · ✅ **capture-confirmed**

Returns an instance. Please read [Instances Tutorial](https://vrchatapi.github.io/tutorials/instances/) for more information on Instances.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `shortName` | string | ✓ | Must be a valid instance short name. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/instances/{worldId}:{instanceId}` { #op-delete-instances-worldid-instanceid }

**Close Instance**  
`operationId: closeInstance` · auth: auth cookie

Close an instance or update the closedAt time when it will be closed. You can only close an instance if the ownerId is yourself or if the instance owner is a group and you have the `group-instance-manage` permission.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `hardClose` | boolean |  | Whether to hard close the instance. Defaults to false. |
| `closedAt` | string (date-time) |  | The time after which users won't be allowed to join the instances. If omitted, the instance will be closed immediately. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to not being allowed to close an instance | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/{worldId}:{instanceId}` { #op-get-instances-worldid-instanceid }

**Get Instance**  
`operationId: getInstance` · auth: None *or* auth cookie · ✅ **capture-confirmed**

Returns an instance. Please read [Instances Tutorial](https://vrchatapi.github.io/tutorials/instances/) for more information on Instances. If an invalid instanceId is provided, this endpoint will simply return "null"!

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/instances/{worldId}:{instanceId}` { #op-put-instances-worldid-instanceid }

**Update Instance**  
`operationId: updateInstance` · auth: auth cookie

Set or remove the calendar event linked to a group instance. Updating a group instance requires both the `group-instance-manage` and `group-instance-calendar-link` permissions. The event must begin within the next six hours or have ended within the previous six hours.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Request body* (`application/json`) (required) — [`UpdateInstanceRequest`](schemas/s-u.md#schema-updateinstancerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `calendarEntryId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) \| null |  | Calendar event to link to the instance. Send null to remove the current link. |
| `displayName` | string |  | The name shown for the instance. `null` is refused; an empty string sets it to `""`. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Instance`](schemas/g-i.md#schema-instance) |
| `400` | Error response when an instance's calendar event link cannot be updated | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when the caller lacks permission to manage the instance or its calendar link | [`Error`](schemas/d-f.md#schema-error) |
| `404` | Error response when the instance does not exist or the requested calendar event belongs to another group | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/instances/{worldId}:{instanceId}/announce` { #op-post-instances-worldid-instanceid-announce }

**Create Instance Announcement**  
`operationId: createInstanceAnnouncement` · auth: auth cookie

Sends an announcement to a group instance. The caller must be present in the instance.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Request body* (`application/json`) (required) — [`CreateInstanceAnnouncementRequest`](schemas/a-c.md#schema-createinstanceannouncementrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | string |  |  |
| `imageVersion` | integer |  |  |
| `message` | string | ✓ |  |
| `title` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The announcement was sent. | [`Unknown`](schemas/s-u.md#schema-unknown) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when an announcement cannot be sent to the instance | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/instances/{worldId}:{instanceId}/shortName` { #op-get-instances-worldid-instanceid-shortname }

**Get Instance Short Name**  
`operationId: getShortName` · auth: None *or* auth cookie · ✅ **capture-confirmed**

Returns an instance short name.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `worldId` | [`WorldID`](schemas/v-z.md#schema-worldid) | ✓ | Must be a valid world ID. |
| `instanceId` | [`InstanceID`](schemas/g-i.md#schema-instanceid) | ✓ | Must be a valid instance ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns an instance secureName and/or shortName. | [`InstanceShortNameResponse`](schemas/g-i.md#schema-instanceshortnameresponse) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
