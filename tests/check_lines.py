"""Check the actual presented order, embedded flash, cursor and falling poses."""
import sys
import re
import numpy as np
from pathlib import Path
from PIL import Image

folder=Path(sys.argv[1])
text=(folder/'log').read_text(errors='replace')
def pair(name):
    with Image.open(folder/(name+'-native.bmp')) as ref,Image.open(folder/(name+'.bmp')) as actual:
        a=np.asarray(ref.convert('RGB'))[:688,:1112]
        y,x=np.indices(a.shape[:2])
        b=np.asarray(actual.convert('RGB'))[((y+.5)*actual.height/ref.height).astype(int),
                ((x+.5)*actual.width/ref.width).astype(int)]
        return a,b
def red(a):
    r,g,b=a.transpose(2,0,1)
    return (r>120)&(g<30)&(b<30)
def yellow(a):
    r,g,b=a.transpose(2,0,1)
    return (r>243)&(g>=180)&(b<12)
def green(a):
    r,g,b=a.transpose(2,0,1)
    return (g>125)&(r<40)&(b<40)
def aligned(name,mask,minimum,cutoff):
    native,shown=map(mask,pair(name))
    matched=int((native&shown).sum())
    print(name,mask.__name__,matched,'of',native.sum())
    if native.sum()<minimum or matched<cutoff*native.sum():
        raise SystemExit('Missing visible cue in '+name)
if 'pickYard' in (folder/'steps').read_text() and '!+shots' in (folder/'steps').read_text():
    # The 3D cursor stays at the physical pointer. The game's 2D cursor
    # sits at the remapped contact point. Its red animated blades are not
    # order lines. Check line coverage away from both hotspots, then verify
    # the actual cursor independently at the physical pointer.
    click=re.search(r'^\[orbit-click\] \w+ at (\d+),(\d+) move 10 ',text,re.M)
    sent=re.search(r'^\[sent\] (\d+),(\d+)',text[click.end():],re.M)
    gx,gy=map(int,sent.groups())
    with Image.open(folder/'shots.bmp') as im:
        px,py=round(int(click[1])*1280/im.width),round(int(click[2])*720/im.height)
    for name in ('shots','battle'):
        a,b=pair(name)
        source,shown=red(a),red(b)
        for x,y in ((gx,gy),(px,py)):
            source[y-18:y+19,x-18:x+19]=False
        overlap=(source&shown).sum()
        print(name,'order line pixels',overlap,'of',source.sum())
        if source.sum()<450 or overlap<.91*source.sum():
            raise SystemExit('Missing order lines in '+name)
        # The HD attack cursor replaces the native green brackets with
        # a coral ring and four axis marks. Sample the full resolution
        # output around the actual click, independently of the native cursor.
        x,y=map(int,click.groups())
        with Image.open(folder/(name+'.bmp')) as im:
            k=min(2.1,im.width/1280)
            r=round(15*k)
            patch=np.asarray(im.crop((x-r,y-r,x+r+1,y+r+1)).convert('RGB'),dtype=int)
        yy,xx=(np.indices(patch.shape[:2])-r+.5)/k
        coral=(np.abs(patch-[255,102,76])<16).all(axis=2)
        ring=coral&(np.abs(np.hypot(xx,yy)-9)<1.6)
        for a1 in (-1,1):
            for a2 in (-1,1):
                if (ring&(xx*a1>1)&(yy*a2>1)).sum()<5*k*k:
                    raise SystemExit('Missing attack cursor arc at click in '+name)
            for u,v in ((xx,yy),(yy,xx)):
                if (coral&(u*a1>10)&(np.abs(v)<1.5)).sum()<1.4*k*k:
                    raise SystemExit('Missing attack cursor tick at click in '+name)
        print(name,'HD attack cursor centered at',x,y)
    flashes=yellow(pair('shots')[0]).sum()
    if flashes>10: aligned('shots',yellow,10,.63)
    else: print('No distinct first flash in this native frame')
    if red(pair('aim')[1]).sum()>320:
        raise SystemExit('Unexpected line before the command')
    # Isolate the game cursor at the scripted yard hover point. Tree
    # colours and unrelated health bars are outside this control.
    x,y=map(int,re.search(r'^\[stage\] \d+ \w+ \w*CNST m18 .*? at (\d+) (\d+) box',text,re.M).groups())
    def ring(a): return green(a)[y+5:y+55,x-23:x+23]
    if ring(pair('destruction')[0]).sum()>50: aligned('destruction',ring,45,.90)
falls=re.findall(r'^\[fall\] (\d+) \w+ (\d+) ([.\d]+)',text,re.M)
if not any(float(v)>.84 for t,seq,v in falls):
    raise SystemExit('No fully falling infantry pose')
print('Visible infantry death sequences',sorted(set(s for t,s,v in falls)))
