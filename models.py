"""Bake original Aurora hard-surface meshes to the native VXL/HVA pairs.

Run with Python 3, NumPy, a C++17 compiler, and the installed game's normal
direction table. Optional --density 1 uses a coarser lattice for testing.
"""
from pathlib import Path
from struct import pack
import os, subprocess, argparse
import numpy as np
src = Path(__file__).resolve().parent
root = src/'models'
game = Path(os.environ.get('YR_NATIVE',Path.home()/'Games/yuri-api-test/native-api'))/'game'
normals = np.fromfile(game/'gamemd.exe',dtype='<f4',count=241*3,offset=0x446f78).reshape((-1,3))
assert np.allclose(np.linalg.norm(normals,axis=1),1,atol=.001), 'expected YR 1.001'
matrix = (1,0,0,0,0,1,0,0,0,0,1,0)
names=['gtnk','htnk','ltnk','mtnk','mcv','smcv','pcv','bfrt']
def blur(a, radii):
    for r in radii:
        for axis in range(3):
            a=(2*a+np.roll(a,r,axis)+np.roll(a,-r,axis))*.25
    return a

def encode(model,part,density,exe):
    data=subprocess.check_output([str(exe),str(model),str(part),str(density)])
    volume=np.frombuffer(data,'u1').reshape(96*density,48*density,48*density)
    name=names[model]+('tur' if part else '')
    ix=np.argwhere(volume)
    lo,hi=ix.min(0),ix.max(0)+1
    crop=tuple(slice(l,h) for l,h in zip(lo,hi))
    m=volume[crop]
    filled=m!=0
    # Keep an inner shell to close oblique sight lines. Narrow details remain solid.
    inside=filled.copy()
    for axis in range(3):
        for r in (1,2):
            for shift in (r,-r):
                sl=np.roll(filled,shift,axis)
                if shift>0:sl.swapaxes(axis,0)[:r]=False
                else:sl.swapaxes(axis,0)[-r:]=False
                inside &= sl
    surface = filled & ~inside
    mat=m[surface]
    # Crevice shadow, edge wear and rough camouflage are baked in object space.
    occ=np.pad(filled.astype('f'),12)
    soft=blur(occ,[1,1,1])
    visible=np.pad(surface,12)
    dirs=-np.stack([a[visible] for a in np.gradient(soft)],axis=-1)
    # Bend the steepest native specular normals toward the sky. The
    # classic lighting model otherwise blows out a complete vertical wall.
    dirs/=np.maximum(np.linalg.norm(dirs,axis=1,keepdims=True),.0001)
    vertical=dirs[:,2].copy()
    dirs[:,2]=2.7+vertical.clip(0,1)
    norm=np.zeros_like(m)
    norm[surface]=np.concatenate([(d@normals.T).argmax(axis=1) for d in np.array_split(dirs,10)])
    wide=blur(soft,[2,3,4])[visible]
    cavity=wide-.48*soft[visible]-.27
    x,y,z=(np.argwhere(surface)+lo).T/density-np.array([48,24,2])[:,None]
    rng=np.random.default_rng(model*7+part)
    sin=np.sin
    pattern=sin(x*.42+z*.29+sin(y*.86))+sin(y*.52+x*.33)+.45*sin(z*1.32-x*.7)+.22*sin(y*3.14+z*1.7)
    bases=[48,71,90,115,48,71,90,49]
    base=bases[model]
    metal=np.array([0,base,base-2,55,46,59,56,53,47,61,19,38,92,36,200,184,116,45,136,193,base+2,119])
    col=metal[mat].astype(float)
    if model in (0,4,7):
        col=np.where(mat==2,86,col)
        col=np.where((mat==1)&(pattern<-.55),70,col)
    paint=np.isin(mat,[1,2,3,20])
    shift=4.4*cavity+np.clip(cavity*4,-1.3,2.0)
    shift+=rng.normal(0,.53,len(x))+.43*sin(x*1.1+z*.6+y*.32)
    shift += paint*(2.9-3.35*vertical.clip(0,1))
    shift+=paint*(3.6*(pattern>.72)-2.4*(pattern<-.85))
    shift+=np.clip((6.7-z)*.36,0,1.65)
    shift+=((part==0) & (model<4) & (z>9) & (x*x+y*y<139))*2.9
    ramp=(col.astype(int)//16)*16
    lo_color=np.where((ramp==32)|(ramp==48),32,ramp)
    hi_color=np.where(lo_color==32,62,ramp+15)
    col=np.clip(np.rint(col+shift),lo_color,hi_color)
    col=np.where(np.isin(mat,[13,14,15,19]),metal[mat],col)
    # A few polished high points catch the light on moving belts and panel edges.
    wear=(cavity<-.108)&(rng.random(len(x))<.076)&np.isin(mat,[1,2,3,6,7])
    col[wear]=np.minimum(col[wear],46)
    a=np.zeros_like(m)
    a[surface]=col.astype('u1')
    nx,ny,nz=a.shape
    offsets,ends,spans=[],[],bytearray()
    for y in range(ny):
        for x in range(nx):
            z=0
            if not np.any(a[x,y]):
                offsets.append(-1); ends.append(-1); continue
            offsets.append(len(spans))
            while z<nz:
                start=z
                while z<nz and not a[x,y,z]:z+=1
                gap=z-start
                start=z
                while z<nz and a[x,y,z]:z+=1
                spans.extend((gap,z-start))
                for k in range(start,z):spans.extend((a[x,y,k],norm[x,y,k]))
                spans.append(z-start)
            ends.append(len(spans)-1)
    size=nx*ny*4
    body=np.array(offsets+ends,dtype='<i4').tobytes()+spans
    layer=b'Aurora'
    vxl=pack('<16s4I2B',b'Voxel Animation',1,1,1,len(body),16,31)+bytes(768)
    vxl+=pack('<16s3I',layer,0,1,0)+body
    origin=np.array([48.,24.,2.])
    vxl+=pack('<3I19f4B',0,size,2*size,1/12,*matrix,*(lo/density-origin),*(hi/density-origin),nx,ny,nz,4)
    hva=pack('<16sII16s12f',name.encode(),1,1,layer,*matrix)
    (root/(name+'.vxl')).write_bytes(vxl)
    (root/(name+'.hva')).write_bytes(hva)
    print(name,a.shape,int(surface.sum()),flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--density',type=int,choices=[1,2],default=2)
    args=p.parse_args()
    work=src/'work'
    work.mkdir(parents=True,exist_ok=True)
    exe=work/'solid'
    subprocess.run(['g++','-std=c++17','-O3',src/'studio/solid.cpp','-o',exe],check=True)
    root.mkdir(exist_ok=True)
    for i in range(8):
        encode(i,0,args.density,exe)
        if i<4:encode(i,1,args.density,exe)
