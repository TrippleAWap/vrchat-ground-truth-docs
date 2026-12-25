# Photon codes — complete reference sheet

A flat, exhaustive lookup for every Photon/VRChat code: operations, parameters,
events, return codes, property keys, and enums, with real decoded frames. This is the
quick-reference; the prose docs hold the detail:

- **`photon-transport.md`** — UDP/eNet/WebSocket transport, connection, encryption.
- **`photon-serialization.md`** — GpBinary/Protocol18 byte formats.
- **`vrchat-photon.md`** — VRChat's application layer (§6 = every event's payload).
- **`photon-wire-reference-2026-12-06.md`** — wire structure + empirical in-world inventory + event-66.

Code values are RE'd and validated against live captures. The tables were also compared with the
constant classes of the iOS client 2026.4.1 `[decomp 2026.4.1]`; differences are marked. "R4" = Realtime 4 only,
"R5" = Realtime 5 only (VRChat uses R5). Byte codes are decimal.

---

## 1. Framing — `EgMessageType` (the `F3 <msgType>` byte)

| val | type | val | type |
|----:|------|----:|------|
| 0 | Init | 5 | DisconnectReason |
| 1 | InitResponse | 6 | InternalOperationRequest |
| 2 | **Operation** (OperationRequest) | 7 | InternalOperationResponse |
| 3 | **OperationResponse** | 8 | Message |
| 4 | **Event** | 9 | RawMessage |

Frame = `F3 <msgType> <body>`. VRChat uses 2/3/4. (High bit of the type byte = body encrypted.)

## 2. Message bodies

- **OperationRequest**: `<opCode:u8> <paramCount:u8> [<key:u8> <value>]...`
- **OperationResponse**: `<opCode:u8> <returnCode:i16 LE> <debugMessage:value> <paramCount:u8> [<key:u8> <value>]...`
  (Protocol18; Protocol16 is BE) `[disasm 2026.4.1: @0xA3EF89C]`
- **EventData**: `<eventCode:u8> <paramCount:u8> [<key:u8> <value>]...` (+ SenderKey/CustomDataKey)

## 3. Serialization — `GpType` (Protocol18 value type codes)

| code | type | code | type | code | type |
|----:|------|----:|------|----:|------|
| 0 | Unknown/Object | 13 | Int2 | 27 | BooleanFalse |
| | | | | 28 | BooleanTrue |
| 2 | Boolean | 14 | Int2_ (neg) | 29 | ShortZero |
| 3 | Byte | 15 | L1 | 30 | IntZero |
| 4 | Short | 16 | L1_ (neg) | 31 | LongZero |
| 5 | Float | 17 | L2 | 32 | FloatZero |
| 6 | Double | 18 | L2_ (neg) | 33 | DoubleZero |
| 7 | String | 19 | Custom | 34 | ByteZero |
| 8 | Null | 20 | Dictionary | 128 to 228 | CustomTypeSlim (code + 128) |
| 9 | CompressedInt (zigzag varint) | 21 | Hashtable | | |
| 10 | CompressedLong (zigzag varint) | 23 | ObjectArray | | |
| 11 | Int1 | 24 | OperationRequest | | |
| 12 | Int1_ (neg) | 25 | OperationResponse | | |
| | | 26 | EventData | | |

Array-of-T uses the `0x40` array bit: BooleanArray `0x42`, ByteArray `0x43`, ShortArray
`0x44`, FloatArray `0x45`, DoubleArray `0x46`, StringArray `0x47`, CompressedIntArray
`0x49`, CompressedLongArray `0x4A`, CustomTypeArray `0x53`, DictionaryArray `0x54`,
HashtableArray `0x55`. Scalars are little-endian; lengths/counts are varuint32. Strings
and byte-arrays: varuint32 length then bytes.

Custom types registered by VRChat 2026.4.1: 87 `W` Vector2, 86 `V` Vector3, 81 `Q` Quaternion
(w, x, y, z), 80 `P` Player, all big-endian inside; on the wire the slim codes are 215, 214, 209
and 208 `[disasm 2026.4.1: @0x13014FC]`.

---

## 4. Operation codes (`OperationCode`)

| code | name | notes | code | name | notes |
|----:|------|-------|----:|------|-------|
| 255 | Join | R4 (Lite) | 227 | CreateGame | |
| 254 | Leave | | 226 | **JoinGame** | VRChat join |
| 253 | **RaiseEvent** | all gameplay | 225 | JoinRandomGame | |
| 252 | SetProperties | | 222 | FindFriends | |
| 251 | GetProperties | | 221 | GetLobbyStats | |
| 250 | ExchangeKeysForEncryption | R4 | 220 | GetRegions | |
| 248 | ChangeGroups | interest groups | 219 | WebRpc | R4 |
| 231 | **AuthenticateOnce** | VRChat auth | 218 | ServerSettings | |
| 230 | Authenticate | | 217 | GetGameList | SQL lobby |
| 229 | JoinLobby | | | | |
| 228 | LeaveLobby | | | | |

## 5. Parameter codes (`ParameterCode`) — several codes have multiple names

| code | name(s) | code | name(s) |
|----:|---------|----:|---------|
| 255 | RoomName | 216 | **ClientAuthenticationParams** (op231 auth query) |
| 254 | ActorNr | 215 | JoinMode |
| 253 | TargetActorNr | 214 | ClientAuthenticationData (POST body) |
| 252 | ActorList | 213 | LobbyName |
| 251 | Properties | 212 | LobbyType |
| 250 | Broadcast | 211 | LobbyStats |
| 249 | PlayerProperties | 210 | Region / AzureNodeInfo |
| 248 | GameProperties | 209 | UriPath / AzureLocalNodeId |
| 247 | Cache (EventCaching) | 208 | WebRpcParameters / AzureMasterNodeId |
| 246 | ReceiverGroup | 207 | WebRpcReturnCode |
| 245 | **Data / CustomEventContent** | 206 | WebRpcReturnMessage |
| 244 | **Code** (RaiseEvent event code) | 205 | CacheSliceIndex |
| 241 | CleanupCacheOnLeave | 204 | Plugins |
| 240 | Group | 203 | MasterClientId |
| 239 | Remove / PublishUserId | 202 | NickName |
| 238 | Add | 201 | PluginName |
| 237 | SuppressRoomEvents | 200 | PluginVersion |
| 236 | EmptyRoomTTL | 196 | Cluster |
| 235 | PlayerTTL | 195 | ExpectedProtocol |
| 234 | EventForward (WebFlags) | 194 | CustomInitData (defined, not used by 2026.4.1) |
| 233 | IsInactive / IsComingBack | 193 | EncryptionMode |
| 232 | CheckUserOnJoin | 192 | **EncryptionData** (sub-dict 0/1/2) |
| 231 | ExpectedValues | 191 | RoomOptionFlags |
| 230 | Address | 190 | Ticket (R5), untyped object |
| 229 | PeerCount | 189 | MatchmakingGroupId (R5; defined, not used by 2026.4.1) |
| 228 | GameCount | 188 | AllowRepeats (R5), Boolean |
| 227 | MasterPeerCount | 221 | **Secret** (R4) / **Token** (R5) |
| 225 | UserId | 220 | AppVersion |
| 224 | ApplicationId | 218 | Info |
| 223 | Position / MatchMakingType | 2/1/0 | FindFriends / ServerSettings sub-keys |
| 222 | GameList | | |

## 6. Photon Realtime event codes (`EventCode`)

| code | name | notes |
|----:|------|-------|
| 255 | Join | actor joined |
| 254 | Leave | actor left |
| 253 | PropertiesChanged / SetProperties | |
| 251 | ErrorInfo | |
| 250 | CacheSliceChanged | |
| 230 | GameList | |
| 229 | GameListUpdate | |
| 228 | QueueState | |
| 227 | Match | |
| 226 | AppStats | |
| 224 | LobbyStats | |
| 223 | **AuthEvent** (PhotonAuthEvent) | token refresh; new token in param 221 |
| 220 | CommandEvent | R5; not in 2026.4.1 |
| 210 | AzureNodeInfo | R4 |

## 7. Return codes (`ErrorCode`, OperationResponse `returnCode:i16`)

| code | meaning | code | meaning |
|----:|---------|----:|---------|
| 0 | Ok | 32755 | CustomAuthenticationFailed |
| -1 | InternalServerError | 32753 | AuthenticationTicketExpired |
| -2 | InvalidOperation(Code) | **32752** | **PluginReportedError** ← VRChat op226 EAC reject (`Fail("")`) |
| -3 | OperationNotAllowedInCurrentState | 32751 | PluginMismatch |
| 32767 | InvalidAuthentication | 32750 | JoinFailedPeerAlreadyJoined |
| 32766 | GameIdAlreadyExists | 32749 | JoinFailedFoundInactiveJoiner |
| 32765 | GameFull | 32748 | JoinFailedWithRejoinerNotFound |
| 32764 | GameClosed | 32747 | JoinFailedFoundExcludedUserId |
| 32763 | AlreadyMatched (not in 2026.4.1) | 32746 | JoinFailedFoundActiveJoiner |
| 32762 | ServerFull | 32745 | HttpLimitReached |
| 32761 | UserBlocked | 32744 | ExternalHttpCallFailed |
| 32760 | NoRandomMatchFound | 32743 | OperationLimitReached (R5) |
| 32758 | GameDoesNotExist | 32742 | SlotError |
| 32757 | MaxCcuReached | 32741 | InvalidEncryptionParameters |
| 32756 | InvalidRegion | | (32759, 32754 undefined in sources) |

## 8. Property keys

**Room / game properties (`GamePropertyKey`, in param 248):** 255 MaxPlayers, 254
IsVisible, 253 IsOpen, 252 PlayerCount, 251 Removed, 250 PropsListedInLobby, 249
CleanupCacheOnLeave, 248 MasterClientId, 247 ExpectedUsers, 246 PlayerTtl, 245
EmptyRoomTtl, 243 MaxPlayersInt (R5).

**Actor properties (`ActorProperties`, in param 249):** 255 PlayerName/NickName, 254
IsInactive, 253 UserId.

## 9. Enums

- **EventCaching** (param 247): 0 DoNotCache, 1 MergeCache, 2 ReplaceCache, 3 RemoveCache,
  4 AddToRoomCache, 5 AddToRoomCacheGlobal, 6 RemoveFromRoomCache, 7
  RemoveFromRoomCacheForActorsLeft, 10 SliceIncreaseIndex, 11 SliceSetIndex, 12
  SlicePurgeIndex, 13 SlicePurgeUpToIndex.
- **ReceiverGroup** (param 246): 0 Others, 1 All, 2 MasterClient.
- **JoinMode** (param 215): 0 Default, 1 CreateIfNotExists, 2 JoinOrRejoin, 3 RejoinOnly.
- **MatchmakingMode** (param 223): 0 FillRoom, 1 SerialMatching, 2 RandomMatching.
- **LobbyType** (param 212): 0 Default, 2 SqlLobby, 3 AsyncRandomLobby.
- **CustomAuthenticationType** (param 217): 0 **Custom** (VRChat), 1 Steam, 2 Facebook, 3
  Oculus, 4 PlayStation, 5 Xbox, 10 Viveport, 11 NintendoSwitch, 12 PlayStation5 (R5), 13
  Epic (R5), 15 FacebookGaming (R5), 255 None.
- **EncryptionMode** (param 193): 0 PayloadEncryption, 10 DatagramEncryption (R4), **13
  DatagramEncryptionGCM** (R5, VRChat).
- **EncryptionData** (param 192 sub-dict keys): 0 Mode, 1 Secret1, 2 Secret2.
- **ConnectionProtocol** (param 195): 0 Udp, 1 Tcp, 4 WebSocket, 5 WebSocketSecure.
- **RoomOptionFlags** (param 191 bits): 0x01 CheckUserOnJoin, 0x02 DeleteCacheOnLeave, 0x04
  SuppressRoomEvents, 0x08 PublishUserId, 0x10 DeleteNullProps, 0x20
  BroadcastPropsChangeToAll, 0x40 SuppressPlayerInfo (R5). VRChat default = `0x23`.
- **PropertyTypeFlag** (not on the wire): 0 None, 1 Game, 2 Actor, 3 GameAndActor.
- **WebFlags** (param 234 bits): 0x01 HttpForward, 0x02 SendAuthCookie, 0x04 SendSync, 0x08
  SendState.

---

## 10. VRChat custom event codes (inside op253 RaiseEvent, payload in param 245)

The RaiseEvent's param 244 carries the VRChat event code below; param 245 the payload.
Full payload layouts: `vrchat-photon.md` §6. "CURRENT" = current build; "HIST" = older.

| code | name | payload (summary) |
|----:|------|-------------------|
| 1 | Voice | byte[]: USpeak/Opus packet (§6.1) |
| 2 | ExecutiveMessage | string: on-screen/disconnect message |
| 3 | SyncRequest | (none) — ask an actor to resync |
| 4 | MasterSync | byte[][]: past event-6 records from the master |
| 5 | DataSyncRequest | (none) — ask master for data sync |
| 6 | RPC / ProcessEvent | byte[]: LE record; method text at offset 26 when the path is empty (§6.3) |
| 7 | UnreliableObjectSync | ObjectSync blob |
| 8 | Interest | bool (in) / {u8 rate, i32 LE id} table, optionally 0xFF + gzip (out) / i32[] actors (HIST) (§6.6) |
| 9 | ReliableSerialization | byte[]: chunked large sync; not seen in captures |
| 10 | UdonSceneSync | byte[]: scene-object Udon sync (§6.5) |
| 11 | UdonPlayerSync | byte[]: large Udon sync (10-byte header, chunked FlatBuffers) |
| 12 | Movement | byte[]: movement/IK (layout not public) |
| 13 | AvatarParameters | byte[]: 10-byte header + chunked FlatBuffers |
| 14 | Props | ObjectSync (shape of event 7) |
| 15 | PropsLarge | byte[]: 10-byte header + chunked FlatBuffers |
| 16 | ObjectSync | ObjectSync |
| 17 | UdonContinuousSync | ObjectSync header + small continuous Udon sync (older notes: VRCPickup) |
| 18 | UdonRpc | dict: {0 target, 1 entryHash, 2 networkId, 3 componentIndex, 4 args(FlatBuffers), 5 splitInfo} (§6.5) |
| 20 | JoinWorld | i32[][]: [viewId, owner] pairs, sender 0 |
| 21 | OwnershipRequest | i32[2]: [viewId, actor] |
| 22 | TakeOwnership | i32[2]: [viewId, newOwner] |
| 23 | RestrictedViews | object[1]: [i32[] viewIds], views whose owner must approve a transfer |
| 24 | SnapshotIn | object[]: [msgId, chunkCount, chunkIndex, byte[]], gzip + FlatBuffers |
| 25 | SnapshotOut | object[]: [chunkCount, chunkIndex, byte[]], gzip + FlatBuffers |
| 26 | NotifySuspend | bool |
| 27 | MasterTransfer | i32: new master actor |
| 28 | PlayerRestored | i32 actor (server only) |
| 29 | InstanceRestored | server only |
| 30 | RequestNoPersist | null |
| 33 | Moderation / ExecutiveAction | dict (§6.7) |
| 34 | RateLimitTable | dict (§6.8); the request has no payload |
| 35 | RateLimitUpdate | none (CURRENT), resets the counters / i32[] rate-limited actors (HIST) |
| 40 | UserRecordUpdate | short bitmask: 1 avatar, 2 fallback, 4 icon, 8 status, 16 copying, 32 banner, 64 bio, 128 bio links, 256 tags, 512 pronouns, 1024 age verification, 2048 avatar look, 4096 decorations |
| 42 | UserState | Hashtable: changed player props for sender |
| 43 | Chatbox | string |
| 44 | Typing | bool |
| 50 | StoreMadePurchase | string: purchase token |
| 51 | OnLoaded (purchase confirmed) | object[]: [i32 buyer actor, bool, Dictionary[] products], world store |
| 52 | StoreProductEvent | string[2] [objectPath, prod_id] out; + i32 actor in |
| 53 | StorePurchase | object[]: [objectPath, prod_id, string[] buyers] |
| 60 | PhysBonesPermissions | i32[] actors (client) / i32[][] [allowed…, actor] (server); HIST string[] userIds (§6.14) |
| 61 | PropsManual | ObjectSync (small manual-sync prop) |
| 66 | **AntiCheat** | byte[]: opaque EOS AntiCheat blob (§event-66 in wire-reference) |
| 67 | (mobile app integrity, out of scope) | string[3] |
| 70 | PortalLegacy | object[]: subcode in [0] (HIST/VRCX); not in 2026.4.1 iOS |
| 71 | EmojiLegacy | object[]: [type, fileId, index]; not in 2026.4.1 iOS |
| 72 | FocusView | byte 0/1 |
| 73 | PrivateAvatarToken | dict request {0 fileId, 1 version, 2 variant, 3 type} / Hashtable reply with a short-lived token |
| 74 | WorldObject | dict: {0 kind, 1 op, 2 uid, 3 owner (older), 4 pos, 5 rot, 6 lifetime, 8 visibility, 11 owner actor} (§6.13) |
| 76 | Emoji | dict: {0 id, 1 single-use token} |
| 77 | InstanceContentSettings | Dictionary<string,object> |
| 78 | GiftActivation | dict |
| 199 | BulkData | byte[]: gzip stream of {u8 code, i16 LE length, P18 parameter table} |
| 202 | Instantiate | Hashtable: {0 prefab, 4 viewIds, 6 time, 7 instId} (§6.11) |

WorldObject (74) kinds (key 0): 0 Portal, 3 GiftDisplay, 4 Print, 5 Drone, 6
UserCameraIndicator, 7 Share, 8 Sticker, 10 WarpEffect, 11 Prop. Older captures also show 1
AvatarPedestal, 2 GiftDrop and 9 InventoryPropOld, which 2026.4.1 does not define.

All codes have a known use now. The new rows come from the iOS client 2026.4.1; sources are in
[vrchat-events.md](vrchat-photon.md).

---

## 11. Worked examples (decoded from real retail captures with `photon-proto`'s `decode226`)

### op231 AuthenticateOnce request (NameServer) — param 216 query string
```
token=authcookie_<uuid>&user=usr_<id>&hwid=<40hex>&platform=standalonewindows&unityVersion=6000.0.67f1-DWR
```
AuthType (param 217) = 0 (Custom). No param 214. See `vrchat-photon.md` §2.2.

### op231 AuthenticateOnce response (`F3 03 E7 …`, retCode 0)
`{ 223: Int, 221: <secret/token, binary> }` plus (on NameServer) 230 Address, 225
UserId, 192 EncryptionData{0,1,2}, 202 NickName, 196 Cluster, 245 Data. **No
client-visible AuthCookie** — the EAC bit lives server-side only.

### op226 JoinGame request (`F3 02 E2 08`, 8 params)
First params decoded cleanly from the live frame:
```
255 RoomName : "wrld_4432ea9b-…:17270~hidden(usr_…)"   (full location tag)
215 JoinMode : Byte(1)  (CreateIfNotExists)
249 PlayerProperties : Hashtable {
      faceTrackingVersion=Int(1), modTag=false, isInvisible=false, inVRMode=false,
      showSocialRank=true, showGroupBadgeToOthers=true, groupOnNameplate="",
      useImpostorAsFallback=false }
250 Broadcast : true
248 GameProperties : Hashtable { …, key 2 = travel-token JWE (~2 KB, binary) }
```
The remaining params (248 GameProperties carries a binary JWE, then 191 RoomOptionFlags
`0x23`-family, etc. — 8 total) are per `vrchat-photon.md` §2.3; `decode226` stops at the
binary token since it assumes text.

### op226 JoinGame response (`F3 03 E2 …`, retCode 0, 5 params)
```
254 ActorNr : Int(1)                 (our actor number)
248 GameProperties : { 254 IsVisible=false, 253 IsOpen=true, 248 MasterClientId=1,
                        246 PlayerTtl=0, 245 EmptyRoomTtl=0, 243 MaxPlayersInt=0,
                        255 MaxPlayers=Byte(0), 5/6/7 … }
191 RoomOptionFlags : Int(115)       (0x73)
201 PluginName : "Network"           ← the server-side plugin that runs BeforeJoin (EAC gate)
200 PluginVersion : "1"
```
A **failing** join returns this op226 as an OperationResponse with `returnCode = 32752`
(`PluginReportedError`) and an empty `debugMessage` — the EAC `Fail("")` (see
`vrchat-eac.md`).

### Event 66 / op253 EAC loop
Documented in `photon-wire-reference-2026-12-06.md` (both directions decoded).

---

## 12. Empirical in-world inventory

Which ops/events actually appear on the game-server channel, with counts, is in
`photon-wire-reference-2026-12-06.md` §"Empirical in-world inventory". Every observed
code is accounted for.
