# Tideline Beta 4 playtest

21 December 2026 · [Install](README.md#play-beta-4) · [Balance data](BETA4-BALANCE.md) · [First-play observation sheet](playtest/README.md)

## See a unit earn Elite

Select a Bastion. Follow the gold chevrons by its health bar and the matching paint on its gun. A qualifying enemy kill promotes the unit one step, up to Elite. Refit can give new units their first step. The Veteran order in Advanced Warfare is a timed effect with a separate cooldown.

[![Battlefield promotion](screenshots/tideline-beta4.jpg)](screenshots/tideline-beta4.jpg)

Hover over the selected unit card to see how its weapon compares against different armour classes. Check the production card to see the base values before buying. An unavailable target class and a low damage multiplier have different labels. The same calculations drive the preview and the simulation.

[![Unit inspector and armour matchups](screenshots/tideline-beta4-card.jpg)](screenshots/tideline-beta4-card.jpg)

## Performance

In Settings, cycle **World resolution** to **Performance**. The menus and overlays retain output resolution. The 3D view is limited to 1,080 lines and uses cheaper shadows. Choose 100% for a full-resolution world. Performance mode is optional.

Each result shows average FPS and 95th-percentile frame time in milliseconds. Smaller frame times are better. These are single runs with 900 rendered frames per case. Small variations between runs are expected.

| Device and output | Entities | Beta 3 High | Beta 4 High | Beta 4 Performance |
| --- | ---: | ---: | ---: | ---: |
| M4 Metal, 1080p | 1,000 | 60.8 / 17.40 | 60.6 / 17.55 | — |
| M4 Metal, 1080p | 2,048 | 47.4 / 24.10 | 47.0 / 24.16 | — |
| M4 Metal, 4K | 1,000 | 39.6 / 26.66 | 39.5 / 26.33 | 75.3 / 14.11 |
| M4 Metal, 4K | 2,048 | 33.1 / 33.11 | 32.5 / 33.66 | 64.7 / 17.53 |
| RTX 3070 Vulkan, 1080p | 1,000 | 160.9 / 8.78 | 172.7 / 7.57 | — |
| RTX 3070 Vulkan, 1080p | 2,048 | 112.5 / 11.76 | 117.4 / 10.96 | — |
| RTX 3070 Vulkan, 4K | 1,000 | 115.9 / 11.01 | 115.4 / 11.04 | — |
| RTX 3070 Vulkan, 4K | 2,048 | 82.4 / 15.35 | 82.1 / 15.54 | — |

On M4, the Performance preset averaged more than 60 FPS at 4K output in both scenarios. In the larger test the 95th percentile still exceeded the 16.67 ms frame budget. Native 4K High remains below 60 on M4.

For a matched run, use a clean profile and run the client with `--no-updates --size 3840x2160 --battle-benchmark` or `--mass-benchmark`. Repeat at `1920x1080`. Tests used automated rendering with dummy audio on Linux and Apple Silicon. The runs ended at tick 300 with identical simulation hashes across builds and graphics settings.

## Coverage and open questions

- Linux and macOS passed 32 tests each. The 98 mobile models rendered at four ranks without changing depth. The library checks covered 532 portraits and two views per model. Fine markings can be hard to see at a distance. The chevrons provide an additional cue.
- For repeatable promotion and missile frames use `--rank-scenes` or `--ashfall-scenes` with a separate writable `--profile` directory. The 1080p and 4K comparison pairs use fixed inspection cameras. The close missile shot exceeds the normal player zoom. The camera harness also ran against the Beta 3 renderer. The same game ticks matched on Linux, Apple Silicon and the Windows build under Wine.
- Eight clients completed two 3,200-tick Advanced Warfare rounds through a local delay proxy adding 120 ms round trip. The test interrupted one connection and checked rejoin, a rematch and replays. All peers agreed with the host. Short tests also covered zero and 300 ms added delay. See [the test harness](tests/latency.py).
- The installer checks covered upgrades from Beta 3 on Linux, Apple Silicon and Windows under Wine. The universal app also ran as x86-64 under Rosetta. These tests use dummy audio. Native display scaling, physical GPUs, input, speakers and headphones need additional device testing.
- AI trials showed a narrower naval opening advantage. Ember still leads in Expedition. See the [mirrored match results](BETA4-BALANCE.md). The 36 scripted Beginner openings do not establish the target of eight of ten first-time players succeeding unaided in five minutes. Human fleet balance, navigation, accessibility and listening sessions remain open.
