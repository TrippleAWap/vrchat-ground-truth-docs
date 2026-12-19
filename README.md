# VRChat Ground-Truth Docs

Reverse-engineered, **capture-verified** documentation of VRChat's network
protocol, wire formats, and anti-cheat transport — distilled from live packet
captures, MITM of the real client, and IL2CPP dumps of recent builds
(`2026.4.x`, Unity `6000.0.67f1-DWR`).

Every non-obvious claim carries a source and a status tag. If a fact is
untagged it was seen on the wire; `[uncertain]` is inferred, `SPEC-GAP:` is a
known unknown, `HIST-` is an older-build note.

> Not affiliated with or endorsed by VRChat Inc. For interoperability research
> and documentation only.

## Read online

The docs build into a searchable [MkDocs Material](https://squidfunk.github.io/mkdocs-material/)
site. Start at **`docs/index.md`**, or build the site locally:

```sh
python -m venv .venv
. .venv/bin/activate        # Windows: .venv\Scripts\activate
pip install -r requirements.txt
mkdocs serve                # live preview at http://127.0.0.1:8000
mkdocs build                # static site into ./site
```

To publish to GitHub Pages, push to `main`/`master` — the workflow in
`.github/workflows/docs.yml` builds with `--strict` and deploys. Enable
Pages → "GitHub Actions" in the repo settings first.

## What's inside

| Section | What it covers |
| --- | --- |
| **Protocol** | VRChat on Photon, the REST API, auth-token classes, movement/avatars, OSC, EAC transport, and the full join state machine. |
| **Binary formats** | Canonical tabular reference — Photon transport/serialization/messages, VRChat events, movement, Unity AssetBundle. |
| **Capture provenance** | The raw runtime captures, MITM, and wire references the notes are distilled from. |
| **EasyAntiCheat** | In-progress engineering notes on the `op226` / `32752` EAC gate and the donor/emulator approaches explored against it. |
| **Client internals** | Rendering path, live-test notes, the MelonLoader / IL2CPP port. |

## The headline finding

Live joins are blocked at Photon `op226` return code **`32752`** — a
server-side EasyAntiCheat gate. The auth-token class is *not* the blocker (a
confirmed client-derived token reaches `op226` and is still rejected); the gap
is a completed EAC attestation handshake.

## License

[![License: CC BY 4.0](https://img.shields.io/badge/License-CC%20BY%204.0-lightgrey.svg)](https://creativecommons.org/licenses/by/4.0/)

Licensed under [Creative Commons Attribution 4.0 International](LICENSE)
(`CC-BY-4.0`) — share and adapt freely, including commercially, with
attribution. See [`NOTICE`](NOTICE) for attribution details and the
trademark / no-affiliation disclaimer.
