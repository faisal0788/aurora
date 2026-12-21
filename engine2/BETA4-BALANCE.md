# Beta 4 skirmish field checks

21 December 2026 · Linux x86-64 · Release · GCC 13.3

**The revised computer commanders reduced the advantage of opening by sea on Glasswater Bay.** Across all personality combinations, the same attacker won 84 more games with a proactive naval opening than without one, down from 118. Ember still leads Expedition. Results for Azure and Veil vary by terrain and opponent. These trials measure computer players. Human match balance, control feel and the ten-person first-play target remain unverified.

## What changed

In new Advanced Warfare solo skirmishes, a Regular, Veteran or Expert commander with at least four troops gives extra priority to a first long-range armour piercer, such as a Pike or Needle ray. A queued gun counts. Recent evidence of naval pressure raises the priority of aircraft able to hit ships. The commander still has to afford the unit and meet its prerequisites. No unit statistics, funds, visibility or human orders changed.

The revised behaviour is recorded as `WATCH12`, including on save, replay seek and restart. Older clients cannot read these new recordings. Existing `WATCH11` recordings, Classic, Beginner-only games, campaigns and network games retain the previous decisions. The `TIDE6` map format and `TIDELINE-11` host protocol are unchanged.

## Crosswind

Each revision played 1,728 duels. Each seed covers both starts, all three fleet pairings, both banks, four matching commander styles and three difficulty levels. Each percentage is a fleet's wins divided by its own finished duels. The time limit was 9,600 ticks, or eight simulated minutes.

| AI | Start | Games | Azure | Ember | Veil | Unfinished |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Beta 3 | Rapid | 864 | 55.3% | 40.6% | 54.1% | 1 |
| Beta 4 | Rapid | 864 | 50.8% | 43.2% | 56.0% | 5 |
| Beta 3 | Expedition | 864 | 44.3% | 61.0% | 44.6% | 5 |
| Beta 4 | Expedition | 864 | 42.4% | 60.3% | 47.3% | 3 |

Seeds 800–805 informed tuning. Across both starts on those seeds, Needle ray deployments increased from 2,428 to 3,038 and Pikes from 898 to 1,773. Azure Rapid wins fell from 59.6% to 52.3% while Veil Expedition wins rose from 40.1% to 46.3%. Across all twelve seeds, Veil averaged 15,255 credits delivered per minute in completed Expedition games, up from 15,171. Ember averaged 13,205, up from 13,194. Each game has equal weight. The income figures alone do not explain Ember's lead.

**Fresh seeds 900–905** show the limits of this change. Azure Rapid fell from 51.0% to 49.3%, Ember rose from 39.6% to 43.6% and Veil fell from 59.4% to 57.2%. On Expedition the changes were small. Azure went from 43.5% to 43.9%, Ember from 57.3% to 57.8% and Veil from 49.1% to 48.3%.

Two additional mixed-personality schedules each included 144 duels and 36 team matches. All finished. Out of 96 duels per fleet, Azure won 59 and 60 games, up from 54 and 59. Ember won 49 and 45, down from 51 and 47. Veil won 36 and 39, compared with 39 and 38. Human trials should include Azure's Rapid rush, Ember's Expedition armour and Veil's ability to convert income into counters.

## Glasswater Bay

Each pair toggles only the attacker's proactive naval opening. The land-first version still permits a response to enemy ships. Fleet assignment, bank, difficulty, start and personalities are held fixed. The Raider versus Balanced subset is included in the full 16-style grid.

| Schedule | AI | Pairs | Land-first wins | Sea-first wins | Land / sea timeouts | Sea games with interception | Sea games targeting a miner or depot |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raider vs Balanced | Beta 3 | 72 | 26 | 44 | 1 / 1 | 72 | 48 |
| Raider vs Balanced | Beta 4 | 72 | 27 | 37 | 0 / 0 | 72 | 45 |
| All styles | Beta 3 | 1,152 | 516 | 634 | 11 / 15 | 1,147 | 731 |
| All styles | Beta 4 | 1,152 | 533 | 617 | 8 / 11 | 1,149 | 720 |

An interception means a defender targeted a boat. It does not imply the boat sank. In the full grid Azure still won 255 of 384 sea-first games, down from 287. Ember won 206, up from 195, and Veil won 156, up from 152. The median time between sighting a ship and targeting one remained 4.65 seconds.

## Congestion and first play

A hundred tanks reached distinct destinations through a two-cell bottleneck in 60.70 seconds under Classic and 62.45 seconds under Advanced Warfare. Two mixed routes with 112 units including 64 boats finished in 50.30 and 40.10 seconds under Classic, and 46.55 and 49.45 seconds under Advanced Warfare. The order tests check collisions and arrival. These are simulation times.

All 36 scripted Beginner openings on Glasswater Bay completed under five minutes. The test covered both banks, both rules and every player/opponent fleet pairing in Expedition. It deployed at 12 seconds and placed a generator and refinery at 34 and 54 seconds. The first delivery arrived at 60.50–64.30 seconds. A counterattack against a visible attacker was accepted at 191.40–203.75 seconds. A separate passive-start check counted five additional combat units or queued orders for Beginner at 90 seconds, compared with 27–31 for Regular.

The [first-play protocol](playtest/README.md) requires eight of ten different first-time players to deploy, earn income and order a counterattack independently within five minutes. No participant observations were collected in these tests.

## Reproduction

All 28 headless tests passed. Seven focused tests passed again after extending the movement fixtures. The `--beta` reference output matched the previous simulation byte for byte on seeds 800–805, both quick schedules and the 72-pair Glasswater subset, including match hashes. Use `--adaptive` for the new solo decisions. In the match CSV, Crosswind terrain IDs are the seed plus two. The two smaller terrain IDs are reserved for named maps.

Run from the engine2 directory.

```sh
cmake -S . -B build-balance -DCMAKE_BUILD_TYPE=Release -DBUILD_CLIENT=OFF -DBUILD_TESTING=ON
cmake --build build-balance --parallel 6
ctest --test-dir build-balance --output-on-failure --parallel 3
cd build-balance
for rev in beta adaptive; do
  mkdir -p "$rev"
  for seed in 800 900; do
    ./tide-balance --"$rev" --crosswind "$seed" 6 --threads 6 --out "$rev"/beta"$seed"
  done
  ./tide-balance --"$rev" --quick --threads 6 --out "$rev"/betaquick
  ./tide-balance --"$rev" --quick --validation --threads 6 --out "$rev"/betaval
  ./tide-coastal --"$rev" --glasswater > "$rev"/betaglass.csv
  ./tide-coastal --"$rev" --glasswater --all-styles > "$rev"/styles.csv
done
```
