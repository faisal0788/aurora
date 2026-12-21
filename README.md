# Aurora Engine 2.0 · Tideline

**Command Azure, Ember or Veil in a standalone 3D real-time strategy game.** Build a coastal base, protect your supply lines and land troops behind enemy defenses. Play the five chapters of *The Silent Channel*, fight the AI or host a match for two to eight players. All game files are included.

[Download Alpha 14](#download-alpha-14) · [First match](engine2/README.md#first-match) · [Field controls](engine2/FIELD-CONTROLS.md) · [Host a game](engine2/MULTIPLAYER.md) · [Build from source](engine2/README.md#build-from-this-directory)

[![Tideline Alpha 14 on Glasswater Bay. Three Azure units are selected beside the coast. The Field orders panel shows a wedge formation and aggressive stance.](engine2/screenshots/tideline-coast.jpg)](engine2/screenshots/tideline-coast.jpg)

*Glasswater Bay in Advanced Warfare. Select the image to inspect the 4K gameplay capture.*

## Download Alpha 14

**Already running Alpha 9?** Open **Updates → Check now**, download Alpha 14 and choose **Install & restart**. New players and anyone on Alpha 8 or earlier can use the packages below. [Update settings](engine2/README.md#updating-from-an-earlier-alpha)

| Platform | Direct download | Installation |
| --- | --- | --- |
| Windows x64 | [Windows installer (.exe)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.14/Tideline-Windows-x64-Setup.exe) | Run Setup, then open **Aurora Tideline** from Start. |
| macOS 11+ · Apple Silicon and Intel | [Universal disk image (.dmg)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.14/Tideline-macOS-Universal.dmg) | Open the image and drag **Aurora Tideline** into Applications. |
| Linux x86-64 · portable | [AppImage](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.14/Tideline-x86_64.AppImage) | Make the file executable and open it. |
| Linux x86-64 · installed | [Linux installer (.run)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.14/Tideline-Linux-x86_64.run) | Run `sh Tideline-Linux-x86_64.run` in the download folder. |

[Release notes](https://github.com/faisal0788/aurora/releases/tag/v2.0.0-alpha.14) · [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.14/SHA256SUMS.txt) · [Installation and controls](engine2/README.md#play-the-alpha) · [Build from source](engine2/README.md#build-from-this-directory)

The Windows installer is unsigned. The Mac app is ad-hoc signed and has no Apple notarization. macOS may block downloaded copies. The Linux packages were built on Ubuntu 24.04.

## What’s new in Alpha 14

This release brings together the Alpha 10–14 milestones. **Classic remains the default.** For the new rules, open **Players & teams**, click **Classic rules** to switch to **Advanced Warfare**, then choose **Glasswater Bay** and **Rapid start**.

- **Lead a formation.** Select a squad, press **O**, choose **Wedge** and right-drag toward the enemy to set the facing. Armor is strongest at the front. Infantry can take cover and occupy buildings. [Advanced Warfare guide](engine2/ADVANCED-WARFARE.md)
- **Fight across land, air and sea.** Demolish a bridge, send fighters on interception patrols or land troops on a beach. Aircraft return for ammunition and wrecks can block a route.
- **Manage the front.** Press **T** for the tactical map or **J** to jump to an alert. Drag a line of defenses and reorder production without interrupting the active job. [Controls and replay shortcuts](engine2/FIELD-CONTROLS.md)
- **Face four commander styles.** Balanced, Raider, Builder and Siege commanders scout, flank, retreat and adapt production. Faction balance still varies by start mode. [AI playtest results](engine2/ALPHA13-BALANCE.md)
- **See the battle unfold.** Updated materials, shoreline reflections and moving cloud shadows accompany factory rollouts, vehicle tracks, collapsing buildings and persistent impact scars.
- **Play or watch online.** Quick match queues players on the selected host. Hosts can enable live spectators. Replays support bookmarks and single-tick stepping. [Multiplayer guide](engine2/MULTIPLAYER.md)

Use the same Alpha 14 build for the server, players and spectators. Alpha 9 multiplayer rooms are incompatible.

## Explore Tideline

Choose **Start campaign → First Landing** for a guided introduction. In a skirmish, **Rapid** starts with a working base and **Expedition** starts with a mobile HQ. Use the [map editor](engine2/README.md#maps-and-profiles) to design a battlefield or explore 532 designs in **Model library**.

[Fleet roster](engine2/Fleet-roster.csv) · [Engine source](engine2/) · [Graphics and gameplay roadmap](engine2/GRAPHICS-ROADMAP.md) · [Development and testing](engine2/AAA-ROADMAP.md) · [Engine milestones](ENGINE-2-PLAN.md)

## Report a bug or contribute to Tideline

[Report a Tideline bug](https://github.com/faisal0788/aurora/issues/new?template=tideline-bug.yml) with the version, platform and steps to reproduce it. Artists can [download the 532 editable Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Preview-Blender-Scenes.zip) and follow the [Tideline model guide](studio/blender/README.md).

## Aurora Meridian is retired

Preview 15 was the final release of the *Yuri’s Revenge* mod. Development, bug fixes and support now focus exclusively on Tideline. Meridian saves and multiplayer rooms are incompatible with Tideline.

[Archived guide and credits](https://github.com/faisal0788/aurora/blob/v0.1.0-preview.15/README.md) · [Final Meridian release](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.15)
