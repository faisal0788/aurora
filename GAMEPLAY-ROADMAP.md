# Aurora gameplay roadmap

> **Archived.** Aurora Meridian ended with Preview 15. See the [current Tideline guide](https://github.com/faisal0788/aurora/blob/main/engine2/AAA-ROADMAP.md) for the supported game.

Approved 17 December 2026. Baseline is Preview 14. Preview 15 combines the six phases originally planned across four previews.

Keep the existing simulation authoritative for visibility, selection, orders, placement, collision, pathfinding, combat, timings and unit statistics. Cosmetic motion must never change a command or reveal hidden information. Keep the original view, reduced motion and quality settings working.

## Controls and battlefield readability

### 1. Precision controls

- [x] Accept a single click on a distant visible target without waiting for hover.
- [x] Improve accurate selection at all angles, including crowded units.
- [x] Make rotated group selection predictable.
- [x] Improve attack, move, repair, deploy and enter cursors.
- [x] Keep the placement footprint under the pointer.
- [x] Clarify waypoints and queued orders.

### 2. Camera

- [x] Smooth mouse-centred zoom, camera turning and inertia.
- [x] Adjustable scroll speed and acceleration.
- [x] Smoothly centre on a double-tapped control group.
- [x] Keep visible units and buildings present at extreme angles.
- [x] Remember preferred zoom and camera settings.

### 3. Readability

- [x] Refine selection rings, health bars and team identification.
- [x] Help identify visible units obscured by buildings.
- [x] Show supported range and deployment information.
- [x] Improve construction and production progress feedback.
- [x] Make minimap movement easier to read.

## Combat and animation

### 4. Motion and destruction

- [x] Improve infantry movement and weapon handling.
- [x] Improve tank recoil, suspension and turret motion.
- [x] Improve projectile trails and impact effects.
- [x] Add directional destruction and burning wrecks.
- [x] Vary building collapses.
- [x] Improve takeoff, landing and banking.

## Terrain and lighting

### 5. Graphics

- [x] Improve transitions between grass, soil, rock and concrete.
- [x] Improve cliffs and coastal blending.
- [x] Improve ship and water interaction.
- [x] Refine environmental damage.
- [x] Smooth model detail transitions and reduce shimmer in motion.

## Performance and stability

### 6. Large battles

- [x] Reduce first-frame stalls and investigate destruction and defeat spikes.
- [x] Optimize and measure battles with 500 to 1,000 units.
- [x] Improve frame pacing and test 60, 120 and 144 Hz timing.
- [x] Reduce GPU memory consumption.

## Verification

Check in order at 1080p and 4K, including minimum zoom, rotated and perspective views, fog, changing visibility, moving targets, interrupted orders and crowded formations. Compare with the baseline using repeatable scenes. Distinguish live gameplay from synthetic measurements and platform builds. Report failures and outstanding limits alongside results.

## Implementation record · 17 December 2026

All six work areas are included in Preview 15. The baseline for measurements is Preview 14 (`e9633af`). The checkboxes describe implementation. A checked item does not imply a release, a guarantee of frame rate or verification of every map. The [control reference](README.md#first-skirmish) covers operating limits.

- **Orders and camera.** A distant click waits briefly for the game to confirm the same visible target. A changed target, selection, modifier, view or drag cancels it. Placement shows amber while checking the site. Drag previews mark candidates in the projected selection rectangle. The game still resolves the selection. Double-tap an assigned group to centre on it. Save a preferred view with **Ctrl + Shift + 0**.
- **Readability.** Building health appears during deployment. Selection markers, queued paths, production feedback and radar movement are easier to track. Selected troops behind a building can show a mint chevron. **Ctrl + R** shows approximate primary weapon range on visible terrain for a single selection. It cannot predict a legal shot.
- **Animation and graphics.** Infantry brace and step, tanks react to aligned muzzle flashes, and aircraft bank and settle. Effects follow visible projectiles, terrain damage and destruction. Ships displace water around their hulls. Model detail uses separate thresholds when zooming in and out to limit flicker.
- **Performance.** Mesh uploads start during loading. Smaller index buffers, cheaper distant geometry, selective back-face culling and simplified shadows reduce rendering work in dense formations.

### What passed

- Linux offscreen skirmishes at 1920 × 1080 and 3840 × 2160 covered distant clicks, cancellation, group recall, saved settings, scrolling, range display, rally orders, aircraft shadows and the coast. Additional 1080p checks covered rotated placement, selection in both projections, attack cursors, recoil, order lines, infantry death and destruction. Both resolutions showed the yard health bar and the miner's cargo cycle through empty, 30%, 70%, full and empty.
- Two 1080p regressions surfaced during verification. Anchoring infantry picks near the torso restored 127 of 127 tooltip pixels at the failing pointer position, up from 30. Matching grid edges to each tile's colour restored the blocked footprint to 93% agreement with the original. Mixed, legal and blocked placements passed the existing checks.
- A saved skirmish replayed with Aurora off, on and off again matched every sampled simulation record through tick 240. All runs deployed the yard, selected ten units and moved nine. This checks a short scenario. It does not prove campaign or multiplayer parity.
- Motion checks covered 55 rigs, 32 variations, 42 sequences, shroud, reduced motion and simulated 60, 120 and 144 Hz updates. Refresh timing tests do not measure sustained display frame rates. In a minimum-zoom 1080p pan, the flicker score fell from 2.07 to 1.97 on High and 2.69 to 2.65 on Balanced. Lower is better.
- The Linux game and QA builds compiled. The Windows executable cross-compiled. Native Windows gameplay remains untested.

### Renderer benchmark

NVIDIA GeForce RTX 3070, Linux, offscreen OpenGL, High, 0.98× zoom. Both versions used the same moving formation, camera and 90 timed frames after seven warm-up frames. GPU completion is included. There is no game simulation, capture or display swap in the timed interval. High supersamples the 1080p view, which explains the similar GPU cost at the two display sizes.

| Display | Models | Preview 14 FPS | Updated FPS | Preview 14 p95 frame time | Updated p95 frame time |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1080p | 500 | 26.17 | 47.73 | 38.94 ms | 22.11 ms |
| 1080p | 1,000 | 13.56 | 25.32 | 76.11 ms | 41.62 ms |
| 4K | 500 | 25.83 | 47.57 | 39.50 ms | 21.61 ms |
| 4K | 1,000 | 13.43 | 25.05 | 77.58 ms | 41.85 ms |

A second run checked every timed frame for missing submissions and terrain. All four scenes passed. The 1,000-model scenes averaged 25.32 FPS at 1080p and 25.02 FPS at 4K in that run. Both are still below 60 FPS.

Mesh index storage dropped from 129.9 MiB to 81.8 MiB. This measures the index buffers alone. The compact and full-width index paths produced byte-identical pixels in a 1080p comparison using the same updated geometry.

### Live battle and remaining limits

The 1080p combat test had 620 starting units across six active armies, including units outside the view. It recorded 403 projectile events and debris. Over the 4.11 seconds from the first order through destruction, it averaged 42.54 FPS with a 42.52 ms p95 and a 126.60 ms maximum frame interval. Near defeat, 111 ms elapsed before the next render preparation. The first world draw also took 199 ms in this run. Moving mesh uploads to loading reduced preparation work, but both transitions can still hitch. A separate longer skirmish reached the results screen after defeat.

### Repeat the checks

Use the private QA profile, local game files and an OpenGL driver. Run GPU tests one at a time. The army test requires the project's `ra2mix` dependency. Match the QA build resolution to the test.

```sh
python3 build.py --test
bash tests/direct.sh --quick
bash tests/precision.sh --quick
bash tests/angled.sh --quick
bash tests/field-ui.sh --quick
bash tests/checkpoint-1.sh --quick
bash tests/checkpoint-2.sh --quick
bash tests/checkpoint-3.sh --quick
bash tests/parity-skirmish.sh --quick
bash tests/motion.sh
python3 tests/armies.py --sample 1920 --combat
python3 build.py
bash tests/art-field.sh work/formation 1920 --crowd 1000
bash tests/art-field.sh work/distance 1920 --distance
```

The crowd script normally runs 100 timed frames. To reproduce a 90-frame row after compiling the fixture, set the count to 500 or 1000 and the width to 1920 or 3840.

```sh
SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl AURORA_3D=1 AURORA_QUALITY=high \
  AURORA_CROWD=1000 work/formation/art 1920 .98 0 -10 32 90 > /dev/null
```
