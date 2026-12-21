# Self-hosted multiplayer

Use the same build for the host, players and observers. This build speaks `TIDELINE-9`. The lobby shows **Classic** or **Advanced** before play. The host chooses the rules for everyone.

In **Multiplayer**, enter the host's IPv4 address and TCP port. For example, `127.0.0.1:48900` reaches a server on the same computer. Use distinct profiles if you run multiple clients on one computer.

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

Each matchmaking host runs one match at a time. It assigns human seats in arrival order and can hold 64 people in the queue. Run additional hosts on different ports for parallel games. There is no global directory or skill rating service.

- Use `--spectators 1` through `--spectators 8` to allow observers. They see events live, including hidden forces. Leave this option off to disable watching. Enabling observers activates a lobby on a direct host.
- Add `--advanced` to enable Advanced Warfare. A map saved with Advanced Warfare already enables it. Expedition starts are independent of this setting.
- Add `--bots 0,0,1,2` to a four-player host for two humans, one Regular and one Veteran. Matchmaking requires at least two human seats. See `--help` for teams, maps and commander styles.

## Rejoin and personal records

If an active player disconnects from a lobby or quick match, the host pauses for up to 60 seconds. The client retries automatically. After a crash, open the same profile and choose **Multiplayer → Rejoin** while the original host is still running. A spectator or queued player leaving has no effect on the active game.

**Local record** summarizes completed multiplayer games in the current profile. Wins include team victories. Losses, draws, kills, deployments and credits delivered are recorded when the final simulation frame agrees with the host. Watching and leaving the queue leave your record unchanged. `multiplayer.stats` stays in your local profile.

Use a trusted network. Traffic is unencrypted, reconnect tickets grant access to player seats, and every client simulates the full game. Keep saved seat credentials private.
