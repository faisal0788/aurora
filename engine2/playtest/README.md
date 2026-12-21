# Tideline first-play observation sheet

## Participant instructions

> Please play as you normally would. Use anything you find in the game. I’ll watch quietly and ask a few questions afterward. You can stop at any point.

Read only that paragraph aloud before play. Keep the rest of this sheet out of view.

## Observer setup

Use one local copy of [observations.csv](observations.csv) for ten different people. Assign P01–P10 in order. Use no names, contact details or account IDs. Keep the sheet offline. Ask whether each person has played Tideline before. Record the first attempt only. Do not replace someone who struggled or stopped.

Use the same build, display and input setup throughout. Record the build and display settings in your run notes. Start a fresh solo **Expedition** on Glasswater Bay with **Classic rules**, Azure in the west and one **Beginner** Ember opponent. For Beta 4 this replaces the earlier Regular scenario. Record the difficulty and rules in the run notes. Keep any Regular results in a separate cohort. This start includes deployment and an economy to establish. Leave the field guide, captions and audio on. Use the same settings for everyone and record accessibility adjustments in `notes`.

Prepare a local reference showing an actual defeat from this build, including the final moments and results panel. Verify the cause, lost forces and visible enemy approach before testing. Use it only after the timed attempt if the participant did not experience a loss. A second local scenario should show an off-camera attack with sound muted. Keep its location out of the participant instructions.

The automated `beginner` test checks that a scripted player can deploy, start income and respond to enemy fire in the allotted time. Leave those results out of the observation sheet.

## First attempt

Start the timer when control first becomes available. Use elapsed play time, excluding pauses. Observe without giving hints, narrating events, answering strategy questions or pointing at controls. The game’s own prompts are allowed. End the timed observation at five minutes or the end of the match, whichever comes first. Do not interrupt a player who wants to continue.

Enter elapsed seconds in the three timing columns. Decimal seconds are accepted. The cutoff is **300 seconds inclusive**. An action observed later may be recorded at its actual time. Use `miss` for an action that did not happen by the end of a fully observed attempt. Leave an unobserved or uncertain result blank.

| Column | What counts |
| --- | --- |
| `deploy_s` | The first accepted deployment when the mobile HQ starts unfolding. |
| `income_s` | The first crystal delivery credited to the player. Starting credits, refunds and a miner carrying cargo do not count. |
| `counter_s` | After an enemy attack, the first accepted player order directing forces against the attacker or its approach. Automatic fire, an opening attack and rejected orders do not count. |

If there was no enemy attack by the cutoff, record `miss` for the counterattack and note that no opportunity arose. Flag this separately when interpreting the scenario. If the observer could not see whether an order succeeded, leave its time blank.

## After play

Use the participant’s own defeat if available. Otherwise show the same reference defeat to everyone who needs it. Never direct someone to lose. Ask these questions in order without suggesting an answer.

1. “What happened at the end? What do you think caused that outcome?”
2. “What did you lose? What on the screen helped you work that out?”
3. “Where did the opposing force come from? How could you tell?”

Write a short, anonymous paraphrase in `defeat_answer` and `route_answer`. Score `explains_defeat` as `yes` only if the player identifies a specific event or loss and connects it to the defeat consistently with the observed match. A guess contradicted by the match, a restatement of the result or an explicit “I don’t know” scores `no`. Record that response. If the question was not asked or no defeat was shown, leave the result blank. The explanation is untimed and has no effect on the five-minute result. The report counts a blank answer as `missing` and a recorded answer without an observer rating as `unrated`. Only recorded answers contribute to `yes` and `no`.

For `loss_readable` and `route_readable`, record whether the player correctly identified a lost force or structure and the visible approach, respectively. Use `unavailable` if the reference or match gives no reliable way to check the answer.

### Muted visual-alert follow-up

Only after the main attempt and questions, mute the game and keep visual notifications enabled. Start the same local scenario for each player with the camera away from the action. Say “Show me anything that needs your attention.” Do not point out the event, its location or a control.

Time from the first relevant on-screen alert. Record `muted_alert=yes` if the player identifies the threatened location and reaches it in one action while the alert is visible. Record response time in `alert_s` and the action or errors in `notes`. Use `no` for a missed alert, incorrect location or multiple actions. Use `unavailable` if the alert never appears. Leave unrun follow-ups blank. Restore audio for the next participant.

## Recording and scoring

| Fields | Values |
| --- | --- |
| `first_play`, `coached` | Each is `yes` or `no`. Any outside gameplay help counts as coaching. |
| `status` | `complete` when timed observation ends, including an early in-game loss. A skipped follow-up does not change this status. Use `stopped` for withdrawal or interruption and note the reason. Leave pending sessions blank. |
| `defeat_source` | `own` or `reference`. |
| `explains_defeat` | `yes` or `no`, scored by the observer. |
| `loss_readable`, `route_readable`, `muted_alert` | `yes`, `no` or `unavailable`. These are follow-ups only. |
| `alert_s` | Optional decimal seconds for a successful muted response. |

Keep the original column order and IDs. Save as UTF-8 CSV. Quote text containing commas. From this directory, run the following with Python 3.8 or newer. No additional packages or network access are needed.

```sh
python3 score.py observations.csv
python3 -B test_score.py
```

**MET** requires at least eight of the **same ten** first-time, uncoached players to deploy, start income and order a counterattack within five minutes. **NOT MET** means fewer than eight did so in a fully accounted cohort. Stopped attempts remain in the denominator and are reported separately from observed failures.

**INCOMPLETE** means a timed observation or eligibility determination is missing, or someone had prior play or coaching. Do not claim a result even if eight other rows pass. Malformed input causes an error and exit code 2. The scorer reads the sheet without changing it. Follow-up counts cover eligible completed sessions only. The tests use synthetic observations in memory.
