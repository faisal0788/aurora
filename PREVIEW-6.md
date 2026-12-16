# Aurora · Preview 6

Scope for this pass is phases 1 through 3. Preserve the host's rules, visibility, input timing, faction colours, camera, reduced-motion mode and Economy mode. Work from the local Preview 5 renderer. UI and audio redesign, packaging and publication are separate phases.

## 1. Gameplay quality assurance

- [x] Play skirmishes to a recorded result with the Allies, Soviets and Yuri.
- [x] Inspect movement, flicker, clipping, camera alignment, selection, orders and placement.
- [x] Check longer battles, campaign play and the Windows build. Document the environment and limits of each result.

## 2. Animation

- [x] Introduce authored Blender poses, verify their export and blend them with live actions.
- [x] Improve infantry running, crouching and reactions. Differentiate idle motion.
- [x] Refine vehicle movement, landing and deployment.
- [x] Animate factory production and machinery in response to game state.

## 3. Battlefield immersion

- [x] Extend wreckage and environmental damage.
- [x] Refine smoke, fire, debris and weather.
- [x] Animate visible civilian activity.
- [x] Connect environmental lighting to local conditions.

## What changed

The live renderer mixes nine authored Blender actions with distance-driven foot placement. Running, dropping into cover and recovering from a hit now have independent timing. The GI, Conscript, Initiate, engineer and civilian scenes supply the motion curves. Other compatible characters share those curves. Special poses, animal rigs and aircraft keep their own movement logic.

The vehicle body transfers weight as it brakes. The wheels and track links use the scale of the model. Landing gear absorbs a touchdown below the fuselage. All three deployment rigs extend four stabilizers beyond the moving axles. Factory inspection heads travel above the shutter and respond to production, damage and power. Maintenance workers move independently.

The presentation keeps up to 48 debris sites and 128 scars. Chassis parts last up to 90 seconds, timber 120, foundations 180 and scorched terrain 210. The oldest entries can expire sooner when the pool fills. Rebuilding clears damage at the new foundation. Stumps only follow confirmed destruction. Debris adds no gameplay obstacles.

Workers and pedestrians use the colour pass after selection. The walker routes cover suitable visible frontages from six urban building families. Obstructions, heavy damage and loss of sight suppress them. Rain affects the wind, steam, embers and water rings. Visible fires, factory lights and urban windows share a six-light budget. Economy mode omits decorative personnel and extra lighting. Reduced motion disables moving layers and debris.

## Silhouette correction

The field renderer now records the visible model at each pixel. Crease shading and short light samples stay on that model as the camera zooms in. Terrain keeps its cast and contact shadows. The shading buffer is independent of the mouse selection buffer so placement still reads the underlying ground. High quality uses two extra bytes per render pixel, about 16 MiB at 3840 × 2160. Economy skips the buffer.

The regression test freezes real shadows while drawing the scene with and without the models. The extended test checked all 532 registered meshes at two camera angles. The ground outside each silhouette matched within one colour level. The 4K coastal skirmish, quality switches and airborne shadow checks passed on Linux. The corrected Windows build was cross-compiled only. The performance measurements below predate this correction.

## Verification

The first pass used the local Preview 5 build. The Preview 6 rematches ran during development. Focused tests covered subsequent changes to the supports and closing a window. Test drivers used disposable profiles and the host’s real game rules. The opening order deployed the MCV, placed power and a refinery and tested the camera. The AI then attacked the base. Defeats here are intended outcomes of the script.

| Local faction | Initial defeat tick | Preview 6 defeat tick |
| --- | ---: | ---: |
| Allies | 15,933 | 12,570 |
| Soviets | 15,100 | 22,773 |
| Yuri | 11,430 | 14,729 |

These were independent games. In the second Soviet run the refinery remained at 19% health for several thousand ticks. I moved the remaining group and sold that last building via the sidebar. The host then registered defeat. The tick counts show the duration of each run. Use the saved-game comparison below for gameplay consistency.

- The 3840 × 2160 coastal skirmish passed placement, yard selection, zoom and rotation. The 1920 × 1080 factory test reached dispatch.
- The final stability test examined 3,276 presentations. The yard, power plant, refinery and miner kept consistent scales with zero missing on-screen observations. The miner travelled through 224 measured positions.
- Selection passed with both camera lenses. Infantry health strips cleared the heads in standing, deployed and rotated views. The miner cargo indicator went from empty to 30%, 70%, full and back to empty.
- Aircraft shadow checks covered 19 models in 228 measurements. Camera scrolling, quality changes, the campaign menu, sale, combat and order-line tests passed. All 532 model inspection frames were distinct and stayed inside their bounds.
- Joint blending, foot contacts and attachments passed across the infantry and animal test sets. All nine action curves rebaked from five saved scenes to a byte-identical header. The four landing gear sets and three workshop rigs passed the packed geometry checks. The minimum tested stabilizer clearance was 4.96 model units.
- The offscreen renderer test verified that civilians leave selection IDs unchanged. Hiding the terrain shut off the test light and civilian. Reusing a foundation cleared the intended site after 73 seconds of simulated time and kept its neighbour.

- I started both Allied and Soviet campaigns, let the introductions finish and checked the first playable scenes with camera rotation, zoom and reset. Full mission completion, later missions and multiplayer remain untested.

### Game state

Two separate replay comparisons ran the same saved skirmish with Aurora off, on and off again. In each set the three raw audit files were byte-identical. The audit covers nine checkpoints over 240 simulation frames, with 133 object records at each checkpoint. It verified selection, MCV deployment and a group order. Eleven of twelve selected units moved in each run. This is evidence for that opening sequence only.

### Window handling and platforms

I ran the native Linux build on an RTX 3070 and cross-compiled the Windows executable with MinGW. The Windows build ran on Wine with software OpenGL in an isolated desktop. Its 371 imports resolved and its mesh file matched Linux byte for byte. The initial Windows run could not use the optional FFmpeg recorder. I used external screen captures. The comparison video uses the Linux renderer.

An early Windows test timed out after Alt+F4 during play. The normal pause and quit route exited cleanly. I changed window close and Alt+F4 during play to open the game's pause menu. A Linux test injected a window-close event, paused and resumed. The Wine rerun used Alt+F4, confirmed abort, returned to the lobby and exited with code zero through the main menu. Native Windows hardware and Windows performance remain unverified.

### Rendering measurements

One short offscreen run per configuration with 192 actors, 80 frames and five warm-up frames. The figures below are milliseconds per frame on this GPU and include the scene renderer. They exclude the host simulation, presentation to a monitor and video encoding. Small differences are within typical run-to-run variation. No OpenGL errors were recorded.

| Scene | Preview 5 | Preview 6 |
| --- | ---: | ---: |
| Infantry, 1080p native | 4.55 | 4.24 |
| Infantry, 1080p High | 9.71 | 9.48 |
| Infantry, 4K High | 9.65 | 9.72 |
| Infantry, 1080p Economy | 1.36 | 1.33 |
| Trees, 1080p native | 11.15 | 11.17 |

### Repeating the checks

Run the following commands from a configured Linux checkout. The skirmishes share a disposable profile, so run them sequentially. The endurance test waits for the actual result screen. An AI stalemate can reach the watchdog timeout.

```bash
python3 build.py --test
AURORA_ALL_SILHOUETTES=1 bash tests/motion.sh
bash tests/close-match.sh --quick
for faction in Americans Russians YuriCountry
do
    FIELD_SIDE="$faction" bash tests/endurance.sh --quick
done
bash tests/stability.sh --quick
bash tests/air-shadows.sh --quick
bash tests/coast.sh --dispatch --quick
bash tests/coast.sh --4k
python3 build.py
```

The 60-second motion comparison uses matched, staged views from the two local renderers. It slows deployment and advances the presentation clock for the 80-second aftermath examples. The separate skirmish sheet and 4K coastline image are actual gameplay captures. The editable pack contains the five Blender scenes, the exporter, the generated header and instructions.

This source checkpoint includes the outline correction. The packaged releases and installers remain at Preview 4.
