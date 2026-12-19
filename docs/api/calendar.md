# Calendar

Calendar docs here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/calendar` { #op-get-calendar }

**List calendar events**  
`operationId: getCalendarEvents` · auth: auth cookie

Get a list of a user's calendar events for the month in ?date

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `date` | string (date-time) |  | The month to search in. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedCalendarEventList`](schemas/p-r.md#schema-paginatedcalendareventlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/discover` { #op-get-calendar-discover }

**Discover calendar events**  
`operationId: discoverCalendarEvents` · auth: None *or* auth cookie

Get a list of calendar events Initially, call without a `nextCursor` parameter For every successive call, use the `nextCursor` property returned in the previous call & the `number` of entries desired for this call The `nextCursor` internally keeps track of the `offset` of the results, the initial request parameters, and accounts for discrepancies that might arise from time elapsed between calls

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `scope` | [`CalendarEventDiscoveryScope`](schemas/a-c.md#schema-calendareventdiscoveryscope) |  | Scope for calendar event discovery. |
| `categories` | string |  | Filter for calendar event discovery. |
| `tags` | string |  | Filter for calendar event discovery. |
| `featuredResults` | [`CalendarEventDiscoveryInclusion`](schemas/a-c.md#schema-calendareventdiscoveryinclusion) |  | Filter for calendar event discovery. |
| `nonFeaturedResults` | [`CalendarEventDiscoveryInclusion`](schemas/a-c.md#schema-calendareventdiscoveryinclusion) |  | Filter for calendar event discovery. |
| `personalizedResults` | [`CalendarEventDiscoveryInclusion`](schemas/a-c.md#schema-calendareventdiscoveryinclusion) |  | Filter for calendar event discovery. |
| `minimumInterestCount` | integer |  | Filter for calendar event discovery. |
| `minimumRemainingMinutes` | integer |  | Filter for calendar event discovery. |
| `upcomingOffsetMinutes` | integer |  | Filter for calendar event discovery. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `nextCursor` | string |  | Cursor returned from previous calendar discovery queries (see nextCursor property of the schema CalendarEventDiscovery). |
| `requireLinkedInstance` | boolean |  |  |
| `upcomingSort` | [`CalendarEventDiscoverySort`](schemas/a-c.md#schema-calendareventdiscoverysort) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEventDiscovery`](schemas/a-c.md#schema-calendareventdiscovery) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/featured` { #op-get-calendar-featured }

**List featured calendar events**  
`operationId: getFeaturedCalendarEvents` · auth: None *or* auth cookie

Get a list of a featured calendar events for the month in ?date

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `date` | string (date-time) |  | The month to search in. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedCalendarEventList`](schemas/p-r.md#schema-paginatedcalendareventlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/following` { #op-get-calendar-following }

**List followed calendar events**  
`operationId: getFollowedCalendarEvents` · auth: auth cookie

Get a list of a followed calendar events for the month in ?date

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `date` | string (date-time) |  | The month to search in. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedCalendarEventList`](schemas/p-r.md#schema-paginatedcalendareventlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/search` { #op-get-calendar-search }

**Search for calendar events**  
`operationId: searchCalendarEvents` · auth: auth cookie

Get a list of calendar events by search terms

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `searchTerm` | string | ✓ | Search term for calendar events. |
| `utcOffset` | integer |  | The offset from UTC in hours of the client or authenticated user. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `isInternalVariant` | boolean |  | Not quite sure what this actually does (exists on the website but doesn't seem to be used) |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedCalendarEventList`](schemas/p-r.md#schema-paginatedcalendareventlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/{groupId}` { #op-get-calendar-groupid }

**List a group's calendar events**  
`operationId: getGroupCalendarEvents` · auth: auth cookie

Get a list of a group's calendar events

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `date` | string (date-time) |  | The month to search in. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `limit` | integer |  | The maximum number of entries to get. |
| `after` | string (date-time) |  | Only return events starting after this date. |
| `sort` | string |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`PaginatedCalendarEventList`](schemas/p-r.md#schema-paginatedcalendareventlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/calendar/{groupId}/event` { #op-post-calendar-groupid-event }

**Create a calendar event**  
`operationId: createGroupCalendarEvent` · auth: auth cookie

Creates an event for a group on the calendar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Request body* (`application/json`) (required) — [`CreateCalendarEventRequest`](schemas/a-c.md#schema-createcalendareventrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`CalendarEventAccess`](schemas/a-c.md#schema-calendareventaccess) | ✓ |  |
| `category` | [`CalendarEventCategory`](schemas/a-c.md#schema-calendareventcategory) | ✓ |  |
| `closeInstanceAfterEndMinutes` | integer |  |  |
| `description` | string | ✓ |  |
| `endsAt` | string (date-time) | ✓ | Time the event ends at |
| `featured` | boolean |  | default `False` |
| `guestEarlyJoinMinutes` | integer |  |  |
| `hostEarlyJoinMinutes` | integer |  |  |
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `isDraft` | boolean |  | default `True` |
| `languages` | [`LanguageCode`](schemas/j-l.md#schema-languagecode)[] |  |  |
| `occurrenceKind` | [`CalendarEventOccurrenceKind`](schemas/a-c.md#schema-calendareventoccurrencekind) |  |  |
| `parentId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) |  |  |
| `platforms` | [`CalendarEventPlatform`](schemas/a-c.md#schema-calendareventplatform)[] |  |  |
| `recurrence` | [`CalendarEventRecurrence`](schemas/a-c.md#schema-calendareventrecurrence) |  |  |
| `roleIds` | [`GroupRoleID`](schemas/g-i.md#schema-grouproleid)[] |  |  |
| `sendCreationNotification` | boolean | ✓ | Send notification to group members. |
| `startsAt` | string (date-time) | ✓ | Time the event starts at |
| `tags` | string[] |  |  |
| `title` | string | ✓ | Event title |
| `usesInstanceOverflow` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEvent`](schemas/a-c.md#schema-calendarevent) |
| `400` | Error response due to an invalid or illegal calendar request. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to an invalid or illegal calendar request. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/{groupId}/next` { #op-get-calendar-groupid-next }

**Get next calendar event**  
`operationId: getGroupNextCalendarEvent` · auth: auth cookie

Return the closest future calendar event scheduled for a group. A group with no future scheduled events answers 404.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEvent`](schemas/a-c.md#schema-calendarevent) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/calendar/{groupId}/{calendarId}` { #op-delete-calendar-groupid-calendarid }

**Delete a calendar event**  
`operationId: deleteGroupCalendarEvent` · auth: auth cookie

Delete a group calendar event

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `calendarId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) | ✓ | Must be a valid calendar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/{groupId}/{calendarId}` { #op-get-calendar-groupid-calendarid }

**Get a calendar event**  
`operationId: getGroupCalendarEvent` · auth: auth cookie

Get a group calendar event

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `calendarId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) | ✓ | Must be a valid calendar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEvent`](schemas/a-c.md#schema-calendarevent) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/calendar/{groupId}/{calendarId}.ics` { #op-get-calendar-groupid-calendarid-ics }

**Download calendar event as ICS**  
`operationId: getGroupCalendarEventICS` · auth: auth cookie

Returns the specified calendar in iCalendar (ICS) format.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `calendarId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) | ✓ | Must be a valid calendar ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | iCalendar file download | string (binary) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/calendar/{groupId}/{calendarId}/event` { #op-put-calendar-groupid-calendarid-event }

**Update a calendar event**  
`operationId: updateGroupCalendarEvent` · auth: auth cookie

Updates an event for a group on the calendar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `calendarId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) | ✓ | Must be a valid calendar ID. |

*Request body* (`application/json`) (required) — [`UpdateCalendarEventRequest`](schemas/s-u.md#schema-updatecalendareventrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `category` | string |  |  |
| `closeInstanceAfterEndMinutes` | integer |  |  |
| `description` | string |  |  |
| `endsAt` | string (date-time) |  | Time the vent starts at |
| `featured` | boolean |  |  |
| `guestEarlyJoinMinutes` | integer |  |  |
| `hostEarlyJoinMinutes` | integer |  |  |
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `isDraft` | boolean |  |  |
| `languages` | string[] |  |  |
| `parentId` | string |  |  |
| `platforms` | string[] |  |  |
| `recurrence` | [`CalendarEventRecurrence`](schemas/a-c.md#schema-calendareventrecurrence) |  |  |
| `roleIds` | string[] |  |  |
| `sendCreationNotification` | boolean |  | Send notification to group members. — default `False` |
| `startsAt` | string (date-time) |  | Time the vent starts at |
| `tags` | string[] |  |  |
| `title` | string |  | Event title |
| `usesInstanceOverflow` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEvent`](schemas/a-c.md#schema-calendarevent) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/calendar/{groupId}/{calendarId}/follow` { #op-post-calendar-groupid-calendarid-follow }

**Follow a calendar event**  
`operationId: followGroupCalendarEvent` · auth: auth cookie

Follow or unfollow an event on a group's calendar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) | ✓ | Must be a valid group ID. |
| `calendarId` | [`CalendarID`](schemas/a-c.md#schema-calendarid) | ✓ | Must be a valid calendar ID. |

*Request body* (`application/json`) (required) — [`FollowCalendarEventRequest`](schemas/d-f.md#schema-followcalendareventrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isFollowing` | boolean | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`CalendarEvent`](schemas/a-c.md#schema-calendarevent) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
