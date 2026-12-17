"""Check a QA skirmish run recorded with AURORA_METER_TRACE=1."""
from collections import defaultdict
from pathlib import Path
import argparse


def intersections(boxes, original):
    collisions = 0
    for i, (x, y, w, h, dy) in enumerate(boxes):
        if original:
            y -= dy
        for a, b, width, height, shift in boxes[:i]:
            if original:
                b -= shift
            if a < x+w and x < a+width and b < y+h and y < b+height:
                collisions += 1
    return collisions


def check(folder):
    frames = defaultdict(dict)
    compact = set()
    complete = False
    with (folder / 'log').open(errors='replace') as log:
        for line in log:
            if line.startswith('[strip] '):
                _, frame, actor, *dims = line.split()
                rect = tuple(map(int, dims))
                if actor in frames[frame] or min(rect[2:4]) <= 0:
                    raise ValueError(f'Duplicate or empty meter for {actor} in frame {frame}')
                frames[frame][actor] = rect
            elif line.startswith('[compact] '):
                compact.add(tuple(line.split()[1:]))
            elif line.startswith('[test] PASSED'):
                complete = True
    groups = [list(rows.values()) for rows in frames.values() if len(rows) > 12]
    if not complete or not groups or not compact:
        raise ValueError('Expected completed group selection with infantry')
    if any(actor not in frames[frame] for frame, actor in compact):
        raise ValueError('Compact infantry meter missing its layout bounds')
    before = sum(intersections(rows, True) for rows in groups)
    after = sum(intersections(rows, False) for rows in groups)
    print(f'{len(groups)} group frames, peak {max(map(len, groups))} strips, '
          f'{len(compact)} compact infantry strips, {before} overlapping pairs before placement, {after} after')
    if not before or after:
        raise ValueError('Expected a crowded test with all meter collisions resolved')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    check(parser.parse_args().folder)
