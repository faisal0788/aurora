"""Reject frame-dependent black cutouts in real, unfiltered GL captures."""
from pathlib import Path
import sys
import re
from PIL import Image
import numpy as np

def read(root, name):
    with Image.open(root/(name+'.bmp')) as im:
        return np.asarray(im.convert('RGB').resize((1280,720),Image.Resampling.BOX),dtype=np.int16)[:688,:1112]

def average(x, radius):
    # A padded integral image keeps box counts independent of kernel size.
    f=np.pad(x,radius).cumsum(1).cumsum(0)
    f=np.pad(f,((1,0),(1,0)))
    k=radius*2+1
    return (f[k:,k:]-f[:-k,k:]-f[k:,:-k]+f[:-k,:-k])/(k*k)

def inspect(root):
    native=read(root,'init-native').max(2)
    shown=read(root,'init')
    light=shown.max(2)
    edge=average(native<14,21)
    # Count thin strokes of native dark ink surrounded by lit 3D terrain.
    # An ordered mask edge does not produce closely opposed lit pixels.
    narrow=(light<10)&(native<25)&(edge>.08)&(edge<.87)
    narrow&=average((shown==[164,210,255]).all(2),9)<.007
    # Exclude the actual selection cursor over the scripted soldier. Its
    # animated dark outline is legitimate native ink on top of the field.
    anchor=re.search(r' at (\d+),(\d+) move 6 ', (root/'log').read_text(errors='ignore'))
    if anchor:
        u,v=(round(int(n)/1.5) for n in anchor.groups())
        narrow[max(0,v-24):v+26,max(0,u-24):u+26]=False
    across=np.zeros_like(narrow)
    for axis in (0,1):
        across|=(np.roll(light,3,axis)>37)&(np.roll(light,-3,axis)>37)
    across[:3]=across[-3:]=False
    across[:,:3]=across[:,-3:]=False
    streaks=int((narrow&across).sum())

    # The active cursor moves between these frames. Mask out the native
    # tooltip proper, then look for a second displaced blackout on the yard.
    turned=read(root,'turned')
    returned=read(root,'returned')
    changed=(turned.max(2)<11)&(returned.max(2)>52)
    y,x=np.where(np.abs(turned-[164,210,255]).max(2)<19)
    if len(x)<120:
        raise SystemExit('Rotated tooltip was not captured')
    changed[max(0,y.min()-2):y.max()+3,max(0,x.min()-2):x.max()+3]=False
    changed[:60]=False
    changed[-30:]=False
    band=round(average(changed,42).max()*85**2)
    print('Native dark strokes inside lit terrain',streaks,'and displaced tooltip pixels',band)
    problems=[]
    if streaks>20: problems.append('A: dark sprite holes')
    if band>120: problems.append('B: projected tooltip band')
    if problems:raise SystemExit(', '.join(problems))

if __name__=='__main__':inspect(Path(sys.argv[1]))
