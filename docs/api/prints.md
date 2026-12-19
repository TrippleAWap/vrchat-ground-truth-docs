# Prints

Prints are a way to print photos directly from the VRChat camera.

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-post">POST</span> `/prints` { #op-post-prints }

**Upload Print**  
`operationId: uploadPrint` · auth: auth cookie

Uploads and creates a print.

*Request body* (`multipart/form-data`) — [`UploadPrintRequest`](schemas/s-u.md#schema-uploadprintrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `image` | string (binary) | ✓ | The binary blob of the png file. |
| `note` | string |  | The caption for the image. |
| `timestamp` | string (date-time) | ✓ | The time the image was captured. |
| `worldId` | string |  | The id of the world in which the image was captured. |
| `worldName` | string |  | The name of the world in which the image was captured. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Print`](schemas/p-r.md#schema-print) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/prints/user/{userId}` { #op-get-prints-user-userid }

**Get Own Prints**  
`operationId: getUserPrints` · auth: auth cookie

Returns a list of all prints of the user. User id has to be your own userId, as you can't request other user's prints.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of prints to return. |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Print`](schemas/p-r.md#schema-print)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when trying to request another user's prints. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/prints/{printId}` { #op-delete-prints-printid }

**Delete Print**  
`operationId: deletePrint` · auth: auth cookie

Returns a print.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `printId` | [`PrintID`](schemas/p-r.md#schema-printid) | ✓ | Print ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Empty response if successful | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/prints/{printId}` { #op-get-prints-printid }

**Get Print**  
`operationId: getPrint` · auth: auth cookie

Returns a print.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `printId` | [`PrintID`](schemas/p-r.md#schema-printid) | ✓ | Print ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Print`](schemas/p-r.md#schema-print) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/prints/{printId}` { #op-post-prints-printid }

**Edit Print**  
`operationId: editPrint` · auth: auth cookie

Edits a print.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `printId` | [`PrintID`](schemas/p-r.md#schema-printid) | ✓ | Print ID. |

*Request body* (`multipart/form-data`) — [`EditPrintRequest`](schemas/d-f.md#schema-editprintrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `image` | string (binary) | ✓ | The binary blob of the png file. |
| `note` | string |  | The caption for the image. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Print`](schemas/p-r.md#schema-print) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
