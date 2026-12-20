# Aurora Engine 2.0 · Tideline

**Alpha 5** is a standalone real-time strategy game for two to eight commanders. Play against the computer, team up with friends or fight a free-for-all. Choose a fleet and defend your coast on Glasswater Bay, Breakwater Bay or Crosswind Basin. You can also build a map and inspect all 532 designs from the Aurora Studio library.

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

1. Open **Players & teams**. Choose the number of players and a team preset. Click a row's player button or map marker to choose your starting position. Click a fleet, team, difficulty or strategy to cycle through the choices. Press **Enter** to play. For a first game, try two players on Glasswater Bay against a Regular bot.
2. **Expedition** starts with your mobile HQ selected. Press **D** on open ground. Click the first power building on the **Build** tab. When its meter fills, click **Place now**, then a green footprint. Click a card in progress to pause or resume. Right-click it to cancel and recover spent credits. Funding waits if you run short.
3. Build the refinery for a free crystal hauler. Add a troop producer and a vehicle factory. A shipyard needs coastal water. Keep the grid powered for full production speed and defensive fire.
4. Click **Units**. Use the arrows beneath the cards or scroll the wheel over the sidebar. Hover over a portrait for stats, special behavior, production site and missing technology. Click a card to train one, Shift-click for up to five, or right-click to remove one matching purchase. Select a producer to use its queue. Right-click ground to set its rally point.
5. Research advanced designs by building a lab. The fleet's special weapon needs 60 seconds of powered charge. Target visible terrain from **Support**.
6. To win Expedition, destroy or capture all opposing base structures and hunt down the remaining mobile HQs. Sentries and walls alone cannot sustain a base. **Rapid** starts with a working base, charges purchases immediately and skips additional research gates. Destroy the opposing HQ and any mobile replacements.

## Skirmish setup

Glasswater and Breakwater support duels. **Crosswind Basin** supports two through eight players. Click the seed to change the terrain. Choose **Free for all**, **Two teams**, **Pairs**, or assign team numbers yourself. At least two teams must be present. Opponents can use the same fleet.

Allies share vision, detection, repair pulses, support auras and victory. You control your own units and spending. Orders cannot attack or capture allies. Team membership stays fixed throughout the match. Press **F2** to check each commander and click a row to visit their starting position. If you lose your last qualifying base, your remaining forces leave the field. You can follow your allies until the last opposing team falls.

Regular, Veteran and Expert commanders have the same starting funds and pay the same prices as you. Harder opponents reassess the front more often, commit earlier and prioritize counters. Bots know the drop zones. They scout to discover new sites, retain sightings under fog and regroup for attacks.

| Strategy | What to expect |
| --- | --- |
| Balanced | Scouts before sending a combined force |
| Raider | Attacks early and targets haulers and refineries |
| Builder | Adds workers and expands toward contested crystals |
| Siege | Invests in research and favors ranged attackers |

Your haulers divide nearby seams and seek reachable refineries. Scout a new field to expand. You can place a refinery up to 14 cells from a completed non-defense structure of your own if a known crystal deposit is within six cells. Other buildings have the normal nine-cell limit. The entire footprint must be explored and clear.

## Fleets

The [complete roster](Fleet-roster.csv) includes all 165 faction designs, with IDs for the model library. Counts include the three headquarters. Production and reload times are in ticks, with 20 ticks to a second. Damage is per base hit before bonuses, armor and special effects.

| Fleet | Units | Structures | Construction order | Advanced weapon |
| --- | ---: | ---: | --- | --- |
| Azure | 36 | 24 | Turbine, Refinery, Garrison, Foundry, Optics lab | Storm front strikes a cluster of sites |
| Ember | 35 | 20 | Kiln, Smelter, Drill hall, Steelworks, War lab | Ashfall leaves hazardous ground |
| Veil | 27 | 23 | Flux cell, Siphon, Academy, Shaper, Mind lab | Neural lock disables enemies |

* **Azure** haulers recall to powered refineries in Expedition. A longer jump takes longer to recharge. Combine the Sunlance's chain attack with a spotter or a Lifeline to heal nearby infantry.
* **Ember** haulers carry 345 crystals in Rapid and 450 in Expedition. Use the Forge to speed vehicle production and field Long fuse bombardment vehicles behind Juggernauts with twin salvos.
* **Veil** recruits infantry quickly in Expedition and sends loaded Crawlers home faster. Train Conduits to break enemy orders, support them with shield emitters and deploy a Mesmer to disable vehicles.

Hover over a production card to see its armor, weapon and favored matchups. The roster lists damage multipliers against infantry, suits, light and heavy vehicles, air, naval, structures and fortified positions. A zero means the weapon cannot attack that class. Landed aircraft count as light vehicles. Flak tracks airborne targets, while siege guns excel against fortified sites. Damage, veterancy, shields and abilities also affect the result.

Transport infantry by selecting them and right-clicking a friendly unit with seats. Move the transport to open ground or close to shore, select it and press **U**. Occupants are lost if the transport is destroyed. Select an engineer and right-click an enemy building to capture it after one uninterrupted second. Fixed-wing aircraft accelerate out of parking, circle a move destination and make forward firing passes. With a plane selected, right-click a friendly airstrip to reserve a landing place nearby. **X** recalls it to a nearby strip, as does losing an explicit attack target. Without a usable strip it circles until redirected. Helicopters, jump troops, the Overcast airship and Halo retain hover capability.

Select **Settings → Graphics** to cycle through four presets. You can change them mid-match. **High** is the default.

| Preset | Sun shadows | Combat lights in view | Other effects |
| --- | --- | --- | --- |
| Low | Soft contact shadows | None | Simple terrain and impact particles |
| Medium | 1024² | Up to 4 | Material highlights, textured terrain, animated smoke, wing trails |
| High | 2048² with soft edges | Up to 8 | Screen-space ambient occlusion, HDR bloom, moving cloud shadows, coastal haze and volumetric sunlight |
| Ultra | 4096² with finer filtering | Up to 12 | Higher sampling for contact shading and sunlight through smoke and scenery |

Sunlight follows the animated meshes as you orbit. Shots, impacts and fires cast light on nearby surfaces. Only visible events produce combat lights. The renderer prioritizes bright sources and merges nearby flashes when many weapons fire at once. The HUD is drawn after the lighting pass. HDR uses a floating-point scene buffer and works on standard displays.

Shadow map resolution is capped by GPU support. When the necessary framebuffer features are unavailable, the client falls back to projected shadows or skips HDR and screen-space effects. Older Economy and High settings load as Low and High.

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
| Team roster and starting positions | F2 |
| Pause, save, load in solo games | Esc or P, F5, F9 |

**Settings** saves fullscreen, graphics quality, audio, scrolling and speed. Multiplayer keeps running while the menu is open.

## Model library

Choose **Model library** on the main menu. Type an ID such as `MTNK`, `E1` or `YACNST`, or browse using the arrow keys. Zoom with the wheel and orbit by dragging the middle button. Choose a team color and a motion. The buttons exercise the parts each design supports. A static prop has no walking or attack cycle.

Choose **Place in map editor** to use the model as a brush. Choose its owner on the sidebar. Play the draft to see the design in the world. The 532 designs include 165 fleet designs, 10 scenario structures, 53 unarmed vehicles, civilians and wildlife, 3 projectile models and 301 scenery models. Noncombatants and scenery stay out of military queues.

## Maps and profiles

Breakwater Bay is an adaptation of Aurora's own temperate map. It keeps its two coastal starts, roads, cliffs, trees and resource fields on a smaller grid. The built-in version needs no extra files. To launch with another native map, use `--map /path/to/file.tide`. This selects it for the next skirmish. Use **Save map** to persist edits.

The optional `python3 tools/coast.py ../maps/aubay.yro Breakwater.tide` converter supports the terrain IDs and literal packets written by Aurora's `studio/coastal_map.py`. It accepts that export as a plain scenario or a single-map unencrypted YRO. It samples the playable center, flattens elevations to traversable ground or obstacles, and clears building space at the two starts. Arbitrary legacy maps, campaign triggers and imported rule sets are unsupported.

Use **Map editor** to paint the 64 × 44 grid. Pick the player count before opening the editor. Use the player button to select a base marker or the owner of a placed object. Separate starts by 20 cells for duels or 14 cells for larger games. Each base needs clear grass, road or sand extending five cells to each side, two above and four below its marker. Larger games reverse the vertical clearance on the southern bank. Keep a land route between starts and accessible crystals within 12 cells of each. Use **Ctrl+Z** to undo a stroke, **Ctrl+S** to save and **Test skirmish** to play the draft. A saved map enables **Custom coast** on the main menu.

One custom map (`coast.tide`), one solo game (`alliances.save`) and `settings.cfg` live under the SDL user profile. The typical paths are `$HOME/.local/share/Aurora/Tideline` on Linux and `%APPDATA%\Aurora\Tideline` on Windows. Pass `--profile PATH` for a separate profile. Copy a map elsewhere before replacing it. Saves replay accepted orders and verify the resulting state, so long games take longer to load. Earlier terrain-only maps load. Maps with overlapping objects or unsuitable footprints can fail validation. Alpha 5 reads TIDE1, TIDE2 and TIDE3 maps. It writes TIDE3 maps and WATCH6 saves. To open `sorties.save` use Alpha 4. For `fleets.save` use Alpha 3.

## Private multiplayer

A dedicated server hosts one match for up to eight commanders. Everyone needs the same Alpha 5 build using protocol `TIDELINE-6`. Start a server with one of the following commands.

```sh
./Tideline-x86_64.AppImage --server
$HOME/.local/opt/aurora-tideline/AppRun --server
./tideline-server --bind 127.0.0.1 --port 48900
```

On Windows, run `tideline-server.exe` from the installation directory. The default address is loopback. Use `--bind` with your computer's LAN or VPN IPv4 address for another player. Use `--bay` for Breakwater Bay or `--map /path/to/coast.tide` for a custom map. The host sends everyone the map and seat assignments.

For a two-on-two cooperative Expedition with two humans against two bots, run the command below on the host.

```sh
./tideline-server --players 4 --seed 3 --expedition --teams 0,0,1,1 --crews 0,2,1,2 --bots 0,0,2,3 --styles 0,0,1,3
```

Use `--players 2` through `--players 8` for Crosswind. Supply one comma-separated value per seat. Empty human slots fill in connection order. The server waits for all human players before starting.

| Option | Values in seat order |
| --- | --- |
| `--teams` | Equal numbers from 0 through 7 form an alliance. The interface displays numbers starting at 1. |
| `--crews` | 0 Azure, 1 Ember, 2 Veil |
| `--bots` | 0 human, 1 Regular, 2 Veteran, 3 Expert |
| `--styles` | 0 Balanced, 1 Raider, 2 Builder, 3 Siege |

Built-in maps default to human players. A saved map can include bots. To reserve every seat for people, give one zero per seat with `--bots`.

In **Multiplayer**, use Ctrl+A to clear the address and type the server's IPv4 address and TCP port, for example `127.0.0.1:48900` on the same PC. You can also pass `--connect 127.0.0.1:48900` on launch. The first player takes the west side on the default map. The server defaults to Rapid with Azure and Ember. For Expedition with Veil versus Ember, add `--expedition --crews 2,1` after any `--map` option. The IDs are 0 for Azure, 1 for Ember and 2 for Veil. The server validates orders by issuing side and sends accepted commands and a state checksum every tick. Leaving ends the session. Start another server for a rematch.

Use a trusted network or a private VPN. This alpha has no account service, transport encryption, reconnection or public matchmaking. Each client simulates every commander. Fog of war is enforced by the interface and targeting rules. The server does not hide the full simulation from a modified client.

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

## Balance testing

The included `tide-balance` tool runs the same simulation and order checks as a match. From the installation folder, use `./AppRun --balance --out league` on Linux or `.\tide-balance.exe --out league` in PowerShell on Windows. With the portable build, use `./Tideline-x86_64.AppImage --balance --out league`. This writes two CSV files in the working folder. The optional report generator needs Python 3. Run `python3 report.py league` in an installed copy. From the source build, run the commands below. Use a separate output prefix for each build you compare.

```sh
./build/tide-balance --out league
python3 tools/report.py league > league.md
./build/tide-balance --teams --out teams
python3 tools/report.py teams > teams.md
./build/tide-balance --validation --out validation
python3 tools/report.py validation > validation.md
```

The standard schedule includes 2,304 duels and 216 team games. It varies fleet, strategy, difficulty, starting mode, terrain and starting side. The team schedule runs 3,456 mirrored 2v2, 3v3 and 4v4 games. Each army fields a single fleet to isolate team matchups. Validation substitutes fresh Crosswind seeds. Use `--quick` for a smaller sample, `--threads N` to limit CPU use or `--ticks N` to change the cutoff from 9,600 ticks.

Compare the match CSVs by pair. Games still running at the cutoff are reported separately. The unit CSV records deployments, kills, direct damage and estimated replacement value removed. It covers duels in the standard schedule and team combat with `--teams`. Starting units count toward deployment value. Treat outliers as candidates for review. Healing and reconnaissance need separate assessment.

## Checks for developers

* `./build/tideline --audit-models --size 960x640` checks rendered geometry at two angles for all designs. It also compares depth between frames for 13 representative moving rigs.
* `tide-tests` covers movement, economy, ownership, fog, combat, replay, AI decisions, alliances, armor counters, fixed-wing flight, group landings, obstructed approaches and a 1,000-entity simulation. CTest also checks repeatability across worker counts and TCP sessions for two, four, eight and mixed human and bot rosters. Clients verify every tick. The server rejects orders for opposing units.
* `./build/tideline --smoke --size 1920x1080 --profile /tmp/tideline-run1` needs a new, empty profile and a working OpenGL context. It drives the interface, cycles all graphics presets, verifies both victory outcomes and writes lossless frames. It also checks that a blast lights a road three cells away, disappears when hidden by fog and leaves no residual light. On a compatible headless Linux setup use `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy`.
* For a full network test, launch a default server, then two clients with `--smoke --connect 127.0.0.1:48900` and distinct fresh profiles. Compare each `net-result.txt` with the final server line.
* `--benchmark --size 3840x2160 --profile /tmp/tideline-bench` times 90 rendered frames after ten warm-up frames. It turns the camera over a synthetic 1,000-entity scene. The measurement includes drawing and GPU completion, and excludes simulation and display swaps.
* Use `--battle-benchmark` for 900 measured frames with the same two armies as `tide-tests`. It includes 300 ticks of movement and combat with three frames per tick. Compare the surviving count and hash with `tide-tests` to check that rendering did not change the simulation. Both benchmarks run uncapped in a hidden window.

Run the graphical regression suite with `python3 tests/visual.py ./build/tideline ./build/tide-tests` on Linux. It uses temporary profiles, runs `--smoke` and `--smoke-teams`, compares 1080p and 4K battle hashes with the simulation-only result and connects graphical clients to four-player, eight-player and mixed TCP sessions.

Regenerate `Fleet-roster.csv` with `./build/tide-tests --roster > Fleet-roster.csv`. The simulation checks construct each fleet's full technology tree with extra starting credits and verify training, queue cancellation, boarding, targeting, repair, detection and replay.

To package on an x86-64 Ubuntu builder, install NSIS and squashfs-tools. Put the two Windows x64 DLLs in the Windows build directory. Run `python3 packaging/bundle.py dist --linux build --windows build-win`. Either platform may be omitted. To also create the AppImage, add `--appimage-sdk PATH` pointing to the pinned uruntime 0.8.5 lite executable named `uruntime` and `uruntime.LICENSE`. The script checks both digests and generates SHA-256 checksums for the output.

The two bundled typefaces are DejaVu. See the notices in `assets` for the fonts, SDL2 and SDL2_ttf. Packaged builds include extra library notices.
