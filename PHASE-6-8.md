# Aurora Meridian · Preview 8

These Phase 6 and 8 checks used Linux for gameplay and Wine on Linux for the Windows build. The [release notes](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.8) cover installation and known limitations.

## What changed on screen

- High quality renders a reflection of nearby visible models into a separate depth and color buffer at one third of the field width and height. Ripples and foam distort the reflection. Economy skips that pass. Ship wakes now respond to speed and retain the route of a turn as the camera moves.
- Shadow edges soften with caster height. The brightest nearby flashes and burning sites illuminate surrounding geometry. Secondary flames, drifting smoke and sparks decay with time and weather.
- Grass, broad leaves and dune tufts grow in denser patches. Wind and trampling affect the new clusters. Burn marks darken nearby vegetation. A confirmed tree loss can leave a stump and fallen wood.
- Wrecks, raised crater rims and scorch marks persist beyond the initial blast. They clear on rebuilding or map changes. Bounded pools recycle the oldest of 192 debris sites and 512 ground marks. These effects cannot block movement or receive orders.
- The camera keeps previously drawn structures visible across the edge of the host view after validating their location and identity. Improved tracking of nearby aircraft reduces accidental loss of recent positions. Open map cells and previous host sightings still govern foreign objects.
- The command cursor now preserves a visible confirmation ring when the host reports the default arrow one frame early. The combat check recovered all 140 expected green samples in a transition that had previously lost every sample.

## Full skirmishes

All runs below reached the game's results screen. Starting counts are for the whole map. The tests used temporary profiles and lower graphics settings for sustained load. Unit counts do not describe the number visible in a single frame.

| Scenario | Starting population | Result | Defeat tick |
| --- | --- | --- | ---: |
| Breakwater Bay, crowd stress | 30 player units and 540 civilians | AI defeated the local player | 18,662 |
| Breakwater Bay, two armies | 342 local and 532 AI units | After combat, the tester conceded by selling the last yard through the normal UI | 10,350 |
| Irvine, eight players | 723 player units, excluding neutral objects | Seven AI opponents eliminated the local base | 22,628 |
| Breakwater Bay, final build | 30 player units and 540 civilians | AI defeated the local player | 12,971 |

The two army tests changed starting force counts only in disposable game data. The largest selection in the two-player run was 336. One GPU sample drew 96 vehicles and 258 people together. The eight-player run covered all three factions, a cross-map move, loss of the mobile group, construction of a power plant and refinery, and an attack on the base.

The Irvine run exposed an object reuse problem. The power plant was destroyed at tick 21,794. Its cached model returned at tick 22,002 when the same address appeared again. The renderer now checks the owner, type and all three foundation coordinates before accepting a cached building, including inside the host view. Follow-up checks cover address reuse, visibility during movement, rebuilding and sale. The exact long Irvine match preceded this fix. In the new coastal run the yard, refinery and power plant stayed absent for all 1,344, 840 and 62 subsequent presentations respectively, through the results screen.

## Verification and limits

| Check | Observation |
| --- | --- |
| Campaign | All seven Allied and seven Soviet missions started from fresh profiles and progressed during camera rotation, zoom, reset and movement. These were opening sequences. Full mission objectives and all campaign endings remain untested. |
| Save compatibility | Older Allied saves for 02, 03, 05 and 07 timed out. The old 06 save crashed during loading. The same five failures occurred with Aurora disabled. All five newly generated autosaves loaded and advanced. The older files were left untouched. |
| Simulation | The same saved skirmish ran with Aurora disabled, enabled, then disabled again. Nine checkpoints through tick 240 matched. Each run deployed the construction vehicle, selected 12 units and moved 11. |
| Multiplayer | On Linux, two clients matched at 41 checkpoints through tick 1,200 with Aurora on both clients. They also matched with Aurora on only one. Both clients deployed and moved ten units. This tests loopback on one machine. Separate hosts and online services remain untested. |
| Camera | The yard, power plant, refinery and miner stayed stable across 3,335 presentations after the cache fix. The speed modifier changed a controlled drag from 80 to 200 map units. |
| Model edges | The terrain outside all 532 registered models was checked at two camera angles. The grey silhouette check passed. |
| Water | Reflections changed 16,469 and 7,716 color pixels in two camera views. The selection buffers remained byte-identical. Hidden actors, bridge cells and aircraft were excluded. The wake check covered turning, speed, camera movement, fog and reduced motion. |
| Destruction | A renderer fixture advanced the visual clock ten minutes. Debris remained visible and non-interactive. Rebuilding cleared only the corresponding site, including a ground mark without an associated mesh. |
| Linux | The regular Linux executable entered a skirmish and advanced through simulation tick 861. The separate coastal QA run passed at 3840 × 2160 with camera orbit. |
| Windows | The PE32 executable linked and resolved all 371 game imports. In an isolated Wine profile it opened a skirmish and reached simulation frame 163. The Wine test used software OpenGL and substitute system fonts. Native Windows gameplay and hardware performance remain unverified. |

## Rendering cost

The same staged view of 512 animated infantry ran on a GeForce RTX 3070. Each figure is the median of three 100-frame runs, with the first five frames of each run excluded. The camera was fixed between builds. The test excludes simulation, input and window presentation. It exercises the ground scene and does not measure the cost of water reflections. Lower times are faster.

| Display and setting | Preview 7 | Preview 8 |
| --- | ---: | ---: |
| 3840 × 2160 High | 19.24 ms | 19.09 ms |
| 1920 × 1080 High | 19.17 ms | 19.11 ms |
| 1920 × 1080 Economy | 2.04 ms | 2.12 ms |

## How to repeat the checks

Run from the repository root with the normal local build inputs, private game data and a working offscreen OpenGL driver. The army test needs the project's ra2mix Python dependency. Use a writable temporary directory with room for private copies of the game data. The map index can vary with the installed map catalog.

~~~sh
python3 build.py --test
AURORA_ALL_SILHOUETTES=1 bash tests/motion.sh
bash tests/stability.sh --quick
bash tests/flank.sh --quick
bash tests/checkpoint-3.sh --quick
SCENARIO=sale bash tests/checkpoint-3.sh --quick
python3 tests/campaign_sweep.py
python3 tests/armies.py --map-index 166
AURORA_TEST_BOTH=1 AURORA_AUDIT_TICKS=1200 python3 tests/network.py
AURORA_TEST_BOTH=0 AURORA_AUDIT_TICKS=1200 python3 tests/network.py
bash tests/coast.sh --4k
~~~

Use the campaign runner's `--save-dir` option for old saves, `--missions` for individual maps and `--host-only` to reproduce a loading issue without the renderer. The army runner checks the starting player counts, group selection, deployment and outcome. Each match follows the host simulation, so exact population, encounters, test duration and result can vary.
