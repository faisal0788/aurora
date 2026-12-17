"""Compare shared game state on two clients and verify the expected renderer for each."""
from collections import Counter
from pathlib import Path
import re
import sys
from state_diff import frames


def inspect(directory, renderer, duration=240, route=None):
    log = (directory/'log').read_text(errors='replace')
    ticks = re.findall(r'^\[audit\] frame (\d+) renderer (\d), objects \d+, tick (\d+)', log, re.M)
    history = frames(directory/'state.txt')
    if list(history) != [1, *range(30, duration+1, 30)] or len(ticks) != len(history):
        raise ValueError(f'Incomplete network run in {directory}')
    if any(int(frame) != t or int(tick) != t or int(mode) != renderer
           for t, (frame, mode, tick) in zip(history, ticks)):
        raise ValueError(f'Unexpected game tick or renderer in {directory}')
    if route:
        expected = "direct=1 relay=0" if route=="direct" else "direct=0 relay=1"
        if ("[room] "+expected not in log or "[room] received slot" not in log or
                "[room] desync" in log or "[room] simulation matched" not in log or
                (route=="relay" and "[room] direct=1" in log)):
            raise ValueError(f"Missing or incorrect online path in {directory}")
        if route=="failover":
            active = log.partition("[audit] frame 1 renderer")[2]
            if not re.search(r"direct=0 relay=1.*direct=1 relay=0", active, re.S):
                raise ValueError(f"No mid-match failover and recovery in {directory}")
    elif not re.search(r'^\[net\] recvfrom 127\.0\.0\.[12]:', log, re.M):
        raise ValueError('Missing loopback traffic')
    if renderer and not re.search(r'^\[land\].*triangles [1-9]', log, re.M):
        raise ValueError('The host did not draw a 3D battlefield')

    def selected(t):
        return [r.split() for r in history[t] if r[0].isdigit() and r.endswith(' 1')]

    # Each player issues orders to their own force. Check the local flag
    # independently before comparing everything shared between players.
    units = selected(60)
    if len(units) != 1 or 'MCV' not in units[0][1]:
        raise ValueError('Missing selected MCV')
    owner = units[0][2]
    if not any('CNST' in s[1] and owner == s[2] for s in selected(150)):
        raise ValueError('Missing selected yard')
    start, end = selected(180), selected(240)
    if len(start) < 2 or any(s[2] != owner for s in start+end):
        raise ValueError('Unexpected local group')
    if Counter(s[1] for s in start) != Counter(s[1] for s in end):
        raise ValueError('Group composition changed')
    if Counter(tuple(s[1:6]) for s in start) == Counter(tuple(s[1:6]) for s in end):
        raise ValueError('No group movement')
    print(f'Player {owner} selected and deployed, then moved a group of {len(start)}')
    return owner, history


def shared(rows):
    # The record layout is validated by state_diff.frames. Keep the full
    # header, houses and all object fields except slot and local selection.
    return Counter(tuple(row.split()[1:-1]) if row[0].isdigit() else row for row in rows)


def compare(a, b, *, both=False, duration=240, route=None):
    host, left = inspect(a, 1, duration, route)
    guest, right = inspect(b, int(both), duration, route)
    if host == guest:
        raise ValueError('Both clients played the same house')
    for tick, records in left.items():
        x, y = shared(records), shared(right[tick])
        if x != y:
            raise ValueError(f'Game state diverged at tick {tick}: {next(iter((x-y)+(y-x)))}')
    print(f'Network simulation matched at {len(left)} checkpoints through tick {duration}.')


if __name__ == '__main__':
    compare(Path(sys.argv[1]), Path(sys.argv[2]))
