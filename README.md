# Aurora Engine 2.0 · Tideline

**Beta 6 playtest** · [Play online](https://games.arc.net.pk/tideline) · [SDL3 GPU and performance](engine2/SDL3-GPU.md) · [Beta 4 measurements](engine2/BETA4.md) · [Gameplay changes](engine2/BETA1-GAMEPLAY.md)

Open **Multiplayer** to find a public game or invite a friend with a ten-character code. [See available rooms](https://games.arc.net.pk/tideline#rooms).

**Command Azure, Ember or Veil in a standalone 3D real-time strategy game.** Build a coastal base, protect your supply lines and land troops behind enemy defenses. Play the seven missions of *The Silent Channel*, fight the AI or host a match for two to eight players. All game files are included.

[Download Beta 6](#download-beta-6) · [First match](engine2/README.md#first-match) · [Field controls](engine2/FIELD-CONTROLS.md) · [Host a game](engine2/MULTIPLAYER.md) · [Build from source](engine2/README.md#build-from-this-directory)

[![Harbor Watch, a campaign mission. An Azure base and its tanks hold the coast road beside a crystal field.](engine2/screenshots/tideline-beta6.jpg)](engine2/screenshots/tideline-beta6.jpg)

*Harbor Watch, the third mission of the new campaign. Select the image for the full 4K capture.*

<a id="download-beta-1"></a>
<a id="download-beta-2"></a>
<a id="download-beta-3"></a>

<a id="download-beta-4"></a>

<a id="download-beta-5"></a>

## Download Beta 6

Already running Alpha 9 or later? Open **Updates → Check now** and choose **Download update**, then **Install & restart**. Your saves and settings are stored separately. For a fresh install, use the downloads below.

| Platform | Direct download | Installation |
| --- | --- | --- |
| Windows x64 | [Windows installer (.exe)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-Windows-x64-Setup.exe) | Run Setup, then open **Aurora Tideline** from Start. |
| macOS 11+ · Apple Silicon and Intel | [Universal disk image (.dmg)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-macOS-Universal.dmg) | Open the image and drag **Aurora Tideline** into Applications. |
| Linux x86-64 · portable | [AppImage](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-x86_64.AppImage) | Make the file executable and open it. |
| Linux x86-64 · installed | [Linux installer (.run)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/Tideline-Linux-x86_64.run) | Run `sh Tideline-Linux-x86_64.run` in the download folder. |

[Online service](https://games.arc.net.pk/tideline) · [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v2.0.0-beta.6/SHA256SUMS.txt) · [Installation and controls](engine2/README.md#play-beta-6) · [Build from source](engine2/README.md#build-from-this-directory)

Check for Direct3D 12 on Windows, Metal on macOS or a Vulkan driver on Linux before updating. The Windows installer is unsigned. The Mac app is ad-hoc signed and has no Apple notarization. macOS may block downloaded copies. The Linux packages were built on Ubuntu 24.04.

## What’s new in Beta 6

- **A new campaign.** *The Silent Channel* is now seven missions with a new story, voiced radio lines and scenes staged in the game. The first two missions teach the controls and never attack before you are ready. Choose **Relaxed** for smaller attacks.
- **A new opening film.** Start the game with `--intro` to see it again.
- **Smoother movement.** Tanks, haulers, ships, aircraft and infantry follow curved paths and turn at a speed that suits their weight. Turrets rotate onto a target.
- **Traffic that drives properly.** In solo games cars keep to the right, slow for corners and give way. Online games keep the Beta 5 routes.
- **Hold time.** In solo games press **Z** to stop the clock and give orders, or **-** and **=** to change speed.
- **Clearer menus and terrain.** Text, notices, coastlines and rock faces are easier to read.

[![The seven missions of The Silent Channel with the Low Water briefing open](engine2/screenshots/tideline-beta6-campaign.jpg)](engine2/screenshots/tideline-beta6-campaign.jpg)

Progress and saves from the earlier five-chapter campaign are not carried over. Skirmish saves and recordings still load. Large battles ran 3 to 7% slower than Beta 5 in our tests on an RTX 3070. If yours feel slow, set Settings → World resolution to **Performance**.

## Also in Beta 5

Choose **Battlefield** in Skirmish to compare maps, preview terrain and see numbered starting positions. Use **Players & teams → Change map** to switch maps during setup.

- **Two players** can fight across Port Calder’s river bridges, through the forests of Cedar Pass or between the fjords of Frostline.
- **Four players** can contest the island roads of Ibis Delta, the desert towns of Saltwind or the farms of Orchard Run.
- **Traffic and wildlife** move through the new maps. Select an armed unit, then **Ctrl + right-click** a visible vehicle, animal, tree or civilian building to attack it. Clearing a tree or building opens its tile. Scenery grants no credits or experience.

[![The map chooser with Port Calder highlighted](engine2/screenshots/tideline-beta5-chooser.jpg)](engine2/screenshots/tideline-beta5-chooser.jpg)

## Also in Beta 4

- **Read promotions on the battlefield.** One, two or three gold chevrons show the rank. Look for matching insignia on the model and listen for “Unit promoted.”
- **Inspect a unit.** Hover over the selected unit’s card to compare its current weapon, reload, range and bonuses with its base values. Hover over a production card before buying.
- **Try a solo Advanced Warfare skirmish.** Commanders now respond to armour and early naval pressure. [See the mirrored tests and remaining balance gaps](engine2/BETA4-BALANCE.md).
- **Try Performance** under Settings → World resolution. This caps the battlefield at 1080 lines and keeps the interface at display resolution. The 100% setting still renders at native resolution.
- **Watch Ember’s Ashfall.** Its new missile has three levels of detail, lit fins and wind-driven exhaust. Damage and fallout rules are unchanged.

[![Elite Bastion and its combat details](engine2/screenshots/tideline-beta4-card.jpg)](engine2/screenshots/tideline-beta4-card.jpg)

## Also in Beta 3

Open **Multiplayer** to see live public rooms. **Quick match** pairs you with the next available opponent. **Create private** gives you a code to share with a friend. Choose **Direct IP / LAN** to host your own game.

[![Tideline Beta 3 lists open 1v1 and 2v2 rooms. One player is waiting in Glasswater Bay.](engine2/screenshots/tideline-beta3-online.jpg)](engine2/screenshots/tideline-beta3-online.jpg)

## Also in Beta 2

- **Beginner difficulty** limits the AI to one new military order every 12 seconds across its whole base. Miners and mobile HQs can still restore its economy.
- **Construction complete** plays when your structure is ready. Expedition announces it when you can place it. Rapid announces it when the building finishes on the battlefield.
- **Sharper maps** add detail to the coastline, roads and ground. Press **T** to see the tactical map. It now renders at 1536 × 1056 on a 1080p display and 2816 × 1936 at 4K.

[![The same tactical map at 4K in Beta 1 and Beta 2](engine2/screenshots/tideline-beta2-map.jpg)](engine2/screenshots/tideline-beta2-map.jpg)

## Battlefield and controls

- **The full battlefield now uses SDL3 GPU.** This includes terrain, vehicles, buildings, particles, weather, lighting, the HUD and tactical map. [Compare the frame rates at 1080p and 4K](engine2/SDL3-GPU.md).
- **Advanced Warfare** adds new movement, combat and tactical AI options. Choose Classic for the earlier rules. [Gameplay and balance](engine2/BETA1-GAMEPLAY.md)
- **Press T** to open the tactical map. Try **Time & weather** at 17:00 with a two-minute day to watch the lights come on around the harbor.

Update hosts, players and spectators to Beta 6 together. [Multiplayer setup](engine2/MULTIPLAYER.md)

## Explore Tideline

[![Tideline Alpha 14 on Glasswater Bay. Three Azure units are selected beside the coast. The Field orders panel shows a wedge formation and aggressive stance.](engine2/screenshots/tideline-coast.jpg)](engine2/screenshots/tideline-coast.jpg)

*Glasswater Bay in Advanced Warfare. Select the image to inspect the 4K gameplay capture.*

Choose **Start campaign → First Landing** for a guided introduction. In a skirmish, **Rapid** starts with a working base and **Expedition** starts with a mobile HQ. Use the [map editor](engine2/README.md#maps-and-profiles) to design a battlefield or explore 532 designs in **Model library**.

[Fleet roster](engine2/Fleet-roster.csv) · [Engine source](engine2/) · [Graphics and gameplay roadmap](engine2/GRAPHICS-ROADMAP.md) · [Development and testing](engine2/AAA-ROADMAP.md) · [Engine milestones](ENGINE-2-PLAN.md)

## Report a bug or contribute to Tideline

[Report a Tideline bug](https://github.com/faisal0788/aurora/issues/new?template=tideline-bug.yml) with the version, platform and steps to reproduce it. Artists can [download the 532 editable Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Preview-Blender-Scenes.zip) and follow the [Tideline model guide](studio/blender/README.md).

## Aurora Meridian is retired

Preview 15 was the final release of the *Yuri’s Revenge* mod. Development, bug fixes and support now focus exclusively on Tideline. Meridian saves and multiplayer rooms are incompatible with Tideline.

[Archived guide and credits](https://github.com/faisal0788/aurora/blob/v0.1.0-preview.15/README.md) · [Final Meridian release](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.15)
