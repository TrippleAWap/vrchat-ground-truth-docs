# VRChat on Photon: application layer

Status: research notes, compiled 2026-11-21 from public sources only. No traffic was
sent to VRChat or Photon servers while writing this.

This doc covers what VRChat adds on top of Photon Realtime/LoadBalancing: the app
identity, custom auth, how rooms are named, player properties, and the VRChat custom
event codes and their payloads. It does not cover the generic Photon wire format
(eNet-style commands, Protocol 1.8 type codes, fragmentation, datagram encryption).
Those belong in a separate Photon transport/serialization spec.

Confidence tags:
- `[confirmed: <url>]`: a public source states it or shows it in code or a capture.
  "Confirmed" means the source says so. It has not been verified against live traffic.
- `[uncertain]`: an inference, a conflict between sources, or a single unverified
  community claim.
- `TODO` / `SPEC-GAP:`: unknown. The entry says what is missing.
- `[disasm 2026.4.1: @0x…]` / `[decomp 2026.4.1: …]`: read from the iOS client 2026.4.1
  (bundle 2026.4.10100, arm64). Added 2026-12-24. Class names there are obfuscated, so the
  address is the reference. Desktop may differ in tuning values.

Field-level layouts live in [vrchat-events.md](vrchat-photon.md). Where this page
and that page disagree, that page is newer.

Out of scope on purpose: nothing.

Era labels used below:
- **HIST-2021**: PUN-era / SDK2-era formats documented in 2021–2022 (OptoCloud
  VRC-PhotonDocs, vrchatphoton docs, pikkmin/XanotyPhoton bots).
- **CURRENT**: formats seen in 2025–2026 captures (Harmonyasha/VRChat-Event-Codes, updated
  2026-08; Leetfs/VoxTrace; VRCX `photon.js` at HEAD).

Some event numbers mean different things in different eras. Event 7, for example, was
player IK in 2021 and is generic unreliable object sync now. Event 9 does not appear in
current captures. Always dispatch on (era, code).

---

## 1. Transport, application identity, serialization

| Item | Value | Era | Confidence |
|---|---|---|---|
| Photon product | Photon Realtime (LoadBalancing). Current client uses the Photon Realtime **v5** SDK (`Photon.Client.Hashtable` type names). The iOS client carries the Realtime version constant `5.1.9` [decomp 2026.4.1]. | CURRENT | [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OpRaise.md] (type name); v5 framing [confirmed: https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md] |
| Older stack | PUN (Photon Unity Networking) on top of LoadBalancing. Event codes 200–212 are PUN's. | HIST-2021 | [confirmed: https://github.com/vrchatphoton/vrchatphoton.github.io/blob/HEAD/docs/photon.md] |
| Photon AppId | `bf0942f7-9935-4192-b359-f092fa85bef1` (published in a 2021 open-source bot; a 2026 capture shows op 231 param 224 starting with `bf0942f7-…` and calls it "constant") | both | [confirmed: https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/Program.cs], prefix matches [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md] |
| AppVersion (op param 220) | Format `Release_<build>_<photonVersion>`. Seen: `Release_1626_2.5` (current), `Release_2018_server_944_2.5` (2021). | both | [confirmed: Operations.md above; pikkmin Program.cs above]. How `<build>` maps to the VRChat client build number: TODO. |
| Name server | `ns.exitgames.com` was used by the 2021 bot (this is also the old Photon SDK default). The current host is not documented publicly. | HIST-2021 | [confirmed: https://github.com/pikkmin/PhotonAPI/blob/master/API/Connection/ConnectionDetails.cs]; current: TODO |
| UDP port | Game-server traffic seen on UDP **27002**, which is Photon Cloud's alternate game-server port (name server 5058/27000, master 5055/27001, game 5056/27002). | CURRENT | [confirmed: https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md], ports [confirmed: https://doc.photonengine.com/realtime/current/connection-and-authentication/tcp-and-udp-port-numbers] |
| Serialization protocol | GpBinary **Protocol 1.8** (`Protocol18`). Messages start with `0xF3`, then the message type (2=OperationRequest, 3=OperationResponse, 4=Event). | CURRENT | [confirmed: VoxTrace PHOTON.md] |
| Encryption mode | Op 231 param 193 = `13` → `EncryptionMode.DatagramEncryptionGCM` (AES-256-GCM over whole datagrams). Datagram layout seen: `peerId:2, 0x01, challenge:4, nonce:12, ciphertext, tag:16`. | CURRENT | value [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md]; enum `DatagramEncryptionGCM = 13` [confirmed: https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/HEAD/Assets/Photon/PhotonRealtime/Code/Enums.cs]; param 193 = `ParameterCode.EncryptionMode` [confirmed: https://github.com/RugbugRedfern/FPS-Game-Tutorial/blob/HEAD/FPS%20Game/Assets/Photon/PhotonRealtime/Code/LoadbalancingPeer.cs]; datagram layout [confirmed: VoxTrace]. How keys are exchanged (the `EncryptionData`/param 192 returned in the auth response) belongs in the Photon transport spec. TODO there. |
| Expected protocol | Op 231 param 195 = `0` → `ParameterCode.ExpectedProtocol`, value 0 = UDP | CURRENT | param name [confirmed: LoadbalancingPeer.cs above]; `ConnectionProtocol.Udp = 0` [confirmed: https://github.com/ihaiucom/learn.PhotonTrueSync/blob/HEAD/DllCode/Photon3Unity3D/ExitGames.Client.Photon/ConnectionProtocol.cs]. The client passes a `ConnectionProtocol` argument into this param, so `0` is that enum value [disasm 2026.4.1: @0x13225C8]. |
| Region | Op 231 param 210 (`ParameterCode.Region`), e.g. `eu`. The VRChat API region enum is `us, use, usw, usx, eu, jp, unknown`. The 2021 bot connected to `USW`. | both | [confirmed: Operations.md], enum [confirmed: https://github.com/vrchatapi/specification/blob/main/openapi/components/schemas/Region.yaml] (the schema's own description is "API/Photon region.", which suggests the same tokens are used for Photon [uncertain]). Exact API-region → Photon-region-token mapping (e.g. `us` → `usw`?): TODO |

### 1.1 Custom types registered with Photon (HIST-2021)

The 2021 bots register Unity structs as Photon custom types. This matches PUN's defaults
for V/Q/P. VRChat's own codes 100+ came from decompiled client code copied into those bots.

| Code | Char | Type | Payload |
|---|---|---|---|
| 86 | `'V'` | Vector3 | 3 × f32 |
| 81 | `'Q'` | Quaternion | 4 × f32 (x,y,z,w) |
| 80 | `'P'` | Photon Player | i32 actorNr |
| 100 | `'d'` | Vector2 | 2 × f32 |
| 101 | `'e'` | Vector4 | 4 × f32 |

[confirmed: https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Custom/CustomTypes.cs],
[confirmed: https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/ClientExtensions.cs].
These serializers call Photon's static `Protocol.Serialize(float/int/short, …)`, which
writes **big-endian** [confirmed:
https://github.com/ihaiucom/learn.PhotonTrueSync/blob/HEAD/DllCode/Photon3Unity3D/ExitGames.Client.Photon/Protocol.cs].

CURRENT: the iOS client 2026.4.1 registers exactly four types: 87 `'W'` Vector2, 86 `'V'`
Vector3, 81 `'Q'` Quaternion and 80 `'P'` Player [disasm 2026.4.1: @0x13014FC]. Payloads are
big-endian, and Quaternion is written **w, x, y, z** [disasm 2026.4.1: @0x13020E4], unlike the bots.
Codes 100 and 101 are not registered. They exist only inside VRChat's own parameter codec
(`enum VrcParamType` in [vrchat-events.md](vrchat-photon.md)).

### 1.2 Endianness of VRChat-defined byte[] payloads (CURRENT)

VRChat's own `byte[]` payloads are **little-endian** where evidence exists: the event 7
header (`BitConverter.ToInt32(Data, 0)` on x86 is LE) [confirmed:
https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md], the event 10 headers
and the 12-byte position/rotation blobs in event 74, which decode to sensible values only
as LE (§9, re-decoded by the verifier). This is the opposite of Photon's big-endian
`Protocol.Serialize` helpers. The sender of events 7, 9 to 17 and 61 writes its header fields
little-endian too [disasm 2026.4.1: @0x16910A8]. The HIST-2021 event-6 RPC parser (§6.3) used big-endian Photon helpers, so treat
endianness as per-format.

---

## 2. Connection and authentication

### 2.1 Sequence (CURRENT)

```
op 231 AuthenticateOnce   (once per session; not repeated on world change)
op 226 JoinGame #1         params {215, 255}          — location only
  (client makes an HTTPS call to the VRChat API and gets an instance JWE token)
op 226 JoinGame #2         params {191,215,232,241,248,249,250,255} — carries token
... in-room ...
op 254 Leave               no params
op 226 #1 / op 226 #2      next instance
```
[confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md].
The source does not say what JoinGame #1 is for, or what the server answers to it. It is
probably a probe that fails or redirects [uncertain]. Which API endpoint issues the
instance token is TODO. It is not in the community OpenAPI spec
(https://github.com/vrchatapi/specification).

HIST-2021 bots used the plain LoadBalancing flow instead: `ConnectToRegionMaster(region)`,
`SetCustomProperties` on master [confirmed:
https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Photon/PhotonClient.cs], then
`OpJoinRoom` with `CreateIfNotExists = true`, `IsOpen = true`, `IsVisible = true`,
`EmptyRoomTtl = 0`, `DeleteNullProperties = true`, `PublishUserId = false` [confirmed:
https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/ClientExtensions.cs
(`JoinRoom`)].

### 2.2 Op 231 AuthenticateOnce parameters (CURRENT)

> **Runtime capture 2026-12-07** (supersedes 2026-12-04): on the current build the live param-216
> query string is `token=authcookie_<uuid>&user=usr_<id>&hwid=<40 hex>&platform=standalonewindows&unityVersion=6000.0.67f1-DWR`.
> The `unityVersion` carries the **`-DWR` suffix** (confirmed by two frida PID-attach captures of the live retail
> client, after the client bumped 1936→1951); the earlier 2026-12-04 note recorded it plain and is corrected here.
> `ApplicationId` (224) is **still `bf0942f7-9935-4192-b359-f092fa85bef1`** (never rotated); Photon client
> library is `5.1.17.0`; the Name Server is reached over **WSS** (`wss://ns.photonengine.io`), not UDP. The
> custom-auth `token` is confirmed to be the `auth` **cookie**, not a JWT — do not confuse it with the JWT
> *join* token (§4). `hwid` derivation and the exact `AppVersion` (220) string are still open.

| Param | ParameterCode name | Value seen |
|---|---|---|
| 193 | EncryptionMode | `13` (DatagramEncryptionGCM) |
| 195 | ExpectedProtocol | `0` |
| 210 | Region | `eu` |
| 216 | ClientAuthenticationParams | URL query string (below) |
| 217 | ClientAuthenticationType | `0` = `CustomAuthenticationType.Custom` |
| 220 | AppVersion | `Release_1626_2.5` |
| 224 | ApplicationId | `bf0942f7-…` |

Values [confirmed: Operations.md]. Parameter-code names [confirmed: LoadbalancingPeer.cs
(RugbugRedfern link above)]: `ClientAuthenticationType = 217`,
`ClientAuthenticationParams = 216`, `Region = 210`, `AppVersion = 220`,
`ApplicationId = 224`, `EncryptionMode = 193`, `ExpectedProtocol = 195`. `Custom = 0`
[confirmed: same file, `enum CustomAuthenticationType`].

Auth query string (param 216), CURRENT:
```
token=authcookie_<…>&user=usr_<…>&hwid=<40 hex chars>&platform=standalonewindows&unityVersion=2022.3.22f2-DWR
```
[confirmed: Operations.md]. Keys:

| Key | Meaning | Era |
|---|---|---|
| `token` | The VRChat API `auth` cookie value (`authcookie_…`) | both [confirmed: Operations.md; pikkmin Program.cs] |
| `user` | VRChat user id `usr_…` | both [confirmed: same] |
| `hwid` | Machine fingerprint, 40 hex chars (looks like SHA-1 length) | both: CURRENT [confirmed: Operations.md]; also sent by the 2021–22 XanotyPhoton bot [confirmed: XanotyPhoton PhotonClient.cs]. How the client derives it: TODO. Do not fabricate one. |
| `platform` | `standalonewindows`, `android`, … | both: `standalonewindows` CURRENT [confirmed: Operations.md]; `android` in XanotyPhoton [confirmed: PhotonClient.cs]. The pikkmin bot sent only `token` and `user` [confirmed: pikkmin Program.cs]. |
| `unityVersion` | Engine version string. Live value `6000.0.67f1` [capture 2026-12-04]; was `2022.3.22f2-DWR` [confirmed: Operations.md]. Changes with the engine (a 2026 RE repo targets `6000.0.60f1` [confirmed: https://github.com/dwgx/vrchat-il2cpp-re]). |

In Photon's LoadBalancing client, this is `AuthValues.AuthType = Custom` plus one
`AddAuthParameter(k, v)` call per key [confirmed: XanotyPhoton PhotonClient.cs]. Photon
then calls VRChat's custom-auth webhook. The JSON it gets back can be read through
`OnCustomAuthenticationResponse(Dictionary<string, object>)`. Its contents are TODO.

### 2.3 Op 226 JoinGame #2 parameters (CURRENT)

| Param | ParameterCode | Type / value |
|---|---|---|
| 191 | RoomOptionFlags | i32 `35` = `0x23` = CheckUserOnJoin(0x01) \| DeleteCacheOnLeave(0x02) \| BroadcastPropsChangeToAll(0x20) |
| 215 | JoinMode | `1` = CreateIfNotExists |
| 232 | CheckUserOnJoin | bool true |
| 241 | CleanupCacheOnLeave | bool true |
| 248 | GameProperties | byte-keyed room properties (below) |
| 249 | PlayerProperties | string-keyed Hashtable (§4) |
| 250 | Broadcast | bool true |
| 255 | RoomName | location string (§3) |

Values [confirmed: Operations.md]. Names and bit values [confirmed: LoadbalancingPeer.cs,
`RoomOptionBit` enum and `ParameterCode` class]. Decoding `35` as those three flags is
arithmetic on the confirmed bit values. Operations.md itself calls 191/232/241/250
"unidentified".

Room properties (param 248):
```
253 : true        IsOpen            (Photon GamePropertyKey 253)
254 : false       IsVisible         (Photon GamePropertyKey 254)
250 : object[]    PropsListedInLobby
  2 : "eyJhbGciOi…"   instance JWE token (fresh per join)
  3 : 2 (i32)         version from the token response
  4 : 225 (i32)       feature flags; "Active" is the client's name for the combination it sends
  5 : false           constant; stored by the client, never used there
  6 : true            constant; true makes joining clients upload the world metadata (event 25)
  7 : false           constant; stored by the client, never used there
```
Key 4 flags [decomp 2026.4.1]: Impostors 1, AppdmSecondary 0x10, QuickerJoin 0x20,
PropMultipleNetworkIds 0x40, ShiftedUSpeakerID 0x80. Active = 0xE1 = all but AppdmSecondary.
The properties are filled in at [disasm 2026.4.1: @0x29F9B3C] and read back at [disasm 2026.4.1:
@0x21FDE18].

[confirmed: Operations.md]. GamePropertyKey values [confirmed: LoadbalancingPeer.cs].
`IsVisible=false` keeps VRChat rooms out of the Photon lobby listing [uncertain:
inference].

Join response (OperationResponse 226), as read by VRCX:
`Parameters[254]` = own ActorNr, `Parameters[249]` = map actorNr → player properties
(§4), `Parameters[252]` = actor list (int[]), `Parameters[248][248]` = MasterClientId
[confirmed: https://github.com/vrcx-team/VRCX/blob/HEAD/src/stores/photon.js
(`parseOperationResponse`, case 226)]. GamePropertyKey `MasterClientId = 248`
[confirmed: LoadbalancingPeer.cs].

---

## 3. Room name ↔ VRChat instance

The Photon room name (param 255) is the **full VRChat location string**:

```
wrld_<uuid>:<instanceName>[~<accessType>(usr_<uuid>)][~region(<region>)]…
e.g. wrld_ed4a3561-…:97783~hidden(usr_…)~region(eu)
     wrld_...:26691~private(usr_...)~region(us)
```
- CURRENT [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md;
  https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md]. Operations.md says it is
  "the same one the game shows in its own log".
- HIST-2021: a bot joined `wrld_<uuid>:785` (no tags) with `CreateIfNotExists` and
  `MaxPlayers = capacity * 2` [confirmed:
  https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/VRChatClient.cs,
  ClientExtensions.cs].
- How the location string is normalised (tag order, which tags such as `~group(…)`,
  `~groupAccessType(…)`, `~canRequestInvite`, `~nonce(…)` are kept): TODO. The instance
  tag grammar belongs in the VRChat Web API spec.
- The region tag and op 231's region parameter should agree [uncertain].

---

## 4. Player (actor) custom properties

### 4.1 What the client sends (CURRENT): op 226 param 249

```
faceTrackingVersion     i32    1
modTag                  bool   False      (constant)
isInvisible             bool   False      (constant)
inVRMode                bool   False
showSocialRank          bool   True
showGroupBadgeToOthers  bool   True
groupOnNameplate        string grp_…      ("" when no group is shown)
useImpostorAsFallback   bool   False      (True in the older Operations.md capture)
avatarEyeHeight         i32    880        (absent on first join of a session)
avatarHipHeight         f32    0.5976793  (absent on first join of a session)
```
[confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md].
`faceTrackingVersion`, `modTag` and `useImpostorAsFallback = False` come from a 2026-12-06 retail
capture, and the iOS client writes the keys in this order with `modTag` and `isInvisible` as
constants [disasm 2026.4.1: @0x2C69D68].
The units of `avatarEyeHeight` are TODO. 880 is an integer, possibly millimetres
[uncertain].

### 4.2 What other clients see (CURRENT)

Player properties arrive in the JoinGame response (§2.3), in event 255 Join (param 249),
and in event 253 PropertiesChanged (param 251). Keys seen:

```
showSocialRank, avatarEyeHeight, avatarHipHeight, isInstanceCreator,
canModerateInstance, platform, inVRMode, groupOnNameplate,
showGroupBadgeToOthers, useImpostorAsFallback,
user: { id, displayName, developerType, currentAvatarImageUrl,
        currentAvatarThumbnailImageUrl, profilePicOverride, userIcon,
        last_platform, allowAvatarCopying, pronouns, status,
        statusDescription, bio, tags, ageVerified, ageVerificationStatus,
        iconUrl, iconFrame, nameplateEffect, profileEffect,
        bannerType, bannerColor, bannerUrl },
avatarDict / favatarDict: { id, name, description, …,
        unityPackages: [{ assetUrl, unityVersion, unitySortNumber, assetVersion,
                          platform, variant, scanStatus, performanceRating }],
        syncedExpressionParameterMap }
```
[confirmed: VoxTrace PHOTON.md §4; VRCX photon.js (`parsePhotonUser`, cases 226/253/255)].
Per source: `profilePicOverride`, `userIcon`, `bio`, `tags` in `user`, and
`showGroupBadgeToOthers`, `useImpostorAsFallback` at top level come from VRCX only; avatar
`id, name, description, authorId, authorName, imageUrl, thumbnailImageUrl, releaseStatus,
tags` come from VRCX `parsePhotonAvatar`; the rest of `user` and `unityPackages` come from
VoxTrace. `avatarHipHeight` is in neither receive-side list; it is assumed to be relayed
because the client sends it [uncertain].
`favatarDict` is the fallback avatar [uncertain: inferred from the name and VRCX usage].

The client only sends the settings in §4.1, yet peers receive `user`, `avatarDict`,
`isInstanceCreator`, `canModerateInstance` and so on. So the **server fills in
authoritative user and avatar records**, probably from the VRChat API [uncertain:
inference from Operations.md + VRCX]. Event 40/42 (§6.9) then asks the server to refresh
those records.

### 4.3 HIST-2021 client-set properties

Bots set these themselves via `SetProperties`:
```
user            { id, … }        (bot set only "id"; other clients read id/username/displayName/allowAvatarCopying)
avatarDict      full API avatar JSON incl. unityPackages
modTag          string ("" in pikkmin; null in XanotyPhoton)
isInvisible     bool
avatarVariations (= avatar id), status ("active"), statusDescription   (pikkmin only)
inVRMode        bool
showSocialRank  bool
steamUserID     string ("0" when none)
avatarEyeHeight int   (XanotyPhoton only, random 1..6665)
```
That a set `modTag` marks VRChat staff is [uncertain]: VRCX shows "Moderator has joined
<modTag>" whenever the key is present at all (`typeof user.modTag !== 'undefined'`), not
when it is non-empty [confirmed: VRCX photon.js `photonUserSusieCheck`].
[confirmed: https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/ClientExtensions.cs
(`SetCustomProperties`); https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Photon/PhotonClient.cs
(`OnConnectedToMaster`)]. `modTag` → "Moderator has joined" display [confirmed: VRCX
photon.js]. `steamUserID` does not appear in the CURRENT captures. `modTag` is now sent by every
client as `false` (§4.1), so its presence no longer marks anyone.

---

## 5. RaiseEvent envelope

Outgoing custom events go out as op **253** RaiseEvent:

| Param | Name | Notes |
|---|---|---|
| 244 | Code | event code (byte) |
| 245 | Data | payload; may be absent (an event with no payload is valid) |
| 252 | ActorList | i32[] target actors; omitted for a normal broadcast |
| 246 / 247 | ReceiverGroup / Cache | standard Photon RaiseEventOptions |

244/245/252 [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md;
param names: LoadbalancingPeer.cs]. Operations.md says it "never saw more than three
parameters" on op 253, so 246/247 are not in the CURRENT captures; their codes are
confirmed only as Photon `ParameterCode.ReceiverGroup = 246`, `Cache = 247`
[confirmed: LoadbalancingPeer.cs]. VRChat sends `246 = 1` (All) for several events today, for
example 21 to 23, 25, 43 and 44 [disasm 2026.4.1: @0x16A0758].

Incoming `EventData`: `Code`, `Parameters[245]` = CustomData, `Parameters[254]` = sender
ActorNr. Sender is **0** for server-relayed events (20, 24, 51, 53, 74) and **−1** for
226 AppStats [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md].

SendOptions: voice, movement and moderation each use their own channel and delivery mode
[confirmed: Operations.md]. Small events use channel 0, reliable. Event 8 uses channel 24, and
serialized objects use per-object channels 25 to 253. The table is in
[vrchat-events.md](vrchat-photon.md)
[disasm 2026.4.1: @0x16910A8, @0x16A4C38]. HIST-2021 bots
disagree: pikkmin sent 202 on channel 1 reliable with AddToRoomCache; XanotyPhoton sent 202
with `RaiseEventOptions.Default` and `SendOptions.SendReliable` (channel 0), and 33 on
channel 0 reliable [confirmed: pikkmin ClientExtensions.cs; XanotyPhoton PhotonClient.cs].

---

## 6. VRChat event codes

### 6.0 Master table

| Code | HIST-2021 meaning | CURRENT meaning | Data type (CURRENT unless noted) |
|---|---|---|---|
| 1 | Voice (USpeak) | Voice (USpeak/Opus) | byte[] |
| 2 | ExecutiveMessage (server → client kick/alert text) | "Show message on screen" | string |
| 3 | PastEvents (request to master) | sync request aimed at one actor (`252=[actor]`, no 245) | none |
| 4 | SyncEvents (master → joiner) / "cached event" | past event-6 records from the master (VRCX: param 254 = new master) | byte[][] |
| 5 | SyncFinished | "ask master for a data sync" (`252=[actor]`) | none |
| 6 | ProcessEvent / VRCEvent RPC | RPC trigger | byte[] |
| 7 | UnreliableSerialization (player IK, camera, muscles, ping) | unreliable object sync (e.g. drone); can carry movement | byte[] |
| 8 | InterestManagement | out: interest table (byte[]); in: bool | see §6.6 |
| 9 | ReliableSerialization (AV3 params, Udon sync, late-join pos) | chunked large sync; still in the 2026.4.1 client, not seen in captures | byte[] |
| 10 | — | Udon sync, scene objects | byte[] |
| 11 | — | Udon sync, large bodies (chunked FlatBuffers) | byte[] |
| 12 | — | Player movement / IK | byte[] |
| 13 | — | Avatar parameter sync (~20 Hz) | byte[] |
| 14 / 15 / 61 | — | Props: small / large (chunked) / small manual sync | byte[] |
| 16 / 17 | — | Physics object sync / continuous Udon sync (older notes: VRCPickup) | byte[] |
| 18 | — | Udon RPC call (network event) | Dictionary<byte,object> |
| 20 | — | "Join world" (sender 0): owner of every object | i32[][] of `[viewId, actorNr]` |
| 21 / 22 | — | Ownership request / take ownership `[viewId, actorNr]` | i32[2] |
| 23 | — | Restricted views: scene views whose owner must approve a transfer. From every joining client | object[1] { i32[] viewIds } |
| 24 / 25 | — | Instance snapshot in / world metadata out, from every joining client (chunked gzip → FlatBuffers) | object[] |
| 26 / 27 | — | App suspended or resumed / new master actor (server only) | bool / i32 |
| 28 / 29 | — | A player's / the instance's persistent data restored (server) | i32 actor / — |
| 30 | — | Request no persistence | null |
| 33 | ExecutiveAction (moderation) | Moderation / instance control | Dictionary<byte,object> |
| 34 | RatelimitValueSync | Network limits (requested by raising empty 34) | Dictionary<byte,object> |
| 35 | RatelimitUpdate | Resets the event counters, ~1 Hz, no payload | null / i32[] |
| 40 | UserRecordUpdate (short bitmask) | Same bitmask with more bits (§6.9) | short |
| 42 | UserRecordUpdate2 (changed props only, added build 1169) | user-state broadcast, e.g. `{inVRMode}` | Hashtable |
| 43 / 44 | — | Chatbox message / typing indicator | string / byte |
| 50 | — | World store: purchase made | string (purchase token) |
| 51 | — | World store: purchase confirmed `[i32 buyer, bool, Dictionary[] products]` (sender 0) | object[] |
| 52 | — | World store: product used on an object | string[2] out, object[3] in |
| 53 | — | World store: list of product owners | string[2] out, object[3] in |
| 60 | PhysBonesPermissions | PhysBones permissions | i32[] out, i32[][] in (string[] out in HIST-2021) |
| 66 | — | anti-cheat heartbeat | — |
| 67 | — | Mobile app integrity component, out of scope | string[3] |
| 70 | — | VRCX handles portal spawn as 70 (sub-codes 20–24); not in the 2026.4.1 iOS client | object[] [uncertain] |
| 71 | — | Emoji (legacy; replaced by 76); not in the 2026.4.1 iOS client | object[] |
| 72 | — | Focus-view camera state | byte |
| 73 | — | Content access token request / reply | Dictionary<byte,object> / Hashtable |
| 74 | — | Placed objects (portal, sticker, print, camera, drone, props, warp effect, gift, share) | Dictionary<byte,object> |
| 76 | — | Emoji (`{0:id, 1:JWT}`) | Dictionary<byte,object> |
| 77 | — | Instance content settings changed (server) | Dictionary<string,object> |
| 78 | — | Gift activation | Dictionary<byte,object> |
| 198 | — | Local only: one unpacked entry of event 24 | — |
| 199 | — | Bulk data: several events in one gzip stream (server) | byte[] |
| 200–212 | PUN: 200 RPC, 201 SendSerialize, 202 Instantiation, 203 CloseConnection, 204 Destroy, 205 RemoveCachedRPCs, 206 SendSerializeReliable, 207 DestroyPlayer, 208 AssignMaster, 209 OwnershipRequest, 210 OwnershipTransfer, 211 VacantViewIds, 212 levelReload | 202 Player Instantiate (Hashtable) still listed | — |
| 223 | Photon AuthEvent | Photon AuthEvent | Photon-internal |
| 226 | AppStats | AppStats (sender −1) | Photon-internal |
| 253 | PropertiesChanged | PropertiesChanged | Photon-internal |
| 254 | Leave | Leave | Photon-internal |
| 255 | Join | Join | Photon-internal |

Sources: HIST-2021 column [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/README.md;
https://github.com/vrchatphoton/vrchatphoton.github.io/blob/HEAD/docs/photon.md]. CURRENT
column [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/README.md
and the Both/OnEvent/OpRaise/UnSorted pages]. PUN constants [confirmed:
https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/PhotonClasses.cs
(`class PunEvent`)]. LoadBalancing event codes 223/226/253/254/255 [confirmed:
LoadbalancingPeer.cs `class EventCode`]. Codes 14, 15, 20 to 30, 50 to 53, 61, 67, 72, 73, 77, 78,
198 and 199 [disasm 2026.4.1: name table @0x21414A8, receivers @0x28C4364 and @0x286BF1C]. The
2026.4.1 client still handles 209 and 210 like 21 and 22. The vrchatphoton table lists "200 SendSerialize";
PUN's own source has 200 = RPC and 201 = SendSerialize, so that entry is wrong.

VoxTrace labels 253/254/255 as unknown VRChat events. They are the standard LoadBalancing
PropertiesChanged/Leave/Join events [confirmed: LoadbalancingPeer.cs].

Event-frequency sample from one 2025/26 idle session: 13 ×6946, 11 ×514, 35 ×496,
66 ×213, 10 ×26, 24 ×12, 28 ×8, 33 ×7, 8 ×7, 60 ×7, 74 ×7, 6 ×5, 22 ×5, 253 ×3, 34 ×2,
20 ×2, 5 ×2, 255 ×2, 73 ×2, 254 ×1, 42 ×1. Events 7 and 9 were absent while the player
stood still [confirmed: VoxTrace PHOTON.md §5]. VoxTrace does not mention 12, which
fits with no movement.

### 6.1 Event 1: Voice (USpeak + Opus)

HIST-2021 layout:
```c
struct USpeakHeader {          // event 1 CustomData (byte[])
    int32  senderActorNr;      // Photon ActorNr of sender
    int32  serverTicks;        // server time at send
    USpeakPacket packets[];    // normally 2–3, until end of buffer
};
struct USpeakPacket {
    uint16 index;              // per-packet counter, wraps
    uint16 size;               // opus byte count
    uint8  opus[size];         // one Opus packet (first byte = TOC)
};
```
[confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/Voice/README.md,
https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/Voice/imhex.h]. The ImHex pattern
reads `size` at offset +2 of each packet and steps `size + 4`. The pattern uses ImHex's
default (little-endian) byte order [uncertain: no explicit endianness pragma].
- HIST: max single USpeak packet `0x3FF` (1023) bytes. The current client checks the whole payload
  instead: 17 to 1027 bytes [disasm 2026.4.1: @0x224A228].
- Opus: band mode 48 kHz, bitrate listed as "24 kHz" (likely 24 kbit/s), "Opus Delay"
  20 ms, stereo [confirmed: Voice/README.md]. Reading "Opus Delay 20 ms" as a 20 ms
  frame size is [uncertain].
- Note: the ImHex `getUSpeakPacketCount()` loop starts at offset 0, not after the 8-byte
  header, so its packet count is not a reliable reference [confirmed: imhex.h]; the
  struct layout itself is what matters.

CURRENT changes: the actor number is **no longer in the payload**. The payload "starts
with a server timestamp, followed by Opus frames. Each frame carries its own sequence
number and length" [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md].
So the CURRENT layout is `int32 serverTime` + `USpeakPacket[]`, little-endian, with the same
packet header [disasm 2026.4.1: writers @0x2FFCAF8 and @0x2FA4868, readers @0x2249E0C and
@0x2FA3AD4]. Current voice is mono, 48 kHz, 20 ms frames. Details:
[voice audio](../content/voice-audio.md).

Rate limit HIST-2021: 60/s (§6.8).

### 6.2 Events 3/4/5: past-event sync and master sync

HIST-2021 [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/PastEvents/README.md,
SyncEvents/README.md, SyncFinished/README.md]:
- 3 PastEvents: raised on join, sent only to the room master, no data.
- 4 SyncEvents: master → requester; cached past events. Format never documented.
- 5 SyncFinished: master → requester; no data.

CURRENT [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Operations.md, OnEvent.md]:
- `op253 {244:3, 252:[actorNr]}` goes out shortly after join, aimed at one actor who was
  already in the room. No payload.
- `op253 {244:5, 252:[actorNr]}` asks the master for a data sync. No payload.
- VRCX treats incoming event 4 as "master changed" and reads `Parameters[254]`
  [confirmed: VRCX photon.js case 4].
- Late-join state now mostly comes from event 24 snapshots (§6.10), plus serialization.
  Creator docs confirm that late joiners get the latest synced variables, but **events
  are not replayed** [confirmed:
  https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/late-joiners.md].

### 6.3 Event 6: ProcessEvent / RPC

HIST-2021 (SDK2 `VRC_EventHandler`): `VrcEventType` enum, index = value:
```
0 MeshVisibility  1 AnimationFloat  2 AnimationBool  3 AnimationTrigger
4 AudioTrigger    5 PlayAnimation   6 SendMessage    7 SetParticlePlaying
8 TeleportPlayer  9 RunConsoleCommand 10 SetGameObjectActive 11 SetWebPanelURI
12 SetWebPanelVolume 13 SpawnObject 14 SendRPC       15 ActivateCustomTrigger
16 DestroyObject  17 SetLayer       18 SetMaterial   19 AddHealth
20 AddDamage      21 SetComponentActive 22 AnimationInt 23 AnimationIntAdd
24 AnimationIntSubtract 25 AnimationIntMultiply 26 AnimationIntDivide
27 AddVelocity    28 SetVelocity    29 AddAngularVelocity 30 SetAngularVelocity
31 AddForce       32 SetUIText      33 CallUdonMethod
```
The real enum has no value 23, so from AnimationIntAdd on every number in this list is one too
low: AnimationIntAdd is 24 and CallUdonMethod is 34 [decomp 2026.4.1:
VRCSDKBase/VRC/SDKBase/VRC_EventHandler.cs; same in a June 2025 desktop dump].

[confirmed: https://github.com/vrcx-team/VRCX/blob/HEAD/src/shared/constants/photon.js
(`photonEventType`)]. VRCX logs `EventType > 34` as "non existent RPC" [confirmed:
VRCX photon.js `parseVRCEvent`]. Type 14 (SendRPC) carries names such as
`ChangeVisibility`, `PhotoCapture`, `TimerBloop`, `ReloadAvatarNetworkedRPC`,
`ReleaseBones`, `SpawnEmojiRPC` [confirmed: same].

`VrcBroadcastType`: 0 Always, 1 Master, 2 Local, 3 Owner, 4 AlwaysUnbuffered,
5 MasterUnbuffered, 6 OwnerUnbuffered, 7 AlwaysBufferOne, 8 MasterBufferOne,
9 OwnerBufferOne (implicit enum ordinals)
[confirmed: https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Custom/CustomTypes.cs].
The XanotyPhoton copy of `VrcEventType` ends at 32 SetUIText (no 33 CallUdonMethod);
VRCX's list has 34 entries (0–33) [confirmed: both files].

HIST-2021 RPC record as parsed by XanotyPhoton (Photon `Protocol.Deserialize`, so
**big-endian**). Field names come from that parser. Several are unnamed in the source:
```
f32   unk0
i32   unk1
i16   nameLen;  u8 name[nameLen]          // rpcName (UTF-8)
i32   eventType                           // VrcEventType
i16   unk2
i32   unk3
f32   unk4
i32   unk5
i16   strLen;   u8 parameterString[strLen]
f32   unk6
i16   broadcastType                       // VrcBroadcastType
i16   bytesLen; u8 parameterBytes[bytesLen]
```
[confirmed: CustomTypes.cs `RPC.Deserialize`; field order and widths re-checked]. It is
not clear whether this record is the raw event-6 payload or a nested custom type inside
it: the `RPC` class is never passed to `RegisterType` in that file, so no type code is
known [uncertain].

CURRENT: payload is `byte[]`. The method-name string starts at **offset 26**. A
community snippet does `UTF8.GetString(packet, 26, len-26)` and strips control characters.
Outputs look like `(Camera) >> ChangeVisibility`, `>> PlayEmoteRPC` [confirmed:
https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md]. The 26-byte header
is not fixed: it is a type byte, two i32, an empty object path, the event type, flags and the
numeric parameters, then the string. With a non-empty path the string starts later. Full
little-endian record: `struct VrcRpcCurrent` in [vrchat-events.md](vrchat-photon.md)
[disasm 2026.4.1: @0x28B6728]. VoxTrace also sees avatar parameter names such as `DisableGravities`
inside event-6 data [confirmed: VoxTrace PHOTON.md].

### 6.4 Events 7 / 12 / 14 / 16 / 17: serialization (movement, IK, objects)

HIST-2021 event 7 carried player network stats (ping, ping variance, delta time, packet
quality), camera physics (pos, rot, flags), player physics (pos, rot, flags) and
muscles. Its binary layout was kept private by its authors [confirmed:
https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/UnreliableSerialization/README.md].
This doc does not use the private "Sensitive" repo it links to.

CURRENT:
- **7**, unreliable object sync. The header is
  `i32 viewId = ToInt32(Data,0); i32 serverTime = ToInt32(Data,4)` (LE). Position and
  rotation follow later. Bytes between header and position are animator/pose state
  [confirmed: Both.md].
- **12**, player movement/IK. Starts with a server timestamp and a flag saying whether
  tracking data is present. If it is, position, rotation (compressed, not 4 × f32) and the
  IK payload follow. It is sent at most 5 times per second on desktop and mobile and 20 times in
  VR by default ([send rate](vrchat-movement-avatars.md)). The payload has no actor number; the sender is the Photon sender.
  Receivers interpolate on the embedded timestamp. It uses its own channel [confirmed:
  Both.md, OpRaise.md].
- **14** props, **16** object sync (viewId + server timestamp, then position), and
  **17** (continuous Udon sync; the source says VRCPickup) all have the same shape as 7 [confirmed: Both.md].
- **13**, avatar parameter sync, ~20 Hz. It has a 10-byte header (view id, server time, chunk
  index, chunk count) and then a FlatBuffers chunk [disasm 2026.4.1: @0x16910A8]. VoxTrace's
  "8-byte header followed by a Protocol18 array" [VoxTrace PHOTON.md §4] is wrong for this
  build: the two extra bytes and the FlatBuffers root offset look like one.
- **9**, **11** and **15** use the same 10-byte header; **61** is the small manual-sync prop.
- Bodies are described in [vrchat-movement.md](vrchat-movement-avatars.md).

### 6.5 Udon sync: events 10 / 11 / 18 (CURRENT)

- **10**, scene-owned objects. Compact, never chunked. Starts with
  `i32 networkId (LE)` and `i32 timestamp (LE)`, then the variable bytes, whose shape
  depends on the Udon program. In captures, the owner of the scene objects relays the
  state [confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md].
  Test vectors in §9.1.
- **11**, large Udon bodies. Header = `i32 networkId`, `i32 serverTime`, `u8 chunkIndex`,
  `u8 chunkCount` [disasm 2026.4.1: @0x16910A8]. The server time is the "message id" of older
  notes: all chunks of one message share it. Body = a **FlatBuffers** buffer that is valid only
  after every chunk has been joined. Variables come either "named" (with name and type tag) or
  "positional" [confirmed: Both.md].
- **18**, Udon network event (RPC): `Dictionary<byte, object>`

  | Key | Type | Meaning |
  |---|---|---|
  | 0 | byte | target: 1 owner, 2 everyone else |
  | 1 | i32 | Fletcher-32 of the entry-point name (unsigned value carried in a signed field); see [Udon runtime](../content/udon-runtime.md#name-hash) |
  | 2 | i32 | view/network id |
  | 3 | byte | component index: which behaviour on the object (older notes: argument count) |
  | 4 | byte[] | arguments, FlatBuffers table |
  | 5 | i32 | split info, only when arguments are split |
  | 255 | u32 | local rate-limit key; removed before sending |

  Types [confirmed: Both.md]; meanings [disasm 2026.4.1: @0x16F256C, @0x214E070]. Test vector in
  §9.3. Hash function, target values and argument table: [Udon runtime](../content/udon-runtime.md).
- Creator-side limits that shape these payloads [confirmed:
  https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/network-details.md,
  .../events.md]:
  - Udon output ~11 KB/s
  - manual sync ≤ 280,496 B per serialization; continuous sync ~200 B per serialization
  - network events take ≤ 8 parameters and ≤ 16 KB of parameters in total
  - events with more than 1024 B of parameters are split into 1 KB internal events
    (16 KB = 16 events)
  - outgoing hard cap ~18 KB/s
  - per-sender ordering is guaranteed unless a user-defined rate limit reorders it
  - strings travel as UTF-8; arrays add an i32 length per string entry
  - `char[]` is UTF-16

### 6.6 Event 8: interest management

HIST-2021: client → server is a list of
`{ i32 viewId; u8 setting1; u8 setting2; }` entries. Server → client, about once per
second, is an `int[]` of the actor ids we are receiving from [confirmed:
https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/InterestManagement/README.md].
Conflict: Harmonyasha says outgoing 8 "used to be a plain `INT32[]` of actor numbers and
was documented as 'Voice Listeners'" [confirmed: OpRaise.md]. That does not match
OptoCloud's `{viewId, u8, u8}` records; there may have been more than one historical
form [uncertain].

CURRENT: outgoing is a packed `byte[]` table of `(networkId, stateByte)` records. The same
list can also be sent **compressed**; the first byte tells the two forms apart. A player
missing from the table is not serialized to you at all, voice included. Network ids
split into owner + local object id. Incoming 8 is a single `bool` (sender 0)
[confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OpRaise.md,
OnEvent.md]. VoxTrace sees param 245 as a bool [confirmed].

Records are 5 bytes: `u8 rate` (at most 250) then `i32 LE networkId`. When the table is 65 bytes
or more and compression helps, the client sends `0xFF` followed by a gzip stream of `i32 LE`
length plus the same records [disasm 2026.4.1: @0x168F7A4, @0xB60EA28]. The client's name for this
event is `frequency_request`, so the byte is an update rate [uncertain: unit].

### 6.7 Event 33: moderation / ExecutiveAction

Payload `Dictionary<byte, object>`; sub-type is in key 0.

HIST-2021 keys [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/ExecutiveAction/README.md]:

| Key | Name | Notes |
|---|---|---|
| 0 | Type | ModNetworkEvent (below) |
| 1 | Target_User | target ActorNr |
| 2 | Message | text |
| 3 | Main_Property | contextual |
| 5 | Heading | alert header |
| 6 | Location_Data | teleport |
| 8 | World_Id | warp |
| 9 | Instance_id | warp |
| 10 | Blocked_Users | bool or i32/i32[] depending on context |
| 11 | Muted_Users | bool or i32/i32[] |

ModNetworkEvent: 1 Enforce_Moderation, 2 Alert, 3 Warn, 4 Kick, 5 Vote_Kick,
6 Public_Ban, 7 Ban, 8 Mic_Off, 9 Mic_Volume_Adjust, 10 Friend_Change,
11 Warp_To_Instance, 12 Teleport_User, 13 Query, 20 Request_PlayerMods,
21 Reply_PlayerMods, 22 Block_User, 23 Mute_User [confirmed: same].

Seen in use (CURRENT unless noted):
- **21, block/mute state** (incoming). Single form:
  `{0:(byte)21, 1:(i32)actorNr, 10:(bool)blocked, 11:(bool)muted}`. List form (key 1
  absent or 0): `10:i32[] blockedActors, 11:i32[] mutedActors` [confirmed:
  https://github.com/vrcx-team/VRCX/blob/HEAD/src/stores/photon.js case 33;
  https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md]. These say how
  *others* moderate *you*, so a client can hide or mute itself for those viewers.
- **13 and 25, vote to kick**: 13 asks, 25 gives the result [disasm 2026.4.1: @0x1767B3C]; key 2 = template string with `{{name}}`
  placeholders, key 14 = Dictionary of substitutions [confirmed: VRCX photon.js].
  Sub-code 25 is not in the HIST-2021 table.
- **20, request player-mods** (HIST-2021 outgoing, on join, to Others, reliable,
  channel 0, DoNotCache): `{0:(byte)20, 3:string[][]}`. The bot built key 3 by
  BinaryFormatter-*deserializing* a constant base64 blob into a `string[][]`; the value
  on the wire is a Photon-serialized `string[2][]` whose two inner arrays are empty (the
  verifier decoded the blob: a 2-element `string[][]` holding two zero-length `string[]`)
  [confirmed:
  https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Photon/PhotonClient.cs].
  The two inner arrays are the blocked and the muted user ids, in that order. Today's client
  still sends this, as the answer to a server request of the same type; it also echoes the
  request's key 12 (`i32[]`) [disasm 2026.4.1: @0x178CD88].
- 2026.4.1 handles 2, 8, 9, 11, 12, 13, 20, 21, 24, 25 and 32, and sends 5, 8, 9, 13, 20, 22 and 23.
- Kick/ban/warn are server-authoritative (OptoCloud marks 33 "Authoritative: Yes").
  HIST-2021 event 2 ExecutiveMessage carries the disconnect reason string [confirmed:
  https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/ExecutiveMessage/README.md].
- HIST-2021 rate limit: 2/s.

### 6.8 Events 34 / 35: rate limiting

- 34 RatelimitValueSync (server → client). HIST-2021 data is `Dictionary<byte,int>`
  mapping event code → allowed rate per second:
  `{1:60, 3:5, 4:200, 5:50, 6:400, 7:500, 8:1, 9:75, 33:2, 40:1, 42:1, 60:1, 202:1, 209:20, 210:90}`
  [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/RatelimitValueSync/README.md].
  CURRENT data is `Dictionary<byte,object>` where key 0 holds
  `Dictionary<byte,int>` (event code → maximum events per period, not a cooldown). Key 1 is
  the same for bytes, key 3 the total byte budget and key 4 its reserve
  [disasm 2026.4.1: @0x2149284]. A period is one second: the client clears its counters itself every
  second, and also when event 35 arrives [disasm 2026.4.1: @0x214C390]. The client's built-in
  values and all keys are in [vrchat-events.md](vrchat-photon.md). The client applies
  them itself. The table is requested
  by raising `op253 {244:34}` with no payload right after join [confirmed:
  https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md, Operations.md].
  **A well-behaved client must honour this table.**
- 35 RatelimitUpdate: HIST-2021 `null` or `int[]` of rate-limited actors, 1 Hz
  [confirmed: OptoCloud RatelimitUpdate/README.md]. CURRENT: no payload, sender 0,
  "ping-ish" [confirmed: Harmonyasha OnEvent.md]. It clears the per-period counters
  (`reset_event_counts`) [disasm 2026.4.1: @0x21444F0].

### 6.9 Events 40 / 42: user-record refresh

- 40 (HIST-2021): `short` bitmask. Bits: 0 Avatar, 1 Fallback_Avatar, 2 User_Icon,
  3 Status, 4 Allow_Avatar_Copying, 5 Profile_Picture, 6 Bio. Raised after the
  matching API change; the server then broadcasts SetActorProperties with fresh API data
  [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/UserRecordUpdate/README.md].
  CURRENT: listed as "Avatar Refresh?", int16 [confirmed: Harmonyasha OpRaise.md]. It is the
  same bitmask; bit 5 is now Profile_Banner, and bits 7 to 12 are Bio_Links, Tags, Pronouns,
  AgeVerificationStatus, Avatar_Look and Profile_Decorations [decomp 2026.4.1].
- 42: added in build 1169 (the IK 2.0 beta prep). It replaces op 252 SetProperties and
  sends only changed properties [confirmed:
  https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/UserRecordUpdate2/README.md].
  CURRENT outgoing is a string-keyed Hashtable, e.g. `{"inVRMode": bool}`, sent to Others,
  not cached [confirmed: Harmonyasha OpRaise.md]. Incoming 42, per VRCX:
  `Parameters[254]` = actor, `Parameters[245]` = properties dict shaped like §4.2
  [confirmed: VRCX photon.js case 42].

### 6.10 Events 24 / 25: instance snapshot (CURRENT)

- 24 (incoming, sender 0, once at join): `object[] { i32 msgId, i32 chunkCount,
  i32 chunkIndex, byte[] chunk }`. Reassemble the chunks in order. The result is
  compressed and contains a FlatBuffers buffer with Udon object state.
- 25 (outgoing): `object[] { i32 chunkCount, i32 chunkIndex, byte[] chunk }`. The joined
  stream is **gzip** (the first chunk starts with a gzip header). Inflated, it is an index
  followed by records keyed by object id. Sent reliably, on channel 0 in 2026.4.1.

[confirmed: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md]. The
chunk size is TODO. Both directions use the same format: a gzip stream holding an `i32 LE` length
and a `WorldMetadata` FlatBuffer [disasm 2026.4.1: @0x16E0BBC, @0xB60EDFC]. Its fields are listed in
[vrchat-events.md](vrchat-photon.md).

### 6.11 Event 202: instantiate (player join → ready)

HIST-2021 PUN-style Instantiation Hashtable (byte keys) [confirmed:
https://github.com/pikkmin/PhotonAPI/blob/master/Examples/VRChat/ClientExtensions.cs;
https://github.com/d4ne/XanotyPhoton/blob/main/Modules/VRChat/Photon/PhotonClient.cs]:
```
0 : "VRCPlayer"            prefab name
1 : Vector3 position       (custom type 'V')
2 : Quaternion rotation    (custom type 'Q')
4 : int[] viewIDs          pikkmin: [A·100000+1, A·100000+2]; XanotyPhoton: +1..+4  (A = own ActorNr)
6 : int time               pikkmin: Environment.TickCount (local!); XanotyPhoton: LoadBalancingPeer.ServerTimeInMilliSeconds
7 : int instantiationId    = viewIDs[0]
```
Options: pikkmin used AddToRoomCache, reliable, channel 1; XanotyPhoton used
`RaiseEventOptions.Default` + `SendOptions.SendReliable` (no room cache, channel 0)
[confirmed: both files]. PUN itself writes `PhotonNetwork.ServerTimestamp` into key 6, so
server time is the intended value. The keys match PUN's `SendInstantiate`
(0 prefab, 1 pos, 2 rot, 3 group, 4 viewIDs, 5 data, 6 ServerTimestamp,
7 instantiationId, 8 levelPrefix) [confirmed:
https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/NetworkingPeer.cs].
VRChat's view-id multiplier was 100000 (built by string concatenation
`ActorNumber + "00001"`). Stock PUN uses `MAX_VIEW_IDS = 1000` [confirmed:
https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/PhotonNetwork.cs].

View-id suffixes (HIST-2021): `00001` VRCPlayer, `00002` USpeak, `00003`
PlayableController, `00004` BigData [confirmed:
https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/README.md]. CURRENT: `00003` is the big-data
view (player state) and `00004` the avatar parameters [disasm 2026.4.1: @0x14527E4].

CURRENT receivers ignore event 202. Each client creates the player objects from the actor list, and
the first event 12 with a root transform places them [disasm 2026.4.1: @0x28C4364, @0x14527E4].

OptoCloud records the raise as `245 = {{48, "VRCPlayer"}}, 247 = 4` [confirmed:
https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/Instanciate/README.md]. Param 247
is `ParameterCode.Cache`, and 4 = `EventCaching.AddToRoomCache` in Photon [confirmed:
LoadbalancingPeer.cs, `enum EventCaching`]. Key 48 is odd; it may be the char `'0'`
(0x30) [uncertain].

CURRENT: 202 is still listed as "Player Instantiate, Hashtable" with no detail
[confirmed: Harmonyasha OpRaise.md]. VRCX marks a player as `hasInstantiated` when it
receives 202 from them [confirmed: VRCX photon.js case 202]. CURRENT view ids look like
`77110005`, `6710007` (derived from owner id + index) [confirmed: Harmonyasha OnEvent.md,
Event74.md]. The multiplier is **100000**: a retail 202 of actor 1 carries view ids 100001 to
100004, and the client builds the ids as `actor * 100000 + n` [disasm 2026.4.1: @0x28C4364].
The CURRENT 202 has keys 0, 4, 6 and 7 only, and no cache parameter
([vrchat-events.md](vrchat-photon.md), worked example 1).

Join → ready flow, best reconstruction (CURRENT) [uncertain: ordering assembled from
several sources]:
1. op 231 → op 226 ×2 (§2.1). The response gives actors, their properties and the master.
2. Raise 202 Instantiate (own VRCPlayer).
3. Raise `{244:34}` → receive 34 rate-limit table.
4. Receive 24 snapshot chunks (sender 0) and 20 "join world", maybe 51.
5. Raise 3 / 5 aimed at a specific actor (the master) to request sync.
6. Raise 8 interest table; start 12/13 serialization and 1 voice.
7. Others see you via 255 Join (with properties) and then your 202.

An RE write-up lists, "inferred from coroutine names": connect → Authenticate/
AuthenticateOnce → AuthEvent 223 → JoinLobby/JoinRoom/CreateRoom → Instantiate 202 →
PastEvents 3 → SyncEvents 4 / SyncFinished 5 → `_PlayerJoinedRequestSerialization_d__114`
[confirmed as an RE inference:
https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/photon_protocol_analysis.md].
Era is mixed: the repo targets a 2026 Unity 6 build, but steps 8–10 restate the 2021
OptoCloud docs (including `245={48,"VRCPlayer"}, 247=4`), so do not read it as proof that
3/4/5 still behave as in 2021 [uncertain].

### 6.12 Ownership

- HIST-2021: PUN 209 OwnershipRequest / 210 OwnershipTransfer (rate limits 20/s and 90/s),
  211 VacantViewIds [confirmed: OptoCloud README + RatelimitValueSync].
- CURRENT: **event 22** = `i32[2] {viewId, newOwnerActorNr}`. It is first-come and not
  exclusive: the last raise wins, and nothing acknowledges it [confirmed:
  https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md]. Udon's
  `OnOwnershipRequest` lets the current owner approve or reject a transfer [confirmed:
  https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/ownership.md].
  How a rejection travels on the wire is TODO. Event 21 is the request, with the same payload as
  22 [disasm 2026.4.1: @0x16ACB58].
- Master: the first joiner becomes master; the server picks a new master before
  `OnPlayerLeft` fires; master is the default owner of objects never explicitly owned
  [confirmed: ownership.md]. Master changes show up as `MasterClientId` (param 203) on
  event 254 Leave, and as room property 248 [confirmed: VRCX photon.js case 254 and
  op-226 response].

### 6.13 Event 74: world-object multiplexer (CURRENT)

`Dictionary<byte, object>`. Common keys:

| Key | Type | Meaning |
|---|---|---|
| 0 | byte (obfuscated enum when outgoing) | object kind |
| 1 | byte/enum | op: 0 create, 1 destroy, 128 event on existing object |
| 2 | string | object UID, or the owner `usr_…` for portals |
| 3 | string | owner `usr_…` (incoming only, filled in by the server) |
| 4 | byte[12] | position, 3 × f32 LE |
| 5 | byte[12] | rotation, 3 × f32 LE euler degrees |
| 6 | i32 | lifetime s (30 for portals) |
| 7 | bool | only written by the client; server-side meaning is a SPEC-GAP |
| 9 | bool | the object already existed: show it without the spawn effect |
| 8 | byte | who may see it: 0 All, 1 Friends, 2 Group |
| 10 | byte | destroy reason, props only |
| 11 | i32 | owner actor number, added by the server |
| 128+ | — | kind-specific |

Kinds: 0 Portal, 1 Avatar pedestal (`2 = file_…`), 2 VRC+ gift drop (also the legacy
sticker id), 4 Print (`128 = prnt_…`), 5 Drone body, 6 Drone controller / Camera,
8 Sticker, 9 Inventory prop (old), 10 Warp effect, 11 Inventory prop (current).
The 2026.4.1 client's own list is Portal 0, GiftDisplay 3, Print 4, Drone 5, UserCameraIndicator 6,
Share 7, Sticker 8, WarpEffect 10, Prop 11; it has no 1, 2 or 9. Op 2 is update and 3 is request
failure; ops from 128 depend on the kind [decomp 2026.4.1].
Incoming sender is always 0. Attribute the object by key 3 (key 2 for portals), matched
against `user.id` [confirmed:
https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Event74.md].

Portal create (outgoing): `0:Portal, 1:Create, 2:usr_…, 4:pos, 5:rot, 6:30, 7:false,
8:All, 132:"<instance short id>", 134:"", 135:"default_portal"`. Incoming adds
`133: {id, name, capacity, recommendedCapacity, releaseStatus, imageUrl,
thumbnailImageUrl, authorId, authorName, unityPackages[], tags[]}` (world record)
[confirmed: Event74.md, OnEvent.md]. Several kinds carry short-lived tokens
(stickers 131, warp effect 130, emoji 76 key 1). The sources call them "JWT", but the
captured samples are compact **JWE**: header `eyJhbGciOiJkaXIiLCJlbmMiOiJBMjU2R0NNIn0` =
`{"alg":"dir","enc":"A256GCM"}`, empty key segment (`..`) [confirmed: decoded by the
verifier from OpRaise.md samples]. Emoji tokens are "fetched from the API, not reusable"
and sticker tokens "re-issued per spawn" [confirmed: OpRaise.md, Event74.md]; per-use
minting for the warp-effect token is [uncertain]. Do not cache or replay them.

Conflict: VRCX parses portals from **event 70**, with sub-codes in `245[0]`:
20 spawn (`1` portalId, `2` userId, `5` shortName, `8.name` world name), 21 spawn without
world, 22 delete, 23 player count (`3`), 24 error [confirmed: VRCX photon.js case 70].
Harmonyasha documents portals on 74. The 2026.4.1 iOS client uses 74 only and has no code 70 or
71 [disasm 2026.4.1: code list @0xB56A5B4], so 70 is an older path. A current desktop build was not
checked [uncertain].

### 6.14 Small events (CURRENT)

- 43 chatbox: `string`, to Others, DoNotCache, rate-limited by the 34 table.
  44 typing: `byte` 0/1 [confirmed: Harmonyasha Both.md; VRCX case 43].
- 60 PhysBones permissions: HIST: client sent `string[]` of full user ids allowed to
  interact (self included if self-interact is on; users with an explicit "enable"
  override are included even under "Nobody"; when interactions are paused the array is
  empty, or only self if self-interact is on); server sends `i32[][]`
  [confirmed:
  https://github.com/OptoCloud/VRC-PhotonDocs/blob/HEAD/PhysBonesPermissions/README.md,
  which has worked JSON examples for each setting]. Harmonyasha lists 60 under "both
  directions" as `System.Int32[]` without saying which direction [confirmed: Both.md];
  CURRENT client→server is `i32[]` actor numbers, and server→client is `i32[][]` where each inner
  array is `[allowed actor, …, actor]`: the last number is the player whose list it is [disasm 2026.4.1: @0x221E830, @0x221D390].
- 71 emoji (legacy): `245[0]` type (0 default → `245[2]` emoji index; 1 custom →
  `245[1]` file id) [confirmed: VRCX case 71]. 76 emoji (current): `{0: "default_cloud" |
  inv_…, 1: JWT}` [confirmed: Harmonyasha OpRaise.md].
- 53 list of product owners: `object[] { ":20F/", "prod_…", string[] buyerDisplayNames }`
  [confirmed: Harmonyasha OnEvent.md].

---

## 7. Timestamps

- Photon `ServerTimestamp` is an int32 millisecond counter that wraps. VRChat exposes it
  to Udon as `Networking.GetServerTimeInMilliseconds()` (int) and
  `GetServerTimeInSeconds()` (double). "Server time wraps around, so in VRChat it can be
  negative"; use `CalculateServerDeltaTime` [confirmed:
  https://github.com/vrchat-community/creator-docs/blob/main/Docs/docs/worlds/udon/networking/network-components.md].
- Payload timestamps: event 1 (after the actor in HIST-2021, first in CURRENT), event 7
  and 16 at offset 4 (i32 LE), event 10 at offset 4, event 12 first, event 74 camera
  sound key 132 (i32), event 202 key 6 [confirmed: sources in §6]. That these are all
  the same Photon server clock is likely but unproven for each one [uncertain].
- Receivers interpolate movement on the embedded timestamp, not on arrival order
  [confirmed: Harmonyasha OpRaise.md]. Udon "SimulationTime" is the resulting playback
  delay [confirmed: network-components.md].

---

## 8. History / what changed

| When | Change | Confidence |
|---|---|---|
| ≤2021 | PUN stack; SDK2 VRC_EventHandler RPCs on event 6; client-set `user`/`avatarDict`/`modTag`/`steamUserID` properties; PUN 209/210 ownership | [confirmed: §4.3, §6 sources] |
| 2021 [uncertain] | Udon Networking Update: manual vs continuous sync (limits in §6.5) | limits [confirmed: creator-docs network-details.md]; the page carries no date, so the year is [uncertain]; exact release date TODO |
| 2021-12 → 2022-04 | OptoCloud docs: events 1–9, 33–42, 60, 202–223; commit of 2021-12-30 reads "VRChat will yeet this opcode because its very exploitable" (which opcode is not named) | [confirmed: https://github.com/OptoCloud/VRC-PhotonDocs/commits] |
| build 1169 (2022, IK 2.0 beta prep) | event 42 added (partial property updates, replaces op 252) | [confirmed: UserRecordUpdate2/README.md] |
| 2022+ | event 1 dropped the actor number from its payload | [confirmed: Harmonyasha Both.md "Update"]; date TODO |
| by 2025–26 | Renumbering: movement → 12, avatar params → 13, Udon → 10/11/18, ownership → 22, world objects → 74, snapshots 24/25 (gzip + FlatBuffers), chatbox 43/44, emoji 76; 7 became generic unreliable object sync; 9 no longer seen; event 8 table packed and optionally compressed | [confirmed: Harmonyasha README.md]; dates TODO |
| CURRENT | Photon Realtime v5 SDK, Protocol 1.8, DatagramEncryptionGCM, AuthenticateOnce, two-step JoinGame with instance JWE, server-filled player records, Unity 2022.3 → Unity 6 | [confirmed: §1–§4 sources] |
| 2025 [uncertain] | Udon network events with parameters (≤ 8 params, 16 KB, 1 KB splitting), `[NetworkCallable]` | features [confirmed: creator-docs events.md]; the page has no date, so the year is [uncertain]; wire format of the parameters (event 18 key 4 FlatBuffers) [confirmed: Harmonyasha Both.md] |

"Networking v2" was not found as a formal name in any source consulted. TODO.

Encryption of *event payloads*: Photon's per-operation `SendOptions.Encrypt` exists
[confirmed: Operations.md]. With DatagramEncryptionGCM, though, every datagram is already
encrypted, so per-payload encryption adds nothing [uncertain]. No source describes
VRChat-specific encryption inside `byte[]` payloads. The only application-level crypto
seen is the API-minted JWE/JWT tokens.

---

## 9. Test vectors

All from public captures in the cited files. Decoding was done locally with
`struct.unpack('<…')` (Python).

### 9.1 Event 10 (Udon scene-object sync) headers
Source: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md
```
1D 01 00 00  56 20 3E ED  …   networkId = 285   ts = 0xED3E2056 (i32 −314695594)  "game object"
5F 02 00 00  B8 2B 3E ED  …   networkId = 607   ts = 0xED3E2BB8 (i32 −314692680)  Door (12)
47 02 00 00  70 3F 3E ED  …   networkId = 583   ts = 0xED3E3F70 (i32 −314687632)  Door (17)
86 04 00 00  D9 27 3E ED  …   networkId = 1158  ts = 0xED3E27D9 (i32 −314693671)  Drawer
E9 04 00 00  91 49 3E ED  …   networkId = 1257  ts = 0xED3E4991 (i32 −314685039)  Drawer
```
(The source prints these as decimal byte lists, e.g. `[29,1,0,0, 86,32,62,237, ...]`.)
The ids match the source's labels only when read as i32 LE. The timestamps are
consistent with a wrapping millisecond clock.

### 9.2 Event 74 position/rotation blobs (3 × f32 LE)
Source: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/OnEvent.md
```
portal   key4 9A 8B 0E 42 00 A0 0B 3A 11 6B 54 C2 → (35.6363, 0.000533, -53.1046)
portal   key5 00 00 00 00 1D C0 AE 43 00 00 00 00 → (0, 349.5009, 0)   euler °
pedestal key4 7E CF 6B C1 00 00 00 00 1A B6 B5 C1 → (-14.7382, 0, -22.7139)
pedestal key5 00 00 00 00 55 3D 00 43 00 00 00 00 → (0, 128.2396, 0)
print    key5 00 00 00 80 12 43 71 C3 00 00 00 80 → (-0, -241.262, -0)
drone    key129/130/131 00 00 80 3F ×3            → (1, 1, 1)   scale
```

### 9.3 Event 18 Udon RPC with one argument
Source: https://github.com/Harmonyasha/VRChat-Event-Codes/blob/main/Both.md
```
{ 0:(byte)2, 1:(i32)431490142, 2:(i32)324, 3:(byte)1,
  4:(byte[]) 0C 00 00 00 08 00 08 00 00 00 04 00 08 00 00 00 04 00 00 00 00 00 00 00,
  255:(u32)809633187 }
```
FlatBuffers decode of key 4: root uoffset = 12 → table @12, soffset 8 → vtable @4 =
`{vtsize 8, tblsize 8, field0 absent, field1 @+4}` → field1 @16 = `04 00 00 00`.
The vtable layout is confirmed by FlatBuffers rules. What field1 means (an inline int,
or a uoffset → @20 = `00 00 00 00`, i.e. an empty vector or the int value 0) is
[uncertain]. The schema is in [Udon runtime](../content/udon-runtime.md). Key 255 shows here
because the capture was taken before the send queue removed it.

Without arguments: `{1:(i32)613549406, 0:(byte)2, 2:(i32)450}`.

### 9.4 Constants
```
op231 193 = 0x0D  → EncryptionMode.DatagramEncryptionGCM
op231 217 = 0x00  → CustomAuthenticationType.Custom
op226 191 = 0x23  → RoomOptionFlags CheckUserOnJoin|DeleteCacheOnLeave|BroadcastPropsChangeToAll
op226 215 = 0x01  → JoinMode.CreateIfNotExists
```

### 9.5 Event 22 take-ownership
`i32[2] = [viewId, yourActorNr]` [confirmed: Harmonyasha Both.md]. The source gives no
concrete bytes.

---

## 10. Gaps / TODO summary

1. Current name-server host, region-token mapping, and the API endpoint that mints the
   instance JWE for the second JoinGame.
2. What the server returns for JoinGame #1 beyond the game server address and room name. Room keys 5
   and 7 are stored by the client but never used there.
3. Closed: the event 6 record, the event 7 to 17 headers and most bodies. See
   [vrchat-events.md](vrchat-photon.md) and
   [vrchat-movement.md](vrchat-movement-avatars.md).
4. Event 1 header widths: see [voice audio](../content/voice-audio.md). Closed: event 8 records
   and compression, event 24 compression, and the 24/25 table fields.
5. Closed: the view-id multiplier is 100000; the current 202 payload is keys 0, 4, 6, 7.
6. Closed for iOS 2026.4.1: send channels. Desktop not compared.
7. Closed: 70 is an old portal path, and 21, 26, 28 and 51 are identified (§6.0). 67 belongs to the
   mobile app integrity component and is out of scope.
8. How `hwid` is derived. This is deliberately not researched further here.
9. Dates for the event renumbering. "Networking v2" was not found as a name.

---

## Sources

Community protocol docs / captures:
- https://github.com/Harmonyasha/VRChat-Event-Codes (README.md, Both.md, OnEvent.md, OpRaise.md, Operations.md, Event74.md, UnSorted.md; updated 2026-08)
- https://github.com/Leetfs/VoxTrace/blob/HEAD/docs/PHOTON.md
- https://github.com/OptoCloud/VRC-PhotonDocs (README and per-event READMEs, Voice/imhex.h; 2021–2025)
- https://github.com/vrchatphoton/vrchatphoton.github.io/blob/HEAD/docs/photon.md (successor of https://github.com/Minagoroshi/VRChat-PhotonAPI-Documentation)
- https://github.com/dwgx/vrchat-il2cpp-re/blob/HEAD/output/photon_protocol_analysis.md

Open-source tools reading VRChat Photon data:
- https://github.com/vrcx-team/VRCX/blob/HEAD/src/stores/photon.js
- https://github.com/vrcx-team/VRCX/blob/HEAD/src/shared/constants/photon.js

Historical headless clients (2021–2022), used only for protocol facts:
- https://github.com/pikkmin/PhotonAPI (Examples/VRChat/*.cs, API/Connection/ConnectionDetails.cs)
- https://github.com/d4ne/XanotyPhoton (Modules/VRChat/Photon/PhotonClient.cs, Modules/VRChat/Custom/CustomTypes.cs)

Photon SDK reference source:
- https://github.com/RugbugRedfern/FPS-Game-Tutorial/blob/HEAD/FPS%20Game/Assets/Photon/PhotonRealtime/Code/LoadbalancingPeer.cs (ParameterCode, EventCode, GamePropertyKey, RoomOptionBit, JoinMode, CustomAuthenticationType)
- https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/blob/HEAD/Assets/Photon/PhotonRealtime/Code/Enums.cs (EncryptionMode)
- https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/PhotonClasses.cs (PunEvent)
- https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/NetworkingPeer.cs (SendInstantiate keys)
- https://github.com/ihaiucom/learn.PhotonTrueSync/blob/HEAD/DllCode/Photon3Unity3D/ExitGames.Client.Photon/Protocol.cs (big-endian static helpers)
- https://doc.photonengine.com/realtime/current/connection-and-authentication/tcp-and-udp-port-numbers

VRChat official creator docs:
- https://github.com/vrchat-community/creator-docs/tree/main/Docs/docs/worlds/udon/networking (network-details.md, events.md, ownership.md, late-joiners.md, network-components.md, network-id-utility.md, performance.md)
- https://creators.vrchat.com/worlds/udon/networking/

VRChat Web API community spec:
- https://github.com/vrchatapi/specification (Region.yaml, instances paths)

- https://github.com/ihaiucom/learn.PhotonTrueSync/blob/HEAD/DllCode/Photon3Unity3D/ExitGames.Client.Photon/ConnectionProtocol.cs (ConnectionProtocol enum)
- https://github.com/OpenHogwarts/hogwarts/blob/HEAD/Assets/Photon%20Unity%20Networking/Plugins/PhotonNetwork/PhotonNetwork.cs (MAX_VIEW_IDS)

Known but deliberately not consulted: OptoCloud/PhotonDocs-Sensitive (linked from the
OptoCloud UnreliableSerialization/ReliableSerialization pages, which say it "is kept
under strict control"), and repos that are cheat clients.

---

## Verification notes

An independent verifier pass on 2026-11-21 re-fetched every cited file with `gh api` and the
Photon ports page with curl. No traffic went to VRChat or Photon. Results:

Re-checked and correct as written:
- AppId `bf0942f7-9935-4192-b359-f092fa85bef1`, AppVersion `Release_2018_server_944_2.5`,
  `ns.exitgames.com`, region `USW` (pikkmin Program.cs, ConnectionDetails.cs).
- Every Photon constant used: ParameterCode 191, 192, 193, 195, 203, 210, 215, 216, 217, 220,
  224, 232, 241, 244–250, 251, 252, 254, 255; GamePropertyKey 248/250/253/254; EventCode
  223/226/253/254/255; OperationCode 226/231/252/253/254; RoomOptionBit 0x01/0x02/0x20;
  JoinMode.CreateIfNotExists = 1; CustomAuthenticationType.Custom = 0;
  EventCaching.AddToRoomCache = 4; EncryptionMode.DatagramEncryptionGCM = 13; ports
  5058/27000, 5055/27001, 5056/27002.
- PUN event codes 200–212 and the SendInstantiate keys 0–8.
- Custom type codes 86/81/80/100/101 and the big-endian `Protocol.Serialize`.
- Every Harmonyasha value quoted in §2, §4.1, §5, §6, and the event-74 key/kind tables.
- VoxTrace's datagram layout, UDP 27002, `F3` message types and the event-frequency table.
- VRCX handling of cases 4/33/42/43/70/71/202/226/253/254/255, `EventType > 34`, and the
  `photonEventType` list.
- OptoCloud's voice structs, opus settings, rate-limit table, ExecutiveAction keys and
  sub-codes, event 40 bitmask, event 42 note, view-id suffixes, and 202 raise record.
- Creator-docs limits (11 KB/s, 280,496 B, 200 B, 8 params, 16 KB, 1024 B splitting,
  18 KB/s, UTF-8/UTF-16, `string[]` +4 B per entry), server-time wrap, and master rules.
- Test vectors §9.1/§9.2 re-decoded with `struct.unpack('<…')`; all values match. The
  §9.3 FlatBuffers walk was re-done and matches.

Changed:
- §1 ExpectedProtocol: `ConnectionProtocol.Udp = 0` upgraded to confirmed (enum source
  added). VRChat's use of it stays an inference.
- §1 Region: noted Region.yaml describes itself as "API/Photon region".
- §1.2: limited LE evidence to events 7, 10 and 74. LE for 11/12/13/16/17 downgraded to
  [uncertain].
- §2.1: `OpJoinRoom(CreateIfNotExists)` was attributed to XanotyPhoton. It is in pikkmin's
  `JoinRoom`; citation fixed and room options added.
- §2.2: `hwid` and `platform` were CURRENT-only. XanotyPhoton (2021–22) sent both, so they
  are now marked as both eras.
- §4.2: per-source field origins added. `avatarHipHeight` on the receive side marked
  [uncertain].
- §4.3: `modTag` "non-empty = staff" downgraded. pikkmin sends `""`, Xanoty sends `null`,
  and VRCX triggers when the key is present. The note on which bot set which key is fixed.
- §5: params 246/247 are not in the CURRENT captures (Operations.md saw ≤3 params). The
  202 channel/cache conflict between the two bots is noted.
- §6.1: "20 ms frames" reworded to the source's "Opus Delay 20 ms". Noted the ImHex
  packet-count loop bug.
- §6.3: filled `VrcBroadcastType` 7 AlwaysBufferOne, 8 MasterBufferOne, 9 OwnerBufferOne
  (the file was not truncated). Noted the `RPC` class is never registered as a custom type.
- §6.6: added the Harmonyasha "used to be INT32[] 'Voice Listeners'" conflict.
- §6.7 sub-code 20: the bot did not send BinaryFormatter bytes. It deserialized a constant
  into `string[][]`, and the verifier decoded the blob as two empty arrays.
- §6.11: the 202 options were one bot's options. Key 6 is local `Environment.TickCount` in
  pikkmin and server time in Xanoty. viewIDs has 2 entries in pikkmin and 4 in Xanoty.
  AddToRoomCache = 4 upgraded to confirmed. Era caveat added on the dwgx sequence.
- §6.13: tokens are JWE (`alg dir`, `enc A256GCM`), not JWT. Per-use minting confirmed only
  for emoji and stickers.
- §6.14 event 60: corrected the "paused" rule. Harmonyasha's `Int32[]` has no stated
  direction.
- §8: dates for the Udon networking update (2021) and network-event parameters (2025)
  downgraded to [uncertain], because the creator-docs pages carry no dates. Added the exact
  "yeet" commit text and date.
- §9.1: filled the missing drawer timestamps.
- Sources: the sensitive repo is `OptoCloud/PhotonDocs-Sensitive`, not
  `VRC-PhotonDocs-Sensitive`. Two Photon SDK source files added.

Update 2026-12-24, from the iOS client 2026.4.1: §1.1, §2.3, §4.1, §5, §6 and §10 were corrected.
The two lists above describe the 2026-11-21 state and are kept as they were, except that room props
3–4, events 6, 8, 11 and 13 headers, event-24 compression, channel numbers, the view-id multiplier
(100000), 70 vs 74 and events 21/26/28 were settled in the first pass, and room props 3–7, the FlatBuffers schemas, the entry-point hash and
events 50, 51 and 67 in the second.

Still open on 2026-12-24:

- how API regions map to Photon regions, and what the master server returns for JoinGame #1 beyond
  the values in §10;
- the server-side meaning of room props 5 and 7 and of event 74 key 7;
- how `hwid` is derived (out of scope) and how the `AppVersion` number is chosen per build;
- a check of the event 1, 12 (hands, face, eyes) and 13 bodies against a full desktop capture;
- whether any desktop build still sends events 70 and 71;
- desktop values of limits, channels and send rates, which were read from the iOS build only.

Harmonyasha's README says the files were edited with an AI for wording, so treat its
prose (not its captured dumps) with some caution.
