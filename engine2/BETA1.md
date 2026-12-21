# Tideline Beta 1

**Branch** `beta-1` from [Alpha 15](https://github.com/faisal0788/aurora/tree/8161d03d2a8bb68a172a2cc5d9ef34fb9a10ef8a). Keep the published game, update feed and installers available while testing. Only mark a check complete with evidence.

## Scope and acceptance

1. **Rendering architecture.** Evaluate [SDL3 GPU](https://wiki.libsdl.org/SDL3/CategoryGPU) on Vulkan, Direct3D 12 and Metal. Move a working pass into the client first. Keep the original path usable on machines without a compatible device or shader format. Measure real workloads before moving more passes.
2. **Graphics.** Improve indirect illumination and ambient occlusion, softer cascaded shadows, volumetric fog and sun shafts, metal and wet reflections, zoomed-out anti-aliasing, fire, smoke, explosions, debris, GPU vegetation and weather. Preserve faction colors, stable attachments, fog visibility, readable silhouettes and motion/flash preferences.
3. **Large battles.** Compare the unchanged 1,000-entity High benchmark at 100% scale and 900 timed frames. The original Linux RTX 3070 run averaged 120.1 FPS at 1080p and 80.0 at 4K. Targets on that test are 144 and 90 respectively. Report p95 frame time and bottlenecks. Separately introduce a real battle with at least 2,000 initial entities. Check command acceptance and final tick and hash against a simulation-only run.
4. **Gameplay.** Improve pathfinding in congested bases, formation cohesion, vehicle turning, infantry reactions and combat positions, AI expansion, coordinated assaults and faction balance. Protect Classic, old maps, saves, replays and network compatibility. Compare deterministic skirmish outcomes and retain human balance testing as a separate check.
5. **Release readiness.** Test on native Windows, Linux and macOS, run sustained multiplayer with reconnect and replay checks, verify settings and accessibility, check the mix on speakers and headphones, and use the [first-play exercise](playtest/README.md) with ten new players. Eight must independently deploy, earn income and counterattack within five minutes. Automated checks cannot stand in for human observations.

## Comparisons

Capture the same map, simulation tick, camera pose, clock, weather and quality tier on both builds at 1920 × 1080 and 3840 × 2160. Compare source images at native pixel scale and save a side-by-side overview. Keep performance measurements separate from cinematic settings. Record platform limitations, regressions and pending checks explicitly.

## Playing the branch

Choose **Players & teams → Classic rules** to enable **Advanced Warfare** for a new skirmish. Switch back to Classic to keep the older movement and combat. Start a dedicated host with `--beta` to opt the entire match in. The [gameplay report](BETA1-GAMEPLAY.md) explains the new orders, AI, balance changes, recordings and server compatibility.

Use **T** to open the tactical map. Full-scene lighting, motion, particles, weather and drawing optimizations apply to both rulesets. Ultra adds the second, closer shadow projection. Two diffuse light bounces are approximated on a map grid. Occlusion, shafts, edge smoothing and reflections use bounded sampling. This build does not require a ray tracing GPU.

## SDL3 GPU battlefield

The default client now runs the full scene on Vulkan, Direct3D 12 or Metal. See the [build guide, validation and before-and-after results](SDL3-GPU.md). The following sections document the earlier Beta 1 checkpoint at `47a4863` and its comparison with Alpha 15.

## Initial rendering experiment

At the initial checkpoint the main battlefield, HUD and presentation used SDL2 and OpenGL. The optional SDL3 path renders the tactical map in two passes, with a terrain buffer and up to 4,096 contact instances. Unknown terrain and hidden units are excluded before upload. A changed visible snapshot refreshes a 1024 × 704 texture. The client waits for the GPU to finish and copies that image back to the compositor. This isolates the new backend, at the cost of a synchronization point when the chart changes. A missing module, unsupported hardware, failed draw or excess contacts uses the compatibility map.

The 3D renderer draws repeated tree canopies and weather with instancing where supported. Opaque field geometry uses early depth rejection. Vehicles follow bends and uneven surfaces. Infantry adjust their stride and firing pose. Smoke drifts with the wind and damaged structures shed irregular fragments. These changes can be inspected independently of the new map backend.

### Reproduce the optional map experiment

For the compatibility client install SDL2, SDL2_ttf, OpenGL development libraries, the compiler and art tools listed in the [build guide](README.md#build-from-this-directory), plus an SDL3 3.2 or later development package and `glslangValidator` for the optional map. The tested version was SDL3 3.4.22. Linux and macOS use static SDL3, built with position-independent code. Windows uses the shared library. Apple and Windows builds require SPIRV-Cross, and Windows additionally requires DXC. Without the optional dependencies, leave `TIDELINE_SDL3_GPU` off. The examples assume a single-configuration Release build and a clean profile.

```sh
cmake -S . -B build-beta -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DTIDELINE_NATIVE_GPU=OFF -DTIDELINE_SDL3_GPU=ON -DCMAKE_PREFIX_PATH="$SDL3_PREFIX"
cmake --build build-beta --parallel 4
ctest --test-dir build-beta --output-on-failure
TIDELINE_REQUIRE_GPU_MAP=1 python3 tests/visual.py build-beta/tideline build-beta/tide-tests
python3 tests/soak.py build-beta 6240
build-beta/tideline --no-updates --size 1920x1080 --profile ./beta-player
```

Set `TIDELINE_LEGACY_MAP=1` to force the old map. The current macOS packaging script builds the [full SDL3 client](SDL3-GPU.md). A prebuilt target-specific header can be supplied through `TIDELINE_CHART_HEADER` for cross-compilation. Generate that header from the same revision's four shaders with `tools/gpu_shaders.py`.

## Test results on 21 December 2026

The Linux comparison ran sequentially on the same GeForce RTX 3070. Each row used a new profile, High quality, 100% render scale, the same rotating camera and 900 timed frames after ten warm-up frames. Frame times include simulation and rendering. These are individual runs, and normal desktop load changes the results.

| Resolution | Initial entities | Alpha 15 FPS | Beta 1 FPS | Alpha 15 p95 | Beta 1 p95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1920 × 1080 | 1,000 | 130.1 | 147.6 | 9.21 ms | 8.22 ms |
| 3840 × 2160 | 1,000 | 87.3 | 104.1 | 13.47 ms | 11.09 ms |
| 1920 × 1080 | 2,048 | — | 113.7 | — | 10.85 ms |
| 3840 × 2160 | 2,048 | — | 84.1 | — | 14.09 ms |

Both 1,000-entity averages cleared the targets. The p95 column shows that some frames still take longer than the average budget. Larger populations cost 2.63 ms at p95 at 1080p. Moving the same 2,048 entities to 4K adds another 3.24 ms. The benchmark keeps the tactical map closed. The speedup comes from the main renderer, independently of SDL3. The larger workload was introduced for Beta 1.

- `--battle-benchmark` reached tick 300 with 829 survivors and hash `16195110995908870364` in both builds at both resolutions.
- `--mass-benchmark` populated four 512-entity rosters on Crosswind and checked attack orders. Both resolutions and the headless simulation reached tick 300 with 1,469 survivors and hash `11532877425372336536`.
- All 27 tests passed on Linux and on the Apple M4. The installed Linux app rendered contacts with Vulkan. The signed-for-local-testing universal Mac app ran from its read-only disk image and passed the same check with Metal. The test checks an actual pixel in the last drawn contact, its color, fog and hidden contacts. The Linux OpenGL-only build and forced fallback also passed.
- The Windows x64 build compiled all four shaders to DXIL. The installer ran in an isolated Wine prefix. Its installed game passed the smoke test via the OpenGL fallback. Wine did not expose a compatible D3D12 device.
- All eight TCP clients, their eight replays and the host agreed on 6,240 ticks and 2,496 orders in 312 seconds of changing weather on loopback. Separate tests exercised disconnect, pause, reconnect, rematch, observer joins, mixed AI matches and Beta gameplay. Internet latency remains untested.
- The automated audio tests covered 150 clips, volume and mute behavior. UI tests exercised key swaps, captions, reduced motion, weather, queues, save recovery and campaign progression. The model audit checked both views of 532 models and animation on 13 representative rigs.
- Ultra captures used `--sky-check` and `--visual-scenes`. All 11 sky states and 27 player-camera shots matched Alpha 15's recorded game state and camera or clock data at both sizes. The separate tactical-map comparison uses the same user interface exercise. The movie uses four 30 FPS camera sequences with 280 logged checkpoints at each resolution. The video soundtrack is mixed separately from the project's music and effects.

## Before public release

1. Run the [native Windows acceptance test](tests/WINDOWS.md) with hardware Direct3D 12 and an actual audio endpoint. Test other GPUs and Intel Mac hardware separately.
2. Test sustained matches across a real network, including interrupted connections. Check mixed formations, winning openings and Veil counters with people. The [balance results](BETA1-GAMEPLAY.md) show remaining differences by ruleset and map.
3. Listen on speakers and headphones, including speech under fire. Assess controls, contrast, captions and reduced effects with players. Run [ten independent first games](playtest/README.md) and record the eight-of-ten result. These checks are open.
