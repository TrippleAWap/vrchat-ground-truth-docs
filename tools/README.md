# tools

## C++ API headers and site data (`gen_api.py`)

`gen_api.py` turns the same spec into the plain C++ headers under
`docs/formats/` and the HTTP pages of the docs site:

- `docs/formats/vrchat-api.hpp`: index, includes the headers below in order
- `docs/formats/vrchat-api/schemas.hpp`: every `components/schemas` entry
- `docs/formats/vrchat-api/<tag>.hpp`: per operation, the method, URL, auth,
  headers and parameters as comments, a request struct and a response
  `std::variant` by status code
- `build/site/http-pages.js`: `HTTP_PAGES` / `HTTP_GROUPS` for the site
  template (one `http` page per operation, key `api-<operationId>`)

Capture-confirmed facts (evidence, observed headers and status codes, places
where a capture disagrees with the spec) live in `api_overlay.yaml`, keyed by
`operationId`. The generator merges them in and warns about overlay entries that
name a parameter, body key or status the spec lacks. Requests found in the game
client's binary live in `client_endpoints.yaml`: they add a `Client:` line to the
operation they match, or become an operation in `vrchat-api/client.hpp`. The response
body each of those client-only operations parses into lives in `client_responses.yaml`
(models and per-endpoint response), which `trace_client_responses.py` writes from an
IL2CPP C# dump: `VRC_DECOMP_SRC=<dump>/src python tools/trace_client_responses.py`. It
reads the success callback of each endpoint's send function to find the `ApiModel`, whose
`[ApiField]` members are the response keys. Edit these inputs (or the tracer), never the
generated files. To regenerate and check:

```sh
pip install pyyaml
python tools/gen_api.py                       # reads docs/openapi.yaml + the two yaml files here
printf '#include "vrchat-api.hpp"\n' | clang++ -std=c++20 -fsyntax-only -Wall -Wextra -Wpedantic -Werror -I docs/formats -x c++ -
tools/check_headers.sh
```

The output is deterministic, so a spec update shows up as a plain diff.

## Docs site (`site/build.mjs`)

`site/build.mjs` renders every header in `docs/formats/` into one self-contained
page, `web/index.html`, from the template `site/template.html` (the re-format-docs
site template, adapted only to link each page to its header line on GitHub). It
reads the headers through clang's JSON AST (`clang++ -Xclang -ast-dump=json`;
set `CLANGXX` to use another clang++ binary) plus the comments beside each
declaration, and merges `build/site/http-pages.js` from `gen_api.py` for the REST
API. Node only, no npm packages. The output is deterministic and committed; CI
fails when it is stale, and publishes it as the site root with the MkDocs research
notes under `/notes/`.

```sh
python tools/gen_api.py           # API headers + build/site/http-pages.js
node tools/site/build.mjs         # -> web/index.html
git diff --exit-code -- docs/formats web
```

Change a header (or `gen_api.py` and its yaml inputs), never `web/index.html`.
Examples come only from real bytes: `std::bit_cast` arrays in a header's
`*_examples` namespace. State-machine pages come from the `constexpr` transition
tables in `vrchat-join.hpp` and `vrchat-eac.hpp` (and the Photon connection and
datagram cipher tables in `photon-transport.hpp`). A member whose encoding the
site cannot model is shown as raw bytes with its header comment, and the page lead
says so.

To check the site the way the re-format-docs skill does (needs the skill's scripts;
npm packages only for the export check):

```sh
node <skill>/scripts/site-check.mjs web/index.html <out>      # data, routes, generated code
node <mockup-sheet>/scripts/shoot.mjs <out>                   # screenshot every route
node <skill>/scripts/export-check.mjs <out> --tools <npm-dir> # Kaitai, OpenAPI, AsyncAPI, curl
```

then compile `<out>/code` (C++ with clang++ and g++, C with clang, `dotnet build`,
`cargo check`, `go vet` / `go build` / `gofmt -l`, `node --check`).

## Evidence table (`coverage.py`)

`python tools/coverage.py` counts the types and the `[seen:N]`, `[uncertain]` and
`TODO` marks in each header, plus how many REST operations have capture evidence, and
rewrites the table in the root `README.md`. Run it after changing a header; CI runs it
with `--check` and fails when the table is stale.
