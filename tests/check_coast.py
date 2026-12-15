"""Check the bundled map bytes, real skirmish events, and captured frames."""
import re
import sys
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from studio.coastal_map import map_pack

def require(value, message):
    if not value:
        raise SystemExit(message)

def check(folder):
    blob = map_pack()
    for p in (root/'maps/aubay.yro', root/'work/qa-data/aubay.yro'):
        require(p.read_bytes() == blob, f'Out of date map pack in {p}')
    text = (folder/'log').read_text(errors='replace')
    require('[test] PASSED' in text, 'Skirmish ended early')
    require(not re.search(r'error=[1-9a-f]|link failed|invalid actor span', text), 'GPU failure')
    require(re.search(r'cliff cells [1-9]', text), 'No cliffs in the land survey')
    require('[mineral]' in text, 'No ore in the land survey')
    dispatch = '!+dispatch' in (folder/'steps').read_text()
    require(len(re.findall(r'^\[placement\]', text, re.M)) == (4 if dispatch else 2), 'Missing placement')
    for name in ('GACNST', 'GAPOWR', 'GAREFN', 'CMIN'):
        require('[gpu-art] '+name+' ' in text, f'Missing {name} draw')
    require('[health] GACNST 1' in text, 'No detailed construction yard meter')
    frames = ['coast','lobby','deployed','power','refinery']
    if dispatch:
        require('[gpu-art] GAWEAP ' in text, 'Missing factory draw')
        events = re.findall(r'^\[test\] \d+ !(assembly|dispatch|shipment|shut) ', text, re.M)
        require(events == ['assembly', 'dispatch', 'shipment', 'shut'],
                'Missing factory sequence or out of order captures')
        frames += ['barracks', 'works', 'line', 'assembly', 'dispatch', 'shipment', 'shut']
    else:
        frames += ['selected', 'shore']
    for name in frames:
        with Image.open(folder/(name+'.bmp')) as image:
            require(image.size in ((1920,1080),(3840,2160)), f'Bad {name} dimensions')
            if name == 'deployed':
                # Test only the map, excluding the blue side panel.
                sample = image.resize((320,180)).convert('RGB').crop((0,0,265,163))
                water = sum(g>100 and b>105 and r+41<g and abs(g-b)<38
                            for r,g,b in sample.getdata())
                require(water > 230, 'No visible shoreline at deployment')
    print('Coastal skirmish passed at', image.size, 'with', 'factory dispatch' if dispatch else 'camera orbit')

if __name__ == '__main__':
    check(Path(sys.argv[1]))
