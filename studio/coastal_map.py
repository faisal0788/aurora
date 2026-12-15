"""Breakwater Bay, an original two-player temperate skirmish for Aurora.

Only references the player's terrain catalog. No extracted graphics, rules
overrides, triggers or changes to host visibility are included.
"""
import base64
import math
from pathlib import Path
import struct
import sys

SIZE = 80
CENTRE = 80
START = (55, 79)


def pack(data, lcw=False):
    """Westwood chunk headers with literal LZO1X or Format80 packets."""
    encoded = bytearray()
    for offset in range(0, len(data), 8192):
        block = data[offset:offset+8192]
        if lcw:
            buf = bytearray()
            at = 0
            while at < len(block):
                end = at + 1
                while end < len(block) and block[end] == block[at]:
                    end += 1
                if end-at >= 4:
                    buf.extend(struct.pack('<BHB', 254, end-at, block[at]))
                else:
                    buf.append(128+end-at)
                    buf.extend(block[at:end])
                at = end
            buf.append(128)
        else:
            if len(block) < 239:
                head = bytes([17+len(block)])
            else:
                zeros, last = divmod(len(block)-19, 255)
                head = bytes(1+zeros) + bytes([last+1])
            buf = head + block + b'\x11\x00\x00'
        encoded += struct.pack('<HH', len(buf), len(block)) + buf
    s = base64.b64encode(encoded).decode('ascii')
    return '\n'.join(f'{i//70+1}={s[i:i+70]}' for i in range(0, len(s), 70))


def outcrop(x, y, flip):
    """Inland rock shelves with a non-traversable cliff rim on both sides."""
    for x0, x1, y0, y1 in ((53, 57, 64, 68), (57, 62, 97, 101),
                            (67, 71, 76, 80), (66, 71, 49, 53)):
        if not (x0-1 <= x <= x1+1 and y0-1 <= y <= y1+1):
            continue
        # High sides of cliff02 and cliff18 face positive map axes.
        # Choose the matching single-cell rear edge on the reverse side.
        u, v = (x1-x, y1-y) if flip else (x-x0, y-y0)
        w, h = x1-x0, y1-y0
        if u < 0 or v < 0:
            return (60, 0, 4)
        if u == w+1 or v == h+1:
            if v < h:
                return (66, 1, 4)
            if u < w:
                return (50, 1, 4)
            return (60, 0, 4)
        if u == w and v == h:
            return (57, 0, 8)
        if u == w:
            return (66, 0, 8)
        if v == h:
            return (50, 0, 8)
        if not u or not v:
            return (74, 0, 8)
        return (131, 0, 8)
    return None


def build():
    terrain = {}
    iso = bytearray()
    overlays = bytearray([255]) * (512*512)
    ore = bytearray(512*512)
    preview = bytearray()
    fields = ((62, 70, 4), (67, 87, 4), (74, 62, 3), (80, 80, 3))
    for row in range(2*SIZE):
        for col in range(SIZE-row%2):
            u = 1 + (row+1)//2 + col
            v = SIZE + row//2 - col
            # Half-turn symmetry gives each player the same shoreline,
            # open building area, highway access and resource distances.
            flip = (u,v) > (CENTRE,CENTRE)
            x,y = (160-u,160-v) if flip else (u,v)
            h = (x*617 + y*239 + x*y*157) % 997
            strand = 49 + round(2*math.sin((y-79)*.17) + 1.5*math.sin((y-79)*.31))
            # Keep the beach in view from both starts while leaving a
            # second row of open foundations along the waterfront.
            strand -= max(0, 2-abs(y-79)//6)
            gap = x-strand
            tile,sub,level = 0,0,4
            ridge = outcrop(x,y,flip)
            color = (108, 135, 71)
            if gap < -1:
                tile,sub = 314+(x//2+y//2)%6, (u%2)+2*(v%2)
                color=(46, 105, 143)
            elif gap in (-1,0):
                tile,sub=(100,-gap) if flip else (116,gap+1)
                color=(177,184,143)
            elif gap < 3:
                tile=493
                color=(214,191,141)
                if (gap==1 and y%5==1) or (gap==2 and y%7==2 and y%5 not in (0,1,2)):
                    terrain[1000*v+u]=f'TREE{1+h%7:02d}'
            elif ridge:
                tile,sub,level=ridge
                color=(116,106,87)
                if tile==131 and not h%3:
                    terrain[1000*v+u]=f'TREE{1+h%14:02d}'
            elif 92 <= y <= 94 and 57 <= x <= 79:
                tile,sub = 293,(94-y if flip else y-92)
                color=(128,122,114)
            elif 76 <= x <= 78 and 57 <= y <= 103:
                tile,sub=294,(78-x if flip else x-76)
                color=(128,122,114)
            elif (x-55)**2+(y-79)**2 < 10:
                tile=449
                color=(153,147,137)
            elif (x-55)**2+(y-79)**2 > 67:
                if h<127 and (x+2*y)%3!=0 and (gap<7 or math.sin(.37*x)+math.cos(.41*y)>.75):
                    terrain[1000*v+u]=f'TREE{1+h%14:02d}'
                    color=(50,87,48)
                if h%5==0:tile=131
            if not ridge and gap>=4 and tile not in (293,294):
                for cx,cy,r in fields:
                    if (x-cx)**2+(y-cy)**2<=r*r:
                        overlays[512*v+u]=104+h%12
                        ore[512*v+u]=8+h%4
                        terrain.pop(1000*v+u,None)
                        color=(219,172,61)
            iso.extend(struct.pack('<HHiBBB',u,v,tile,sub,level,0))
            if row%2==0:
                preview.extend(color)
    iso.extend(bytes(4))
    trees='\n'.join(f'{p}={t}' for p,t in sorted(terrain.items()))
    return f"""; Aurora coastal skirmish

[Basic]
Name=Breakwater Bay
NewINIFormat=4
MultiplayerOnly=1
Official=no
MinPlayer=2
MaxPlayer=2
GameMode=standard
Percent=0
Theme=No theme

[Map]
Theater=TEMPERATE
Size=0,0,80,80
LocalSize=5,5,70,69

[Waypoints]
0=79055
1=81105

[Preview]
Size=0,0,80,80

[PreviewPack]
{pack(preview)}

[IsoMapPack5]
{pack(iso)}

[OverlayPack]
{pack(overlays, True)}

[OverlayDataPack]
{pack(ore, True)}

[Terrain]
{trees}
""".replace('\n','\r\n').encode('ascii')


def map_pack():
    """Unencrypted two-record YRO. IDs are the game's signed filename CRCs."""
    index = (b'[MultiMaps]\r\n1=aubay\r\n\r\n[aubay]\r\nDescription=Breakwater Bay\r\n'
             b'CD=2\r\nMinPlayers=2\r\nMaxPlayers=2\r\nGameMode=standard\r\n')
    scenario = build()
    return (struct.pack('<IHI', 0, 2, len(index)+len(scenario))
            + struct.pack('<iII', -1956202317, 0, len(index))  # aubay.pkt
            + struct.pack('<iII', -1828903139, len(index), len(scenario))  # aubay.map
            + index + scenario)


if __name__ == '__main__':
    with Path(sys.argv[1]).open('xb') as out:
        out.write(map_pack() if sys.argv[1].lower().endswith('.yro') else build())
