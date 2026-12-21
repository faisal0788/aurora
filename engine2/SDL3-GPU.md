# Tideline · SDL3 GPU

The Beta 1 client uses SDL3 GPU by default. The same in-engine camera and scene now render through Vulkan on Linux, Metal on macOS and Direct3D 12 on Windows. The renderer draws the opening film, menus, full battlefield, HUD, portraits and tactical map on the client device. A server-only build has no graphics dependencies.

## Performance on 21 December 2026

The baseline was the OpenGL client at `47a4863`, the first Beta 1 checkpoint. These numbers compare the two builds on each system. Higher FPS and lower frame times are better.

| Platform | Backend | Entities | Pixels | OpenGL FPS | SDL3 FPS | Change | p95 frame time, ms |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: |
| Linux, RTX 3070 | Vulkan | 1,000 | 1920 × 1080 | 147.2 | 166.1 | +12.9% | 8.47 → 7.13 |
| Linux, RTX 3070 | Vulkan | 2,048 | 1920 × 1080 | 118.7 | 118.3 | -0.4% | 10.65 → 10.51 |
| Linux, RTX 3070 | Vulkan | 1,000 | 3840 × 2160 | 106.7 | 121.3 | +13.7% | 10.80 → 9.48 |
| Linux, RTX 3070 | Vulkan | 2,048 | 3840 × 2160 | 84.3 | 91.1 | +8.1% | 13.96 → 13.08 |
| macOS, Apple M4 | Metal | 1,000 | 1920 × 1080 | 30.2 | 60.8 | +101.5% | 35.69 → 17.38 |
| macOS, Apple M4 | Metal | 1,000 | 3840 × 2160 | 21.1 | 39.3 | +86.5% | 49.52 → 26.54 |
| Windows via Wine, RTX 3070 | Direct3D 12 | 1,000 | 1920 × 1080 | 125.4 | 132.9 | +6.0% | 9.26 → 8.72 |
| Windows via Wine, RTX 3070 | Direct3D 12 | 1,000 | 3840 × 2160 | 90.9 | 100.5 | +10.6% | 12.44 → 11.17 |

The biggest gain was on the Mac mini. The M4 averaged just above 60 FPS at 1080p, with 5% of frames taking longer than 17.38 ms. At 4K it still fell short of 60 FPS. The large Linux battle at 1080p was effectively unchanged.

These are controlled in-engine benchmarks with a rotating camera, fresh profiles, High quality and 100% scene scale. Each run warmed up for 10 frames and measured 900 frames over 300 simulation ticks. The timer included simulation work, rendering, HUD and GPU completion. It excluded startup, display presentation and saving the final frame. A p95 value is the time within which 95% of measured frames finished.

- Linux results average two runs of each renderer, reversing the order on the second pass. Frame times average the p95 from each run. Small changes can reflect run-to-run noise.
- macOS and Windows results use one paired run each. The Mac mini ran the arm64 build. The older Apple OpenGL driver logged a texture-sampler warning in the reference run. The Intel slice was built and checked for inclusion in the app.
- The Windows x64 client ran under Wine on the same Linux RTX 3070. The baseline used Wine's OpenGL path. The Direct3D 12 test used VKD3D-Proton and DXVK's DXGI. These are compatibility measurements. Native Windows drivers, audio hardware and swapchain performance still require a Windows PC. The installer excludes Wine and the translation libraries.

Every 1,000-entity run ended with 829 survivors and simulation hash `16195110995908870364`. Both renderers ended the 2,048-entity test with 1,469 survivors and hash `11532877425372336536`. These comparisons cover the tested scenarios.

## What changed

- The client creates one SDL3 window and GPU device. A visible window gets a swapchain. Automated captures can render to an offscreen target. No OpenGL context or external game process is needed.
- The C++ scene still describes matrices, meshes, materials and primitives with familiar GL-style names. The native command layer records that data and issues SDL GPU render, copy and blit commands. Its scalar declarations and enums come from SDL headers. The native executable has no OpenGL dependency.
- The native pipelines cover terrain, skinned and rigid meshes, distant models and trees, shadow maps, water, lighting, weather particles, postprocessing, the movie and interface. The build assembles the game shaders, fixes resource bindings and compiles SPIR-V for Vulkan, MSL for Metal or DXIL for Direct3D 12. Shader compilers are build tools.
- GPU buffers hold static meshes and dynamic vertex batches. Pipelines and samplers are cached. The final blit handles the presentation orientation. Explicit GPU waits are used for benchmarks and readbacks. Since Beta 1 the development build keeps the tactical map, minimap and preview textures on the GPU. Each refreshes only when its visible inputs or physical resolution change. The chart uses 24 to 56 samples per cell edge and the smaller maps use 8 to 56. Only the smoke test reads a contact pixel back to verify alignment.
- The native HDR path uses single-sample scene depth. High and Ultra use a depth-aware silhouette filter before the HUD. The old renderer requested up to 4× MSAA. Thin lines, decals and edges on a flat surface can look different. The numbers include this change in rendering technique.
- The SDL3 port also covers input, high-density windows, audio streaming and video playback. A client which falls behind a fixed-duration multiplayer host now delivers its last verified batch before processing the socket close. Game rules and replay data are unchanged.

## Build

Use the [source build prerequisites](README.md#build-from-this-directory). The tested SDK pair was SDL 3.4.22 and SDL3_ttf 3.2.2. Install their CMake packages in a prefix discoverable by CMake. Install `glslangValidator` and `spirv-cross` on the build host. Windows also needs `dxc`. Start in `engine2/`.

```sh
cmake -S . -B build-gpu -DCMAKE_BUILD_TYPE=Release -DTIDELINE_GPU_TESTS=ON
cmake --build build-gpu --config Release --parallel
ctest --test-dir build-gpu -C Release --output-on-failure
./build-gpu/tideline --size 1920x1080
```

- **Linux** needs a Vulkan driver and a desktop SDL build with the display and audio backends you intend to use. The portable Linux package builder expects static SDL3 and SDL3_ttf libraries. FreeType and the Vulkan driver come from the system.
- **macOS** uses `bash packaging/macos.sh` to build, test and ad-hoc sign a Universal 2 app. The script verifies the downloaded SDL frameworks. For an offline shader build, supply both `TIDELINE_SCENE_HEADER` and `TIDELINE_CHART_HEADER` as absolute paths to matching MSL headers.
- **Windows** requires an x64 toolchain, a Direct3D 12 driver with DXIL support, and matching SDL runtime libraries. CMake copies the shared DLLs. See [Windows acceptance](tests/WINDOWS.md).
- **Compatibility** uses a separate build folder, SDL2, SDL2_ttf, OpenGL development libraries and `-DTIDELINE_NATIVE_GPU=OFF`. The old optional map experiment also requires `-DTIDELINE_SDL3_GPU=ON` in that build. There is no silent runtime switch to OpenGL.

## Reproduce the checks

The opt-in GPU test checks drawing, projection, sampler binding, texture rows, depth, buffer reuse and retired texture IDs. The Linux and Mac builds passed 29 tests each. The Windows build passed the pixel and gameplay smoke tests under Wine. The Linux audit rendered both views of all 532 models and checked pose changes on 13 representative rigs.

On a Linux GPU host with the offscreen driver, run the following from `engine2/`.

```sh
export SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy TIDELINE_CI=1
export TIDELINE_REQUIRE_GPU_MAP=1
python3 tests/visual.py build-gpu/tideline build-gpu/tide-tests
out=$(mktemp -d)
build-gpu/tideline --no-updates --profile "$out/models" --size 1280x720 --audit-models
for size in 1920x1080 3840x2160
do
  for mode in battle-benchmark mass-benchmark sky-check visual-scenes
  do
    build-gpu/tideline --no-updates --profile "$out/$size-$mode" --size "$size" --"$mode"
  done
done
```

For comparisons repeat with the reference client in a separate output directory. Check the clock, simulation hash and camera records before comparing images. The two Linux builds matched on all 11 sky captures and 27 scene captures at each resolution. The 28-second comparison clips used `--visual-motion` at Ultra with 840 frames per renderer and resolution. The clips use a fixed 30 FPS timeline. Use the benchmark modes for speed comparisons.

Use `TIDELINE_GPU_DEBUG=1` on a development machine with the appropriate graphics validation tools. The old OpenGL pass timer only works in the compatibility build.
