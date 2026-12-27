# Aurora Engine 2.0 · Tideline

**Beta 6 brings a new seven-mission campaign**, a new opening film, smoother turning for every unit and traffic that keeps to its lane. [Start with the campaign](#the-silent-channel).

**Six skirmish maps.** Select **Battlefield** to preview each map. Try Port Calder for a duel through the city or Ibis Delta for a four-player island match. [See all six maps and how to target scenery](#skirmish-setup).

**Battlefield promotions.** Each qualifying enemy kill earns a mobile unit one rank up to Elite. Refit can grant the first rank on production. Hover over the bottom-left unit card for a weapon comparison and point at a production card to check matchups before buying. The temporary Veteran order in Advanced Warfare has a separate cooldown.

**For higher frame rates at 4K**, cycle Settings → World resolution to Performance. The game caps the 3D scene at 1080 lines, reduces shadow costs and keeps menus and overlays at native resolution. Select 100% for full resolution.

**New solo Advanced skirmishes** use revised commander purchases. See the [balance tests](BETA4-BALANCE.md). On earlier maps these matches use WATCH12. Recordings of the new maps use WATCH13 or WATCH14 and require Beta 5 or later. From Beta 6, solo games on those maps and campaign missions with civilian traffic record as WATCH15 or WATCH16. Cars there keep to the right, round their corners and give way. Beta 5 recordings still play back with their original traffic. Older games use their original command rules. Online sessions still use protocol 11.

**Play online.** Browse live public rooms, choose **Quick match** or start a private duel with a friend. [Multiplayer guide](MULTIPLAYER.md)

The [SDL3 GPU battlefield](SDL3-GPU.md) runs on Vulkan, Direct3D 12 and Metal. See the [work plan and results](BETA1.md). Choose **Players & teams → Classic rules** to turn on [Advanced Warfare](ADVANCED-WARFARE.md) before starting a new skirmish. Classic and existing recordings retain their own rules.

Tideline includes a solo story campaign and real-time strategy matches for two to eight commanders. Play against the computer, team up with friends or fight a free-for-all. Choose a fleet and defend your coast on Glasswater Bay, Breakwater Bay or Crosswind Basin. You can also build a map and inspect all 532 designs from the Aurora Studio library.

Open **Time & weather** on the main menu to choose a start hour, day length and weather pattern. A new skirmish starts at 09:00 with a ten-minute day. [Try the new weather controls](FIELD-CONTROLS.md#time-and-weather).

Tideline is the only actively supported Aurora game. Its client and server run independently of any other game installation. Aurora Meridian was retired after Preview 15. Tideline has its own factions, balance, technology tree, AI and victory conditions. The art port covers Aurora's project meshes and shared movement rigs. The engine does not run the legacy simulation, campaigns, scenarios or animation event system.

<a id="play-the-alpha"></a>

<a id="play-beta-1"></a>
<a id="play-beta-2"></a>

<a id="play-beta-3"></a>

<a id="play-beta-4"></a>

<a id="play-beta-5"></a>

## Play Beta 6

| Platform | Direct download | Installation |
| --- | --- | --- |
| Windows x64 | [Windows installer (.exe)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-Windows-x64-Setup.exe) | Run Setup, then open **Aurora Tideline** from Start. |
| macOS 11+ · Apple Silicon and Intel | [Universal disk image (.dmg)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-macOS-Universal.dmg) | Open the image and drag **Aurora Tideline** into Applications. |
| Linux x86-64 · portable | [AppImage](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-x86_64.AppImage) | Make the file executable and open it. |
| Linux x86-64 · installed | [Linux installer (.run)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-Linux-x86_64.run) | Run `sh Tideline-Linux-x86_64.run` in the download folder. |

[Online service](https://games.arc.net.pk/tideline) · [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/SHA256SUMS.txt)

### Updating from an earlier version

Your saves and settings are stored separately. For a fresh install, use the downloads above.

Starting with Alpha 9, the main menu checks GitHub for a signed release at startup and every six hours at the menu. Choose **Updates** to see release notes and package size, then **Download update** and **Install & restart**. Choose **Later** to keep playing. Keeping the game open retains the verified download. Windows Setup runs for the current user. On Linux keep the installed folder or AppImage writable. On macOS launch from a writable Applications folder outside the disk image. If automatic installation is unavailable, use **GitHub releases**.

Turn off **Check automatically at startup** to stop background checks, or start with `--no-updates` for one session. **Check now** still works. `--check-updates` reports the published version and exits. Offline play is supported. Checks send no player profile, map or save data. Use matching versions for multiplayer.

For Beta 6 use a 64-bit desktop with Vulkan on Linux, Direct3D 12 on Windows or Metal on macOS and a display of at least 960 × 640. A 1440 × 810 window opens by default. Press **F11** for fullscreen. Use `--size 1280x720` to start smaller.

* **macOS** — Open `Tideline-macOS-Universal.dmg`, drag **Aurora Tideline** to **Applications**, then open the app from there. The disk image includes native Apple Silicon and Intel executables. It targets macOS 11 or later. This beta is ad-hoc signed and has no Apple notarization. macOS may block downloaded copies.
* **Windows** — Run `Tideline-Windows-x64-Setup.exe`. The installer adds Aurora Tideline to your Start menu and desktop. Uninstall via Installed apps. The beta installer is unsigned.
* **Linux portable** — Run the following commands from the download folder.

```sh
chmod +x Tideline-x86_64.AppImage
./Tideline-x86_64.AppImage
```

* **Linux installed** — Run `sh Tideline-Linux-x86_64.run` and launch **Aurora Tideline** from Applications. The default location is `$HOME/.local/opt/aurora-tideline`. Add `--prefix "/path/to/empty folder"` to change it. Use `--verify` to check the archive without installing. To uninstall, remove the installation folder and the `aurora-tideline.desktop` entry under your user applications directory.

The Linux binaries were built on Ubuntu 24.04. They include SDL3 and SDL3_ttf. They use your system’s Vulkan driver, libcurl, FreeType, C++ runtime, audio and window libraries. The AppImage extracts its contents on launch. If your distribution lacks compatible libraries, use the source build below.

## The Silent Channel

**The Silent Channel** is a 61-second opening film. It has no dialogue. Optional captions describe the sound effects. It plays once per profile on a normal launch. Use **Space** to pause or resume, **C** to toggle captions for the film, and **Esc**, **Enter** or a click to skip to the menu. Moving the pointer shows the controls. The film uses your sound, caption and caption size settings.

Start the client with `--intro` to replay the film or `--no-intro` to bypass it. Automatic playback stays off with reduced flashes or reduced motion, when opening a map or connecting directly, and during automated tests. The film includes bright explosions.

A lighthouse keeper's voice has told every ship to stay in harbor. The keeper died two years ago. The campaign follows Captain Mara and her squad across seven missions to find out who is speaking.

| Mission | Fleet | What you do | What it teaches |
| --- | --- | --- | --- |
| Low Water | Azure | Land at Salt Bay and take the relay | Camera, selection, moving, fighting, capturing |
| Foothold | Azure | Build a base and stop the raids | Power, credits, training, groups |
| Harbor Watch | Azure | Silence the headland guns and bring the ferries in | Ships and captured guns |
| Cinder Pass | Ember | Protect the clinic and cut two antennas | Artillery |
| Dead Air | Veil | Capture the lab intact and hold it | Stealth and precise orders |
| Common Frequency | Azure | Destroy two batteries before they fire | Fighting on two fronts |
| The Light | Azure | Cut the power at Gannet Point and choose how it ends | Everything together |

Select **Start campaign**. Each victory opens the next mission. The briefing shows the map, the first goals and what is new. Choose **Relaxed** for smaller attacks with more time between them. You can switch pace before any mission, and it doesn't affect your progress.

Each mission opens and closes with a scene staged in the game. **Space** skips it. During play, the goals sit at the top left and a gold marker points to the current one. Click a goal to look at it. Low Water and Foothold wait for you. Neither attacks until you are ready, and instruction cards follow what you have already done. Close a card with **×** to turn instructions off for that mission.

The game saves on its own every 90 seconds. After a defeat, **Retry checkpoint** returns to the last of those saves and **Play again** starts the mission over. Best times are kept in `silent-channel.progress` in your profile. Progress and saves from the earlier five-chapter campaign are not carried over. Skirmish saves still load.

### Hold time and change speed

In solo games, press **Z** to hold time. You can look around and give orders while everything stands still, then press **Z** again. Use **-** and **=** or the button beside **Hold** to play at 0.6, 1, 1.5 or 2 times speed. Neither is available online. Recordings and saves are the same at any speed.

## First match

Click **Your fleet** in the hangar to cycle through Azure, Ember and Veil. The vehicle on deck previews your fleet. The starting base button switches between **Expedition** and **Rapid Start**.

1. Open **Players & teams**. Choose the number of players and a team preset. Click a row's player button or map marker to choose your starting position. Click a fleet, team, difficulty or strategy to cycle through the choices. Press **Enter** to play. For a first game, try two players on Glasswater Bay against a Regular bot.
2. **Expedition** starts with your mobile HQ selected. Press **D** on open ground. Click the first power building on the **Build** tab. When its meter fills, click **Place now**, then a green footprint. Click a card in progress to pause or resume. Right-click it to cancel and recover spent credits. Funding waits if you run short.
3. Build the refinery for a free crystal hauler. Add a troop producer and a vehicle factory. A shipyard needs coastal water. Keep the grid powered for full production speed and defensive fire.
4. Choose **Units** and pick **Troops**, **Armor**, **Air**, **Navy** or **Ore**. Selecting a production building opens its group. Hover over a card to inspect its 3D model, stats and requirements. Enable **Reduced motion** in Settings for still previews. Click once to train one, Shift-click for up to five, or right-click to cancel one matching order. A card's count includes the unit in production. The panel below the cards shows progress, any delays and how many are waiting, even when you select troops or switch tabs. Use **Next** to view another queue. Click its progress bar to select the producer, then use **Pause** or **Resume**, or right-click the ground to set a rally point.
5. Find structures under **Build** in **Base**, **Defense** and **Tech**. Build a lab under **Tech** to unlock advanced designs. The fleet's special weapon needs 60 seconds of powered charge. Target visible terrain from **Support**.
6. To win Expedition, destroy or capture all opposing base structures and hunt down the remaining mobile HQs. Sentries and walls alone cannot sustain a base. **Rapid** starts with a working base, charges purchases immediately and skips additional research gates. Destroy the opposing HQ and any mobile replacements.

## Skirmish setup

Select **Players & teams → Classic rules** to enable [Advanced Warfare](ADVANCED-WARFARE.md). **O** opens orders and queues. **T** opens the tactical map. See the [field controls and replay guide](FIELD-CONTROLS.md) and [commander and balance results](ALPHA13-BALANCE.md). Classic remains the default.

Select **Battlefield** on the main menu or **Change map** in Players & teams. Hover over a map to see the layout and numbered starts. Click a map to use it or press Esc to keep your current selection.

| Two commanders | Four commanders |
| --- | --- |
| Port Calder · city blocks and river bridges | Ibis Delta · islands and causeways |
| Cedar Pass · wooded mountain roads | Saltwind · desert towns and oases |
| Frostline · narrow land between fjords | Orchard Run · farmland around a lake |

On these maps, [deliberate attacks](FIELD-CONTROLS.md#target-scenery) can clear trees and buildings. The new maps use the TIDE7 format. Earlier maps and recordings keep their existing formats.

Glasswater and Breakwater support duels. **Crosswind Basin** supports two through eight players. Click the seed to change the terrain. Choose **Free for all**, **Two teams**, **Pairs**, or assign team numbers yourself. At least two teams must be present. Opponents can use the same fleet.

Allies share vision, detection, repair pulses, support auras and victory. You control your own units and spending. Orders cannot attack or capture allies. Team membership stays fixed throughout the match. Press **F2** to check each commander and click a row to visit their starting position. If you lose your last qualifying base, your remaining forces leave the field. You can follow your allies until the last opposing team falls.

Select **Enemy AI** on the main menu or change a commander in **Players & teams** until it shows **Beginner**. This opponent spends three minutes building and defending before it plans attacks. It waits at least 30 seconds to train troops, then orders at most one military unit every 12 seconds across all production buildings. Miners and mobile HQs can rebuild the economy independently. Your own production speed and damage stay the same.

Beginner, Regular, Veteran and Expert commanders have the same starting funds and pay the same prices as you. Harder opponents reassess the front more often, commit earlier and prioritize counters. Raiders can open a shipyard, attack exposed miners, deliver engineers and withdraw from a losing fight. Defenders can answer at sea. Bots know the drop zones. They scout to discover new sites, retain sightings under fog and regroup for attacks.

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

Select a mixed group to filter by role or narrow it to damaged, engaged, idle or interrupted units. Hover over a visible opponent to compare its armor against the best compatible weapon in your current group. The information panel also shows cargo, passengers and disabled time. Formation movement separates air, land and ship destinations. Units that fail to reach a waypoint report the interruption.

The debrief gives the compass direction of the last visible incoming fire relative to its target, with north at the top of the minimap. The losses list uses actual model names since launch or reload.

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
| Queue up to eight more destinations | Hold Shift and right-click ground. Use Shift while targeting an attack-move to queue it. |
| Jump to a current alert | Click its message or press J for the highest priority alert |
| Deploy or pack the HQ, entrench or release a rifle squad | D |
| Toggle repairs on a damaged structure | F |
| Attack-move, stop, show ranges | A then left click, X, R |
| Unload passengers | U |
| Browse cards | Use the category buttons above the cards or the mouse wheel over the sidebar |
| Assign and recall groups | Ctrl + 1–9, then the number. Tap twice to center |
| Pan | Arrows, middle drag, edge scroll or drag on the minimap. Left Shift speeds up keyboard scrolling |
| Rotate, tilt and zoom | Q/E or Ctrl + middle drag, wheel to zoom around the cursor |
| Center base, cycle sidebar tabs | Space or Home, Tab |
| Cancel placement or a targeted command | Right click or Esc |
| Team roster and starting positions | F2 |
| Pause, save, load in solo games | Esc or P, F5, F9 |

At long range, nearby units share role badges and health strips. Hover to inspect a unit. Selected groups show a shared route and destination area. A queued preview shows your intended stops. Units can reroute around obstacles along the way. Uncharted destinations conceal exact slots.

**Settings** offers four graphics presets, world render scale, interface size, high contrast, reduced flashes, scrolling, pan speed, field guidance and eight remappable letters. Use **Medium** or **Low** with **70%** world resolution to reduce the graphics load at 4K. The interface still renders at native resolution. Q and E stay reserved for camera rotation.

The score changes between construction and combat. Adjust **Score**, **Voices**, **Battle** and **Alerts** separately. Under **Settings → Sound & Subtitles**, choose **On** or **Off** for dialogue and radio subtitles, then **Save and return**. Choose **Standard** or **Large** for the text size. Muting audio preserves your choice. Objectives and clickable alerts remain visible either way. Each fleet has radio calls for infantry, armor, aircraft, ships, engineers, haulers, mobile command and support. The campaign has voiced introductions and endings. The bank combines edited Suno recordings with synthetic role voices, dialogue and ambient effects. Settings include reduced motion, reduced flashes, contrast and eight remappable commands. See `assets/audio/README.txt` for the conversion workflow. Multiplayer keeps running while the menu is open.

## Model library

Choose **Model library** on the main menu. Type an ID such as `MTNK`, `E1` or `YACNST`, or browse using the arrow keys. Zoom with the wheel and orbit by dragging the middle button. Choose a team color and a motion. The buttons exercise the parts each design supports. A static prop has no walking or attack cycle.

For the Long Fuse, search for `V3` and choose **Attack**. The preview slows the first part of the launch so you can see the hydraulic rods, rail, missile and loading shoe. In a match the sequence follows the normal weapon timer. The library uses the stock mesh for these parts. A custom export with a different triangle layout stays intact and uses the standard shot effect.

Choose **Place in map editor** to use the model as a brush. Choose its owner on the sidebar. Play the draft to see the design in the world. The 532 designs include 165 fleet designs, 10 scenario structures, 53 unarmed vehicles, civilians and wildlife, 3 projectile models and 301 scenery models. Noncombatants and scenery stay out of military queues.

## Maps and profiles

Breakwater Bay is an adaptation of Aurora's own temperate map. It keeps its two coastal starts, roads, cliffs, trees and resource fields on a smaller grid. The built-in version needs no extra files. To launch with another native map, use `--map /path/to/file.tide`. This selects it for the next skirmish. Use **Save map** to persist edits.

The optional `python3 tools/coast.py ../maps/aubay.yro Breakwater.tide` converter supports the terrain IDs and literal packets written by Aurora's `studio/coastal_map.py`. It accepts that export as a plain scenario or a single-map unencrypted YRO. It samples the playable center, flattens elevations to traversable ground or obstacles, and clears building space at the two starts. Arbitrary legacy maps, campaign triggers and imported rule sets are unsupported.

Use **Map editor** to paint the 64 × 44 grid. Pick the player count before opening the editor. Use the player button to select a base marker or the owner of a placed object. Separate starts by 20 cells for duels or 14 cells for larger games. Each base needs clear grass, road or sand extending five cells to each side, two above and four below its marker. Larger games reverse the vertical clearance on the southern bank. Keep a land route between starts and accessible crystals within 12 cells of each. Use **Ctrl+Z** to undo a stroke, **Ctrl+S** to save and **Test skirmish** to play the draft. A saved map enables **Custom coast** on the main menu.

Use the slot button next to **Load game** or the **Save slot** button on pause to cycle Command, North, South, Reserve and Auto. F5 saves into the selected manual slot. F9 loads the selected slot. Solo matches write Auto every 90 seconds of simulation. A damaged file can be recovered from its previous `.bak` when available. These files (`tideline-8-*.save`), one custom map (`coast.tide`) and `settings.cfg` live under the SDL user profile. The typical paths are `$HOME/.local/share/Aurora/Tideline` on Linux, `$HOME/Library/Application Support/Aurora/Tideline` on macOS and `%APPDATA%\Aurora\Tideline` on Windows. Pass `--profile PATH` for a separate profile. Copy a map elsewhere before replacing it. Saves replay accepted orders and verify the resulting state, so long games take longer to load. Earlier terrain-only maps load. Maps with overlapping objects or unsuitable footprints can fail validation. Custom lighting and weather use TIDE5 maps. Tactical weather uses WATCH10. Alpha 15 reads TIDE1 through TIDE5 maps. With the original environment, Classic uses TIDE3 maps and WATCH8 recordings. Advanced Warfare uses TIDE4 and WATCH9. Both save games in SESSION2 files. Use Alpha 6 to open WATCH7 saves. Use Alpha 5 to open an existing WATCH6 `alliances.save`. Older saves stay in place. To open `sorties.save` use Alpha 4. For `fleets.save` use Alpha 3.

## Online multiplayer

Open **Multiplayer** for automatic public room discovery, Quick match and private invitation codes. No separate download, IP address or router setup is needed to join. [Online play and reconnecting](MULTIPLAYER.md)

## Private multiplayer

A dedicated server hosts up to eight commanders. Use matching builds for every peer. Beta 6 uses `TIDELINE-11`. Pass `--beta` to the server to enable the new rules. See [weather and time of day](MULTIPLAYER.md#weather-and-time-of-day) for host settings and compatibility. The server supports [self-hosted matchmaking, spectators and local records](MULTIPLAYER.md). Start a private server with one of the following commands.

```sh
./Tideline-x86_64.AppImage --server
$HOME/.local/opt/aurora-tideline/AppRun --server
./tideline-server --bind 127.0.0.1 --port 48900
```

On macOS, run `"/Applications/Aurora Tideline.app/Contents/MacOS/tideline-server"` in Terminal. On Windows, run `tideline-server.exe` from the installation directory. The default address is loopback. Use `--bind` with your computer's LAN or VPN IPv4 address for another player. Use `--bay` for Breakwater Bay or `--map /path/to/coast.tide` for a custom map. The host sends everyone the map and seat assignments.

For a two-on-two cooperative Expedition with two humans against two bots, run the command below on the host.

```sh
./tideline-server --players 4 --seed 3 --expedition --teams 0,0,1,1 --crews 0,2,1,2 --bots 0,0,2,3 --styles 0,0,1,3
```

Use `--players 2` through `--players 8` for Crosswind. Supply one comma-separated value per seat. Empty human slots fill in connection order. The server waits for all human players before starting.

| Option | Values in seat order |
| --- | --- |
| `--teams` | Equal numbers from 0 through 7 form an alliance. The interface displays numbers starting at 1. |
| `--crews` | 0 Azure, 1 Ember, 2 Veil |
| `--bots` | 0 human, 1 Regular, 2 Veteran, 3 Expert, 4 Beginner |
| `--styles` | 0 Balanced, 1 Raider, 2 Builder, 3 Siege |

Built-in maps default to human players. A saved map can include bots. To reserve every seat for people, give one zero per seat with `--bots`.

In **Multiplayer → Direct IP / LAN**, use Ctrl+A to clear the address and type the server's IPv4 address and TCP port, for example `127.0.0.1:48900` on the same PC. You can also pass `--connect 127.0.0.1:48900` on launch. The first player takes the west side on the default map. The server defaults to Rapid with Azure and Ember. For Expedition with Veil versus Ember, add `--expedition --crews 2,1` after any `--map` option. The IDs are 0 for Azure, 1 for Ember and 2 for Veil. The server validates orders by issuing side and sends accepted commands and a state checksum every tick. By default, leaving ends the session and the host starts another server for a rematch.

Add `--lobby` to see a map preview, fleets, teams and seat status. Each human should select **Ready**. A lost connection pauses play for up to 60 seconds. The client automatically retries. After a crash, launch the same build with the same profile and open **Multiplayer → Rejoin** before the timer expires. The saved host appears on the Rejoin button. Rejoining needs the host to remain running. Save limits apply when rebuilding the match after a restart. Everyone must agree to play another round.

The file `private-seat-9` contains a temporary credential. Keep it private and exclude it from bug reports. A normal match finish removes it. Leftover tickets from a terminated server cannot resume a later session.

Direct IP uses plain TCP. Keep direct games on a trusted network or a private VPN. Official online matches use secure WebSockets. Each client simulates every commander. Fog of war is enforced by the interface and targeting rules. The server does not hide the full simulation from a modified client.

## Replays

Completed matches are automatically recorded. In a solo game, use **Pause → Save replay** for a partial recording. Open **Replays** on the main menu. Click the timeline to seek, use the arrow keys to jump ten seconds, Home to rewind, Space to pause or resume and Tab to switch between 1×, 2× and 4×. Toggle the vision button for the recorded player's view or full visibility. Drag with the middle mouse button, rotate with Q and E and use the wheel for zoom. Esc returns to the list.

Recordings are read-only. The game verifies the ending state before playback. The `replays` directory stores Classic games as `.watch8` and Advanced Warfare games as `.watch9`. Saves and recordings support up to 360,000 simulation ticks (five hours), 120,000 accepted orders and 8 MB per file.

## Build from this directory

Run the following commands from `engine2/`. Keep the sibling `studio/` directory, `packaging/geometry/` archives and the root roster, shaders and textures together as supplied in the source ZIP.

For native clients install Go 1.26 or newer for the online component. Use C and C++17 compilers, CMake 3.19 or later, SDL 3.4+, SDL3_ttf 3.2+, Python 3, Pillow, glslangValidator and spirv-cross. Install the development libraries for libcurl on Linux. A C++ compiler on the build host bakes the artwork even when cross-compiling. See [graphics prerequisites and the OpenGL compatibility build](SDL3-GPU.md#build). Use a fresh build folder when changing backends.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
(cd build && ctest -C Release --output-on-failure)
./build/tideline
```

To reuse the same baked directory for multiple builds, run `python3 tools/art.py /path/to/art` and add `-DAURORA_ART=/path/to/art` at configuration time. For edits, use the normal automatic bake with `-DAURORA_OVERRIDES=/path/to/exports` containing replacement `.aumesh` files named for their model IDs. Keep the original part tags and hinges for animation.

For a headless server, configure with `-DBUILD_CLIENT=OFF`. This build needs only the compiler, CMake, sockets and threads. On Windows use matching x64 SDL3 and SDL3_ttf development libraries, a host copy of the DirectX Shader Compiler (dxc) and a 64-bit toolchain. The tested build uses MinGW-w64 with POSIX threads and static compiler runtimes. CMake copies the shared runtime DLLs beside the client.

### Build the macOS disk image

On a Mac with Xcode tools, Python 3, glslangValidator, spirv-cross and network access, run the following from `engine2/`. The virtual environment keeps build tools local. The builder downloads the Universal 2 SDL frameworks from their upstream releases, verifies their checksums, bakes the models, builds both architectures, runs CTest, and checks the app directly from the mounted image. Run it in a logged-in desktop session for the graphics test.

```sh
python3 -m venv build-mac/venv
source build-mac/venv/bin/activate
python3 -m pip install 'cmake>=3.28,<4' Pillow
bash packaging/macos.sh
```

Use `bash packaging/macos.sh BUILD_DIRECTORY OUTPUT_DIRECTORY` to override the default `build-mac/` and `dist/` directories. The image and its SHA-256 checksum are in the output directory. The app contains its frameworks, models, fonts and audio. Players do not need Python, SDL or Homebrew.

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

* `./build/tideline --audit-models --size 960x640` checks rendered geometry at two angles for all designs. It also checks the field poses and cleanup of 228 actors, six missile sources and 13 representative moving rigs. For every model the audit samples all eight studio controls three times with a fixed camera. Each `POSE` row contains the slot, ID, category and numeric field role followed by pairs of changed depth and color pixel counts in button order. A zero in a mode unsupported by the model is expected.
* `tide-tests` covers movement, economy, ownership, fog, combat, replay, AI decisions, alliances, armor counters, fixed-wing flight, group landings, obstructed approaches and a 1,000-entity simulation. CTest also checks repeatability across worker counts and TCP sessions for two, four, eight and mixed human and bot rosters. Clients verify every tick. The server rejects orders for opposing units.
* `./build/tideline --smoke --size 1920x1080 --profile /tmp/tideline-run1` needs a new, empty profile and a working graphics device. It drives the interface, cycles all graphics presets, verifies both victory outcomes and writes lossless frames. It also checks that a blast lights a road three cells away, disappears when hidden by fog and leaves no residual light. On a compatible headless Linux setup use `SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy`.
* `--smoke-campaign` plays all seven missions with ordinary orders. It checks the cinematics, motion setting, checkpoints, mission unlocks, progress and replay controls. Use a fresh profile.
* `--smoke-harbor` tests the volume sliders, key swap, muted alert, recovery from a deliberately broken disposable save, a defeat, a retry, autosaves, battery and crossing objectives and victory. Supply a fresh `--profile`.
* For the OpenGL compatibility build, set `TIDELINE_GPU_PROFILE=1` to log pass timings when OpenGL timer queries are supported. Run `./build/tide-coastal > league.csv` on a native test build for 72 matched sea and land pairs plus 576 Crosswind games.
* For a full network test, launch a default server, then two clients with `--smoke --connect 127.0.0.1:48900` and distinct fresh profiles. Compare each `net-result.txt` with the final server line.
* `--benchmark --size 3840x2160 --profile /tmp/tideline-bench` times 90 rendered frames after ten warm-up frames. It turns the camera over a synthetic 1,000-entity scene. The measurement includes drawing and GPU completion, and excludes simulation and display swaps.
* Use `--battle-benchmark` for 900 measured frames with the same two armies as `tide-tests`. It includes 300 ticks of movement and combat with three frames per tick. Compare the surviving count and hash with `tide-tests` to check that rendering did not change the simulation. Both benchmarks run uncapped in a hidden window.

Run the graphical regression suite with `python3 tests/visual.py ./build/tideline ./build/tide-tests` on Linux. It uses temporary profiles, runs `--smoke`, `--smoke-teams`, `--smoke-harbor` and `--smoke-campaign`, compares 1080p and 4K battle hashes with the simulation-only result and connects graphical clients to four-player, eight-player and mixed TCP sessions.

Regenerate `Fleet-roster.csv` with `./build/tide-tests --roster > Fleet-roster.csv`. The simulation checks construct each fleet's full technology tree with extra starting credits and verify training, queue cancellation, boarding, targeting, repair, detection and replay.

To package on an x86-64 Ubuntu builder, install NSIS and squashfs-tools. Put the two Windows x64 DLLs in the Windows build directory. Run `python3 packaging/bundle.py dist --linux build --windows build-win`. Either platform may be omitted. To also create the AppImage, add `--appimage-sdk PATH` pointing to the pinned uruntime 0.8.5 lite executable named `uruntime` and `uruntime.LICENSE`. The script checks both digests and generates SHA-256 checksums for the output.

The two bundled typefaces are DejaVu. See the notices in `assets` for the fonts and PL_MPEG film decoder and in `third_party` for SDL3 and SDL3_ttf. Packaged builds include extra library notices.
