# Miscellaneous

Miscellaneous endpoints that do not fit into any other category.

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth/permissions` { #op-get-auth-permissions }

**Get Assigned Permissions**  
`operationId: getAssignedPermissions` · auth: auth cookie

Returns a list of all permissions currently granted by the user. Permissions are assigned e.g. by subscribing to VRC+.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Permission`](schemas/p-r.md#schema-permission)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/beta/{betaName}` { #op-get-beta-betaname }

**Get Beta Program**  
`operationId: getBeta` · auth: None (public)

Get a beta program and the fields a registration must supply.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `betaName` | string | ✓ | The name of a beta program. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Beta`](schemas/a-c.md#schema-beta) |
| `404` | No beta program goes by that name. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/beta/{betaName}/register` { #op-get-beta-betaname-register }

**Get Beta Registration**  
`operationId: getBetaRegistration` · auth: auth cookie

Get the currently authenticated user's registration for a beta program.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `betaName` | string | ✓ | The name of a beta program. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The caller has no registration for this beta program. | object |

---
### <span class="http-method http-get">GET</span> `/config` { #op-get-config }

**Fetch API Config**  
`operationId: getConfig` · auth: None (public) · ✅ **capture-confirmed**

API config contains configuration that the clients needs to work properly. Currently the most important value here is `clientApiKey` which is used for all other API endpoints.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`APIConfig`](schemas/a-c.md#schema-apiconfig) |

---
### <span class="http-method http-get">GET</span> `/css/app.css` { #op-get-css-app-css }

**Download CSS**  
`operationId: getCSS` · auth: None (public)

Fetches the CSS code to the frontend React website.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `variant` | [`FrontendVariant`](schemas/d-f.md#schema-frontendvariant) |  | Specifies which `variant` of the site. Public is the end-user site, while `internal` is the staff-only site with special pages for moderation and management. |
| `branch` | string |  | Specifies which git branch the site should load frontend source code from. — default `main` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | **Note:** VRChat uses 302 Redirect to Cloudfront. The implementing library **must** support and follow redirects natively. | string |
| `400` | Error response when trying to download non-public and non-main JavaScript or CSS without Admin Credentials. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | A variant other than the default needs a session. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Only an admin may fetch a variant other than the public one. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/frontend/branches` { #op-get-frontend-branches }

**List Frontend Branches**  
`operationId: getFrontendBranches` · auth: auth cookie

List the frontend branches the currently authenticated user may switch to.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the frontend branches available to the caller. | [`Unknown`](schemas/s-u.md#schema-unknown)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/health` { #op-get-health }

**Check API Health**  
`operationId: getHealth` · auth: None (public) · **DEPRECATED**

Gets the overall health status, the server name, and the current build version tag of the API. VRChat has restricted this endpoint, which now always returns 401 Unauthorized.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`APIHealth`](schemas/a-c.md#schema-apihealth) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/infoPush` { #op-get-infopush }

**Show Information Notices**  
`operationId: getInfoPush` · auth: auth cookie

IPS (Info Push System) is a system for VRChat to push out dynamic information to the client. This is primarily used by the Quick-Menu info banners, but can also be used to e.g. alert you to update your game to the latest version.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `require` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ | Filter by tags. An entry needs all of them. |
| `include` | [`InfoPushIncludeTag`](schemas/g-i.md#schema-infopushincludetag)[] | ✓ | Filter by tags. An entry needs at least one of them. |
| `discover` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InfoPush`](schemas/g-i.md#schema-infopush)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/infoPush/{entryId}/content` { #op-get-infopush-entryid-content }

**Get Content Shelf Results**  
`operationId: getInfoPushContent` · auth: auth cookie

Runs the `contentSource` of a `ContentShelf` entry and returns its results. It runs the source's own `params`, including filters the account may not pass to the source's endpoint directly.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `entryId` | string | ✓ | The ID of a `ContentShelf` entry. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of results to return. Only a content source with `pagination` pages. |
| `nextCursor` | string |  | The `nextCursor` of the previous page. Only a content source with `pagination` pages. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The results of a content shelf. | [`InfoPushContent`](schemas/g-i.md#schema-infopushcontent) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | No content shelf has that ID. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/js/app.js` { #op-get-js-app-js }

**Download JavaScript**  
`operationId: getJavaScript` · auth: None (public)

Fetches the JavaScript code to the frontend React website.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `variant` | [`FrontendVariant`](schemas/d-f.md#schema-frontendvariant) |  | Specifies which `variant` of the site. Public is the end-user site, while `internal` is the staff-only site with special pages for moderation and management. |
| `branch` | string |  | Specifies which git branch the site should load frontend source code from. — default `main` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | **Note:** VRChat uses 302 Redirect to Cloudfront. The implementing library **must** support and follow redirects natively. | string |
| `400` | Error response when trying to download non-public and non-main JavaScript or CSS without Admin Credentials. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | A variant other than the default needs a session. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Only an admin may fetch a variant other than the public one. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/permissions/{permissionId}` { #op-get-permissions-permissionid }

**Get Permission**  
`operationId: getPermission` · auth: auth cookie

Returns a single permission. This endpoint is pretty useless, as it returns the exact same information as `/auth/permissions`.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `permissionId` | [`PermissionID`](schemas/p-r.md#schema-permissionid) | ✓ | Must be a valid permission ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Permission`](schemas/p-r.md#schema-permission) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/time` { #op-get-time }

**Current System Time**  
`operationId: getSystemTime` · auth: None (public) · ✅ **capture-confirmed**

Returns the current time of the API server. **NOTE:** The response type is not a JSON object, but a simple JSON string.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | string (date-time) |

---
### <span class="http-method http-get">GET</span> `/visits` { #op-get-visits }

**Current Online Users**  
`operationId: getCurrentOnlineUsers` · auth: None (public)

Returns the current number of online users. **NOTE:** The response type is not a JSON object, but a simple JSON integer.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | integer |

---
