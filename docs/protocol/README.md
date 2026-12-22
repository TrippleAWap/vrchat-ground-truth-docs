# VRChat / Photon protocol documentation

> **Looking up an enum value, struct layout, endpoint or byte offset?** Use the
> <a href="../../">reference site</a>, generated from the C++ headers in
> `docs/formats/`, which are the source of truth. The notes below are the research
> and history they were distilled from.

How these fit together. Start at the layer you need; each doc cross-links the rest.
Values marked `SPEC-GAP:` or `[uncertain]` are unverified — don't treat them as ground
truth.

## Read in this order (newcomer → deep)

1. **`vrchat-join-sequence.md`** — the whole launch→in-world state machine end to end
   (REST auth → travel token → NameServer op231 → webhook/AuthCookie → Master op226
   matchmake → GameServer op231+op226 join → in-world loop), with the `32752` EAC gate in
   context and a sequence diagram. The map of everything else.
2. **`photon-codes-reference.md`** — flat lookup sheet: every operation / parameter /
   event / return code / property key / enum → value + meaning, with decoded examples.
3. **`photon-deep-transport.md`** — the transport/connection/encryption stack: F3 framing,
   Init handshake, the eNet/UDP reliability layer (all `CT_*` commands), connection/peer
   state machines, DatagramEncryptionGCM + DH key exchange, WSS vs UDP per server.
4. **`photon-deep-events.md`** — byte-level spec for every VRChat event (1–202) and ops
   231/226/253, each with field layout and a real decoded frame where captured.

## Reference depth (byte formats, application layer)

- **`photon-transport.md`** — Photon GpBinary transport: eNet packet/command byte layouts,
  fragmentation, the raw wire math behind `photon-deep-transport.md`.
- **`photon-serialization.md`** — GpBinary / Protocol16 & Protocol18 value encodings
  (the `GpType` formats, varints, dictionaries, custom types).
- **`vrchat-photon.md`** — VRChat's application layer on Photon: §2 connection/auth, §5
  RaiseEvent envelope, §6.0–6.14 every event payload, §9 test vectors. The canonical
  application-layer spec `photon-deep-events.md` builds on.
- **`vrchat-api.md`** — the VRChat REST API (login, instances, `/travel` token,
  `/auth/user/eos/token`, pipeline).
- **`vrchat-movement-avatars.md`** — movement / IK / avatar-parameter payload detail
  (events 12 / 13 and related).
- **`unity-assetbundle.md`** — asset bundle / world & avatar download format.
- **`client-behavior.md`** — observed client behaviour / state handling.

## OSC (local, open interface)

- **`vrchat-osc.md`** — VRChat's OSC UDP interface (ports 9000/9001). The complete
  address map is **extracted from the local il2cpp dumps** (`dump.cs` + decrypted
  `global-metadata.dat` string table): `/avatar/*`, `/avatar/parameters/*` (built-ins
  cross-checked against 439 on-disk avatar configs), the full `/input/*` axis+button set,
  `/chatbox/input|typing`, `/tracking/*` (trackers, vrsystem pose, eye, face), the
  `/usercamera/*` + `/dolly/*` camera control sets, and OSCQuery. Unlike the rest, OSC is
  open and unencrypted — no EAC involved.

## EAC / anti-cheat

- **`vrchat-eac.md`** — EAC on the wire and the server-side AuthCookie gate.
- **`photon-wire-reference-2026-12-06.md`** — Photon wire structure from the readable
  `Photon.Client` lib + the empirical in-world op/event inventory + the **event-66 EAC
  message loop decoded both directions**.

## Capture provenance (dated, point-in-time)

- **`runtime-capture-2026-12-04.md`** — live first-party capture (NameServer WSS, GameServer
  UDP, op231 query string, instance fetch, join state-machine order).
- **`vrchat-mitm-2026-12-06.md`** — REST MITM capture notes.
- **`token-capability-probe-2026-12-18.md`** — live A/B probe of client- vs web-derived `auth`
  tokens on one account: the UA-only auth gate, the client-only `/auth/user/eos/token`, and the
  shared (not per-class) rate-limit bucket. Backs `vrchat-api.md` §2.5.
- `captures/` — raw plaintext samples.

## Sources these are built from

- The readable `Photon.Client` library and VRChat `Assembly-CSharp` from the de-obfuscated
  mobile Cpp2IL decompile; the desktop il2cpp dump.
- Live Frida/Photon captures of the official client (see the dated capture pages above and
  `captures/`).
