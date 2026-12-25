# Voice chat and spatial audio

This page follows a voice from the microphone to the listener's ear: capture, Opus settings, the event 1 byte layout, playback buffering, volume, limits, falloff and lip sync. It also covers avatar and world audio sources, because they share the same spatializer. The main source is the iOS client 2026.4.1 (bundle 2026.4.10100): type declarations from the decomp, behaviour from the arm64 machine code, and curve data from the shipped player assets. Desktop and Quest builds may differ. Known platform switches are marked.

Tags:

- `[decomp 2026.4.1: ...]`: field, enum or constant read in the decomp.
- `[disasm 2026.4.1: ... @0xRVA]`: read in machine code. Many method names are obfuscated, so the address is the reference. A bare `@0xRVA` in a table has the same meaning.
- `[asset 2026.4.1: ...]`: read from the player data that ships in the app.
- `[docs]`: only stated by the official creator docs.
- `[uncertain]`: inferred. `SPEC-GAP`: known unknown. `HIST-`: older build.

## Numbers at a glance

| Item | Value | Source |
|---|---|---|
| Codec | Opus, 48000 Hz, mono, 20 ms (960 samples), 24000 bit/s, VoIP mode | codec init @0x24B9FBC, constants @0x10843170 |
| Frame | `u16 LE` sequence, `u16 LE` size, Opus bytes | write @0x2FA4868, read @0x2FA3AD4 |
| Packet | `i32 LE` server time, then frames to the end | send @0x22449EC |
| Send interval | 62.5 ms (16 packets per second), so about 3 frames each | written @0x26069E8 |
| Sender size limit | 1020 bytes in total | @0x2244D70, @0x2244D7C |
| Receiver size limit | 17 to 1027 bytes | @0x224A228 |
| Maximum packet age | 2000 ms | @0x224A280 |
| Default voice range | far 25 m, near 0 m, gain 15 dB | `PlayerAudioManager` reset @0x12941BC |
| Voice priority limit | `/config` `voiceMaxPlaybackSourcesMobile` on mobile. 0 means no limit | @0x24BA93C, @0x24BBB70 |

## Pipeline

1. `USpeaker` reads the microphone clip in blocks of 960 samples.
2. Optional RNNoise noise suppression.
3. Noise gate and mute check.
4. Microphone level is applied, then Opus encodes one frame.
5. Frames are collected and sent as Photon event 1.
6. The receiver checks distance, size, age and order, then voice priority and mute.
7. Opus decodes. Up to two lost frames are concealed.
8. Samples go into a 10 second ring clip on an `AudioSource`.
9. Audio filters run: auto level, lip sync, low-pass, per-player volume.
10. Steam Audio spatializes the source with the player's gain, near, far and radius.

The filter order in step 9 is the component order on the `USpeak` object of the `VRCPlayer` prefab. `[asset 2026.4.1: resources.assets, USpeak]`

## Capture

| Item | Value | Source |
|---|---|---|
| Sample rate | 48000 Hz | `[decomp 2026.4.1: Assembly-CSharp/USpeaker.cs]` |
| Block size | 960 samples, 20 ms | `[disasm 2026.4.1: USpeaker capture @0x22463D4]` |
| Missing data | logs "Missing microphone sample data for more than 10 frames" | same |
| Start failure | falls back to the system default device | `[disasm 2026.4.1: USpeaker microphone start @0x224352C]` |

The frame sequence number is `(captured sample position / 960) & 0xFFFF`. It keeps advancing while nothing is sent, so a gap in the sequence can be silence as well as loss. `[disasm 2026.4.1: USpeaker capture @0x22463D4]`

### Microphone settings

Defaults come from the client settings constructor. `[disasm 2026.4.1: settings constructor @0x21975B8]`

| Setting key | Default | Meaning |
|---|---|---|
| `VRC_INPUT_MIC_ENABLED` | false | microphone on or off |
| `VRC_INPUT_MIC_MODE` | 1 | 0 Push to Talk, 1 Toggle, 2 Always On, 3 Always Off |
| `VRC_INPUT_MIC_ON_JOIN` | 0 | 0 Keep Last State, 1 Default On, 2 Default Off |
| `VRC_INPUT_MIC_LEVEL_DESK` | 1.0 (desktop build 0.4) | input gain on desktop |
| `VRC_INPUT_MIC_LEVEL_VR` | 0.8 | input gain in VR |
| `VRC_INPUT_MIC_NOISE_GATE` | 0.01 | gate threshold |
| `VRC_INPUT_MIC_NOISE_SUPPRESSION` | false | RNNoise on or off |
| `VRC_MIC_ICON_VISIBILITY` | 1 | 0 Always On, 1 On Activity, 2 When Muted |

The option names come from the settings page, which pairs each label with its value. `[disasm 2026.4.1: VRC.UI.Element.MicrophoneSettings @0xE149F24]` Mobile stores its own mode under `VRC_ANDROID_MIC_MODE`, default 0.

The selected device is stored under `VRC_INPUT_MIC_DEVICE_NAME`.

### Processing before the encoder

The steps below run in this order. `[disasm 2026.4.1: USpeaker ProcessEncodeAsync @0x2263A34]`

1. **Noise suppression**, only when the setting is on. A small gate opens first (RMS 0.002 or peak 0.004, held for 250 ms), then RNNoise runs. Samples are scaled by 32767 for RNNoise. `[disasm 2026.4.1: @0x2247494]`
2. **Level meter.** RMS and peak are measured. `[disasm 2026.4.1: @0x24B8414]`
3. **Noise gate.** The gate opens when RMS is at least `T`, or peak is at least `2T`, and stays open for 250 ms. `T` is the noise gate setting. `T = 0` turns the gate off. `[disasm 2026.4.1: @0x24B9CDC]`
4. **Mute.** A frame is encoded only when the gate is open and the microphone is enabled.
5. **Gain.** The gain is the microphone level times a global fade factor (see [Volume](#volume-and-mute)). At a gain of about 0 nothing is encoded. A gain within 0.01 of 1 is not applied. `[disasm 2026.4.1: @0x24B849C]`
6. After the gate closes, silence is fed to lip sync for 1000 ms. The encoder is then reset.

There is no silence frame on the wire. A muted or silent player sends no voice frames at all.

## Opus settings

`[disasm 2026.4.1: codec init @0x24B9FBC]`. The constants at 0x10843170 are {960, 48000, 24000, 2048}.

| Setting | Value |
|---|---|
| Sample rate | 48000 Hz |
| Channels | 1 |
| Frame size | 960 samples (20 ms). The encoder wrapper refuses any other length |
| Bitrate | 24000 bit/s (`BitRate_24K = 24000`) |
| Application | 2048, `OPUS_APPLICATION_VOIP` |
| Output buffer | 4000 bytes |
| Encode and decode calls | `opus_encode_float`, `opus_decode_float` |

At 24 kbit/s an average frame is about 60 bytes, plus the 4 byte frame header. This is arithmetic, not a capture.

The enum names `BitRate_24K = 24000` and `Delay_20ms = 20` also exist with the same values in the desktop dump of June 2025 and the Quest dump of March 2022. `[decomp 2026.4.1; HIST-2025; HIST-2022: OpusCodec]`

### Control requests

These are all the `opus_encoder_ctl` and `opus_decoder_ctl` requests in the wrapper.

| Request | Name | Value used | Wrapper |
|---:|---|---|---|
| 4002 | `OPUS_SET_BITRATE` | 24000 | 0x1339F64 |
| 4012 | `OPUS_SET_INBAND_FEC` | 0 (off) | 0x133B3C8 |
| 4014 | `OPUS_SET_PACKET_LOSS_PERC` | 0 | 0x133A75C |
| 4028 | `OPUS_RESET_STATE` (encoder) | no argument | 0x133B5E8 |
| 4028 | `OPUS_RESET_STATE` (decoder) | no argument | 0x1337A60 |
| 4010 | `OPUS_SET_COMPLEXITY` | present, never called | 0x133B060 |
| 4003, 4011, 4013, 4015 | encoder getters | present, never called | |
| 4034, 4045 | decoder gain set and get | present, never called | 0x13389FC (set) |

DTX (4016), VBR (4006), bandwidth (4008) and signal type (4024) have no wrapper, so libopus defaults apply. The decoder is always called with its FEC flag off.

## Event 1 on the wire

This layout is confirmed from both the writer and the reader. All fields are little-endian. The client copies them with native-order conversions and no byte swap.

```cpp
struct VrcVoiceFrame {
    le16 sequence;           // 0x00 capture position / 960, wraps
    le16 size;               // 0x02 Opus byte count
    VAR(u8, opus, size);     // 0x04
};

struct VrcVoicePacketCurrent {
    lei32 server_time;       // 0x00 PhotonPeer.ServerTimeInMilliseconds at send
    VAR(VrcVoiceFrame, frames, "until end of buffer");
};
```

| Part | Writer | Reader |
|---|---|---|
| Server time | @0x2FFCAF8, used by the sender @0x22449EC | receive @0x2249E0C |
| Frame | @0x2FA4868, called @0x2244F90 | @0x2FA3AD4, called @0x2241ED0 |

There is no actor number in the payload. The struct names are the ones used in [the event format page](../protocol/vrchat-photon.md).

### Sending

| Rule | Value | Source |
|---|---|---|
| Interval | at least 0.0625 s between sends | written @0x26069E8, compared @0x2244D0C |
| Buffer | 1024 bytes | `[decomp 2026.4.1: USpeaker.cs]` |
| Packing | the packet, header included, stays at or below 1020 bytes | @0x2244D7C |
| Oversized frame | skipped when its size plus 4 is above 1020 | @0x2244D70 |
| Event | code 1, `byte[]` | `[disasm 2026.4.1: @0x2240210]` |
| No receivers | not sent, logs "USpeakOnSerializeAudio: no receivers, not sending! {0} bytes" | same |
| Delivery mode | 2, `UnreliableUnsequenced` | static `SendOptions` @0x224C628 |
| Channel | 1 | same |
| Encrypt flag | true | same |

62.5 ms divided by 20 ms gives 3.1, so a steady speaker sends about 3 frames per packet.

### Receive checks

`[disasm 2026.4.1: USpeaker ReceiveVoiceInternal @0x2249E0C]`

| Check | Result when it fails |
|---|---|
| Voice object is initialised | dropped, "Not initialized" |
| Distance from speaker to listener is within the voice far distance | dropped, "Distance too far" |
| Length is 17 to 1027 bytes | dropped, "Malformed Voice Packet Dropped" |
| Packet time is at most 2000 ms old | dropped, "discarding old timestamp packet" |
| Packet time is not older than the last accepted packet | dropped, "discarding OOO packet". Not checked when the last packet came more than 120 s ago |

The decode step then drops the packet if the global fade factor is 0, if [voice priority](#voice-priority) refuses it, or if the player is muted. `[disasm 2026.4.1: USpeaker DecodeAudio @0x22416B4]`

The distance check runs before decoding and uses the current far value.

### Lost frames

- `missing = sequence - last sequence - 1`. If the result is negative, 0xFFFF is added, so a gap across the wrap is counted one frame too short. `[disasm 2026.4.1: @0x22416B4]`
- At most 2 missing frames are concealed, by calling the Opus decoder without data. `[disasm 2026.4.1: @0x1338B08]`
- The last sequence starts at -1 and is not reset when playback stops. The sender's counter keeps running during silence. So the first packet after a pause of two or more frames is always treated as a loss: two concealed frames are played before the new speech. The same normally happens with the first packet of a new speaker. `[disasm 2026.4.1: @0x2241F3C to @0x2242014]`
- In-band FEC is not used.
- If decoded samples contain NaN or infinity, the decoder is reset: "Detected invalid decoder state reset decoder".

## Playback buffer

| Item | Value | Source |
|---|---|---|
| Clip | mono, 48000 Hz, 480000 samples (10 s), looped | @0x22483BC |
| Silence written after each frame | 24000 samples (0.5 s) | @0x224B000 |
| Overflow | buffer is cleared, "playback buffer FULL" | same |
| Start delay | `2 * jitter + 63 ms + ceil(smoothDeltaTime * 1000)` | @0x224984C |
| Stop | when no buffered samples remain | @0x2240554 |

The log text names the delay parts "jit", "send delay" and "dt". The 63 ms part matches the send interval. The jitter number comes from the Photon peer. That it is Photon's round trip time variance is `[uncertain]`, from the label. The delay sets when playback starts. No code that stretches or shortens audio during playback was found.

## Voice priority

`VoicePriorityManager` limits how many voices are decoded at once. `[decomp 2026.4.1: Assembly-CSharp/VRC/Audio/Voice/VoicePriorityManager.cs]`

The limit is `/config` key `voiceMaxPlaybackSourcesMobile`, with a fallback of 0. Negative values become 0. At 0 the manager is off and every voice passes. `[disasm 2026.4.1: @0x24BA93C, @0x24BAABC]`

Each speaker gets a score from 0 to 1. `[disasm 2026.4.1: @0x24BB91C, @0x24BD164]`

```text
if distance < 0.1 m: score = 1
d         = dot(listener forward, direction to speaker)
direction = d >= 0.5 ? 1 : 0.7 + 0.3 * clamp01((d + 1) / 1.5)
range     = clamp01((far - distance) / (far - near)) ^ 2
score     = clamp01(direction * range)
```

- A speaker counts as active for 0.25 s after it was last let through. Active speakers sort before inactive ones. `[disasm 2026.4.1: @0x24BBF54, @0x24BC98C]`
- An active speaker must beat another active speaker by more than 0.2 to move ahead of it. This stops rapid swapping. `[disasm 2026.4.1: @0x24BC98C]`
- A packet is decoded when the speaker's rank, counted from 0, is below the limit. `[disasm 2026.4.1: @0x24BBB70]`

`VRCInputSetting` also has a `VoicePrioritization` entry, value 11. `[decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRCInputSetting.cs]` It does nothing in this build. Reading it always gives false, writing it is ignored, and no setting key for it exists. `[disasm 2026.4.1: VRCInputManager getter @0x2A8E190, setter @0x2A8F520]` Only the `/config` limit controls voice priority.

## Volume and mute

The per-player gain is one multiplication. `[disasm 2026.4.1: @0x24BE854]`

```text
target = player volume * global fade * earmuff factor
```

- **Player volume** starts at 1.0 for remote players. `[disasm 2026.4.1: @0x24BEB88]` See [the per-player slider](#per-player-slider).
- **Global fade** is one static value for all voices. The world join flow sets it to 0 and later moves it back in steps. `[disasm 2026.4.1: VRCFlowManagerVRC @0x285EF0C, @0x2842B28]` While it is 0, received voice is dropped and the local microphone is not encoded.
- **Ramp.** A full step takes 0.75 s when rising and 0.25 s when falling. `VoiceVolumeFilter` interpolates the gain across each audio block. `[disasm 2026.4.1: @0x24BE854, @0x24C0778]`
- **Mute** of a remote player is checked before decoding.

### Per-player slider

| Item | Value | Source |
|---|---|---|
| Range | 0 to 1, in steps of 0.05, shown as a percentage | `[asset 2026.4.1: resources.assets, ProfileVoicePanel]` |
| Snap | a value within 0.015 of 1 becomes 1 | `[disasm 2026.4.1: @0xE35C648]` |
| Curve | linear up to 1. Values above 1 are squared, but the slider cannot reach them | same |
| Lower limit | 0.8 for users with moderation powers, else 0 | same, test @0x2407CE8 |
| Muted user | shows 0 | same |
| Storage | a dictionary in memory, from user id to volume | set @0x175B108, get @0x175B1BC |

No code writes the dictionary to a file or to `PlayerPrefs`. The volumes are therefore kept across worlds, but not after the client closes. "Reset the volume of other users" clears the dictionary. `[disasm 2026.4.1: @0x175D944, called @0x2162410]` On your own profile the same slider sets the microphone level.

### Auto level

`VoiceVolumeAutoLevel` runs first in the filter chain. `[disasm 2026.4.1: @0x24BD4E8]`

| Input block | Gain applied |
|---|---|
| RMS above 0.0325 | `1 / RMS`, so the block leaves at about RMS 1.0 |
| RMS at or below 0.0325 | moves slowly back to 30.77 (`1 / 0.0325`, about +29.8 dB) |
| RMS at or below 0.0000001 | block unchanged |

The recovery step per block is `g = g * 0.998 + 0.002`, where `g = 1` is full gain. This stage is a compressor with a fixed make-up gain. The spatializer takes 20 dB back out (see [Applying gain](#applying-gain)).

### Earmuffs

Defaults: `[disasm 2026.4.1: settings constructor @0x21975B8]`

| Setting key | Default |
|---|---|
| `VRC_EARMUFF_MODE` | false |
| `VRC_EARMUFF_MODE_AVATARS` | true |
| `VRC_EARMUFF_MODE_VISUAL_AIDE` | true |
| `VRC_EARMUFF_MODE_RADIUS` | 3.0 |
| `VRC_EARMUFF_MODE_FALLOFF` | 1.0 |
| `VRC_EARMUFF_MODE_REDUCED_VOLUME` | 0.2 |
| `VRC_EARMUFF_MODE_CONE_VALUE` | 0 |
| `VRC_EARMUFF_MODE_OFFSET_VALUE` | 1.0 |
| `VRC_EARMUFF_MODE_FOLLOW_HEAD` | 0 |
| `VRC_EARMUFF_MODE_LOCK_ROTATION` | false |

With cone value 0 the shape is a sphere. `[disasm 2026.4.1: @0x2214C6C, @0x2214308]`

```text
R = radius, F = falloff, r = reduced volume, d2 = squared distance
v = 1                                                     inside R
v = r + (1 - r) * ((R + F)^2 - d2) / ((R + F)^2 - R^2)    between R and R + F
v = r                                                     outside R + F
factor = r + (1 - r) * v
```

The reduced volume is applied twice. With the default 0.2 the factor outside the sphere is 0.36, not 0.2. A non-zero cone value uses a cone-shaped test @0x22145F0.

### Channel volumes

Defaults: `[disasm 2026.4.1: settings constructor @0x21975B8]`

| Setting key | Default |
|---|---|
| `AUDIO_MASTER_STEAMAUDIO` | 1.0 |
| `AUDIO_UI_STEAMAUDIO` | 1.0 |
| `AUDIO_GAME_SFX_STEAMAUDIO` (world) | 0.4 |
| `AUDIO_GAME_VOICE_STEAMAUDIO` | 0.84 |
| `AUDIO_GAME_AVATARS_STEAMAUDIO` | 0.84 |
| `AUDIO_GAME_PROPS_STEAMAUDIO` | 1.0 |

Each has an enabled key without the suffix, for example `AUDIO_GAME_VOICE_ENABLED`, default true. The value drives an exposed parameter of the audio mixer. The parameter name is the setting key without `_STEAMAUDIO`. `[disasm 2026.4.1: VRCAudioManager @0x2B5EEE8]`

| Value `v` | Mixer level |
|---|---|
| 0 or disabled | lowest float value (silent) |
| up to 1 | `10 * log2(v)` dB, so half is -10 dB |
| above 1 | `10 * log2(2 * (v - 0.75)) + 10` dB |

`[disasm 2026.4.1: VRCAudioManager @0x2B5E8F0, @0x2B5E93C]`

The mixer groups are `Master`, `UI`, `World`, `Voice`, `Avatars`, `Props` and `Reverb`. `[asset 2026.4.1: sharedassets0.assets, VRChatAudioMixer_AUTOGENERATED]`

### Mixer effects

Values from the same asset. The asset stores numbers without labels. The columns were assigned from the parameter order of Unity's Duck Volume effect `[uncertain]`. Its side-chain mix is 0, so it works as a plain compressor.

| Group | Effect, in order | Threshold | Ratio | Attack | Release | Knee |
|---|---|---:|---:|---:|---:|---:|
| `Avatars` | compressor, before the group volume | -2 dB | 10:1 | 4 ms | 40 ms | 4 dB |
| `Voice` | three EQ bands, see below | | | | | |
| `Voice` | compressor 1 | -15 dB | 4:1 | 5 ms | 80 ms | 5 dB |
| `Voice` | compressor 2 | -12.5 dB | 1.8:1 | 300 ms | 600 ms | 8 dB |
| `Voice` | limiter, after the group volume | 0 dB | 10:1 | 4 ms | 40 ms | 2 dB |

The avatar compressor has no make-up gain. Both groups also send to `Reverb`.

The voice EQ is controlled by the `/config` value `audioConfig.eq`, called `e` here and limited to 0 to 1. `[disasm 2026.4.1: VRCSteamAudioManager @0xB540308]` It starts at 0.42. `[disasm 2026.4.1: @0xB543D44]`

| Centre | Width | Mixer parameter | Gain | At 0.42 |
|---:|---:|---|---|---:|
| 20000 Hz | 2.7 octaves | `EQ_GAIN_HF` | `1 - 0.3 * e` | 0.874 |
| 7900 Hz | 1.6 octaves | `EQ_GAIN_SIB` | `1 - 0.25 * e` | 0.895 |
| 2250 Hz | 2.3 octaves | `EQ_GAIN_VOICE` | `1 + 0.3 * e` | 1.126 |

## Player audio settings

`PlayerAudioManager` on each player holds the voice values and the avatar audio limits. `[decomp 2026.4.1: Assembly-CSharp/PlayerAudioManager.cs]` The defaults apply when the world has no global override. `[disasm 2026.4.1: @0x12941BC]`

| `VRCPlayerApi` setter | Offset | Default | Clamp in the client setter |
|---|---:|---|---|
| `SetVoiceGain` | 0x24 | 15 dB | 0 to 24 |
| `SetVoiceDistanceFar` | 0x28 | 25 m | none |
| `SetVoiceDistanceNear` | 0x2C | 0 m | none |
| `SetVoiceVolumetricRadius` | 0x30 | 0 m | none |
| `SetVoiceLowpass` | 0x34 (stored inverted) | on | |
| `SetAvatarAudioGain` | 0x38 | 10 dB | none |
| `SetAvatarAudioFarRadius` | 0x3C | 40 m | none |
| `SetAvatarAudioNearRadius` | 0x40 | 40 m | none |
| `SetAvatarAudioVolumetricRadius` | 0x44 | 40 m | none |
| `SetAvatarAudioForceSpatial` | 0x48 | false | |
| `SetAvatarAudioCustomCurve` | 0x49 | true | |

Setters: `[disasm 2026.4.1: InternalSDKPlayer @0x28AB1B0, @0x28A9CE4 and others]`. SDK names are matched to the obfuscated setters by the field they write.

Special cases when voice values are applied. `[disasm 2026.4.1: @0x1293850]`

- Far at or below 0 sets the gain to -1000 dB. Voice packets are also dropped by the distance check.
- Gain at or below 0 is replaced by **15 dB**. `SetVoiceGain(0)` therefore gives the default gain.

### Differences from the creator docs

The [Player Audio](https://creators.vrchat.com/worlds/udon/players/player-audio) page disagrees with the client on these values.

| Item | Docs | Client 2026.4.1 |
|---|---|---|
| Avatar near radius default | 0 m | 40 m |
| Avatar volumetric radius default | 0 m | 40 m |
| Avatar custom curve default | off | on |
| Voice gain 0 dB | in the valid range | replaced by 15 dB |

The avatar numbers are upper limits, not values that are applied. ClientSim also uses 40 for the near and volumetric limits. `[ClientSim: Runtime/Player/PlayerData/ClientSimPlayerAudioData.cs]`

### Low-pass filter

The voice prefab has an `AudioLowPassFilter` with a distance curve. The cutoff column assumes that the curve is a fraction of 22000 Hz, the top of Unity's range `[uncertain]`.

| Distance / max distance | Curve value | Cutoff |
|---:|---:|---:|
| 0 | 0.680 | 14960 Hz |
| 0.518 | 0.173 | 3797 Hz |
| 1 | 0.039 | 858 Hz |

`[asset 2026.4.1: resources.assets, VRCPlayer prefab]`

On mobile platforms the filter is switched off when the player is set up, so `SetVoiceLowpass` does nothing there. `[disasm 2026.4.1: @0x1293D88, Application.isMobilePlatform]`

### VRC_PlayerAudioOverride

This component sets the same values for everyone or for a trigger region. `[decomp 2026.4.1: VRCSDK2/VRCSDK2/VRC_PlayerAudioOverride.cs]` Defaults: `[disasm 2026.4.1: constructor @0xEBB7694]`.

| Field | Offset | Default | Tooltip |
|---|---:|---|---|
| `VoiceGain` | 0x20 | 15 | 0 to 24 dB |
| `VoiceFar` | 0x24 | 25 | m |
| `VoiceNear` | 0x28 | 0 | m |
| `VoiceVolumetricRadius` | 0x2C | 0 | m |
| `VoiceDisableLowpass` | 0x30 | false | |
| `AvatarGainLimit` | 0x34 | 10 | 0 to 24 dB, negative to mute |
| `AvatarFarLimit` | 0x38 | 40 | m, 0 to mute |
| `AvatarNearLimit` | 0x3C | 40 | m |
| `AvatarVolumetricRadiusLimit` | 0x40 | 40 | m |
| `AvatarForceSpatial` | 0x44 | false | |
| `AvatarAllowCustomCurve` | 0x45 | true | |
| `global` | 0x46 | false | |
| `region` | 0x48 | none | trigger collider |
| `regionPriority` | 0x50 | 0 | higher wins, can be negative |

## Spatializer

The client uses Steam Audio. Voice, avatar and SDK world sources go through one function, `VRCSteamAudioManager` @0xB53F20C, which sets up a `SteamAudioSource` @0xB536D58. The old Oculus component `ONSPAudioSource` still exists, but its `Start` calls the same function. `[disasm 2026.4.1: ONSPAudioSource.Start @0x2F2F910]`

### Applying gain

`[disasm 2026.4.1: @0xB536D58]`

`near` is raised to at least 0 and `far` to at least `near`. Both are then raised to at least the volumetric radius, unless the source keeps its own curve. Doppler is turned off.

| Source | `preGainRaw` | `preGainSpatial` |
|---|---|---|
| Voice | `10 ^ ((gain - 20) / 20)`, 0.562 at 15 dB | 1 |
| Other, shared curve | 0.2512 (-12 dB) | `10 ^ (gain / 20)` |
| Other, own curve | 0.5957 (-4.5 dB) | `10 ^ (gain / 20)` |

For non-voice sources with far above 1000 m and the shared curve, `preGainRaw` is also multiplied by `2 * min(far / 1000, 4)`. The constants are set in the static constructor @0xB5371A0.

Distance attenuation is on for every source. Occlusion, transmission, reflections and pathing are off. For voice, air absorption and directivity are on while near is below 50 m and off otherwise.

Voice directivity is set once per player. `[disasm 2026.4.1: @0xB5404F8, @0xB53FFEC]`

| Band | Dipole weight | Dipole power |
|---|---:|---:|
| Low | 0.07 | 2.2133 |
| Mid | 0.48 | 0.4092 |
| High | 0.48 | 0.6306 |

The voice source is also pitched by -0.4014 rad (-23 degrees).

One HRTF file ships with the client, named `FF_KEMAR_v2_OUT`. `[asset 2026.4.1: resources.assets, SteamAudioSettings]`

### Falloff curves

The curve is a normalised Unity `AnimationCurve`:

```text
t      = clamp01((distance - near) / (far - near))
volume = curve(t)
```

The client gets this by rewriting each key time to `near/far + (1 - near/far) * time` and adding a key at 0. Tangents are left unchanged, so with near above 0 the shape between keys changes slightly. If near and far are both 0, the client uses a curve that is 0 everywhere. If the reference curve is missing, it uses a line from 1 to 0. `[disasm 2026.4.1: @0xB536A44, @0xB5371A0]`

The reference curves are on two audio sources in the first scene. `[asset 2026.4.1: level0, Voice_ONSP_Conversion and World_ONSP_Conversion]`

Voice curve:

| Time | Value | Tangent |
|---:|---:|---:|
| 0.000711 | 0.999919 | -0.773610 |
| 0.013208 | 0.610369 | -29.976837 |
| 0.032394 | 0.319578 | -4.814475 |
| 0.089000 | 0.165349 | -1.351379 |
| 0.253687 | 0.067851 | -0.205049 |
| 0.524162 | 0.033077 | -0.080818 |
| 0.791821 | 0.012792 | -0.079002 |
| 1.000000 | 0.000000 | -0.032029 |

World and avatar curve:

| Time | Value | Tangent |
|---:|---:|---:|
| 0.000000 | 0.525231 | -23.469091 |
| 0.040000 | 0.100000 | -2.311779 |
| 0.079435 | 0.054091 | -0.603065 |
| 0.158871 | 0.028313 | -0.162048 |
| 0.240000 | 0.020000 | -0.081684 |
| 0.320000 | 0.015152 | -0.048780 |
| 0.400000 | 0.012195 | -0.030921 |
| 0.480000 | 0.010204 | -0.021395 |
| 0.560000 | 0.008772 | -0.015699 |
| 0.640000 | 0.007692 | -0.012886 |
| 0.720000 | 0.006710 | -0.013050 |
| 0.800000 | 0.005604 | -0.018326 |
| 0.880000 | 0.003778 | -0.025361 |
| 0.944863 | 0.001930 | -0.030041 |
| 1.000000 | 0.000000 | -0.038579 |

In and out tangents are equal and no key is weighted. Evaluated as a Hermite curve, the default ranges give:

| Distance | Voice, far 25 m | World, far 40 m |
|---:|---:|---:|
| 0.5 m | -6.9 dB | -10.6 dB |
| 1 m | -10.9 dB | -15.6 dB |
| 2 m | -15.0 dB | -21.8 dB |
| 5 m | -21.8 dB | -29.1 dB |
| 10 m | -26.9 dB | -34.3 dB |
| 15 m | -31.3 dB | -37.7 dB |
| 20 m | -38.3 dB | -40.2 dB |

These are curve values only. They leave out gain, air absorption, directivity and HRTF. The curve scales with far, so a larger far also makes a voice louder up close.

### Remote tuning

`/config` `audioConfig` can replace these values at run time. `[disasm 2026.4.1: @0xB540A48]` Shipped values: `[asset 2026.4.1: level0, AudioManager]`.

| Key | Shipped value |
|---|---:|
| `nearFieldILDNudge` | 14 |
| `nearFieldILDNudgeDistance` | 2 |
| `nearFieldILDNudgeEarRadius` | 0.07 |
| `nearFieldILDNudgeEarTranslate` | -0.05 |
| `perEarDirectionalityFadeDistance` | 1.75 |
| `perEarDirectionalityEarRadius` | 0.07 |
| `perEarDirectionalityMaxScale` | 1.5 |
| `perEarDirectionalityPCFactor` | 0.5 |
| `trackingScaleMultiplier` | 0.75 |
| `trackingScaleMin` | 0.2 |
| `trackingScaleMax` | 1.8 |
| `eq` | not in the serialized component. Starts at 0.42, see [mixer effects](#mixer-effects) |

The names suggest per-ear level tuning for close sounds `[uncertain]`. What each value does in the audio path was not traced.

## VRC_SpatialAudioSource

`[decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRC_SpatialAudioSource.cs]`, defaults `[disasm 2026.4.1: constructor @0xEC4CD40]`.

| Field | Offset | Default | Meaning |
|---|---:|---|---|
| `Gain` | 0x20 | 10 dB | clamped to 0 to 24 when the component starts |
| `Far` | 0x24 | 40 m | distance where loudness reaches zero |
| `Near` | 0x28 | 0 m | distance where falloff starts |
| `VolumetricRadius` | 0x2C | 0 m | size of a sphere source |
| `EnableSpatialization` | 0x30 | true | off means directionless audio |
| `UseAudioSourceVolumeCurve` | 0x31 | false | keep the curve on the `AudioSource` |

The initialiser copies `EnableSpatialization` to the `AudioSource`, turns Doppler off and clamps the gain. If spatialization is off it stops there, and the other fields are not used. `[disasm 2026.4.1: VrcSdkInterface @0x2D314B4]` The tooltip calls the default falloff "Inverse Square". The shipped curve above is what the client uses.

## Avatar audio

`AvatarAudioSourceFilter` handles an `AudioSource` on an avatar. It moves the source to the `Avatars` mixer group and clamps the Unity priority to 200 to 255, where 255 is the least important. `[disasm 2026.4.1: @0x129156C]`

It then applies the limits in `PlayerAudioManager`. `[disasm 2026.4.1: @0x1291698]`

| Value | With `VRC_SpatialAudioSource` | Without |
|---|---|---|
| Gain | `min(Gain, gain limit)` | `min(0, gain limit)` |
| Near | `min(Near, near limit)` | `min(minDistance, near limit)` |
| Far | `min(2 * Far, far limit)` | `min(maxDistance, far limit)` |
| Radius | `min(VolumetricRadius, radius limit)` | `min(0, radius limit)` |
| Own curve | `UseAudioSourceVolumeCurve` | yes |

- `Far` is doubled before the limit is applied. A `Far` of 15 is passed on as 30 under default limits. `[disasm 2026.4.1: @0x129190C]` World sources and old ONSP sources keep `Far` as it is. `[disasm 2026.4.1: @0x2D314B4, @0x2F2F910]` The code does not show a reason.
- "Own curve" also needs the custom curve limit to be true. If it is false, the source uses the shared curve.
- An own curve that does not end at zero gets its last key moved to (1, 0). `[disasm 2026.4.1: @0x1293A84]`
- A gain limit or far limit of 0 or less mutes the source.
- The table applies to spatialized sources. Force spatial makes every source spatialized with a `spatialBlend` of 1. A source that is not spatialized keeps its 2D or 3D blend and only gets the Unity min and max distance limits, the curve rules, the mute rule and Doppler 0.

The creator docs also describe a compressor on the avatar channel: [VRC Spatial Audio Source](https://creators.vrchat.com/worlds/components/vrc_spatialaudiosource#avatar-limitations) `[docs]`. Its settings are in [mixer effects](#mixer-effects).

Avatar audio sources count toward the performance rank. The PC limits are 1, 4, 8 and 8 for Excellent, Good, Medium and Poor. Avatar audio is disabled on Android and Quest `[docs]`. See [avatar performance](avatar-performance.md).

## Lip sync

Visemes are not part of the voice packet. Each client computes them from the audio, with the OVRLipSync library.

| Item | Local player | Remote player |
|---|---|---|
| Input | microphone frames, passed in directly | output of the voice `AudioSource` |
| Input gain | 6 | 1 |
| Smoothing, parameter only | 10 | 10 |
| Smoothing, blend shapes | 70 | 70 |

`[disasm 2026.4.1: LipSyncController @0x267BA90, @0x267C610]` Smoothing goes from 1 (none) to 100. The blend shape path starts at 10. `OVRLipSyncContextMorphTarget` then sets its own `smoothAmount`, which is 70 in the prefab. `[disasm 2026.4.1: @0x2568798]` `[asset 2026.4.1: resources.assets, USpeak]` The lip sync provider in the prefab is `Original`, with acceleration on.

| `LipSyncStyle` | Value | Effect |
|---|---:|---|
| `Default` | 0 | |
| `JawFlapBone` | 1 | rotates the jaw bone between closed and open |
| `JawFlapBlendShape` | 2 | drives one blend shape |
| `VisemeBlendShape` | 3 | drives 15 blend shapes |
| `VisemeParameterOnly` | 4 | only sets the animator parameter |
| `VisemeBlendShapeFaceTracking` | 5 | visemes with face tracking `[uncertain: from the name]` |

`[decomp 2026.4.1: VRCSDKBase/VRC/SDKBase/VRC_AvatarDescriptor.cs]`

### `Viseme` parameter

`Viseme` is the index of the largest of the 15 viseme weights. It is 0 if no weight is above 0. `[disasm 2026.4.1: OVRLipSyncContextPlayableParam.Update @0x26A7260]`

| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| sil | PP | FF | TH | DD | kk | CH | SS | nn | RR | aa | E | ih | oh | ou |

In the jaw flap modes `Viseme` is a loudness from 0 to 100 instead. `[disasm 2026.4.1: JawController.LateUpdate @0x26758B4]`

```text
s moves toward level by clamp01(15 * deltaTime)
Viseme             = round(100 * clamp01(k * s))
jaw bone           = lerp(closed, open, clamp01(k * s))
blend shape weight = clamp(1000 * s, 0, 100)
```

`level` is the smoothed voice level from the next section. `k` is 3 for one descriptor class and 10 otherwise. The 3 is probably for SDK2 avatars `[uncertain: from the type check]`.

### `Voice` parameter

`[disasm 2026.4.1: voice level update @0x24BDC40, AvatarAnimParamController.Update @0x2641F98]`

1. `raw` is the block RMS from the auto level stage, measured before levelling, times the global fade. It is 0 while the source is not playing. For the local player the level comes from the microphone.
2. `target = sin(clamp01(raw) * pi / 2)`.
3. `level` moves toward `target` by `clamp01(5 * deltaTime)` each frame.
4. `Voice` moves toward `clamp01(10 * level)` by `clamp01(15 * deltaTime)`, and snaps when within 0.001.

`Voice` reaches 1 at a level of only 0.1. The volume a listener sets for that player does not change it, because the RMS is taken before the volume filter.

The animator side is described in [avatar animation](avatar-animation.md), and the OSC addresses in [OSC](../protocol/vrchat-osc.md).

## `/config` keys

| Key | String found in the 2026.4.1 iOS client | Use |
|---|---|---|
| `voiceMaxPlaybackSourcesMobile` | yes | voice priority limit |
| `voiceMaxPlaybackSourcesPC` | no | read by the desktop build instead of the mobile key |
| `VoiceEnableDegradation` | no | `SPEC-GAP` |
| `VoiceEnableReceiverLimiting` | no | `SPEC-GAP` |
| `useReliableUdpForVoice` | no | `SPEC-GAP`. The delivery mode is a constant in this build |
| `audioConfig` | yes | [remote tuning](#remote-tuning) |

"No" means that the key name is not in the string literals of this build. The desktop client may still read it. The schema is in [the API reference](../protocol/vrchat-api.md).

## Open questions

- What `voiceMaxPlaybackSourcesPC` and `voiceMaxPlaybackSourcesMobile` are set to today.
- Why the avatar path doubles `Far`. All three callers of the spatializer were compared. Only the avatar path does it, and the code has no message or name that explains it. A statement from VRChat would settle it.
- Where the jitter number in the start delay comes from. The label suggests Photon's round trip time variance.

## Sources

- iOS client 2026.4.1 (bundle 2026.4.10100): decomp type declarations, `UnityFramework` disassembly, and the player data file (`level0`, `resources.assets`, `sharedassets0.assets`).
- The obfuscator adds unused copies of many methods with changed constants. The copies have no callers. The addresses on this page were checked for real callers, a Unity message name or an interface entry where a copy exists.
- Desktop dump (June 2025) and Quest dump (March 2022) for the codec enum.
- Creator docs: [Player Audio](https://creators.vrchat.com/worlds/udon/players/player-audio), [VRC Spatial Audio Source](https://creators.vrchat.com/worlds/components/vrc_spatialaudiosource).
- ClientSim source for its player audio defaults.
- Related pages: [Photon protocol](../protocol/vrchat-photon.md), [event formats](../protocol/vrchat-photon.md), [client behaviour](../protocol/client-behavior.md).
