"""Compare the visible map summary and rule values before and after browsing."""
import sys
from pathlib import Path
from PIL import Image

def mask(folder, frame, region):
    with Image.open(folder/(frame+'.bmp')) as image:
        if image.size != (1920,1080):
            raise ValueError('Run this test at 1080p')
        # Ignore the panel background and animated scenery.
        data = image.crop(region).convert('L').point(lambda v: 255 if v>145 else 0)
        if data.histogram()[255] < 40:
            raise ValueError(f'{frame} has no visible text in {region}')
        return data.tobytes()

def check(folder):
    summary = (1395,230,1835,360)
    titles = {f: mask(folder,f,summary) for f in
              ('original','browsed','cancelled','confirmed','alternative','retained')}
    for a,b in [('original','cancelled'), ('browsed','confirmed'), ('confirmed','retained')]:
        if titles[a] != titles[b]:
            raise ValueError(f'Map title mismatch between {a} and {b}')
    if len({titles['original'],titles['confirmed'],titles['alternative']}) != 3:
        raise ValueError('Map title failed to update when changing previews')
    for y in (784,851,916):
        before, changed, restored = [mask(folder,f,(1100,y-20,1213,y+20))
                                     for f in ('original','adjusted','restored')]
        if before == changed or before != restored:
            raise ValueError(f'Could not change and restore match setting at y={y}')
    print('Setup adjustments, Escape, Use map, and Cancel passed')

if __name__ == '__main__':
    check(Path(sys.argv[1]))
