"""Eight real TCP peers, active orders, weather and local replay verification."""
from contextlib import ExitStack
import socket
import subprocess
from pathlib import Path
import sys
import time

build = Path(sys.argv[1]).resolve()
ticks = int(sys.argv[2]) if len(sys.argv) > 2 else 6240
with socket.socket() as s:
    s.bind(("127.0.0.1", 0))
    port = str(s.getsockname()[1])
with ExitStack() as stack:
    def launch(name, *args):
        child = subprocess.Popen([build / name, *args], text=True, stdout=subprocess.PIPE)
        stack.callback(child.wait)
        stack.callback(child.kill)
        return child
    server = launch("tideline-server", "--port", port, "--players", "8", "--seed", "94",
                    "--teams", "0,0,0,0,1,1,1,1", "--beta", "--tactical-weather", "--hour", "17",
                    "--cycle", "2", "--weather", "changing", "--ticks", str(ticks))
    if not server.stdout.readline().startswith("READY"):
        raise SystemExit("Host failed to start")
    seats = [launch("tide-soak", "--connect", port, str(ticks)) for i in range(8)]
    start = time.monotonic()
    print("8 peers connected to a loopback host for", ticks, "ticks", flush=True)
    results = []
    for child in [server] + seats:
        data, _ = child.communicate(timeout=max(1., start + ticks / 20 + 70 - time.monotonic()))
        if child.returncode or not data.strip():
            raise SystemExit(f"Host or peer failure {child.returncode} {data[-128:]}")
        results.append(data.strip().splitlines()[-1])
    if len(set(results)) != 1 or not results[0].startswith(f"FINAL {ticks} "):
        raise SystemExit(f"Peers disagree {results}")
    print(f"PASS {time.monotonic()-start:.1f} seconds, host and eight replays agree", results[0])
