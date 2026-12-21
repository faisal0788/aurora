# Tideline Online service

For players, see [Multiplayer](../MULTIPLAYER.md). The desktop game starts its bundled network component automatically. Direct IP and LAN games still connect to a standalone game server.

## Running a separate directory

The gateway needs Go 1.26 or newer to build. Use the same game revision for the gateway, clients and the native `tideline-server` executable. From this directory run

```sh
go test ./...
go build -trimpath -o tideline-host ./cmd/host
./tideline-host -server /absolute/path/to/tideline-server -port 48910
```

The gateway binds to IPv4 loopback. It starts a quick match worker, then opens the other workers on demand. Check `http://127.0.0.1:48910/tideline/status` for protocol 11, three public rooms and an online flag. Stop the host with SIGTERM to close the workers.

Route just `/tideline` and its subpaths from an HTTPS reverse proxy to the loopback listener. Support WebSocket upgrades on `/tideline/connect`, including the subprotocol and game headers. Have the proxy overwrite or remove any client-supplied `CF-Connecting-IP` header before requests reach the gateway. Public room counts exclude private invitations and the quick match queue. Keep room codes, seat tickets and raw game messages out of access logs.

The landing page is embedded in the gateway. It reads `coast.webp` and a `downloads` folder from the working directory. Upload only verified builds. The page displays links when all four game packages and the checksum file listed in `cmd/host/main.go` are present. The host checks file presence and size. Verify each package hash independently before publishing.

## Testing on a dedicated host

For isolated tests, build the component with a local address. Use `wss://` on an internet deployment. The address is fixed at build time.

```sh
mkdir -p /tmp/tideline-test-client
go build -trimpath -ldflags="-X main.endpoint=ws://127.0.0.1:48910/tideline/connect" \
  -o /tmp/tideline-test-client/tideline-network ./cmd/network
```

Configure the native CMake build with `BUILD_TESTING` and `TIDELINE_GPU_TESTS` enabled. Pass the directory containing the test component as the first argument to the two executables below. These are manual integration tests because they occupy real seats.

- Run `tide-online-tests /tmp/tideline-test-client new` for a private match with two players, orders, disconnect and resume. Repeat with `quick`, `open` and `bay` for the public services.
- Run four instances of `tide-online-team /tmp/tideline-test-client` concurrently. All four seats should report the same world hash at tick 200.

To ship a build for a different directory, set `TIDELINE_NETWORK_BINARY` to an absolute path to the target platform's component at CMake configure time. The macOS package script accepts the same setting as an environment variable and needs both architectures.
