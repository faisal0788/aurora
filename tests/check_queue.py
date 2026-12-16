"""Check the rendered queue at each screenshot, allowing variable build times."""
from pathlib import Path
import sys

def check(folder):
    snapshots = ('people', 'recruits', 'dog', 'hold', 'reduce', 'again')
    current, seen = {}, {}
    log = (folder/'log').read_text(errors='replace')
    if '[test] PASSED' not in log:
        raise ValueError('Queue scenario did not complete')
    for line in log.splitlines():
        if line.startswith('[queue] 2 '):
            _, _, name, count, active, progress, held = line.split()
            current[name] = tuple(map(int, (count, active, progress, held)))
        elif line.startswith('[test] ') and ' !' in line:
            frame = line.split(' !')[1].split()[0]
            if frame in snapshots:
                seen[frame] = current.copy()
                current.clear()
    for frame, n, engineer, dog, paused in zip(snapshots, (0,3,3,3,2,2),
            (0,1,1,1,1,1), (0,0,1,1,1,1), (0,0,0,1,1,0)):
        cards = seen[frame]
        # A GI can finish between resuming and the next sampled frame.
        if frame == 'again' and cards['E1'][0] == 1:
            n = 1
        for name, expected in (('E1', n), ('ENGINEER', engineer), ('ADOG', dog)):
            count, active, progress, held = cards[name]
            first = name == 'E1' and n > 0
            if ((count, active, held) != (expected, int(first), paused if first else 0)
                    or not 0 <= progress <= 54):
                raise ValueError(f'{frame} {name} incorrect queue state: {cards}')
    before = seen['reduce']['E1'][2]
    count, _, after, _ = seen['again']['E1']
    if seen['hold']['E1'][2] != before or (count == 2 and after <= before):
        raise ValueError('Hold, cancellation or resume changed the build clock incorrectly')
    print('Mixed queue, hold, remove one, and resume passed')

if __name__ == '__main__':
    check(Path(sys.argv[1]))
