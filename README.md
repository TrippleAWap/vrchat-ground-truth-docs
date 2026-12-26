# VRChat Ground-Truth Docs

Reverse-engineered, **evidence-tagged** documentation of VRChat's network
protocol, wire formats, and anti-cheat transport. It combines our own packet
captures, MITM of the real client and IL2CPP dumps of recent builds
(`2026.4.x`, Unity `6000.0.67f1-DWR`) with public community research, and says
which is which.

Every fact in the headers carries its source and a status: unmarked means
the cited source states it (a capture, a dump, or third-party docs: check which); `[uncertain] <why>` is inferred;
`TODO <what>` is a known unknown; `[seen:N]` counts the captures it was observed
in; `since`/`through` name the builds that have it. (The notes in
`docs/protocol/` use their older tags: `SPEC-GAP:`, `HIST-`.)

> Not affiliated with or endorsed by VRChat Inc. For interoperability research
> and documentation only.

## How well is it backed?

`[seen:N]` marks facts we observed in N captures; `[uncertain]` and `TODO` mark
what is inferred or unknown. The counts are marks in each header, not
percentages, and some headers also cite a capture by name without a `[seen:N]`
mark (`vrchat-movement.hpp`, for example).

<!-- coverage:begin (tools/coverage.py) -->
| Header | Types | `[seen:N]` | `[uncertain]` | `TODO` |
| --- | ---: | ---: | ---: | ---: |
| `photon-messages.hpp` | 48 | 23 | 15 | 14 |
| `photon-serialization.hpp` | 44 | 0 | 13 | 11 |
| `photon-transport.hpp` | 47 | 3 | 15 | 18 |
| `unity-assetbundle.hpp` | 103 | 0 | 46 | 28 |
| `vrchat-auth.hpp` | 23 | 0 | 16 | 3 |
| `vrchat-eac-module.hpp` | 19 | 21 | 10 | 6 |
| `vrchat-eac.hpp` | 9 | 7 | 5 | 2 |
| `vrchat-events.hpp` | 66 | 6 | 157 | 61 |
| `vrchat-flatbuffers.hpp` | 51 | 0 | 18 | 8 |
| `vrchat-join.hpp` | 16 | 2 | 18 | 8 |
| `vrchat-movement.hpp` | 37 | 0 | 14 | 8 |
| `vrchat-osc.hpp` | 19 | 3 | 13 | 27 |
| `vrchat-pipeline.hpp` | 33 | 0 | 12 | 6 |

REST API: 439 operations. 291 have the function that requests them in the game client's binary, 17 name the capture they were seen in and 15 were listed as observed without a surviving capture record (these groups overlap). The rest come only from the community OpenAPI spec.
<!-- coverage:end -->

Known weak spots: no retail pipeline WebSocket frame has been captured, value
serialization has no captured example, and most FlatBuffers tables
(`vrchat-flatbuffers.hpp`) are known from the client's code, not from traffic.

## Related documentation

These docs describe what is on the wire. For everything else, use:

- [VRChat Creator Docs](https://creators.vrchat.com/) (official): building worlds
  and avatars, Udon and its networking.
- [VRChat OSC docs](https://docs.vrchat.com/docs/osc-overview) (official): setting
  up and using OSC.
- [vrchat.community](https://vrchat.community/) and the
  [OpenAPI spec](https://github.com/vrchatapi/specification): REST API guides and
  SDKs. Our REST headers are generated from that spec, plus every endpoint found
  in the game client.

## Layout

| Path | What it is |
| --- | --- |
| `docs/formats/*.hpp` | **The source of truth.** Plain, compile-checked C++20 headers: every enum, struct, Photon message, VRChat event, state machine, OSC/pipeline channel and REST endpoint, with offsets, encodings, provenance and status beside each field. |
| `web/index.html` | The reference site, generated from the headers: one page per type, endpoint, channel and state machine, with Code (C++, C#, Rust, Go, JS) and Export (C header, ImHex, 010 Editor, Kaitai, OpenAPI, AsyncAPI, Mermaid) tabs. A single file; open it straight from disk. |
| `docs/protocol/` | The research notes, investigation history and dated captures the headers are distilled from (MkDocs, published under `/notes/`). |
| `tools/` | `check_headers.sh` (compile every header), `gen_api.py` (REST API headers from the OpenAPI spec + capture overlay), `site/build.mjs` (the site), `coverage.py` (the evidence table above). See `tools/README.md`. |

## Build and check

```sh
tools/check_headers.sh        # every header compiles, clang++ and g++, -Werror
python tools/gen_api.py       # regenerate the REST API headers (needs pyyaml)
node tools/site/build.mjs     # regenerate web/index.html (needs clang++)
python tools/coverage.py      # refresh the evidence table in this README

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
