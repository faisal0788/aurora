"""Compare event-driven captures, excluding the sidebar and status strip."""
from pathlib import Path
import re, sys
import numpy as np
from PIL import Image

root=Path(sys.argv[1])
script=Path(sys.argv[2])
log=(root/'log').read_text(errors='replace')
sale=script.name=='sale'
from visibility import check_visibility
for frame in ('start','base'):
    if (root/(frame+'.bmp')).exists():
        check_visibility(root,frame)
def require(ok, reason):
    if not ok: raise SystemExit(reason)
def pair(name):
    for suffix in ('-native', ''):
        with Image.open(root/(name+suffix+'.bmp')) as im:
            if not suffix: require(im.width>=1920,'Low resolution')
            else: require(im.size==(1280,720),'Unexpected host mode')
            yield np.array(im.convert('RGB').resize((1280,720), Image.Resampling.BOX),dtype=np.int16)[:688,:1112]
for cmd in script.read_text().splitlines():
    name=cmd.split()[2]
    if name.startswith('!'):
        for suffix in ('-native.bmp','.bmp'):
            require((root/(name.lstrip('!+')+suffix)).stat().st_size>1000,'Missing image')
match=re.search(r'^\[stage\] \d+ \w+ \w*CNST m18 .*? at (\d+) (\d+) box',log,re.M)
require(match,'No native construction')
x,y=map(int,match.groups())
def yard(buf): return buf[max(0,y-60):y+105,max(0,x-100):x+100]
before=None
for name in ('fold','pad','roof','base',*(['sell','sold'] if sale else [])):
    now=np.stack([yard(a) for a in pair(name)])
    if before is not None:
        change=(np.abs(now-before).max(3)>28).sum((1,2))
        print(name,'changed native, 3D samples',*change)
        require(change.min()>200, 'Missing stage change in '+name)
    before=now
require('mission 18 amount' in log, 'Missing 3D deployment')
if sale:
    require('mission 19 amount' in log,'Missing sale')
    require('role 2 radius' not in log,'Unexpected building death on sale')
    require(not re.search(r'^\[wreckage\] \w+ role 2 ',log,re.M),'Sale left building rubble')
    print('Sale completed with no false destruction event for the yard.')
else:
    for pattern in (r'\[cue\] \d+ projectile ',r'\[cue\] \d+ \S+ 1 at',r'\[cue\] \d+ \S+ 2 at',
                    r'\[cue\] \d+ \S+ 3 at',r'\[stage\] \d+ \w+ E1 m\d+ anim4 ',r'\[destruction\] \d+ \w+ role 2 radius'):
        require(re.search(pattern,log), 'Missing event '+pattern)
    deaths = set(re.findall(r'^\[destruction\] \d+ (\w+) role (\d) ', log, re.M))
    debris = re.findall(r'^\[wreckage\] (\w+) role (\d) ', log, re.M)
    require(any(role == '2' for _, role in debris), 'Missing structure rubble')
    require(set(debris) <= deaths, 'Debris without a matching death')
    require(all(role in ('0', '2') for _, role in debris), 'Unexpected debris type')
    # A visible actor still belongs to the previous present even when
    # the game has already advanced to its death in the next tick.
    pending=set()
    bursts=0
    for line in log.splitlines():
        if line.startswith('[destruction] '):
            pending.add(line.split()[2])
        elif pending and line.startswith('[presented] '):
            ids={v.partition('.')[2] for v in line.split()[4:]}
            require(not pending.intersection(ids),'Burst over a still-visible actor')
            bursts+=len(pending)
            pending.clear()
    require(not pending and bursts>=2,'Missing confirmed unit loss')
    print('Confirmed losses checked against visible actors',bursts)
    # At the exact moment of loss some native bursts are nearly white.
    # Require an aligned flash at that instant as well as amber fragments
    # at the later, developed explosion. Disregard irrelevant dark pixels.
    def hot(a):
        r,g,b=yard(a).transpose(2,0,1)
        return (r>244)&(g>175)&(b<=g+10)&((g>222)|(r-b>135))
    native,display=map(hot,pair('loss'))
    shared=int((native&display).sum())
    print('first loss bright samples',shared,'of',native.sum())
    require(shared>=24 and shared>=.20*native.sum(),'First flash not aligned')
    for name in ('fire','destruction','aftermath'):
        def bright(a):
            r,g,b=yard(a).transpose(2,0,1)
            return (r>240)&(r-b>145)&(g>90)
        native,display=map(bright,pair(name))
        count=int((native&display).sum())
        print(name,'coincident luminous samples',count,'of',native.sum())
        require(count>=12 and count>=.13*native.sum(),'Missing highlights in '+name)
