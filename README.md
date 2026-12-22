# VRChat Ground-Truth Docs

Reverse-engineered, **capture-verified** documentation of VRChat's network
protocol, wire formats, and anti-cheat transport — distilled from live packet
captures, MITM of the real client, and IL2CPP dumps of recent builds
(`2026.4.x`, Unity `6000.0.67f1-DWR`).

Every fact in the headers carries its source and a status: unmarked means
confirmed by a capture, dump or test vector; `[uncertain] <why>` is inferred;
`TODO <what>` is a known unknown; `[seen:N]` counts the captures it was observed
in; `since`/`through` name the builds that have it. (The notes in
`docs/protocol/` use their older tags: `SPEC-GAP:`, `HIST-`.)

> Not affiliated with or endorsed by VRChat Inc. For interoperability research
> and documentation only.

## Layout

| Path | What it is |
| --- | --- |
| `docs/formats/*.hpp` | **The source of truth.** Plain, compile-checked C++20 headers: every enum, struct, Photon message, VRChat event, state machine, OSC/pipeline channel and REST endpoint, with offsets, encodings, provenance and status beside each field. |
| `web/index.html` | The reference site, generated from the headers: one page per type, endpoint, channel and state machine, with Code (C++, C#, Rust, Go, JS) and Export (C header, ImHex, 010 Editor, Kaitai, OpenAPI, AsyncAPI, Mermaid) tabs. A single file; open it straight from disk. |
| `docs/protocol/` | The research notes, investigation history and dated captures the headers are distilled from (MkDocs, published under `/notes/`). |
| `tools/` | `check_headers.sh` (compile every header), `gen_api.py` (REST API headers from the OpenAPI spec + capture overlay), `site/build.mjs` (the site). See `tools/README.md`. |

## Build and check

```sh
tools/check_headers.sh        # every header compiles, clang++ and g++, -Werror
python tools/gen_api.py       # regenerate the REST API headers (needs pyyaml)
node tools/site/build.mjs     # regenerate web/index.html (needs clang++)

python -m venv .venv
. .venv/bin/activate          # Windows: .venv\Scripts\activate
pip install -r requirements.txt
mkdocs serve                  # the research notes, http://127.0.0.1:8000
```

Pushing to `main`/`master` runs `.github/workflows/docs.yml`: it checks the
headers, checks the generated files are fresh, builds the notes with
`--strict`, and deploys the site to GitHub Pages (site at the root, notes under
`/notes/`). Enable Pages → "GitHub Actions" in the repo settings first.

## Notable finding: the `op226` EAC gate

A Photon `op226` (JoinGame) from a session without a completed EasyAntiCheat
attestation handshake is rejected with return code **`32752`** — a
server-side EAC gate. The auth-token class does not change this (a confirmed
client-derived token reaches `op226` and is still rejected).

## License

[![License: CC BY 4.0](https://img.shields.io/badge/License-CC%20BY%204.0-lightgrey.svg)](https://creativecommons.org/licenses/by/4.0/)

Licensed under [Creative Commons Attribution 4.0 International](LICENSE)
(`CC-BY-4.0`) — share and adapt freely, including commercially, with
attribution. See [`NOTICE`](NOTICE) for attribution details and the
trademark / no-affiliation disclaimer.
