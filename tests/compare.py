"""Check the two buffers from each present, at the actual output resolution."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
def pair(name):
    def read(suffix):
        with Image.open(root / (name + suffix + '.bmp')) as image:
            return np.array(image.convert('RGB'), dtype=np.int16)
    native, display = read('-native'), read('')
    y, x = np.indices(native.shape[:2])
    y = ((y + .5)*display.shape[0]/native.shape[0]).astype(int)
    x = ((x + .5)*display.shape[1]/native.shape[1]).astype(int)
    return native, display[y,x]

native, actual = pair('original')
# RGB565 is expanded to 8888 and scaled by the host. Allow interpolation.
error = np.abs(native - actual).mean()
if error > 8:
    raise SystemExit(f'Original view failed, mean absolute channel error {error:.2f}')
print(f'Original view mean absolute channel error {error:.2f}/255')

# Compare the spatial support of each native overlay, so a few green
# cursor pixels cannot masquerade as a health bar.
for name in ('mcv', 'base', 'group'):
    native, actual = [a[:688,:1112] for a in pair(name)]
    green = (native[:,:,1]>179)&(native[:,:,0]<40)&(native[:,:,2]<45)
    if name=='base':
        # The building meter now runs horizontally above the 3D roof.
        # Test several full-width rows near the original selection instead
        # of requiring the retired diagonal sprite at its old coordinates.
        rows,cols=np.where(green)
        if len(rows)<100:raise SystemExit('No native yard selection')
        cx,cy=int(np.median(cols)),int(np.median(rows))
        r,g,b=actual[max(cy-121,0):cy+60,max(cx-115,0):cx+115].transpose(2,0,1)
        bar=(g>182)&(g-r>100)&(g-b>48)&(b>105)
        if np.count_nonzero(bar.sum(axis=1)>54)<2:
            raise SystemExit('Missing horizontal yard health meter')
        print('Horizontal yard health meter',bar.sum(),'pixels')
        continue
    # The 3D selection uses raised mint meters, with a segmented full
    # bar for a single MCV and thinner bars across a formation. Correlate
    # horizontal strips with native positions. Reject isolated cursor ink.
    rows,cols=np.where(green)
    if len(rows)<(20 if name=='mcv' else 55):
        raise SystemExit(f'{name} missing native selection')
    r,g,b=actual.transpose(2,0,1)
    bar=(g>155)&(g-r>78)&(g-b>42)&(b>96)
    if name=='mcv':
        cx,cy=int(np.median(cols)),int(np.median(rows))
        roi=bar[max(cy-85,0):cy+2,max(cx-65,0):cx+65]
        if np.count_nonzero(roi.sum(axis=1)>=35)<3:
            raise SystemExit('Detailed MCV meter missing above native unit')
    else:
        # Each separate meter must have native selection ink directly
        # underneath and a second lit row. Ignore short pointer ticks.
        meters=[]
        for y in np.where(bar.sum(axis=1)>=14)[0]:
            if y+1>=len(bar):continue
            edge=np.flatnonzero(np.diff(np.r_[0,bar[y]&bar[y+1],0]))
            for x,end in edge.reshape(-1,2):
                if end-x<14:continue
                mid=(x+end)//2
                if not np.any((abs(cols-mid)<32)&(rows>=y-12)&(rows<y+86)):continue
                if not any(abs(mid-a)<7 and abs(y-b)<6 for a,b in meters):
                    meters.append((mid,y))
        if len(meters)<3:
            raise SystemExit(f'Group has only {len(meters)} raised meters')
        print('Group health meters',len(meters))
    print(name,'raised health bars verified')

for name in ('init','blocked'):
    native,actual=[a[:688,:1112] for a in pair(name)]
    frame=(native==[164,210,255]).all(axis=2)
    if frame.sum()>50:
        # Find one consistent translation within the one-pixel rounding
        # tolerance of the host's 1.5x nearest-neighbor cursor hotspot.
        rows,cols=np.where(frame)
        common=max((np.abs(actual[(rows+y).clip(0,687),(cols+x).clip(0,1111)]-
                           native[rows,cols]).max(axis=1)<25).sum()
                   for x in (-1,0,1) for y in (-1,0,1))
        if common<.65*frame.sum():
            raise SystemExit(f'{name} native tooltip missing')
        print(f'{name} tooltip samples {common}/{frame.sum()}')

from visibility import check_visibility
for name in ('init','base'):
    check_visibility(root,name)

mixed = 0
blocked = legal = 0
for name in ('blocked','east','west','far','inside-east','inside-west'):
    native, actual = [a[:688,:1112] for a in pair(name)]
    tested = 0
    for channel, rgb in enumerate(((238,0,0),(0,198,0))):
        footprint = (native == rgb).all(axis=2)
        if footprint.sum()<250:
            continue
        tested += 1
        ink = actual[footprint]
        fraction = (np.abs(ink-rgb).max(axis=1)<25).mean()
        if fraction < .86:
            raise SystemExit(f'{name} footprint has only {fraction:.0%} matching tint')
        if channel: legal += 1
        else: blocked += 1
        print(f'{name} {("red","green")[channel]} footprint agrees on {fraction:.0%} of native ink')
    if tested==2: mixed += 1
    if not tested:
        raise SystemExit(f'{name} no native placement overlay')
if not mixed:
    raise SystemExit('No mixed footprint exercised')
if not blocked or not legal:
    raise SystemExit('Need both legal and blocked placement examples')

# Exercise the rotated state, and returning after moving the pointer in
# the original view. White or animated cursor ink must reappear near
# the physical position, independent of the rotated map coordinates.
for name in ('turned','turned-native-view','returned'):
    native,shown=pair(name)
    if name=='turned-native-view' and np.abs(native-shown).mean()>8:
        raise SystemExit('Original view depends on camera rotation')
    if name=='returned':
        before=(root/'steps').read_text().split('!returned')[0]
        pointer=next(line.split()[2] for line in reversed(before.splitlines())
                     if len(line.split())==3 and line.split()[2].startswith('~'))
        x,y=map(int,pointer[1:].split(','))
        with Image.open(root/(name+'.bmp')) as display:
            width,height=display.size
            crop=display.crop((x-30,y-30,x+31,y+31))
            pixels=np.array(crop.convert('RGB'),dtype=np.int16)
        u=round(x*native.shape[1]/width)
        v=round(y*native.shape[0]/height)
        patch=shown[v-6:v+17,u-6:u+15]
        # Mode 18 uses a mint diamond with a down arrow. Neither the
        # white pointer nor the original green ring is present in this
        # state. Check all four vertices and the center at display scale.
        scale=min(2.1,max(1,width/native.shape[1]))
        mint=np.max(np.abs(pixels-[0x77,0xf6,0xd0]),axis=2)<=6
        def stroke(dx,dy):
            xx,yy=round(30+scale*dx),round(30+scale*dy)
            return mint[yy-2:yy+3,xx-2:xx+3].any()
        if mint.sum()>=20 and all(stroke(*p) for p in ((-10,0),(10,0),(0,-6),(0,6),(0,0))):
            print('Move cursor centered at',x,y)
        elif np.count_nonzero(patch.min(axis=2)>160)<4 and np.count_nonzero(
                (patch[:,:,1]>180)&(patch[:,:,0]<70))<4:
            raise SystemExit('Pointer did not follow reference input')
