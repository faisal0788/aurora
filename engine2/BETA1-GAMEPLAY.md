# Beta 1 gameplay checks

**Choose Advanced Warfare for a new Beta 1 skirmish.** A dedicated host can select the revision with `--beta`, which also enables Advanced Warfare. `--advanced` alone retains the Alpha 15 rules on older maps. A map already saved as Beta 1 selects the revision automatically. Classic and historical recordings keep their previous behavior.

## Movement and tactics

- Ground units and ships look one step ahead when equally short routes diverge. They prefer an open exit. The shared route field remains independent of live traffic.
- If the local bypass search fails, a blocked unit can ask a friendly idle unit to step into a passing bay after half a second. Two friendly units moving in opposite directions can also use a bay, hold it briefly, and resume their routes. This respects player ownership, guard duty, hold fire, entrenchment and active combat. A sealed lane still needs a free cell.
- Formation slots account for the group's original footprint, reducing crossings. Mixed surface groups use the slowest member's base pace for the march and close the final two cells individually. Aircraft stay independent. Terrain, suppression, veteran bonuses, traffic, and combat can separate a group.
- Ranged infantry can take a one-cell step into better cover between shots while sweeping or suppressed. Under fire they also try to spread away from nearby infantry. They must keep their target in range. The decision uses visible cover, has a two-second cooldown, and preserves issued missions.
- Commanders assess current ore reserves, enemy fire and accessible unloading cells before expanding. They can wait briefly for the main force to assemble, then send a paced sweep with the wing on a separate route. Support fire favors exposed artillery, disruptors and targets already within reach of friendly weapons. Purchases account for armor reserves and affordable anti-armor counters.
- Duel commanders and haulers resolve tied exits, routes and mining choices relative to their bank. No extra resources, vision, or faction-specific AI difficulty bonuses are granted.

## Balance changes

| Mechanic | Alpha 15 Advanced | Beta 1 |
| --- | --- | --- |
| Juggernaut, each of two shells at base rank | 73 | 65 |
| Sunlance, initial bolt at base rank | 98 | 107 |
| Barrage damage to nearby mobile units, inner and outer radius | 60% and 35% | 42% and 18% |
| Powered Fabrication | Extra progress every fourth tick in Expedition | Extra progress every sixth tick in both modes |
| Powered Conscription | Extra progress every fourth tick in Expedition | Extra progress every fourth tick in both modes |

Shell and bolt values precede protection, armor and elevation. Barrage retains full power on its selected target and the previous splash against buildings. Prices, payment method and starting funds are unchanged. The production changes bring Rapid support sites into use and reduce the Expedition factory advantage. The tests below measure all changes together.

## Regression checks

Linux Release, GCC 13.3. The headless CTest suite passed all 24 tests. The Beta test also passed individually with the production and heavy-weapon checks. For the movement fixtures in `tests/beta.cpp`, the simulation runs at 20 ticks per second with 256 subcells per tile.

| Fixture | Alpha 15 Advanced | Beta 1 |
| --- | --- | --- |
| Tank crosses one-cell lane with idle soldier and side bay | Still blocked at 190 ticks | Destination tile reached at tick 112 (5.6 seconds) |
| Mixed line, fast and slow member longitudinal separation after five seconds | 3,400 subcells (13.28 tiles) | 0 subcells |
| Suppressed rifleman beside woods | Remains exposed | Moves into cover and continues firing |

The passing test also checks a two-way encounter with a queued waypoint. A guard keeps its assigned position. The Builder fixture checks a second refinery, paced assembly, a coordinated sweep, combat and reconstruction from the command log.

### Compatibility

- Beta maps use `TIDE6` with Advanced enabled and the weather fields from `TIDE5`. Beta recordings use `WATCH11`. Existing session and recording wrappers still contain a self-identifying map and command log. Mismatched revisions are rejected before replay. The Beta hash includes movement pace, passing deadline, cover step and reaction timer.
- Move and Sweep reserve bit zero for append, bits 1–4 for facing and bits 5–11 for an optional pace cap. Historical revisions reject pace bits. The concrete orders travel to all peers and replay unchanged.
- Beta hosts require `TIDELINE-11` and `RESUME11` for Beta games. The server accepts v10 for earlier rules and v9 for earlier rules with default weather. A new client sends v11. Use a current host for that client. Loopback tests cover version refusal, lobby preview, spectators, paced waypoints, reconnect, cold resume, replay and rematch.
- The Beta suite pins tick 1,760 hashes from the [Alpha 15 source](https://github.com/faisal0788/aurora/tree/8161d03d2a8bb68a172a2cc5d9ef34fb9a10ef8a) for Classic, Advanced and tactical weather. The current `--advanced` output matched the archived build byte for byte for 180 quick games and 144 Glasswater games, including match hashes and the aggregate unit CSV.

## Mirrored skirmishes

Each Crosswind seed runs 144 duels across all faction pairings, both banks, both starts, all four matching commander styles and all three difficulties. Seeds 700–703 informed tuning. Seeds 800–805 were reserved for the final check. Each fleet's percentage counts its own completed games. The first-bank rate counts all completed games in the row. A match still running at 9,600 ticks is unfinished. There were no draws.

| Seeds | Rules | Start | Games | Unfinished | Azure | Ember | Veil | First bank |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 700–703 | Alpha 15 | Both | 576 | 1 | 29.7% | 61.6% | 58.7% | 41.4% |
| 700–703 | Beta 1 | Both | 576 | 3 | 48.0% | 53.0% | 49.0% | 49.9% |
| 800–805 | Alpha 15 | Both | 864 | 6 | 38.7% | 57.7% | 53.6% | 42.4% |
| 800–805 | Beta 1 | Both | 864 | 3 | 52.4% | 53.2% | 44.4% | 49.6% |
| 800–805 | Alpha 15 | Rapid | 432 | 3 | 41.6% | 41.1% | 67.2% | 43.6% |
| 800–805 | Beta 1 | Rapid | 432 | 1 | 59.6% | 41.7% | 48.8% | 48.3% |
| 800–805 | Alpha 15 | Expedition | 432 | 3 | 35.8% | 74.2% | 39.9% | 41.3% |
| 800–805 | Beta 1 | Expedition | 432 | 2 | 45.1% | 64.8% | 40.1% | 50.9% |

The quick leagues mix personalities. In each row every faction played 96 duels. All 36 additional team matches in each run finished.

| Schedule | Rules | Azure wins | Ember wins | Veil wins |
| --- | --- | ---: | ---: | ---: |
| Mixed | Alpha 15 | 49 | 59 | 36 |
| Mixed | Beta 1 | 54 | 51 | 39 |
| Validation | Alpha 15 | 32 | 60 | 52 |
| Validation | Beta 1 | 59 | 47 | 38 |

**Remaining balance risks.** The fresh Crosswind results favor Azure in Rapid and Ember in Expedition. Veil underperformed in both quick leagues. On Glasswater, the Raider's lead with a naval opener against Balanced widened. Of 72 paired starts, Alpha 15 produced 30 land wins (one unfinished) and 41 naval wins. Beta 1 produced 26 land wins and 44 naval wins, with one unfinished game in each group. Check early naval counterplay, the Veil economy and the Expedition armor advantage in human matches before claiming competitive balance. All results here are automated.

## Reproduce locally

Run from the engine2 directory. The commands put CSVs and executables under the build folder.

```sh
cmake -S . -B build-beta -DCMAKE_BUILD_TYPE=Release -DBUILD_CLIENT=OFF -DBUILD_TESTING=ON
cmake --build build-beta --parallel 4
ctest --test-dir build-beta --output-on-failure --parallel 3
cd build-beta
for rules in advanced beta
do
    ./tide-balance --"$rules" --crosswind 700 4 --threads 4 --out "${rules}700"
    ./tide-balance --"$rules" --crosswind 800 6 --threads 4 --out "${rules}800"
    ./tide-balance --"$rules" --quick --threads 4 --out "${rules}quick"
    ./tide-balance --"$rules" --quick --validation --threads 4 --out "${rules}validation"
    ./tide-coastal --"$rules" --glasswater > "${rules}glass.csv"
    python3 ../tools/report.py "${rules}700"
    python3 ../tools/report.py "${rules}800"
done
```
