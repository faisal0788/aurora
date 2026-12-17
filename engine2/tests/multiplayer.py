"""Run the dedicated server and two real TCP clients on a free local port."""

import os
import socket
import subprocess
import sys
from contextlib import ExitStack

with socket.socket() as sock:
    sock.bind(("127.0.0.1", 0))
    port = str(sock.getsockname()[1])
with ExitStack() as stack:

    def launch(*cmd):
        process = subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True)
        stack.callback(process.wait)
        stack.callback(process.kill)
        return process

    extra = (
        ["--bay", "--expedition", "--crews", "2,1"]
        if os.getenv("TIDE_EXPEDITION")
        else []
    )
    server = launch(sys.argv[1], "--port", port, "--ticks", "60", *extra)
    assert server.stdout.readline().startswith("READY")
    players = [
        launch(exe, "--connect", port)
        for exe in ([sys.argv[2]] * 2 if len(sys.argv) == 3 else sys.argv[2:4])
    ]
    results = []
    for proc in [server] + players:
        result, _ = proc.communicate(timeout=45)
        assert proc.returncode == 0, proc.returncode
        results.append(result.strip())
    print(results)
    assert len(set(results)) == 1 and results[0].startswith("FINAL 60 ")
