# Aurora Engine 2.0 · Tideline

Tideline is a standalone, two-sided real-time strategy skirmish. Command a coastal base on Glasswater Bay, build a force and destroy the opposing Command. The two fleets share a technology tree. This first alpha includes one built-in battlefield, a map editor, a computer opponent and private two-player games.

Everything required from this project is in this directory. The simulation, scenery, models, effects, sound cues, menus and server run without Preview 15, screen capture or a second game. No legacy maps, campaigns, assets or saves are imported.

## Play the alpha

Use a 64-bit x86 desktop with an OpenGL 2.1 compatibility driver and a display of at least 960 × 640. A 1440 × 810 window opens by default. Press **F11** for fullscreen. Use `--size 1280x720` to start smaller.

* **Windows** — Run `Tideline-Windows-x64-Setup.exe`. The installer adds Aurora Tideline to your Start menu and desktop. Uninstall via Installed apps. The alpha installer is unsigned.
* **Linux portable** — Run the following commands from the download folder.

```sh
chmod +x Tideline-x86_64.AppImage
./Tideline-x86_64.AppImage
```

* **Linux installed** — Run `sh Tideline-Linux-x86_64.run` and launch **Aurora Tideline** from Applications. The default location is `~/.local/opt/aurora-tideline`. Add `--prefix "/path/to/empty folder"` to change it. Use `--verify` to check the archive without installing. To uninstall, remove the installation folder and the `aurora-tideline.desktop` entry under your user applications directory.

The Linux binaries were built on Ubuntu 24.04. They include SDL2 and SDL2_ttf. They use your system's OpenGL, C++ runtime, font, audio and window libraries. The AppImage extracts its contents on launch. If your distribution lacks compatible libraries, use the source build below.

## First match

1. Pick **Regular**, **Veteran** or **Off** in the AI control. Choose **Start skirmish** or press **Enter**. Off lets you learn the controls at your own pace.
2. Your Prospector automatically gathers crystals and unloads at the Refinery. Watch credits and grid consumption in the top right. Train a replacement at the Refinery if you lose it.
3. Choose a **Build** card and left-click a green footprint near a completed base building. The Shipyard needs a square of water touching the coast. Add Turbines before the grid overloads. Low power slows production and disables defensive weapons and support.
4. Open **Units**. The Garrison trains Scouts, the Foundry builds Bastion tanks, the Airstrip produces Kestrel aircraft and the Shipyard launches Corsairs. Select a producer to direct a queue to it. Right-click a destination to set its rally point.
5. Scout east as Azure or west as Ember. New terrain appears as you advance. Explored ground remains dim when your troops move on. Enemy units require current sight.
6. Use **Support** for a local Repair field (100 credits), an Air strike on a visible area with a working Airstrip or eight seconds of faster weapon reloads with Overdrive. Destroy the other Command and protect your own.

| Action | Control |
| --- | --- |
| Select, group select, add or remove | Left click, drag a box, hold Shift |
| Move, attack or direct a Prospector to crystals | Right-click the destination or target |
| Attack-move, stop, show ranges | A then left click, X, R |
| Assign and recall groups | Ctrl + 1–9, then the number. Tap twice to center |
| Pan | Arrows, middle drag, edge scroll or drag on the minimap. Left Shift speeds up keyboard scrolling |
| Rotate, tilt and zoom | Q/E or Ctrl + middle drag, wheel to zoom around the cursor |
| Center base, cycle sidebar tabs | Space or Home, Tab |
| Cancel placement or a targeted command | Right click or Esc |
| Pause, save, load in solo games | Esc or P, F5, F9 |

**Settings** saves fullscreen, detail, audio, scrolling and speed. Choose Economy graphics for slower machines. Multiplayer keeps running while the menu is open.

## Maps and profiles

Use **Map editor** to paint the 64 × 44 grid. Place two base markers at least 20 cells apart. Each base needs clear grass, road or sand extending five cells to each side, two above and four below its marker. Keep an open land route between them and reachable crystals within 12 cells of each. Use **Ctrl+Z** to undo a stroke, **Ctrl+S** to save and **Test skirmish** to play the draft. A saved map enables **Custom coast** on the main menu.

One custom map (`coast.tide`), one solo game (`skirmish.save`) and `settings.cfg` live under the SDL user profile. The typical paths are `~/.local/share/Aurora/Tideline` on Linux and `%APPDATA%\Aurora\Tideline` on Windows. Pass `--profile PATH` for a separate profile. Copy a map elsewhere before replacing it. Saves replay accepted orders and verify the resulting state, so long games take longer to load. Use the same alpha build to reopen saves.

## Private multiplayer

One server handles one match for two clients using the same build. Start a server with one of the following commands.

```sh
./Tideline-x86_64.AppImage --server
~/.local/opt/aurora-tideline/AppRun --server
./tideline-server --bind 127.0.0.1 --port 48900
```

On Windows, run `tideline-server.exe` from the installation directory. The default address is loopback. Use `--bind` with your computer's LAN or VPN IPv4 address for another player. Optionally add `--map /path/to/coast.tide`. Both clients receive the map from the host.

In **Multiplayer**, use Ctrl+A to clear the address and type the server's IPv4 address and TCP port, for example `127.0.0.1:48900` on the same PC. You can also pass `--connect 127.0.0.1:48900` on launch. The first player gets Azure and the second gets Ember. The server validates orders by issuing side and sends accepted commands and a state checksum every tick. Leaving ends the session. Start another server for a rematch.

Use a trusted network or a private VPN. This alpha has no account service, transport encryption, reconnection or public matchmaking. Each client simulates both sides. Fog of war is enforced by the interface and targeting rules. The server does not hide the full simulation from a modified client.

## Build from this directory

Use a C++17 compiler, CMake 3.18 or later, OpenGL headers, SDL2 and SDL2_ttf development libraries. Python 3 enables the network integration test. On Debian or Ubuntu the development packages include `build-essential cmake libgl-dev libsdl2-dev libsdl2-ttf-dev python3`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
(cd build && ctest -C Release --output-on-failure)
./build/tideline
```

For a headless server, configure with `-DBUILD_CLIENT=OFF`. This build needs only the compiler, CMake, sockets and threads. On Windows, build with a 64-bit toolchain and matching SDL2 and SDL2_ttf development libraries. Provide `SDL_INCLUDE`, `SDL_LIBRARY`, `TTF_INCLUDE` and `TTF_LIBRARY` as CMake cache paths if needed. Copy the matching runtime DLLs next to the client. The tested Windows build uses MinGW-w64 with POSIX threads and static compiler runtimes.

## Checks for developers

* `tide-tests` covers movement, economy, ownership, fog, combat, replay, the AI and a 1,000-entity simulation. CTest also runs a two-client TCP session that includes rejected orders for opposing units.
* `./build/tideline --smoke --size 1920x1080 --profile /tmp/tideline-run1` needs a new, empty profile and a working OpenGL context. It drives the interface, verifies both victory outcomes and writes lossless frames. On a compatible headless Linux setup use `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy`.
* For a full network test, launch a default server, then two clients with `--smoke --connect 127.0.0.1:48900` and distinct fresh profiles. Compare each `net-result.txt` with the final server line.
* `--benchmark --size 3840x2160 --profile /tmp/tideline-bench` times 90 rendered frames after ten warm-up frames. It turns the camera over a synthetic 1,000-entity scene. The measurement includes drawing and GPU completion, and excludes simulation and display swaps.
* Use `--battle-benchmark` for 900 measured frames with the same two armies as `tide-tests`. It includes 300 ticks of movement and combat with three frames per tick. Compare the surviving count and hash with `tide-tests` to check that rendering did not change the simulation. Both benchmarks run uncapped in a hidden window.

Run the graphical regression suite with `python3 tests/visual.py ./build/tideline ./build/tide-tests` on Linux. It uses temporary profiles, runs both smoke scenarios and compares the 1080p and 4K battle hashes with the simulation-only result.

To package on an x86-64 Ubuntu builder, install NSIS and squashfs-tools. Put the two Windows x64 DLLs in the Windows build directory. Run `python3 packaging/bundle.py dist --linux build --windows build-win`. Either platform may be omitted. To also create the AppImage, add `--appimage-sdk PATH` pointing to the pinned uruntime 0.8.5 lite executable named `uruntime` and `uruntime.LICENSE`. The script checks both digests and generates SHA-256 checksums for the output.

The two bundled typefaces are DejaVu. See the notices in `assets` for the fonts, SDL2 and SDL2_ttf. Packaged builds include extra library notices.
