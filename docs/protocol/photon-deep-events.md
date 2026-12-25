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
`SPEC-GAP:` — not invented. `[disasm 2026.4.1: @0x…]` and `[decomp 2026.4.1]` mark facts read from
the iOS client 2026.4.1 (added 2026-12-24); desktop tuning may differ. Full field tables are in
[vrchat-events.md](vrchat-photon.md).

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
  `vrchat-photon.md` §5). Per-event channels and delivery modes:
  [vrchat-events.md](vrchat-photon.md).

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

### 1.3 The common sync header (events 7, 9 to 11, 13 to 17, 61)

All the object/transform sync events start with the same 8 **little-endian** bytes, then a
format-specific body (`ObjectSync`; `vrchat-photon.md` §6.4, §1.2)
`[disasm 2026.4.1: @0x16910A8]`:

```
offset 0 : i32 LE  viewId / networkId
offset 4 : i32 LE  serverTime   (ms, wraps, may be negative — §7)
offset 8 : …       body

events 9, 11, 13 and 15 only (large bodies, sent in chunks):
offset 8 : u8      chunkIndex   (0-based)
offset 9 : u8      chunkCount
offset 10: …       chunk of a FlatBuffers body
```
Event 12 has only the `i32 serverTime`; its view id is implied by the sender. Bodies:
[vrchat-movement.md](vrchat-movement-avatars.md).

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
    u16 LE size    (Opus byte count)
    u8[size] opus  (first byte = Opus TOC)
```
Field widths and byte order are confirmed `[disasm 2026.4.1: writers @0x2FFCAF8 and @0x2FA4868,
readers @0x2249E0C and @0x2FA3AD4]`. The receiver drops a whole payload outside 17 to 1027 bytes
`[disasm 2026.4.1: @0x224A228]`. HIST-2021 added `i32 senderActorNr` before serverTime, and a rate
limit of 60/s. Opus settings and playback: [voice audio](../content/voice-audio.md).

### Event 2 — ExecutiveMessage · string · in
Server→client on-screen / disconnect text (e.g. kick reason). Example:
`"You have been kicked"`.

### Event 3 — SyncRequest · none · in
"Resync" aimed at one actor (`252=[actor]`, no 245). Decodes to `SyncRequest`.

### Event 4 — MasterSync · byte[][] · in
Past event-6 records from the master, one `byte[]` per record `[disasm 2026.4.1: @0x29670D0]`. The
client's name is `sync_events`. VRCX instead reads param 254 as the new master
(`vrchat-photon.md` §6.0); the master change itself is event 27.

### Event 5 — DataSyncRequest · none · in
"Ask master for a data sync" (`252=[actor]`).

### Event 6 — RPC / ProcessEvent · byte[] · in+out
RPC trigger. The readable method-name text is at **offset 26** (UTF-8, control chars
stripped) when the record's object path is empty; with a path it starts later. The bytes
before it are a type byte (106), two `i32 LE`, the path string, the event type, two flags, an
`f32`, an `i32` and the string length: `struct VrcRpcCurrent` in
[vrchat-events.md](vrchat-photon.md) `[disasm 2026.4.1: @0x28B6728]`.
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
- **out**: a packed `byte[]` table → `Interest::Table`: `u8 rate` (≤ 250) + `i32 LE networkId` per
  record. From 65 bytes on it may instead be `0xFF` + a gzip stream of `i32 LE` length and the
  same records `[disasm 2026.4.1: @0x168F7A4]`.
- HIST server→client: `i32[]` of actors we receive from → `Interest::Actors`.

### Event 9 — ReliableSerialization · byte[] · (HIST) 
HIST-2021 reliable serialization (AV3 params, Udon, late-join pos). Not seen in CURRENT captures,
but 2026.4.1 still uses it for large non-Udon bodies, with the chunk header of §1.3.

### Event 10 — UdonSceneSync · byte[] · in+out
Udon sync for **scene** objects. 8-byte LE header (`networkId`, `timestamp`) + Udon
program-specific body (`UdonSceneSync`). Test vectors (
`vrchat-photon.md` §9.1): `1D 01 00 00 56 20 3E ED` → networkId 285, timestamp −314695594.

### Event 11 — UdonPlayerSync · byte[] · in+out
Udon sync with a large body (chunked FlatBuffers), 10-byte header. Decoded real frame (param 245 byte[40]):
```
28 00 00 00              networkId = 40            (i32 LE)
f5 83 1c 75              serverTime = 0x751c83f5    (i32 LE)
00                       chunkIndex = 0
01                       chunkCount = 1
04 00 00 00 f0 ff ff ff …   FlatBuffers body (root offset 4)
```

### Event 12 — Movement / IK · byte[] · in+out
Player movement + IK, the high-rate transform stream: a time, a flag byte, the root transform and a
quantised humanoid pose. The full layout is in
[vrchat-movement.md](vrchat-movement-avatars.md), which decodes a real
frame of 136 bytes (type 0x43, varuint length 0x88 01) to the last byte.

### Event 13 — AvatarParameters · byte[] · in+out (~20 Hz)
Avatar parameter (AV3) sync. The 10-byte header of §1.3, then a FlatBuffers chunk. It is not a
Protocol18 array, as older notes said. Fields: [vrchat-movement.md](vrchat-movement-avatars.md).

### Event 14 — Props · byte[] · in+out
Props; same shape as event 7 (`ObjectSync`).

### Event 16 — ObjectSync · byte[] · in+out
General object sync; `ObjectSync` header + body.

### Event 17 — Continuous Udon sync · byte[] · in+out
Small continuous-sync Udon data `[disasm 2026.4.1: @0x16908B4]`; `ObjectSync` header + body. Older
notes call it VRCPickup, which fits a pickup with an Udon behaviour on it `[uncertain]`. Decoded real frame
(param 245 byte[], `49 00 00 00` = networkId 73, then timestamp + pose):
```
49 00 00 00              networkId = 73
f5 83 1c 75              serverTime = 0x751c83f5
01 e9 01 02 18 01 01 ae 47 a5 40 33 33 53 3f 7f 6a fc bf 64 6b 22 1c 8f …   pose/IK body
```

### Event 18 — UdonRpc (network event) · Dictionary<byte,object> · in+out
Udon networked RPC. Keyed dict (`UdonRpc::decode`):
```
key 0   Byte   target (1 owner, 2 everyone else)
key 1   Int    entry_hash (Fletcher-32 of the entry-point name, unsigned, carried in a signed field; see [Udon runtime](../content/udon-runtime.md#name-hash))
key 2   Int    network_id (view id)
key 3   Byte   component index    (which behaviour on the object; not an argument count)
key 4   byte[] args (FlatBuffers table)
key 5   Int    split info         (only when the arguments are split into 1024-byte parts)
key 255 Int    local rate-limit key, removed before sending
```
`[disasm 2026.4.1: @0x16F256C, @0x214E070]`. The hash function and the key-4 table are in
[Udon runtime](../content/udon-runtime.md). Worked FlatBuffers walk in `vrchat-photon.md` §9.3.

### Event 20 — JoinWorld · i32[][] · in (sender 0)
The owner of every networked object, as `[viewId, ownerActor]` pairs. The client's name is
`ownership_collection` `[disasm 2026.4.1: @0x28C4364]`. Older notes list it as payload-less.

### Event 21 — OwnershipRequest · i32[2] · in+out
`[viewId, requestingActor]`, to All `[disasm 2026.4.1: @0x16ACB58]`.

### Event 22 — TakeOwnership · i32[2] · in+out
Ownership transfer `[viewId, newOwner]`. Example `IntArray[6710007, 3]`
→ `{view_id: 6710007, new_owner: 3}`.

### Event 23 — RestrictedViews · object[] · in+out
`object[1] { i32[] viewIds }`, raised to All by every client once while joining
`[disasm 2026.4.1: @0x28CBDE4]`. The list holds the scene views whose owner must approve an ownership
transfer. Clients ignore a received 23.

### Events 24 / 25 — Instance snapshot in / out · object[] · in / out
Chunked snapshot transfer (reassembly):
```
event 24 (in):  object[] { i32 msgId, i32 chunkCount, i32 chunkIndex, byte[] chunk }
event 25 (out): object[] {            i32 chunkCount, i32 chunkIndex, byte[] chunk }  (no msgId)
```
Chunks are reassembled by `msgId`. Both directions are **gzip** (`1F 8B`); inflated: `i32 LE`
length, then a `WorldMetadata` FlatBuffer `[disasm 2026.4.1: @0x16E0BBC, @0xB60EDFC]`. Fields:
[vrchat-events.md](vrchat-photon.md). Bounded assembler: ≤4096 chunks, ≤32 MiB, ≤8 pending.

### Events 26 to 30 — small state events
Names and types `[disasm 2026.4.1: @0x21414A8, @0x28C4364]`:

| Code | Name | Payload | Direction |
|---|---|---|---|
| 26 | notify_suspend | Bool: app suspended | in+out |
| 27 | master_transfer | Int: new master actor | in |
| 28 | on_player_restored | Int: actor whose persistent data is loaded | in (server only) |
| 29 | on_instance_restored | not read | in (server only) |
| 30 | request_no_persist | Null | out |

### Event 33 — Moderation / ExecutiveAction · Dictionary<byte,object> · in+out
Moderation and instance control. Keyed dict. Keys :
`0` sub-type, `1` targetActor, `2` message, `3` mainProperty, `5` heading, `6` locationData,
`8` worldId, `9` instanceId, `10` blockedUsers, `11` mutedUsers, `12` request ids (echoed in the
sub-type 20 reply), `14` substitutions.
Sub-types (key 0): 1 EnforceModeration, 2 Alert, 3 Warn, 4 Kick,
5 VoteKick, 6 PublicBan, 7 Ban, 8 MicOff, 9 MicVolumeAdjust, 10 FriendChange,
11 WarpToInstance, 12 TeleportUser, 13 Query/Message, 20 RequestPlayerMods,
21 ReplyPlayerMods, 22 BlockUser, 23 MuteUser, 24 HUD message, 25 Message (CURRENT templated),
32 persistence usage. In 2026.4.1, 13 is the vote-to-kick question and 25 its result
`[disasm 2026.4.1: @0x1767B3C]`.
Templated messages (13/25) fill `{{name}}` placeholders from key 14 in a single pass
(DoS-safe). 21 carries another viewer's block/mute state toward us
. Decoded real outgoing frame began `f3 02 fd 02 f4 03 21` (op253,
code 33) then a Dictionary payload (type 0x14).

### Event 34 — RateLimitTable · Dictionary<byte,object> · in (request by raising empty 34)
Server rate-limit table. Two forms:
- **HIST**: `Dictionary<byte,int>` eventCode → events/sec.
- **CURRENT**: `Dictionary<byte,object>` with key `0` = inner `Dictionary<byte,int>`,
  key `1` = the same for bytes, key `3` = total byte budget, and more optional keys
  ([vrchat-events.md](vrchat-photon.md)).
CURRENT values are maximum counts per period, not cooldowns. A period is one second: the
client clears its counters itself every second, and also at each event 35
`[disasm 2026.4.1: @0x2149284, @0x214C390, @0x21444F0]`.
Decoded real outgoing frame: `f3 02 fd 01 f4 03 22`, one parameter. The request has **no**
payload; an earlier version of this page misread the bytes after it.

### Event 35 — RateLimitUpdate · none / i32[] · in
"Ping-ish." CURRENT has no payload → `RateLimitUpdate(None)`; HIST carried `i32[]` of
rate-limited actors. It resets the limit counters (`reset_event_counts`)
`[disasm 2026.4.1: @0x21444F0]`. This is the **highest-volume incoming event**
in our capture (295×) — see `photon-wire-reference-2026-12-06.md`.

### Event 40 — UserRecordUpdate · short (bitmask) · in
Which parts of a user's record changed. `UserRecordFlags` bits :
1 Avatar, 2 FallbackAvatar, 4 UserIcon, 8 Status, 16 AllowAvatarCopying, 32 ProfileBanner
(HIST-2021: ProfilePicture), 64 Bio, 128 BioLinks, 256 Tags, 512 Pronouns,
1024 AgeVerificationStatus, 2048 AvatarLook, 4096 ProfileDecorations `[decomp 2026.4.1]`.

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
`[buyer actor:i32, flag:bool, Dictionary<string,object>[] products]`. A confirmed purchase: the world
store handles it and runs the Udon event `_onPurchaseConfirmed`
`[disasm 2026.4.1: @0x1C5EB50, @0x1CA3E30]`. "OnLoaded" is a guess of older notes. The flag is probably
"purchased just now" `[uncertain]`.

### Event 52 — StoreProductEvent · string[2] (out) / object[3] (in)
`[objectPath, productId]`, plus the actor number when received `[disasm 2026.4.1: @0x1C608FC]`.

### Event 53 — StorePurchase · object[] · in
`[objectPath:string, prod_id:string, string[] buyers]`: the list of owners of a product. `":20F/"` in the
only sample is the encoded path. The request is `string[2]` `[objectPath, prod_id]`
`[disasm 2026.4.1: @0x1C64C68]`.

### Event 60 — PhysBonesPermissions · i32[] (out) / i32[][] (in) · in+out
Who may interact with the sender's PhysBones (enum):
- **out**: `i32[]` allowed actor numbers → `Actors` `[disasm 2026.4.1: @0x221E830]`.
- **in**: `i32[][]` → `ActorLists`. Each inner array is `[allowed actor, …, actor]`, with the list's owner last
  `[disasm 2026.4.1: @0x221D390]`.
- HIST-2021 out: `string[]` user ids → `UserIds`.
Decoded real outgoing frame: op253 code 60, param 245 = `IntArray([1])` (actor ids).

### Event 66 — AntiCheat · byte[] · in+out  ← EAC transport
EOS AntiCheat message loop (→ `Ignored` by a client not relaying EAC). Full
both-direction byte-level decode (server→client Event vs client→server op253, the inner EOS
envelope `02 00 <len> 00 19 58 …`) is in `photon-wire-reference-2026-12-06.md` §"Event 66".
Post-join only; not the op226 gate (see `vrchat-eac.md`). Decoded real outgoing frame began
`f3 02 fd 02 f4 03 42`
(op253 code 66) then `f5 43 <len>` byte[] blob.

### Event 70 — PortalLegacy · object[] · in (HIST/VRCX)
Legacy portal spawn; sub-code read from `245[0]` (20–24). Not in the 2026.4.1 iOS client, which uses
74 for portals `[disasm 2026.4.1: code list @0xB56A5B4]`.

### Event 71 — EmojiLegacy · object[] · in
`[type, fileId, index]` : `245[0]` 0 default / 1 custom, `245[1]`
custom file id, `245[2]` default emoji index. Replaced by event 76; not in the 2026.4.1 iOS client.

### Event 72 — FocusView · byte · in+out
Focus-view camera state of the sender, 0 or 1 `[disasm 2026.4.1: @0x15CF9B8]`.

### Event 73 — PrivateAvatarToken · opaque · in
Single-use private-avatar access token; commonly ignored (→
`Ignored`). Decoded real outgoing frame (op253 code 73) showed a param-245 payload
containing an ASCII `file_<uuid>` id and the literal `security` plus a binary token blob.
The client's request is `{0: fileId, 1: fileVersion, 2: variant, 3: contentType}`; the reply is a Hashtable
with `fileId`, `fileVersion`, `variant`, `avatarToken`, `avatarTokenExp`
`[disasm 2026.4.1: @0x27B1F38, @0x27A288C]`.

### Event 74 — WorldObject multiplexer · Dictionary<byte,object> · in+out
Portals, pedestals, stickers, prints, drones, props, warp effects (
`WorldObject::decode`):
```
key 0 Byte   kind      (0 Portal, 3 GiftDisplay, 4 Print, 5 Drone, 6 UserCameraIndicator,
                        7 Share, 8 Sticker, 10 WarpEffect, 11 Prop;
                        older captures also 1 AvatarPedestal, 2 GiftDrop, 9 InventoryPropOld)
key 1 Byte   op        (0 create, 1 destroy, 2 update, 3 request failure, 128+ kind-specific)
key 2 String uid       (object UID, or owner usr_… for portals)
key 3 String owner     (usr_…, filled in by the server)
key 4 byte[12] position (3 × f32 LE)
key 5 byte[12] rotation (3 × f32 LE, euler degrees)
key 6 Int    lifetime  (seconds)
key 8 Byte   visibility (0 All, 1 Friends, 2 Group)
key 11 Int   owner actor number (added by the server; 2026.4.1 uses it instead of key 3)
(keys 128+ are kind-specific)
```
Attribution: key 3, or key 2 for portals. Vector test vectors in
 / `vrchat-photon.md` §9.2 (e.g. `9A 8B 0E 42 00 A0 0B 3A 11 6B 54 C2` →
[35.6363, 0.000533, −53.1046]).

### Event 76 — Emoji · Dictionary<byte,object> · in+out
`{0: id, 1: single-use token}`; only the id is kept. id is
`default_cloud` or `inv_…`.

### Events 77, 78, 199
- **77** instance content settings, in: `Dictionary<string,object>` with `contentSettings` and
  `disabledPropAbilities` `[disasm 2026.4.1: @0x286616C]`.
- **78** gift activation, `Dictionary<byte,object>`, to All `[disasm 2026.4.1: @0x173D0E8]`.
- **199** bulk data, in: a gzip stream of `u8 code, i16 LE length, Protocol18 parameter table` records;
  each one is dispatched as its own event `[disasm 2026.4.1: @0x2146C40]`.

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

### Other codes
67: `string[3]`, to Others. It belongs to the mobile app integrity component and is out of scope here.
Unknown codes come back as `Unknown{data, raw}` (`vrchat-photon.md` §6.0).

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
