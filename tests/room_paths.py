"""Two private UDP mappings for the online match test. Drop only the peer path."""
from contextlib import contextmanager
import heapq
import select
import socket
import threading
import time


@contextmanager
def interrupted_link(server, state):
    address, port = server.split(':')
    assert address == '127.0.0.1'
    hub = (address, int(port))
    sockets = [socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(2)]
    for sock in sockets:
        sock.bind((address, 0))
    stop = threading.Event()
    dropped = []

    def route():
        clients = [None, None]
        start = 0
        pending = []
        last_check = 0
        while not stop.is_set():
            now = time.monotonic()
            if not start and now-last_check>.05:
                last_check = now
                if state.exists() and b'Frame 90 ' in state.read_bytes():
                    start = now
                    print("Blocking the direct path for six seconds at tick 90", flush=True)
            while pending and pending[0][0]<=now:
                _, _, out, packet, dest = heapq.heappop(pending)
                out.sendto(packet, dest)
            for incoming in select.select(sockets, [], [], .004)[0]:
                i = sockets.index(incoming)
                data, src = incoming.recvfrom(2048)
                if src[0]!=address:
                    continue
                out = incoming
                if src == hub:
                    dest = clients[i]
                elif src == clients[1-i]:
                    if start and now-start < 6:
                        dropped.append(i)
                        continue
                    out = sockets[1-i]
                    dest = clients[i]
                else:
                    if clients[i] is None:
                        clients[i] = src
                    if src != clients[i]:
                        continue
                    dest = hub
                if dest:
                    # Each leg takes 15 ms, so the simulated direct RTT
                    # is about 30 ms and the relay RTT about 60 ms.
                    heapq.heappush(pending, (now+.015, i, out, data, dest))

    thread = threading.Thread(target=route,daemon=True)
    thread.start()
    try:
        yield [f'{address}:{sock.getsockname()[1]}' for sock in sockets]
        if set(dropped)!={0,1}:
            raise RuntimeError('Did not interrupt the direct link both ways')
    finally:
        stop.set()
        thread.join()
        for sock in sockets:
            sock.close()
