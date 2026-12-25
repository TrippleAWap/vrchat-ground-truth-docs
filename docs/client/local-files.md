# Local files, log and launch interfaces

This page lists what a VRChat client leaves on, or reads from, the local disk: the data folder, the log, the caches,
`config.json`, launch options, `vrchat://` links, screenshots and the registry. The code facts come from the iOS
2026.4.1 build (bundle 2026.4.10100). The desktop layouts were checked against the files of a Windows desktop client.
Where only a June 2025 desktop build shows a string, the page says so.

Tags:

- `[decomp 2026.4.1: path]` and `[disasm 2026.4.1: Class.Method @0xRVA]`: read from the iOS build. Desktop code can differ.
- `[observed desktop]`: seen in files written by a Windows client. Only counts and shapes are given here.
- `[HIST-2025-06 desktop]`: a string literal in a June 2025 desktop build, not found in the iOS 2026.4.1 build.
- `[uncertain]`: inferred, often from a name only. `SPEC-GAP:` a known unknown.

Obfuscated class names are written as "obfuscated", with the RVA to find them.

!!! warning "These files are personal data"
    Logs, OSC configs, moderation files and registry value names contain user ids, display names, world ids and
    instance ids. Mask them before sharing. `Cookies` is private session data. Do not open, copy or upload it.

## 1. Folder map

Root on Windows: `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat` (Unity's `Application.persistentDataPath`).
`<platform>` is the Unity `RuntimePlatform` name, `WindowsPlayer` on desktop.

The last column is advice for a closed client. It follows from what each file is for and was not tested by deleting files.

| Path | Purpose | Format | Safe to delete? |
|---|---|---|---|
| `output_log_*.txt` | Client log, section 2 | UTF-8 text | Yes |
| `performance_log_*.zip` | Frame time samples, section 5 | zip with BSON | Yes |
| `config.json` | User settings file, section 6. Absent by default | JSON | Yes, settings return to defaults |
| `Cache-<platform>/` | Downloaded worlds, avatars and items, section 4 | Unity bundle cache | Yes, content downloads again |
| `TextureDiskCache-<platform>/` | Downloaded images, section 4.4 | Deflated image files | Yes |
| `HTTPCache-<platform>/` | BestHTTP response cache | BestHTTP files | Yes |
| `Library` | BestHTTP cache index. A file, not a folder | Binary | Yes `[uncertain]` |
| `LocalPlayerModerations/` | Show/hide avatar and drone choices, section 3 | Fixed-width text | Loses those choices |
| `LocalAvatarData/usr_ID/avtr_ID` | Saved avatar parameters and eye height, section 1.1 | JSON, no extension | Resets saved parameters |
| `OSC/usr_ID/Avatars/avtr_ID.json` | OSC address map per avatar, see [OSC](../protocol/vrchat-osc.md) | JSON, UTF-8 with BOM | Yes, but loses manual edits |
| `Keyboard/wordfreq_usr_ID.bin` | Word counts for the suggestions of the in-app keyboard | Binary, section 1.2 | Yes, but the word suggestions start again |
| `Avatars/` | Local test avatars from the SDK | `*.vrca` | Loses local tests |
| `Worlds/`, `Props/`, `AvatarParts/` | Other local test content folders | Bundles | Loses local tests |
| `worldconfig/<id>` | Per-world config, opened on world change | Same reader as `config.json` | `[uncertain]`, empty on the checked client |
| `Tools/yt-dlp.exe` | Video URL resolver, updated by the client | Executable | Client fetches it again `[uncertain]` |
| `Unity/<guid>/Analytics/`, `Unity/ShaderVariantAnalytics/` | Unity engine analytics | JSON | Yes `[uncertain]` |
| `Cookies` | Private | Not opened, not described | Leave alone |

Sources: folder list `[observed desktop]`; local content folders `[decomp 2026.4.1: VRC.Tools.VRChatDataPathDirectory]`
(`None, Avatars, Worlds, Props, AvatarParts`); BestHTTP folder `[disasm 2026.4.1: HTTPCacheService.SetupCacheFolder @0xE9DF004]`;
`worldconfig` `[disasm 2026.4.1: ConfigManager.WorldConfigIDChange @0xEB06970]`.

`cache_directory` moves the bundle cache and the texture cache out of this folder (section 6).

### 1.1 LocalAvatarData

One single-line UTF-8 file without BOM per user and avatar
`[observed desktop]` `[disasm 2026.4.1: LocalAvatarPersistance @0x267E3E4]`:

```json
{"eyeHeight":1.6,"legacyFingers":false,"animationParameters":[{"name":"Example","value":1.0}]}
```

`value` is always a JSON number. The client logs `Saving Avatar Data:<avtr>` and `Loading Avatar Data:<avtr>`.

### 1.2 Keyboard word list

`Keyboard/wordfreq_usr_ID.bin` holds the words that the user typed on the in-app keyboard, so treat it as private.
Five header bytes come first, then a raw DEFLATE stream. All numbers in the stream are little-endian:

| Part | Type | Meaning |
|---|---|---|
| Header | 5 bytes | `56 57 55 46 01`: ASCII `VWUF`, then version 1 |
| In the stream: session | u32 | Number of the current session |
| Word count | u32 | Number of records |
| Each record: word | string | Length as a 7-bit encoded integer, then UTF-8 |
| Each record: count | u32 | `Count`, how often the word was used |
| Each record: last session | u32 | `LastUsedSessionId`, never above the session number |

All 7 local files parse to the last byte with this layout `[observed desktop]`. The two record names come from the
dictionary type in the code, which also has a default limit of 50,000 words
`[decomp 2026.4.1: VRC.UI.Elements, obfuscated class with the constructor @0xDDF0AFC]`. The path is built in
`[disasm 2026.4.1: obfuscated @0xDDFE078]`.

## 2. output_log

### 2.1 File

| Property | Value | Source |
|---|---|---|
| Name | `output_log_yyyy-MM-dd_HH-mm-ss.txt` | `[disasm 2026.4.1: VRCLogger.GenerateOutputLogFilename @0xB6B89CC]` |
| Time in the name | Local time of process start (now minus uptime), not of the first line | same |
| Folder | The data folder, or the folder in `--log-path-override=` | same |
| Encoding | UTF-8 without BOM | `[observed desktop]` |
| Line ends | CRLF after each entry. Line breaks inside a message are bare LF | `[observed desktop]` |
| Retention | At start, every `output_log*.*` that is empty or whose last access time is more than 1 day old is deleted. `output_log_all.zip` is deleted too | `[disasm 2026.4.1: VRCLogger.RemoveStaleLogs @0xB6B7A64]` |
| Logging switch | `LoggingMode`: `Off = -1`, `ErrorsOnly = 0`, `Full = 1` | `[decomp 2026.4.1: LoggingMode]` |

Retention uses the **access** time. On a volume where reading a file updates that time, a tool that opens a log also
extends its life. Copy a log if you need to keep it.

To follow the live log, pick the newest name, open it with shared read and write access, and check for a newer file when
the client restarts.

### 2.2 Line grammar

```
entry        = timestamp SP level padding "-  " [ "[" category "] " ] message CRLF
timestamp    = yyyy.MM.dd HH:mm:ss           ; local time, no zone, no fraction
level        = "Debug" | "Warning" | "Error" ; padded with spaces to 10 characters, then one more space
continuation = any line that does not start with a timestamp
```

```
2026.01.31 20:15:07 Debug      -  [Behaviour] Joining wrld_00000000-0000-0000-0000-000000000000:12345~region(us)
2026.01.31 20:15:07 Warning    -  Some message without a category
```

Header regex:

```regex
^(?<time>\d{4}\.\d\d\.\d\d \d\d:\d\d:\d\d) (?<level>\S+) +-  (?:\[(?<category>[^\]]+)\] )?(?<message>.*)$
```

Five desktop logs gave 31,124 entries (20,861 Debug, 5,628 Warning, 4,635 Error) plus 3,405 continuation lines and 150
blank lines `[observed desktop]`. No other level appeared. The category is optional: `Logger.MakePrefix` adds it only when
the caller has one `[disasm 2026.4.1: Logger.MakePrefix @0xEB0AD1C]`. Stack traces, the Udon exception text and the
start-up blocks are continuation lines, so append them to the entry before.

### 2.3 Start-up lines

- `Launching with args: N`, then one `Arg: <argument>` line per argument. **Every launch argument is written to the log.**
  A credential passed on the command line would end up there in plain text.
- `[UserInfoLogger] Environment Info:` followed by indented `Key: value` lines: VRChat Build, Unity Version, Store, Steam
  Beta Branch, Platform, Device Model, Processor Type, System Memory Size, Operating System, Graphics Device Name, Version
  and Memory Size, XR Device, HW Video Decoding, API Status, CDN Status and a few format fields.
- `[UserInfoLogger] User Settings Info:` with the current settings in the same shape.

The log also has authentication lines and may have anti-cheat lines. This page does not document them. A log reader should
drop them, not store them.

### 2.4 Event lines

"Count" is the number of entries in the five desktop logs. "Binary" is yes when the fixed text is also a string literal in
iOS 2026.4.1.

| Event | Message template | Count | Binary |
|---|---|---|---|
| Destination chosen | `[Behaviour] Destination requested: <location>`, then `fetching:`, then `set:` | 44 | yes |
| Joining | `[Behaviour] Joining <wrld_id>:<instance>` | 14 | yes |
| Room name | `[Behaviour] Joining or Creating Room: <world name>` | 14 | yes |
| Entering room | `[Behaviour] Entering Room: <world name>` | 14 | yes |
| Photon room joined | `[Behaviour] Successfully joined room` | 14 | yes |
| World load time | `[Behaviour] World loading took <N>ms` (format `{0:N1}`) | 14 | yes |
| World ready | `[Behaviour] Finished entering world.` | 14 | yes |
| Left room | `[Behaviour] OnLeftRoom` | 9 | yes |
| Disconnected | `[Behaviour] OnDisconnected: <reason>` | 11 | yes |
| Player joined | `[Behaviour] OnPlayerJoined <name> (<usr_id>)` | 583 | yes, `OnPlayerJoined {0} ({1})` |
| Player ready | `[Behaviour] Initialized PlayerAPI "<name>" is <local or remote>` | 583 | yes |
| Player left | `[Behaviour] OnPlayerLeft <name> (<usr_id>)` | 420 | yes, `OnPlayerLeft {0} ({1})` |
| Avatar switch | `[Behaviour] Switching <name> to avatar <avatar name>` | 454 | yes |
| Bundle download | `[AssetBundleDownloadManager] Starting download of <World, Avatar, Prop or Effect> @ <N or unknown> MB, …` | 208 | yes |
| Bundle unpack | `[AssetBundleDownloadManager] [<n>] Unpacking World (<…>)` | 14 | yes |
| Bundle unpack | `[AssetBundleDownloadManager] [<n>] Unpacking Avatar (<avatar name> by <author>)` | 39 | yes |
| Video request | `[Video Playback] Attempting to resolve URL '<url>'` | 2 | yes |
| Video resolved | `[Video Playback] URL '<url>' resolved to '<url>'` | 2 | yes, `' resolved to '` |
| Video open | `[AVProVideo] Opening <url> (offset <n>) with API …` | 1 | yes |
| Image download | `[Image Download] Attempting to load image from URL '<url>'` | 169 | yes |
| String download | `[String Download] Attempting to load String from URL '<url>'` | 10 | yes |
| Portal removed | `[PortalManager] Received portal destroy event.` | 36 | yes |
| Sticker | `[StickersManager] User <usr_id> (<name>) spawned sticker <inv_id>` | 43 | yes, `) spawned sticker ` |
| Item | `[VRCItems] Item <prop> spawned by <usr_id>` | 94 | yes, ` spawned by ` |
| Mute | `[ModerationManager] <name> is now Muted` or `is no longer Muted` | 8 | yes, ` is now Muted` |
| Notification | `Received Notification: <Notification from username:<name>, sender user id:<usr_id> to <usr_id> of type: <type>, id: <not_id>, created at: … UTC, details: {{…}}, …>` | 5 | yes |
| Udon exception | `[UdonBehaviour] An exception occurred during Udon execution, this UdonBehaviour will be halted.` | 6 | yes |
| Screenshot | `[VRC Camera] Took screenshot to: <path>` | 0 | yes |
| Quit | `VRCApplication: HandleApplicationQuit at <seconds>` | 2 | yes |

Notes for parsers:

- `Joining` appears both as `Joining <location>` and `Joining or Creating Room: <name>`. Match on `wrld_` to separate them.
  Local test worlds do not have a `wrld_` id (section 8.2).
- The logs had more join lines (583) than leave lines (420). Clear your player list on `OnLeftRoom`; do not wait for a
  leave line for everybody.
- `OnPlayerLeft` can have an empty id: `OnPlayerLeft <name> ()`, one of 420 lines. Names may contain spaces and brackets,
  so take the **last** `(…)` as the id.
- World, avatar and player names are user text and can imitate a log message. Anchor each regex at the line start.
- `HandleApplicationQuit` was in only two of five logs. A missing quit line does not prove a crash.
- The bundle queue also logs `Download for avatar (Worn:<n> Dist:<m>) (<n> MB) started <n> seconds and completed <n>
  seconds after queueing.`
- No line for a portal being placed was found in the logs. SPEC-GAP: whether desktop logs it.

### 2.5 Regex list

Prefix each pattern with `^\d{4}\.\d\d\.\d\d \d\d:\d\d:\d\d \S+ +-  `. All were run on the five logs and gave the counts in
the table above.

```regex
\[Behaviour\] Destination (?<step>requested|fetching|set): (?<location>\S+)
\[Behaviour\] Joining (?<world>wrld_[0-9a-f-]{36}):(?<instance>\S+)$
\[Behaviour\] Entering Room: (?<worldName>.*)$
\[Behaviour\] Successfully joined room$
\[Behaviour\] Finished entering world\.$
\[Behaviour\] OnLeftRoom$
\[Behaviour\] OnPlayerJoined (?<name>.*) \((?<userId>[^()\s]*)\)$
\[Behaviour\] OnPlayerLeft (?<name>.*) \((?<userId>[^()\s]*)\)$
\[Behaviour\] Initialized PlayerAPI "(?<name>.*)" is (?<who>local|remote)$
\[Behaviour\] Switching (?<name>.*) to avatar (?<avatarName>.*)$
\[AssetBundleDownloadManager\] (?:\[\d+\] )?Starting download of (?<kind>\w+) @ (?<size>\S+) MB
\[AssetBundleDownloadManager\] \[(?<id>\d+)\] Unpacking (?<kind>\w+) \((?<what>.*)\)
\[Video Playback\] Attempting to resolve URL '(?<url>.*)'$
\[Video Playback\] URL '(?<url>.*)' resolved to '(?<resolved>.*)'$
\[Image Download\] Attempting to load image from URL '(?<url>.*)'$
\[String Download\] Attempting to load String from URL '(?<url>.*)'$
\[StickersManager\] User (?<userId>\S+) \((?<name>.*)\) spawned sticker (?<inventoryId>\S+)$
\[VRCItems\] Item (?<prop>\S+) spawned by (?<userId>\S+)
\[ModerationManager\] (?<name>.*) is (?<state>now|no longer) Muted$
Received Notification: <Notification from username:(?<name>.*), sender user id:(?<sender>\S*) to (?<to>\S*) of type: (?<type>\w+), id: (?<id>[^,]+),
\[UdonBehaviour\] An exception occurred during Udon execution
(?:\[VRC Camera\] )?Took screenshot to: (?<path>.*)$
VRCApplication: HandleApplicationQuit at (?<seconds>[\d.,]+)$
```

The screenshot pattern had no line to match, so it rests on the literal only. Resolved video URLs can carry signed query
parameters: do not publish them.

## 3. LocalPlayerModerations

Two files per account `[observed desktop]`:

- `usr_<id>-show-hide-user.vrcset`
- `usr_<id>-show-hide-drone.vrcset`

Each record is a fixed 69 bytes, UTF-8 without BOM:

| Offset | Size | Field |
|---|---|---|
| 0 | 64 | Target user id, padded right with spaces |
| 64 | 3 | Decimal value with leading zeros, for example `004` |
| 67 | 2 | CRLF, also after the last record |

The sizes are constants of the class: `MAX_KEY_LENGTH = 64`, `MAX_LINE_LENGTH = 69`, `PADDING_CHAR = ' '`
`[decomp 2026.4.1: VRC.Core.Source.Config.NoAllocByteSetStorage]`. All 1,226 checked local records had this length.

The number is `ApiPlayerModeration.ModerationType` `[decomp 2026.4.1: ApiPlayerModeration.ModerationType]`:

| Value | Name | Used in |
|---|---|---|
| 0 | None | |
| 1, 2, 3 | Block, Mute, Unmute | Not in these files |
| 4 | HideAvatar | user file, `004` |
| 5 | ShowAvatar | user file, `005` |
| 6, 7 | InteractOff, InteractOn | Not in these files |
| 8, 9 | MuteChat, UnmuteChat | Not in these files |
| 10 | HideDrone | drone file, `010` |
| 11 | ShowDrone | drone file, `011` |

The loader is given the pair (5, 4) for users and (11, 10) for drones `[disasm 2026.4.1: obfuscated @0x17894BC]`. A user
with no record has no explicit choice, so the normal safety settings apply `[uncertain]`.

The client appends records while it runs. It rewrites the whole file when the modified time has changed since its last
access, and stops writing if the file was locked at load. Edit it only while the client is closed.
`--clear-player-moderations` clears the local set `[uncertain: from the name]`.

## 4. Caches

### 4.1 Bundle cache layout

```
<cache root>/Cache-<platform>/
  __info                     cache-level text file
  <dir1>/<dir2>/__data       the bundle, starts with "UnityFS\0"
  <dir1>/<dir2>/__info       four text lines, LF
```

`Cache-{0}` is formatted with the platform name `[disasm 2026.4.1: obfuscated @0x13F57EC]`. All 153 local `__data` files
start with `UnityFS`. The container is described in [Unity AssetBundle](../protocol/unity-assetbundle.md).

Entry `__info` `[observed desktop]`:

```
-1
<last used, unix seconds>
1
__data
```

This is Unity's own cache format. The third line is the number of files that follow `[uncertain]`.

### 4.2 Directory names

`dir1` identifies the file and variant `[disasm 2026.4.1: ApiModel.GetCacheId @0xEA40FC4, ApiModel.ComputeCacheId @0xEA41208]`:

```
suffix = "" if the variant is missing or "standard", else the variant name
dir1   = upper(hex(SHA256(utf8(fileId + suffix))))[0..16]
```

File id, version and variant come from the asset URL:

```
/api/<n>/file/<file_id>/<version>/file
/api/<n>/file/<file_id>/<version>/variant/<variant>?v=<variantVersion>
```

`dir2` is a Unity `Hash128` as 32 lower-case hex digits, built from two 64-bit values
`[disasm 2026.4.1: obfuscated @0x13F20B0]`:

```
dir2 = hex(LE bytes of u64 A) + hex(LE bytes of u64 (fileVersion << 32))
     = 16 digits of A, 8 zeros, 8 digits of the little-endian i32 fileVersion
A    = variantVersion if it is not 0, else a 64-bit value from the analysis report
```

The 64-bit value starts as the Unix time in seconds of `created_at` in the analysis report of the file
`[disasm 2026.4.1: report parser @0x2731604, avatars @0x27874F4, worlds @0x273BFF4]`. It is 0 when there is no report.
For protected bundles the client mixes in a value from the content-protection path, so the result is not a time.
Of the 117 local entries with a 16-hex `dir1`, 12 have a plausible Unix time in A and 105 do not `[observed desktop]`.
You cannot compute `dir2` from the URL alone. List the folders under `dir1` and read the version from the last 8 digits.

Computed examples for `file_cd0caa7b-69ba-4715-8dfe-7d667a9d2537`, the id used as a test vector on the avatar page
(computed, not captured):

| Input | Result |
|---|---|
| no variant or `standard` | `dir1 = 6AB18744EA1C31EE` |
| variant `security` | `dir1 = 241BC1B990453756` |
| `fileVersion = 65`, `variantVersion = 3` | `dir2 = 03000000000000000000000041000000` |

### 4.3 Differences from VRCX's rule

[VRCX](https://github.com/vrcx-team/VRCX/blob/master/Dotnet/AssetBundleManager.cs) computes these names too. Its rule, as
an earlier version of these docs recorded it, differs in two places:

| Point | VRCX | iOS 2026.4.1 and the local cache |
|---|---|---|
| Empty or `standard` variant | hashes `fileId + "security"` | hashes `fileId` alone |
| `dir2` | two i32 values, left-padded with zeros to 32 digits, so `variantVersion` is in digits 17-24 | `variantVersion` is in digits 1-8 and digits 17-24 are zero |

Evidence for `dir2`: 117 local entries have a 16-hex `dir1`. All 117 have non-zero digits 1-8, zero digits 17-24, and the
version in digits 25-32. A left-padded value cannot give that `[observed desktop]`. The `dir1` rule is from the code only:
the 70 file ids found in the local logs and avatar files matched no cached bundle with either form, so there is no local
proof for bundles. The same hash function is proven for the texture cache (section 4.4). To find a bundle in practice, compute
both `dir1` forms and look at the version in the last 8 digits.

Another 36 entries have a signed decimal integer as `dir1`. These are bundles that VRChat itself supplies, `ApiAdminAssetBundleFile`
in the code. They have their own rule `[disasm 2026.4.1: ApiAdminAssetBundleFile.GetCacheId @0xEA08ABC]`:

```
dir1 = decimal(GetHashCode(assetUrl + decimal(assetVersion)))     ; .NET string hash, signed 32-bit
dir2 = 16 zeros, 8 zeros, 8 digits of the little-endian i32 assetVersion
```

All 36 local entries fit: `dir1` is in the 32-bit range, A is 0 and the version is a small number `[observed desktop]`.
The hash itself was not checked, because no asset URL was available.

Limits:

| Setting | Default | Source |
|---|---|---|
| Size | 30 GB on desktop | log line `Using default cache size: 30.00GB` `[observed desktop]` |
| Size | 4 GB in the iOS build | `[disasm 2026.4.1: obfuscated @0x13F68B8]` |
| Expiry | 30 days (2,592,000 s) without use | `[disasm 2026.4.1: obfuscated @0x13F877C]`, same in the desktop log |

### 4.4 TextureDiskCache

`TextureDiskCache-<platform>/<16 upper-case hex>`, one flat folder.

- Name: the same hash as `dir1`, over four parts joined without a separator `[disasm 2026.4.1: obfuscated @0x32CF550]`:

    ```
    name = upper(hex(SHA256(utf8(fileId + decimal(version) + decimal(size) + suffix))))[0..16]
    ```

    `size` is the requested pixel size, most often 1024. `suffix` is the variant part of the URL, empty for a plain file URL.
    For any other URL the parts are the whole URL, `0`, the size and an empty suffix. The processing mode (animated or SDF) is
    not part of the name.
- Local check: 70 file ids from the logs, tried with versions 0 to 59 and eleven sizes, gave 69 names that exist in the
  cache. 67 of them had size 1024 `[observed desktop]`. This also confirms the hash of `dir1`.
- Content: a raw DEFLATE stream (no zlib or gzip header) of the image `[disasm 2026.4.1: obfuscated @0x3266FEC]`. 500 of 500
  sampled files inflated: 493 PNG and 7 WebP.

```python
import zlib

def read_cached_image(path):
    with open(path, "rb") as file:
        return zlib.decompress(file.read(), wbits=-15)
```

## 5. performance_log

Name `[disasm 2026.4.1: PerformanceSampler @0x13DD55C]`:

```
performance_log_<yyyy-MM-dd_HH>_<world id>_<uint32>.zip
```

The last part is a decimal Fletcher-32 checksum of the full location, `<world id>:<instance id with its ~tags>`
`[disasm 2026.4.1: RoomManager @0x29F948C, Hash.Fletcher32 @0xB60C9CC]`. The file name has only the hour.

```python
def fletcher32(text):
    data = text.encode("utf-8")
    low = high = 0
    for index in range(0, len(data), 2):
        low = (low + int.from_bytes(data[index:index + 2], "little")) % 65535
        high = (high + low) % 65535
    return high << 16 | low
```

Seven local file names matched a location from the local logs. The logs cover only a part of the 53 files `[observed desktop]`.

The zip holds `performance.bson`. The code can also write `performance.json`; all 53 local files use BSON. The document is
a map from series name to five parallel arrays of doubles:

```
{ "<series>": { "values": [], "means": [], "stddevs": [], "variances": [], "times": [] }, ... }
```

| Item | Value | Source |
|---|---|---|
| Desktop series | `FPS`, `GPU Frame Time` | `[observed desktop]` |
| iOS series | `FPS`, `GC Memory`, `Network Suffering`, `Network Outbound`, `Network Inbound` | `[disasm 2026.4.1: PerformanceSampler]` |
| Samples per series | 4,224 in all 53 files | `[observed desktop]` |
| `times` | Seconds since client start, rising | `[observed desktop]` |
| Spacing | At least 0.1 s, median about 0.12 s, so one file is about 8.5 to 9 minutes | `[observed desktop]` |
| When written | When the sample buffer is full. Log line `Wrote performance profile log to <path>` | `[disasm 2026.4.1: PerformanceSampler.Update @0x13E2230, writer @0x13DC830]` |
| `GPU Frame Time` unit | Nanoseconds, from the size of the values `[uncertain]` | `[observed desktop]` |

The clean-up code looks for `performance-log-*.*`, with hyphens. The writer uses underscores, so nothing matches and the
files pile up `[disasm 2026.4.1: PerformanceSampler @0x13DD71C]`. The checked client had 53 files over 11 days, although the
rule would delete them after 1 day.

Minimal reader. It handles the types these files use and fails on any other:

```python
import struct
import zipfile

DOUBLE, DOCUMENT, ARRAY = 1, 3, 4

def parse_document(data, start=0):
    end = start + struct.unpack_from("<i", data, start)[0]
    position = start + 4
    fields = {}
    while data[position] != 0:
        element_type = data[position]
        name_end = data.index(0, position + 1)
        name = data[position + 1:name_end].decode()
        position = name_end + 1
        if element_type == DOUBLE:
            fields[name] = struct.unpack_from("<d", data, position)[0]
            position += 8
        elif element_type in (DOCUMENT, ARRAY):
            nested, position = parse_document(data, position)
            fields[name] = list(nested.values()) if element_type == ARRAY else nested
        else:
            raise ValueError(f"unsupported BSON type {element_type:#x}")
    return fields, end

def read_performance_log(path):
    with zipfile.ZipFile(path) as archive:
        return parse_document(archive.read("performance.bson"))[0]
```

## 6. config.json

Path: `config.json` in the data folder. The client reads it at start `[disasm 2026.4.1: ConfigManager.Initialize @0xEB06464]`
and can write to it, for example `TrustSettings`. It is not created by default
(<https://docs.vrchat.com/docs/configuration-file>). Use `/` or `\\` in paths.

"Default" is the value used by the iOS 2026.4.1 code when the key is missing. The last column is the RVA of the read.

| Key | Type | Default and limits | Read at |
|---|---|---|---|
| `cache_directory` | string | Data folder. Moves the bundle and texture caches. `Cache-<platform>` is added below it | 0x13F57EC, 0x325C43C |
| `cache_size` | read as string, parsed as a number of GB | iOS 4, desktop 30. A smaller value is ignored | 0x13F68B8 |
| `cache_expiry_delay` | read as string, parsed as a number of days | 30. A smaller value is ignored | 0x13F877C |
| `camera_res_width`, `camera_res_height` | int | 1920, 1080. Clamped to 1280-7680 and 720-4320. Public | 0x1B34AF4 |
| `camera_spout_res_width`, `camera_spout_res_height` | int | 1920, 1080. If width × height is above 3840 × 2160 that size is used, if below 1280 × 720 that one. Public | 0x1B32E80 |
| `picture_output_folder` | string | Unset, see section 9. An unusable folder gives a log error | 0x2DE9264 |
| `picture_output_split_by_date` | bool | true | 0x2DE7C30 |
| `fpv_steadycam_fov` | float | 0 means unset. Clamped to 30-110 | 0xB54AECC |
| `disableRichPresence` | bool | false | 0x187DD70 |
| `betas` | list of strings | Empty. Only `particle_system_limiter` was seen tested | 0x1518E48 |
| `ps_max_particles` | int | 50000 | 0x1518E48 |
| `ps_max_systems` | int | 200 | same |
| `ps_max_emission` | int | 5000 | same |
| `ps_max_total_emission` | int | 40000 | same |
| `ps_mesh_particle_divider` | int | 50 | same |
| `ps_mesh_particle_poly_limit` | int | 50000 | same |
| `ps_collision_penalty_high`, `_med`, `_low` | int | 120, 60, 10 | same |
| `ps_trails_penalty` | int | 10 | same |
| `legacy_devices` | list | Unset. Effect not traced | 0x15C5964 |
| `TrustSettings` | object | Written by the client. Safety settings per trust rank | 0x13E850C, 0x13E9000 |
| `hypeTrainCampaign` | object | Unset. Internal override | 0x1740148 |
| `ips_local_path` | string | Unset. Internal | 0x1E74888 |
| `test_ips_subscription_sales_promo` | bool | false. Internal test | 0x21B7C8C |

Notes:

- The `ps_*` defaults are set in a static constructor `[disasm 2026.4.1: obfuscated .cctor @0x151CCC8]`. The local values
  are used only when `betas` has `particle_system_limiter` and the server does not enforce its own limiter.
- Public docs give `cache_size` a default and minimum of 30 GB, and `cache_expiry_delay` a minimum of 30 days
  (<https://docs.vrchat.com/docs/configuration-file>). The iOS code has 4 GB. The desktop log agrees with the public page.
- The camera limits are set in `[disasm 2026.4.1: obfuscated static constructor @0x1B33834]`. They equal the public ones. The
  public page adds that the camera keys count only when "Config File" is chosen as the camera resolution.
- `screenshot_res_width` (1280 to 3840) and `screenshot_res_height` (720 to 2160) set the size of F12 screenshots. They are on
  the public page and in the desktop build ([Desktop differences](../content/desktop-differences.md)), not in the iOS build.
- `dynamic_bone_max_affected_transform_count` and `dynamic_bone_max_collider_check_count` are still in the example on the public
  page. They are not in the iOS build. Dynamic Bones were replaced by PhysBones.
- The public page has all other keys in the table except these, which are known from the code only:
  `legacy_devices`, `TrustSettings`, `hypeTrainCampaign`, `ips_local_path`, `test_ips_subscription_sales_promo`.
- The public page says that these settings work only on PC.
- `disableUpgradeAccount` exists as a key constant. No read of it was found.
- `TrustSettings` entries use `Name`, `CanSpeak`, `CanUseCustomAvatar`, `CanUseAvatarAudio`, `CanUseCustomAnimations`,
  `CanUseParticleSystems`, `CanUseCustomShaders`, `CanUseUserIcons`, `CanUseTriggers`, `CanUseAnimatedEmoji`,
  `CanUseEmojiStickersSharing`, `CanUseDrone`.
- SPEC-GAP: the Steam Audio manager reads extra override keys, only for accounts with a server-side flag. They were not
  listed.

```json
{
  "cache_directory": "D:/VRChatCache",
  "cache_size": "60",
  "cache_expiry_delay": "45",
  "picture_output_folder": "D:/VRChatPictures",
  "picture_output_split_by_date": true,
  "disableRichPresence": true
}
```

## 7. Launch options

Parser: `[disasm 2026.4.1: VRCFlowCommandLine @0x27E1254]`. Values follow `=` with no space. "Any case" means the match
ignores case. All others must be typed as shown. An effect marked `[uncertain]` is read from the name only.

### 7.1 In the 2026.4.1 build

"Public" marks an effect described on <https://docs.vrchat.com/docs/launch-options>.

| Option | Value | Effect |
|---|---|---|
| `vrchat://…` | | Launch link, section 8 |
| `--no-vr` (any case) | | Desktop mode. Public |
| `--profile=` | uint | Selects a separate local profile, 0 is the default. Public |
| `--fps=` | int | Frame rate cap. Public. Default 90 on desktop, and the highest refresh rate of the headset in VR |
| `--osc=` | `inPort:outIP:outPort` | OSC ports, see [OSC](../protocol/vrchat-osc.md). Public |
| `--midi=` | device name | Selects a MIDI input. Part of the name is enough. Public |
| `--ignore-trackers=` | comma list of serials | Ignores those trackers. Write a space as `%20`. Public |
| `--watch-worlds`, `--watch-avatars` (any case) | | Picks up new local test content from the SDK. Public |
| `--watch-props`, `--watch-inventory-effects` (any case) | | The same for props and effects `[uncertain]` |
| `--url=` | URL | Passes a link as a value `[uncertain]` |
| `--enable-udon-debug-logging` (any case) | | Udon heap and stack dumps in the log. Public |
| `--enable-sdk-log-levels` | | Much more logging. Public |
| `--enable-verbose-logging` (any case) | | More logging `[uncertain]` |
| `--log-debug-levels=` | list | Turns on named debug categories `[uncertain]` |
| `--log-path-override=` | folder | Folder for `output_log`, section 2.1 |
| `--log-console-out` | | Also logs to the console `[uncertain]` |
| `--disable-hw-video-decoding`, `--enable-hw-video-decoding` | | Software or hardware video decoding. Public |
| `--enable-avpro-in-proton` | | Sets a media player flag, for Proton |
| `--clear-player-moderations` | | Clears section 3 data `[uncertain]` |
| `--force-threaded-networking` | | `[uncertain]` |
| `--enable-lag-simulation`, `--enable-network-fiddler` | | Network test tools `[uncertain]` |
| `--only-public-worlds`, `--flip-safety-catch` (any case) | | `[uncertain]` |
| `--spawn-radius=` | float | `[uncertain]` |
| `--shortName=` | text | Short name of an instance, as in section 8 |
| `--enforce-world-server-checks` | | Worlds must pass the server-side checks before you can enter. Public |
| `--error-world`, `--logout`, `--always-wait-on-instance-exit` | | `[uncertain]` |
| `--disable-inventory-effect-cache`, `--ips-include=` | | `[uncertain]` |
| `--use-dev-api`, `--use-dev-ce-api`, `--app-id=` | | Internal environments `[disasm 2026.4.1: VRCFlowCommandLine @0x27E54FC]` `[uncertain]` |
| `--auto-login-un`, `--auto-login-pw`, `--auto-login-2fa`, `--auto-login-platform` | | Automatic login `[uncertain]`. Do not use: arguments are written to the log (section 2.3) |

`--startup-begin-ts=` is in the binary but no reader was found in the iOS build. Desktop reads it.
`--burst-*` options belong to Unity Burst.

### 7.2 Desktop only

None of these are in the iOS build.

| Option | Source |
|---|---|
| `--process-priority=` (-2 idle to 2 high) | `[HIST-2025-06 desktop]`, <https://docs.vrchat.com/docs/launch-options> |
| `--main-thread-priority=` (-2 lowest to 2 highest) | same |
| `--affinity=` (hexadecimal thread mask, for example `FFFF`) | same. Meant for AMD CPUs with several core groups |
| `--skip-registry-install` | same. Does not write the `vrchat://` registry keys and hides the installation helper |
| `--enable-debug-gui` | Public page and `[HIST-2025-06 desktop]`. Not in the November 2026 desktop binary |
| `--enable-amd-stutter-workaround` | In the November 2026 desktop binary. The public page does not recommend it |
| `--user-affinity` | In the November 2026 desktop binary, effect `[uncertain]` |
| `--disable-amd-stutter-workaround`, `--campaign-override=`, `--item-override` | `[HIST-2025-06 desktop]`, since removed |

Unity's own player options are handled by the engine. The public page names `-screen-width N`, `-screen-height N`,
`-screen-fullscreen 0` or `1`, and `-monitor N` (counted from 1). It warns that Unity's `force` options stop the client from working.
Launch options do nothing on Quest.

The current desktop set is in [Desktop differences](../content/desktop-differences.md).

## 8. vrchat:// links

### 8.1 Protocol handler

The key is a normal Windows URL protocol registration `[observed desktop]`:

```
HKEY_LOCAL_MACHINE\Software\Classes\vrchat
  (values) "URL Protocol", "ProtocolVersion"
  DefaultIcon              VRChat.exe,1
  shell\open\command       "<install folder>\launch.exe" "%1" %*
```

The handler starts `launch.exe`, not `VRChat.exe`.

### 8.2 Grammar

`[disasm 2026.4.1: VRCFlowCommandLine.ParseLink @0x27E0B48, LaunchLinkManager @0x27DF100]`

```
link    = "vrchat://" action [ "/" ] "?" key "=" value *( "&" key "=" value )
action  = "launch" | "create"
```

| Action | Key | Meaning |
|---|---|---|
| `launch` | `id` | `<worldId>:<instanceId with its ~tags>` |
| `launch` | `shortName` | Short name of the instance |
| `launch` | `ref` | Where the link came from `[uncertain: from the name]` |
| `create` | `url` | Path of a local `.vrcw` or `.vrca` test build |

- The scheme test ignores case. Unknown keys are ignored.
- The parser splits on `?`, `&` and `=`. No percent-decoding was seen, so do not encode the `:` and `~` in `id`.
- `create` content gets an id that starts with `local:` and the name `Local Test`. Other file extensions are rejected
  `[disasm 2026.4.1: VRCFlowCommandLine @0x27E444C]`.
- A link gives no access by itself. For how a join is authorised see
  [the join sequence](../protocol/vrchat-join-sequence.md).
- `attach` is not a link action. On desktop only SteamVR controller code uses that string.

```
vrchat://launch?ref=example&id=wrld_00000000-0000-0000-0000-000000000000:12345~region(us)
```

### 8.3 Web launch page

`https://vrchat.com/home/launch?worldId=<wrld_id>&instanceId=<instance with its ~tags>` is the web form. The page then
starts the client through the handler `[uncertain]`. The form comes from a public bug report
(<https://feedback.vrchat.com/bug-reports/p/links-to-public-world-instances-send-users-to-friends-instances>), not from the
decomp, and was not tested.

## 9. Screenshots

### 9.1 Folder and name

| Part | Value | Source |
|---|---|---|
| Default folder on desktop | `VRChat` in the user's Pictures folder | <https://docs.vrchat.com/docs/vrchat-202331> |
| Folder in the iOS build | `Pictures` below a Unity data path | `[disasm 2026.4.1: PictureManager @0x2DE7D30]` |
| Subfolder | `yyyy-MM`, unless `picture_output_split_by_date` is false | `[disasm 2026.4.1: PictureManager @0x2DE7B48]` |
| Override | `picture_output_folder` | `[disasm 2026.4.1: PictureManager @0x2DE9264]` |
| File name | `VRChat_<yyyy-MM-dd_HH-mm-ss.fff>_<width>x<height><suffix>.png` | `[disasm 2026.4.1: obfuscated @0x1AD1988, @0x1AD17F8]` |

The time is local and has milliseconds. The camera passes an empty suffix.

```regex
^VRChat_(?<time>\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d\.\d{3})_(?<width>\d+)x(?<height>\d+)(?<suffix>.*)\.png$
```

This pattern comes from the format string and was not run on local pictures. Saved camera paths are `.json` files named
`VRChat_CameraPath_…` in `VRChat/CameraPaths` in the Documents folder
`[disasm 2026.4.1: PictureManager @0x2DE8E60, obfuscated @0x1AD3104]`.

### 9.2 Metadata

The client adds one PNG `iTXt` chunk with the keyword `XML:com.adobe.xmp`. Its text is an XMP packet
`[disasm 2026.4.1: VRC.UI.Shared obfuscated @0xE1A2C9C (insert), @0xE1A3040 (build)]`. Data that is not PNG is refused with
`ERROR: Raw image data is not in PNG format`.

| Element | Namespace URI | Content |
|---|---|---|
| `xmp:CreatorTool` | `http://ns.adobe.com/xap/1.0/` | `VRChat` |
| `xmp:Author` | same | Display name of the photographer `[uncertain: from the name]` |
| `xmp:CreateDate`, `xmp:ModifyDate` | same | Date and time, .NET round-trip format `o`, for example `2026-01-31T20:15:07.1234567+01:00` |
| `tiff:DateTime` | `http://ns.adobe.com/tiff/1.0/` | Same value and format |
| `dc:title` / `rdf:Alt` / `rdf:li` with `xml:lang="x-default"` | `http://purl.org/dc/elements/1.1/` | Title |
| `vrc:WorldID` | `http://ns.vrchat.com/vrc/1.0/` | World id |
| `vrc:WorldDisplayName` | same | World name |
| `vrc:AuthorID` | same | User id of the photographer `[uncertain: from the name]` |

The build has a matching reader `[disasm 2026.4.1: VRC.UI.Shared obfuscated @0xE1A4760, @0xE1A4A88]`. The builder has no
field for the instance id or for other players. The chunk still shows who took the picture and where: remove it before
posting if that matters. The date text comes from `DateTime.ToString("o", InvariantCulture)`
`[disasm 2026.4.1: DataModel obfuscated @0x30DBCD0]`. The zone part is present only when the time has a known zone.

## 10. Registry (PlayerPrefs)

Unity stores `PlayerPrefs` on Windows in:

```
HKEY_CURRENT_USER\Software\VRChat\VRChat
```

Each value name is `<key>_h<hash>`. The hash is unsigned decimal, 32-bit, over the UTF-8 bytes of the key:

```python
def player_prefs_value_name(key):
    hash_value = 5381
    for byte in key.encode("utf-8"):
        hash_value = (hash_value * 33 & 0xFFFFFFFF) ^ byte
    return f"{key}_h{hash_value}"
```

The formula matched all 1,250 value names of the checked client. 950 were `REG_DWORD` and 300 `REG_BINARY`
`[observed desktop]`. By Unity convention strings are `REG_BINARY`, and ints and floats use `REG_DWORD` `[uncertain: values
were not read]`.

Example keys: `Screenmanager …` and `UnitySelectMonitor` (Unity window state), `LOGGING_ENABLED`, `LocationContext`,
`CustomTrustLevel_<rank>_<permission>` (safety settings). Some values are private, so this page lists none, and a tool should
read only the exact key it needs.

SPEC-GAP: a full list of keys with types and defaults.

## Open questions

- `dir1` for bundles: a local check with a known file id, to settle the difference with VRCX (section 4.3). 70 local file ids
  were tried, but they belong to images. The file id of any world or avatar in the cache would settle it.
- The .NET string hash behind a decimal `dir1` (section 4.3). One known asset URL would settle it.

## Sources

- Decompiled iOS client 2026.4.1 (bundle 2026.4.10100): C# type stubs and arm64 disassembly, cited inline by RVA.
- Files written by a Windows desktop client, read for shape and counts only: five logs, 53 performance logs, 153 cached
  bundles, 500 cached textures, 1,226 moderation records, 1,250 registry value names.
- String literals of a June 2025 desktop build.
- <https://docs.vrchat.com/docs/configuration-file>, <https://docs.vrchat.com/docs/launch-options>,
  read page by page in December 2026. <https://docs.vrchat.com/docs/vrchat-202331> was read through search results.
