# Aurora Engine 2.0 · Tideline

**Alpha 4** is a standalone real-time strategy game for one or two players. Pick two of three fleets, defend a coastal base and raid your opponent on Glasswater Bay or Breakwater Bay. You can also build a map and inspect all 532 designs from the Aurora Studio library.

The client and server run independently of Preview 15, screen capture and any other game installation. Tideline has its own factions, balance, technology tree, AI and victory conditions. The art port covers Aurora's project meshes and shared movement rigs. The engine does not run the legacy simulation, campaigns, scenarios or animation event system.

## Play the alpha

Use a 64-bit x86 desktop with an OpenGL 2.1 compatibility driver and a display of at least 960 × 640. A 1440 × 810 window opens by default. Press **F11** for fullscreen. Use `--size 1280x720` to start smaller.

* **Windows** — Run `Tideline-Windows-x64-Setup.exe`. The installer adds Aurora Tideline to your Start menu and desktop. Uninstall via Installed apps. The alpha installer is unsigned.
* **Linux portable** — Run the following commands from the download folder.

```sh
chmod +x Tideline-x86_64.AppImage
./Tideline-x86_64.AppImage
```

* **Linux installed** — Run `sh Tideline-Linux-x86_64.run` and launch **Aurora Tideline** from Applications. The default location is `$HOME/.local/opt/aurora-tideline`. Add `--prefix "/path/to/empty folder"` to change it. Use `--verify` to check the archive without installing. To uninstall, remove the installation folder and the `aurora-tideline.desktop` entry under your user applications directory.

The Linux binaries were built on Ubuntu 24.04. They include SDL2 and SDL2_ttf. They use your system's OpenGL, C++ runtime, font, audio and window libraries. The AppImage extracts its contents on launch. If your distribution lacks compatible libraries, use the source build below.

## First match

1. Click the map name to switch between **Glasswater Bay**, **Breakwater Bay** and a saved custom coast. Choose **You** and **Rival** to cycle fleets. Set the AI to Regular, Veteran or Off, then press **Enter**.
2. **Expedition** starts with your mobile HQ selected. Press **D** on open ground. Click the first power building on the **Build** tab. When its meter fills, click **Place now**, then a green footprint. Click a card in progress to pause or resume. Right-click it to cancel and recover spent credits. Funding waits if you run short.
3. Build the refinery for a free crystal hauler. Add a troop producer and a vehicle factory. A shipyard needs coastal water. Keep the grid powered for full production speed and defensive fire.
4. Click **Units**. Use the arrows beneath the cards or scroll the wheel over the sidebar. Hover over a portrait for stats, special behavior, production site and missing technology. Click a card to train one, Shift-click for up to five, or right-click to remove one matching purchase. Select a producer to use its queue. Right-click ground to set its rally point.
5. Research advanced designs by building a lab. The fleet's special weapon needs 60 seconds of powered charge. Target visible terrain from **Support**.
6. To win Expedition, destroy or capture all opposing base structures and hunt down the remaining mobile HQs. Sentries and walls alone cannot sustain a base. **Rapid** starts with a working base, charges purchases immediately and skips additional research gates. Destroy the opposing HQ and any mobile replacements.

## Fleets

The [complete roster](Fleet-roster.csv) includes all 165 faction designs, with IDs for the model library. Counts include the three headquarters. Production and reload times are in ticks, with 20 ticks to a second. Damage is per base hit before bonuses, armor and special effects.

| Fleet | Units | Structures | Construction order | Advanced weapon |
| --- | ---: | ---: | --- | --- |
| Azure | 36 | 24 | Turbine, Refinery, Garrison, Foundry, Optics lab | Storm front strikes a cluster of sites |
| Ember | 35 | 20 | Kiln, Smelter, Drill hall, Steelworks, War lab | Ashfall leaves hazardous ground |
| Veil | 27 | 23 | Flux cell, Siphon, Academy, Shaper, Mind lab | Neural lock disables enemies |

* **Azure** haulers recall to powered refineries. Combine the Sunlance's chain attack with a spotter or a Lifeline to heal nearby infantry.
* **Ember** haulers carry 450 crystals. Use the Forge to speed vehicle production and field Long fuse bombardment vehicles behind Juggernauts with twin salvos.
* **Veil** recruits infantry quickly. Train Conduits to break enemy orders, support them with shield emitters and deploy a Mesmer to disable vehicles.

Transport infantry by selecting them and right-clicking a friendly unit with seats. Move the transport to open ground or close to shore, select it and press **U**. Occupants are lost if the transport is destroyed. Select an engineer and right-click an enemy building to capture it after one uninterrupted second. Fixed-wing aircraft accelerate out of parking, circle a move destination and make forward firing passes. With a plane selected, right-click a friendly airstrip to reserve a landing place nearby. **X** recalls it to a nearby strip, as does losing an explicit attack target. Without a usable strip it circles until redirected. Helicopters, jump troops, the Overcast airship and Halo retain hover capability.

The high graphics setting adds wing trails, textured grass and cliffs, projected aircraft shadows and layered combat effects. Each map's coastline sets the water depth. Switch to **Economy** in Settings to reduce the graphics load.

| Action | Control |
| --- | --- |
| Select, group select, add or remove | Left click, drag a box, hold Shift |
| Move, attack or direct a hauler to crystals | Right-click the destination or target |
| Deploy or pack the HQ, entrench or release a rifle squad | D |
| Toggle repairs on a damaged structure | F |
| Attack-move, stop, show ranges | A then left click, X, R |
| Unload passengers | U |
| Browse cards | Wheel over the sidebar or arrows below the cards |
| Assign and recall groups | Ctrl + 1–9, then the number. Tap twice to center |
| Pan | Arrows, middle drag, edge scroll or drag on the minimap. Left Shift speeds up keyboard scrolling |
| Rotate, tilt and zoom | Q/E or Ctrl + middle drag, wheel to zoom around the cursor |
| Center base, cycle sidebar tabs | Space or Home, Tab |
| Cancel placement or a targeted command | Right click or Esc |
| Pause, save, load in solo games | Esc or P, F5, F9 |

**Settings** saves fullscreen, detail, audio, scrolling and speed. Choose Economy graphics for slower machines. Multiplayer keeps running while the menu is open.

## Model library

Choose **Model library** on the main menu. Type an ID such as `MTNK`, `E1` or `YACNST`, or browse using the arrow keys. Zoom with the wheel and orbit by dragging the middle button. Choose a team color and a motion. The buttons exercise the parts each design supports. A static prop has no walking or attack cycle.

Choose **Place in map editor** to use the model as a brush. Choose its owner on the sidebar. Play the draft to see the design in the world. The 532 designs include 165 fleet designs, 10 scenario structures, 53 unarmed vehicles, civilians and wildlife, 3 projectile models and 301 scenery models. Noncombatants and scenery stay out of military queues.

## Maps and profiles

Breakwater Bay is an adaptation of Aurora's own temperate map. It keeps its two coastal starts, roads, cliffs, trees and resource fields on a smaller grid. The built-in version needs no extra files. To launch with another native map, use `--map /path/to/file.tide`. This selects it for the next skirmish. Use **Save map** to persist edits.

The optional `python3 tools/coast.py ../maps/aubay.yro Breakwater.tide` converter supports the terrain IDs and literal packets written by Aurora's `studio/coastal_map.py`. It accepts that export as a plain scenario or a single-map unencrypted YRO. It samples the playable center, flattens elevations to traversable ground or obstacles, and clears building space at the two starts. Arbitrary legacy maps, campaign triggers and imported rule sets are unsupported.

Use **Map editor** to paint the 64 × 44 grid. Place two base markers at least 20 cells apart. Each base needs clear grass, road or sand extending five cells to each side, two above and four below its marker. Keep an open land route between them and reachable crystals within 12 cells of each. Use **Ctrl+Z** to undo a stroke, **Ctrl+S** to save and **Test skirmish** to play the draft. A saved map enables **Custom coast** on the main menu.

One custom map (`coast.tide`), one solo game (`sorties.save`) and `settings.cfg` live under the SDL user profile. The typical paths are `$HOME/.local/share/Aurora/Tideline` on Linux and `%APPDATA%\Aurora\Tideline` on Windows. Pass `--profile PATH` for a separate profile. Copy a map elsewhere before replacing it. Saves replay accepted orders and verify the resulting state, so long games take longer to load. Earlier terrain-only maps load. Maps with overlapping objects or unsuitable footprints can fail validation. Alpha 4 uses WATCH5 replays and preserves earlier save files, including Alpha 3’s `fleets.save`. Use the matching older build to reopen them.

## Private multiplayer

One server handles one match for two clients using the same build. The flight changes require protocol `TIDELINE-5` on all three machines. Start a server with one of the following commands.

```sh
./Tideline-x86_64.AppImage --server
$HOME/.local/opt/aurora-tideline/AppRun --server
./tideline-server --bind 127.0.0.1 --port 48900
```

On Windows, run `tideline-server.exe` from the installation directory. The default address is loopback. Use `--bind` with your computer's LAN or VPN IPv4 address for another player. Use `--bay` for Breakwater Bay or `--map /path/to/coast.tide` for a custom map. Both clients receive the map from the host.

In **Multiplayer**, use Ctrl+A to clear the address and type the server's IPv4 address and TCP port, for example `127.0.0.1:48900` on the same PC. You can also pass `--connect 127.0.0.1:48900` on launch. The first player takes the west side on the default map. The server defaults to Rapid with Azure and Ember. For Expedition with Veil versus Ember, add `--expedition --crews 2,1` after any `--map` option. The IDs are 0 for Azure, 1 for Ember and 2 for Veil. The server validates orders by issuing side and sends accepted commands and a state checksum every tick. Leaving ends the session. Start another server for a rematch.

Use a trusted network or a private VPN. This alpha has no account service, transport encryption, reconnection or public matchmaking. Each client simulates both sides. Fog of war is enforced by the interface and targeting rules. The server does not hide the full simulation from a modified client.

## Build from this directory

Run the following commands from `engine2/`. Keep the sibling `studio/` directory, `packaging/geometry/` archives and the root roster, shaders and textures together as supplied in the source ZIP.

Use a C++17 compiler, CMake 3.19 or later, OpenGL headers, SDL2, SDL2_ttf, Python 3 and Pillow. A C++ compiler on the build host bakes the shared artwork, including when cross-compiling. On Debian or Ubuntu the development packages include `build-essential cmake libgl-dev libsdl2-dev libsdl2-ttf-dev python3 python3-pil`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
(cd build && ctest -C Release --output-on-failure)
./build/tideline
```

To reuse the same baked directory for multiple builds, run `python3 tools/art.py /path/to/art` and add `-DAURORA_ART=/path/to/art` at configuration time. For edits, use the normal automatic bake with `-DAURORA_OVERRIDES=/path/to/exports` containing replacement `.aumesh` files named for their model IDs. Keep the original part tags and hinges for animation.

For a headless server, configure with `-DBUILD_CLIENT=OFF`. This build needs only the compiler, CMake, sockets and threads. On Windows, build with a 64-bit toolchain and matching SDL2 and SDL2_ttf development libraries. Provide `SDL_INCLUDE`, `SDL_LIBRARY`, `TTF_INCLUDE` and `TTF_LIBRARY` as CMake cache paths if needed. Copy the matching runtime DLLs next to the client. The tested Windows build uses MinGW-w64 with POSIX threads and static compiler runtimes.

## Checks for developers

* `./build/tideline --audit-models --size 960x640` checks rendered geometry at two angles for all designs. It also compares depth between frames for 13 representative moving rigs.
* `tide-tests` covers movement, economy, ownership, fog, combat, replay, the AI fixed-wing flight, group landings, obstructed approaches and a 1,000-entity simulation. CTest also runs a two-client TCP session in each starting mode that includes rejected orders for opposing units.
* `./build/tideline --smoke --size 1920x1080 --profile /tmp/tideline-run1` needs a new, empty profile and a working OpenGL context. It drives the interface, verifies both victory outcomes and writes lossless frames. On a compatible headless Linux setup use `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy`.
* For a full network test, launch a default server, then two clients with `--smoke --connect 127.0.0.1:48900` and distinct fresh profiles. Compare each `net-result.txt` with the final server line.
* `--benchmark --size 3840x2160 --profile /tmp/tideline-bench` times 90 rendered frames after ten warm-up frames. It turns the camera over a synthetic 1,000-entity scene. The measurement includes drawing and GPU completion, and excludes simulation and display swaps.
* Use `--battle-benchmark` for 900 measured frames with the same two armies as `tide-tests`. It includes 300 ticks of movement and combat with three frames per tick. Compare the surviving count and hash with `tide-tests` to check that rendering did not change the simulation. Both benchmarks run uncapped in a hidden window.

Run the graphical regression suite with `python3 tests/visual.py ./build/tideline ./build/tide-tests` on Linux. It uses temporary profiles, runs both smoke scenarios and compares the 1080p and 4K battle hashes with the simulation-only result.

Regenerate `Fleet-roster.csv` with `./build/tide-tests --roster > Fleet-roster.csv`. The simulation checks construct each fleet's full technology tree with extra starting credits and verify training, queue cancellation, boarding, targeting, repair, detection and replay.

To package on an x86-64 Ubuntu builder, install NSIS and squashfs-tools. Put the two Windows x64 DLLs in the Windows build directory. Run `python3 packaging/bundle.py dist --linux build --windows build-win`. Either platform may be omitted. To also create the AppImage, add `--appimage-sdk PATH` pointing to the pinned uruntime 0.8.5 lite executable named `uruntime` and `uruntime.LICENSE`. The script checks both digests and generates SHA-256 checksums for the output.

The two bundled typefaces are DejaVu. See the notices in `assets` for the fonts, SDL2 and SDL2_ttf. Packaged builds include extra library notices.
