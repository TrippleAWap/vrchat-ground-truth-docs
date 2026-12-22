# tools

`gen_api_reference.py` regenerates the `docs/api/` REST reference from the
community VRChat OpenAPI spec (`vrchatapi/specification`, MIT). The generated
pages are committed, so you only need this to refresh them against a newer
spec release.

```sh
pip install pyyaml
curl -LO https://vrchatapi.github.io/specification/openapi.yaml
python gen_api_reference.py openapi.yaml ../docs/api
```

Endpoints whose `operationId` is in the script's `CONFIRMED` set are badged
**✅ capture-confirmed** (we observed them on the wire); everything else is
rendered straight from the spec.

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
name a parameter, body key or status the spec lacks. Edit the spec or the overlay,
never the generated files. To regenerate and check:

```sh
pip install pyyaml
python tools/gen_api.py                       # reads docs/openapi.yaml + tools/api_overlay.yaml
printf '#include "vrchat-api.hpp"\n' | clang++ -std=c++20 -fsyntax-only -Wall -Wextra -Wpedantic -Werror -I docs/formats -x c++ -
tools/check_headers.sh
```

The output is deterministic, so a spec update shows up as a plain diff.
