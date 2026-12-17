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

### Scope and remaining validation

This is a playable standalone alpha. Preview 15 remains a separate project. Tideline has its own rules, artwork, maps and save format. There is no migration of Preview 15 campaigns or content. The network tests used two local peers. Public internet hosting, high latency, native Windows hardware, additional Linux distributions and other GPU vendors remain unverified. The Windows installer is unsigned. Use a trusted private network for multiplayer.
