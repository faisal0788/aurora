# Aurora · Preview 7

[Downloads and checksums](https://github.com/faisal0788/aurora/releases/tag/v0.1.0-preview.7) · [Installation](https://github.com/faisal0788/aurora/blob/v0.1.0-preview.15/README.md#installation) · [Artist guide](studio/blender/README.md)

This is a single-player skirmish preview. It includes the [Preview 5 art and environment work](PREVIEW-5.md) and [Preview 6 animation and silhouette fixes](PREVIEW-6.md). A compatible local copy of Yuri’s Revenge 1.001 is required.

## Interface and sound

The new faction menus, production cards, selection panel and contextual cursors respond to the host’s current state. The attack cursor uses a high-resolution crosshair centered on the physical click.

Try Breakwater Bay. Move the camera from a working base to the shore, turn the camera and zoom in on a moving group. Vehicle engines, rotors, factories, hydraulics, power, surf, foliage and rain share a stereo mix. Position and zoom affect the balance. Thunder follows the flash, and clicks have a different sound for each faction. **Ctrl + M** toggles the added layer independently of the original voices and music.

The renderer reads visible objects and confirmed effects. The mixer uses a bounded set of voices. Audio synthesis has its own timing and random state.

## Crowd rendering

Small, unselected animated models now use their existing simplified meshes at a larger range of distances. Selection and close views retain the previous detail thresholds. **Ctrl + F6** switches graphics quality.

The table shows elapsed rendering time per frame for a staged scene with 512 animated infantry on a GeForce RTX 3070. The measurements exclude simulation, input and window presentation. They measure one scene and do not predict frame rates for a full match.

| Display and preset | Prior rendering | Preview 7 |
| --- | ---: | ---: |
| 3840 × 2160 High | 22.23 ms | 18.56 ms |
| 1920 × 1080 High | 21.58 ms | 18.20 ms |
| 1920 × 1080 Economy | 3.23 ms | 2.14 ms |

## Checks and limits

- The same saved skirmish ran with the renderer disabled, enabled and disabled again. All nine sampled state comparisons through tick 240 matched. Each run deployed the construction vehicle, selected twelve units and moved eleven.
- Two Linux clients with Aurora enabled matched at all nine checkpoints on one computer. Both deployed and moved a group. This loopback test does not establish compatibility across separate computers or with online services.
- All three faction skirmishes reached a result. The Allied and Soviet campaign openings were checked. On Linux a radar movie could keep requesting its final frame with either renderer. The patched host yielded at the end of the clip, and the Allied replay progressed in both modes. Complete campaigns remain unverified.
- The yard, power plant, refinery and miner showed no unexpected gaps or changes in scale across 3,209 presentations. The ore test followed a miner from empty through 30%, 70% and full to empty after unloading.
- The combat check verified the new cursor, order lines and visible losses. One earlier capture exceeded the fog mask comparison limit by about 0.05 percentage points. The repeat passed with the original 1.8% threshold. Extreme camera angles can still expose inconsistencies at the edge of the host view.
- Both Linux packages installed and entered gameplay. The Windows build entered gameplay under Wine. Full gameplay on native Windows hardware remains unverified. The installers are unsigned.
- The audio regression checks stereo direction, continuity across buffers, three faction cues, delayed thunder and 512 simultaneous inputs. The model library contains 532 base scenes. Five additional motion scenes reproduce the nine exported gesture tracks.

## Repeating the checks

Run the audio test independently from the repository root with a C11 compiler.

~~~sh
cc -std=c11 -O2 -Wall -Wextra tests/mixer.c -lm -o mix-test
./mix-test
~~~

For the game checks, use the configured Linux build environment and local game files. The parity command takes a private skirmish save. Replace the example path with your test save. The network test uses two temporary profiles and needs approximately 4 GB of free temporary space.

~~~sh
python3 build.py --test
bash tests/stability.sh --quick
bash tests/checkpoint-3.sh --quick
bash tests/field-ui.sh --quick
PARITY_SAVE=/path/to/skirmish.sav AURORA_SKIRMISH_AUDIT=1 bash tests/parity.sh --quick
AURORA_TEST_BOTH=1 python3 tests/network.py
bash tests/coast.sh --4k
~~~

The one-minute showcase uses nine staged views from the renderer followed by a captured coastal skirmish. The music was composed for the video. It is separate from the in-game sound layer.
