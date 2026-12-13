"""Serial, CPU-only test of the actual builder > Blender > studio path."""
from pathlib import Path
from hashlib import sha256
import subprocess, sys, time, traceback, os
import numpy as np
from bridge import Asset, make_scene, save, open_scene, export, require
import bpy

civil=True
studio_binary='./austudio'
def cmd(*args):
    return subprocess.check_output([studio_binary,*map(str,args)],text=True)

def trial(name,studio,library=None,extend=False):
    tmp=Path('qa')
    src=tmp/'in.aumesh'
    blend=library/(name+'.blend') if library else tmp/'test.blend'
    if library and not extend:require(not blend.exists(),'Refusing to overwrite an artist file '+str(blend))
    out=tmp/'from_blender.aumesh'
    result=tmp/'reread.aumesh'
    cmd('dump',name,src)
    data=Asset.load(src)
    pose=None
    if 200<=data.slot<267:
        pose=tmp/'test.pose'
        cmd('poses',name,pose)
    if not (library and extend and blend.is_file()):
        make_scene(data,studio=studio,pose_path=pose)
        save(blend)
    sc=open_scene(blend)
    meshes=[o for o in sc.objects if o.get('aurora_mesh')]
    require(all(o.data.has_custom_normals for o in meshes),'No custom split normals')
    require(len(meshes)>=1,'No model objects')
    if 200<=data.slot<267:
        controls=[o for o in sc.objects if o.get('aurora_controller',0)>=40]
        require(len(controls)>=3,'Missing pose channels')
        sc.frame_set(1)
        start=[o.matrix_world.copy() for o in controls]
        sc.frame_set(38)
        require(any(np.max(np.abs(np.array(o.matrix_world)-np.array(base)))>.01
                    for o,base in zip(controls,start)),'Static character')
        sc.frame_set(145)
        require(all(np.max(np.abs(np.array(o.matrix_world)-np.array(base)))<.001
                    for o,base in zip(controls,start)),'Character loop opened')
    if data.slot>=300:
        require(all(not o.hide_render for o in meshes),'Unintentionally hidden facade')
        for ob in meshes:
            for mat in ob.data.materials:
                require('Studio paint' not in mat.name,'Unmapped architectural material')
        controls=[o for o in sc.objects if 65<=o.get('aurora_controller',0)<=73 and o.animation_data]
        if controls:
            sc.frame_set(1)
            start=[o.matrix_world.copy() for o in controls]
            sc.frame_set(27)
            require(any(np.max(np.abs(np.asarray(o.matrix_world)-np.asarray(base)))>.01
                        for o,base in zip(controls,start)),'Static detail')
            sc.frame_set(145)
            require(all(np.max(np.abs(np.asarray(o.matrix_world)-np.asarray(base)))<.001
                        for o,base in zip(controls,start)),'Architecture loop opened')
    if studio:
        require(sc.camera is not None and len([o for o in sc.objects if o.type=='LIGHT'])==3,'No studio')
        camera=sc.camera
        sc.frame_set(1)
        start=camera.matrix_world.copy()
        sc.frame_set(37)
        require((camera.matrix_world.translation-start.translation).length>.01,'Static orbit')
        sc.frame_set(145)
        require((camera.matrix_world.translation-start.translation).length<.001,'Orbit loop')
    returned=export(sc)
    returned.write(out)
    cmd('check',name,out,result)
    orig=src.read_bytes()
    if orig!=result.read_bytes():
        a=data.corners;b=returned.corners
        require(a.shape==b.shape,'Mesh count changed')
        err=[int(np.count_nonzero(x)) for x in (a.view('u4')!=b.view('u4')).T]
        raise ValueError(f'Nonidentical result {name}, per-channel mismatch {err}, max error {np.max(np.abs(a-b),axis=0)}')
    return len(data.corners)//3,len(meshes),len(np.unique(data.corners[:,6])),sha256(orig).hexdigest()

def main():
    ids=[line.split()[0] for line in cmd('list').splitlines()]
    args=sys.argv[1:]
    library=None
    extend=bool(args and args[0]=='--extend-library')
    if args and args[0] in ('--library','--extend-library'):
        library=Path(args[1])
        library.mkdir(exist_ok=True,parents=True)
        args=args[2:]
    if args: ids=args
    start=time.monotonic()
    failures=[]
    total=0
    with open('qa/roundtrip-civil.tsv' if civil else 'qa/roundtrip.tsv','w') as log:
        print('type','triangles','mesh_objects','materials','sha256',sep='\t',file=log)
        for i,name in enumerate(ids):
            try:
                info=trial(name,library is not None or name in ('APOC','E1','DLPH','SQD','ZEP','MTNK','YURIPR','DNOA'),library,extend)
                total+=info[0]
                print(name,*info,sep='\t',file=log,flush=True)
            except Exception as e:
                failures.append(name)
                print('ERROR',name,e,flush=True)
                traceback.print_exc()
            if (i+1)%20==0:print('Validated',i+1,'of',len(ids),flush=True)
    print(f'{len(ids)-len(failures)} of {len(ids)} exact round trips, {total} triangles, {time.monotonic()-start:.1f} s',flush=True)
    require(not failures,'Failed models '+', '.join(failures))

if __name__=='__main__':main()
