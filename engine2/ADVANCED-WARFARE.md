# Advanced Warfare

Advanced Warfare is an optional ruleset for Tideline. Choose it before starting the match. All players in a room use the host's setting. Classic keeps the earlier combat, logistics and movement rules.

In Beta 1, a new Advanced Warfare skirmish uses [the Beta rules](BETA1-GAMEPLAY.md). Formations can pace themselves to the slowest ground unit, friendly traffic can use passing bays, and infantry can move into nearby cover under fire. Loading a saved map or replay preserves its rules.

## Moving a force

Select a formation before ordering a move or attack-move. Drag to point the front of the formation in one of eight directions. Without a drag, the approach sets the direction. Facing takes effect on arrival, so a column can still be flanked in transit. Fixed-wing aircraft continue flying circuits.

| Formation | Behavior |
| --- | --- |
| Auto | Uses open cells around the destination and keeps space around vessels where possible. |
| Line | Forms a broad front perpendicular to the facing. |
| Column | Stacks behind the lead unit for a narrow approach. |
| Wedge | Places the lead at the point with two trailing wings. |
| Defensive | Faces units outward around the destination. |

Ships, aircraft and ground forces form separate groups. Ships prefer two-cell spacing. If an obstacle or another unit blocks an assigned position, the planner looks for a reachable alternative. Formations assign destinations. Units can break ranks in traffic or combat.

**Defensive** fires within weapon reach. **Aggressive** seeks targets up to three cells farther out. **Hold fire** suppresses automatic attacks. Explicit attack orders still work.

| Assignment | Target and effect |
| --- | --- |
| Guard | Choose a position to defend. The unit returns after a pursuit. |
| Patrol | Choose the other end of a route. The unit moves back and forth from its starting point. |
| Escort | Choose a friendly mobile unit. The escort follows the moving target and engages nearby threats. |
| Occupy | Send up to four armed infantry into one of your completed land buildings with a large footprint. They fire from the building with two extra cells of reach. Select the building and unload to evacuate. An occupied building cannot be packed, sold or captured. Its destruction kills the occupants. |
| Intercept | Send an aircraft with air-to-air weapons to a patrol station. It pursues airborne targets, returns for ammunition and resumes patrol. |
| Beach assault | Board infantry on a transport ship. Pick a shoreline cell with water directly beside it. The crew lands troops in open cells and the troops guard the beachhead. |
| Demolish | Target a visible bridge segment or blocking wreck with an armed land unit or vessel. Keep troops clear of a collapsing bridge. |
| Veteran | An armed mobile unit with at least one rank can clear suppression and slowing effects, gain a two-second shield and boost movement and reload speed for four to six seconds. Cooldown is 35 seconds from activation. |

A fresh move, stop or direct attack replaces the previous assignment. Changing stance leaves the assignment intact.

## Choosing ground

Ground fire against tanks, heavy vehicles, mobile headquarters, miners and ships deals 75% damage from the front, 112% from the side and 145% from behind. Direction uses the firing position and the target's hull heading at impact. Air strikes bypass this facing check.

The tactical map shows three elevation bands. Water and beaches are low, inland terrain is level, and ground beside rock is high. Firing downhill adds nine percentage points against mobile surface targets. Firing uphill subtracts nine.

Infantry beside a rock or blocking wreck take 18% less weapon damage. Trees provide 25% protection and guard emplacements provide 35%. The strongest nearby protection applies. Fire also suppresses infantry, slowing their movement and reload. Cover reduces the duration and sustained fire can extend it to four seconds.

A suitable central road crossing gains two bridge segments over a short channel. Each segment has 360 HP. Shells and nearby blasts can destroy it, killing units on the deck and forcing traffic to reroute. Tanks, miners, ships and mobile headquarters leave an obstruction for ten seconds. Heavy vehicles block for sixteen. Damage can clear the obstruction sooner. The dark visual remains can outlast the obstruction.

## Air, sea and supply

Armed fixed-wing aircraft carry four attacks per sortie. Other armed aircraft carry six. A multi-shot volley costs one attack. Returning aircraft need a working airstrip, an open landing spot and power to reload. A refill takes one second plus a quarter second per missing attack. If no landing is available, aircraft wait for another opportunity.

Lamprey and Abyss are submerged between attacks. Hunter, detector and reveal units can spot them within their sensor range. Ships also detect them within three cells. Powered shipyards reach six cells. Firing or being marked exposes a submarine to observers with vision.

Each refinery serves one hauler at a time. Drivers weigh travel distance and bay congestion when choosing a refinery. Credits arrive when unloading finishes. A 300-unit load takes 0.8 seconds with power and twice as long during a shortage.

## Replays and validation

With the original environment, Classic uses TIDE3 and WATCH8. Advanced Warfare uses TIDE4 with rules identifier 1 and WATCH9. Alpha 15 stores a custom environment in TIDE5. Visual weather preserves the rules and replay version. Enabling **Affect sight & radar** records a WATCH10 match with the weather rules included in the state hash. See [time and weather](FIELD-CONTROLS.md#time-and-weather). The simulation reconstructs a match from its initial map and accepted orders, then checks the final hash. Changing the rules marker invalidates the recording. The headless warfare test exercises both versions, orders, firing positions, occupancy, fleet movement, resupply, refinery queues, bridge damage and wreck clearance.
