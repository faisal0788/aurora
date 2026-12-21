"""Exercise the graphical observer path against a private, temporary queue."""
from pathlib import Path
import socket
import subprocess
import sys
import tempfile


def exercise(server, client, profile):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    with subprocess.Popen(
        [server, "--port", port, "--matchmaking", "--advanced", "--spectators", "2"],
        stdout=subprocess.PIPE, text=True
    ) as host:
        try:
            if not host.stdout.readline().startswith("READY"):
                raise RuntimeError("Could not start private test host")
            subprocess.run(
                [client, "--smoke-observer", port, "--profile", profile, "--size", "1920x1080"],
                timeout=60, check=True
            )
        finally:
            if host.poll() is None:
                host.terminate()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        exercise(*sys.argv[1:3], Path(sys.argv[3] if len(sys.argv) > 3 else folder))
