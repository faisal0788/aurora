"""Same-frame color check for the eastern start on the first skirmish map."""
import re
from pathlib import Path
import sys
import numpy as np
from PIL import Image
root=Path(sys.argv[1])
log=(root/'log').read_text(errors='replace')
origins=re.findall(r'\[presented\] \d+ (-?\d+) (-?\d+)',log.split('!init')[0])
if not origins or origins[-1]!=('1124','1289'):
    raise SystemExit('Requires the eastern start centered with H')
def gold(suffix):
    with Image.open(root/('init'+suffix+'.bmp')) as src:
        rgb=src.convert('RGB').resize((1280,720),Image.Resampling.BOX)
        r,g,b=np.asarray(rgb,dtype=np.float32).transpose(2,0,1)
        return (r>96)&(g>.53*r)&(g<r*1.09)&(b<.58*g)&(r>1.85*b)
native,shown=gold('-native'),gold('')
v,u=np.mgrid[-15:16,-30:31]
inside=np.abs(u)+np.abs(v)*2<29
missing=[]
for i,j in [(61,31),(62,31),(63,31),(64,31),(66,31),(60,32),(61,32),(62,32)]:
    x=(i-j)*30+556-1124
    y=(i+j+1)*15-30+344-1289
    a,b=[int((img[y+v,x+u]&inside).sum()) for img in (native,shown)]
    print('Cell',i,j,'native and 3D gold pixels',a,b)
    if a>=10 and b<max(6,.15*a):missing.append((i,j))
if missing: raise SystemExit('Missing gold highlights in '+str(missing))
