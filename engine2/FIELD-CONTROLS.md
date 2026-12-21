# Tideline field controls

Tideline starts with Classic rules. Open **Players & teams**, click **Classic rules** at the top to switch to **Advanced Warfare**, then start a skirmish. The host selects the rules online. Campaign missions keep their original rules.

## Time and weather

In Alpha 15, open **Time & weather** on the main menu or in **Players & teams**. A new solo skirmish begins at 09:00 with a ten-minute day and changing weather at normal strength. Campaign missions keep their authored lighting. [Multiplayer hosts](MULTIPLAYER.md#weather-and-time-of-day) choose the conditions for the lobby.

1. Click an hour on the horizon or use the left and right arrow keys. **Fixed** holds that hour. Choose **2**, **5**, **10**, **15** or **30 min** to run a full day in that many minutes of match time. For a quick sunset, pick 17:00, **2 min** and **Clear**.
2. Choose **Clear**, **Changing**, **Rain**, **Storm**, **Fog** or **Sandstorm**. Changing weather follows a repeating sequence. Each front holds for 27 seconds and blends into the next over 25 seconds. Roads stay wet for a while after the rain stops. Set intensity to **Off** to keep the clock running under clear skies.
3. Leave **Visual only** selected to preserve gameplay. To try limited visibility, switch to **Advanced Warfare** in **Players & teams** and select **Affect sight & radar**. The field clock shows the current conditions and any range penalties. Lightning does no damage.
4. Press **Enter** to apply or **Esc** to discard changes. **Clear noon** restores the original fixed lighting. **Defaults** restores the solo preset.

For a night convoy, set 22:00, **Fixed** and **Clear**. Look for headlights crossing the road and windows lighting up at powered buildings. In **Settings**, choose **High** or **Ultra** for the most detailed fog. **Reduced flashes** suppresses lightning flashes. **Reduced motion** removes airborne weather particles. **Battle** controls the rain, wind and thunder volume.

## First exercise

1. Choose **Glasswater Bay**, **Rapid start**, and **Advanced Warfare**. Choose a rival strategy in the player list. Start the skirmish and drag a box around the two riflemen and the tank.
2. Open **Orders** with **O**. Choose **Wedge**, set **Defensive**, and close the panel. Press the right mouse button where the squad should assemble. Drag toward the enemy and release. The arrow sets the facing and the outlined cells show the intended positions. Troops can separate while travelling. Use **Shift** to append a route.
3. Press **T**. Inspect the approaches to your base. Click a position to move the camera or right-click with a force selected to send it there. With a factory selected, right-click to set its rally point. Press **T** or **Esc** to close the map.
4. Select a barracks. Shift-click a unit to order five. Open **Orders** to see the active unit and the next five slots. Click a waiting unit after the second slot to make it next. The job already being built keeps its progress.
5. Use **Build → Defense**. Choose a wall or emplacement and drag with the left mouse button. Green cells are buildable. Red cells indicate where placement will stop. In Expedition, fund the first segment and select the finished card before dragging. The client commissions each following segment as funds arrive. Use **Cancel line** to clear future sites. The current funded job stays in the normal construction controls. Unsent sites are local and do not survive loading or reconnecting.

## Field shortcuts

| Input | Action |
| --- | --- |
| O | Open orders, stances and production priorities. |
| T | Toggle the north-up tactical map. |
| C / Ctrl+C | Add units of the selected types in view / across the battlefield. |
| J / Shift+J | Visit the highest-priority alert / cycle through alerts. |
| V / H | Cycle formations / stances in Advanced Warfare. |
| G / Y / M | Choose a guard position, patrol endpoint or friendly escort target. |
| A then left-drag | Attack-move and set facing in Advanced Warfare. |
| Ctrl+click / Ctrl+Shift+click a unit card | Send one / five orders to available unpaused factories, shortest queues first. |
| Right-click a unit card | Cancel the latest matching order. |
| Ctrl+1–9 / 1–9 | Assign / recall a control group. Tap twice to center it. |
| Ctrl+Alt+1–9 / Alt+1–9 | Save / recall a camera position with zoom, pitch and heading for this match. |
| Middle drag / Ctrl+middle drag | Pan / rotate and tilt. |
| Wheel / Q and E | Zoom at the pointer / rotate. |

**Settings → Hotkeys** switches between two pages of eight letter bindings. Reusing a letter swaps the two actions. Q and E are reserved for camera rotation. Reduced motion removes zoom easing. See [Advanced Warfare](ADVANCED-WARFARE.md) for ammunition, occupation, veteran abilities, landing craft and demolition.

## Replay and live observation

**Replays** opens your local archive. Click a unit to follow it. Pan or click **Stop follow** to disengage. Cycle the player button or use 1–8 in a replay. Switch between team vision and all vision. Replays and live observers cannot submit orders.

| Replay key | Action |
| --- | --- |
| Space / Tab | Play or pause / cycle 1×, 2× and 4× speed. |
| Comma / period | Pause and move one simulation tick back / forward. |
| Left / right | Seek ten seconds back / forward. |
| Ctrl+left / Ctrl+right | Seek the previous / next tick containing a recorded order. |
| Home | Return to the start. |
| B | Add or remove a local bookmark at the current tick, up to 64 per replay. |
| N / Shift+N | Next / previous bookmark, wrapping at the ends. |

Bookmarks live in a separate `.marks` file beside the recording. In **Watch** mode use Tab to change seats, Space to change vision and T for the map. See [self-hosted multiplayer](MULTIPLAYER.md) for host flags, matchmaking, spectator access and local player records.

## Reviewing recorded Glasswater games

Build `tide-field-report` with native testing enabled, then run it on the recordings you choose. For example, run `./tide-field-report game1.watch9 game2.watch9 > review.csv`. It verifies the final game hash and the initial terrain, deposits, placements and starting banks against Glasswater. A modified map or incompatible recording is rejected.

The two rows per input show the rules, start mode, fleet and bank. Times are in 20 Hz simulation ticks. A value of -1 means the event was never observed. The report gives the first completed shipyard, first ready vessel, first visible opposing vessel, next accepted order after the sighting, first removed or captured refinery and final outcome. The next order may be unrelated to the sighting, and removal includes a sale. Check the recording before interpreting either. Use the hash to avoid counting both players' recordings of one game twice.

A nonbot seat can belong to a player, a scripted test or an idle opponent. Confirm human participation and planned opening separately. Keep incomplete games and automated runs out of human win rates.
