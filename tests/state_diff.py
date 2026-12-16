"""Compare sampled records while reporting allocation-order differences."""
from collections import Counter
from pathlib import Path
import sys

def frames(path):
    result = {}
    frame = None
    for line in path.read_text().splitlines():
        if line.startswith('Frame '):
            frame = int(line.split()[1])
            if frame in result:
                raise SystemExit(f'Duplicate tick {frame} in {path}')
            result[frame] = []
        if frame is None or not line:
            raise SystemExit(f'Malformed record in {path}')
        result[frame].append(line)
    last = max(result, default=0)
    if last < 120 or last % 30 or list(result) != [1, *range(30, last+1, 30)]:
        raise SystemExit('Incomplete frame history for ' + str(path))
    # Equal truncation in all three files must never count as agreement.
    for tick, rows in result.items():
        _, _, houses, units = rows[0].split()
        house_rows = [r.split() for r in rows[1:] if r.startswith('House ')]
        object_rows = [r.split() for r in rows[1:] if r[0].isdigit()]
        indices = sorted(int(r[0]) for r in object_rows)
        if (len(house_rows) != int(houses) or indices != list(range(int(units)))
                or len(rows) != 1 + int(houses) + int(units)
                or any(len(r) != 6 for r in house_rows)
                or any(len(r) != 12 for r in object_rows)):
            raise SystemExit(f'Incomplete state at tick {tick} in {path}')
    return result

def records(lines):
    # A slot is a position in the current dynamic vector, not an identity.
    # Preserve multiplicity and every sampled field including owner, mission,
    # full XYZ, selection, HP, flags, house records and the tick header.
    return Counter(line.partition(' ')[2] if line[0].isdigit() else line
                   for line in lines)

def compare(root):
    off = frames(root / 'off.txt')
    failed = False
    divergence = {}
    for mode in ('on', 'control'):
        other = frames(root / (mode+'.txt'))
        if other.keys() != off.keys():
            raise SystemExit('Sample tick mismatch')
        for frame, left in off.items():
            right = other[frame]
            order = sum(a != b for a,b in zip(left,right)) + abs(len(left)-len(right))
            a,b = records(left),records(right)
            delta = sum((a-b).values()) + sum((b-a).values())
            print('Tick',frame,'off vs',mode,'raw order differences',order,'unmatched records',delta)
            if delta:
                divergence.setdefault(mode, frame)
                print('Example missing or added record', next(iter((a-b) + (b-a))))
                failed = True
    if 'control' in divergence:
        # Report a nondeterministic reference without accepting that run or
        # subtracting the reference mismatch from the renderer comparison.
        print('Aurora-off runs first diverge at sample', divergence['control'])
    if 'on' in divergence:
        print('Off/on runs first diverge at sample', divergence['on'])
    if failed:
        raise SystemExit('Simulation record mismatch')
    print('All sampled records match with slot order excluded')

if __name__ == '__main__':
    compare(Path(sys.argv[1]))
