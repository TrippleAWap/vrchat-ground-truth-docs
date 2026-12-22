# VRChat events

VRChat's application layer on top of Photon Realtime: the custom event codes a client
raises with op 253 RaiseEvent (and receives as `EventData`), the payload carried in
parameter 245 for each code, the moderation sub-protocol inside event 33, the actor and
room properties VRChat puts in its join request, and the VRChat-specific values of the
op 231 / op 226 parameters. It sits above `photon-messages.md` (generic operation,
parameter and event codes), which sits above `photon-serialization.md` (Protocol18 value
encoding) and `photon-transport.md` (eNet commands, fragmentation, encryption). Out of
scope here: the byte layout of movement, IK and avatar-parameter streams (events 7, 12,
13 and the bodies after the shared sync header of 14/16/17), which live in
`vrchat-movement.md`; avatar bundle contents (`unity-assetbundle.md`); EasyAntiCheat
(event 66 is listed once, as opaque).

## Conventions

- The definitions live in [vrchat-events.hpp](vrchat-events.hpp) (namespace `vrc_events`), a
  plain C++20 header that compiles on its own. It is the source of truth; this page only
  adds the narrative around it. Its top comment gives the eras (`CURRENT`, `HIST-2021`),
  sources and history; HIST-2021 layouts that differ from CURRENT are the `…V1` types.
- Byte order: VRChat's own `byte[]` payloads are little-endian, offsets counted from the
  start of the `byte[]` content. Big-endian fields (the HIST-2021 event-6 record, the Photon
  custom types `V`/`Q`) are marked `BE` on every member. Keyed payloads (Hashtable,
  Dictionary, object[], operation parameters) have no offsets: members hold decoded
  Protocol18 values, and each comment names the key or index and the Protocol18 type.
- Status in the comments: unmarked = confirmed; `[uncertain] <why>`; `TODO <what is
  missing>`; `[seen:N]` = observed in N captures; `NOT <hypothesis>: <how ruled out>`.

## Overview

```
UDP datagram (photon-transport.md: eNet command, GCM datagram encryption)
└─ Photon message F3 <type> (photon-messages.md, photon-serialization.md)
   ├─ out: OperationRequest op 253 RaiseEvent ............ VrcRaiseEventRequest
   │       244 Code = VRChat event code (VrcEventCode)
   │       245 Data = payload (one struct per event)
   │       252 / 246 / 247 = targets, receiver group, cache
   └─ in:  EventData, Code = VRChat event code ............ VrcEventDataEnvelope
           245 Data = payload, 254 = sender actor (0 = server)

Payload families
├─ byte[] with LE header:  1 voice, 6 RPC, 10 Udon scene sync, 11 Udon player sync,
│                          14/16/17 object sync (header here, body in vrchat-movement.md),
│                          7/12/13 (vrchat-movement.md)
├─ Dictionary<byte,object>: 18 Udon RPC, 33 moderation, 34 rate limits, 74 world objects, 76 emoji
├─ Hashtable:              42 user state, 202 instantiate
├─ object[]:               24/25 snapshot chunks, 51, 53, 70, 71
└─ scalar / none:          2 string, 3/5/20 none, 8 bool, 22 int[2], 35 null, 40 short, 43 string, 44 byte

Join (op 231 → op 226 #1 → op 226 #2 → post-join raises 34, 202, 3)
├─ op 231 param 216: VrcAuthQueryString
└─ op 226 #2: VrcJoinGameRequest
   ├─ 248: VrcGameProperties (VrcGamePropertyKey)
   └─ 249: VrcPlayerPropertiesSent; peers later see VrcActorPropertiesReceived
```

## Definitions

```cpp
--8<-- "docs/formats/vrchat-events.hpp"
```

## Open questions

1. **Event 202 cache and pose keys.** The retail raise has only params 244/245 and payload
   keys 0/4/6/7: no `247` cache parameter and no position/rotation keys 1/2 (retail
   capture). The same capture shows the view-id multiplier is 100000 (actor 1 → 100001),
   which settles `docs/protocol/vrchat-photon.md` §10 item 5.
2. **Event 33/20 reply key 12.** Retail sends `{3: string[2][], 12: IntArray [1], 0: 20}`
   (retail capture). Meaning of key 12 `TODO`.
   Also: the reply reuses sub-type 20, not the HIST-2021 name "Reply_PlayerMods" (21);
   the capture confirms 20.
3. **Event 60 direction forms.** Retail client → server is `IntArray` `[1]` (actor
   numbers), not the `string[]` of user ids in `docs/protocol/vrchat-photon.md` §6.14.
   Server → client is `i32[][]` `[[1, 1]]`; inner meaning `TODO`.
4. **Event 34 request payload (doc vs capture).** `docs/protocol/photon-deep-events.md:231`
   says the outgoing 34 carries a `byte[]`; the retail frame is `f3 02 fd 01 f4 03 22`, one
   parameter, no 245 (retail capture). The request has no payload; the doc misread
   trailing bytes.
5. **Event 24 compression.** The retail chunk starts `1F 8B` (retail capture): gzip, like
   25. `docs/protocol/vrchat-photon.md` §6.10 lists it as `TODO`. FlatBuffers schema `TODO`.
6. **Event 11 header.** Older notes: network id, message id, chunk counter. The retail
   frame shows `i32 networkId` then a value equal to the concurrent event-17 server time
   (`docs/protocol/photon-deep-events.md:147`). Second field and chunking fields `TODO`.
7. **Event 23** is raised by retail with `246 = 1` and `object[] { int[] [] }` (retail
   capture); listed here as `Unknown23`. Purpose `TODO`.
   Codes 21, 26, 28, 67 also `TODO`.
8. **`modTag` as a moderator signal.** CURRENT clients send `modTag = false`, so the key
   is present for every player and its presence alone flags everyone. The HIST-2021 VRCX
   heuristic does not carry over.
9. **Player properties doc drift.** `docs/protocol/vrchat-photon.md` §4.1 lists
   `useImpostorAsFallback = True` and no `faceTrackingVersion`/`modTag`; the 2026-12-06
   capture sends `false` and both extra keys. The capture is newer; the doc is stale.
   Retail sends `groupOnNameplate` as `""` when there is no group.
10. **Game property 4.** Older notes: obfuscated enum shown as "Active". The reassembled
    retail request has `Int 225`. Meaning of 3–7 `TODO`.
11. Event 1 CURRENT field widths and byte order are inferred.
12. Event 6 CURRENT 26-byte header layout `TODO`.
13. Event 8 outgoing table: record widths, compressed/plain discriminator, compression `TODO`.
14. Event 18: entry-point hash function, key 255, key-4 FlatBuffers schema, and the wire form
    of > 1024 B splitting `TODO`.
15. Event 34 CURRENT value unit (cooldown ms vs events/s) `TODO`.
16. Event 4 payload type, event 51 fields 1–2, event 53 element 0, event 74 keys 7/8/9/11,
    event 40 CURRENT meaning: `TODO`.
17. Event 70 vs 74 for portals: which the CURRENT client uses for what is unsettled.
18. Op 231 `AppVersion` exact value and `ExpectedProtocol` meaning `TODO`.
19. Send channels and delivery modes per event family are not public `TODO`.
20. **Raw bytes for two examples.** The retail event-202 raise and the incoming 33/21
    list-form event (both retail captures) are known only as decoded values
    (`docs/protocol/photon-deep-events.md` §2 has the 202 values); their raw bytes are not
    recorded under `docs/protocol/`, so the header has no byte example for them. `TODO`
    record the frames (redacted) to restore those examples.
