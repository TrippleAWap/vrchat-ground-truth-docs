# Files

Files Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/adminassetbundles/{adminAssetBundleId}` { #op-get-adminassetbundles-adminassetbundleid }

**Get AdminAssetBundle**  
`operationId: getAdminAssetBundle` · auth: auth cookie

Returns an AdminAssetBundle

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `adminAssetBundleId` | string | ✓ | Must be a valid admin asset bundle ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`AdminAssetBundle`](schemas/a-c.md#schema-adminassetbundle) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/agreement` { #op-get-agreement }

**Get Content Agreement Status**  
`operationId: getContentAgreementStatus` · auth: auth cookie

Returns the agreement status of the currently authenticated user for the given agreementCode, contentId, and version.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `agreementCode` | [`AgreementCode`](schemas/a-c.md#schema-agreementcode) | ✓ | The type of agreement (currently content.copyright.owned) |
| `contentId` | string | ✓ | The id of the content being uploaded, such as a WorldID, AvatarID, or PropID |
| `version` | integer | ✓ | The version of the agreement (currently 1) |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`AgreementStatus`](schemas/a-c.md#schema-agreementstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/agreement` { #op-post-agreement }

**Submit Content Agreement**  
`operationId: submitContentAgreement` · auth: auth cookie

Returns the agreement of the currently authenticated user for the given agreementCode, contentId, and version.

*Request body* (`application/json`) — [`AgreementRequest`](schemas/a-c.md#schema-agreementrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreementCode` | [`AgreementCode`](schemas/a-c.md#schema-agreementcode) | ✓ |  |
| `agreementFulltext` | string | ✓ | The full text of the agreement (currently `By clicking OK, I certify that I have the necessary rights to upload this content and that it will not infringe on any third-party legal or intellectual property rights.`). |
| `contentId` | string | ✓ | The id of the content being uploaded, such as a WorldID, AvatarID, or PropID. |
| `version` | integer | ✓ | The version of the agreement (currently `1`). |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Agreement`](schemas/a-c.md#schema-agreement) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/analysis/{fileId}/{versionId}` { #op-get-analysis-fileid-versionid }

**Get File Version Analysis**  
`operationId: getFileAnalysis` · auth: auth cookie

Get the performance analysis for the uploaded assets of an avatar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FileAnalysis`](schemas/d-f.md#schema-fileanalysis) |
| `202` | Error response when requesting file Analysis that is not yet available. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/analysis/{fileId}/{versionId}/security` { #op-get-analysis-fileid-versionid-security }

**Get File Version Analysis Security**  
`operationId: getFileAnalysisSecurity` · auth: auth cookie

Get the security performance analysis for the uploaded assets of an avatar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FileAnalysis`](schemas/d-f.md#schema-fileanalysis) |
| `202` | Error response when requesting file Analysis that is not yet available. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/analysis/{fileId}/{versionId}/standard` { #op-get-analysis-fileid-versionid-standard }

**Get File Version Analysis Standard**  
`operationId: getFileAnalysisStandard` · auth: auth cookie

Get the standard performance analysis for the uploaded assets of an avatar

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`FileAnalysis`](schemas/d-f.md#schema-fileanalysis) |
| `202` | Error response when requesting file Analysis that is not yet available. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/assetReview/{assetReviewId}/notes` { #op-put-assetreview-assetreviewid-notes }

**Update Asset Review Notes**  
`operationId: updateAssetReviewNotes` · auth: auth cookie

Update notes regarding an asset review.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `assetReviewId` | string | ✓ | Must be an valid asset review ID. |

*Request body* (`application/json`) — [`UpdateAssetReviewNotesRequest`](schemas/s-u.md#schema-updateassetreviewnotesrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `reviewNotes` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | The asset review notes are submitted. | — |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/file` { #op-post-file }

**Create File**  
`operationId: createFile` · auth: auth cookie

Creates a new File object

*Request body* (`application/json`) — [`CreateFileRequest`](schemas/a-c.md#schema-createfilerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `extension` | string | ✓ |  |
| `mimeType` | [`CreateFileRequestMIMEType`](schemas/a-c.md#schema-createfilerequestmimetype) | ✓ |  |
| `name` | string | ✓ |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/file/image` { #op-post-file-image }

**Upload gallery image, icon, emoji or sticker**  
`operationId: uploadImage` · auth: auth cookie

Upload an image, which can be an icon, gallery image, sticker or emoji

*Request body* (`multipart/form-data`) — [`UploadImageRequest`](schemas/s-u.md#schema-uploadimagerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `animationStyle` | [`ImageAnimationStyle`](schemas/g-i.md#schema-imageanimationstyle) |  |  |
| `file` | string (binary) | ✓ | The binary blob of the png file. |
| `frames` | integer |  | Required for animated images. Total number of frames of the spritesheet to be animated. |
| `framesOverTime` | integer |  | Required for animated images. Animation frames per second. |
| `loopStyle` | [`ImageLoopStyle`](schemas/g-i.md#schema-imageloopstyle) |  |  |
| `maskTag` | [`ImageMask`](schemas/g-i.md#schema-imagemask) |  |  |
| `tag` | [`ImagePurpose`](schemas/g-i.md#schema-imagepurpose) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/file/{fileId}` { #op-delete-file-fileid }

**Delete File**  
`operationId: deleteFile` · auth: auth cookie

Deletes a File object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/file/{fileId}` { #op-get-file-fileid }

**Show File**  
`operationId: getFile` · auth: auth cookie · ✅ **capture-confirmed**

Shows general information about the "File" object. Each File can have several "Version"'s, and each Version can have multiple real files or "Data" blobs.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/file/{fileId}` { #op-post-file-fileid }

**Create File Version**  
`operationId: createFileVersion` · auth: auth cookie

Creates a new FileVersion. Once a Version has been created, proceed to the `/file/{fileId}/{versionId}/file/start` endpoint to start a file upload.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |

*Request body* (`application/json`) — [`CreateFileVersionRequest`](schemas/a-c.md#schema-createfileversionrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileMd5` | string |  |  |
| `fileSizeInBytes` | integer |  |  |
| `signatureMd5` | string | ✓ |  |
| `signatureSizeInBytes` | integer | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/file/{fileId}/{versionId}` { #op-delete-file-fileid-versionid }

**Delete File Version**  
`operationId: deleteFileVersion` · auth: auth cookie

Delete a specific version of a file. You can only delete the latest version.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `400` | Error response when trying to delete the initial version of a file. Delete the main File object instead. | [`Error`](schemas/d-f.md#schema-error) |
| `500` | Error response when trying to delete any version of a file that is not the last one. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/file/{fileId}/{versionId}` { #op-get-file-fileid-versionid }

**Download File Version**  
`operationId: downloadFileVersion` · auth: auth cookie · ✅ **capture-confirmed**

Downloads the file with the provided version number. **Version Note:** Version 0 is always when the file was created. The real data is usually always located in version 1 and up. **Extension Note:** Files are not guaranteed to have a file extensions. UnityPackage files tends to have it, images through this endpoint do not. You are responsible for appending file extension from the `extension` field when necessary.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Raw file | string (binary) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/file/{fileId}/{versionId}/{fileType}/finish` { #op-put-file-fileid-versionid-filetype-finish }

**Finish FileData Upload**  
`operationId: finishFileDataUpload` · auth: auth cookie

Finish an upload of a FileData. This will mark it as "complete". After uploading the `file` for Avatars and Worlds you then have to upload a `signature` file.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |
| `fileType` | [`FileDataType`](schemas/d-f.md#schema-filedatatype) | ✓ | Type of file. |

*Request body* (`application/json`) — [`FinishFileDataUploadRequest`](schemas/d-f.md#schema-finishfiledatauploadrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `etags` | string[] |  | Array of ETags uploaded. |
| `maxParts` | string | ✓ | Always a zero in string form, despite how many parts uploaded. — default `0` — **deprecated** |
| `nextPartNumber` | string | ✓ | Always a zero in string form, despite how many parts uploaded. — default `0` — **deprecated** |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/file/{fileId}/{versionId}/{fileType}/start` { #op-put-file-fileid-versionid-filetype-start }

**Start FileData Upload**  
`operationId: startFileDataUpload` · auth: auth cookie

Starts an upload of a specific FilePart. This endpoint will return an AWS URL which you can PUT data to. You need to call this and receive a new AWS API URL for each `partNumber`. Please see AWS's REST documentation on "PUT Object to S3" on how to upload. Once all parts has been uploaded, proceed to `/finish` endpoint. **Note:** `nextPartNumber` seems like it is always ignored. Despite it returning 0, first partNumber is always 1.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |
| `fileType` | [`FileDataType`](schemas/d-f.md#schema-filedatatype) | ✓ | Type of file. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `partNumber` | integer |  | The part number to start uploading. If not provided, the first part will be started. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | See [AWS REST docs - PUT Object](https://docs.aws.amazon.com/AmazonS3/latest/API/API_PutObject.html) | [`FileUploadURL`](schemas/d-f.md#schema-fileuploadurl) |
| `400` | Error response when trying to start an upload against a FileVersion that is already marked as `complete`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/file/{fileId}/{versionId}/{fileType}/status` { #op-get-file-fileid-versionid-filetype-status }

**Check FileData Upload Status**  
`operationId: getFileDataUploadStatus` · auth: auth cookie

Retrieves the upload status for file upload. Can currently only be accessed when `status` is `waiting`. Trying to access it on a file version already uploaded currently times out.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ | Must be a valid file ID. |
| `versionId` | integer | ✓ | Version ID of the asset. |
| `fileType` | [`FileDataType`](schemas/d-f.md#schema-filedatatype) | ✓ | Type of file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Current FileVersion upload status. Contains the uploadId needed for uploading, as well as the already uploaded parts. | [`FileVersionUploadStatus`](schemas/d-f.md#schema-fileversionuploadstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/files` { #op-get-files }

**List Files**  
`operationId: getFiles` · auth: auth cookie

Returns a list of files

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `tag` | string |  | Tag, for example "icon" or "gallery", not included by default. |
| `userId` | string |  | UserID, will always generate a 500 permission error. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/files/order` { #op-put-files-order }

**Set Group Gallery File Order**  
`operationId: setGroupGalleryFileOrder` · auth: auth cookie

Set the order of the files in a group gallery

*Request body* (`application/json`) — [`GroupGalleryFileOrderRequest`](schemas/g-i.md#schema-groupgalleryfileorderrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `galleryId` | [`GroupGalleryID`](schemas/g-i.md#schema-groupgalleryid) | ✓ |  |
| `ids` | [`FileID`](schemas/d-f.md#schema-fileid)[] | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`GroupGalleryFileOrder`](schemas/g-i.md#schema-groupgalleryfileorder) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `404` | The requested resource does not exist. The message varies by resource and by route, and only some name the id. Worlds sometimes answer `model <worldId> not found` instead of `World <worldId> not found`. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/gallery` { #op-post-gallery }

**Upload gallery image**  
`operationId: uploadGalleryImage` · auth: auth cookie

Upload a gallery image

*Request body* (`multipart/form-data`) — [`UploadGalleryImageRequest`](schemas/s-u.md#schema-uploadgalleryimagerequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/icon` { #op-post-icon }

**Upload icon**  
`operationId: uploadIcon` · auth: auth cookie

Upload an icon

*Request body* (`multipart/form-data`) — [`UploadIconRequest`](schemas/s-u.md#schema-uploadiconrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `file` | string (binary) | ✓ | The binary blob of the png file. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`File`](schemas/d-f.md#schema-file) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
