"""Host two private rounds on a local, ephemeral loopback port."""
import socket
import subprocess
import sys

with socket.socket() as sock:
    sock.bind(("127.0.0.1", 0))
    port = str(sock.getsockname()[1])

with subprocess.Popen([sys.argv[1], "--lobby", "--port", port, "--ticks", "24"],
                      stdout=subprocess.PIPE, text=True) as server:
    try:
        assert server.stdout.readline().startswith("READY")
        subprocess.run([sys.argv[2], port], check=True, timeout=30)
        output, _ = server.communicate(timeout=5)
        assert server.returncode == 0 and output.count("FINAL 24 ") == 2, output
    finally:
        if server.poll() is None:
            server.kill()
