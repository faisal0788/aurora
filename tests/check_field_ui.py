"""Validate the final UI pixels and the miner's trip from a normal skirmish."""
from pathlib import Path
import sys
from PIL import Image
import numpy as np

root=Path(sys.argv[1])
meters={}
presented={}
frames={}
cargo={}
trucks=set()
origins=set()
previous=expected=None
drift=[]
following=False
lines=(root/'log').read_text(errors='replace').splitlines()
if '[test] PASSED' not in lines:raise SystemExit('Match ended early')
for line in lines:
    row=line.split()
    if not row:continue
    if row[0]=='[health]':
        meters[row[1]]=list(map(int,row[2:8]))+[float(row[8])]
    if row[0]=='[view-sync]':
        # A followed miner may leave the host's viewport. Only accept
        # an explicit old -> new rebase, never spontaneous camera drift.
        expected=(tuple(map(int,row[1:3])),tuple(map(int,row[4:6])))
    if row[0]=='[presented]':
        # A missing bar in this frame must not inherit a prior frame's coordinates.
        presented,meters=meters,{}
        origin=tuple(map(int,row[2:4]))
        if previous is not None and origin!=previous:
            if following and expected!=(previous,origin):drift.append((previous,origin))
            expected=None
        previous=origin
        if following:origins.add(origin)
    if row[0]=='[cargo]':
        following=True
        trucks.add(row[2])
        cargo[row[1]]=tuple(map(float,row[3:6]))
    if row[0]=='[test]' and len(row)>2 and row[2].startswith('!'):
        frames[row[2][1:]]=presented

def require(condition,why):
    if not condition:raise SystemExit(why)

def image(name):
    with Image.open(root/(name+'.bmp')) as im:return np.asarray(im.convert('RGB'),dtype=np.int16)

def meter(a,name,obj,detailed):
    require(obj in frames[name],f'{name} missing {obj}')
    active,x,y,w,h,filled,hp=frames[name][obj]
    require(active==detailed and 0<x<x+w<a.shape[1]*.87 and 0<y<y+h<a.shape[0]*.96,
            f'{name} {obj} invalid mode or location')
    require(abs(filled-hp*w)<=1,f'{name} {obj} health and length differ')
    strip=a[y:y+h,x:x+filled]
    # Count the level band on the actual scanlines. Must tolerate tick marks.
    green=(strip[:,:,1]>145)&(strip[:,:,1]-strip[:,:,0]>68)&(strip[:,:,1]-strip[:,:,2]>29)
    require((green.mean(axis=1)>.66).mean()>.65,f'{name} {obj} horizontal meter not visible')
    print(name,obj,w,h,'detailed' if detailed else 'compact')

require(len(trucks)==1 and origins and not drift,f'Unexpected trucks {trucks} or camera drift {origins}')
truck=trucks.pop()
yard,power,refinery,capacity={
    'CMIN':('GACNST','GAPOWR','GAREFN',20),
    'HARV':('NACNST','NAPOWR','NAREFN',40),
}[truck]
for name in ('yard0','hover','selected','turn','back'):
    a=image(name)
    require(a.shape[1]>=1920,'Missing high-resolution presentation')
    meter(a,name,yard,int(name!='back'))
    if name in ('hover','selected','turn','back'):
        for obj in (power,refinery):meter(a,name,obj,0)
loads=[cargo[name][0] for name in ('cargo-0','cargo-30','cargo-70','cargo-100','cargo-00')]
require(loads[0]==loads[-1]==0 and 0<loads[1]<loads[2]<loads[3]==1,'Incomplete real mining cycle')
for name,(amount,fill,cap) in cargo.items():
    require(cap==capacity and 0<=fill<=amount and amount-fill<.15,f'{name} bed out of sync')
    a=image(name)
    meter(a,name,truck,0)
    k=a.shape[1]/1280
    # Check both the on-map gauge and the sidebar against actual storage.
    _,mx,my,mw,mh,_,_=frames[name][truck]
    gap=int(k+.5)
    bed=a[my+mh+gap:my+mh+gap*3,mx:mx+mw]
    gold=np.abs(bed-[255,196,77]).max(axis=2)<12
    require(abs(gold.mean()-amount)<.04,f'{name} incorrect world load')
    x=round((1112+29)*k)
    y=round((720-190+110)*k)
    band=a[y:y+round(2*k),x:x+round(110*k)]
    yellow=np.abs(band-[255,196,77]).max(axis=2)<12
    require(abs(yellow.mean(axis=1).max()-amount)<.04,f'{name} incorrect sidebar load')
print('Storage and cargo display',loads)
