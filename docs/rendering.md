# Rendering

OpenVRC ships several render engines that the user can choose between: native **Vulkan**,
**Direct3D 12** and **Direct3D 11**, plus **wgpu** as a portable fallback. They all draw the
same picture from the same data, because everything except the graphics-API calls lives in
one shared core.

```
unity-assets ──► openvrc-render (core) ──► GpuSceneDesc + the one WGSL shader
                     │                          │
                     │          ┌───────────────┼───────────────┬───────────────┐
                     │          ▼               ▼               ▼               ▼
                     │     render-dx12     render-vulkan    render-dx11     render-wgpu
                     │    (naga→HLSL 5.1, (naga→SPIR-V,    (naga→HLSL 5.0, (WGSL as is)
                     │     D3DCompile)     ash)             D3DCompile)
                     ▼
              BackendRegistry ◄── openvrc CLI registers the engines it was built with
                     │            (cargo features), picks one: --renderer / config / auto
                     ▼
        view · screenshot · bench (render-bench) · join --render
```

## Crates

| Crate | Role |
|---|---|
| `openvrc-render` | Backend-agnostic core: bundle → `RenderScene` → `GpuSceneDesc`, the WGSL shader and GPU contract (`layout`), the `RenderBackend` trait, `BackendKind`, `BackendRegistry` (`create`, `create_with_fallback`), the winit viewer (`viewer`, with `LiveView` for marker updates and close requests from other threads), conformance checks and the cross-backend reference image |
| `render-vulkan` | ash 0.38, gpu-allocator, 4x MSAA, SPIR-V from naga at backend creation, validation layer in debug builds when installed |
| `render-dx12` | `windows` 0.62, HLSL SM 5.1 from naga compiled with `d3dcompiler_47`, debug layer when installed, WARP fallback |
| `render-dx11` | `windows` 0.62, HLSL SM 5.0 (4.x on feature level 10), debug layer when installed, WARP fallback |
| `render-wgpu` | wgpu 30, the core's WGSL as is |
| `render-bench` | Benchmark workloads (test scene, many-draw stress scene), percentile statistics, Markdown table, labelled comparison sheets (5x7 bitmap font) |
| `openvrc` | CLI: engine selection (`src/render.rs`), `view`, `screenshot`, `bench`, `renderers`, `join --render` |

There are no external shader toolchains. naga is pure Rust, and `d3dcompiler_47.dll` ships
with Windows.

## Choosing an engine

`--renderer <auto|vulkan|dx12|dx11|wgpu>` (global flag), then the `OPENVRC_RENDERER`
environment variable, then `[render] renderer` in the config, else `auto`.

- **auto** tries `dx12`, `vulkan`, `dx11`, `wgpu` on Windows, and `vulkan`, `wgpu` elsewhere
  (`BackendKind::auto_order`), and prefers hardware over that order: every engine is first
  tried on hardware adapters only, and only when none of them opens is the list tried again
  with software adapters (WARP / Microsoft Basic Render Driver, lavapipe, SwiftShader)
  allowed. A hardware Direct3D 11 device therefore wins over Direct3D 12 on WARP. Each
  backend refuses software adapters when `BackendOptions::allow_software` is off (checked by
  the `hardware_only_open_never_returns_a_software_adapter` conformance test of every
  backend). Failures of the final pass are logged as warnings.
- **An explicit engine** that is compiled in but fails to open (no adapter, device error) falls
  back to the remaining engines in auto order (hardware first, as above), with a warning, for
  `view`, `screenshot` and `join --render` (`BackendRegistry::create_with_fallback`). The
  explicit engine itself is opened as asked, software adapter included when allowed.
- **What actually opened** is what gets reported: the viewer records it in
  `LiveView::opened()` (`OpenedRenderer`: kind, name, adapter), the window title shows it, and
  `join --render` in window mode puts it in `RenderReport::renderer`, not the requested engine.
- **`bench` and `screenshot --renderer all`** never switch engines. An engine that does not
  open is reported as unavailable, or drawn as a grey placeholder tile.
- **An engine that is not compiled in** is an error (`Unsupported`), never a silent fallback.

Each engine is a cargo feature of `openvrc` (`vulkan`, `dx12`, `dx11`, `wgpu`), and all of
them are on by default. `render-dx12` and `render-dx11` are Windows-only target dependencies,
so on other targets those features compile to nothing.

```sh
openvrc renderers                       # what is built in and what opens here
openvrc view --renderer vulkan          # test scene in a window
openvrc view --bundle world.vrcw        # a bundle, auto engine
openvrc screenshot --renderer dx11 --out shot.png
openvrc --renderer all screenshot --out docs/screenshots/backends-compare.png --size 640x360
openvrc bench                           # every engine, both workloads, 600 frames at 1080p
```

## Side by side

`docs/screenshots/backends-compare.png`, produced by the command above:

![All engines side by side](screenshots/backends-compare.png)

Per-engine images at 1280x720 are `backend-vulkan.png`, `backend-dx12.png`,
`backend-dx11.png` and `test-scene.png` (wgpu). Every backend's tests compare the 640x360
reference (`crates/openvrc-render/tests/reference/test-scene-640.png`) within a per-channel
tolerance. The backend reports give these pixel differences:

- Vulkan: 0 of 230,400 pixels differ (byte-identical to wgpu at 1280x720).
- Direct3D 12: 113 differ.
- Direct3D 11: 128 differ.

## Benchmark

`openvrc bench` renders each workload offscreen. It renders 30 unmeasured warm-up frames,
which create pipelines and settle clocks, then measures 600 frames.

- **Workloads.** `test-scene` is the built-in scene: 10 draws, 1,682 triangles, two markers.
  `stress-5k` is the same scene plus 5,000 cubes, each its own instance and draw call: 5,010
  draws and 61,682 triangles.
- **frame ms** is the wall-clock time of one `render()` call to an offscreen target. It covers
  recording, submitting, waiting for the GPU and reading the 1920x1080 RGBA8 image back to
  the CPU. The readback (about 8 MB per frame) dominates this number, so it measures
  offscreen throughput, not presentation frame time.
- **CPU submit** is the backend's own `FrameStats::cpu_submit_ms`: recording and submitting
  only, without readback waits.
- **GPU** is the timestamp-query time where the backend measures it (Vulkan, Direct3D 12).
  For Vulkan it includes the readback copy. Direct3D 11 and wgpu do not measure it (`n/a`).
- **draws** is the number of draw calls issued per frame.

### Results

- **Machine:** NVIDIA GeForce GTX 1650 (driver 595.79), AMD Ryzen 5 2500X, Windows 11 Home
  10.0.26200.
- **Adapters reported:** Direct3D 12 hardware; Vulkan 1.4.329, discrete GPU; Direct3D 11,
  feature level 11_1, hardware; wgpu on its Vulkan backend.
- **Build:** release, validation layers off.
- **Command:** `openvrc bench --renderer all --frames 600 --size 1920x1080`.

The desktop was not idle: other work was running, and the CPU showed about 70% load just
before run 1. Two back-to-back runs are recorded to show how much the numbers vary.

**Run 1**

| renderer | workload | size | frames | avg ms | p50 ms | p99 ms | fps (avg) | CPU submit avg / p50 ms | GPU avg ms | draws | triangles | first frame ms |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| dx12 | test-scene | 1920x1080 | 600 | 26.77 | 22.28 | 77.40 | 37 | 1.606 / 0.415 | 5.53 | 10 | 1682 | 128.4 |
| dx12 | stress-5k | 1920x1080 | 600 | 19.78 | 18.15 | 45.29 | 51 | 1.781 / 0.688 | 5.98 | 5010 | 61682 | 26.9 |
| vulkan | test-scene | 1920x1080 | 600 | 14.39 | 11.83 | 49.51 | 70 | 0.504 / 0.210 | 5.51 | 10 | 1682 | 142.9 |
| vulkan | stress-5k | 1920x1080 | 600 | 13.71 | 12.38 | 30.58 | 73 | 0.972 / 0.579 | 6.04 | 5010 | 61682 | 10.4 |
| dx11 | test-scene | 1920x1080 | 600 | 14.61 | 12.53 | 40.21 | 68 | 0.934 / 0.361 | n/a | 10 | 1682 | 49.8 |
| dx11 | stress-5k | 1920x1080 | 600 | 12.54 | 11.94 | 21.10 | 80 | 0.854 / 0.482 | n/a | 5010 | 61682 | 12.6 |
| wgpu | test-scene | 1920x1080 | 600 | 13.00 | 11.49 | 29.32 | 77 | 0.670 / 0.412 | n/a | 10 | 1682 | 101.2 |
| wgpu | stress-5k | 1920x1080 | 600 | 12.49 | 12.05 | 20.37 | 80 | 1.876 / 1.688 | n/a | 5010 | 61682 | 13.4 |

**Run 2** (immediately after)

| renderer | workload | size | frames | avg ms | p50 ms | p99 ms | fps (avg) | CPU submit avg / p50 ms | GPU avg ms | draws | triangles | first frame ms |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| dx12 | test-scene | 1920x1080 | 600 | 9.89 | 9.77 | 12.31 | 101 | 0.480 / 0.454 | 5.53 | 10 | 1682 | 20.1 |
| dx12 | stress-5k | 1920x1080 | 600 | 10.97 | 10.71 | 15.07 | 91 | 0.770 / 0.697 | 6.01 | 5010 | 61682 | 10.9 |
| vulkan | test-scene | 1920x1080 | 600 | 9.46 | 9.20 | 12.76 | 106 | 0.269 / 0.226 | 5.55 | 10 | 1682 | 18.6 |
| vulkan | stress-5k | 1920x1080 | 600 | 11.23 | 10.26 | 23.16 | 89 | 0.764 / 0.574 | 6.06 | 5010 | 61682 | 10.6 |
| dx11 | test-scene | 1920x1080 | 600 | 10.71 | 9.99 | 19.25 | 93 | 0.518 / 0.365 | n/a | 10 | 1682 | 27.0 |
| dx11 | stress-5k | 1920x1080 | 600 | 10.53 | 10.26 | 14.33 | 95 | 0.545 / 0.441 | n/a | 5010 | 61682 | 11.2 |
| wgpu | test-scene | 1920x1080 | 600 | 10.92 | 10.34 | 17.19 | 92 | 0.550 / 0.423 | n/a | 10 | 1682 | 109.7 |
| wgpu | stress-5k | 1920x1080 | 600 | 18.03 | 13.74 | 68.30 | 55 | 3.039 / 1.854 | n/a | 5010 | 61682 | 13.4 |

### Reading the results

- **The GPU work is the same on every engine.** On the two engines that measure it, GPU time
  is about 5.5 ms for the test scene and about 6.0 ms for the stress scene, in both runs.
- **Frame time is mostly background noise and readback.** Wall-clock frame times swing far
  more between runs than between engines. The most extreme case is dx12 on the test scene:
  26.8 ms on average in run 1, 9.9 ms in run 2. Treat the differences in frame time between
  engines as within noise.
- **CPU submit with 5,000 draw calls is where the engines differ.** The native engines record
  them in about 0.5–1.0 ms at the median: dx11 0.44–0.48, vulkan 0.57–0.58, dx12 0.69–0.70.
  wgpu takes 1.7–1.9 ms, about three times the native median. With 10 draws, every engine
  stays below 0.5 ms at the median.
- **The first frame pays for pipeline creation.** It took 10–143 ms depending on the engine
  and the run. wgpu is consistently about 100 ms.

To reproduce, build with `cargo build --release -p openvrc`, then run
`target/release/openvrc bench --markdown bench.md`. Use `--workload stress --stress-cubes 20000`
for more draw calls, or `--renderer vulkan` for a single engine.

## `join --render`

1. `join` starts the session in a background task, logging as usual.
2. Meanwhile `GET /worlds/{id}` returns the world record, and the best `standalonewindows`
   package is chosen (highest `unitySortNumber`, then `assetVersion`).
3. Its `assetUrl` (`…/file/<fileId>/<version>/file`) is downloaded into
   `<cache>/<fileId>/<version>.vrcw`. A cached version is reused.
4. `unity-assets` decodes the bundle in memory, and `openvrc-render` converts it.
5. The world is shown with the chosen engine.
   - In the viewer, the session's player list feeds `LiveView` markers.
   - With `--render-out`, one offscreen frame is written once joined.
6. Closing the window leaves the instance. When the session ends, the window closes.

The bundle cache stores the bytes exactly as downloaded, only so the world can be viewed in a
later session. Nothing is exported or converted back into any asset format.

This path is covered offline by `crates/openvrc/src/commands/world_view_e2e.rs`. The real
`vrc-net` session joins the `openvrc-testkit` fake Photon cluster, and the fake Web API serves
the world record and `crates/openvrc/tests/fixtures/synthetic-world.vrcw`. The test checks:

- package selection;
- the download, and that the cache is hit on a second join;
- the converted instances;
- one marker, for the fake host only;
- the rendered PNG, when an engine opens.

`docs/screenshots/join-render-synthetic.png` is that frame.

## Backend examples

Each backend crate has a screenshot and a viewer example. Cargo builds every example of the
workspace into the same `target/<profile>/examples/` directory, so their names carry the
backend (`crates/openvrc-render/tests/example_names.rs` keeps example names unique):

| Crate | Screenshot | Viewer (`--features viewer`) |
| --- | --- | --- |
| `render-vulkan` | `vulkan-screenshot` | `vulkan-viewer` |
| `render-dx12` | `dx12-screenshot` | `dx12-viewer` |
| `render-dx11` | `dx11-screenshot` | `dx11-viewer` |
| `render-wgpu` | `wgpu-screenshot` | `wgpu-viewer` |

```sh
cargo run -p render-dx12 --example dx12-screenshot -- --out shot.png
cargo run -p render-vulkan --features viewer --example vulkan-viewer
```

## Validation in tests

The conformance tests of the native backends fail on validation output, when the layer is
there to produce any:

- `render-dx12`: `validation_error_count() == 0` and no stored messages after every check.
- `render-dx11`: `take_validation_messages()` is drained after every check and must be empty.
- `render-vulkan`: `validation_error_count() == 0` after every check and after the backend is
  dropped. The counter is process-wide. `VulkanBackend::validation_active()` says whether the
  Khronos layer is installed and hooked up; without it the test prints a note.

## Direct3D 12 samplers

naga's HLSL declares a 2048-entry sampler heap array, which resource binding tier 1 hardware
(16 samplers per stage) cannot bind. `render-dx12` rewrites the declaration to the two
samplers it creates (repeat, clamp), drops the unused comparison-sampler heap, and sizes the
sampler descriptor heap and the root signature's sampler table to match
(`shader::SAMPLER_HEAP_SIZE`).

## Known gaps

- **Remote player positions.** Movement (event 12) and serialization payloads are kept raw by
  `vrc-net` because the layout is not public. Markers stand in a ring around the world origin.
  The scene descriptor's spawn points are script data that `unity-assets` does not decode.
- **Unity shaders are not run.** Every material uses the core's substitute lit shader.
- **The benchmark measures offscreen throughput.** Each frame includes a readback. A
  presentation benchmark (swapchain, vsync off) is not implemented.
- **GPU timing.** Direct3D 11 and wgpu report no GPU time.
- **Untested here.** The Khronos validation layer is not installed on the benchmark machine,
  so the Vulkan backend has not run under validation (see the backend's own notes). Non-Windows
  builds of the CLI were not compiled.
