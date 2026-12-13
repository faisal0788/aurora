"""Unretouched reference and presentation crops from the same present."""
from pathlib import Path
import re, sys
from PIL import Image, ImageDraw, ImageFont

folder=Path(sys.argv[1])
output=Path(sys.argv[2])
output.mkdir(parents=True,exist_ok=True)
log=(folder/'log').read_text(errors='replace')
m=re.search(r'^\[stage\] \d+ \w+ \w*CNST m18 .*? at (\d+) (\d+) box',log,re.M)
if not m: raise SystemExit('Missing yard anchor. Run tests/checkpoint-3.sh first.')
x,y=map(int,m.groups())
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',17)
for cmd in (folder/'steps').read_text().splitlines():
    name=cmd.split()[2]
    if not name.startswith('!'):continue
    name=name.lstrip('+!')
    with Image.open(folder/(name+'.bmp')) as display,Image.open(folder/(name+'-native.bmp')) as original:
        source=original.resize(display.size,Image.Resampling.NEAREST)
        k=display.width/original.width
        rect=tuple(round(v*k) for v in (x-218,y-130,x+218,y+159))
        a,b=[im.crop(rect) for im in (source,display)]
        w,h=a.size
        result=Image.new('RGB',(2*w+2,h+36),(19,26,36))
        draw=ImageDraw.Draw(result)
        for i,(im,title) in enumerate(((a,'Original'),(b,'Aurora'))):
            result.paste(im,(i*(w+2),36))
            draw.text((12+i*(w+2),7),title+'   /   '+name,font=font,fill='white')
        result.save(output/(name+'.png'))
