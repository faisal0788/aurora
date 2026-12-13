"""Verify both the GPU hit and the host's actual subsequent selection."""
from pathlib import Path
import re
import sys
from PIL import Image
import numpy as np

root=Path(sys.argv[1])
log=(root/'log').read_text(errors='replace')
def require(test,why):
    if not test: raise SystemExit(why)

def pairs():
    for line in (root/'steps').read_text().splitlines():
        name=line.split()[2]
        if not name.startswith('!'):continue
        for suffix in ('','-native'):
            with Image.open(root/(name[1:]+suffix+'.bmp')) as img:
                if suffix:require(img.size==(1280,720),'Unexpected source size')
                else: require(img.size in [(1920,1080),(3840,2160)],'Unexpected output size')
                if name=='!reference':
                    if not suffix: display=np.array(img.convert('RGB').resize((1280,720)),dtype=np.int16)
                    else: require(np.abs(display-np.asarray(img.convert('RGB'))).mean()<8,'Altered reference view')

def check_light(log):
    pattern=r'^\[pixels\] (\S+) (\w+) role (\d) open (\d+) lit (\d+) total (\d+) masked (\d+)'
    stats=re.findall(pattern,log,re.M)
    require(stats,'Missing coverage samples')
    for name,actor,role,opened,lit,size,masked in stats:
        if int(opened)==255 and int(size)>=500:
            require(int(lit)>.08*int(size) and int(masked)<.85*int(size),
                    f'{name} actor {actor} dark on explored terrain. Lit {lit}/{size}, masked {masked}')
    print('Checked projected lighting of',len(stats),'visible draws')

def clicks():
    pairs()
    check_light(log)
    cases=[('neutral',0),('infantry',9),('picked',0),('moved',1),('mcv',2),('selected-yard',10)]
    actions=re.split(r'^\[orbit-click\] ',log,flags=re.M)[1:]
    actions=[block for block in actions if ' move 3 ' not in block.splitlines()[0]]
    require(len(actions)==len(cases),'Missing input events')
    for (name,move),block in zip(cases,actions):
        ident=block.split()[0]
        require(f' move {move} ' in block.splitlines()[0],name+' wrong input')
        hit=re.search(r'^\[hit\] type (\d) actor (\w+) .* permitted (\d)',block,re.M)
        require(hit and hit[3]=='1',name+' missing or rejected click')
        if move==1:
            require(hit[1]=='1',name+' order missed ground')
            xy=re.findall(r'^\[tracking\] '+ident+r' ([-.\d]+) ([-.\d]+)',block,re.M)
            require(len(xy)>1 and np.linalg.norm(np.subtract(np.float32(xy[0]),np.float32(xy[-1])))>10,
                    'Selected vehicle did not move')
        else:
            require(hit[1]=='2' and hit[2]==ident,name+' GPU hit the wrong actor')
        selected=re.findall(r'^\[selected\] '+name+r' (\w+)',log,re.M)
        require(selected==[ident],f'{name} host selected {selected} instead of {ident}')
        print(name,ident,'confirmed')
    for probe,number in [('slope',2),('deck',2),('water-level',2),('overlap',6)]:
        require(log.count('[fixture] '+probe+' ')==number,probe+' fixture incomplete')
    print('GL geometry checks passed in both lenses')
if __name__=='__main__':clicks()
