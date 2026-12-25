# Remote content: URLs, video, images, strings and bundles

This page describes content that the client loads while it runs: videos, images and strings requested by worlds, and the asset bundles of worlds, avatars and props.
It covers the limits, error values, URL allowlists and the order of the steps.
The build is iOS 2026.4.1 (bundle 2026.4.10100, arm64 IL2CPP). For desktop, see [Desktop differences](desktop-differences.md).

**Evidence.** Fields, enum values and constants come from the decompile. Behaviour comes from disassembly, cited as `[disasm: Class.Method @0xRVA]`.
Many client classes have obfuscated names, so only the address is given for them.
`[doc]` marks a claim found only in the official documentation. `[uncertain]` marks an inference. `SPEC-GAP:` marks a known unknown.

## Limits at a glance

| Limit | Video | Image | String |
|---|---|---|---|
| Time between requests | 5 s | 5 s | 5 s |
| When too fast | fails with `RateLimited` | waits in a queue | waits in a queue |
| Queue length | none | 1000 | 1000 `[doc]` |
| Maximum size | `maximumResolution`, default 720 lines | 2048 × 2048, larger images are scaled down | 100 MiB (104,857,600 bytes) |
| HTTP redirects | handled by yt-dlp or the player | none | none |
| `Accept` header | | `image/*` | `*/*` |

Each 5 second limit is one timer for the whole client, not one per component.

Official pages: [video players](https://creators.vrchat.com/worlds/udon/video-players/), [image loading](https://creators.vrchat.com/worlds/udon/image-loading), [string loading](https://creators.vrchat.com/worlds/udon/string-loading).

## VRCUrl

`VRCUrl` wraps one string [decomp: VRCSDKBase/VRC/SDKBase/VRCUrl.cs].

| Member | Meaning |
|---|---|
| `url` | Serialized string. The older name `_url` is still accepted |
| `Empty` | Static empty URL |
| `Get()` | The string |
| `IsNullOrEmpty(VRCUrl)` | Static test |

Udon cannot build a `VRCUrl` from a string at runtime. A URL is either saved in the world, or typed by a player into a `VRCUrlInputField` and read with `GetUrl()` `[doc]` (<https://creators.vrchat.com/worlds/udon/external-urls>).
So a world cannot put player data into a request address `[uncertain: follows from the rule]`.

The client also has an internal URL constructor for selected worlds [decomp: Assembly-CSharp/VRC/SDK3/Internal/VRCUrlConstructor.cs]. Each method needs a world tag:

| Method | World tag |
|---|---|
| `GetUrl` | `admin_AllowInternal_UrlConstructor` |
| `GetAllowlistedUrl` | `admin_AllowInternal_AllowlistedUrlConstructor` |
| `GetYouTubeUrlFromId` | `admin_AllowInternal_YouTubeIdUrlConstructor` |

### Accepted schemes

The URL must be absolute and have a host. The accepted schemes are `http`, `https`, `rtsp`, `rtspt` and `rtmp` [disasm: @0x16E4CF0, set built @0x16E4EBC]. `http` and `https` are read from `System.Uri` constants.
A second entry point also accepts `file` [disasm: @0x16E4E54].
On Android, video needs HTTPS `[doc]`.

## Allowlists

### Where the lists come from

The lists come from the `/config` API response. See [the config schema](../protocol/vrchat-api.md).

| Config key | Purpose |
|---|---|
| `urlList` | Video hosts |
| `imageHostUrlList` | Image hosts |
| `stringHostUrlList` | String hosts |
| `whiteListedAssetUrls` | Hosts for asset bundles, checked by `VRC.Tools.IsAllowedUrl` [disasm: @0xE9F7EDC] |

`UrlAllowlistConfig.GetRemoteLists` joins the first three into one list and removes duplicates [disasm: @0xEB07E88]. In this build, a host trusted for one kind is therefore trusted for all three. The official docs describe three separate lists.

Each entry is turned into match rules:

| Entry | Rule |
|---|---|
| `example.com` | exact host `example.com` |
| `*.example.com` | exact host `example.com`, plus the wildcard `.example.com` |

The host is `Uri.DnsSafeHost`. It is checked against the exact set first, then against the wildcards [disasm: VRCUrl.IsAllowlistedUri @0xEC7CA9C]. A wildcard matches the end of the host `[uncertain: the stored form starts with a dot, the predicate was not read]`.

### Published domains

These are the documented defaults. The live values are in `/config`.

| Kind | Domains `[doc]` |
|---|---|
| Video | `vod-progressive.akamaized.net`, `*.facebook.com`, `*.fbcdn.net`, `*.googlevideo.com`, `*.hyperbeam.com`, `*.hyperbeam.dev`, `*.mixcloud.com`, `*.nicovideo.jp`, `soundcloud.com`, `*.sndcdn.com`, `*.topaz.chat`, `*.twitch.tv`, `*.ttvnw.net`, `*.twitchcdn.net`, `*.vrcdn.live`, `*.vrcdn.video`, `*.vrcdn.cloud`, `*.vimeo.com`, `*.youku.com`, `*.youtube.com`, `youtu.be` |
| Image | `*.disbridge.com`, `dl.dropbox.com`, `dl.dropboxusercontent.com`, `*.github.io`, `images4.imagebam.com`, `i.ibb.co`, `images2.imgbox.com`, `i.imgur.com`, `i.postimg.cc`, `i.redd.it`, `pbs.twimg.com`, `*.vrcdn.cloud`, `assets.vrchat.com`, `i.ytimg.com` |
| String | `*.disbridge.com`, `*.github.io`, `gist.githubusercontent.com`, `pastebin.com`, `*.vrcdn.cloud` |

### Allow Untrusted URLs

One function decides for all three kinds [disasm: @0x16E4514]. Its second argument is 0 for video, 1 for images and 2 for strings, as seen in the callers @0x1448EE0, @0x1709CF0 and @0x170B2E4.

| Setting | Situation | Result |
|---|---|---|
| Off | any | Allowed only if the host is on the allowlist |
| On | not in a room | Allowed |
| On | local test world | Allowed, with a warning in the log |
| On | public instance, image or string | Allowed |
| On | public instance, video | Allowed if the host is on the allowlist or in the world's own `urlList` |
| On | other instance types | Allowed |

"Public" means Public and Group Public instances `[doc]` (<https://creators.vrchat.com/worlds/udon/video-players/www-whitelist>).
The world's `urlList` is the "Video Player Allowed Domains" field on the website. It needs the exact host, and wildcards do not work [disasm: @0x16E4BFC].

Test vectors for the wildcard rules, with the config entry `*.example.com` (derived from the rules above, not captured):

| Host | On the allowlist |
|---|---|
| `example.com` | yes |
| `cdn.example.com` | yes |
| `badexample.com` | no |

## Video players

### Two backends

| | `VRCUnityVideoPlayer` | `VRCAVProVideoPlayer` |
|---|---|---|
| Engine | `UnityEngine.Video.VideoPlayer` | RenderHeads AVPro `MediaPlayer` |
| Live streams | no `[doc]` | yes `[doc]` |
| Works in the editor | direct files only `[doc]` | no `[doc]` |
| Output | render texture or material override | `VRCAVProVideoScreen` components |
| Sound | Unity audio sources | `VRCAVProVideoSpeaker` components |

Shared fields and defaults [decomp: VRCSDK3/VRC/SDK3/Video]:

| Field | Default | On |
|---|---|---|
| `videoURL` | | both |
| `autoPlay` | true | both |
| `loop` | true | both |
| `maximumResolution` | 720 | both |
| `renderMode` | `RenderTexture` 0, `MaterialOverride` 1 | Unity |
| `targetTexture`, `targetMaterialRenderer`, `targetMaterialProperty` | | Unity |
| `aspectRatio` | 2 | Unity |
| `targetAudioSources` | | Unity |
| `useLowLatency` | | AVPro |

| AVPro component | Fields |
|---|---|
| `VRCAVProVideoScreen` | `videoPlayer`, `materialIndex`, `textureProperty`, `useSharedMaterial` |
| `VRCAVProVideoSpeaker` | `videoPlayer`, `mode`: `StereoMix` 0, `MonoLeft` 1, `MonoRight` 2, `Three` 3 up to `Eight` 8 |

The Udon calls are `LoadURL`, `PlayURL`, `Play`, `Pause`, `Stop`, `GetTime`, `SetTime`, `GetDuration`, `IsPlaying`, `IsReady` and `Loop`.
The events are `OnVideoReady`, `OnVideoStart`, `OnVideoPlay`, `OnVideoPause`, `OnVideoEnd`, `OnVideoLoop` and `OnVideoError`.
The players do not sync by themselves. A world syncs the URL and time through [Udon](udon-runtime.md).

### Errors

`VideoError` [decomp: VRCSDK3/VRC/SDK3/Components/Video/VideoError.cs]:

| Name | Value | When |
|---|---|---|
| `Unknown` | 0 | No known reason |
| `InvalidURL` | 1 | Null, not parsable, or a scheme that is not accepted |
| `AccessDenied` | 2 | Refused by the allowlist check |
| `PlayerError` | 3 | The backend failed to play. The Unity backend also destroys its `VideoPlayer` |
| `RateLimited` | 4 | Less than 5 s since the last resolved URL |

### Resolving a URL

Both backends call the same resolver [disasm: @0x15B8268]. Steps, in this order:

1. Parse the URL. On failure: `InvalidURL`.
2. Run the allowlist check. On failure: `AccessDenied`.
3. If less than 5.0 s passed since the last request: `RateLimited`.
4. `rtsp` and `rtspt` URLs go straight to the player.
5. Everything else goes to yt-dlp.

There is one more shortcut in the yt-dlp step [disasm: @0x1448224]. If the host is `player.vimeo.com` or `broadcast.unity.com` and the URL contains `.m3u8`, the URL is used as it is.

The format string is [disasm: @0x15D85AC]:

```text
(mp4/best)[height<=?{maximumResolution}][height>=?64][width>=?64]{suffix}
```

The suffix is empty for AVPro and `[protocol^=http]` for the Unity player.

The resolved URL is checked against the allowlist again. This is why the official docs say that the resolved address, not only the short link, must be on the list. The lists are also passed to yt-dlp, which refuses other addresses itself.

| Outcome | What happens |
|---|---|
| Success | The player gets the resolved URL |
| yt-dlp reports `ERROR: Disallowed URL:` | `AccessDenied` |
| Any other failure (403, 404, no URL found, not allowed) | Counted for analytics. The player gets the **original** URL |

[disasm: error callback @0x15BB52C]. So a direct link to a video file still plays if yt-dlp cannot handle it.

### The bundled resolver

| Platform | Resolver |
|---|---|
| iOS | Python 3.13 framework, `python3.13-stdlib.zip` and `yt-dlp.zip` inside the app, run on its own thread by the `VRC.Python` assembly |
| Desktop | `Tools/yt-dlp.exe`, see [local files](../client/local-files.md) |

The iOS build ships yt-dlp stable 2026.06.09 plus a small loader module, `vrc_loader` [asset: Data/Raw/yt-dlp.zip].

| Loader function | Arguments |
|---|---|
| `vrc_call_ytdlp` | URL, format, property to return, exact allowlist, wildcard allowlist |
| `vrc_set_ssl_file` | Certificate file |

The loader calls `extract_info` with `download=False`, so it only returns an address. It passes these options [asset: vrc_loader.pyc in yt-dlp.zip; disasm: caller @0x14437B8]:

| Option | Value |
|---|---|
| `format` | the format string above |
| `compat_opts` | `['no-certifi']` |
| `youtube_include_dash_manifest` | true |
| `youtube_include_hls_manifest` | true |
| `noplaylist` | true |
| `cachedir` | false |
| `prefer_free_formats` | true |
| `quiet` | true |
| `explicit_allowlist`, `wildcard_allowlist` | the two lists, split at commas and in lower case. Added by VRChat |

`vrc_set_ssl_file` sets `SSL_CERT_DIR`, `SSL_CERT_FILE` and `REQUESTS_CA_BUNDLE`. VRChat also adds a JavaScript runtime module, `vrc_rustyscript`, which yt-dlp uses for YouTube.

At start the client compares its unpacked yt-dlp with the expected version and hash. If they differ it logs `yt-dlp is out of date!` and unpacks the copy from the app again [disasm: @0x2971A50]. The `/config` keys `player-url-resolver-version` and `player-url-resolver-sha1` carry the expected values. Both also exist with the ending `-gfn-override`.

## Image loading

`VRCImageDownloader.DownloadImage(url, material, udonBehaviour, textureInfo)` returns an `IVRCImageDownload` [decomp: VRCSDK3/VRC/SDK3/Image].

| `VRCImageDownloadError` | Value | When |
|---|---|---|
| `Unknown` | 0 | |
| `InvalidURL` | 1 | URL not accepted |
| `AccessDenied` | 2 | Refused by the allowlist check |
| `DownloadError` | 3 | Network or HTTP failure |
| `InvalidImage` | 4 | The data could not be decoded |
| `TooManyRequests` | 5 | Queue is full. Not in the official docs |

| `VRCImageDownloadState` | Value |
|---|---|
| `Unknown` | 0 |
| `Pending` | 1 |
| `Error` | 2 |
| `Complete` | 3 |
| `Unloaded` | 4 |

| `TextureInfo` field | Default `[doc]` |
|---|---|
| `WrapModeU`, `WrapModeV`, `WrapModeW` | `Repeat` |
| `FilterMode` | `Trilinear` |
| `AnisoLevel` | 9 |
| `MaterialProperty` | `_MainTex` |
| `GenerateMipMaps` | false |

### Steps

[disasm: request @0x1709A18, download MoveNext @0xEBEDD64, decode @0xEBFB918]

1. If 1000 requests are waiting: `TooManyRequests`.
2. Parse the URL, then run the allowlist check.
3. Wait for the 5 second slot. The order of the queue is random `[doc]`.
4. Send a GET with `Accept: image/*`, no redirects and no cookies for that address.
5. Decode in native code. Scale the image down if a side is over 2048.
6. Flip it vertically, upload it in slices of 1 MiB, and create mips if asked.
7. Set the texture on the material and send `OnImageLoadSuccess`, or `OnImageLoadError`.

| Constant | Value |
|---|---|
| `MINIMUM_DELAY_BETWEEN_REQUESTS` | 5 s |
| `MAXIMUM_DIMENSION` | 2048 |
| `SLICE_SIZE_BYTES` | 1,048,576 |

The official docs say an image over 2048 × 2048 causes an error. This build calls `Image.ApplySizeLimit(2048)` instead, which resizes it [disasm: @0xB6A2608].
The docs also limit the input and output buffers to 32 MB each `[doc]`. This build has no such limit. The downloader does not check the size, and it passes no limits to the decoder [disasm: @0xEBFBAA0]. The native decoder then uses its own default, 512 MiB of allocations [disasm: vrc_image_loader load_from_slice @0xEF3EE20, constant @0xEF3EEB4]. An image over that limit fails with `InvalidImage` `[uncertain: from the order of the steps]`.

The texture stays in memory until the download or the downloader is disposed.

## String loading

`VRCStringDownloader.LoadUrl(url, udonBehaviour)` [decomp: VRCSDK3/VRC/SDK3/StringLoading; disasm: request @0x170B160, download MoveNext @0x170D214].

| Result member | Meaning |
|---|---|
| `Result` | Body as UTF-8 text |
| `ResultBytes` | Raw bytes |
| `Error` | Message |
| `ErrorCode` | HTTP status code. There is no error enum |

- The body limit is 0x6400000 bytes. It is checked against `Content-Length` and against the received data. Over the limit the error is `Content longer than 100MB`.
- The request has no redirects, clears cookies for the address and sends `Accept: */*`.
- The events are `OnStringLoadSuccess` and `OnStringLoadError`.

Worlds often pass the result to `VRCJson` to get data lists and dictionaries. See the [official VRCJson page](https://creators.vrchat.com/worlds/udon/data-containers/vrcjson).

## MIDI

MIDI is local input, not a download. `VRCMidiListener` forwards events from a MIDI device to Udon: `MidiNoteOn`, `MidiNoteOff` and `MidiControlChange`. Its `activeEvents` flags are `NoteOn` 1, `NoteOff` 2 and `CC` 4. `VRCMidiPlayer` plays a MIDI file stored in the world, in time with an `AudioSource`, and sends the same events [decomp: VRCSDK3/VRC/SDK3/Midi]. The channel is 0 to 15, and the note number and velocity are 0 to 127. The client opens the first device, or the one whose name contains the text given by `--midi=` `[doc]` (<https://creators.vrchat.com/worlds/udon/midi/>).

## Asset bundles

`AssetBundleDownloadManager` loads worlds, avatars, props and effects [decomp: Assembly-CSharp, obfuscated class with that name as a constant].

### States of one download

| State | Value |
|---|---|
| `WaitingForRequestToBeSent` | 0 |
| `MetadataRetrieved` | 1 |
| `HttpRequestSent` | 2 |
| `WaitingForCurrentWorldToUnload` | 3 |
| `ReadyForUnpack` | 4 |
| `AsyncLoading` | 5 |
| `AsyncUnloading` | 6 |
| `AssetBundleLoaded` | 7 |
| `PrefabLoaded` | 8 |
| `Unloaded` | 9 |
| `WaitingForUnloadUnusedAssets` | 10 |
| `Error` | 11 |
| `Cancelled` | 12 |

### Errors

| Name | Value |
|---|---|
| `NoError` | 0 |
| `MissingInformationInWorld` | 1 |
| `FileTransferStalled` | 2 |
| `Unknown` | 3 |
| `ConnectionError` | 4 |
| `ServerReturnedError` | 5 |
| `AssetBundleCorrupt` | 6 |
| `AssetBundleInvalidOrNull` | 7 |
| `AssetBundleSizeTooLarge` | 8 |
| `AssetBundleBadPerformance` | 9 |
| `AssetBundleFailedServerSideChecks` | 10 |
| `DuplicateLoadFailed` | 11 |
| `InvalidURL` | 12 |
| `Cancelled` | 13 |
| `SceneNotPresent` | 14 |
| `BlueprintIDMismatch` | 15 |
| `ErrorProcessingScene` | 16 |
| `AssetBundleUnityVersionUnsupported` | 17 |
| `FileApiError` | 18 |
| `MissingSceneDescriptor` | 19 |
| `UdonSignatureVerificationFailed` | 20 |
| `FailedFetchingSecurityScan` | 21 |
| `FailedFetchingSecurityVariant` | 22 |
| `AssetBundleNotYetScanned` | 23 |
| `PreProcessFailed` | 24 |

### Flow

1. **Metadata** [disasm: @0x27869BC]. The client needs an asset URL. For an avatar it also fetches the analysis report. An avatar that is neither local nor an impostor is not downloaded without one. For a file URL it fetches the API file record.
2. **Request** [disasm: @0x277DBA8]. A `file://` URL loads directly. Any other URL is parsed into file id, version and variant, and used as the cache key. The download is Unity's `UnityWebRequestAssetBundle`, with a CRC from the record where there is one. API headers and authentication are added first.
3. **Cache.** If the bundle is cached, no download is made. If moving a finished download into the cache fails, the client tries again up to 5 times with 50 ms between tries.
4. **Wait.** A new world waits until the old world is unloaded `[uncertain: from the state name]`.
5. **Unpack.** The bundle is loaded asynchronously. Then the prefab or scene is loaded.
6. **Checks.** A world must have a scene and a scene descriptor. Its blueprint id is compared with the world id [disasm: @0x2D7CC70]. Udon programs have a signature, and a failed check ends the load with `UdonSignatureVerificationFailed`.

### Limits and constants

| Constant | Use | Source |
|---|---|---|
| 12 | Avatar downloads at the same time. No new download of any kind starts while 12 avatars are in the list. One that is still fetching metadata is not counted | [disasm: @0x13F45A4] |
| 3 | Bundles being unpacked at the same time | [disasm: @0x13F4930] |
| 5 | Tries to move a finished download into the cache, step 3 above `[uncertain: same number, no proof that it is this constant]` | |
| 8,388,608 (8 MiB) | Lowest size estimate for an avatar without a known unpacked size | [disasm: @0x13F4CB0] |
| 1,073,741,824 (1 GiB) | Converts `cache_size` from GB to bytes | [disasm: @0x13F68B8] |
| 4,294,967,296 (4 GiB) | Default and smallest cache size on iOS | same |
| 86,400 | Converts `cache_expiry_delay` from days to seconds | [disasm: @0x13F877C] |
| 2,592,000 (30 days) | Default and smallest expiry delay | same |

Before an avatar is unpacked, the client can check free memory [disasm: @0x13F4C4C to @0x13F4D24]:

```text
unpacked = uncompressedSizeBytes, or max(5 * downloadSizeBytes, 8 MiB) if it is unknown
need     = max(unpacked, textureMegabytes in bytes)
refuse with "Too Many Avatars" if (free memory - need) < low-memory threshold
```

The sizes come from the avatar's analysis report. The check runs only while a condition in `RoomManager` is true [disasm: @0x29F8268]. That condition was not traced.

Avatar size limits and performance ranks are on [avatar performance](avatar-performance.md).

Some bundles are protected and are not plain UnityFS files after download. A reader outside the client should check for the `UnityFS` signature and reject anything else.

### Cache

The layout and directory names are in [local files, section 4](../client/local-files.md#4-caches).

The cache root also has a file `vrc-version` with one integer. If it is lower than the config value `globalCacheVersion`, the whole cache is cleared at start [disasm: @0x13FAF60].

## Open questions

- SPEC-GAP: the bundle manager constants 60, 1 and 1,048,576. They are declared, but no use could be tied to them. The compiler copies constants into the code, so small values cannot be traced back.
- SPEC-GAP: when the memory check for avatars is active.
- SPEC-GAP: whether the server returns more allowlist entries than the documentation lists.

## Sources

- [decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRCUrl.cs]
- [decomp 2026.4.1: VRCSDK3/VRC/SDK3/Video, Components/Video, Image, StringLoading, Midi]
- [decomp 2026.4.1: VRCCore-Standalone/VRC/Core/UrlAllowlistConfig.cs, ApiWorld.cs]
- [decomp 2026.4.1: Assembly-CSharp, obfuscated resolver, URL check and AssetBundleDownloadManager classes]
- [asset 2026.4.1: Data/Raw/yt-dlp.zip, python3.13-stdlib.zip]
- `[disasm: ...]` tags refer to the same build, 2026.4.1.
- Official docs: [external URLs](https://creators.vrchat.com/worlds/udon/external-urls), [video allowlist](https://creators.vrchat.com/worlds/udon/video-players/www-whitelist), [image loading](https://creators.vrchat.com/worlds/udon/image-loading), [string loading](https://creators.vrchat.com/worlds/udon/string-loading), [MIDI](https://creators.vrchat.com/worlds/udon/midi/)
