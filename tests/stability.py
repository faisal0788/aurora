"""Verify that the same host objects survive redraws at constant world size."""
from pathlib import Path
import sys
from collections import defaultdict
from PIL import Image

root=Path(sys.argv[1])
actors=defaultdict(lambda:defaultdict(list))
presented=[]
native={}
views=[]
tick=0
def require(ok,why):
    if not ok: raise SystemExit(why)
for line in (root/'log').read_text(errors='replace').splitlines():
    words=line.split()
    if not words:continue
    if words[0]=='[fit]':
        _,tick,obj,name,u,v,x,y,scale,height,dx,dy,mission,owned,hits,total=words
        actors[name][obj].append((int(tick),int(x),int(y),float(scale),float(height),
                                  int(dx),int(dy),int(mission),int(owned),int(hits)))
    elif words[0]=='[native-miner]':
        native[int(words[1]),words[2]]=tuple(map(int,words[3:]))
    elif words[0]=='[draws]':
        tick=int(words[2])
    elif words[0]=='[presented]':
        views.append((tick,int(words[2]),int(words[3])))
        presented.append(set(q.split('.')[1] for q in words[4:] if '.' in q))
require(len(presented)>120,'Not enough real presentations')
for name in ('GACNST','GAPOWR','GAREFN','CMIN'):
    candidates=actors[name]
    require(candidates,'The host did not show '+name)
    obj=max(candidates,key=lambda k:len(candidates[k]))
    rows=candidates[obj]
    scales={(row[3],row[4]) for row in rows}
    positions={(row[1],row[2]) for row in rows}
    spans={(row[5],row[6]) for row in rows}
    visible=[i for i,frame in enumerate(presented) if obj in frame]
    require(len(visible)>12,'Too few visible frames for '+name)
    gaps=visible[-1]-visible[0]+1-len(visible)
    print(name,'presentations',len(visible),'between-frame gaps',gaps,'host extents',
          len(spans),'scales',sorted(scales)[:5],'world positions',len(positions))
    require(len(scales)==1,'Changing scale for '+name)
    if name!='CMIN':
        require(len(positions)==1,'Moving foundation for '+name)
        require(not gaps and visible[-1]==len(presented)-1,'Missing frame for '+name)
        require(any(row[8] for row in rows),'Owned building status unavailable for '+name)
        require(any(row[7] not in (18,19) for row in rows),'Did not finish construction of '+name)
        require(len(spans)>1,'No partial redraw or build progression '+name)
    else:
        require(len(spans)>1,'Miner never changed pose')
        require(len(positions)>2,'Miner never moved')
        # The western route takes the miner past the top of the view.
        # A missing draw inside the viewport still fails. No assumption
        # about a fixed harvesting interval or a teleport duration.
        offscreen=0
        for i in range(visible[0],visible[-1]+1):
            if obj in presented[i]:continue
            t,left,top=views[i]
            require((t,obj) in native,'Missing independent native miner position')
            x,y,alive,onmap,limbo=native[t,obj]
            require(not alive or not onmap or limbo or
                    not (0<=x-left<1112 and 0<=y-top<688),
                    f'Miner disappeared in view at {t}, position {x-left},{y-top}')
            offscreen+=1
        print('Missing while on screen 0, confirmed off screen or inactive',offscreen)
for frame in ('base','turn','return','mine','mine2','mine3'):
    for suffix in ('','-native'):
        with Image.open(root/(frame+suffix+'.bmp')) as image:
            require(image.width>=(1280 if suffix else 1920),'Low-resolution capture')
            image.verify()
print('Stable size and placement across',len(presented),'presentations')
