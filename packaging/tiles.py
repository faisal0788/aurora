"""Sample the user's isometric MIX tiles to local 4x4 RGB cells."""
import struct
import sys
from pathlib import Path
import ra2mix

def sample_grid():
    coords=[]
    for y in range(29):
        width=4*min(y+1,29-y)
        coords.extend((30-width//2+i,y) for i in range(width))
    taps=[]
    for row in range(4):
        for col in range(4):
            sx=30+round(30*(col-row)/4)
            sy=14+round(15*(col+row-3)/4)
            taps.append([i for i,(x,y) in enumerate(coords) if abs(x-sx)<=5 and abs(y-sy)<=2])
    return taps

TAPS=sample_grid()
# Preserve the original float32 palette and summation order across platforms.
float32=struct.Struct('<f')
def single(x):
    return float32.unpack(float32.pack(x))[0]

def mean(indices, palette):
    r=g=b=0
    for key in indices:
        x,y,z=palette[key]
        r,g,b=single(r+x),single(g+y),single(b+z)
    return bytes(min(255,max(1,int(single(value/len(indices))))) for value in (r,g,b))

def tile(data,palette):
    if len(data)<16: return
    bx,by,cx,cy=struct.unpack_from('<4i',data)
    if cx!=60 or cy!=30 or not 0<bx*by<=400: return
    cells=[]
    for i in range(bx*by):
        offset=struct.unpack_from('<i',data,16+4*i)[0]
        pixels=data[offset+52:offset+952]
        if offset<=0 or len(pixels)!=900 or pixels.count(0)>450:
            cells.append(bytes(48))
            continue
        cell=bytearray()
        default=None
        for tap in TAPS:
            ids=[pixels[j] for j in tap if pixels[j]]
            if len(ids)>=4:
                cell.extend(mean(ids,palette))
            else:
                if default is None: default=mean(pixels.replace(b'\0',b''),palette)
                cell.extend(default)
        cells.append(cell)
    return cells

def generate(folder, destination):
    top={}
    for name in ('ra2.mix','ra2md.mix'):
        top.update(ra2mix.read(str(folder/name)))
    palettes={}
    for name in ('cache.mix','cachemd.mix'):
        for key,data in ra2mix.read(mix_data=top[name]).items():
            if key.startswith('iso') and key.endswith('.pal'):
                colors=[single(x*255/63) for x in data]
                palettes[key[3:6]]=list(zip(*[iter(colors)]*3))
    images={}
    for name,archive in top.items():
        if not name.endswith('.mix'): continue
        try: files=ra2mix.read(mix_data=archive)
        except Exception: continue  # Some archives are not terrain containers.
        for key,data in files.items():
            if len(key)<5 or key[-4]!='.' or key[-3:] not in palettes: continue
            result=tile(data,palettes[key[-3:]])
            if result: images[key]=result
    if not images: raise RuntimeError('No terrain tiles in the selected game archives')
    with destination.open('wb') as out:
        out.write(struct.pack('<I',len(images)))
        for name,cells in sorted(images.items()):
            out.write(struct.pack('<16sI',name.encode(),len(cells)))
            out.write(b''.join(cells))
    print(len(images),'terrain tiles')

if __name__=='__main__':
    generate(Path(sys.argv[1]),Path(sys.argv[2]))
