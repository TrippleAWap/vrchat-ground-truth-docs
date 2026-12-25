# Desktop vs iOS client differences

Most pages in this section describe the iOS client 2026.4.1 (bundle 2026.4.10100).
This page compares that build with the Windows desktop client, topic by topic, and also lists what was checked and found equal.
It covers rendering, avatars, media, voice, local files and launch options. Networking and server rules are not covered.

## Builds and evidence

| Name here | Build | Used for |
|---|---|---|
| iOS | 2026.4.1 (bundle 2026.4.10100, arm64) | The left side of every comparison. Its evidence is on the linked page |
| Desktop | Windows x64 `GameAssembly.dll`, linked 2026-11-16, 252,490,752 bytes | All `@0x...` addresses on this page |
| Installed desktop | 2026.4.2p3, Unity 6000.0.67f1 | Data files only: `VRChat_Data` settings and the plugin list. No code was read |
| `HIST-2025-06` | Desktop string and type dump of June 2025 | Enum names, and what was added or removed since |

The desktop binary has no readable version string. That it belongs to the 2026.4.1 generation is `[uncertain]`. It is inferred from the link date and from the strings: 51,755 of the 54,190 iOS string literals are also in it.

Tags:

- `[desktop: @0xRVA]`: read in the machine code of the desktop binary. Most method names are obfuscated, so the address is the reference.
- `[installed]`: read in a data file of the installed desktop client.
- `[docs]`: stated only by an official page.
- `[uncertain]`: inferred. `SPEC-GAP:`: a known unknown.

"Not in the binary" means that the string literal is missing from the complete literal table of that build.

## Summary

### What differs

| Topic | iOS 2026.4.1 | Desktop | Evidence |
|---|---|---|---|
| Avatar shaders | Always replaced, on every custom avatar | Replaced on remote avatars only when the shader safety feature is off | `[desktop: @0x228BEC0, @0x2326310]`, [details](#avatar-shaders) |
| Fallback shaders | `VRChat/Mobile/...` | `VRChat/PC/...`, `Unlit/...`, `Standard` | `[desktop: @0x18CD360]` |
| Avatar audio | Always silent | Plays when the audio safety feature is on | `[desktop: @0xE0FD80]`, [details](#avatar-audio) |
| `VRC_AnimatorPlayAudio` | Empty handler | Full handler | `[desktop: @0x1D79AF0, @0x1D7BA70]`, [details](#vrc_animatorplayaudio) |
| Post-processing | Not copied | Copied from the reference camera | `[desktop: @0x8C9DFE0]`, [details](#cameras) |
| Near clip without a reference camera | 0.05 | 0.01 | `[desktop: @0x8CA1850]` |
| Default `MaximumAvatarUncompressedSize` | 26,214,400 (25 MiB) | 524,288,000 (500 MiB) | `[desktop: @0x197C8C0, limits @0xB57C7B0]` |
| Default asset cache size | 4 GB | 30 GB | `[desktop: @0x282D1D0]` |
| Default microphone level, desktop mode | 1.0 | 0.4 | `[desktop: @0x197C8C0]` |
| Voice priority limit key | `voiceMaxPlaybackSourcesMobile` | `voiceMaxPlaybackSourcesPC` | `[desktop: VoicePriorityManager @0x1BC1050]` |
| yt-dlp | Python inside the app | Separate process `Tools/yt-dlp.exe` | `[desktop: @0xE848F0]`, [details](#yt-dlp) |
| `config.json` | No screenshot size keys | `screenshot_res_width`, `screenshot_res_height`, and two more keys | [details](#configjson) |
| Launch options | | Process priority, affinity and a few more | [details](#launch-options) |

### What is the same

| Topic | Shared behaviour | Desktop evidence |
|---|---|---|
| URL allowlists | The video, image and string lists are joined into one | `UrlAllowlistConfig.GetRemoteLists` `[desktop: @0xB429EB0]` |
| Large images | Scaled down, not rejected | `Image.ApplySizeLimit` `[desktop: @0x8E037A0, called @0xB534A5D]` |
| Mirror anti-aliasing | `maximumAntialiasing` is never read. `QualitySettings.antiAliasing` decides | `GetReflectionData` `[desktop: @0xB5B5DB0]` |
| Mirror layers | `(m_ReflectLayers + HardwareObjects)` without `PlayerLocal` and `Water` | `Start` `[desktop: @0xB5AFC90]`, `RenderMirror` `[desktop: @0xB5B39E0]` |
| Mirror resolution | Cap 2048, or 65536 for `Unlimited`. Half and quarter divide by 2 and 4 | `GetAutoResolution` `[desktop: @0xB5B6AC0]` |
| Near clip | Same override modes, clamped to 0.001 to 0.05 | `[desktop: @0x8CA1850]` |
| Opus | 48000 Hz, mono, 960 samples, 24000 bit/s, VoIP, no FEC, packet loss 0 | `[desktop: @0x1BBFA90, @0x1BBFF10]` |
| Voice packets | 62.5 ms send interval, 1020 byte limit, 17 to 1027 bytes accepted, 2000 ms maximum age | `[desktop: @0x1C00B57, @0xE48B20, @0xE3F260]` |
| Maximum avatar download size | 200 MiB on PC, 10 MiB on mobile. The rule is the same code | `[desktop: @0x1983456]` |
| Cache expiry | 30 days (2,592,000 s). A smaller value is ignored | `[desktop: @0x2828050]` |
| Particle limiter defaults (`ps_*`) | All ten values are equal | `[desktop: @0x101F0C0]` |
| Camera resolution keys | 1920 × 1080, clamped to 1280-7680 and 720-4320 | `[desktop: @0x13F3DE0, @0x13F46F0]` |
| Screenshot name and log line | Same format strings | `[desktop: @0x1398210, @0x139C2B0]` |

## Avatar shaders

Compare with [Avatar rendering](avatar-rendering.md#shader-replacement).

### When shaders are replaced

| Avatar | Desktop rule |
|---|---|
| Impostor (kind 9) | Never |
| Remote user | Replaced when `CanUseCustomShaders` is off for that user and no per-user choice overrides it |
| Local user | Only when a flag on `VRCAvatarManager` is set |

The checks are in the safety pass, and again when renderers are updated later `[desktop: @0x228BEC0, @0x2288F40, @0x228A720]`. The feature test is @0x2326310.
That the override is the "Show Avatar" choice is `[uncertain]`.

The local flag is flipped by a one-line method `[desktop: @0x22997A0]`. No caller of that method was found, so its purpose is a `SPEC-GAP:`. Without the flag you see your own avatar with its own shaders.

The rest of the step matches iOS: a finished replacement is reused, missing shaders get a tinted matcap material, internal shaders keep the client's copy, and all others get a fallback `[desktop: @0x1018E10]`.
The material names are the same: `MC_{0}_{1}`, `INT_{0}_{1}_{2}` and `FB_{0}_{1}_{2}`.

### Shader for each VRCFallback tag

The tag is lower-cased and searched for substrings. A missing tag reads as `fallbacknotdefined`. The first matching row wins `[desktop: @0x18CD360]`.

| Order | Tag | Desktop shader |
|---:|---|---|
| 1 | contains `hidden` | `Sprites/Default` with colour (0,0,0,0), so invisible |
| 2 | equals `toonstandard` | `VRChat/Mobile/Toon Standard` |
| 3 | equals `toonstandardoutline` | `VRChat/Mobile/Toon Standard (Outline)` |
| 4 | contains `sprite` | `Sprites/Default` |
| 5 | contains `particle` | `Particles/Additive` if `additive` is also present, else `Particles/Multiply` |
| 6 | contains `matcap` | Built-in matcap material |
| 7 | contains `mobiletoon` | `VRChat/Mobile/Toon Lit` |
| 8 | contains `toon` | See the next table |
| 9 | contains `unlit` | See the next table |
| 10 | contains `vertexlit` | `Legacy Shaders/VertexLit` |
| 11 | anything else | `Standard`, or `Standard (Specular setup)` |

The specular version is used when the old material has one certain property and lacks another. That these are the specular and metallic properties is `[uncertain]`.

| Tag | Extra word | Desktop shader | With `doublesided` |
|---|---|---|---|
| `toon` | `vertexlit` | `Legacy Shaders/VertexLit` | same |
| `toon` | none | `VRChat/PC/Toon Lit` | `VRChat/PC/Toon Lit (Double)` |
| `toon` | `cutout`, `transparent` or `fade` | `VRChat/PC/Toon Lit Cutout` | `VRChat/PC/Toon Lit Cutout (Double)` |
| `unlit` | none | `Unlit/Texture` | same |
| `unlit` | `cutout` | `Unlit/Transparent Cutout` | same |
| `unlit` | `transparent` or `fade` | `Unlit/Transparent` | same |
| `unlit` | any, but the material has no `_MainTex` | `Unlit/Color` | same |

The [public page](https://creators.vrchat.com/avatars/shader-fallback-system) says that `Toon` with `Transparent` or `Fade` becomes a transparent unlit shader. In this binary it becomes the toon cutout shader.

### No tag

Without a tag the client looks at the material. The flags then go through the same table `[desktop: @0x18CD360]`.

| Source | Looks for |
|---|---|
| Shader name, case-sensitive | `Unlit`, `VertexLit`, `Toon`, `Particle`, `Sprite`, `MatCap`, `Additive`, `Transparent`, `Cutout`, `Fade` |
| Exact shader name | `VRChat/Mobile/Toon Lit` |
| Properties | `_Ramp` means toon |
| Keywords | `_ALPHATEST_ON`, `_ALPHABLEND_ON`, `_ALPHAPREMULTIPLY_ON` |

On iOS the transparency flags are used for worlds only. On desktop they also apply to avatars.

## Avatar audio

Both builds put an `AvatarAudioSourceFilter` on the audio sources of an avatar. The filter clears the samples while it is muted `[desktop: OnAudioFilterRead @0xE10610]`.

On desktop the safety pass refreshes every filter `[desktop: @0x228C297, refresh @0xE0FD80]`:

1. Find the player that owns the avatar.
2. Read `CanUseAvatarAudio` for that player `[desktop: @0x232C0F0]`.
3. Allowed: the mute counter is set to 0, so the sound plays.
4. Not allowed: the counter is set to 1 and the source is stopped.

If no player is found, the client only logs `AvatarAudioSourceFilter: Player is null`. The iOS build contains the refresh method but never calls it, see [Avatar rendering](avatar-rendering.md).

## VRC_AnimatorPlayAudio

The fields are on [Avatar animation](avatar-animation.md#27-vrc_animatorplayaudio). iOS installs two empty handlers. Desktop installs real ones `[desktop: @0x240DE90]`.

On state entry `[desktop: @0x1D79AF0]`:

1. Find `Source` from `SourcePath`, relative to the avatar root. If it is not found, the path is cleared and the behaviour does nothing from then on.
2. Clamp the delay to 0 to 60 s.
3. If `StopOnEnter` is set, stop the source when it is playing.
4. Pick a clip, if the clip setting allows a change now.
5. Set volume: a random value between min and max, clamped to 0 to 1.
6. Set pitch: a random value between min and max, clamped to -3 to 3.
7. Set loop.
8. If `PlayOnEnter` is set, the source is active and has a clip, play it after the delay.

The volume, pitch, clip and loop settings each obey their own `ApplySettings` value.

| `PlaybackOrder` | Clip index, `n` clips |
|---|---|
| `Random` | Uniform from 0 to `n - 1`. The same clip can repeat |
| `UniqueRandom` | Uniform from 0 to `n - 2`, plus 1 if the result is at or above the last index. Never repeats |
| `Roundabout` | Last index + 1, back to 0 at the end |
| `Parameter` | The parameter's integer value, clamped to 0 to `n - 1` |

On state exit, `StopOnExit` runs first, then `PlayOnExit` with no delay `[desktop: @0x1D7BA70]`.

## Cameras

Compare with [Reference camera](world-rendering.md#reference-camera).

### Copied properties

Desktop copies the near clip, far clip, clear flags, background colour and HDR flag, like iOS `[desktop: @0x8CA20D0]`. The defaults without a reference camera are far clip 1000, skybox, black and HDR on. Only the near clip default differs:

| Near clip step | iOS | Desktop |
|---|---|---|
| Override mode 0 | reference near, else 0.05 | reference near, else 0.01 |
| Override mode 1, dynamic | `min(near, max(far / 1000000, 0.001))` | same |
| Override mode 2 | 0.001 | same |
| Final clamp | 0.001 to 0.05 | same |

### Post-processing

After the properties above, desktop also handles the `PostProcessLayer` (Unity Post Processing v2) `[desktop: @0x8C9DFE0]`:

1. Remove the layer that the client camera has now `[desktop: @0x8C9DF20]`.
2. If there is no reference camera, or it has no `PostProcessLayer`, stop. The client camera then has no post-processing.
3. Add a layer to the client camera and copy the public settings from the reference one, through reflection `[desktop: @0x3156E00]`.
4. Set the volume trigger. If the reference layer used its own transform, the new layer uses the client camera's transform. Any other trigger is kept.
5. If anti-aliasing is mode 3 (temporal), set it to 0 (none).
6. Load the default resources from `PostProcessing/DefaultPostProcessResources`.

The function is used for the main camera and for the photo camera `[desktop: @0x8CA2DD0, @0x8CA28C0]`.
Volumes in the world need no copy. They work through the layer.

### Stereo mode

| Item | Value | Evidence |
|---|---|---|
| `StereoRenderingMode` | 2 | `[installed]` `StreamingAssets/SteamVR/OpenVRSettings.asset` |
| Name of value 2 | `SinglePassDoubleWide` | `HIST-2025-06` enum `OpenVRSettings.StereoRenderingModes` (0 `MultiPass`, 1 `SinglePassInstanced`) |

So the installed desktop client asks SteamVR for single-pass double-wide: both eyes are drawn side by side into one wide texture in one pass. Whether every headset path uses this setting was not checked.

## Mirrors

No difference was found in `VRC_MirrorReflection`. The class defaults, the `ARGBHalf` target with a 24-bit depth buffer, the culling mask, the resolution rules and the two shader globals match [World rendering](world-rendering.md).

`maximumAntialiasing` has the default 4 and no method of the class reads it, on both builds. The [public page](https://creators.vrchat.com/worlds/components/vrc_mirrorreflection) describes it as a limit.

## Avatar size limits

| Setting | iOS default | Desktop default |
|---|---|---|
| `MaximumAvatarDownloadSize` | 10 MiB | 200 MiB (209,715,200) |
| `MaximumAvatarUncompressedSize` | 25 MiB, a constant | 500 MiB (524,288,000), the PC upload limit |

The desktop constructor asks the shared limit function for "avatar, not mobile, uncompressed" `[desktop: @0x1983619]`. See [Avatar performance](avatar-performance.md).

## Dynamics and Burst

PhysBones, contacts and constraints exist in two forms: Burst-compiled native code and a managed fallback.

| Finding | Evidence |
|---|---|
| The managed fallback is in the desktop binary, for example eight `VRCConstraintJob` methods and `ContactManager` proximity, all with the ending `$BurstManaged` | `[desktop: @0x8D99AF0 to @0x8D99F30, @0x8DBA130]` |
| The native code ships next to it as `Plugins/x86_64/lib_burst_generated.dll`, 461,728 bytes | `[installed]` |

Unity loads the native version when the library is present, so the managed code normally does not run `[uncertain]`. The two were not compared.

## Media

### yt-dlp

Compare with [Remote content](remote-content.md#the-bundled-resolver). Desktop starts a process `[desktop: launcher @0xE848F0, format @0xF40AA0]`:

```text
Tools/yt-dlp.exe --no-check-certificate --no-cache-dir --rm-cache-dir
  -f "(mp4/best)[height<=?{maximumResolution}][height>=?64][width>=?64]{suffix}"
  --get-url "{url}"
  --exp-allow "{exact allowlist}" --wild-allow "{wildcard allowlist}"
```

It is one line in reality. `Tools` is below the client's data folder.

| Part | Rule |
|---|---|
| Format string and suffix | Same as iOS |
| URL | Quotes and backslashes are escaped |
| `--exp-allow`, `--wild-allow` | Added by VRChat to its own yt-dlp build. Present when "Allow Untrusted URLs" is off |
| With untrusted URLs on | Lists are left out, except in public instances, where the world's own URL list is added to the exact list `[uncertain]` in the exact conditions |
| `player.vimeo.com` and `broadcast.unity.com` with `.m3u8` | Skips yt-dlp, same as iOS |
| Output | Lines that start with `WARNING` are ignored |

| Message | Meaning |
|---|---|
| `No URLs found` | yt-dlp printed no address |
| `Failed to launch URL Resolver` | The process did not start |
| `ERROR: Disallowed URL:` | yt-dlp refused the address. Handled as `AccessDenied` |

**Updates.** At start the client checks the SHA-1 of the file against `/config` `player-url-resolver-sha1`. If it differs, it downloads `https://assets.vrchat.com/player-url-resolver/<version>/yt-dlp.exe` and logs `URL Resolver: Downloaded version` `[desktop: @0x20113C0]`. iOS unpacks a copy from the app instead.

### Allowlists and images

The three `/config` lists `urlList`, `imageHostUrlList` and `stringHostUrlList` are joined on desktop too. A host that is allowed for images is therefore also allowed for videos and strings.
Images above the limit are resized before use. The limit is a field that the caller sets. The value 2048 was read on iOS only.

## Voice

The codec, the packet rules and the send interval are the same, see [Voice audio](voice-audio.md). These defaults were compared `[desktop: settings constructor @0x197C8C0]`:

| Setting key | iOS | Desktop |
|---|---|---|
| `VRC_INPUT_MIC_MODE` | 1 (Toggle) | 1 (Toggle) |
| `VRC_INPUT_MIC_ENABLED` | false | false |
| `VRC_INPUT_MIC_ON_JOIN` | 0 | 0 |
| `VRC_INPUT_MIC_LEVEL_DESK` | 1.0 | **0.4** |
| `VRC_INPUT_MIC_LEVEL_VR` | 0.8 | 0.8 |
| `VRC_INPUT_MIC_NOISE_GATE` | 0.01 | 0.01 |
| `VRC_INPUT_MIC_NOISE_SUPPRESSION` | false | false |

The voice priority manager works the same way but reads `voiceMaxPlaybackSourcesPC`. The fallback is 0, and 0 or less turns the limit off `[desktop: @0x1BC1050]`.

## Local files and start-up

### config.json

All keys in [Local files](../client/local-files.md) are also read on desktop. These are read on desktop only:

| Key | Type | Default and limits | Evidence |
|---|---|---|---|
| `screenshot_res_width` | int | 1920, clamped to 1280-3840 | `[desktop: @0x20C6440, @0x20C6380]` |
| `screenshot_res_height` | int | 1080, clamped to 720-2160 | same |
| `unsupported_sofa_hrtf_override` | string | Unset. Path of a SOFA file that replaces the head-related audio filter | `[desktop: @0x8C92870]` |
| `eos_verbose_logging` | bool | false. Not in the iOS binary | `[desktop: @0x1E47360]` |

`cache_size` must be above 30 GB. A smaller value logs `Custom cache size cannot be smaller than: 30.00GB. Using the default instead.` `[desktop: @0x282D1D0]`

### Launch options

Every option in the iOS binary is also in the desktop binary. These are extra:

| Option | Values | Effect | Evidence |
|---|---|---|---|
| `--process-priority=` | -2 to 2 | -2 idle, -1 below normal, 0 normal, 1 above normal, 2 high | `[desktop: @0x223F200, mapping @0x2238EF0]` |
| `--main-thread-priority=` | -2 to 2 | Priority of the main thread. Logs `Main thread priority set to` | `[desktop: @0x223F200]`, range `[docs]` |
| `--affinity=` | hexadecimal mask | Limits the CPU threads | read for analytics `[desktop: @0x1CA45B0]`, effect `[docs]` |
| `--skip-registry-install` | | Does not register the `vrchat://` handler | `[desktop: @0x1EB9FB0]`, effect `[docs]` |
| `--enable-amd-stutter-workaround` | | Turns on `WorkaroundAMDStutterBug` | `[desktop: @0x2431500]` |
| `--user-affinity` | | `[uncertain]`. The functions that use it have no caller that was found | `[desktop: @0x108ACC0]` |

`--startup-begin-ts=` is read on desktop `[desktop: @0x1C8F690]`. iOS has the string but no reader.

Changes since June 2025:

| Change | Options |
|---|---|
| Not in the binary any more | `--enable-debug-gui`, `--campaign-override=`, `--item-override`, `--disable-amd-stutter-workaround` |
| New on both platforms | `--always-wait-on-instance-exit`, `--disable-inventory-effect-cache`, `--enforce-world-server-checks`, `--error-world`, `--watch-inventory-effects` |

The [public page](https://docs.vrchat.com/docs/launch-options) still lists `--enable-debug-gui`.

### vrchat:// links

The link parser knows two actions, `launch` and `create`, and the keys `url`, `id`, `shortName` and `ref` `[desktop: @0x1EBE660]`. This is the same as iOS. The string `attach` is used only by SteamVR controller model code, so it is not a link action in this build.

### Screenshots

| Part | Value | Evidence |
|---|---|---|
| Name | `VRChat_{time}_{width}x{height}{suffix}` | `[desktop: @0x1398210]` |
| Time format | `yyyy-MM-dd_HH-mm-ss.fff`, local time | same |
| Log line | `[VRC Camera] Took screenshot to: <path>` | `[desktop: @0x139C2B0]` |
| Default folder | `VRChat` in the user's Pictures folder | `[docs]` (<https://docs.vrchat.com/docs/vrchat-202331>) |

## Rules for a desktop-like client

1. Keep the original avatar shaders. Replace them only for users whose shader feature is off, with the desktop table above.
2. Play avatar audio only when the audio feature is on.
3. Copy the `PostProcessLayer` of the reference camera, and never use temporal anti-aliasing.
4. Use a near clip of 0.01 when the world has no reference camera.
5. Use the PC avatar limits: 200 MiB download and 500 MiB uncompressed.

## Open questions

- `SPEC-GAP:` the exact version of the desktop binary. A log line from the same build would settle it.
- `SPEC-GAP:` who flips the local avatar's shader flag (@0x22997A0).
- `SPEC-GAP:` the exact conditions for passing the allowlists to yt-dlp when untrusted URLs are allowed.
- `SPEC-GAP:` which stacked cameras desktop ships. The desktop asset files were not read for this.
- `SPEC-GAP:` the native Burst code was not compared with the managed fallback.
- `SPEC-GAP:` the stereo mode of headsets that do not go through SteamVR.
- `SPEC-GAP:` Android values. Nothing on this page was checked on Quest or Android phones.

## Sources

- `GameAssembly.dll` of the Windows client, linked 2026-11-16: machine code, method names and all 56,099 string literals.
- The installed Windows client 2026.4.2p3: `OpenVRSettings.asset` and the plugin list.
- Desktop dump of June 2025: enum names and string literals.
- iOS 2026.4.1 values: the pages linked in each section. The iOS near clip default was read again at @0xB549498.
- <https://docs.vrchat.com/docs/launch-options>
- <https://docs.vrchat.com/docs/configuration-file>
- <https://creators.vrchat.com/avatars/shader-fallback-system>
- <https://creators.vrchat.com/worlds/components/vrc_mirrorreflection>
