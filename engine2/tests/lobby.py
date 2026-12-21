"""Exercise private lobbies and reusable matchmaking on local loopback ports."""
import socket
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

for invalid in (
    ["--tactical-weather"], ["--advanced", "--tactical-weather", "--cosmetic-weather"],
    ["--intensity", "4"], ["--hour", "24"], ["--cycle", "-1"], ["--weather", "unknown"],
):
    result = subprocess.run([sys.argv[1], *invalid], timeout=3, capture_output=True)
    assert result.returncode == 1 and b"READY" not in result.stdout

storm = ["--advanced", "--weather", "storm", "--intensity", "3", "--hour", "23",
         "--cycle", "12", "--tactical-weather"]
beta = ["--beta", *storm]
for rules in ([], ["--advanced"], storm, beta):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])

    with subprocess.Popen([sys.argv[1], "--lobby", *rules, "--spectators", "1", "--port", port, "--ticks", "24"],
                          stdout=subprocess.PIPE, text=True) as server:
        try:
            assert server.stdout.readline().startswith("READY")
            # Version mismatch and a viewer attempting to vote cannot derail a valid join.
            with socket.create_connection(("127.0.0.1", int(port)), timeout=3) as old:
                v = 10 if rules == beta else 9 if rules == storm else 8
                old.sendall(f"TIDELINE-{v}\n".encode())
                assert old.recv(128).startswith(b"X ")
            with socket.create_connection(("127.0.0.1", int(port)), timeout=3) as watcher:
                watcher.sendall(f"TIDELINE-{v + 1} WATCH\n".encode())
                assert watcher.recv(128).startswith(b"W ")
                watcher.sendall(b"V 1\n")
                while watcher.recv(8192):
                    pass
            args = ["--beta"] if rules == beta else ["--storm"] if rules == storm else []
            subprocess.run([sys.argv[2], port, *args], check=True, timeout=30)
            output, _ = server.communicate(timeout=5)
            assert server.returncode == 0 and output.count("FINAL 24 ") == 2, output
        finally:
            if server.poll() is None:
                server.kill()

with TemporaryDirectory() as temp:
    playlist = Path(temp) / "quick.tide"
    subprocess.run([sys.argv[2], "--playlist", playlist], check=True)
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    with subprocess.Popen([sys.argv[1], "--lobby", "--spectators", "1", "--advanced",
                           "--map", playlist, "--port", port],
                          stdout=subprocess.PIPE, text=True) as server:
        try:
            assert server.stdout.readline().startswith("READY")
            subprocess.run([sys.argv[2], "--private-result", port], check=True, timeout=20)
            assert server.wait(timeout=4) == 0
        finally:
            if server.poll() is None:
                server.kill()
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    with subprocess.Popen([sys.argv[1], "--matchmaking", "--spectators", "2",
                           "--advanced", "--map", playlist, "--port", port],
                          stdout=subprocess.PIPE, text=True) as server:
        try:
            assert server.stdout.readline().startswith("READY")
            subprocess.run([sys.argv[2], "--quick", port, temp], check=True, timeout=30)
            assert server.poll() is None
        finally:
            if server.poll() is None:
                server.kill()
