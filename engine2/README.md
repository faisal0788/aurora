# Aurora Engine 2.0 · Tideline

**Alpha 2** is a standalone real-time strategy game for one or two players. Pick two of three fleets, defend a coastal base and raid your opponent on Glasswater Bay. You can also build a map and inspect all 532 designs from the Aurora Studio library.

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

1. Choose **You** and **Rival** to cycle fleets. Choose **Regular**, **Veteran** or **Off** for the computer opponent. Press **Enter**.
2. **Expedition** starts with a selected mobile HQ. Press **D** on open ground to deploy. In **Build**, click **Turbine** and let the meter fill. Click **Place now**, then left-click a green footprint. Click a card in progress to pause or resume. Right-click it to cancel and reclaim spent credits. Funding waits if credits run short.
3. Build a **Refinery** to receive a free Prospector. It gathers crystals and unloads automatically. Add a **Garrison**, then a **Foundry**. The **Shipyard** needs coastal water. The **Airstrip** and **Lab** require a Foundry. Add Turbines to keep production and defenses powered.
4. Open **Units** and train a force. Select a producer to choose its queue. Right-click open ground to set its rally point. Hounds attack infantry. Right-click an enemy building with an Engineer to capture it after a second of uninterrupted work. Right-click a friendly Airstrip with an aircraft to land nearby.
5. A **Lab** unlocks the **Vanguard** and the **Array**. Keep the Array powered for 60 seconds, then target visible terrain in **Support**. You can also activate a Repair field, Air strike or Overdrive.
6. To win Expedition, destroy or capture all opposing base structures and hunt down any remaining mobile HQs. Sentries alone cannot sustain a base. **Rapid** starts with a working base, charges purchases immediately and skips the Expedition technology gates. Take out the opposing HQ and any mobile replacements.

| Fleet | Expedition specialty | Vanguard attack | Array |
| --- | --- | --- | --- |
| Azure | Powered Prospector recall and extra aircraft damage | Arcs to nearby targets | Storm front strikes a cluster of sites |
| Ember | 450-unit holds and stronger tanks | Staggered double volley | Ashfall leaves a hazardous area for ground forces |
| Veil | Faster Garrison training | Briefly disables mobile targets | Neural lock disrupts enemy units and structures |

| Action | Control |
| --- | --- |
| Select, group select, add or remove | Left click, drag a box, hold Shift |
| Move, attack or direct a Prospector to crystals | Right-click the destination or target |
| Deploy or pack the HQ, entrench or release a Scout | D |
| Toggle repairs on a damaged structure | F |
| Attack-move, stop, show ranges | A then left click, X, R |
| Assign and recall groups | Ctrl + 1–9, then the number. Tap twice to center |
| Pan | Arrows, middle drag, edge scroll or drag on the minimap. Left Shift speeds up keyboard scrolling |
| Rotate, tilt and zoom | Q/E or Ctrl + middle drag, wheel to zoom around the cursor |
| Center base, cycle sidebar tabs | Space or Home, Tab |
| Cancel placement or a targeted command | Right click or Esc |
| Pause, save, load in solo games | Esc or P, F5, F9 |

**Settings** saves fullscreen, detail, audio, scrolling and speed. Choose Economy graphics for slower machines. Multiplayer keeps running while the menu is open.

## Model library

Choose **Model library** on the main menu. Type an ID such as `MTNK`, `E1` or `YACNST`, or browse using the arrow keys. Zoom with the wheel and orbit by dragging the middle button. Choose a team color and a motion. The buttons exercise the parts each design supports. A static prop has no walking or attack cycle.

Choose **Place in map editor** to use the model as a brush. Choose its owner on the sidebar. Play the draft to see the design in the world. Different designs share 19 field roles, including ten structure types and nine mobile types. Scenery occupies static map cells. Model count and gameplay role count are separate.

## Maps and profiles

Use **Map editor** to paint the 64 × 44 grid. Place two base markers at least 20 cells apart. Each base needs clear grass, road or sand extending five cells to each side, two above and four below its marker. Keep an open land route between them and reachable crystals within 12 cells of each. Use **Ctrl+Z** to undo a stroke, **Ctrl+S** to save and **Test skirmish** to play the draft. A saved map enables **Custom coast** on the main menu.

One custom map (`coast.tide`), one solo game (`expedition.save`) and `settings.cfg` live under the SDL user profile. The typical paths are `$HOME/.local/share/Aurora/Tideline` on Linux and `%APPDATA%\Aurora\Tideline` on Windows. Pass `--profile PATH` for a separate profile. Copy a map elsewhere before replacing it. Saves replay accepted orders and verify the resulting state, so long games take longer to load. Alpha 2 reads earlier terrain maps. It uses a new save file and replay format, so keep Alpha 1 to reopen old saves.

## Private multiplayer

One server handles one match for two clients using the same build. Start a server with one of the following commands.

```sh
./Tideline-x86_64.AppImage --server
$HOME/.local/opt/aurora-tideline/AppRun --server
./tideline-server --bind 127.0.0.1 --port 48900
```

On Windows, run `tideline-server.exe` from the installation directory. The default address is loopback. Use `--bind` with your computer's LAN or VPN IPv4 address for another player. Optionally add `--map /path/to/coast.tide`. Both clients receive the map from the host.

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
* `tide-tests` covers movement, economy, ownership, fog, combat, replay, the AI and a 1,000-entity simulation. CTest also runs a two-client TCP session in each starting mode that includes rejected orders for opposing units.
* `./build/tideline --smoke --size 1920x1080 --profile /tmp/tideline-run1` needs a new, empty profile and a working OpenGL context. It drives the interface, verifies both victory outcomes and writes lossless frames. On a compatible headless Linux setup use `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy`.
* For a full network test, launch a default server, then two clients with `--smoke --connect 127.0.0.1:48900` and distinct fresh profiles. Compare each `net-result.txt` with the final server line.
* `--benchmark --size 3840x2160 --profile /tmp/tideline-bench` times 90 rendered frames after ten warm-up frames. It turns the camera over a synthetic 1,000-entity scene. The measurement includes drawing and GPU completion, and excludes simulation and display swaps.
* Use `--battle-benchmark` for 900 measured frames with the same two armies as `tide-tests`. It includes 300 ticks of movement and combat with three frames per tick. Compare the surviving count and hash with `tide-tests` to check that rendering did not change the simulation. Both benchmarks run uncapped in a hidden window.

Run the graphical regression suite with `python3 tests/visual.py ./build/tideline ./build/tide-tests` on Linux. It uses temporary profiles, runs both smoke scenarios and compares the 1080p and 4K battle hashes with the simulation-only result.

To package on an x86-64 Ubuntu builder, install NSIS and squashfs-tools. Put the two Windows x64 DLLs in the Windows build directory. Run `python3 packaging/bundle.py dist --linux build --windows build-win`. Either platform may be omitted. To also create the AppImage, add `--appimage-sdk PATH` pointing to the pinned uruntime 0.8.5 lite executable named `uruntime` and `uruntime.LICENSE`. The script checks both digests and generates SHA-256 checksums for the output.

The two bundled typefaces are DejaVu. See the notices in `assets` for the fonts, SDL2 and SDL2_ttf. Packaged builds include extra library notices.
