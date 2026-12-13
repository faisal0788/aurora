"""Validate the independent GPU renders and index the inspection frames."""
from pathlib import Path
import sys, hashlib
from collections import defaultdict
from PIL import Image, ImageDraw, ImageFont

root=Path(sys.argv[1])
photos=defaultdict(list)
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',16)
log=(root/'log').read_text(errors='replace')
entries=[x.split() for x in log.splitlines() if x.startswith('[catalog]')]
if len(entries)!=532 or len(set(row[1] for row in entries))!=532:
    raise SystemExit('Missing or duplicate GPU slot')
border=[]
def sheet(batch,num):
    canvas=Image.new('RGB',(1600,5*286),(21,26,35))
    d=ImageDraw.Draw(canvas)
    for j,(_,slot,name,kind,tris,shown,lit,rim,err) in enumerate(batch):
        data=(root/(name+'.rgba')).read_bytes()
        photos[hashlib.sha256(data).digest()].append(name)
        if err!='error=0' or int(shown)<32 or int(lit)<12:
            raise SystemExit('Invalid draw '+name)
        if int(rim): border.append((name,rim))
        tile=Image.frombytes('RGBA',(384,320),data).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        tile=tile.resize((300,250),Image.Resampling.LANCZOS)
        x,y=320*(j%5),286*(j//5)
        d.rectangle((x+1,y+1,x+318,y+283),fill=(69,78,85))
        d.rectangle((x+1,y+248,x+318,y+283),fill=(32,39,49))
        canvas.paste(tile,(x+9,y),tile)
        d.text((x+13,y+256),name,fill=(240,246,250),font=font)
        d.text((x+297,y+256),slot,anchor='ra',fill=(152,178,193),font=font)
    canvas.save(root/('page-%02d.png'%num))
for j in range(0,len(entries),25):sheet(entries[j:j+25],1+j//25)
print('GPU inspection',len(entries),'frames,',len(photos),'distinct,',len(border),'touch the border',border[:30])
if len(photos)!=len(entries):
    raise SystemExit('Duplicate frames '+str([v for v in photos.values() if len(v)>1]))
