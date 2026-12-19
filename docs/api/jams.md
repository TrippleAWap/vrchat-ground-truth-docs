# Jams

Jams Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/jams` { #op-get-jams }

**Show jams list**  
`operationId: getJams` · auth: auth cookie

Lists World Jams or Avatar Jams, both currently running and ones that have ended. `isActive` is used to select only active or already ended jams. `type` is used to select only world or avatar jams, and can only take `world` or `avatar`. ``

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `type` | string |  | Only show jams of this type (`avatar` or `world`). |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Jam`](schemas/j-l.md#schema-jam)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/jams/{jamId}` { #op-get-jams-jamid }

**Show jam information**  
`operationId: getJam` · auth: auth cookie

Returns a jam.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `jamId` | [`JamID`](schemas/j-l.md#schema-jamid) | ✓ | Must be a valid jam ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Jam`](schemas/j-l.md#schema-jam) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/jams/{jamId}/submissions` { #op-get-jams-jamid-submissions }

**Show jam submissions**  
`operationId: getJamSubmissions` · auth: auth cookie

Returns all submissions of a jam. Can filter by contentId (for world or avatar jams) or submitterId (for a participant).

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `jamId` | [`JamID`](schemas/j-l.md#schema-jamid) | ✓ | Must be a valid jam ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `contentId` | string |  | Filter for particular content submitted, e.g., a groupId, userId, avatarId, etc. |
| `submitterId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`JamSubmission`](schemas/j-l.md#schema-jamsubmission)[] |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/jams/{jamId}/submissions` { #op-post-jams-jamid-submissions }

**Submit Jam Content**  
`operationId: submitJamContent` · auth: auth cookie

Submits content to a jam. The content must have been uploaded by the submitter, and both the content upload and jam submission must be made within the jam's designated times.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `jamId` | [`JamID`](schemas/j-l.md#schema-jamid) | ✓ | Must be a valid jam ID. |

*Request body* (`application/json`) — [`CreateJamSubmissionRequest`](schemas/a-c.md#schema-createjamsubmissionrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentId` | string | ✓ | The id of the uploaded content (e.g., avatar, world) being submitted. |
| `description` | string | ✓ | A description of the content being submitted. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`JamSubmission`](schemas/j-l.md#schema-jamsubmission) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/jams/{jamId}/submissions/{jamSubmissionId}` { #op-delete-jams-jamid-submissions-jamsubmissionid }

**Delete Jam Submission**  
`operationId: deleteJamSubmission` · auth: auth cookie

Withdraws a content submission from a jam.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `jamId` | [`JamID`](schemas/j-l.md#schema-jamid) | ✓ | Must be a valid jam ID. |
| `jamSubmissionId` | [`JamSubmissionID`](schemas/j-l.md#schema-jamsubmissionid) | ✓ | Must be a valid jam submission ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Success`](schemas/s-u.md#schema-success) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
