# Tideline graphics and gameplay roadmap

Saved 21 December 2026. The reference build is [Alpha 9](https://github.com/faisal0788/aurora/tree/bf76975055bb6c200d9fa11f16cbf79cedbb8a55). This plan extends the [ten-phase development roadmap](AAA-ROADMAP.md). Alpha 10 and 11 are one development pass. A public release is a separate step.

## Alpha 10 and 11 together

| Milestone | Work | What to check in game |
| --- | --- | --- |
| 10 · Materials | Physically based surface response for painted metal, bare alloys, rubber, glass and masonry. Add fine wear, scratches and dirt while preserving bright faction colors. | Inspect a single vehicle and a working harbour. Unit types and team markings remain identifiable at the far zoom limit. |
| 10 · Light | Simulated indirect light between the ground and objects, stronger contact shadows, dynamic sunlight, marine haze, wind and moving cloud shadows. | Rotate across a building and a forest. Shading should stay attached and terrain under units should darken locally. |
| 10 · Water and land | Dynamic local reflections, depth-dependent clarity, shoreline foam, hull displacement and wakes. Higher-frequency natural surfaces, eroded cliffs, blended terrain, varied rocks, grass and plants. | Observe moving ships against wet sand. Inspect the coastline, cliff faces and roads at multiple angles. |
| 10 · Clarity | Temporal stabilization for fine details under motion, with crisp UI at native resolution. | Pan, orbit, zoom, select and seek a replay. Check edge shimmer, ghost images, fog boundaries and HUD sharpness. |
| 11 · Movement | Independent track travel, terrain suspension, running, crouching, reloading, hit reactions, aircraft takeoff, banking and landing gear. | Check movement at normal speed and close range. Preserve the simulation, picking and shadows. |
| 11 · Production | Factory interiors, machinery and visible production rollout. | Follow a vehicle through the opening and exit, including non-front exits and rapid camera moves. |
| 11 · Battlefield history | Lasting tire and track marks, footprints, impact scars, craters, wrecks, drifting smoke and fires. Trees respond to explosions and heavy vehicles. | Follow a convoy through combat, then leave and return. Verify lifetimes, visibility, motion settings and bounded memory. |
| 11 · Destruction | Progressive structural failure, exposed frames and debris that responds to surface and weight. | Compare partial damage, destruction and aftermath over time. Render effects must never change simulation outcomes. |

### Comparison protocol

Use identical scripted scenarios, settings, simulation ticks, camera and framing for both builds. Save lossless 1920 × 1080 and 3840 × 2160 images, plus a motion comparison. Verify the simulation hashes. Compare High at 100% render scale in the 900-frame, 1,000-entity benchmark on the same machine. Aim for 120 FPS at 1080p and 60 FPS at 4K, with a 16.7 ms p95 frame budget. Test low settings, fog, reduced motion and reduced flashes. Capture quality and benchmark quality must be identified separately.

### Alpha 10 and 11 development checkpoint

Implemented together on the Tideline branch. These changes ship in Alpha 14 alongside the gameplay and multiplayer updates.

- The renderer uses a coarse grid of reflected light, contact shading and local planar water reflections. Indirect lighting is approximate. Ultra keeps water reflections at strategic zoom. High skips that pass at strategic zoom. Low and Medium avoid the heavier lighting and temporal passes.
- The motion pass adds stock factory interiors and rollout, track and suspension movement, field poses and aircraft gear. Custom meshes retain their own topology. Ground marks, wreckage, fire and ruins have bounded lifetimes and respect visibility. They do not occupy cells or change movement rules.
- Linux and macOS passed all 20 CTest cases. Linux passed skirmish, team, harbour and campaign runs at both resolutions, plus four-player, eight-player and mixed multiplayer checks. The model audit checked geometry from two angles for all 532 models, field states for 228 models, three production bays and eight gear cycles. The Windows x64 build passed a smoke test under Wine with software rendering. Native Windows graphics and performance still need a Windows machine.
- The comparison uses the same capture driver on Alpha 9 and the combined build. It places the units and issues orders, starts the siege factory partly damaged, reveals the scene and runs the game simulation. All 280 sampled ticks, simulation hashes, camera poses and actor counts agreed between builds and resolutions. This covers the four scenarios only.

Run these commands from a build folder with the client and assets present. Use a fresh profile for each command. The first saves 27 BMPs and the second saves 840 BMPs at 30 FPS, about 19.5 GiB at 4K. The settings for the captures are Ultra and 100% render scale. Replace the size and profile name for a second pass.

```sh
./tideline --no-updates --visual-scenes --size 1920x1080 --profile capture-hd
./tideline --no-updates --visual-motion --size 3840x2160 --profile motion-4k
./tideline --no-updates --battle-benchmark --size 3840x2160 --profile benchmark-4k
```

The still pairs use `coast-093`, `column-024`, `battle-126` and `siege-252`, at ticks 63, 17, 85 and 169 respectively. The videos use a moving divider, labels and the existing Tideline battle score. The unlabelled PNG pairs preserve every captured RGB pixel.

### Performance

Linux offscreen OpenGL on one RTX 3070, High at 100% render scale. Each result is the median of three runs of the 900-frame battle benchmark. Each run starts with 1,000 entities, advances 300 simulation ticks and ends with 829 survivors and simulation hash `16195110995908870364`. The p95 figures give the 95th percentile frame time. These measurements do not predict Ultra performance or other GPUs.

| Resolution | Alpha 9 FPS | Combined FPS | Alpha 9 p95 | Combined p95 |
| --- | ---: | ---: | ---: | ---: |
| 1920 × 1080 | 141.5 | 142.7 | 8.44 ms | 8.41 ms |
| 3840 × 2160 | 96.1 | 93.9 | 11.65 ms | 11.92 ms |

## Alpha 12–14 development checkpoint

Implemented together on `engine-2.0` on 21 December 2026. Classic remains the default. For a first test, open **Players & teams**, switch **Classic rules** to **Advanced Warfare** and play Glasswater Bay with Rapid start. Press **O** for orders and **T** for the tactical map.

- **Alpha 12** adds [Advanced Warfare](ADVANCED-WARFARE.md). Drag to set arrival positions and facing. Terrain, enemy contact and traffic can split a formation en route. Classic and Advanced recordings carry distinct format versions.
- **Alpha 13** adds four commander strategies under Advanced rules. See the [mirrored matchup results](ALPHA13-BALANCE.md) for faction and opening differences. Human Glasswater trials remain open. The [replay report](FIELD-CONTROLS.md#reviewing-recorded-glasswater-games) measures opening timings from verified recordings.
- **Alpha 14** adds [field controls and replay tools](FIELD-CONTROLS.md) and [self-hosted matchmaking](MULTIPLAYER.md). Each host runs one match at a time, admits players in arrival order and can allow live observers. Player records stay on the local profile. Use the same build for clients and host.

All 22 CTest cases passed on Linux and macOS. A native Apple Silicon smoke test and a cross-built Win64 smoke test under Wine passed. The Linux graphics suite checked both resolutions, live observers and 4-player, 8-player and mixed multiplayer sessions.

A separate run of the standard Classic battle benchmark on the Linux RTX 3070 started with 1,000 entities and measured 900 frames. At 1080p it averaged 140.8 FPS with a 95th percentile frame time of 8.14 ms. At 4K it averaged 94.4 FPS with a 95th percentile of 11.77 ms. Both runs matched the simulation-only outcome at tick 300 with 829 survivors and hash `16195110995908870364`. These numbers cover the scripted Classic battle. Advanced Warfare frame times in a long multiplayer match still need separate profiling.

This checkpoint ships as the Alpha 14 playtest. Human balance checks and native Windows playtesting remain outstanding. Beta 1 is a separate rendering and compatibility milestone.

## Alpha 15 · Time and weather

Implemented in the development build. [Skirmish controls](FIELD-CONTROLS.md#time-and-weather) and [host options](MULTIPLAYER.md#weather-and-time-of-day) select the clock, pattern and intensity. Classic always preserves gameplay. Advanced Warfare can apply range penalties. The environment follows the simulation clock through pauses, saves, reconnects and replay seeks.

For visual checks, use an empty capture directory with `tideline --no-updates --profile /tmp/tideline-skies --size 1920x1080 --sky-check`. Repeat at 3840×2160 with another empty directory. The eleven scenes cover noon, dawn, sunset, midnight, fog, rain, storm, lightning, dust, a convoy and combat. For moving footage replace `--sky-check` with `--sky-reel 0` through `--sky-reel 9`. Each take writes a 30 fps BMP sequence and a stereo 32 kHz floating-point effects track. Take 0 compresses a full day into 20 seconds. Take 1 shows a rain front clearing. The client stages units and camera paths while the simulation handles movement and combat.

## Milestone scope

| Release | Priorities |
| --- | --- |
| Alpha 12 · Advanced Warfare | Prototype an optional ruleset. Drag to face with line, column, wedge and defensive formations. Add configurable stances, guard, patrol and escort. Test directional armor, flanking, elevation, cover, suppression, occupation, aircraft ammo and resupply, interception patrols, submarine detection, amphibious attacks, fleet formations, refinery logistics, veteran abilities, destructible bridges and blocking wreckage. Keep existing rules available and version replay and network data. |
| Alpha 13 · AI and balance | Distinct commanders, coordinated attacks across domains, scouting, feints, ambushes, flanking, retreats, repairs, regrouping, counter-composition, base planning and expansion. Recheck Glasswater opening disparity across mirrored starts and human matches. |
| Alpha 14 · Controls and multiplayer | Drag walls and defensive lines, advanced queues and rally previews, broader key bindings, tactical map, smart alerts, camera polish, spectators, replay tools, matchmaking and player statistics. |
| Alpha 15 · Time and weather | Moving sunlight and shadows, powered night lights, changing weather, wet ground, waves, wind, thunder and optional visibility rules. |
| Beta 1 · Rendering and compatibility | Evaluate SDL3 GPU with Vulkan, DirectX 12 and Metal. Migrate incrementally alongside the compatibility renderer. Profile GPU-driven drawing, shadows and lighting. Target 2,000+ entities. Validate native Windows, Linux and Mac hardware, audio, accessibility and first-play results before declaring release readiness. |

The [Beta 1 work plan and acceptance checks](BETA1.md) use the Alpha 15 release as the comparison build.
