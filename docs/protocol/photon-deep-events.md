# Photon deep reference — events & operations (byte-level, with decoded frames)

Field-by-field spec for every VRChat Photon event and the three operations that matter
(231 AuthenticateOnce, 226 JoinGame, 253 RaiseEvent), each illustrated with a **real
decoded frame** from live retail captures. This is the deep companion to the flat
`photon-codes-reference.md`; for the wire/serialization/transport layers see
`photon-deep-transport.md`, and for the end-to-end connect/join flow see
`vrchat-join-sequence.md`.

**Provenance.** Payload layouts are grounded in RE'd decoders and the existing prose spec
`vrchat-photon.md` (§5, §6.0–6.14, §9). Hex examples were decoded with a Protocol18 decoder
against real retail game-server captures. Anything not observed or not public is marked
`SPEC-GAP:` — not invented.

---

## 1. How events ride on the wire

### 1.1 Outgoing: op 253 RaiseEvent

A VRChat client **sends** a custom event by issuing an OperationRequest with op code
253 (RaiseEvent). The VRChat event code travels as a *parameter*, not the message code:

```
F3 02 FD <paramCount> | 244(0xF4): Byte(<vrcEventCode>) | 245(0xF5): <payload> [ | 252: i32[] actors ] [ | 246: ReceiverGroup ] [ | 247: Cache ]
```
- Param **244 Code** = the VRChat event code (byte). (`ParameterCode::CODE = 244`.)
- Param **245 Data** = the payload; **may be absent** (a no-payload event is valid).
 (`DATA = 245`.)
- Param **252 ActorList** = target actors for a directed send; omitted on a broadcast.
- Params **246 ReceiverGroup / 247 Cache** = standard Photon RaiseEventOptions; VRChat
  rarely sets them (Operations.md "never saw more than three parameters" on op253 —
  `vrchat-photon.md` §5). SPEC-GAP: per-event channel numbers and delivery modes are not
  public (`vrchat-photon.md` §5).

Decoded real outgoing RaiseEvent (event 42 UserState):
```
f3 02 fd 02                      OperationRequest, op 253, 2 params
  f4 03 2a                       key 244 = Byte(42)        ← VRChat event code 42
  f5 15 ...                      key 245 = Hashtable payload (type 0x15 = Hashtable)
      07 0f "avatarEyeHeight" 0d a4 06   String→Int(1700)
      07 0f "avatarHipHeight"  05 dcc1053f String→Float(0.5224893)
```

### 1.2 Incoming: EventData

A client **receives** a custom event as an `EventData` message whose **Code field is the
VRChat event code directly** (not wrapped in param 244):

```
F3 04 <vrcEventCode> <paramCount> | 245(0xF5): <payload> [ | 254: i32 senderActorNr ]
```
- `EventData.Code` = the VRChat event code (/ dispatch on it).
- Param **245** = payload; param **254** = sender ActorNr.
- Sender is **0** for server-relayed events (20, 24, 51, 53, 74) and **−1** for 226
  AppStats (`vrchat-photon.md` §5, OnEvent.md).

A robust decoder dispatches incoming events on the code and **never panics**: unknown
codes → `Unknown`, bad payloads → `Malformed`.

### 1.3 The common sync header (events 7, 10, 11, 14, 16, 17)

All the object/transform sync events share an 8-byte **little-endian** header, then a
format-specific body (`ObjectSync`; `vrchat-photon.md` §6.4, §1.2):

```
offset 0 : i32 LE  viewId / networkId
offset 4 : i32 LE  serverTime   (ms, wraps, may be negative — §7)
offset 8 : …       body (animator/pose/position/rotation; layout SPEC-GAP)
```
This matches the decoded event-17 frame below (`networkId 73`, `serverTime 0x751c83f5`).
VRChat's own `byte[]` headers are LE; Photon *custom types* (Vector3 'V'/86, Quaternion
'Q'/81) are big-endian (`vrchat-photon.md` §1.1–1.2).

---

## 2. Every VRChat event code

Dispatch table: (`VrcEventCode`), decode logic,
master table `vrchat-photon.md` §6.0. "in/out" = direction(s) observed. Payload is the
content of param 245 unless noted.

### Event 1 — Voice (USpeak/Opus) · byte[] · in+out
USpeak voice. CURRENT layout:
```
i32 LE serverTime
then repeated USpeakPacket:
    u16 LE index   (per-packet counter, wraps)
    u16 LE size    (Opus byte count; ≤ 0x3FF or the receiver drops it)
    u8[size] opus  (first byte = Opus TOC)
```
HIST-2021 added `i32 senderActorNr` before serverTime. SPEC-GAP: exact CURRENT field
widths unconfirmed; LE taken from the ImHex pattern (`vrchat-photon.md` §6.1). Rate limit
(HIST) 60/s.

### Event 2 — ExecutiveMessage · string · in
Server→client on-screen / disconnect text (e.g. kick reason). Example:
`"You have been kicked"`.

### Event 3 — SyncRequest · none · in
"Resync" aimed at one actor (`252=[actor]`, no 245). Decodes to `SyncRequest`.

### Event 4 — MasterSync · payload kept · in
Master-changed signal; VRCX reads param 254 as the new master. The raw payload is kept.
Data type `i32` [uncertain]
(`vrchat-photon.md` §6.0).

### Event 5 — DataSyncRequest · none · in
"Ask master for a data sync" (`252=[actor]`).

### Event 6 — RPC / ProcessEvent · byte[] · in+out
RPC trigger. The readable method-name text is at **offset 26** (UTF-8, control chars
stripped). SPEC-GAP: the 26-byte header layout is unknown (`vrchat-photon.md` §6.3).
Decoded example:
a payload of 26 zero bytes + `"(Camera) >> ChangeVisibility"` → method text
`"(Camera) >> ChangeVisibility"`. HIST-2021 had a big-endian
length-prefixed record: f32, i32, LP-string name, i32
eventType, i16, i32, f32, i32, LP-string paramString, f32, i16 broadcastType, LP-bytes.

### Event 7 — UnreliableObjectSync · byte[] · in+out
Unreliable object sync (drones, etc.); `ObjectSync` header + body.

### Event 8 — Interest management · see below · in+out
Interest management (`Interest` enum):
- **in**: a single `Bool` → `Interest::Flag(bool)`.
- **out**: a packed `byte[]` `(networkId, state)` table → `Interest::Table`. SPEC-GAP:
 record widths and the compression discriminator are unknown.
- HIST server→client: `i32[]` of actors we receive from → `Interest::Actors`.

### Event 9 — ReliableSerialization · byte[] · (HIST) 
HIST-2021 reliable serialization (AV3 params, Udon, late-join pos). Not seen in CURRENT;
kept raw.

### Event 10 — UdonSceneSync · byte[] · in+out
Udon sync for **scene** objects. 8-byte LE header (`networkId`, `timestamp`) + Udon
program-specific body (`UdonSceneSync`). Test vectors (
`vrchat-photon.md` §9.1): `1D 01 00 00 56 20 3E ED` → networkId 285, timestamp −314695594.

### Event 11 — UdonPlayerSync · byte[] · in+out
Udon sync for **player** objects (chunked FlatBuffers). Kept raw. SPEC-GAP:
header field widths not given. Decoded real frame (param 245 byte[40]):
```
28 00 00 00              networkId = 40            (i32 LE)
f5 83 1c 75              serverTime = 0x751c83f5    (i32 LE)
00 01 04 00 00 00 f0 ff ff ff …   FlatBuffers body (vtable/soffset pattern)
```

### Event 12 — Movement / IK · byte[] · in+out
Player movement + IK, the high-rate transform stream. Kept raw. SPEC-GAP:
layout not public (`vrchat-photon.md` §6.4, §10.3). Decoded real frame:
param 245 is a **byte[136]** (type 0x43, varuint length 0x88 01 = 136). The body is
quantised pose/rotation; not interpreted here.

### Event 13 — AvatarParameters · byte[] · in+out (~20 Hz)
Avatar parameter (AV3) sync. Kept raw. SPEC-GAP: 8-byte header + a
Protocol18 array, layout TODO.

### Event 14 — Props · byte[] · in+out
Props; same shape as event 7 (`ObjectSync`).

### Event 16 — ObjectSync · byte[] · in+out
General object sync; `ObjectSync` header + body.

### Event 17 — Pickup (VRCPickup) · byte[] · in+out
VRCPickup sync; `ObjectSync` header + body. Decoded real frame
(param 245 byte[], `49 00 00 00` = networkId 73, then timestamp + pose):
```
49 00 00 00              networkId = 73
f5 83 1c 75              serverTime = 0x751c83f5
01 e9 01 02 18 01 01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f …   pose/IK body
```

### Event 18 — UdonRpc (network event) · Dictionary<byte,object> · in+out
Udon networked RPC. Keyed dict (`UdonRpc::decode`):
```
key 0   Byte   action (seen: 2)
key 1   Int    entry_hash (unsigned hash of entry-point name, carried in a signed field)
key 2   Int    network_id (view id)
key 3   Byte   arg_count          (only when there are arguments)
key 4   byte[] args (FlatBuffers table; schema unknown)
key 255 Int    unidentified       (only with arguments)
```
SPEC-GAP: the entry-name hash function and the key-4 FlatBuffers schema are unknown
. Worked FlatBuffers walk in / `vrchat-photon.md`
§9.3.

### Event 20 — JoinWorld · none · in (sender 0)
Server tells us a player finished joining the world. No payload → `JoinWorld`.

### Event 22 — TakeOwnership · i32[2] · in+out
Ownership transfer `[viewId, newOwner]`. Example `IntArray[6710007, 3]`
→ `{view_id: 6710007, new_owner: 3}`.

### Events 24 / 25 — Instance snapshot in / out · object[] · in / out
Chunked snapshot transfer (reassembly):
```
event 24 (in):  object[] { i32 msgId, i32 chunkCount, i32 chunkIndex, byte[] chunk }
event 25 (out): object[] {            i32 chunkCount, i32 chunkIndex, byte[] chunk }  (no msgId)
```
Chunks are reassembled by `msgId`; the joined data is gzip-framed (`1F 8B`) then a
FlatBuffers snapshot. SPEC-GAP: compression details and the FlatBuffers schema are unknown
. Bounded assembler: ≤4096 chunks, ≤32 MiB, ≤8 pending.

### Event 33 — Moderation / ExecutiveAction · Dictionary<byte,object> · in+out
Moderation and instance control. Keyed dict. Keys :
`0` sub-type, `1` targetActor, `2` message, `3` mainProperty, `5` heading, `6` locationData,
`8` worldId, `9` instanceId, `10` blockedUsers, `11` mutedUsers, `14` substitutions.
Sub-types (key 0): 1 EnforceModeration, 2 Alert, 3 Warn, 4 Kick,
5 VoteKick, 6 PublicBan, 7 Ban, 8 MicOff, 9 MicVolumeAdjust, 10 FriendChange,
11 WarpToInstance, 12 TeleportUser, 13 Query/Message, 20 RequestPlayerMods,
21 ReplyPlayerMods, 22 BlockUser, 23 MuteUser, 25 Message (CURRENT templated).
Templated messages (13/25) fill `{{name}}` placeholders from key 14 in a single pass
(DoS-safe). 21 carries another viewer's block/mute state toward us
. Decoded real outgoing frame began `f3 02 fd 02 f4 03 21` (op253,
code 33) then a Dictionary payload (type 0x14).

### Event 34 — RateLimitTable · Dictionary<byte,object> · in (request by raising empty 34)
Server rate-limit table. Two forms:
- **HIST**: `Dictionary<byte,int>` eventCode → events/sec.
- **CURRENT**: `Dictionary<byte,object>` with key `0` = inner `Dictionary<byte,int>`,
  optional key `2` = `ratelimiterActive` bool.
SPEC-GAP: CURRENT values are "cooldowns" of unpublished unit; commonly treated as
per-second by default.
Decoded real outgoing frame: op253 code 34, payload byte[] (type 0x7f/binary form).

### Event 35 — RateLimitUpdate · none / i32[] · in
"Ping-ish." CURRENT has no payload → `RateLimitUpdate(None)`; HIST carried `i32[]` of
rate-limited actors. This is the **highest-volume incoming event**
in our capture (295×) — see `photon-wire-reference-2026-12-06.md`.

### Event 40 — UserRecordUpdate · short (bitmask) · in
Which parts of a user's record changed. `UserRecordFlags` bits :
1 Avatar, 2 FallbackAvatar, 4 UserIcon, 8 Status, 16 AllowAvatarCopying, 32 ProfilePicture,
64 Bio. Decode.

### Event 42 — UserState · Hashtable · in+out
Changed player properties for the sender (`UserState(Hashtable)`).
Decoded real outgoing frame (op253 code 42):
```
Hashtable {
  "avatarEyeHeight" => Int(1700)        (mm)
  "avatarHipHeight" => Float(0.5224893)
}
```
Other observed keys elsewhere: `inVRMode`. This is a string-keyed
Hashtable (unlike the byte-keyed room/actor property dicts).

### Event 43 — Chatbox · string · in+out
Chatbox message text. Example `"hi"`.

### Event 44 — Typing · byte(bool) · in+out
Typing indicator. `Byte(1)` → `Typing(true)`.

### Event 51 — OnLoaded · object[] · in (sender 0)
`[viewId:i32, flag:bool, Dictionary[]]`; the first two are kept + raw.

### Event 53 — StorePurchase · object[] · in
`[":20F/", prod_id:string, string[] buyers]` purchase notice.

### Event 60 — PhysBonesPermissions · string[] (out) / i32[][] (in) · in+out
Who may interact with the sender's PhysBones (enum):
- **out**: `string[]` user ids → `UserIds`.
- **in**: `i32[][]` actor lists → `ActorLists`, or a flat `i32[]` → `Actors`.
Decoded real outgoing frame: op253 code 60, param 245 = `IntArray([1])` (actor ids). SPEC-GAP:
the server `i32[][]` layout is noted as TODO in the spec.

### Event 66 — AntiCheat · byte[] · in+out  ← EAC transport
EOS AntiCheat message loop (→ `Ignored` by a client not relaying EAC). Full
both-direction byte-level decode (server→client Event vs client→server op253, the inner EOS
envelope `02 00 <len> 00 19 58 …`) is in `photon-wire-reference-2026-12-06.md` §"Event 66".
Post-join only; not the op226 gate (see `vrchat-eac.md`). Decoded real outgoing frame began
`f3 02 fd 02 f4 03 42`
(op253 code 66) then `f5 43 <len>` byte[] blob.

### Event 70 — PortalLegacy · object[] · in (HIST/VRCX)
Legacy portal spawn; sub-code read from `245[0]` (20–24).

### Event 71 — EmojiLegacy · object[] · in
`[type, fileId, index]` : `245[0]` 0 default / 1 custom, `245[1]`
custom file id, `245[2]` default emoji index. Replaced by event 76.

### Event 73 — PrivateAvatarToken · opaque · in
Single-use private-avatar access token; commonly ignored (→
`Ignored`). Decoded real outgoing frame (op253 code 73) showed a param-245 payload
containing an ASCII `file_<uuid>` id and the literal `security` plus a binary token blob.

### Event 74 — WorldObject multiplexer · Dictionary<byte,object> · in+out
Portals, pedestals, stickers, prints, drones, props, warp effects (
`WorldObject::decode`):
```
key 0 Byte   kind      (0 Portal, 1 AvatarPedestal, 2 GiftDrop, 4 Print, 5 DroneBody,
                        6 DroneController/Camera, 8 Sticker, 9 InventoryPropOld,
                        10 WarpEffect, 11 InventoryProp)
key 1 Byte   op        (0 create, 1 destroy, 128 event on existing object)
key 2 String uid       (object UID, or owner usr_… for portals)
key 3 String owner     (usr_…, filled in by the server)
key 4 byte[12] position (3 × f32 LE)
key 5 byte[12] rotation (3 × f32 LE, euler degrees)
key 6 Int    lifetime  (seconds)
(keys 128+ are kind-specific)
```
Attribution: key 3, or key 2 for portals. Vector test vectors in
 / `vrchat-photon.md` §9.2 (e.g. `9A 8B 0E 42 00 A0 0B 3A 11 6B 54 C2` →
[35.6363, 0.000533, −53.1046]).

### Event 76 — Emoji · Dictionary<byte,object> · in+out
`{0: id, 1: single-use token}`; only the id is kept. id is
`default_cloud` or `inv_…`.

### Event 202 — Instantiate · Hashtable · in+out
PUN-style player instantiation (`Instantiate`):
```
key 0 String   prefab            ("VRCPlayer")
key 4 i32[]    viewIds
key 6 Int      serverTime
key 7 Int      instantiationId
```
Decoded real outgoing frame (op253 code 202, param 245 Hashtable):
```
0 => "VRCPlayer"
4 => IntArray([100001, 100002, 100003, 100004])
6 => Int(1964781518)        (serverTime)
7 => Int(100001)            (instantiationId)
```

### Unidentified codes
21, 26, 28 (28 may be the actor number of the latest joiner), 67 ("AppId" [unknown]).
Unknown codes come back as `Unknown{data, raw}` (`vrchat-photon.md` §6.0). SPEC-GAP:
purpose and payload unknown.

---

## 3. Operation 231 — AuthenticateOnce

Sent on the **NameServer** (and again on Master/GameServer via the token shortcut). VRChat
uses op 231 (`AuthMode::AuthOnce`), not 230. Request params (`vrchat-photon.md` §2.2):
```
217 ClientAuthenticationType = Byte(0)   (Custom)
216 ClientAuthenticationParams = String:
      token=authcookie_<uuid>&user=usr_<id>&hwid=<40hex>&platform=standalonewindows&unityVersion=6000.0.67f1-DWR
220 AppVersion, 224 ApplicationId (bf0942f7-…), 210 Region, 195 ExpectedProtocol, 193 EncryptionMode=13
```
No param 214 (the auth data rides in 216 as a GET query, not a POST body).

Decoded real response (`retail_op231_resp_0.hex`, game-server connection):
```
F3 03 E7            OperationResponse, op 231
00 00               returnCode = 0 (Ok)
<debugMessage>      Null
02                  2 params
  223: Int(0)
  221: <Secret/Token, binary>     (type not a UTF-8 string)
```
On the **NameServer** the response additionally carries 230 Address, 225 UserId,
192 EncryptionData `{0: mode, 1: secret1, 2: secret2}`, 202 NickName, 196 Cluster,
245 Data (`vrchat-photon.md` §2.2). **There is
no client-visible AuthCookie** — the server-side webhook sets the EAC bit on the session;
the client never receives or sends it. See `vrchat-eac.md`.

---

## 4. Operation 226 — JoinGame

### 4.1 Request (client → server)
Decoded real frame (`op226_OUT_2_t32121.hex`), 8 params:
```
F3 02 E2 08                    OperationRequest, op 226, 8 params
  255 RoomName : String(107) "wrld_4432ea9b-729c-46e3-8eaf-846aa0a37fdd:17270~hidden(usr_c2f5…)"
  215 JoinMode : Byte(1)       (CreateIfNotExists — JoinMode::CREATE_IF_NOT_EXISTS)
  249 PlayerProperties : Hashtable {
        "faceTrackingVersion" => Int(1)
        "modTag"              => Bool(false)
        "isInvisible"         => Bool(false)
        "inVRMode"            => Bool(false)
        "showSocialRank"      => Bool(true)
        "showGroupBadgeToOthers" => Bool(true)
        "groupOnNameplate"    => String("")
        "useImpostorAsFallback" => Bool(false)
      }
  250 Broadcast : Bool(true)
  248 GameProperties : Hashtable { … key 2 = travel-token JWE (~2 KB, binary) … }
  191 RoomOptionFlags : Int (0x23-family; CheckUserOnJoin|DeleteCacheOnLeave|BroadcastPropsChangeToAll)
  (+ one more param — 8 total)
```
`decode226` stops at param 248 because the travel token is binary, not UTF-8; the full
room-name grammar and remaining params are in `vrchat-photon.md` §2.3 / §3. The **travel
token** (room property key 2, a JWE) comes from `GET /travel/{loc}/token` (see
`vrchat-api.md`, `vrchat-join-sequence.md`).

### 4.2 Response (server → client), success
Decoded real frame (`op226_IN_3_t32199.hex`):
```
F3 03 E2            OperationResponse, op 226
00 00               returnCode = 0 (Ok)
<debugMessage>      Null
05                  5 params
  254 ActorNr : Int(1)                      ← our actor number in the room
  248 GameProperties : Hashtable {           (byte-keyed room properties — GamePropertyKey)
        254 IsVisible=false   253 IsOpen=true   248 MasterClientId=1
        246 PlayerTtl=0       245 EmptyRoomTtl=0  243 MaxPlayersInt=0
        255 MaxPlayers=Byte(0)  5/6/7=…
      }
  191 RoomOptionFlags : Int(115)            (0x73)
  201 PluginName : String("Network")        ← the server-side Photon webhook plugin
  200 PluginVersion : String("1")
```
The **"Network" plugin** is what runs the `BeforeJoin` hook that reads the session
AuthCookie's EAC bit. That is the join gate.

### 4.3 Response, EAC reject
A failed join returns the **same op226 as an OperationResponse** with:
```
returnCode  = 32752   (PluginReportedError — ErrorCode::PLUGIN_REPORTED_ERROR)
debugMessage = ""      (empty — the plugin's Fail(""))
```
This is the persistent op226 blocker; the empty debug message comes from the EAC
BeforeJoin plugin returning `Fail("")`. Full analysis: `vrchat-eac.md`.

---

## 5. See also

- `photon-codes-reference.md` — flat lookup of every code value.
- `photon-wire-reference-2026-12-06.md` — framing, GpType, empirical in-world inventory,
  event-66 both-direction decode.
- `photon-deep-transport.md` — Init handshake, eNet reliability, encryption, server flow.
- `vrchat-join-sequence.md` — the full REST→op231→webhook→op226→in-world state machine.
- `vrchat-photon.md` §6 — the original prose event spec with all sources cited.
