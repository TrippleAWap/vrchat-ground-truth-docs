# Renderer screenshots

Produced offscreen (1280x720, 4x MSAA) by the wgpu backend (`crates/render-wgpu`) of the
backend-agnostic renderer core (`crates/openvrc-render`).
Unity shaders are not executed; everything is drawn with the crate's substitute lit shader.

## `test-scene.png`

The built-in procedural scene (`openvrc_render::test_scene`): textured ground, solid cubes, a
checker cube (missing texture), a cutout cube, a blended glass panel, the capsule "player" and
two `PlayerMarker` capsules. No external assets.

```
cargo run -p render-wgpu --example wgpu-screenshot -- --out docs/screenshots/test-scene.png
```

## `sample-bundle.png`

A public UnityFS AssetBundle rendered through `unity-assets` -> `openvrc-render` -> `render-wgpu`.

- Source: <https://github.com/FiaDot/Unity5AssetBundleDemo>, file
  `Assets/StreamingAssets/WIN/resource_asset` (87,441 bytes, UnityFS format 6, Unity 5.4.2p4,
  SHA-256 `faf0b5fea3d5182bb8321a2f2935396f997b5ef0b300b28f90d13952545e84ea`).
- License: MIT, "Copyright (c) 2017 LEE GUNHO" (the repository's `LICENSE`). The repository does
  not say where its brick `texture.jpeg` originally came from; only the repository-level MIT
  grant is known.
- The bundle itself is **not** in this repository. It was downloaded to a temporary directory
  outside the repo for the render and must not be committed.
- Content: one `Cube` prefab (GameObject, Transform, MeshFilter, MeshRenderer), one Material and
  one Texture2D. The MeshFilter points at Unity's built-in cube in `unity default resources`,
  which is never shipped inside bundles, so the geometry in the picture is the renderer's own
  stand-in cube (`openvrc_render::primitives::unity_builtin`); the transform, material
  parameters (UV tiling) and the texture pixels come from the bundle.

```
cargo run -p render-wgpu --example wgpu-screenshot -- --out docs/screenshots/sample-bundle.png \
    --bundle <path>/resource_asset --camera 0.4,1.0,-4.6,-5,-12
```

`--camera` is `x,y,z,yaw,pitch`: Unity-space eye position, heading in degrees clockwise from +Z,
elevation in degrees (positive looks up).

## `backend-vulkan.png`, `backend-dx12.png`, `backend-dx11.png`

The test scene at 1280x720 from each native backend. Each was rendered by its crate's own
`screenshot` example, built in a private `CARGO_TARGET_DIR` because the examples of all backend
crates share the names `screenshot` and `viewer`. They are otherwise the same command as the
wgpu one above. The CLI has a single shared entry point that avoids the clash:

```
cargo run --release -p openvrc -- screenshot --renderer vulkan --out docs/screenshots/backend-vulkan.png
```

## `backends-compare.png`

Every engine built into the CLI, side by side, at 640x360 per tile. The labels are drawn with
the bitmap font in `crates/render-bench`, and the detail line is the adapter each backend
reported. An engine that does not open on the machine gets a grey "NOT AVAILABLE" tile.

```
cargo run --release -p openvrc -- --renderer all screenshot --out docs/screenshots/backends-compare.png --size 640x360
```

## `join-render-synthetic.png`

The `join --render` path end to end, offline. The real session stack joins the
`openvrc-testkit` fake Photon cluster, and the fake Web API serves a world record whose PC
package points at `crates/openvrc/tests/fixtures/synthetic-world.vrcw`, a bundle built from
scratch with no third-party content. The bundle is downloaded and cached, converted, and drawn
with the `auto` engine (Direct3D 12 here). The fake host player appears as the teal marker
next to the red cube.

```
OPENVRC_E2E_RENDER_OUT=docs/screenshots/join-render-synthetic.png \
    cargo test -p openvrc join_render_downloads
```

## Cross-backend reference image

`crates/openvrc-render/tests/reference/test-scene-640.png` is the same scene at 640x360 from the
wgpu backend. Every backend's tests render it via `openvrc_render::reference::check_reference`
and compare with a per-channel tolerance and a maximum ratio of differing pixels (MSAA edges and
filtering differ between APIs). Regenerate it with wgpu only:

```
OPENVRC_UPDATE_REFERENCE=1 cargo test -p render-wgpu --test reference
```
