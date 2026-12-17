"""Adapt Aurora's two-player temperate map exports to the Tideline grid.

Supports the literal-LZO and Format80 packets written by studio/coastal_map.py.
Only the terrain IDs used by that exporter have a defined translation here.
"""

import argparse
import base64
import configparser
from pathlib import Path
import struct

WIDTH, HEIGHT = 64, 44
GRASS, WATER, SAND, ROAD, ROCK, WOOD, CRYSTAL = "0123456"


def scenario(file):
    if file.stat().st_size > 8 * 1024 * 1024:
        raise ValueError("Map exceeds 8 MiB")
    data = file.read_bytes()
    if file.suffix.lower() == ".yro":
        flags, n, total = struct.unpack_from("<IHI", data)
        begin = 10 + 12 * n
        if flags or n > 128 or total != len(data) - begin:
            raise ValueError("Expected an unencrypted Aurora map package")
        records = []
        for i in range(n):
            _, offset, size = struct.unpack_from("<iII", data, 10 + i * 12)
            if offset + size > total:
                raise ValueError("Out of range map record")
            entry = data[begin + offset : begin + offset + size]
            if b"[IsoMapPack5]" in entry:
                records.append(entry)
        if len(records) != 1:
            raise ValueError("Expected a single terrain map")
        data = records[0]
    parser = configparser.ConfigParser(
        interpolation=None, inline_comment_prefixes=(";",)
    )
    parser.read_string(data.decode("latin1"))
    return parser


def unpack(section, overlay=False):
    data = base64.b64decode(
        "".join(section[k] for k in sorted(section, key=int)), validate=True
    )
    pos = 0
    result = bytearray()
    while pos < len(data):
        n, size = struct.unpack_from("<HH", data, pos)
        pos += 4
        block = data[pos : pos + n]
        pos += n
        if (
            not n
            or len(block) != n
            or not 0 < size <= 8192
            or len(result) + size > 4 * 1024 * 1024
        ):
            raise ValueError("Bad map block size")
        if overlay:
            plain = bytearray()
            i = 0
            while i < n and block[i] != 128:
                op = block[i]
                i += 1
                if op == 254:
                    count, value = struct.unpack_from("<HB", block, i)
                    i += 3
                    if count > size - len(plain):
                        raise ValueError("Bad overlay run")
                    plain.extend(bytes([value]) * count)
                elif 128 < op < 192:
                    plain.extend(block[i : i + op - 128])
                    i += op - 128
                else:
                    raise ValueError("Unsupported overlay compression")
            if i != n - 1 or block[-1] != 128:
                raise ValueError("Missing overlay end marker")
        else:
            if size < 239:
                header = bytes([17 + size])
            else:
                zeros, remainder = divmod(size - 19, 255)
                header = bytes(1 + zeros) + bytes([remainder + 1])
            if not block.startswith(header) or block[-3:] != b"\x11\x00\x00":
                raise ValueError("Requires an Aurora literal terrain export")
            plain = block[len(header) : -3]
        if len(plain) != size:
            raise ValueError("Map length mismatch")
        result.extend(plain)
    return result


def convert(file):
    data = scenario(file)
    if data["Map"]["Theater"].upper() != "TEMPERATE":
        raise ValueError("Expected a temperate scenario")
    terrain = unpack(data["IsoMapPack5"])
    overlay = unpack(data["OverlayPack"], True)
    if len(overlay) != 512**2 or terrain[-4:] != bytes(4):
        raise ValueError("Invalid overlay or terrain")
    trees = {int(v) for v, t in data["Terrain"].items() if t.startswith("TREE")}
    cells = {}
    for x, y, tile, _, z, _ in struct.iter_unpack("<HHiBBB", terrain[:-4]):
        if x >= 512 or y >= 512:
            raise ValueError("Invalid coordinate")
        if 314 <= tile <= 319:
            value = WATER
        elif tile in (100, 116, 493):
            value = SAND
        elif tile in (293, 294):
            value = ROAD
        elif z > 4 or tile in (50, 57, 60, 66, 74):
            value = ROCK
        elif tile in (0, 131, 449):
            value = GRASS
        else:
            raise ValueError(f"Unsupported terrain {tile}")
        if 104 <= overlay[y * 512 + x] <= 115:
            value = CRYSTAL
        elif 1000 * y + x in trees and value in (GRASS, SAND):
            value = WOOD
        cells[x, y] = value

    # Keep west/east water, central passes and seven mineral fields in view.
    waypoints = [int(data["Waypoints"][str(i)]) for i in range(2)]
    starts = [(a % 1000, a // 1000) for a in waypoints]
    midx, midy = [sum(pair) / 2 for pair in zip(*starts)]
    span = abs(starts[1][0] - starts[0][0])
    if span < 16:
        raise ValueError("Expected two separated coastal starts")
    scale = span / 39
    left, top = midx - scale * (WIDTH - 1) / 2, midy - scale * (HEIGHT - 1) / 2
    grid = [
        cells.get((round(left + x * scale), round(top + y * scale)), WATER)
        for y in range(HEIGHT)
        for x in range(WIDTH)
    ]
    anchors = []
    for x, y in starts:
        i, j = round((x - left) / scale), round((y - top) / scale)
        if not (5 <= i < WIDTH - 5 and 2 <= j < HEIGHT - 4):
            raise ValueError("Start outside playable area")
        anchors.append(i + j * WIDTH)
        for row in range(j - 2, j + 5):
            for col in range(i - 5, i + 6):
                at = col + row * WIDTH
                if grid[at] not in (ROAD, SAND):
                    grid[at] = GRASS
    return f"TIDE2 {anchors[0]} {anchors[1]} 0 1 1 0\n" + "".join(
        "".join(grid[k : k + WIDTH]) + "\n" for k in range(0, len(grid), WIDTH)
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--embed", action="store_true")
    args = parser.parse_args()
    text = convert(args.input)
    if args.embed:
        text = 'R"bay(' + text + ')bay"\n'
    with args.output.open("x", encoding="ascii", newline="\n") as out:
        out.write(text)
