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
