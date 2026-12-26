# AGENTS.md

Guide for coding agents working in this repo: where the data is, how to find a
fact quickly, and how to change it without breaking the checks.

This repo is reverse-engineered documentation of VRChat's network protocols
(REST API, Photon realtime, pipeline WebSocket, OSC, EAC transport) and Unity
asset bundles. There is no application code. The data is a set of C++ headers.

## Where things are

| Path | What it is | Edit it? |
| --- | --- | --- |
| `docs/formats/*.hpp` | **Source of truth.** Every enum, struct, message, event, channel, state machine and endpoint, as plain C++20. | Yes (except the generated API headers) |
| `docs/formats/vrchat-api.hpp`, `docs/formats/vrchat-api/*.hpp` | REST API headers, generated from `docs/openapi.yaml` + `tools/api_overlay.yaml` + `tools/client_endpoints.yaml` + `tools/client_responses.yaml`. | No: edit an input or the generator, then regenerate |
| `docs/protocol/*.md`, `docs/protocol/captures/` | Research notes, investigation history and dated captures that the headers cite. MkDocs site, published under `/notes/`. | Only to add new research; facts still go into a header |
| `web/index.html` | The reference site, generated from the headers. One file, about 8,000 routes. | No: regenerate |
| `tools/` | `check_headers.sh`, `gen_api.py`, `api_overlay.yaml`, `client_endpoints.yaml`, `site/` (site generator and template). | Yes |
| `docs/openapi.yaml` | Community VRChat OpenAPI spec (vrchatapi/specification, MIT). Third-party input. | Only to update to a newer spec |

When a header and a note disagree, the header is meant to be right. If it
isn't, fix the header and cite the new source.

## Headers by layer

| Header | Namespace | Covers |
| --- | --- | --- |
| `photon-transport.hpp` | `photon_transport` | eNet-style UDP: datagrams, commands, fragmentation, Init, CRC, encryption envelopes |
| `photon-serialization.hpp` | `photon_ser` | Protocol16 / Protocol18 value encoding, type codes, custom types |
| `photon-messages.hpp` | `photon_msg` | Operation request/response/event bodies, every Photon code enum, per-operation parameter sets |
| `vrchat-movement.hpp` | `vrc_movement` | Movement and IK (event 12), headers of the serializer events, packed pose structs |
| `vrchat-flatbuffers.hpp` | `vrc_fb` | VRChat's 8-bit and 32-bit FlatBuffers schemas: object state, Udon values, PhysBones, player data, world state |
| `vrchat-events.hpp` | `vrc_events` | VRChat event codes (`VrcEventCode`) and payloads, moderation, player and room properties |
| `vrchat-eac.hpp` | `vrc_eac` | EasyAntiCheat messages carried over Photon (event 66) and the EAC session state machine |
| `vrchat-eac-module.hpp` | `vrc_eac_module` | EAC client internals (desktop): the `.eac` module container, the decrypted module and its dispatch VM, AES-256-GCM message crypto, the EOS SDK AntiCheat API and `ProtectMessage` envelope, and the kernel driver's process protection. Standalone (includes no other repo header) |
| `vrchat-join.hpp` | `vrc_join` | State machines: Photon connection, datagram cipher, the whole join (`kJoinTransitions`), the join-failure table |
| `vrchat-auth.hpp` | `vrc_auth` | Pre-join login and per-platform token attestation (`kPlatformProfiles`, `kAuthTransitions`): Steam/EAC-EOS (desktop), Apple App Attest (iOS), Oculus device integrity (Quest), Google Play Integrity (Android) |
| `vrchat-osc.hpp` | `vrc_osc` | OSC wire format, addresses, avatar OSC config, OSCQuery |
| `vrchat-pipeline.hpp` | `vrc_pipeline` | Pipeline WebSocket (`wss://pipeline.vrchat.cloud`): message types and content shapes |
| `unity-assetbundle.hpp` | `unityfs` | UnityFS, SerializedFile, TypeTree, asset classes, VRChat avatar and scene components |
| `vrchat-api.hpp` (+ `vrchat-api/<tag>.hpp`, `schemas.hpp`) | `vrc_api` | REST: the 336 operations and 791 schemas of the spec, plus 103 operations only the client shows (`vrchat-api/client.hpp`) |

Higher layers `#include` lower ones and never redefine their types:
`photon-messages` includes `photon-transport`; `vrchat-events` includes
`vrchat-flatbuffers`, which includes `vrchat-movement`; `vrchat-eac` and `vrchat-join` include the Photon/VRChat
headers they use.

## Finding a fact

The headers are large (300 to 1,500 lines; `vrchat-api/schemas.hpp` is about
8,000). Search them; don't read whole files.

```sh
rg -n '^enum class ' docs/formats                        # every enum
rg -n '^(struct|union) ' docs/formats                    # every struct
rg -n 'enum class VrcEventCode' -A60 docs/formats/vrchat-events.hpp   # an enum's values
rg -n '^struct CmdAck ' -A12 docs/formats/photon-transport.hpp        # a struct's fields
rg -n '= 226,' docs/formats                              # which enums have the value 226
rg -n '^// getWorld:' -A30 docs/formats/vrchat-api/      # a REST operation by operationId
rg -n '^// (GET|POST|PUT|PATCH|DELETE) .*/worlds/' docs/formats/vrchat-api/   # operations by path
rg -n '^// Client: ' -A3 docs/formats/vrchat-api/        # which client function sends a request, and its keys
rg -n 'key 245' docs/formats                             # a Photon parameter / dictionary key
rg -n 'TODO|\[uncertain\]' docs/formats/vrchat-events.hpp   # open questions in one layer
```

Each header starts with the same comment block, so read its first ~30 lines
first: `Format:` (what it is), `Covers:` (versions and what's out of scope),
`Order:` (byte order and string rules), `Sources:`, then `Notes:` and `TODO:`
(open questions), then `History:` (dated layout/meaning changes).

## Reading a header

- **Fixed-size structs** are `#pragma pack(push, 1)`. Every member's comment
  starts with its hex offset (`// 0x0C`), and `static_assert`s pin size and
  offsets. Members hold raw wire bytes: a member marked `BE` must be
  byte-swapped after reading.
- **Variable-size structs** hold decoded values in wire order
  (`std::vector`, `std::string`, `std::optional`, `std::variant`). The comment
  says how the member is stored: `u8 count, then count x Item`,
  `varint (LEB128, unsigned, max 5 bytes)`, `only if ...`, `since ...`.
- **Keyed payloads** (Photon hashtables and dictionaries, operation parameters,
  JSON) start each member comment with `key <k>`, `param <p>` or `"json_key"`.
- **Provenance** is on the line above each type: a note and section
  (`docs/protocol/vrchat-photon.md §6.13`), a capture, or the spec URL.
- **Status** is in the field's comment. Unmarked means the cited source states
  it. That source may be third-party (most REST operations and the whole pipeline
  channel are), so check the provenance line. Otherwise:
  - `[uncertain] <why>`: inferred, or sources disagree (both values are given);
  - `TODO <what>`: unknown;
  - `[seen:N]`: observed in N captures;
  - `NOT <idea>: <how>`: a ruled-out hypothesis;
  - `since` / `through`: the builds that have it.

  Treat `[uncertain]` and `TODO` as unverified.
- **Historical layouts** keep the base name for the current layout and use
  `<Name>V1` for the old one (`through HIST-2021`).
- **Examples** are real captured bytes only, as a comment after the namespace.
  Fixed structs with examples also have `std::bit_cast` checks inside the
  namespace.

The notes in `docs/protocol/` use older tags: `SPEC-GAP:` means `TODO`, and
`HIST-` is a historical note.

## Changing the data

Follow the re-format-docs conventions already used in the headers. The short
version:

1. Put a new fact in the header for its layer, with its source on the line
   above the type and its status in the comment. Never invent values, offsets,
   RVAs or example bytes; write `TODO` and say what's missing.
2. Fixed structs: give every member an offset comment and a `static_assert`.
   Use only fixed-width types (`std::uint32_t`, `float`, ...). Don't use `int`,
   `bool`, `size_t` or pointers; booleans are `std::uint8_t // bool`.
3. Add a dated `History:` line when a layout or meaning changes.
4. REST API: put capture facts in `tools/api_overlay.yaml` (keyed by
   `operationId`) and requests found in a client binary in
   `tools/client_endpoints.yaml`, then run `python tools/gen_api.py`. Never hand-edit
   `docs/formats/vrchat-api*`. The response models of the client-only endpoints live
   in `tools/client_responses.yaml`, written by `tools/trace_client_responses.py` from
   an IL2CPP C# dump (`VRC_DECOMP_SRC=<dump>/src python tools/trace_client_responses.py`);
   that file is generated too, so change the tracer, not it.
5. Never commit secrets or personal data: no tokens, cookies, hardware ids,
   `usr_` ids, names or private IPs. Use the existing placeholders
   (`authcookie_00000000`, `usr_00000000-...`, `REDACTED_HWID`).
6. Regenerate the site and run the checks (below), then commit the headers and
   `web/index.html` together.

## Checks

```sh
tools/check_headers.sh       # every header compiles, alone and together (clang++ and g++, -Werror)
python tools/gen_api.py      # regenerate the REST API headers (needs pyyaml); must leave no diff unless intended
node tools/site/build.mjs    # regenerate web/index.html (needs clang++; set CLANGXX to choose one)
python tools/coverage.py     # refresh the evidence table in README.md (CI fails when it is stale)
mkdocs build --strict        # the notes site (pip install -r requirements.txt)
```

`tools/README.md` lists the full site checks (route loading, compiling the
generated C#/Rust/Go/JS code, export validation).

CI (`.github/workflows/docs.yml`) runs the header check, fails if the generated
API headers are stale, builds the notes, and deploys the site to GitHub Pages
on every push to `main`.

## Commits

`<area>: <Imperative summary>`, for example
`docs/formats: Add the OSC header` or `tools/site: Generate the reference site
from the headers`. Keep one change per commit.
