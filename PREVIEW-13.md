# Preview 13 · Private rooms

[Player instructions and self-hosting guide](online/README.md)

All players use the same Preview 13 build, game files, rules and map. For the first test, use two players and a stock map. The room code gets friends into a private network lobby. The host selects the map, factions and game settings inside Aurora.

## Options and input

The Options, Game controls and Sound screens now show the values held by the game. In Keyboard, select a command to see its current shortcut and assign a new one. Host shortcuts such as F10 and F11 still take priority.

Run `bash tests/settings.sh` and `bash tests/settings.sh --4k` on Linux to exercise the controls in a separate test profile. The test compares rendered slider positions, checks saved settings and shortcut assignments, and resumes a skirmish after using the pause menu.

## Package the server

Run `python3 packaging/room_kit.py dist` from the repository root with Go on PATH. The kit contains source, a Dockerfile, checksums and standalone Linux x86-64, Linux ARM64 and Windows x64 executables. The build uses the Go standard library and does not read game files.

The standard client builders compile the same launcher for each platform. The usual game shortcut keeps offline play available when no server is running. The server is a separately downloadable kit. No public service is configured.

## QA for maintainers

- From `online/`, run `go vet ./...` and `go test -race ./...` on Linux. The tests cover room isolation, endpoint checks, expiry, replay rejection, failover, desync warnings and local browser access.
- Run `python3 tests/rooms.py /path/to/aurora-online-linux-amd64` from the repository root. This exercises eight simulated clients with seven direct-capable clients and one relay-only client. Append a server command such as `wine /path/to/aurora-online-windows-amd64.exe` or `qemu-aarch64 /path/to/aurora-online-linux-arm64` to test another build.
- Run the commands below with the local Linux QA game data. Each test uses a private temporary copy of the game files. The last test adds simulated latency and drops the direct path for six seconds at tick 90. Both clients must transition from direct to relay and back. The independent audit checks the game state at tick 1 and every 30 ticks.

```sh
python3 tests/network.py
AURORA_TEST_ROUTE=direct AURORA_AUDIT_TICKS=1200 python3 tests/network.py
AURORA_TEST_ROUTE=relay AURORA_AUDIT_TICKS=1200 python3 tests/network.py
AURORA_TEST_ROUTE=failover AURORA_AUDIT_TICKS=600 python3 tests/network.py
```

## Field testing still needed

1. Run the server on a reachable host. Use a native Windows client and a Linux client on different networks.
2. Play a full skirmish and repeat with relay only. Record the routes, ping, dropped connections and any mismatch warnings. Keep invites, addresses and private files out of public logs.
3. Repeat with additional human players. An eight-client transport test covers message delivery and routing. A full multiplayer match also exercises game setup, simulation, maps and CPU load.
