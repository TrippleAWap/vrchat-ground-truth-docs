# VRChat Ground-Truth Docs

Reverse-engineered, **capture-verified** documentation of VRChat's network
protocol, wire formats, and anti-cheat transport — distilled from live packet
captures, MITM of the real client, and IL2CPP dumps of recent builds.

This is a **ground-truth reference**: every non-obvious claim carries a source
and a status tag. It is not affiliated with or endorsed by VRChat Inc.

---

## Status legend

Every fact in these docs is tagged with how well it is verified. Treat the tags
as load-bearing:

| Tag | Meaning |
| --- | --- |
| *(untagged / `confirmed`)* | Observed directly in a capture, MITM, or dump — ground truth. |
| `[uncertain]` | Inferred or partially observed; plausible but not nailed down. |
| `SPEC-GAP:` | Known unknown — a field/endpoint/value we have not captured yet. |
| `HIST-` | Historical note from an older build or source, kept for context. |

If it is not tagged, it was seen on the wire.

---

## Where to start

New here? Read in this order — each layer builds on the one above it.

1. **[Join sequence](protocol/vrchat-join-sequence.md)** — the whole
   launch → in-world state machine end to end (REST auth → travel token →
   NameServer `op231` → AuthCookie → Master `op226` matchmake → GameServer
   join → in-world loop), with the `32752` EAC gate shown in context. The map
   of everything else.
2. **[Photon codes reference](protocol/photon-codes-reference.md)** — flat
   lookup sheet: every operation / parameter / event / return code / property
   key → value + meaning, with decoded examples.
3. **[Photon deep transport](protocol/photon-deep-transport.md)** — the
   transport/connection/encryption stack: F3 framing, Init handshake, the
   eNet/UDP reliability layer, connection state machines, and
   DatagramEncryptionGCM + DH key exchange.
4. **[Photon deep events](protocol/photon-deep-events.md)** — byte-level spec
   for every VRChat event and the join ops, each with field layout and a real
   decoded frame where captured.

---

## The map

### Protocol (application + transport)

The research notes — how VRChat rides Photon, the REST API, and the auth model.

- **[Protocol overview & reading order](protocol/README.md)** — how the
  protocol docs fit together.
- **[VRChat on Photon](protocol/vrchat-photon.md)** — the application layer:
  connection/auth, the `RaiseEvent` envelope, every event payload, test vectors.
- **[VRChat REST API](protocol/vrchat-api.md)** — login, instances, the
  `/travel` token, `/auth/user/eos/token`, and the join pipeline.
- **[Full REST API reference](api/index.md)** — all 336 endpoints + 791 schemas,
  resource-grouped and rendered to a uniform template, generated from the
  community OpenAPI spec (v1.24.0) and tagged against our captures.
- **[Token capability probe](protocol/token-capability-probe-2026-12-18.md)** —
  client-derived vs web-derived auth tokens: the User-Agent gate, capability
  matrix, rate limits, and how the token class is assigned at mint time.
- **[Movement & avatars](protocol/vrchat-movement-avatars.md)** — movement / IK
  / avatar-parameter payloads.
- **[Client behavior](protocol/client-behavior.md)** — observed client-side
  state handling.
- **[OSC interface](protocol/vrchat-osc.md)** — ports, address scheme, built-in
  parameters, OSCQuery.
- **[EAC transport](protocol/vrchat-eac.md)** — how EasyAntiCheat rides Photon
  (event 66) and where the server-side gate sits.

### Binary / wire formats

The canonical **tabular** reference — enum values, struct layouts, byte offsets.
Use these when you need an exact number; use the protocol notes for the *why*.

- **[Formats index](formats/README.md)**
- **[Photon transport](formats/photon-transport.md)** · **[serialization](formats/photon-serialization.md)** · **[messages](formats/photon-messages.md)**
- **[VRChat events](formats/vrchat-events.md)** · **[movement](formats/vrchat-movement.md)**
- **[Unity AssetBundle](formats/unity-assetbundle.md)** — world & avatar download format.

### Capture provenance

The raw evidence the notes are distilled from.

- **[Runtime capture (2026-12-04)](protocol/runtime-capture-2026-12-04.md)**
- **[MITM of the retail client (2026-12-06)](protocol/vrchat-mitm-2026-12-06.md)**
- **[Photon wire reference (2026-12-06)](protocol/photon-wire-reference-2026-12-06.md)**
- **[op231 → op226 flow (2026-12-07)](protocol/captures/op231-op226-flow-2026-12-07.md)**

### EasyAntiCheat engineering

Notes on the EAC gate that blocks live joins, and the donor/emulator approaches
explored against it. This is in-progress engineering, not settled ground truth —
read it as a lab notebook.

- **[Quickstart](EAC_QUICKSTART.md)** · **[Integration](EAC_INTEGRATION.md)** · **[Proxy architecture](EAC_PROXY_ARCHITECTURE.md)**
- **[Implementation summary](EAC_IMPLEMENTATION_SUMMARY.md)** · **[Next steps](EAC_NEXT_STEPS.md)**
- **[Donor on WSL](EAC_DONOR_WSL.md)** · **[Linux host findings](EAC_HOST_LINUX_FINDINGS.md)**

### Client internals

- **[Rendering](rendering.md)** — the render path / backends.
- **[Live test notes](live-test.md)** — running against live infrastructure.
- **[MelonLoader / IL2CPP port](melonloader-il2cpp-port.md)** — booting into VRChat's IL2CPP runtime.

---

## The two biggest open questions

1. **EAC attestation.** The live-join wall is `op226` return code `32752` — a
   server-side EAC gate. Token class is *not* the blocker (a confirmed
   client-derived token reaches `op226` and is still rejected); the gap is a
   completed EAC attestation handshake. See
   [EAC transport](protocol/vrchat-eac.md) and
   [Next steps](EAC_NEXT_STEPS.md).
2. **hwid derivation.** How the client derives its hardware id for attestation
   is only partially captured. See
   [VRChat on Photon](protocol/vrchat-photon.md) §2.2.

---

!!! note "Provenance"
    Captured and verified against VRChat builds around late 2026
    (`2026.4.x`, Unity `6000.0.67f1-DWR`). Values move between builds — when a
    doc disagrees with a newer capture, trust the capture and update the doc,
    keeping the old citation as `HIST-`.
