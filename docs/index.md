---
hide:
  - navigation
---

# VRChat Ground-Truth Docs: research notes

These are the research notes, investigation history and dated captures behind the
VRChat Ground-Truth Docs: how VRChat talks to its servers (the REST API, the Photon
realtime protocol, the pipeline WebSocket, OSC) and the byte-level formats underneath,
distilled from live packet captures, HTTPS MITM of the retail client, and IL2CPP dumps
of recent builds.

Not affiliated with or endorsed by VRChat Inc.

!!! tip "Looking for an exact layout, code or endpoint?"
    Use the <a href="../">reference site</a>. It is generated from the C++ headers in
    `docs/formats/`, which are the source of truth: every enum, struct, endpoint, channel
    and state machine, with offsets, encodings, provenance and status beside each field,
    and code in C++, C#, Rust, Go and JS. When a note here disagrees with a header, the
    header is meant to be right.

## Where to start

1. **[Join sequence](protocol/vrchat-join-sequence.md)**: launch to in-world,
   end to end: REST auth, travel token, NameServer `op231`, Master `op226`
   matchmaking, GameServer join, in-world loop.
2. **[Login & join flow](protocol/vrchat-api.md)**: the REST side of joining:
   auth, instances, `/travel`, and the tokens Photon expects.
3. **[Codes reference](protocol/photon-codes-reference.md)**: one lookup sheet
   for every operation, parameter, event, return code and property key.
4. **[Events](protocol/photon-deep-events.md)**: byte-level notes on every
   VRChat event, with decoded frames where captured.
5. **[Avatars & worlds](content/avatar-rendering.md)**: what the client does
   after the download: rendering, animation, PhysBones, Udon, voice and the
   [desktop vs iOS differences](content/desktop-differences.md).
6. **[Local client](client/local-files.md)**: the log, caches, `config.json`,
   launch options and `vrchat://` links on disk.

## Status tags in the notes

The notes predate the headers and use their own tags. The headers translate them:

| Note tag | Meaning | In the headers |
| --- | --- | --- |
| *(untagged / `confirmed`)* | Observed directly in a capture, MITM, or dump. | unmarked, with provenance; `[seen:N]` |
| `[uncertain]` | Inferred or partially observed. | `[uncertain] <why>` |
| `SPEC-GAP:` | Known unknown, not captured yet. | `TODO <what is missing>` |
| `HIST-` | Historical note from an older build or source. | `through HIST-2021`, `<Name>V1` types |

!!! note "Build"
    Verified against VRChat builds from late 2026 (`2026.4.x`, Unity
    `6000.0.67f1-DWR`). Behaviour read from machine code (`[disasm 2026.4.1]`)
    comes from the iOS client; the Windows desktop client can differ, see
    [Desktop vs iOS differences](content/desktop-differences.md). Values move
    between builds: when a note disagrees with a newer capture, trust the capture.
