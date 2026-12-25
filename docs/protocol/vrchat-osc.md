# VRChat OSC — complete reference

VRChat's **OSC** (Open Sound Control) interface: a local, plaintext UDP channel plus an
OSCQuery HTTP/JSON discovery service. Unlike the Photon/EAC stack it is **open and
unencrypted** — no anti-cheat — so every default message is documented here. The address
set below is **extracted from the il2cpp binary** (string table), and the argument shapes are
read from the disassembled handler bodies. It is cross-checked against a local survey of the
on-disk avatar OSC config files (454 files in the sample surveyed; a
structure-only survey, no ids copied).

Confidence tags:
- `[dump]` — the exact address literal is present in the il2cpp string table
  (desktop `dump.cs` and/or the decrypted mobile `global-metadata.dat`). Ground truth.
- `[disasm 2026.4.1]` — the argument type, range or branch was read from the disassembled
  handler body in the iOS 2026.4.1 build (bundle `2026.4.10100`, arm64 IL2CPP). Confirmed.
- `[file]` — proven from the on-disk OSC configs (`…/LocalLow/VRChat/VRChat/OSC/`).
- `[osc]` — the OSC 1.0 wire spec (not VRChat-specific).
- `[spec]` — VRChat's published OSC behaviour from VRChat's docs (cited inline), not re-captured. Where the binary
  confirms the value, the tag is `[disasm]` instead.

Build caveat: the disassembly is the **iOS 2026.4.1** build. A desktop build may register a
slightly different control set (noted where it differs from VRChat's public docs).

Enable in-game (Action Menu → Options → OSC → Enabled), or at launch
`--osc=<inPort>:<outIP>:<outPort>` `[spec]`.

---

## 1. Transport

| | |
|---|---|
| Protocol | OSC 1.0 over UDP, localhost `[spec]` |
| **Input** (app → VRChat) | UDP **9000** `[disasm 2026.4.1: VRCOscHandler ctor @0x29B9AD4]` |
| **Output** (VRChat → app) | UDP **127.0.0.1:9001** `[disasm 2026.4.1: @0x29B9AD4]` |
| Launch override | `--osc=<inPort>:<outIp>:<outPort>` — exactly 3 parts; ports must be unique and in 1024–65535; `localhost` is accepted; a malformed value logs an error and falls back to the defaults `[disasm 2026.4.1: arg parse @0x29B4910]` |
| Send failure cutoff | after more than 32 failed sends in a session (the 33rd), outbound OSC is disabled for the rest of the session (logs "OSC sending failed too often…") `[disasm 2026.4.1: @0x29B4608]` |
| OSCQuery | HTTP on a free TCP port, advertised over mDNS (§8) `[disasm 2026.4.1]` |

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

VRChat sends normal outputs as **single OSC messages** (one `OscClient.Send` per value), not bundles
`[disasm 2026.4.1]`. The one exception is the VR-system pose set
(`/tracking/vrsystem/{head,leftwrist,rightwrist}/pose`): those three are emitted each frame together in one
`#bundle` with a timestamp, and only when the user has enabled the head/wrist data option
`[disasm 2026.4.1: WriteBundlePrefix+timestamp @0x29B9E48]`. The incoming parser also accepts bundles
(it tracks `LastBundleTimestamp`) `[disasm 2026.4.1]`.

---

## 2. OSC OUTPUT — VRChat → app (port 9001)

### `/avatar/change` `[dump]`
`s` — the new `avtr_…` id, sent when the local avatar loads/changes. It is registered **read/write**
(it has both an output and an input/action handler) `[disasm 2026.4.1: @0x268F478]`, so an app can also
write an avatar id to it. Only avatars in the user's favorites or recents, or that the user uploaded or bought,
are accepted `[spec: https://docs.vrchat.com/docs/vrchat-202542]`. Read the matching config (§7) for that avatar's parameter map.

### `/avatar/parameters/<name>` — built-in output parameters `[dump]` prefix
Address prefix `/avatar/parameters/` is a `[dump]` literal; VRChat appends the parameter
name. VRChat emits these as the local player's state changes. The table is **data-backed** against the
454-file survey (`[file]`): names below are present in 454/454 unless marked "93%" (424/454: the gesture,
`VelocityX`/`VelocityZ` and `Upright` rows). `IsLocal` and `AvatarVersion` appear in **0** configs on disk
(they are in the il2cpp string table but are not written into the per-avatar config). Every name below is also
a `[dump]` literal. All are **output-only** `[file]`; writing them has no effect, and the configs never give
a built-in an `input` block.

| Address (`/avatar/parameters/…`) | Type | Range | Meaning |
|---|---|---|---|
| `IsLocal` | Bool | — | True on the wearer's own client. A built-in, never synced `[disasm 2026.4.1]` |
| `Viseme` | Int | 0–14 | Lip-sync mouth shape (sil, PP, FF, TH, DD, kk, CH, SS, nn, RR, aa, E, I, O, U) `[file]`. In the jaw-flap lip-sync modes it is a 0–100 loudness instead `[disasm 2026.4.1: @0x26758B4]` |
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
| `TrackingType` | Int | 0–6 | 0 uninitialised, 1 generic/none, 2 hands only, 3 head + hands, 4 head + hands + hip, 5 head + hands + feet, 6 full body `[spec]` |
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
| `EyeHeightAsPercent` | Float | not clamped | `(height − 0.2) / 4.8`, so 0–1 covers the menu range 0.2–5 m `[disasm 2026.4.1]` |
| `PreviewMode` | Int | — | Non-zero in avatar preview/thumbnail capture `[file]` |
| `AvatarVersion` | Int | 2 or 3 | 3 for an SDK3 avatar, otherwise 2 `[disasm 2026.4.1: @0x263FE78]`; VRChat's docs say 0 for the other case `[spec: https://creators.vrchat.com/avatars/animator-parameters/]`. Not in these configs |
| `UserEyeTracking` | Bool | — | Eye-tracking data is available `[disasm 2026.4.1]` |
| `UserFaceTracking` | Bool | — | Face-tracking data is available `[disasm 2026.4.1]` |

Any parameter the avatar defines (custom) is emitted the same way; its address/type is in
the avatar's config file (§7). Custom synced params also accept input.

`UserEyeTracking` ignores automatic eye movement. `UserFaceTracking` needs face tracking to be allowed and a
source to be active. Neither depends on the avatar
`[spec: https://creators.vrchat.com/avatars/face-tracking/osc]`.

---

## 3. OSC INPUT — app → VRChat (port 9000)

### `/avatar/parameters/<name>` `[dump]` prefix
Write a custom (synced) avatar parameter. `type` must match the config (§6): `i`/`f`/`T`/`F`.
Built-in state params (§2) are read-only. `[spec]`

### `/input/<Axis>` — Float, −1.0 … 1.0
Prefix `/input/` is a `[dump]` literal. The iOS 2026.4.1 input processor registers **seven** axes as
Float `[disasm 2026.4.1: VRCInputProcessorOsc ctor @0x2AC6924, registration @0x2AC35A0]`.
Held until re-sent (set back to 0 to stop). With comfort turning on in VR, `LookHorizontal` snap-turns when it
reaches 1 `[spec: https://docs.vrchat.com/docs/osc-as-input-controller]`.

| Axis | Effect | Confidence |
|---|---|---|
| `Vertical` | Move forward (+) / back (−) | `[disasm 2026.4.1]` |
| `Horizontal` | Strafe right (+) / left (−) | `[disasm 2026.4.1]` |
| `LookHorizontal` | Turn right (+) / left (−) | `[disasm 2026.4.1]` |
| `LookVertical` | Look up (+) / down (−) (VR/flight) | `[disasm 2026.4.1]` |
| `SpinHoldCwCcw` | Held-object spin cw/ccw | `[disasm 2026.4.1]` |
| `SpinHoldUD` | Held-object spin up/down | `[disasm 2026.4.1]` |
| `SpinHoldLR` | Held-object spin left/right | `[disasm 2026.4.1]` |

`UseAxisRight`, `GrabAxisRight` and `MoveHoldFB` appear in VRChat's public OSC docs but are **not**
registered as axes in this iOS build `[disasm 2026.4.1: absent from the registration list]`; a desktop
build may add them `[uncertain]`.

### `/input/<Button>` — Bool
Registered as Bool `[disasm 2026.4.1: @0x2AC35A0]`. The parser reads the value as: tag `T` → true;
tag `i` → (value > 0); anything else (including `F`, `f`, `s`) → false `[disasm 2026.4.1: @0x29A3ADC]`.
So `1` (int) or `T` presses, `0` or `F` releases. A button acts on the change from 0 to 1, so send 0 before the
next press. VRChat's docs show the int form `[spec: https://docs.vrchat.com/docs/osc-as-input-controller]`. Each name below is a `[dump]` literal.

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
| `ComfortRight` | comfort turn right | `Voice` | with "Toggle Voice" on: 0→1 toggles mute; off: 1 = unmuted, 0 = muted `[spec]` |

All twenty button names above are registered as Bool in the iOS 2026.4.1 build `[disasm 2026.4.1]`.
The same build registers three more Bool buttons not in VRChat's public movement set:
`ToggleSitStand`, `AFKToggle`, and `ShowDebugInfo0`–`ShowDebugInfo9` (ten debug-overlay toggles)
`[disasm 2026.4.1: @0x2AC35A0]`. `/input/system/click` `[dump]` also exists (an internal UI-click
input).

### `/chatbox/...` — chatbox `[dump]`
| Address | Args | Meaning |
|---|---|---|
| `/chatbox/input` | `s` text, `T/F` sendImmediately, `T/F` triggerSFX | Open the chatbox with `text`. If send=true it is posted; if false it fills the keyboard. `triggerSFX` plays the notification sound. Text is capped at **144** chars (const) `[disasm 2026.4.1: @0x1430BAC]`; at most 9 lines are shown `[spec]`. The two flags are parsed with the same bool rule as `/input` (`T` or `i`>0 → true) |
| `/chatbox/typing` | bool | Show/hide the typing indicator (no text). Registered with OSC type string `s`, but the handler reads a bool (`T` or `i`>0) `[disasm 2026.4.1: @0x1430024]` |

Addresses are `[dump]` literals; the arg shapes above are `[disasm 2026.4.1]`. VRChat's docs state the
third arg (`triggerSFX`) defaults to true when omitted
`[spec: https://docs.vrchat.com/docs/osc-as-input-controller]`.

### `/avatar/...` — avatar scaling & face-tracking endpoints `[dump]`
Address literals are in the dump; the types and access below are from the registration
`[disasm 2026.4.1: @0x268F478]`.

| Address | Type | Access | Meaning |
|---|---|---|---|
| `/avatar/change` | `s` | read/write | Avatar ID; updated whenever the user switches into a valid avatar |
| `/avatar/name` | `s` | read-only | Current avatar name |
| `/avatar/eyeheight` | `f` | read/write | Current eye height of the avatar, in metres. A write is clamped to 0.01–10000 m `[disasm 2026.4.1: VRCPlayer @0x2C5DE20]` and is not held to the min/max below. VRChat supports only 0.1–100 m and shows a HUD warning outside it `[spec: https://docs.vrchat.com/docs/osc-avatar-scaling]` |
| `/avatar/eyeheightmin` | `f` | read-only | Minimum eye height the current world recommends for the menu; default 0.2 `[spec]` |
| `/avatar/eyeheightmax` | `f` | read-only | Maximum eye height the current world recommends for the menu; default 5.0 `[spec]` |
| `/avatar/eyeheightscalingallowed` | bool | read-only | Whether the current world allows avatar scaling. When false, writes to `eyeheight` are ignored `[spec]` |
| `/avatar/avatarfullfacetracking` | bool | read-only | Whether the current avatar has Face Tracking with "Use All Tracking Keys" on, whatever the user's hardware. Sent after `/avatar/change` `[spec: https://creators.vrchat.com/avatars/face-tracking/osc]` |

If Udon enforces a height, the client sends your value first and then the enforced one `[spec: osc-avatar-scaling]`.

---

## 4. Tracking input — app → VRChat (port 9000)
Drive full-body trackers and eye/face from an external source. All `/tracking/*` input handlers are
**write-only** (access 2) `[disasm 2026.4.1: @0x2B2CF94]`. A message with the wrong number of args is
ignored. The arg types below are `[disasm 2026.4.1]`; the units/sign conventions are from VRChat's docs.

### Full-body / SteamVR-style trackers
| Address | Args | Meaning |
|---|---|---|
| `/tracking/trackers/head/position` | `f f f` | Head position (metres, play-space) `[disasm 2026.4.1]` |
| `/tracking/trackers/head/rotation` | `f f f` | Head rotation, Euler degrees `[disasm 2026.4.1]` |
| `/tracking/trackers/<n>/position` | `f f f` | Tracker `n` (1–8) position x,y,z `[disasm 2026.4.1]` |
| `/tracking/trackers/<n>/rotation` | `f f f` | Tracker `n` rotation, Euler degrees `[disasm 2026.4.1]` |

Space and units `[spec: https://docs.vrchat.com/docs/osc-trackers]`: Unity axes, left-handed, +y up, 1.0 = 1 m,
world space of the sender. Euler degrees are applied in the order Z, X, Y. The eight trackers stand for hip,
chest, two feet, two knees and two elbows in any order.

The `head` addresses are optional and only align the two spaces. Position shifts the whole tracking space so that
the point lands on the avatar's head bone (its root, not the eyes), each frame, without smoothing. Rotation is used
for yaw only: a stream turns the space slowly, a single message snaps it once `[spec]`. Since 2026.1.2 a single
position message snaps as well `[spec: https://docs.vrchat.com/docs/vrchat-202612]`. The client keeps a
0.3 s timeout after the first head rotation message and 10 s once they follow each other
`[disasm 2026.4.1: @0x2B2E2D0]`, as the docs say.

### VR system pose (head + wrists) — **output, not input**
These are **read-only outputs** emitted each frame, as one `#bundle` (§1), gated by the user's
"head and wrist data" option `[disasm 2026.4.1: @0x29B9E48]`. Each carries typetag `,ffffff`
(position x,y,z then rotation x,y,z) `[disasm 2026.4.1: @0x29B68D4]`. They are not writable inputs.
| Address | Meaning |
|---|---|
| `/tracking/vrsystem/head/pose` | Head pose `[dump]` |
| `/tracking/vrsystem/leftwrist/pose` | Left-wrist pose `[dump]` |
| `/tracking/vrsystem/rightwrist/pose` | Right-wrist pose `[dump]` |

### Eye tracking `[dump]` — input, write-only
A fixed address set (not avatar params). Units `[spec: https://docs.vrchat.com/docs/osc-eye-tracking]`:
pitch/yaw in degrees (+ = down / right), distance and vectors in HMD-local space, eyelid 0–1. A direction
vector of length ≤ 1e-5 is rejected `[disasm 2026.4.1: @0x2B2EF28]`; eye-look and eyelid values each expire 10 s after the last
message `[disasm 2026.4.1: @0x2B2CF94]`.
| Address | Args | Meaning |
|---|---|---|
| `/tracking/eye/CenterPitchYaw` | `f f` | Combined gaze, pitch then yaw. Distance comes from a raycast in the world |
| `/tracking/eye/CenterPitchYawDist` | `f f f` | Same, plus the convergence distance in metres |
| `/tracking/eye/CenterVec` | `f f f` | Combined gaze direction, unit vector. Distance comes from a raycast |
| `/tracking/eye/CenterVecFull` | `f f f` | Combined gaze vector; its length in metres is the convergence distance |
| `/tracking/eye/LeftRightPitchYaw` | `f f f f` | Per-eye pitch+yaw (L then R) |
| `/tracking/eye/LeftRightVec` | `f f f f f f` | Per-eye direction vectors (L xyz, R xyz) |
| `/tracking/eye/EyesClosedAmount` | `f` | Both eyelids, 0 open to 1 closed |

Send only one of the gaze addresses at a time. They are case sensitive `[spec]`. Since 2026.4.2p1 the
gaze given here overrides the gaze in `/tracking/face/v1` when both are sent
`[spec: https://docs.vrchat.com/docs/vrchat-202642p1]`.

### Face tracking `[dump]`
- `/tracking/face/v1` — face-tracking channel. Takes a binary blob (`b`) of **102 bytes** (checked against
  `0x66`) `[disasm 2026.4.1: @0x2B351A8]`. One unsigned byte per tracking
  key, value = byte / 255. Send all 102 every time, with 0 for a key you do not have
  `[spec: https://creators.vrchat.com/avatars/face-tracking/osc]`. Key order `[spec]`; the names are not in the
  2026.4.1 string table, so the order is not confirmed from the binary:

| Bytes | Keys |
|---|---|
| 0–7 | `EyeLookOutRight`, `EyeLookInRight`, `EyeLookUpRight`, `EyeLookDownRight`, `EyeLookOutLeft`, `EyeLookInLeft`, `EyeLookUpLeft`, `EyeLookDownLeft` |
| 8–15 | `EyeClosedRight`, `EyeClosedLeft`, `EyeDilationRight`, `EyeDilationLeft`, `EyeConstrictRight`, `EyeConstrictLeft`, `EyeSquintRight`, `EyeSquintLeft` |
| 16–23 | `EyeWideRight`, `EyeWideLeft`, `BrowPinchRight`, `BrowPinchLeft`, `BrowLowererRight`, `BrowLowererLeft`, `BrowInnerUpRight`, `BrowInnerUpLeft` |
| 24–31 | `BrowOuterUpRight`, `BrowOuterUpLeft`, `NasalDilationRight`, `NasalDilationLeft`, `NasalConstrictRight`, `NasalConstrictLeft`, `CheekSquintRight`, `CheekSquintLeft` |
| 32–39 | `CheekPuffRight`, `CheekPuffLeft`, `CheekSuckRight`, `CheekSuckLeft`, `JawOpen`, `JawRight`, `JawLeft`, `JawForward` |
| 40–47 | `JawBackward`, `JawClench`, `JawMandibleRaise`, `MouthClosed`, `LipSuckUpperRight`, `LipSuckUpperLeft`, `LipSuckLowerRight`, `LipSuckLowerLeft` |
| 48–55 | `LipSuckCornerRight`, `LipSuckCornerLeft`, `LipFunnelUpperRight`, `LipFunnelUpperLeft`, `LipFunnelLowerRight`, `LipFunnelLowerLeft`, `LipPuckerUpperRight`, `LipPuckerUpperLeft` |
| 56–63 | `LipPuckerLowerRight`, `LipPuckerLowerLeft`, `MouthUpperUpRight`, `MouthUpperUpLeft`, `MouthUpperDeepenRight`, `MouthUpperDeepenLeft`, `NoseSneerRight`, `NoseSneerLeft` |
| 64–71 | `MouthLowerDownRight`, `MouthLowerDownLeft`, `MouthUpperRight`, `MouthUpperLeft`, `MouthLowerRight`, `MouthLowerLeft`, `MouthCornerPullRight`, `MouthCornerPullLeft` |
| 72–79 | `MouthCornerSlantRight`, `MouthCornerSlantLeft`, `MouthFrownRight`, `MouthFrownLeft`, `MouthStretchRight`, `MouthStretchLeft`, `MouthDimpleRight`, `MouthDimpleLeft` |
| 80–87 | `MouthRaiserUpper`, `MouthRaiserLower`, `MouthPressRight`, `MouthPressLeft`, `MouthTightenerRight`, `MouthTightenerLeft`, `TongueOut`, `TongueUp` |
| 88–95 | `TongueDown`, `TongueRight`, `TongueLeft`, `TongueRoll`, `TongueBendDown`, `TongueCurlUp`, `TongueSquish`, `TongueFlat` |
| 96–101 | `TongueTwistRight`, `TongueTwistLeft`, `SoftPalateClose`, `ThroatSwallow`, `NeckFlexRight`, `NeckFlexLeft` |

---

## 5. Camera / dolly OSC — the `/usercamera/*` and `/dolly/*` sets `[dump]`
VRChat's in-game camera is OSC-controllable. Address literals are `[dump]`; the types and access below
are from the registration `[disasm 2026.4.1: @0x1ABDFC8]`. Value ranges are from VRChat's docs
`[spec: https://docs.vrchat.com/docs/vrchat-202533]`.

### `/usercamera/<name>`

**bool, write-only action (no getter):** `Capture`, `CaptureDelayed`, `Close`.

**bool, read/write:** `ShowUIInCamera`, `Lock`, `LocalPlayer`, `RemotePlayer`, `Environment`,
`GreenScreen`, `SmoothMovement`, `LookAtMe`, `AutoLevelRoll`, `AutoLevelPitch`, `Flying`,
`TriggerTakesPhotos`, `FlingToClose`, `DollyPathsStayVisible`, `AudioFromCamera`, `ShowFocus`,
`Streaming`, `RollWhileFlying`, `OrientationIsLandscape`.

**int, read/write:** `Mode`.

**`Pose`** — read/write, typetag `,ffffff` (position x,y,z then rotation x,y,z).

**float, read/write** (default / min / max from the docs):

| Name | Default | Min | Max |
|---|---|---|---|
| `Zoom` | 45 | 20 | 150 |
| `Exposure` | 0 | −10 | 4 |
| `FocalDistance` | 1.5 | 0 | 10 |
| `Aperture` | 15 | 1.4 | 32 |
| `Hue` | 120 | 0 | 360 |
| `Saturation` | 100 | 0 | 100 |
| `Lightness` | 60 | 0 | 50 (the docs list default 60 with max 50 — inconsistent as published) |
| `LookAtMeXOffset` | 0 | −25 | 25 |
| `LookAtMeYOffset` | 0 | −25 | 25 |
| `FlySpeed` | 3 | 0.1 | 15 |
| `TurnSpeed` | 1 | 0.1 | 5 |
| `SmoothingStrength` | 5 | 0.1 | 10 |
| `PhotoRate` | 1 | 0.1 | 2 |
| `Duration` | 2 | 0.1 | 60 (seconds) |

`Mode` enum `[spec]`: 0 Off · 1 Photo · 2 Stream · 3 Emoji · 4 Multilayer · 5 Print · 6 Drone.

Note: VRChat's 2025.3.3 release notes list a `CameraEars` toggle (audio from camera). This build registers
`AudioFromCamera` for it. `FlingToClose` is in this build and not in the notes `[disasm 2026.4.1]`. The ranges above
are the published slider ranges; whether the client clamps an OSC write to them was not checked.

### `/dolly/<name>` — camera dolly paths `[disasm 2026.4.1: ctor @0x1AB4200]`
| Address | Type | Access | Meaning |
|---|---|---|---|
| `/dolly/Import` | `s` | write | Import a path (JSON string) |
| `/dolly/Export` | `s` | write | Export; reply carries the file path (`~/Documents/VRChat/CameraPaths`) `[spec: wiki]` |
| `/dolly/ExportLocal` | `s` | write | Export in local space |
| `/dolly/Play` | bool | read/write | Play/stop; reply carries the playing state `[spec: wiki]` |
| `/dolly/PlayDelayed` | **int** | write | Play after a delay. VRChat's wiki documents this as a float; the binary registers an int `[disasm 2026.4.1]` `[spec: https://wiki.vrchat.com/wiki/Dolly]` |

Dolly point JSON fields (one path point) `[decomp 2026.4.1: VRC/UserCamera/VRCOscDollyPointMessage.cs]`:
`IsLocal`, `Position`, `Rotation`, `FocalDistance`, `Aperture`, `Hue`, `Saturation`, `Lightness`,
`LookAtMeXOffset`, `LookAtMeYOffset`, `Zoom`, `Exposure`, `Speed`, `Duration`, `Index`, `PathIndex`.

---

## 6. Value enumerations (for §2/§3) `[spec]`

- **Gesture** (`GestureLeft`/`Right`): 0 Neutral · 1 Fist · 2 HandOpen · 3 FingerPoint ·
  4 Victory · 5 RockNRoll · 6 HandGun · 7 ThumbsUp.
- **Viseme**: 0 sil · 1 PP · 2 FF · 3 TH · 4 DD · 5 kk · 6 CH · 7 SS · 8 nn · 9 RR ·
  10 aa · 11 E · 12 I · 13 O · 14 U.
- **TrackingType**: 0 uninitialised · 1 generic (no tracking / desktop) · 2 hands only ·
  3 head+2 hands (3-point) · 4 head, hands, hip · 5 head, hands, feet · 6 full body (6+).

---

## 7. Avatar OSC config file `[file]`
One JSON per loaded avatar, mapping each parameter name to its address and type.

- Path: `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\OSC\<usr_id>\Avatars\<avtr_id>.json`
- Encoding: UTF-8 **with BOM** (read as utf-8-sig). All 454 surveyed files used the BOM.
- The filename is the avatar id in every surveyed file; key order is always `id, name, hash, parameters`.

```json
{
  "id": "avtr_00000000-0000-0000-0000-000000000000",
  "name": "Example Avatar",
  "hash": -1234567890,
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
- **`hash` is an integer, not a string.** It is a signed 32-bit int in all 454 surveyed files (215 of them
  negative) `[file]`. The decomp confirms it: on avatar load the file is read, and if the stored `hash`
  equals the hash of the avatar's current parameter set the file is kept, otherwise it is rebuilt
  `[disasm 2026.4.1: @0x268EB34, @0x26927B4]`. (This corrects an earlier note that marked `hash` as a string.)
- Rebuild rules `[disasm 2026.4.1]`: addresses are copied from the old config by matching `name`; whitespace in
  a name collapses to `_` (regex `\s+`); duplicate resulting names get a `_<n>` suffix; the default address is
  `/avatar/parameters/` + name. An unreadable file logs "Could not load Osc config from".
- No surveyed file used an address outside `/avatar/parameters/`, but VRChat does support remapping via
  `address`, so an app must read this file rather than assume `/avatar/parameters/<name>`.
- Parameter counts in the survey ranged from 28 to 989.

---

## 8. OSCQuery `[dump]`
VRChat runs an OSCQuery server (HTTP + JSON) and advertises it over mDNS as `_oscjson._tcp`;
the OSC endpoint is advertised as `_osc._udp`. The advertised service name is
`VRChat-Client-` + a random suffix `[disasm 2026.4.1]`.
- **Port selection:** the bundled library's defaults are HTTP 8060 / OSC 9000, but VRChat does not use the
  HTTP default: `VRCOscHandler` asks for a **free TCP port** via `Extensions.GetAvailableTcpPort` and serves
  OSCQuery there `[disasm 2026.4.1: @0x29B7D04]`. Discover it over mDNS rather than assuming 8060.
- `GET /` → the node tree: each node has `DESCRIPTION`, `FULL_PATH`, `ACCESS`, `TYPE` (OSC tags),
  `VALUE`, and `CONTENTS` for children. An unknown path returns "OSC Path not found".
- `ACCESS` enum `[disasm 2026.4.1: HostInfo ctor @0xB52AC84]`: 0 NoValue · 1 ReadOnly · 2 WriteOnly · 3 ReadWrite.
- `GET /?HOST_INFO` → `{ NAME, EXTENSIONS, OSC_IP, OSC_PORT, OSC_TRANSPORT }` with `OSC_TRANSPORT = "UDP"`.
  The `EXTENSIONS` map is `{ ACCESS: true, CLIPMODE: false, RANGE: true, TYPE: true, VALUE: true }`
  `[disasm 2026.4.1: @0xB52AC84]`.
- **VRChat is also an OSCQuery client:** it discovers other advertised OSC services (10 s refresh) and sends
  its output to each one found, skipping its own port and any service whose name starts with `VRChat-Client-`
  `[disasm 2026.4.1: @0x29BFD38]`.

An app resolves the service, reads HOST_INFO for VRChat's OSC-in port, and walks the tree for the
live parameter schema instead of the config files.

---

## 9. Binary and official docs compared

Pages compared: docs.vrchat.com `osc-overview`, `osc-as-input-controller`, `osc-avatar-parameters`,
`osc-avatar-scaling`, `osc-trackers`, `osc-eye-tracking`, `oscquery`, all release notes, and creators.vrchat.com
`avatars/face-tracking/osc`. Addresses not listed here are in both.

| Address | In the 2026.4.1 iOS binary | In the official docs |
|---|---|---|
| `/input/UseAxisRight`, `/input/GrabAxisRight`, `/input/MoveHoldFB` | no | yes; the page doubts that the first two work |
| `/input/LookVertical` | yes | only in the 2023.3.2 release notes |
| `/input/ToggleSitStand`, `/input/AFKToggle`, `/input/ShowDebugInfo0`–`9`, `/input/system/click` | yes | no |
| `/avatar/name` | yes | only in the 2026.4.1 release notes |
| `/usercamera/CameraEars` | no (`AudioFromCamera`) | yes, 2025.3.3 notes |
| `/usercamera/AudioFromCamera`, `/usercamera/FlingToClose` | yes | no |
| `/tracking/vrsystem/{head,leftwrist,rightwrist}/pose` | yes | feature only, no address (2023.3.1 notes) |
| `/dolly/*` | yes | no; only the community wiki |

Where they disagree on a value: `AvatarVersion` for a non-SDK3 avatar (2 in the binary, 0 in the docs) and
`/dolly/PlayDelayed` (int in the binary, float in the wiki). The docs leave the config file's `hash` field out.

## 10. Provenance & verify-live

### How the addresses and arg shapes were confirmed
Address literals (`/avatar/change`, `/avatar/parameters/`, `/chatbox/input`, `/chatbox/typing`,
`/input/` + control names, `/input/system/click`, the full `/tracking/*`, `/dolly/*`, `/usercamera/*`
sets) are present in the il2cpp string table (`[dump]`).

The **argument tuples, types, access and value branches** were then read from the disassembled handler
bodies in the iOS 2026.4.1 build (`[disasm 2026.4.1]`): the OSC registration call sites
(`@0x29B4910`, `@0x2AC35A0`, `@0x268F478`, `@0x1ABDFC8`, `@0x1AB47D0`, `@0x2B2CF94`) name each address with
its type and access, and the per-value send paths give the output typetags. This supersedes the earlier
note that arg shapes could not come from the binary. Items still tagged `[spec]` are value *ranges* and
*units* taken from VRChat's public docs; a localhost capture would be the final cross-check.

### Verify live (upgrade `[spec]` → confirmed)
OSC capture is trivial and safe (localhost UDP, no EAC): bind a socket to **9001** to log
VRChat's output, and send to **9000** to drive it. One short capture with OSC enabled in a
world confirms: the per-address arg tuples, bundle-vs-message, and the OSCQuery node tree /
HOST_INFO JSON.
