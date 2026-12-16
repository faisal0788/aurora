# Aurora visual roadmap

**Preview 5 · Local build · 16 December 2026**

The five phases below are implemented in the local renderer. A checked item records implementation. The verification log distinguishes scripted poses, rendered samples, live play and platform coverage.

Preview 4 baseline is public commit 2eec6d9, local d52811e. Keep the bright faction colors, readable silhouettes and existing game rules. Use the simulation for positions, orders, timing, visibility, damage and collision. Cosmetic animation must never delay a command or reveal hidden information. Preserve camera alignment, picking, shadows, reduced motion and Economy mode.

## Acceptance

Compare the same views of a GI, dog, Grizzly, MCV and War Factory against Preview 4 before expanding the pass. Exercise the wider roster, including civilians. Inspect idle, moving and interrupted actions, frame-rate independence, orbit and zoom, low and high detail, 1080p and 4K. Target smooth movement on 60–120 Hz displays. Record actual throughput separately from pose sampling. Check gameplay with a saved skirmish and a renderer-off control. Keep failures and unverified items visible. Release and publication are separate decisions.

## 1. Unit animation

- [x] Smooth transitions between actions. Support joint poses and independent render timing. Evaluate optional Blender clips.
- [x] Infantry running, sprinting, turning, crouching, breathing and individual idle motion.
- [x] Dogs sniffing, looking around, galloping, wagging and changing direction.
- [x] Ground vehicles with suspension, acceleration, braking, terrain response and moving tracks.
- [x] Aircraft banking, climbing, landing, folding landing gear and engine distortion.
- [x] Helicopter rotor spin-up, hover and downwash.
- [x] Naval buoyancy, roll, pitch, bow waves and persistent wakes.
- [x] Choreographed mechanical MCV deployment.

## 2. Living bases

- [x] Working industrial equipment and workers around selected facilities.
- [x] Production doors opening before vehicles exit and timed refinery unloading.
- [x] Power plants reacting to local power availability.
- [x] Flags, cables, vents, rotating equipment and faction night lighting.

## 3. Damage and destruction

- [x] Progressive structural damage, broken glazing, exposed interiors and damaged machinery.
- [x] Directional sectional collapse with debris. Preserve rubble, wreckage and scorch marks.
- [x] Wind-driven smoke, explosions, sparks, dust and shockwaves.

## 4. Environment

- [x] Water and shore response, grass disturbance, tracks in mud, sand and snow.
- [x] Wind bending and confirmed tree falls.
- [x] Moving cloud shadows, improved terrain materials and transitions, wet reflections.

## 5. Rendering

- [x] Physically based material response, lighting, ambient occlusion and contact shadows.
- [x] Temporal antialiasing with rejection of invalid history.
- [x] Volumetric sunlight, smoke, haze and restrained color grading.
- [x] GPU instancing and distance-based detail for large battles.

## How the animations work

The GI, dog, Grizzly, Allied yard and War Factory were the first comparison set. I inspected their Blender files in Blender 4.5. The GI and dog previews animate 14 and 19 controls respectively. Three of the yard's four controls moved in its preview. The Grizzly and factory had no animated model controls in their Blender previews. The runtime therefore uses joint poses driven by game state and distance travelled. It can stop mid-stride, respond to a turn or interrupt deployment. No artist files were overwritten.

- The pose cache supplies the same transforms to the colour, shadow and ground-contact passes. The 60 and 120 Hz checks compare motion calculations at the two sampling rates.
- The four aircraft models with new gear are BEAG, BPLN, HORNET and ORCA. The two refinery hoists are on GAREFN and NAREFN. Staff appear at active local factories and refineries at close zoom in High mode. There are at most six, with no orders, collisions or pick IDs.
- The renderer waits for a game-reported destruction event before toppling a tree. Disappearance, camera motion and changes in visibility cannot initiate it. Rubble can remain for 65 seconds and vehicle remnants for 28 seconds, subject to visibility, replacement structures and a bounded pool.
- Temporal filtering combines two raw frames when the camera is stationary. It uses alternate subpixel samples and rejects changes in depth, colour, coverage, the portrait area and the camera. Motion, a long frame, a scene change or a resolution switch can clear the history. Economy mode skips it. The selection buffer stays separate.
- Sun shafts, smoke and wet reflections use depth, lighting and surface data available to the renderer. Smoke uses a short depth-limited volume calculation on up to three visible damaged structures, alongside the existing world-space plumes. Trees share GPU draws in groups of up to eight. Distant character and tree meshes use smaller index buffers with material and joint boundaries retained.

## Verification log

| Check | Result |
| --- | --- |
| Pose and clearance tests | 55 human rigs, 12 animal rigs, interrupted blends, gallop contact on four dog rigs, 30 motion categories at 60 and 120 Hz, and crane clearance passed. |
| Blender and roster | All 532 named meshes imported. All 532 GPU previews were distinct and fit their bounds. The library test checks the rendered preview, not every action of each unit. |
| Matched motion | 12 staged scenes compare the Preview 4 and local Preview 5 renderers at the same camera settings. The 48-second comparison is 1600 × 900 at 30 fps. Events in these shots are scripted. |
| Selection and orders | A yard roof was intercepting ground orders. Default-view buildings now preserve the host pixel. All five paired clicks and the paired movement order passed. The broader test confirmed 126 visible draws, selections, movement, deployment and geometry in both lenses. |
| Game UI | Building health bars, infantry in four camera or stance checks, placement and miner fill at 0%, 30%, 70%, 100% and empty passed. |
| Airborne shadows | 19 subjects × 4 views × 3 altitudes passed. Maximum centroid drift was 1.18 map units against the suite's 3.5 limit. |
| Renderer safeguards | 11 trees gave matching pick pixels with and without instancing at the same timestamp. Simulated tree loss and a confirmed destruction notification produced distinct results. Zoom, rotation, time gaps, reduced motion, scene reset and the High → Economy → High transition cleared invalid history. |
| 4K skirmish | Breakwater Bay passed at 3840 × 2160 with deployment, construction, selection, zoom and rotation. The largest recorded step in yard deployment was 3.5 percentage points. The screenshot comes from the live skirmish. |
| Platform coverage | The Linux playable build and offscreen tests ran locally. The Windows renderer compiled to a 32-bit object using MinGW. Windows play and installers have not been tested for this build. |

## Saved skirmish comparison

After the click fix I replayed one saved skirmish with the renderer off, on and off again. Each run selected and deployed the MCV, selected 12 units and moved 11. All nine sampled state records through frame 240 matched in raw order. The three audit files were byte-identical. This covers the tested scenario. Long campaigns, multiplayer and other hardware remain outside this comparison.

## Performance

The 4K skirmish logged 2,733 presentations over 44.496 seconds, averaging **61.4 presentations per second**. The median interval was 16 ms and the 95th percentile was 18 ms. The result describes this scenario on a Ryzen 7 7700X and RTX 3070. It does not establish sustained 120 fps in gameplay.

A separate timed renderer test used 192 animated infantry, a fixed camera and the same field. The numbers exclude startup, file capture and the host simulation. Lower times are faster.

| Display and mode | Preview 4 | Local Preview 5 |
| --- | ---: | ---: |
| 1080p, native resolution | 3.44 ms | 4.24 ms |
| 1080p, High with supersampling | 7.09 ms | 9.37 ms |
| 4K, High | 7.33 ms | 9.68 ms |
| 1080p, Economy | 1.16 ms | 1.39 ms |

The added effects cost 2.35 ms per frame at 4K in this test. A distant GI uses 22,362 indices compared with 47,148 at full detail. Economy mode remains available for lower-end systems.

## Repeating the checks

On the configured Linux development host, build the QA target with `python3 build.py --test`. Run `bash tests/motion.sh`, then the `--quick` versions of `tests/quality.sh`, `tests/yard-hit.sh`, `tests/checkpoint-2.sh`, `tests/field-ui.sh`, `tests/infantry-ui.sh`, `tests/air-shadows.sh` and `tests/library.sh`. Run `bash tests/coast.sh --4k` last because it rebuilds the QA target. Use `bash tests/motion.sh aurora` after `python3 build.py` to verify the playable shader bundle.

The GPU tests use offscreen OpenGL with the game in isolated QA profiles. One auxiliary run used the wrong mod directory and opened at the wrong logical resolution. Both affected input tests were repeated with the intended profile loaded. Their original assertions were retained.
