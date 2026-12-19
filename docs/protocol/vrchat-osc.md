# VRChat OSC — complete reference

VRChat's **OSC** (Open Sound Control) interface: a local, plaintext UDP channel plus an
OSCQuery HTTP/JSON discovery service. Unlike the Photon/EAC stack it is **open and
unencrypted** — no anti-cheat — so every default message is documented here. The address
set below is **extracted from local il2cpp dumps** (string table), cross-checked against the
439 avatar config files VRChat has written on this machine.

Confidence tags:
- `[dump]` — the exact address literal is present in the il2cpp string table
  (desktop `dump.cs` and/or the decrypted mobile `global-metadata.dat`). Ground truth.
- `[file]` — proven from the on-disk OSC configs (`…/LocalLow/VRChat/VRChat/OSC/`).
- `[osc]` — the OSC 1.0 wire spec (not VRChat-specific).
- `[spec]` — VRChat's published OSC behaviour (arg types / value ranges / semantics); the
  *address* is `[dump]`-confirmed but the payload shape is from VRChat's docs, not re-captured.
- `TODO` — unverified; a localhost capture would confirm.

Dump sources (see §9):
- `…/Reversing Tools/il2cpp/dump.cs` (Il2CppDumper, desktop build).
- `…/VRChat-decomps/com.vrchat.mobile_v2026.4.10100-decrypted/…/Metadata/global-metadata.dat`.

Enable in-game (Action Menu → Options → OSC → Enabled), or at launch
`--osc=<inPort>:<outIP>:<outPort>` `[spec]`.

---

## 1. Transport

| | |
|---|---|
| Protocol | OSC 1.0 over UDP, localhost `[spec]` |
| **Input** (app → VRChat) | UDP **9000** `[dump]` (`OSC_PORT`) |
| **Output** (VRChat → app) | UDP **9001** `[spec]` |
| OSCQuery | HTTP on an ephemeral port, advertised over mDNS (§7) `[dump]` |

### OSC message wire format `[osc]`
`<address>` (OSC-string) · `,<typetags>` (OSC-string) · args, each padded to 4 bytes.
```
/avatar/parameters/VRCEmote\0.   ,i\0.   00 00 00 02        (VRCEmote = Int 2)
```

| Value type | OSC tag | Arg bytes |
|---|---|---|
| Int | `i` | int32 big-endian |
| Float | `f` | float32 big-endian |
| Bool true/false | `T` / `F` | none (tag is the value) |
| String | `s` | NUL-terminated, padded to 4 |

VRChat sends discrete messages (not bundles) for parameters. TODO confirm.

---

## 2. OSC OUTPUT — VRChat → app (port 9001)

### `/avatar/change` `[dump]`
`s` — the new `avtr_…` id, sent when the local avatar loads/changes. Read the matching
config (§6) for that avatar's parameter map.

### `/avatar/parameters/<name>` — built-in output parameters `[dump]` prefix
Address prefix `/avatar/parameters/` is a `[dump]` literal; VRChat appends the parameter
name. VRChat emits these as the local player's state changes. The table is **data-backed**:
present in 439/439 (`[file]`) unless noted "93%"; every name below is also present in the
il2cpp string table (`[dump]`). All are **output-only** `[file]`; writing them has no effect.

| Address (`/avatar/parameters/…`) | Type | Range | Meaning |
|---|---|---|---|
| `IsLocal` | Bool | — | True on the wearer's own client (often avatar-defined) `[spec]` |
| `Viseme` | Int | 0–14 | Lip-sync mouth shape (sil, PP, FF, TH, DD, kk, CH, SS, nn, RR, aa, E, I, O, U) `[file]` |
| `Voice` | Float | 0–1 | Microphone loudness `[file]` |
| `GestureLeft` | Int | 0–7 | Left-hand gesture (0 neutral,1 fist,2 open,3 point,4 peace,5 rockNroll,6 gun,7 thumbsup) `[file 93%]` |
| `GestureRight` | Int | 0–7 | Right-hand gesture, same enum `[file 93%]` |
| `GestureLeftWeight` | Float | 0–1 | Left trigger analog (fist gesture) `[file]` |
| `GestureRightWeight` | Float | 0–1 | Right trigger analog `[file]` |
| `AngularY` | Float | — | Angular velocity about Y (turning) `[file]` |
| `VelocityX` | Float | — | Local velocity, right `[file 93%]` |
| `VelocityY` | Float | — | Local velocity, up `[file]` |
| `VelocityZ` | Float | — | Local velocity, forward `[file 93%]` |
| `VelocityMagnitude` | Float | ≥0 | Speed (magnitude of velocity) `[file]` |
| `Upright` | Float | 0–1 | How upright (1 standing, lower crouch/prone) `[file 93%]` |
| `Grounded` | Bool | — | Touching the ground `[file]` |
| `Seated` | Bool | — | Sitting (desktop seated) `[file]` |
| `AFK` | Bool | — | Away-from-keyboard `[file]` |
| `TrackingType` | Int | 0–6 | 0 uninit,1 generic/none,2 hands-only,3 head+hands(3-pt),4 4-pt,6 full-body `[file]` |
| `VRMode` | Int | 0/1 | 1 = in VR, 0 = desktop `[file]` |
| `MuteSelf` | Bool | — | Microphone muted `[file]` |
| `InStation` | Bool | — | Seated in a station `[file]` |
| `Earmuffs` | Bool | — | Earmuff mode on `[file]` |
| `IsOnFriendsList` | Bool | — | Wearer is on the viewer's friends list `[file]` |
| `IsAnimatorEnabled` | Bool | — | Avatar animator enabled `[file]` |
| `ScaleModified` | Bool | — | Avatar scaled from default `[file]` |
| `ScaleFactor` | Float | — | Current scale / default `[file]` |
| `ScaleFactorInverse` | Float | — | 1 / ScaleFactor `[file]` |
| `EyeHeightAsMeters` | Float | — | Eye height, metres `[file]` |
| `EyeHeightAsPercent` | Float | 0–1 | Eye height as fraction of the allowed range `[file]` |
| `PreviewMode` | Int | — | Non-zero in avatar preview/thumbnail capture `[file]` |
| `AvatarVersion` | Int | — | Avatar SDK version (3 for SDK3). Present in the dump string table `[dump]`; not in these configs |

Any parameter the avatar defines (custom) is emitted the same way; its address/type is in
the avatar's config file (§6). Custom synced params also accept input.

---

## 3. OSC INPUT — app → VRChat (port 9000)

### `/avatar/parameters/<name>` `[dump]` prefix
Write a custom (synced) avatar parameter. `type` must match the config (§6): `i`/`f`/`T`/`F`.
Built-in state params (§2) are read-only. `[spec]`

### `/input/<Axis>` — Float, −1.0 … 1.0 `[spec]`
Prefix `/input/` is a `[dump]` literal; each control name below is also a `[dump]` literal.
Held until re-sent (set back to 0 to stop).

| Axis | Effect |
|---|---|
| `Vertical` | Move forward (+) / back (−) |
| `Horizontal` | Strafe right (+) / left (−) |
| `LookHorizontal` | Turn right (+) / left (−) |
| `LookVertical` | Look up/down (VR/flight) |
| `UseAxisRight` | Right-hand use analog |
| `GrabAxisRight` | Right-hand grab analog |
| `MoveHoldFB` | Held-object move fwd/back |
| `SpinHoldCwCcw` | Held-object spin cw/ccw |
| `SpinHoldUD` | Held-object spin up/down |
| `SpinHoldLR` | Held-object spin left/right |

All ten axis names are `[dump]`-confirmed.

### `/input/<Button>` — Int 0/1 (or Bool) `[spec]`
1 = pressed/held, 0 = released. Each name below is a `[dump]` literal.

| Button | | Button | |
|---|---|---|---|
| `MoveForward` | walk fwd | `DropRight` | drop right-hand item |
| `MoveBackward` | walk back | `UseRight` | use right-hand item |
| `MoveLeft` | strafe left | `GrabRight` | grab with right |
| `MoveRight` | strafe right | `DropLeft` | drop left-hand item |
| `LookLeft` | turn left | `UseLeft` | use left-hand item |
| `LookRight` | turn right | `GrabLeft` | grab with left |
| `Jump` | jump (if allowed) | `PanicButton` | safety panic |
| `Run` | run modifier | `QuickMenuToggleLeft` | open left quick menu |
| `ComfortLeft` | comfort turn left | `QuickMenuToggleRight` | open right quick menu |
| `ComfortRight` | comfort turn right | `Voice` | toggle mic (push-to-talk) |

All twenty button names are `[dump]`-confirmed. `/input/system/click` `[dump]` also exists
(an internal UI-click input), not part of the public movement set.

### `/chatbox/...` — chatbox `[dump]`
| Address | Args | Meaning |
|---|---|---|
| `/chatbox/input` | `s` text, `T/F` sendImmediately, `T/F` triggerSFX | Open the chatbox with `text`. If send=true it is posted (max 144 chars); if false it fills the keyboard. `triggerSFX` plays the notification sound. |
| `/chatbox/typing` | `T/F` | Show/hide the typing indicator (no text) |

Both addresses are `[dump]` literals; arg shapes are `[spec]`.

### `/avatar/...` — avatar scaling & face-tracking endpoints `[dump]`
These address literals are in the dump; arg shapes are `[spec]`/TODO.

| Address | Meaning |
|---|---|
| `/avatar/name` | (query) current avatar name |
| `/avatar/eyeheight` | Current eye height (metres) |
| `/avatar/eyeheightmin` | Min allowed eye height |
| `/avatar/eyeheightmax` | Max allowed eye height |
| `/avatar/eyeheightscalingallowed` | Whether scaling is permitted here |
| `/avatar/avatarfullfacetracking` | Full face-tracking enable/state |

---

## 4. Tracking input — app → VRChat (port 9000)
Drive full-body trackers, head/wrist pose, and eye/face from an external source. All
addresses below are `[dump]` literals; arg shapes are `[spec]`.

### Full-body / SteamVR-style trackers
| Address | Args | Meaning |
|---|---|---|
| `/tracking/trackers/head/position` | `f f f` | Head position (metres, play-space) `[dump]` |
| `/tracking/trackers/head/rotation` | `f f f` | Head rotation, Euler degrees `[dump]` |
| `/tracking/trackers/<n>/position` | `f f f` | Tracker `n` (1–8) position x,y,z — prefix `/tracking/trackers/` `[dump]`, `<n>` appended `[spec]` |
| `/tracking/trackers/<n>/rotation` | `f f f` | Tracker `n` rotation, Euler degrees |

### VR system pose (head + wrists)
| Address | Meaning |
|---|---|
| `/tracking/vrsystem` | VR system root (prefix) `[dump]` |
| `/tracking/vrsystem/head/pose` | Head pose `[dump]` |
| `/tracking/vrsystem/leftwrist/pose` | Left-wrist pose `[dump]` |
| `/tracking/vrsystem/rightwrist/pose` | Right-wrist pose `[dump]` |

### Eye tracking `[dump]`
VRChat's eye-tracking OSC is a fixed address set (not avatar params):
| Address | Meaning |
|---|---|
| `/tracking/eye/CenterPitchYaw` | Combined gaze, pitch+yaw degrees |
| `/tracking/eye/CenterPitchYawDist` | Combined gaze pitch+yaw + convergence distance |
| `/tracking/eye/CenterVec` | Combined gaze direction vector |
| `/tracking/eye/CenterVecFull` | Combined gaze vector (full) |
| `/tracking/eye/LeftRightPitchYaw` | Per-eye pitch+yaw |
| `/tracking/eye/LeftRightVec` | Per-eye direction vectors |
| `/tracking/eye/EyesClosedAmount` | Eyelid closed amount |

### Face tracking `[dump]`
- `/tracking/face/v1` — face-tracking channel (v1 schema).

---

## 5. Camera / dolly OSC — the `/usercamera/*` and `/dolly/*` sets `[dump]`
VRChat's in-game camera is fully OSC-controllable. All address literals below are in the
dump string table; arg shapes are `[spec]`/TODO (mostly `T/F` toggles or `f`/`i` values).

### `/usercamera/<name>`
Capture & state: `Capture`, `CaptureDelayed`, `Close`, `Lock`, `Mode`, `Pose`, `Duration`,
`PhotoRate`, `TriggerTakesPhotos`, `FlingToClose`, `Streaming`, `ShowUIInCamera`,
`ShowFocus`, `AudioFromCamera`.
Visibility toggles: `LocalPlayer`, `RemotePlayer`, `Environment`, `GreenScreen`,
`DollyPathsStayVisible`, `OrientationIsLandscape`.
Movement/flight: `Flying`, `FlySpeed`, `TurnSpeed`, `SmoothMovement`, `SmoothingStrength`,
`RollWhileFlying`, `AutoLevelRoll`, `AutoLevelPitch`, `LookAtMe`, `LookAtMeXOffset`,
`LookAtMeYOffset`.
Optics/grade: `Zoom`, `Exposure`, `FocalDistance`, `Aperture`, `Hue`, `Saturation`,
`Lightness`.

### `/dolly/<name>` — camera dolly paths
`/dolly/Import`, `/dolly/Export`, `/dolly/ExportLocal`, `/dolly/Play`, `/dolly/PlayDelayed`.

---

## 6. Value enumerations (for §2/§3) `[spec]`

- **Gesture** (`GestureLeft`/`Right`): 0 Neutral · 1 Fist · 2 HandOpen · 3 FingerPoint ·
  4 Victory · 5 RockNRoll · 6 HandGun · 7 ThumbsUp.
- **Viseme**: 0 sil · 1 PP · 2 FF · 3 TH · 4 DD · 5 kk · 6 CH · 7 SS · 8 nn · 9 RR ·
  10 aa · 11 E · 12 I · 13 O · 14 U.
- **TrackingType**: 0 uninitialised · 1 generic (no tracking / desktop) · 2 hands only ·
  3 head+2 hands (3-point) · 4 4-point · 6 full body (6+). (5 unused.)

---

## 7. Avatar OSC config file `[file]`
One JSON per loaded avatar, mapping each parameter name to its address and type.

- Path: `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\OSC\<usr_id>\Avatars\<avtr_id>.json`
- Encoding: UTF-8 **with BOM** (read as utf-8-sig).

```json
{
  "id": "avtr_017eeb27-9512-4a68-b197-5d616fd0f941",
  "name": "Sumo",
  "hash": "…",
  "parameters": [
    { "name": "VRCEmote",
      "input":  { "address": "/avatar/parameters/VRCEmote", "type": "Int" },
      "output": { "address": "/avatar/parameters/VRCEmote", "type": "Int" } },
    { "name": "PreviewMode",
      "output": { "address": "/avatar/parameters/PreviewMode", "type": "Int" } }
  ]
}
```
- `name` — avatar parameter name. `input`/`output` each optional, each `{address, type}`.
- No `input` ⇒ read-only. `type` ∈ `Int` | `Float` | `Bool`.
- VRChat also uses `address` to **remap** a parameter to a non-default path, so an app must
  read this file rather than assume `/avatar/parameters/<name>`.

---

## 8. OSCQuery `[dump]`
VRChat runs an OSCQuery server (HTTP + JSON) and advertises it over mDNS as `_oscjson._tcp`;
the OSC endpoint is advertised as `_osc._udp`. Dump literals: `_oscjson`, `_osc._udp`,
`HOST_INFO`, `OSC_PORT`, `FULL_PATH`, `OSCQueryService`, `AdvertiseOSCQuery`,
`OSCQueryExplorer.html`.
- `GET /` → the node tree: each node has `FULL_PATH`, `TYPE` (OSC tags), `ACCESS`
  (1 read, 2 write, 3 both), `VALUE`, and `CONTENTS` for children.
- `GET /?HOST_INFO` → `{ NAME, OSC_IP, OSC_PORT, OSC_TRANSPORT, EXTENSIONS }`.
An app resolves the service, reads HOST_INFO for VRChat's 9000, and walks the tree for the
live parameter schema instead of the config files. TODO: capture the actual node-tree and
HOST_INFO JSON to pin the EXTENSIONS map.

---

## 9. Provenance & verify-live

### Dump extraction (how the addresses above were confirmed)
```bash
# full OSC paths in the desktop dump
grep -aoE '"/(avatar|input|chatbox|tracking|dolly|usercamera)[^"]*"' dump.cs | sort -u
# the metadata string table concatenates literals; grep the blob:
strings -n 5 global-metadata.dat | grep -aoE '/(avatar|input|chatbox|tracking|dolly|usercamera)/[A-Za-z/]+'
```
The address literals (`/avatar/change`, `/avatar/parameters/`, `/chatbox/input`,
`/chatbox/typing`, `/input/` + 30 control names, `/input/system/click`, the full
`/tracking/*`, `/dolly/*`, `/usercamera/*` sets) are all present. What the dump does **not**
give (empty method bodies / obfuscated names in the Cpp2IL output) is the exact OSC **arg
tuples** per address — those stay `[spec]` until a localhost capture.

### Verify live (upgrade `[spec]` → confirmed)
OSC capture is trivial and safe (localhost UDP, no EAC): bind a socket to **9001** to log
VRChat's output, and send to **9000** to drive it. One short capture with OSC enabled in a
world confirms: the per-address arg tuples, bundle-vs-message, and the OSCQuery node tree /
HOST_INFO JSON.
