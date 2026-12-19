---
hide:
  - navigation
---

# VRChat Ground-Truth Docs

Reverse-engineered, **capture-verified** documentation of how VRChat talks to its
servers: the REST API, the Photon realtime protocol, and the byte-level wire
formats underneath — distilled from live packet captures, HTTPS MITM of the
retail client, and IL2CPP dumps of recent builds.

Not affiliated with or endorsed by VRChat Inc.

<div class="grid cards" markdown>

-   :material-api:{ .lg .middle } **REST API**

    ---

    All 336 endpoints and 791 schemas, plus an interactive reference with
    example requests and responses.

    [:octicons-arrow-right-24: Browse the API](api/index.md) ·
    [Interactive](api/interactive.md)

-   :material-access-point-network:{ .lg .middle } **Realtime (Photon)**

    ---

    The join sequence end to end, every operation / event / return code, and
    what each VRChat event carries.

    [:octicons-arrow-right-24: Start with the join sequence](protocol/vrchat-join-sequence.md)

-   :material-file-table-box-outline:{ .lg .middle } **Wire formats**

    ---

    Exact byte layouts: Photon framing, value encoding, messages, VRChat event
    payloads, movement packing, Unity AssetBundles.

    [:octicons-arrow-right-24: Format tables](formats/README.md)

-   :material-magnify-scan:{ .lg .middle } **Captures**

    ---

    The raw evidence the docs are distilled from — runtime captures, the retail
    MITM, and decoded Photon flows.

    [:octicons-arrow-right-24: Capture provenance](protocol/runtime-capture-2026-12-04.md)

</div>

## Where to start

1. **[Join sequence](protocol/vrchat-join-sequence.md)** — launch → in-world,
   end to end: REST auth → travel token → NameServer `op231` → Master `op226`
   matchmaking → GameServer join → in-world loop.
2. **[Login & join flow](protocol/vrchat-api.md)** — the REST side of joining:
   auth, instances, `/travel`, and the tokens Photon expects.
3. **[Codes reference](protocol/photon-codes-reference.md)** — one lookup sheet
   for every operation, parameter, event, return code and property key.
4. **[Events](protocol/photon-deep-events.md)** — byte-level layout of every
   VRChat event, with decoded frames where captured.

Need an exact number? Go to the **[wire formats](formats/README.md)** tables.
Want the *why*? Read the realtime pages.

## Status tags

Every non-obvious claim carries a source and a status:

| Tag | Meaning |
| --- | --- |
| *(untagged / `confirmed`)* | Observed directly in a capture, MITM, or dump. |
| `[uncertain]` | Inferred or partially observed; plausible but not nailed down. |
| `SPEC-GAP:` | Known unknown — not captured yet. |
| `HIST-` | Historical note from an older build or source, kept for context. |

!!! note "Build"
    Verified against VRChat builds from late 2026 (`2026.4.x`, Unity
    `6000.0.67f1-DWR`). Values move between builds — when a page disagrees with a
    newer capture, trust the capture.
