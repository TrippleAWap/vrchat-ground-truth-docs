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
