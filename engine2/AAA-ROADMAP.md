# Aurora Engine 2.0 • Tideline development roadmap

Next milestones are in the [graphics and gameplay roadmap](GRAPHICS-ROADMAP.md).

This is the master ten-phase roadmap. The [Alpha 6 checkpoint](ALPHA6-CHECKPOINT.md) records the earlier five-milestone review and baseline measurements. It does not replace these phases.

| Phase | Focus | Priority | Completion checks |
| --- | --- | --- | --- |
| 1 | Pathfinding, formations and responsive controls | Critical | Exercise large and mixed groups, narrow passes, land and water destinations, waypoint queues, partial acceptance, rerouting and replay parity. Give a clear response when an order cannot be obeyed. |
| 2 | Battlefield readability and intelligent UI | Critical | Inspect a single unit and a mixed army across zoom levels. Surface the most urgent threat, explain unavailable orders, make alerts actionable with the sound off and keep the field visible at minimum resolution. |
| 3 | Professional sound, faction voices and music | Critical | Distinguish all three fleets and unit roles by ear. Integrate the score, mission dialogue, orders, positional effects and environment sounds. Verify captions, mute, priority, transitions and loudness. Check intelligibility on real speakers. |
| 4 | Terrain, environments and model refinement | High | Make the coast, roads, cover and bases legible. Improve materials, model scale and distant silhouettes. Inspect scenes on multiple maps and check the model library at different angles. |
| 5 | Advanced animation, destruction and physics | High | Exercise movement, recoil, factory rollout, progressive damage, building failure and debris responding to terrain. Verify fog, reduced flashes, lifetime budgets and simulation isolation. |
| 6 | AI strategy, naval warfare and balance | High | Exercise adaptive combined arms and pressure by sea. Compare both sides and all fleets in repeatable matches, investigate Crosswind bias and verify mission outcomes after changes. |
| 7 | Rendering optimization and stable 60 FPS | High | Measure 900 frames of the 1,000-unit battle at 1080p and 4K on the same GPU. Report world resolution, preset, mean and tail times. Target a 95th percentile of 16.7 ms or less. Check the simulation hash and visual quality. |
| 8 | Multiplayer lobbies, reconnect and replays | High | Show map and seat state, ready and rematch votes, recover a dropped seat including client restart, test peer agreement, and provide a read-only replay browser with playback, seeking and speed controls. |
| 9 | Campaign, tutorials, cinematics and progression | High | Ship a playable tutorial and a connected story across all three fleets with distinct missions, in-engine cinematics, objectives, saves and persistent completion. Verify victory, defeat and restart. |
| 10 | Accessibility, compatibility and release testing | High | Exercise remapping, contrast, scalable UI, motion and sound options, real installer payloads, native Linux and native Windows. Run the [first-play protocol](playtest/README.md) with ten people. Eight should independently deploy, earn income and order a counterattack within five minutes. |

## Evidence policy

Record the build, settings and test environment for each result. Automated scenarios, Wine tests and real-player observations are separate evidence. Record failures and follow-up work alongside passes. No claims of a release-ready build while required checks are outstanding.

## Alpha 7 implementation record • 20 December 2026

All ten workstreams have changes in the local `engine-2.0` build. The listening check in phase 3 and the native Windows and first-play checks in phase 10 still need people or equipment. This remains a playtest build.

| Phase | What changed | Verification |
| --- | --- | --- |
| 1 | Formation previews and orders use the same destinations. Ground, sea and air units reserve appropriate places. Idle traffic clears congested approaches. The interface reports failed waypoints. | 100 tanks reached distinct goals through a two-cell gap in 60.7 simulation seconds. A 112-unit group with 64 boats finished two routes in 50.3 and 40.1 seconds. |
| 2 | Group controls filter eight roles and four conditions. Hover explains the strongest compatible weapon, cargo, disabled time and interruptions. The debrief shows the bearing of visible incoming fire relative to its target, plus the time and actual model losses. | Exercised 12 filters at 960 × 640. A muted off-camera attack at tick 1075 produced a usable alert. The Harbor loss showed incoming fire from the east at 1:25 and HQ loss at 1:26. |
| 3 | Azure, Ember and Veil have calls for eight roles each. The mixer uses four score loops, location-dependent wind and surf, directional combat, aircraft flybys, priority channels and ducking. The campaign has 15 voiced camera sequences and five voiced endings. | All 150 WAVs loaded. Priority, panning, transitions, mute, clipping checks and Linux PulseAudio initialization passed. The compressed one-minute capture measured −17.9 LUFS integrated and −5.2 dB true peak. A human listening check on speakers and headphones is open. The 96 additional command lines and 20 story clips use synthetic speech. Units in a role share recordings. |
| 4 | Wet sand, surf, concrete, ore beds, cover and material response vary across the battlefield. Distant actors use simpler surface shading on the same animated geometry. | The OpenGL audit drew all 532 existing designs from two views at 1080 × 720. The minimum visible sample count was 39,466. This checks visibility. A per-model art review is a separate judgment. |
| 5 | Machinery, recoil, movement, production, damage and destruction share world-space animation. Debris arcs meet terrain, bounce or sink. Pose history resets on a seek. Reduced motion and reduced flash modes suppress distracting effects. | 13 moving rig probes, factory rollout, picking, camera orbit, fog, cleanup and debris tests passed. Collision treats irregular rocky ledges as one-cell faces. Debris has no effect on damage or movement. |
| 6 | AI coordinates pressure, defends expansions, assesses connected water, escorts scouts, reacts to threats and withdraws endangered ships. Crosswind ore access and approach cover were adjusted. | Two independent 720-game schedules gave identical CSVs. The Crosswind and Glasswater results below measure the tested openings. Competitive human balance remains unknown. |
| 7 | The renderer uses less expensive distant materials, filters small details and limits work on offscreen actors and effects. | Both native-resolution High benchmarks met the 16.7 ms p95 target. See measurements below. |
| 8 | Private lobbies display map, fleets, teams and ready state. A held seat survives a short disconnect or process restart. A read-only replay browser supports time jumps, rewind, perspective changes and 1×, 2× or 4× playback. | Graphical four-, eight- and mixed-seat clients agreed with the server. Real process restarts, live reconnection, rematch votes, journal recovery and replay seeks passed on loopback. A Linux server, a native Linux client and two Windows clients running under Wine agreed at tick 300 in the mixed match. Public internet latency has not been characterized. |
| 9 | The Silent Channel connects First Landing, Harbor Watch, Cinder Pass, Borrowed Voice and Daybreak. The tutorial is playable. Chapters have in-engine introductions, clickable objectives, checkpoints, persistent unlocks and local best times. | Each mission had a scripted victory and defeat with matching checkpoint continuations. The UI completed the five missions with normal orders, restored progress, opened the archive, sought in both directions and reproduced the finale hash `4928691645568208006`. |
| 10 | Remappable actions, UI scale, contrast, captions, larger dialogue, reduced motion and reduced flashes are available in Settings. The Linux installer, AppImage and unsigned Windows installer include the same audio bank. | All 18 CTest checks and both graphical resolutions passed. The Windows build ran in Wine. Native Windows and the ten-person first-play exercise remain open. |

### Battle timing

Linux x86-64, NVIDIA GeForce RTX 3070, driver 580.178.04, SDL offscreen, High, 100% world resolution. Each run includes 900 uncapped frames, 300 simulation ticks, 1,000 starting entities, combat, movement and GPU completion. Display presentation is excluded. Both runs ended with 829 survivors and hash `16195110995908870364`, matching the simulation-only run.

| Display | Mean FPS | Mean frame time | 95th percentile |
| --- | ---: | ---: | ---: |
| 1920 × 1080 | 121.24 | 8.25 ms | 10.12 ms |
| 3840 × 2160 | 81.70 | 12.24 ms | 14.54 ms |

These are results on one machine. They do not guarantee a minimum frame rate on other hardware.

### Strategy and balance

Crosswind Expedition results for completed games involving Ember used the same two terrain seeds as the earlier checkpoint.

| Seed | Alpha 6 Ember wins | Alpha 7 Ember wins |
| --- | ---: | ---: |
| 0 | 100 / 189 (52.9%) | 85 / 189 (45.0%) |
| 1 | 137 / 192 (71.4%) | 101 / 191 (52.9%) |

On Glasswater the naval opening won 34 of 72 games with 38 losses. The paired land opening won six, lost 65 and timed out once. The naval variant targeted the economy 58 times and met an interception in all 72 games. The large difference between those two openings warrants attention in human matches.

### Acceptance work still open

1. Use the [Windows checklist](tests/WINDOWS.md) and [PowerShell runner](tests/windows.ps1) on a native Windows PC. Check DPI, display changes, hardware drivers, input, audio and installation. Wine used software rendering and dummy audio.
2. Listen to combat, story dialogue, orders and alerts on speakers and headphones. Check recognition and fatigue with three fleets. A signal meter cannot establish intelligibility.
3. Run the [first-play protocol](playtest/README.md). Ten observations are missing. No player failures or successes have been recorded. The same eight of ten newcomers must independently deploy, bank income and order a counterattack within five minutes. Keep unobserved results blank.
4. Keep Alpha 6 available for its saves. Alpha 7 uses SESSION2, WATCH8 and TIDELINE-8. All peers need the same build. The [player guide](README.md) explains installation, access controls, trusted-network hosting, replays and verification commands.
