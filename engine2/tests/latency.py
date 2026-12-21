"""Local eight-seat Advanced Warfare rehearsal with delay, a dropped link and a rematch.

Run e.g. python3 tests/latency.py build 3200 120 (ticks per round, added round-trip ms).
Each round verifies every accepted command against the host and eight saved replays.
"""
import argparse
import asyncio
from pathlib import Path
import socket
import time


async def rehearse(build, ticks, rtt):
    loop = asyncio.get_running_loop()
    delay = rtt / 2000
    children = []
    links = []
    addr = "127.0.0.1"

    async def launch(name, *args):
        p = await asyncio.create_subprocess_exec(
            build / name, *map(str, args), stdout=asyncio.subprocess.PIPE)
        children.append(p)
        return p

    async def forward(stream, writer):
        # Schedule delivery independently from reads. Sleeping after each read
        # instead would artificially limit frame throughput on long paths.
        def deliver(data):
            if not writer.is_closing():
                writer.write(data)

        try:
            while data := await stream.read(65536):
                loop.call_later(delay, deliver, data)
            await asyncio.sleep(delay + .01)
        except ConnectionError:
            pass
        finally:
            writer.close()

    async def relay(peer_in, peer_out):
        host_in, host_out = await asyncio.open_connection(addr, host_port)
        links.append((peer_out, host_out))
        await asyncio.gather(forward(peer_in, host_out), forward(host_in, peer_out))

    with socket.socket() as sock:
        sock.bind((addr, 0))
        host_port = sock.getsockname()[1]
    try:
        server = await launch("tideline-server", "--port", host_port, "--lobby", "--players", 8,
                              "--seed", 94, "--teams", "0,0,0,0,1,1,1,1", "--beta",
                              "--tactical-weather", "--hour", 17, "--cycle", 2,
                              "--weather", "changing", "--ticks", ticks)
        if not (await server.stdout.readline()).startswith(b"READY"):
            raise RuntimeError("Host failed to start")
        proxy = await asyncio.start_server(relay, addr, 0)
        async with proxy:
            port = proxy.sockets[0].getsockname()[1]
            start = time.monotonic()
            peers = [await launch("tide-soak", "--connect", port, ticks, "--rematch")
                     for _ in range(8)]
            print(f"8 players, {ticks} ticks x 2 rounds, {rtt} ms added RTT", flush=True)
            await asyncio.sleep(ticks / 40)
            if len(links) != 8:
                raise RuntimeError("Incomplete opening connections")
            for writer in links[3]:
                writer.close()
            print("Broke one seat's TCP connection mid-round", flush=True)
            for rnd in range(2):
                results = await asyncio.gather(*(p.stdout.readline() for p in [server, *peers]))
                if len(set(results)) != 1 or not results[0].startswith(f"FINAL {ticks} ".encode()):
                    raise RuntimeError(f"Round {rnd+1} mismatch {results}")
                print(f"Round {rnd+1} host + 8 peers", results[0].decode().strip(), flush=True)
            if any(await asyncio.gather(*(p.wait() for p in children))):
                raise RuntimeError("Nonzero exit")
            if len(links) != 9:
                raise RuntimeError(f"Expected one rejoin, got {len(links)-8}")
            print(f"PASS rejoin, replay and rematch in {time.monotonic()-start:.1f} seconds")
    finally:
        for p in children:
            if p.returncode is None:
                p.kill()
        await asyncio.gather(*(p.wait() for p in children))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="native build directory")
    parser.add_argument("ticks", type=int, nargs="?", default=3200, help="ticks per round at 20 Hz")
    parser.add_argument("rtt", type=int, nargs="?", default=120, help="added round-trip delay in ms")
    args = parser.parse_args()
    if args.ticks < 80 or args.rtt < 0:
        parser.error("Allow at least 80 ticks for rejoin and use a nonnegative delay.")
    run = rehearse(args.build.resolve(), args.ticks, args.rtt)
    asyncio.run(asyncio.wait_for(run, args.ticks / 10 + 70))
