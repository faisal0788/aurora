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
    for name in ('shots','battle'):
        aligned(name,red,450,.91)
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
