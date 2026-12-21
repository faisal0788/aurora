# Alpha 13 commander and balance checks

Advanced Warfare uses the existing four strategy slots. The upgrades run in the local simulation and on the authoritative host, so the same decisions are reproduced when replaying commands. Classic keeps its previous commander behavior and hashes.

| Commander | Opening | Field behavior |
| --- | --- | --- |
| Balanced | Mix armor and air support | Assemble a line. Use shared target priorities across ground, air and sea. |
| Raider | Scout a navigable coast and fund a patrol where possible | Feint with a fast unit and send a larger flanking wing against income. Wait for armor without offshore support. |
| Builder | Survey deposits and expand early | Favor cover, stage a defensive perimeter and site later guns near exposed refineries. |
| Siege | Prioritize research and ranged weapons | Use a smaller wing, hold an artillery line and concentrate fire on strongpoints. |

All four use visible contacts and remembered sites. The scouting party reports approach routes. A decoy advances beyond the rally point, then withdraws when threatened or when its timer expires. The line holds fire until opponents approach or the attack deadline arrives. Fast units on a surveyed flank can attack from a second direction. An emergency at home can interrupt that setup. Damaged units disengage, seek repair and rejoin the column. A depleted column regroups before another assault.

Commanders score purchases against the armor they have seen and the counters already in the army. Without a current air or naval threat they prioritize industry. They save for a heavy unit, limit additional aircraft relative to army size and build a suitable defensive gun after contact with heavy armor. Veil funds the Deep well after its Mind lab. A shipyard under a visible blockade can wait for land or air support. Opposing duel commanders of equal difficulty now make their first decision on the same tick. The old stagger gave the eastern bot seven extra ticks to mobilize.

## Reproduce the checks

From a native Release build folder configured with `BUILD_TESTING=ON`, run the following. The CSV files stay in the build folder.

```sh
ctest --output-on-failure -R '^(simulation|commanders|warfare|coastal|balance_reproducible)$'
./tide-coastal --glasswater > classic.csv
./tide-coastal --advanced --glasswater > advanced.csv
./tide-coastal --advanced --glasswater --all-styles > styles.csv
./tide-balance --advanced --quick --threads 3 --out mixed
./tide-balance --advanced --quick --validation --threads 3 --out validation
./tide-balance --crosswind 500 12 --threads 5 --out crosswind-classic
./tide-balance --advanced --crosswind 500 12 --threads 6 --out crosswind
./tide-balance --advanced --crosswind 700 4 --threads 6 --out crosswind-check
```

## Glasswater Bay

The opening experiment runs each fleet against both other fleets, at all three difficulties, in Rapid and Expedition, from both banks. Each fixture changes just the first commander's proactive naval investment. A land opener can still defend against a visible fleet. Record the result from the first commander's perspective in both seats. The eight-minute cutoff is a measurement limit.

The original comparison uses Raider against Balanced. The Classic CSV matched the Alpha 9 reference at `bf76975055` byte for byte across all 144 games, including the final simulation checksums. Advanced Warfare changes both the rules and the AI, so the difference between rulesets cannot be attributed to a single mechanic.

| Rules and opener | West wins | East wins | Total wins | Losses | Unfinished |
| --- | ---: | ---: | ---: | ---: | ---: |
| Classic land | 3 | 3 | 6 | 65 | 1 |
| Classic naval | 19 | 15 | 34 | 38 | 0 |
| Advanced land | 11 | 19 | 30 | 41 | 1 |
| Advanced naval | 20 | 21 | 41 | 31 | 0 |

The opening gap narrowed from 28 wins to 11 across 72 paired starts. In Advanced, the naval opener changed 24 land losses to wins. The opposite happened 14 times. One naval win paired with a land timeout. The fleet targeted the enemy economy in 57 games and drew an interception in all 72.

### All sixteen commander matchups

The wider Advanced Warfare sweep covers 2,304 games. It includes the 144-game Raider against Balanced subset above. Each result in that subset matched the dedicated run, including the final checksum. The first commander played 288 paired starts in each row below. Wins, losses and unfinished games are shown separately.

| First commander | Land wins | Losses | Unfinished | Naval wins | Losses | Unfinished |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Balanced | 135 | 150 | 3 | 154 | 131 | 3 |
| Raider | 133 | 153 | 2 | 170 | 118 | 0 |
| Builder | 132 | 156 | 0 | 167 | 118 | 3 |
| Siege | 136 | 149 | 3 | 138 | 150 | 0 |
| Total | 536 | 608 | 8 | 629 | 517 | 6 |

Across the 2,290 resolved games, the west bank won 1,062 (46.4%) and the east bank won 1,228 (53.6%). A positional difference remains. The naval opener reversed 279 land losses and the land opener reversed 189 naval losses. Azure accounted for the largest difference, with 252 naval wins against 158 land wins. Ember recorded 225 against 230 and Veil 152 against 148. These deterministic scenarios measure these bots on this map.

### Other maps and teams

Each quick league ran 144 duels and 36 team games. The mixed run covered Glasswater, Breakwater and two Crosswind seeds in duels. Validation used separate Crosswind seeds 100 through 103. Each fleet appeared in 96 duels per run.

| Schedule | Azure wins | Ember wins | Veil wins | Unfinished duels | Completed team games |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mixed | 49 | 59 | 36 | 0 | 36 |
| Validation | 32 | 60 | 52 | 0 | 36 |

### Crosswind Basin and residual balance risk

**High priority for competitive play.** In an earlier Advanced build, Veil won 70 of 96 validation duels. The follow-up held both players on the same commander style to separate faction results from personality pairings. `--crosswind FIRST COUNT` runs 144 games per seed. It tests all three pairings from both banks, at all three difficulties, with all four styles and both start modes. In the CSV, `terrain` equals the seed plus two. Win percentages below exclude unresolved matches.

| Rules on seeds 500–511 | Games | Unfinished | Azure | Ember | Veil |
| --- | ---: | ---: | ---: | ---: | ---: |
| Classic | 1,728 | 77 | 47.1% | 47.7% | 55.3% |
| Earlier Advanced AI | 1,728 | 16 | 32.8% | 39.8% | 77.2% |
| Revised Advanced AI | 1,728 | 10 | 37.8% | 56.7% | 55.4% |

In the earlier Advanced run, Veil won 885 of 1,146 completed duels. Mesmers accounted for 39% of the enemy credit value removed by Veil mobile units. A 384-game check of Veil against both rivals on seeds 500–503 also showed an early funding lead. At 60 seconds, average banked credits were 9,686 for Veil, 8,553 for Azure and 7,851 for Ember. This suggests economy and mobile disruption both matter. Focusing fire on jammers alone did little in an isolated trial.

The revised AI changes purchases and planning across all three factions. Fleet card costs, weapon statistics and starting resources are unchanged. On the same 12 seeds, Veil won 634 of 1,144 completed duels. The overall rates mask an important split. Veil still won 68.2% of its Rapid duels and Ember won 74.7% of its Expedition duels. Azure won only 32.5% in Expedition. Those matchups need further investigation before competitive balance can be claimed.

An independent check on seeds 700–703 confirmed the split in 576 additional games. One timed out. Azure won 29.7% of its completed duels, Ember 61.6% and Veil 58.7%. Veil won 71.4% in Rapid and Ember 80.1% in Expedition. The first bank won only 41.4% overall on these four seeds. Test approach routes, disruption counters and early income by bank and start mode before using aggregate win rates to guide further changes.

### Human comparison still open

No completed human matches were available for this check. The [first-play observation sheet](playtest/README.md) covers initial usability. Its blank template supplies no balance results.

For a human comparison, hold the players, ruleset, map, factions and start mode fixed. Play four games per matchup, alternating the opening and reversing banks. Repeat in both Rapid and Expedition. Record the opening, bank, first fleet sighting, first response, first lost refinery, match duration and outcome. Preserve the replay for each game and check the [Glasswater replay report](FIELD-CONTROLS.md#reviewing-recorded-glasswater-games). Report human results separately from the AI schedule.
