# Aurora Engine 2.0 · Tideline

**Beta 1 development branch** · [SDL3 GPU and performance](engine2/SDL3-GPU.md) · [Plan and measurements](engine2/BETA1.md) · [Gameplay changes](engine2/BETA1-GAMEPLAY.md)

Build this branch locally for Beta 1. The download links below still point to the public Alpha 15 build. Start a new skirmish and switch **Players & teams → Classic rules** to **Advanced Warfare** to try Beta 1 movement, combat and AI.

**Command Azure, Ember or Veil in a standalone 3D real-time strategy game.** Build a coastal base, protect your supply lines and land troops behind enemy defenses. Play the five chapters of *The Silent Channel*, fight the AI or host a match for two to eight players. All game files are included.

[Download Alpha 15](#download-alpha-15) · [First match](engine2/README.md#first-match) · [Field controls](engine2/FIELD-CONTROLS.md) · [Host a game](engine2/MULTIPLAYER.md) · [Build from source](engine2/README.md#build-from-this-directory)

[![Glasswater Bay at midnight. Searchlights sweep across the water and the shipyard windows glow beside the road.](engine2/screenshots/tideline-night.jpg)](engine2/screenshots/tideline-night.jpg)

*Glasswater Bay at midnight in Alpha 15. Select the image to open the 4K in-engine capture.*

## Download Alpha 15

**Already running Alpha 9 or 14?** Open **Updates → Check now**, download Alpha 15 and choose **Install & restart**. New players and anyone on Alpha 8 or earlier can use the packages below. [Update settings](engine2/README.md#updating-from-an-earlier-alpha)

| Platform | Direct download | Installation |
| --- | --- | --- |
| Windows x64 | [Windows installer (.exe)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.15/Tideline-Windows-x64-Setup.exe) | Run Setup, then open **Aurora Tideline** from Start. |
| macOS 11+ · Apple Silicon and Intel | [Universal disk image (.dmg)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.15/Tideline-macOS-Universal.dmg) | Open the image and drag **Aurora Tideline** into Applications. |
| Linux x86-64 · portable | [AppImage](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.15/Tideline-x86_64.AppImage) | Make the file executable and open it. |
| Linux x86-64 · installed | [Linux installer (.run)](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.15/Tideline-Linux-x86_64.run) | Run `sh Tideline-Linux-x86_64.run` in the download folder. |

[Release notes](https://github.com/faisal0788/aurora/releases/tag/v2.0.0-alpha.15) · [SHA-256 checksums](https://github.com/faisal0788/aurora/releases/download/v2.0.0-alpha.15/SHA256SUMS.txt) · [Installation and controls](engine2/README.md#play-the-alpha) · [Build from source](engine2/README.md#build-from-this-directory)

The Windows installer is unsigned. The Mac app is ad-hoc signed and has no Apple notarization. macOS may block downloaded copies. The Linux packages were built on Ubuntu 24.04.

## What’s new in Alpha 15

Open **Time & weather** on the main menu. For a quick sunset, choose **17:00**, **2 min** and **Clear**. Start a skirmish on Glasswater Bay and follow a convoy as the streetlights come on.

- **Day and night.** Follow the sun and moving shadows through a full day, or hold the light at a favorite hour. A new solo skirmish starts at 09:00 with a ten-minute day.
- **Changing weather.** Fog drifts over the harbor, rain gathers on roads and thunder follows lightning. Try a sandstorm or let the weather change on its own. [Weather controls](engine2/FIELD-CONTROLS.md#time-and-weather)
- **Optional visibility rules.** Weather is visual by default. In **Advanced Warfare**, choose **Affect sight & radar** to let darkness and weather shorten detection ranges. The field clock shows the penalties. [Gameplay guide](engine2/ADVANCED-WARFARE.md)

Use Alpha 15 for the host, players and spectators in weather-enabled matches. [Multiplayer setup and compatibility](engine2/MULTIPLAYER.md#weather-and-time-of-day)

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
