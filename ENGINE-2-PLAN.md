# Aurora Engine 2.0

This branch starts at the public Preview 15 commit, 18b6276. Keep Preview 15 available while developing the independent engine in [engine2](engine2/). The deliverable is a native 64-bit RTS for Windows and Linux. Its first game is Tideline, an original coastal skirmish. A player must be able to install, build a base, harvest resources, train a force and fight without an existing game installation.

## Engineering goals

The simulation owns the world and exposes visible state to the renderer. Use fixed ticks and integer game state, with interpolation in the OpenGL presentation. No screen capture, emulator, legacy guest memory or original data archives may be needed. Keep the camera, readable command feedback and animated battlefield that motivated Aurora. Keep software and original assets separable. The earlier renderer's scene inputs currently include host headers, captured draws, pixel coordinates and original datasets. Port the useful rendering techniques behind a new world interface instead of bringing in those dependencies.

## Delivery plan

1. **Foundation.** A native 64-bit build with a playable 3D coastal battlefield, camera and independent scene data.
2. **Control.** Select units singly and in groups, issue commands, route around obstacles and retain control while turning or zooming.
3. **Economy.** Place buildings, manage power, gather resources, unload, construct and train units.
4. **Combat.** Resolve weapon range, projectiles, damage, destruction, victory and defeat.
5. **Combined arms.** Add infantry, aircraft, naval units and active special abilities with distinct movement rules.
6. **Opponents.** Run an AI opponent under visibility rules and draw fog of war.
7. **Game shell.** Supply menus, persistent settings, local saves and a functional map editor.
8. **Networking.** Run synchronized multiplayer with a self-hosted dedicated server. Compare state checksums across peers.
9. **Delivery.** Optimize, benchmark, exercise actual gameplay and deliver separate standalone Linux and Windows installers.

## Verification

Test a playable match from an empty profile, obstruction and unit control, resource and combat cycles, map editing, deterministic replay, hidden targets, multiplayer and installation. Report what ran on each platform. Keep measurements distinct from performance promises, and leave the Preview 15 distribution and user profiles untouched.

## Alpha 1 verification · 17 December 2026

All nine milestones have a working implementation in code commit `2524d56`. The scope is a standalone game with one coastal scenario and an editable map slot. Azure and Ember share five mobile unit types, eight building types and three support abilities. The [play and build guide](engine2/README.md) covers both platforms.

| Phase | Result |
| --- | --- |
| 1 | Built native Linux and Windows x86-64 programs from an isolated copy of `engine2`. Rebuilt the Linux game from the standalone source ZIP. The client draws the coast, units, structures, terrain and interface directly from its own world. |
| 2 | Tested box selection, group recall, pointer-anchored zoom, orbital rotation, tilt, picking after rotation, issuing a move and routing around a blocked area. |
| 3 | Exercised automatic harvesting and unloading, income, building footprints, construction, production, cancellation, refunds and power loss. |
| 4 | Checked projectile travel before damage, repairs, destruction, victory and defeat. The scripted player won a skirmish with regular orders at tick 1,928 and replayed that victory from its save. |
| 5 | Trained and moved ground, naval and air units. Verified aircraft can share a ground unit's cell and keep separate air positions. Tested support cooldowns and power requirements. |
| 6 | Tested explored and currently visible cells and rejection of attacks on hidden targets. The AI defeated the player in the UI defense test at tick 2,593. |
| 7 | Drove the interface with SDL events from new profiles. Changed a setting, painted terrain, saved a custom map, started a skirmish on it, saved, returned to menu and reloaded the same game state. |
| 8 | A Linux server and two clients, one Linux and one Windows under Wine, rejected cross-player orders in the short test. Two full loopback tests including one from installed packages ended at tick 961 with 26 accepted commands. Both clients and the server agreed on state hash `6486619792025097584`. Also built a server-only target with graphics disabled. |
| 9 | The Linux installer passed at 960 × 640 and 1920 × 1080. The Linux AppImage passed at 3840 × 2160. The Windows installer, installed game at 1920 × 1080, server startup and uninstaller passed under Wine in a separate prefix. Uninstall preserved the profile. A damaged Linux archive failed verification. The simulation suite passed with AddressSanitizer and UndefinedBehaviorSanitizer. |

### Performance and determinism

Linux measurements used Ubuntu 24.04, a Ryzen 7 7700X and a GeForce RTX 3070. Camera culling, reduced detail with distance, cached scenery, movement fields and spatial lookups are active. In an isolated run the simulation averaged 0.43 ms per tick across 300 ticks, with a 50 ms tick budget.

The packaged client ran two opposing armies with 1,000 initial entities for 300 ticks and 900 measured frames. Each frame includes rendering and GPU completion. The test uses a hidden window with no vsync, display swaps or frame limiter. These results measure one scripted workload on one computer.

| Resolution | Mean frame throughput | 95th percentile frame time |
| --- | ---: | ---: |
| 1920 × 1080 | 295 frames/s | 5.74 ms |
| 3840 × 2160 | 276 frames/s | 5.44 ms |

The Linux simulation-only run, both graphical resolutions, the Windows simulation and the Windows 1080p graphical run under Wine all finished with 885 survivors and state hash `15021231955250222551`. The benchmark reveals both sides in the renderer while preserving simulation fog. Run `tests/visual.py` from the guide to repeat the comparison.

### Alpha 1 scope and remaining validation

This is a playable standalone alpha. Preview 15 remains a separate project. Tideline has its own rules, artwork, maps and save format. There is no migration of Preview 15 campaigns or content. The network tests used two local peers. Public internet hosting, high latency, native Windows hardware, additional Linux distributions and other GPU vendors remain unverified. The Windows installer is unsigned. Use a trusted private network for multiplayer.


## Alpha 2 · 17 December 2026

Code commit `b535359` adds the shared studio library and Expedition to the standalone client and server. See the [guide](engine2/README.md) for controls, build requirements and save compatibility. The earlier Alpha 1 figures describe the previous renderer and workload.

### Rules and faction consistency

The high-level reference review covered ownership, factory selection, prerequisites and queue behavior. All simulation code here runs in Tideline. The reference executable, captured frames and generated decompiler output are absent from the standalone build. The comparison checks internal consistency across players, replays and builds. It does not establish behavioral equivalence with the legacy game.

| Area | Implementation and checks |
| --- | --- |
| Fleet ownership | `src/sim.hpp` defines the three fleet rules. `src/catalog.hpp` maps their art. Each 19-role roster resolves to the intended role. All six opposing fleet combinations pass on both sides of the map. |
| Economy | Orders check ownership, production source, prerequisites and power. Tests cover staged payment, insufficient funds, hold, refund, free refinery delivery, repair, sale and capture interruption. |
| Combat | Tests cover infantry cover, differentiated weapons and powers, aircraft landing, automatic harvesting and both victory outcomes. The three computer-controlled fleets beat an idle opponent and reproduced their final states on replay. |
| Multiplayer | Both starting modes passed the two-client integration test. The full cross-platform Expedition match finished at tick 1,736 after 35 accepted orders. Both clients and the dedicated server reported `11657650895798739777`. |
| Save and network version | `WATCH3` replays use `expedition.save`. The protocol is `TIDELINE-3`. Both peers need the same build. The editor loads older terrain-only maps and writes `TIDE2`. |

The installed Rapid clients and server agreed at tick 972 after 26 accepted orders, with hash `7943920541170839746`. Both multiplayer runs used loopback with Linux and Windows clients on the same host.

### Art and presentation

A clean build from the source archive imported all 532 projects from the compressed mesh exports. The result contains 9,530,916 packed vertices and 5,959,163 triangles. The exported `fleet.dat` matched the local Preview 15 project output byte for byte, with SHA-256 `df9bf54aac21891722e0751d0e05177b68f704c58809b7a441c2bf614483533c`. This comparison checks the exported geometry only.

The port uses the studio's nine gesture curves, procedural rigging and keyed parts. The world supplies motion, facing, damage, production and flight state. All 532 designs round-tripped through a custom map and rendered with visible geometry at two angles on Linux and under Wine. A fixed-camera depth test also detected movement in 13 representative rigs. These checks cannot certify every joint or legacy event. Multiple designs share roles and civilian scenery is static.

### Standalone performance and delivery

The 1,000-piece skirmish ran for 300 ticks and 900 measured frames on a GeForce RTX 3070. Both Linux graphics runs and the Linux and Windows simulation tests ended with 875 survivors and hash `17363609879499842488`. The benchmark includes GPU completion and excludes display swaps. Frame rates depend on the scene and hardware.

| Resolution | Mean throughput | 95th percentile frame time |
| --- | ---: | ---: |
| 1920 × 1080 | 66.1 FPS | 15.85 ms |
| 3840 × 2160 | 36.7 FPS | 29.51 ms |

The Linux installer passed at 960 × 640 and 1920 × 1080. The AppImage passed at 3840 × 2160. The Windows installer, server startup and client at 1920 × 1080 passed under Wine. Uninstall removed the installed files and preserved the test profile. The Linux simulation passed AddressSanitizer and UndefinedBehaviorSanitizer. The extracted source ZIP rebuilt the same art, and its three CTest cases and graphics audit passed. Native Windows hardware, public internet matches, other GPU vendors and additional Linux distributions remain untested.

## Alpha 3 · Fleet roster and Breakwater Bay

[Installation and controls](engine2/README.md) cover the new card pages, transports and map selection. Alpha 3 has 165 playable military designs. The remaining 367 Studio entries are scenario objectives, civilians, wildlife, unarmed vehicles, projectiles and scenery. The simulation uses Tideline's own mechanics and balance. Designs share underlying roles and abilities.

| Fleet | Trained designs | Construction cards | Deployed headquarters |
| --- | ---: | ---: | ---: |
| Azure | 36 | 23 | 1 |
| Ember | 35 | 19 | 1 |
| Veil | 27 | 22 | 1 |

* The fleet test deploys a headquarters, builds the full technology tree and runs each training queue with extra starting credits. A separate rendering check visited the 162 sidebar cards across all fleets. Tests include refunds, boarding, passenger loss, delayed attacks, detection, healing and replays.
* The roster CSV is generated from the simulation. The content test verifies its 165 unique model IDs and compares the embedded map to conversions of the Aurora Studio export and its packaged copy. It also rejects a truncated package.
* The two-player Breakwater Bay adaptation samples a 64 × 44 area, maps elevations to obstacles and clears deployment footprints. It supports skirmishes and private multiplayer. The converter covers the Aurora Studio temperate exporter. General legacy scenario loading, campaign scripting and exact terrain reproduction are outside its scope.
* Alpha 3 uses WATCH4 saves in `fleets.save` and the TIDELINE-4 network protocol. Keep the matching older client to open older saves.

### Checks and limitations

The four Linux CTest cases passed. The Windows test executable passed under Wine. The 60-tick cross-platform tests exercised Rapid and Expedition, including Breakwater Bay. In a complete Rapid match with both installed clients, the Linux server, Linux client and Windows client under Wine agreed on tick 972, 26 accepted orders and state hash `4624400537236043278`. These sessions used loopback.

The Linux installer passed at 960 × 640 and 1920 × 1080. The AppImage passed at 3840 × 2160. The Windows installer, 1080p client and uninstaller passed under Wine, preserving the profile. Both platforms drew all 532 models at two angles and detected movement on 13 representative rigs. These tests check coverage and determinism. They do not establish competitive balance or certify every animation. Native Windows and internet play remain untested.

The Linux battle benchmark on a GeForce RTX 3070 started with 1,000 entities. After 300 ticks and 900 measured frames, 881 survived with hash `6553701446825905161`, matching the Linux and Windows simulation runs. The test includes GPU completion and excludes display swaps.

| Resolution | Mean throughput | 95th percentile frame time |
| --- | ---: | ---: |
| 1920 × 1080 | 65.8 FPS | 16.03 ms |
| 3840 × 2160 | 36.8 FPS | 28.91 ms |

## Alpha 4 · Aircraft and battlefield detail

Fixed-wing movement now runs on the authoritative 20 Hz simulation. Jets steer toward a target, fire inside a forward cone, continue past it and bank for another pass. They circle move destinations. An explicit attack ending or a stop order requests an airstrip, and a right click can select a specific one. Planes reserve nearby parking, divert when obstructed and circle if there is no usable strip. They use open ground near the strip for landing. Runway traffic control, fuel and rearming are outside this change. The flight model changes attack timing and how long aircraft are exposed to defenses. Competitive balance needs more playtesting.

The renderer uses the existing Aurora materials for grass, dirt and rock. Coastal depth, vegetation shading, concrete aprons and mineral beds follow the map. Fixed-wing models bank and leave short wakes at altitude. The high graphics setting uses a single projected shadow under airborne models. Aerial hits and smoke render above the ground. Breakwater Bay footage used scripted commands against Veteran AI. Both versions of the comparison use corresponding game times and slightly different camera framing on the last pass.

Alpha 4 uses TIDELINE-5 for network matches and WATCH5 for replays in `sorties.save`. Use Alpha 3 to open saved games in `fleets.save`. See the [guide](engine2/README.md) for controls and setup.

### Validation

- All four Linux CTest cases passed. New tests cover all nine fixed-wing designs, sustained motion, map corners, helicopter hover, forward attacks, return after target loss, six simultaneous landings, a blocked parking spot and loss of an airstrip. Linux simulation tests also passed AddressSanitizer and UndefinedBehaviorSanitizer.
- The Linux installer passed the 532-model graphics audit and 13 sampled animation checks. The Linux AppImage and installed Windows client under Wine completed the 1080p skirmish tests. Uninstall preserved the test profile.
- The installed clients and Linux server completed a Rapid match over loopback with the same 28 accepted orders and hash `11677757177971766349` at tick 1062. The Windows client ran under Wine. Native Windows and public internet play remain untested.
- A 1,000-entity benchmark on an RTX 3070 ran for 300 ticks and 900 frames. The render and simulation tests agreed on 881 survivors and hash `6553701446825905161`. These tests include GPU completion and exclude display swaps.

| Resolution | Mean throughput | 95th percentile frame time |
| --- | ---: | ---: |
| 1920 × 1080 | 62.5 FPS | 17.13 ms |
| 3840 × 2160 | 35.0 FPS | 30.57 ms |

## Alpha 5 · Commanders, counters and alliances

Tideline now supports two through eight seats. Open **Players & teams** for a solo game or use `tideline-server` for a private match with any combination of human seats and bots. Teams are chosen before launch. An eliminated player can follow their allies. Crosswind Basin supports generated starts, both starting modes and custom edits. Glasswater and Breakwater remain available for duels.

- The 165 fleet designs use eight armor classes, 17 armed weapon profiles and a separate unarmed profile. The HUD, AI and [roster](engine2/Fleet-roster.csv) use the simulation's counter table. Specialists include shield and repair support, detection, disruption, life steal and chain attacks.
- Bots scout, remember sightings, counter observed threats, build outposts and assemble attack groups. Each seat has three difficulty choices and four strategies. Harvesters divide seams and use all twelve refinery berths. Scouted resources allow longer-range refinery placement.
- The client, editor, replay and authoritative server carry the same seat, fleet, alliance and strategy settings. Network games use TIDELINE-6. WATCH6 solo saves use `alliances.save`. Earlier maps load. Retain Alpha 4 for `sorties.save`.
- The [guide](engine2/README.md) covers the new settings, hosting and balance tools. The standard league, expanded team schedule and fresh-seed validation all run on the simulation used in the game.

### Validation

The final schedules contained 8,424 distinct games after removing 216 mirrored team fixtures common to the standard and extended schedules. Of these, 8,300 finished by tick 9,600. The remaining 124 were still running at the measurement limit. There is no eight-minute cutoff in player matches. Win rates count only decided games involving that fleet.

| AI test | Games | Azure | Ember | Veil |
| --- | ---: | ---: | ---: | ---: |
| Standard duels | 2,304 | 46.7% | 53.0% | 50.2% |
| Duels on four additional Crosswind seeds | 2,304 | 47.7% | 50.0% | 52.3% |
| Single-fleet teams across 2v2, 3v3 and 4v4 | 3,456 | 59.4% | 42.7% | 47.9% |

In the expanded team test, the first bank won 49.3% of decided games. Faction balance still varies by mode. In 4v4 Expedition, Azure won 71.4% of its decided games when every commander on the same team used the same fleet. Human play and mixed-fleet strategies need separate evaluation. All fleet designs passed construction or training checks. The automated commanders used only a subset of the roster.

- All nine Linux CTest cases passed, including 144 games covering odd-sized free-for-alls and mixed-fleet teams. Linux simulation checks also passed AddressSanitizer and UndefinedBehaviorSanitizer.
- The Linux installed client passed the 532-model two-angle audit and 13 animated rig checks. The AppImage and installed Windows client under Wine completed skirmish tests. The Windows installer and uninstaller preserved a separate test profile.
- Four, eight and mixed-seat graphical sessions agreed with the server. Linux and Windows clients under Wine also agreed in a full loopback duel ending at tick 1,062 with 28 accepted orders and state checksum `15206609637339120301`. Native Windows hardware and an external internet connection were unavailable.
- On the test RTX 3070, the 1,000-piece benchmark averaged 59.2 FPS at 1080p and 35.0 FPS at 4K over 900 frames. Other tests ran concurrently. Both resolutions and the headless run ended at tick 300 with 830 survivors and checksum `16668259990512668419`.
