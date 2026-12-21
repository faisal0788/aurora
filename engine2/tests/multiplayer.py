"""Compare every TCP client's authoritative state and replay with the host."""
import os
import socket
import subprocess
import sys
from contextlib import ExitStack
from tempfile import TemporaryDirectory
from pathlib import Path

fixtures = {
    "duel": (2, 60, ""),
    "weather": (2, 60, "--advanced --weather fog --cycle 1 --hour 5 --tactical-weather"),
    "beginner": (2, 120, "--beta --players 3 --teams 0,0,1 --bots 0,0,4"),
    "beta": (2, 60, "--beta --weather fog --cycle 1 --hour 5 --tactical-weather"),
    "expedition": (2, 60, "--bay --expedition --crews 2,1"),
    "four": (4, 80, "--players 4 --seed 94 --teams 0,0,1,1 --crews 0,0,2,2"),
    "eight": (8, 80, "--players 8 --teams 0,0,1,1,2,2,3,3 --expedition"),
    "mixed": (3, 300, "--players 8 --seed 21 --teams 0,0,0,0,1,1,1,1 "
                       "--bots 1,0,3,2,0,1,0,2 --styles 1,0,3,2,0,1,0,2"),
}
mode = os.getenv("TIDE_MATCH", "expedition" if os.getenv("TIDE_EXPEDITION") else "duel")
humans, ticks, flags = fixtures[mode]
graphics = os.getenv("TIDE_GRAPHICS") == "1"
if graphics:
    ticks = 60
with socket.socket() as sock:
    sock.bind(("127.0.0.1", 0))
    port = str(sock.getsockname()[1])
with ExitStack() as stack:

    def launch(*cmd):
        process = subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True)
        stack.callback(process.wait)
        stack.callback(process.kill)
        return process

    server = launch(sys.argv[1], "--port", port, "--ticks", str(ticks), *flags.split())
    assert server.stdout.readline().startswith("READY")
    peers = sys.argv[2:]
    profiles = Path(stack.enter_context(TemporaryDirectory()))
    players = []
    for i in range(humans):
        args = ["--connect", port, str(ticks)]
        if graphics:
            args = ["--smoke-teams", "--size", "960x640", "--profile", profiles / str(i),
                    "--connect", "127.0.0.1:" + port]
        players.append(launch(peers[i % len(peers)], *args))
    results = []
    for proc in [server] + players:
        result, _ = proc.communicate(timeout=55)
        assert proc.returncode == 0, proc.returncode
        results.append(result.strip().splitlines()[-1])
    print(mode, results)
    assert len(set(results)) == 1 and results[0].startswith(f"FINAL {ticks} ")
    assert results[0].endswith(f" {2 * humans}")
