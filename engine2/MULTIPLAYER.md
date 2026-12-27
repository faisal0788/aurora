# Tideline Online

Get [Beta 6 for Windows, macOS or Linux](README.md#play-beta-6). The game includes the online transport. Open **Multiplayer** on both computers.

- **Quick match** pairs the next two people automatically. Another pair may be playing. Wait in the queue until they finish.
- **Public rooms** refresh automatically. Pick Glasswater Bay for a Rapid duel, Breakwater Bay for an Expedition duel, or Crosswind Basin for two teams of two. Select **Ready** after joining. Every seat needs a player.
- **Create private** opens an invitation-only duel. Click the code in the lobby to copy it. Your friend pastes it into **Multiplayer** with Ctrl+V or Command+V, then selects **Join code**. Both players select **Ready**.
- If you lose connection, the match can pause for 60 seconds. Keep the game open. After a crash, launch from the same profile and select **Rejoin last match**.
- **Direct IP / LAN** keeps the self-hosted features below, including observers and games with up to eight players.

Public rooms do not need a login. Only official rooms appear. Private codes act as invitations. Anyone with the code can take an open seat. The game sends the directory request over HTTPS and uses a secure WebSocket for each internet match. The public service is a limited-capacity playtest. Two private rooms can run alongside the public rooms and queue. No account, ranked ladder or anti-cheat service is included.

## Self-hosted multiplayer

Use the same build for the host, players and observers. This build speaks `TIDELINE-11`. The lobby shows **Classic** or **Advanced** before play. The host chooses the rules for everyone.

Use `tideline-server --beta` to enable Beta 1 movement, commander behavior and balance. The server enables Advanced Warfare automatically. The older `--advanced` flag alone keeps the previous revision on an older map. Beta maps use `TIDE6` and `WATCH11` for replays.

In **Multiplayer → Direct IP / LAN**, enter the host's IPv4 address and TCP port. For example, `127.0.0.1:48900` reaches a server on the same computer. Use distinct profiles if you run multiple clients on one computer.

| Choose | How it works |
| --- | --- |
| **Join server** | Join a direct game or a private lobby. Select **Ready** in a private lobby. Every human player votes for a rematch. |
| **Quick match** | Join the selected host's waiting list. Your place and the number of people required appear beside the map. The game starts automatically once enough people are waiting and the previous match has finished. Choose **Leave queue** to cancel. |
| **Watch** | Join a host that has enabled observers. Watch from the lobby or catch up with a live match. Observers can see the entire battlefield, or follow a player. They use no player seats, issue no orders and have no vote. |

## Host a game

Start the supplied `tideline-server` executable from a terminal. On Windows use `tideline-server.exe`. These examples listen on the local computer. To play with friends, add `--bind` followed by your computer's LAN or private VPN address. Share that address and port with the players.

A private two-player lobby with four observer places and the Advanced Warfare rules can be started with

```sh
./tideline-server --lobby --advanced --spectators 4
```

For a reusable four-player queue with two teams, run

```sh
./tideline-server --matchmaking --players 4 --teams 0,0,1,1 --crews 0,1,1,2
```

Each matchmaking host runs one match at a time. It assigns human seats in arrival order and can hold 64 people in the queue. Run additional hosts on different ports for parallel games. Self-hosted games do not register in the official directory. Quick Match pairs players in arrival order.

- Use `--spectators 1` through `--spectators 8` to allow observers. They see events live, including hidden forces. Leave this option off to disable watching. Enabling observers activates a lobby on a direct host.
- Add `--advanced` to enable Advanced Warfare. A map saved with Advanced Warfare already enables it. Expedition starts are independent of this setting.
- Add `--bots 0,0,1,2` to a four-player host for two humans, one Regular and one Veteran. Matchmaking requires at least two human seats. See `--help` for teams, maps and commander styles.

## Rejoin and personal records

If an active player disconnects from a lobby or quick match, the host pauses for up to 60 seconds. The client retries automatically. After a crash, open the same profile and choose **Multiplayer → Rejoin** while the original host is still running. A spectator or queued player leaving has no effect on the active game.

**Local record** summarizes completed multiplayer games in the current profile. Wins include team victories. Losses, draws, kills, deployments and credits delivered are recorded when the final simulation frame agrees with the host. Watching and leaving the queue leave your record unchanged. `multiplayer.stats` stays in your local profile.

Use a trusted network. Traffic is unencrypted, reconnect tickets grant access to player seats, and every client simulates the full game. Keep saved seat credentials private.

## Weather and time of day

The host sets the clock and weather for the whole match. A fresh battlefield starts at fixed noon with clear skies. A loaded map keeps its stored settings unless a command-line option overrides them.

For a changing sky over a twelve-minute day, start a cosmetic lobby with

```sh
./tideline-server --lobby --weather changing --hour 6 --cycle 12
```

For a night battle with storm interference and two observer places, run

```sh
./tideline-server --lobby --advanced --tactical-weather --weather storm --intensity 3 --hour 23 --spectators 2
```

| Option | Meaning |
| --- | --- |
| `--weather NAME` | Choose `clear`, `changing`, `rain`, `storm`, `fog` or `dust`. Changing weather follows the same sequence for all players. |
| `--intensity N` | Set weather strength from 0 through 3. Zero suppresses precipitation, fog and dust. The clock still runs. |
| `--hour N` | Set the initial hour, 0 through 23. |
| `--cycle N` | Set the length of a full day in simulation minutes, 1 through 120. Zero holds the hour fixed. |
| `--tactical-weather` | Opt into sight and radar penalties. Requires Advanced Warfare from `--advanced` or the saved map. |
| `--cosmetic-weather` | Turn off the tactical effect of a saved map while retaining the visuals. |

Classic always uses cosmetic weather. Advanced Warfare also defaults to cosmetic weather. In tactical mode, full fog reduces sight by 40%. A full storm at noon reduces sight by 22% and radar range by 55%. Darkness can cut sight by another 10 percentage points, with a combined limit of 45%. Ranges round to cells. Enemy contacts can leave the radar before they leave direct sight. Electronic detection of concealed units also loses range. Allied units remain on the radar.

### Compatibility

The clock uses the simulation tick. Pausing, rejoining and seeking in a recording all preserve the weather phase. For older rules, nondefault environments use `TIDE5` maps. Tactical play uses a `WATCH10` simulation inside the usual Advanced Warfare recording or solo save. Cosmetic weather leaves the rules, simulation hash and `WATCH8` or `WATCH9` version unchanged.

Beta 5 and Beta 6 hosts require protocol version 11 on Beta maps. On older maps they also accept version 10 and, with the default environment, version 9. Both clients need a version 11 host. Use Beta 5 or later on every computer when hosting a TIDE7 map. Earlier clients cannot open those maps.

Online games keep the Beta 5 traffic routes on the new maps, so Beta 5 and later computers stay in step. Smoother turning is drawn by each client and never affects the simulation.

Campaign maps use the `TIDE8` format, which adds a mission number. Two rules apply only on those maps. Your troops never pick a relay lab as a target on their own, and a hostile lab takes damage only from units you ordered to attack it. Hosts and clients refuse mission maps, so these rules never affect an online game. Every other map keeps its existing format, rules and replay version.

## Rehearse a self-hosted game locally

With native testing enabled, build the server and the headless test client, then run the following from the `engine2` directory.

```sh
cmake --build build --target tideline-server tide-soak
python3 tests/latency.py build 3200 120
```

This starts a private loopback lobby with eight clients, Advanced Warfare and changing tactical weather. The last arguments specify the duration per round in ticks and the added round-trip delay in milliseconds. The test breaks one TCP connection halfway through the first round, checks automatic rejoin, collects unanimous rematch votes and compares the host’s final state with every client and its replay in both rounds. The default example takes about five and a half minutes. It uses no public rooms. Testing the official service over the internet requires separate live matches.
