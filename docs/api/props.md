# Props

Props are interactable items users can spawn into instances.

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/props` { #op-get-props }

**List Props**  
`operationId: listProps` · auth: auth cookie

Returns a list Prop objects.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `authorId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Prop`](schemas/p-r.md#schema-prop)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/props` { #op-post-props }

**Create Prop**  
`operationId: createProp` · auth: auth cookie

Create a Prop and return the new Prop object.

*Request body* (`application/json`) (required) — [`CreatePropRequest`](schemas/a-c.md#schema-createproprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer | ✓ |  |
| `description` | string | ✓ |  |
| `id` | [`PropID`](schemas/p-r.md#schema-propid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) | ✓ |  |
| `propSignature` | string |  |  |
| `spawnType` | [`PropSpawnType`](schemas/p-r.md#schema-propspawntype) | ✓ |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ |  |
| `unityVersion` | string | ✓ |  |
| `worldPlacementMask` | [`PropPlacementMask`](schemas/p-r.md#schema-propplacementmask) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Prop`](schemas/p-r.md#schema-prop) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/props/{propId}` { #op-delete-props-propid }

**Delete Prop**  
`operationId: deleteProp` · auth: auth cookie

Delete a Prop.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `propId` | [`PropID`](schemas/p-r.md#schema-propid) | ✓ | Prop ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The Prop is successfully deleted. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/props/{propId}` { #op-get-props-propid }

**Get Prop**  
`operationId: getProp` · auth: auth cookie

Returns a Prop object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `propId` | [`PropID`](schemas/p-r.md#schema-propid) | ✓ | Prop ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Prop`](schemas/p-r.md#schema-prop) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/props/{propId}` { #op-put-props-propid }

**Update Prop**  
`operationId: updateProp` · auth: auth cookie

Updates a Prop and returns the updated Prop object. When updating the asset bundle, all of `name`, `assetUrl`, `platform`, `unityVersion`, `assetVersion`, `spawnType`, and `worldPlacementMask` must be present, as well as `propSignature` if this value is not blank.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `propId` | [`PropID`](schemas/p-r.md#schema-propid) | ✓ | Prop ID. |

*Request body* (`application/json`) (required) — [`UpdatePropRequest`](schemas/s-u.md#schema-updateproprequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `assetVersion` | integer |  |  |
| `description` | string |  |  |
| `imageUrl` | string |  |  |
| `name` | string |  |  |
| `platform` | [`Platform`](schemas/p-r.md#schema-platform) |  |  |
| `propSignature` | string |  |  |
| `spawnType` | [`PropSpawnType`](schemas/p-r.md#schema-propspawntype) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `unityVersion` | string |  |  |
| `worldPlacementMask` | [`PropPlacementMask`](schemas/p-r.md#schema-propplacementmask) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Prop`](schemas/p-r.md#schema-prop) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
