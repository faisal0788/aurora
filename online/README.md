# Aurora Online · Preview 15

> **Archived.** Aurora Meridian ended with Preview 15. See the [current Tideline guide](https://github.com/faisal0788/aurora/blob/main/engine2/README.md#private-multiplayer) for the supported game.

Play a private skirmish with friends. Each player needs Preview 15, matching game data and the same map and rules. One reachable room server introduces players and carries traffic when a direct connection fails. No Aurora account, public directory or permanent central service is required. The server needs no game files or graphics hardware.

## Host a server

Run one of the following commands on the server. The server kit includes Linux x86-64, Linux ARM64 and Windows x64 executables. Keep the process running throughout the match.

**Linux x86-64**

```sh
chmod +x aurora-online-linux-amd64
./aurora-online-linux-amd64 serve --listen 0.0.0.0:48113 --rooms 8
```

On Linux ARM64 use `aurora-online-linux-arm64` instead.

**Windows PowerShell**

```powershell
.\aurora-online-windows-amd64.exe serve --listen 0.0.0.0:48113 --rooms 8
```

You can also use the installed `Aurora Online.exe` on Windows or `Aurora Online` on Linux with the same arguments.

**Docker**

From the source directory containing the Dockerfile, run the following commands.

```sh
docker build -t aurora-room:15 .
docker run -d --name aurora-room --restart unless-stopped \
  --read-only --cap-drop ALL -p 48113:48113/udp aurora-room:15
```

To remove the container, run `docker rm -f aurora-room`.

**Connectivity**

- Make UDP port **48113** reachable on the server. If it sits behind a router, forward that one UDP port to it. With carrier-grade NAT, use a machine with a reachable public IPv4 address or a shared private network. Players only need outbound UDP and replies.
- Give players the reachable IPv4 address or DNS name, for example `games.example.net:48113`. Do not give remote players `0.0.0.0` or `127.0.0.1`. A host playing on the same machine as the server can use `127.0.0.1:48113`.
- For a same-computer test, omit `--listen` to bind to loopback only. Run `serve -h` for options. Stop a foreground server with Ctrl+C.
- The server accepts room creation from anyone who can reach it. For a friends-only server, restrict access to your friends' addresses or a private network. Relay traffic uses the server's bandwidth. The default cap is 64 rooms. Each room holds up to eight connected clients. The map can have fewer player slots.

## Play

1. Launch **Aurora Online** from Applications on Linux or the Start menu on Windows. For the Linux AppImage, run `./Aurora-Preview-x86_64.AppImage --online`. Use your normal launcher for offline games.
2. In the local browser window, choose **Create room**, enter the server address and select **Create room**. Copy the private invite code. Send your friends the server address and code separately from the local browser link. Keep the browser link private.
3. Friends choose **Join room**, enter the server address and paste the code. The panel shows the player count, slowest ping, active paths and matched simulation checks. Either side can enable **Use relay only** before connecting.
4. Everyone selects **Launch Aurora → Online room** and uses a distinct player name. The host selects **New game** and sets up the match. Guests select the game, choose **Join game** and then **Accept**. The host selects **Start game**.
5. Leave the launcher process running while you play. Exit the game to leave the room. After play, close the local page. The idle launcher exits after about 90 seconds without a browser.

## How it works and what to expect

- The local launcher binds its browser panel and game adapter to loopback. Only the server's UDP port needs to be reachable. The game retains its existing simulation, orders, lobby and lag handling. The helper transports only private-room game traffic.
- Invitations are random 128-bit secrets. The server receives a room fingerprint. Clients authenticate and encrypt game data and check probes with AES-GCM. The server sees connection metadata, including IPs, timing and packet sizes. The rendezvous service is trusted for routing. Anyone with the code can join and act as a participant. Play only with people you trust.
- Direct mode reveals your network address to peers. With **Use relay only** the server omits peer addresses for those connections. When a direct path stops responding for about 1.6 seconds, the helper replays a short, bounded packet history through the relay. Duplicate packets are ignored. It keeps probing for a working direct path.
- Room registrations expire after 20 seconds without contact. A lost match cannot be resumed through this launcher. If you see **Game states differ**, exit, check game versions, mods and map files, and start a new match. Checks compare selected shared state every 90 ticks. They cannot detect every difference or prevent cheating.
- This preview supports private IPv4 rooms. Public matchmaking, ranked play and migration of a live match are outside this release. The real gameplay tests use two clients on one computer. Eight-player skirmishes, separate internet connections and native Windows hardware still need field testing.

## Build and test

Use a supported Go toolchain, version 1.22 or later. No external Go modules are required. Run in this directory.

```sh
go test ./...
go build -trimpath -o aurora-online .
./aurora-online serve --listen 127.0.0.1:48113
```

From the Aurora source root on Linux, use `./Play\ Aurora\ Online.sh` with the regular native development environment and Go installed. For headless testing, use `aurora-online host --server host:port -- /path/to/game [args]` and set `AURORA_INVITE` in the guest's environment before invoking `aurora-online join --server host:port -- /path/to/game [args]`. Avoid putting the invite in process arguments. Add `--relay-only` before the separator to disable direct connections.

From a configured Linux development checkout, run the two-client game tests with at least 4 GB free on the temporary filesystem.

```sh
AURORA_TEST_ROUTE=direct python3 tests/network.py
AURORA_TEST_ROUTE=relay AURORA_AUDIT_TICKS=1200 python3 tests/network.py
```
