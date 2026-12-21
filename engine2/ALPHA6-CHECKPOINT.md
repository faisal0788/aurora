# Tideline • Alpha 6 development checkpoint

This is a local playtest build on `engine-2.0`. The baseline was the Alpha 5 review of `11d0caf`. The first three milestones have playable implementations. Milestone 4 needs real players. The plan calls for broader production after that test.

| Milestone | Available in this build | Evidence and remaining work |
| --- | --- | --- |
| 1. Orders | Reachable group destinations, congestion recovery, partial-order counts, eight Shift waypoints, shared route previews and replayed commands | Glasswater groups of 16, 36 and 64 tanks received unique goals. At 60 seconds all were within two cells with zero pending orders in the three reviewed destinations. Test larger armies and irregular mixed fleets further. |
| 2. Feedback | Close inspection, grouped status and strategic badges, high contrast, contextual alerts, field guide, captions and an after-action report | The muted jump, slot recovery, remapping, audio mix and checkpoint retry have automated coverage. Human recognition, speech clarity and time to locate a threat still need measurement. |
| 3. Battlefield | Harbor Watch, two detailed piers, a headland battery, a sea crossing and inland roads. AI fleets can invest in naval raids, interception and support roles. | Idle loss at 1:26, light defense loss at 7:07 and combined defense victory at 10:00. The successful command script silences the battery at 0:56 and delivers the convoy at 6:07. In the shipped mission, the player leads Azure against Ember. All three fleets are available in skirmishes. |
| 4. First play | [Observation guide](playtest/README.md), ten blank rows, offline scorer and tests. The separate observer archive includes a reference defeat and a playable muted save. | No participants observed yet. Target at least eight of the same ten first-time players independently deploying, banking income and ordering a counterattack in 300 seconds. Ask each about defeat afterward. |
| 5. Expansion | Some infrastructure is available early, including an optional private lobby, rematch, a 20-second reconnect window, autosaves and replay regression checks. | Pending first-play results. Use observed problems to prioritize fleet-specific art and dialogue, new missions, skirmish maps, replay browsing and broader multiplayer work. |

## Audio and presentation

The bank contains two aligned 120 BPM loops, eight edited voice clips per crew for three crews and three recorded effects. The mixer provides four independent volume controls, protected radio and alert channels, spatial pan, attenuation and score ducking. Additional UI, rifle, rocket and impact sounds are synthesized. The runtime chooses lines that match supported events. Some alternate lines remain unused. Further named crew recordings across the roster are still needed. The graphics tests used an SDL dummy device. The gameplay clip captures the actual mixer offline in sync with the rendered frames.

The guide is optional. Click a live alert or press **J** for the highest priority. Toggle contrast or reduced flashes in Settings. The HUD stays at display resolution when the world scale changes. The debrief shows the latest visible attack sector. It does not reconstruct the complete unseen route. Loss counts restart on a reload.

## Verification

- The native client build passed 15 CTest cases and the headless configuration passed 14. The client suite covers the PCM bank, battle simulation, replay, coastal AI, orders, Harbor Watch, lobby, peer sessions and the observation scorer.
- Offscreen OpenGL runs covered 960 × 640, 1920 × 1080 and 3840 × 2160. Graphical 4-player, 8-player and mixed peer sessions matched their servers. The benchmark reached tick 300 with 829 survivors and hash `6559039743349807746` in the headless simulation and both resolutions.
- The Linux installer, AppImage and Windows x64 installer included the same audio bank. All three packaged versions reached the scripted Harbor Watch victory with hash `17876574276923281726`. The Windows executable and installer were exercised with Wine and software rendering. Native Windows driver, hardware audio and network behavior still need verification.
- The optional lobby needs peers on the same build. Use a trusted LAN or private VPN. A client can automatically recover its seat while the original process remains open. The connection has no transport encryption or public matchmaker. Saves now use SESSION1 with WATCH7 and multiplayer uses TIDELINE-7.

### 1,000-unit stress test

GeForce RTX 3070, Linux, 900 uncapped measured frames with GPU completion. Each run used the same battle. The target for a performance configuration was a 95th-percentile frame time below 16.7 ms. Use Settings to select the preset and world scale together.

| Display | Graphics | World scale | Mean FPS | 95th percentile |
| --- | --- | --- | ---: | ---: |
| 1080p | High | 100% | 48.0 | 23.61 ms |
| 1080p | High | 85% | 96.6 | 12.23 ms |
| 1080p | Medium | 85% | 104.7 | 11.57 ms |
| 4K | High | 100% | 28.2 | 39.22 ms |
| 4K | Medium | 70% | 70.3 | 15.79 ms |
| 4K | Low | 70% | 83.8 | 13.69 ms |

The scaled runs meet the target on this machine. High at native resolution misses it and ran slower than the original review in this stress case. The original review reported 55.6 FPS at 1080p and 32.6 at 4K. These measurements came from different runs and builds. Profile the model draw pass next. At 4K Medium and 70% scale it accounted for about 10.9 ms per frame.

### Balance risk

The 720-game coastal study reproduced byte-for-byte across two integrated runs. In the 72 matched Glasswater cases, Raider won 21 with a naval opening and 9 with a land opening. Each set had one timeout. The naval variant targeted the economy in 69 games and triggered an interception in all 72. These are scripted bot comparisons.

In completed Expedition games involving Ember, Ember won 100 of 189 on Crosswind seed 0 and 137 of 192 on seed 1. Median first ore collection came at 24.25 and 20.70 seconds respectively. Among second refineries that came under fire, median first damage came at 108.03 and 92.83 seconds. Test ore access and expansion cover before changing fleet-wide stats. Large groups of escorts can also bunch near a single quay, especially if all ships are sent to the ferry destination.

See [build and test commands](README.md#checks-for-developers) for reproducing the automated checks.
