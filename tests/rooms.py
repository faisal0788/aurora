"""Exercise eight slots, unicast, broadcasts and mixed routes with no game data.

Run on Linux with python3 tests/rooms.py /path/to/aurora-online. Pass a
different server executable or emulator command after the client path to
check interoperability with other builds.
"""
from contextlib import ExitStack
from pathlib import Path
import base64
import os
import secrets
import socket
import subprocess
import sys
import tempfile
import time


def connect(port_file, client, server, invite, index, stack):
    role = 'host' if index == 0 else 'join'
    args = [client, role, '--server', server]
    if index == 7:
        args.append('--relay-only')
    args += ['--', sys.executable, '-c', '''
from pathlib import Path
import os,sys,time
Path(sys.argv[1]).write_text(os.environ["AURORA_ROOM"])
time.sleep(30)
''', port_file]
    proc = subprocess.Popen(args, env=dict(os.environ, AURORA_INVITE=invite),
                            stdout=subprocess.DEVNULL, start_new_session=True)
    stack.callback(proc.wait)
    stack.callback(os.killpg, proc.pid, 15)
    deadline = time.monotonic()+10
    while not port_file.exists() or not port_file.stat().st_size:
        if proc.poll() is not None or time.monotonic()>deadline:
            raise RuntimeError(f'Client {index+1} failed to join')
        time.sleep(.02)
    port, secret = port_file.read_text().split(':')
    sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
    sock.settimeout(3)
    sock.connect(('127.0.0.1', int(port)))
    prefix = bytes.fromhex(secret)
    sock.send(prefix+b'\x00\x00')
    return sock, prefix


def receive(player, kind):
    sock, secret = player
    deadline = time.monotonic()+10
    while time.monotonic()<deadline:
        packet = sock.recv(1600)
        assert packet[:16]==secret
        if packet[16]==kind:
            return packet[17:]
    raise TimeoutError('missing game frame')


def main():
    client = sys.argv[1]
    with ExitStack() as stack:
        root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        srv = subprocess.Popen([*(sys.argv[2:] or [client]),'serve','--listen','127.0.0.1:0'],
                               stdout=subprocess.PIPE,text=True)
        stack.callback(srv.stdout.close)
        stack.callback(srv.wait)
        stack.callback(srv.terminate)
        server = srv.stdout.readline().strip().split()[-1]
        invite = base64.b32encode(secrets.token_bytes(16)).decode().rstrip('=')
        peers = [connect(root/str(i),client,server,invite,i,stack) for i in range(8)]
        deadline = time.monotonic()+12
        for i, player in enumerate(peers):
            expected = bytes((7,6,1)) if i<7 else bytes((7,0,7))
            while receive(player,4)[:3]!=expected:
                if time.monotonic()>deadline:
                    raise RuntimeError(f'Incomplete paths for player {i+1}')
        for i,(sock,secret) in enumerate(peers):
            message = secrets.token_bytes(1470)
            sock.send(secret+bytes((1,0))+message)
            for j,player in enumerate(peers):
                if i!=j:
                    assert receive(player,1)==bytes((i+1,))+message
            target=(i+1)%8
            sock.send(secret+bytes((1,target+1))+b'unicast')
            assert receive(peers[target],1)==bytes((i+1,))+b'unicast'
        print('Eight clients passed. Each direct-capable client used six direct paths and one relay.')
        print('56 maximum-size broadcast deliveries and eight unicast messages matched.')


if __name__=='__main__':
    main()
