"""Read or write Aurora full-precision triangle streams in Blender.

No executable content is taken from an asset. Blender file import disables scripts.
Every asset exported here must pass austudio check before use in the studio.
"""
import argparse
import struct
import re
import os
import sys
from dataclasses import dataclass
from pathlib import Path
from collections import defaultdict
import bpy
from mathutils import Matrix, Vector
import numpy as np
import au_surface as art

HEADER=struct.Struct('<8s32s6I')
MAGIC=b'AUMESH1\0'
ZERO=(0.,0.,0.)
PART_NAMES={0:'Primary shell',1:'Turning assembly',9:'Spin',10:'Vane',11:'Wheel',
    12:'Treads',20:'Hanging links',21:'Leg',23:'Aerial',24:'Crane',
    25:'Scanner',26:'Propeller',27:'Tail rotor',28:'Lift rotor',30:'Disc ring'}
PART_NAMES.update(dict(enumerate(('Pad','Plinth','Walls','Roof','Fittings','Crane',
    'Pennant','Cooling fan','Dish','Pump beam','Halo','Turning mount','Floating ornament','Roller'),60)))
PART_NAMES.update(dict(enumerate(('Flag','Rotor','Carousel','Rotor XZ','Clock hand',
    'Water','Swing','Signal','Flame'),80)))
ARCH_JOINTS=(*range(65,74),*range(80,89))
HUMAN=['Thigh L','Thigh R','Shin L','Shin R','Boot L','Boot R','Hips','Torso',
       'Head','Upper arm L','Upper arm R','Hand and forearm L','Hand and forearm R',
       'Carried item','Cloak','Braid','Accent','Deployment','Side deployment','Extra']
ANIMAL=['Foreleg L','Foreleg R','Hindleg L','Hindleg R','Front paw L','Front paw R',
        'Hind paw L','Body','Head','Hind paw R','Forefoot L','Forefoot R',
        'Lower leg L','Lower leg R','Tail','Jaw','Tail tip','Ear L','Ear R','Extra 3']
ANIMALS={'DOG','ADOG','YDOG','YADOG','COW','POLARB','ALL','CAML','DNOA','DNOB'}
def require(ok,reason):
    if not ok:
        raise ValueError(reason)

@dataclass
class Asset:
    name:str
    slot:int
    paint:int
    team:int
    mm:int
    ends:np.ndarray
    corners:np.ndarray

    def validate(self):
        require(re.fullmatch('[A-Za-z0-9_]{1,31}',self.name),'Bad model ID')
        require(0<=self.slot<65536 and 0<self.mm<100000,'Bad slot or display scale')
        c=self.corners
        require(c.ndim==2 and c.shape[1]==12 and 0<len(c)<=3000000 and not len(c)%3,'Bad mesh length')
        require(len(self.ends)<=1000000 and np.all(np.diff(self.ends.astype(np.int64))>=0)
                and np.all(self.ends<=len(c)) and np.all(self.ends%3==0),'Bad solid boundaries')
        require(np.isfinite(c).all(),'Non-finite mesh data')
        require(np.all((c[:,:3]>=-256)&(c[:,:3]<255.99)),'Packed position overflow')
        require(np.all((c[:,9:]>=-128)&(c[:,9:]<127.995)),'Packed pivot overflow')
        require(np.max(np.abs(np.linalg.norm(c[:,3:6],axis=1)-1.))<.008,'Non-unit corner normal')
        for k in (6,8):
            ids=c[:,k].reshape(-1,3)
            require(np.all(ids==ids[:,:1]) and np.all(ids==np.floor(ids)) and
                    np.min(ids)>=(1 if k==6 else 0) and np.max(ids)<=255,'Mixed or invalid face IDs')
        require(np.min(c[:,7])>=0 and np.max(c[:,7])<=1,'Bad edge mask')

    @classmethod
    def load(cls,path):
        with open(path,'rb') as f:
            magic,tag,slot,n,count,paint,team,mm=HEADER.unpack(f.read(HEADER.size))
            require(magic==MAGIC and b'\0' in tag,'Bad mesh header')
            require(0<n<=3000000 and count<=1000000 and os.fstat(f.fileno()).st_size==64+4*count+48*n,'Wrong file length')
            a=cls(tag.partition(b'\0')[0].decode('ascii'),slot,paint,team,mm,
                    np.fromfile(f,dtype='<u4',count=count),np.fromfile(f,dtype='<f4',count=n*12).reshape(n,12))
        a.validate()
        return a

    def write(self,path):
        self.validate()
        path=Path(path)
        work=path.with_suffix(path.suffix+'.partial')
        with open(work,'wb') as f:
            f.write(HEADER.pack(MAGIC,self.name.encode('ascii'),self.slot,len(self.corners),len(self.ends),
                                self.paint,self.team,self.mm))
            self.ends.astype('<u4').tofile(f)
            self.corners.astype('<f4').tofile(f)
        work.replace(path)

def label(name,part):
    if part>=40 and part<60:
        b=part-40
        if name in ANIMALS:return ANIMAL[b]
        if name=='DLPH':return {0:'Fin L',1:'Fin R',7:'Body',14:'Tail',16:'Flukes'}.get(b,'Fin')
        if name=='SQD':return 'Mantle' if b==7 else f'Arm {b+1 if b<6 else b-2:02d}'
        return HUMAN[b]
    return PART_NAMES.get(part,'Rigid attachment')

def grouping(asset,fi,part,center):
    """Presentation collections. Exact original solid and polygon indices live on faces."""
    x,y,z=center
    side='L' if y>0 else 'R'
    if asset.slot>=300:
        if part in ARCH_JOINTS:
            joint=tuple(map(float,asset.corners[fi*3,9:12]))
            return '05   Moving details',label(asset.name,part),joint
        if part in (60,61):return '01   Foundation',label(asset.name,part),ZERO
        if part==62:return '02   Structure','Walls',ZERO
        if part==63:return '03   Roof','Roof',ZERO
        if part==64:return '04   Details','Fittings',ZERO
        if asset.slot>=400 and part==0:
            dye=int(asset.corners[fi*3,6])
            if dye in (131,132,133,136,137,143,144,30,33,37):return '02   Facades','Walls and masonry',ZERO
            if dye in (134,135,141,142,31):return '03   Roof','Roof and flashing',ZERO
            if dye in (139,140,12,25,45):return '04   Details','Windows and lights',ZERO
            if dye in (145,146,147,26,27,28,29):return '01   Site','Landscaping',ZERO
            return '04   Details','Fittings and signs',ZERO
        return '02   Structure','Exterior',ZERO
    if 40<=part<60:
        if asset.name in ANIMALS or asset.name in ('DLPH','SQD'):
            return '02   Articulated body',label(asset.name,part),ZERO
        if part<=45:return '02   Lower body',label(asset.name,part),ZERO
        if part in (49,50,51,52,53):return '04   Arms and equipment',label(asset.name,part),ZERO
        if part>=57:return '05   Deployment',label(asset.name,part),ZERO
        return '03   Upper body',label(asset.name,part),ZERO
    joint=tuple(map(float,asset.corners[fi*3,9:12]))
    if part==11:
        return '03   Wheels',f'Wheel {side}    •    X {joint[0]:+.2f}',(joint[0],0.,joint[1])
    if part==12:
        return '04   Treads',f'Treads {side}',ZERO
    if part in (20,21,23,24,25,26,27,28,30):
        return '05   Moving details',f'{label(asset.name,part)} {side}',joint
    if part==1:
        if asset.name=='APOC':
            name='Forward forms '+side if x>12.2 else 'Side fittings '+side if abs(y)>8.2 else 'Upper fittings' if z>19.6 else 'Turntable'
        else:name='Turning assembly'
        return '02   Turning assembly',name,ZERO
    if part!=0:return '05   Moving details',label(asset.name,part),ZERO
    if asset.name!='APOC':return '01   Body','Primary shell',ZERO
    name='Main hull'
    if x>29.5 and z<8:name='Front plate'
    elif x < -16 and abs(y)<12.7:name='Rear housing'
    elif abs(y)>10.5:name='Side detail '+side
    elif z<6.8:name='Undercarriage'
    elif x>16 and z>8:name='Sloped hood'
    elif z>10:name='Deck fittings'
    return '01   Body',name,ZERO

def attribute(mesh,name,kind,domain,v):
    a=mesh.attributes.new(name=name,type=kind,domain=domain)
    field='vector' if kind=='FLOAT_VECTOR' else 'value'
    dtype=np.int32 if kind=='INT' else np.float32
    a.data.foreach_set(field,np.ascontiguousarray(v,dtype=dtype).reshape(-1))

def numbers(collection,field,dim=1,dtype=np.float32):
    a=np.empty(len(collection)*dim,dtype=dtype)
    collection.foreach_get(field,a)
    return a if dim==1 else a.reshape(-1,dim)

def attr(mesh,name,domain,dim=1,dtype=np.float32):
    a=mesh.attributes.get(name)
    require(a and a.domain==domain,'Missing '+name+' on '+mesh.name)
    return numbers(a.data,'vector' if dim==3 else 'value',dim,dtype)

def geometry(asset,faceids,sids,name,mats):
    tri=np.asarray(faceids,dtype=np.int32)
    v=asset.corners.reshape(-1,3,12)[tri].reshape(-1,12)
    solid=sids[tri]
    # Weld shared positions inside each original solid. Keep normals and pivot
    # values on loops, so hard creases and seams remain fully independent.
    key=np.column_stack((np.repeat(solid,3).astype(np.uint32),np.ascontiguousarray(v[:,:3]).view(np.uint32)))
    _,indices,remap=np.unique(key,axis=0,return_index=True,return_inverse=True)
    pts=v[indices,:3]
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(pts.tolist(),[],remap.reshape(-1,3).tolist(),shade_flat=False)
    mesh.update()
    require(len(mesh.polygons)==len(tri) and len(mesh.loops)==len(v),'Blender changed triangle count')
    require(np.array_equal(numbers(mesh.loops,'vertex_index',1,np.int32),remap.ravel()),'Unexpected loop winding')
    colors,assignment=np.unique(v[::3,6].astype(np.int32),return_inverse=True)
    for mat in colors:mesh.materials.append(mats[int(mat)])
    mesh.polygons.foreach_set('material_index',assignment.astype(np.int32).reshape(-1))
    attribute(mesh,'au_face','INT','FACE',tri)
    attribute(mesh,'au_solid','INT','FACE',solid)
    attribute(mesh,'au_part','INT','FACE',v[::3,8])
    attribute(mesh,'au_pivot','FLOAT_VECTOR','CORNER',v[:,9:12])
    attribute(mesh,'au_edge','FLOAT','CORNER',v[:,7])
    attribute(mesh,'au_normal','FLOAT_VECTOR','CORNER',v[:,3:6])
    # Blender internally packs split normals. Record the observed baseline,
    # not a duplicate mesh, to distinguish quantization from an artist edit.
    mesh.normals_split_custom_set(v[:,3:6].tolist())
    mesh.update()
    attribute(mesh,'au_blender_normal','FLOAT_VECTOR','CORNER',numbers(mesh.corner_normals,'vector',3))
    attribute(mesh,'au_bind_point','FLOAT_VECTOR','POINT',pts)
    mesh.update()
    return mesh

def animate(sc,asset,controls,path):
    """Bake the staged CPU rig into ordinary, independently editable Blender curves."""
    require(Path(path).stat().st_size==146*20*16*4,'Invalid animation size')
    matrices=np.fromfile(path,dtype='<f4').reshape(146,20,4,4).transpose(0,1,3,2)
    require(np.isfinite(matrices).all() and np.all(matrices[0]==np.eye(4)[None,:,:]),'Invalid bind pose')
    samples=[]
    for part,ob in controls.items():
        p=matrices[:,part-40]
        require(np.all(p[:,3,3]==1),'Inactive joint in animation')
        points=asset.corners[asset.corners[:,8]==part,:3]
        for mat in p[1::8]:
            samples.append(points@mat[:3,:3].T+mat[:3,3])
        ob.rotation_mode='QUATERNION'
        first=Matrix(p[1].tolist())
        rest_q=first.to_quaternion()
        for frame in [0,*range(1,146,2)]:
            mat=Matrix(p[frame].tolist())
            rot=mat.to_quaternion()
            pos=mat.to_translation()
            if frame>133:
                ease=(frame-133)/12.
                ease=ease*ease*(3-2*ease)
                pos=pos.lerp(first.to_translation(),ease)
                rot=rot.slerp(rest_q,ease)
            if frame and rot.dot(ob.rotation_quaternion)<0:rot.negate()
            ob.rotation_quaternion=rot
            ob.location=pos
            ob.keyframe_insert('rotation_quaternion',frame=frame)
            ob.keyframe_insert('location',frame=frame)
        for curve in ob.animation_data.action.fcurves:
            curve.keyframe_points[0].interpolation='CONSTANT'
    sc['aurora_clip']='Frame 0 bind, frames 1 to 144 idle and locomotion study'
    sc.frame_set(1)
    return np.concatenate(samples,axis=0)

def detail_motion(ctrl,part,pivot):
    """Key rigid scenic motions in the studio. Frame 0 stays at the original pivot."""
    if part in (66,71):return
    attr='location' if part==72 else 'rotation_euler'
    axis=1 if part in (69,73) else 2
    origin=ctrl.location[axis] if part==72 else 0.
    for frame in [0,*range(1,146,4)]:
        t=max(0,frame-1)*(2.*np.pi/144.)
        offset={65:.127*np.sin(t),67:3*t,68:.91*np.sin(t),69:-.19*np.sin(2*t),
                70:t,72:.48*np.sin(t),73:-np.sign(pivot[0])*2*t}[part]
        getattr(ctrl,attr)[axis]=origin+offset
        ctrl.keyframe_insert(attr,index=axis,frame=frame)
    for fc in ctrl.animation_data.action.fcurves:
        for key in fc.keyframe_points:key.interpolation='LINEAR'

def make_scene(asset,studio=True,pose_path=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    prefs=bpy.context.preferences
    prefs.filepaths.file_preview_type='NONE'
    prefs.filepaths.save_version=0
    sc=bpy.context.scene
    sc.name=asset.name+'    •    Aurora'
    sc.unit_settings.system='METRIC'
    sc.unit_settings.scale_length=asset.mm/1000
    sc.unit_settings.length_unit='METERS'
    sc['aurora_type']=asset.name
    sc['aurora_slot']=asset.slot
    sc['aurora_solid_count']=len(asset.ends)
    sc['aurora_paint']=asset.paint
    sc['aurora_team']=asset.team
    sc['aurora_mm']=asset.mm
    sc['aurora_format']='AUMESH1'
    sc['aurora_axes']='+X forward, +Y left, +Z up'
    sc['aurora_note']='Edit mesh faces or paint assignments. Export reads frame 0 and all marked model objects.'
    c=asset.corners
    count=len(c)//3
    solids=np.searchsorted(asset.ends,np.arange(count)*3,side='right')
    centers=np.zeros((len(asset.ends)+1,3),dtype=np.float64)
    np.add.at(centers,solids,c[:,:3].reshape(-1,3,3).mean(axis=1))
    centers/=np.maximum(1,np.bincount(solids,minlength=len(centers)))[:,None]
    groups=defaultdict(list)
    for i in range(count):
        part=int(c[3*i,8])
        coll,name,pivot=grouping(asset,i,part,centers[solids[i]])
        groups[(coll,name,part,pivot)].append(i)
    palette=art.pigments(asset)
    mats={int(i):art.material(int(i),palette,200<=asset.slot<267) for i in np.unique(c[:,6])}
    root=art.group('00   '+asset.name+'    •    Model',sc.collection)
    root.color_tag='COLOR_05'
    buckets={}
    parents={}
    controls={}
    for key,fids in sorted(groups.items()):
        title,name,part,pivot=key
        if title not in buckets:
            buckets[title]=art.group(title,root)
            buckets[title].color_tag='COLOR_0'+str(1+(len(buckets)%7))
        collection=buckets[title]
        objname=f'{part:02d}    {name}'
        mesh=geometry(asset,fids,solids,objname,mats)
        ob=art.obj(objname,collection,mesh)
        ob['aurora_mesh']=True
        ob['aurora_part']=part
        ob['aurora_label']=label(asset.name,part)
        if part==11:
            pivot=(pivot[0],float(np.mean([p.co.y for p in mesh.vertices])),pivot[2])
        if part in (1,11,20,21,23,24,25,26,27,28,30,*ARCH_JOINTS):
            parentkey=(part,pivot)
            if parentkey not in parents:
                ctrl=art.obj('Pivot    •    '+(label(asset.name,part) if part==1 else name),collection)
                ctrl.location=pivot
                ctrl.empty_display_size=.67
                ctrl['aurora_controller']=part
                ctrl['aurora_bind_pivot']=list(pivot)
                if 65<=part<=73:detail_motion(ctrl,part,pivot)
                parents[parentkey]=ctrl
            ob.parent=parents[parentkey]
            ob.matrix_parent_inverse=Matrix.Translation(-Vector(pivot))
        if 40<=part<(60 if asset.name in ANIMALS else 57) and pose_path is not None:
            ctrl=art.obj('Pose    •    '+name,collection)
            ctrl.empty_display_size=.67
            ctrl['aurora_controller']=part
            ob.parent=ctrl
            controls[part]=ctrl
        if 57<=part<60 and asset.name not in ANIMALS:
            ob.hide_render=True
            ob.hide_set(True)
    shown=c[:,:3] if asset.name in ANIMALS else c[(c[:,8]<57)|(c[:,8]>=60),:3]
    if controls:
        shown=animate(sc,asset,controls,pose_path)
    if studio:
        art.settings(sc)
        art.stage(sc,shown)
    bpy.context.view_layer.update()
    return sc

def save(path):
    prefs=bpy.context.preferences
    prefs.filepaths.file_preview_type='NONE'
    prefs.filepaths.save_version=0
    result=bpy.ops.wm.save_as_mainfile(filepath=str(Path(path).resolve()),compress=True,check_existing=False)
    require('FINISHED' in result,'Could not write Blender file')

def open_scene(path):
    bpy.ops.wm.open_mainfile(filepath=str(Path(path).resolve()),load_ui=False,use_scripts=False)
    return bpy.context.scene

def transformed(v,transform):
    """Bake intentional object transforms, accounting for pivot metadata semantics."""
    if np.array_equal(transform,np.identity(4)):return
    linear=transform[:3,:3]
    shift=transform[:3,3]
    require(np.linalg.det(linear)>1.e-9,'Apply mirrored or singular transformations before exporting')
    v[:,:3]=v[:,:3]@linear.T+shift
    norm=v[:,3:6]@np.linalg.inv(linear)
    v[:,3:6]=norm/np.maximum(1e-12,np.linalg.norm(norm,axis=1)[:,None])
    for part in np.unique(v[:,8]):
        rows=v[:,8]==part
        anchor=v[rows,9:12].copy()
        if part in (11,12):
            require(np.allclose(linear,linear[0,0]*np.identity(3),rtol=1e-6,atol=1e-6),
                    'Wheel/track transforms must keep their direction and uniform scale')
            if part==11:anchor[:,:2]=anchor[:,:2]*linear[0,0]+shift[[0,2]]
            anchor[:,2]*=linear[0,0]
        elif part in (20,21,23,24,25,26,27,28,30,*ARCH_JOINTS):
            anchor=anchor@linear.T+shift
        v[rows,9:12]=anchor

def export_object(ob):
    require(not any(mod.show_render or mod.show_viewport for mod in ob.modifiers),
            'Apply modifiers first and inspect retained attributes on '+ob.name)
    require(ob.data.shape_keys is None,'Bake shape keys into the bind pose before export')
    mesh=ob.data
    mesh.calc_loop_triangles()
    tri=mesh.loop_triangles
    fi=numbers(tri,'polygon_index',1,np.int32)
    loops=numbers(tri,'loops',3,np.int32).reshape(-1)
    vi=numbers(mesh.loops,'vertex_index',1,np.int32)[loops]
    positions=numbers(mesh.vertices,'co',3)
    bind=attr(mesh,'au_bind_point','POINT',3)
    # Retain signed zero on coordinates unchanged by Blender's serialization.
    positions=np.where(positions==bind,bind,positions)
    edited=np.any(positions!=bind)
    orig=attr(mesh,'au_normal','CORNER',3)
    ref=attr(mesh,'au_blender_normal','CORNER',3)
    normals=numbers(mesh.corner_normals,'vector',3)
    clean=np.max(np.abs(normals-ref),axis=1)<1.e-4
    if edited:clean[:]=False
    normals=np.where(clean[:,None],orig,normals)
    v=np.zeros((len(loops),12),dtype=np.float32)
    v[:,:3]=positions[vi]
    v[:,3:6]=normals[loops]
    paints=[]
    for slot in ob.material_slots:
        require(slot.material and 'aurora_id' in slot.material,'Unmapped material on '+ob.name)
        paints.append(slot.material['aurora_id'])
    assign=numbers(mesh.polygons,'material_index',1,np.int32)[fi]
    v[:,6]=np.repeat(np.asarray(paints)[assign],3)
    v[:,7]=attr(mesh,'au_edge','CORNER')[loops]
    v[:,8]=np.repeat(attr(mesh,'au_part','FACE',1,np.int32)[fi],3)
    v[:,9:12]=attr(mesh,'au_pivot','CORNER',3)[loops]
    transformed(v,np.asarray(ob.matrix_world))
    solid=attr(mesh,'au_solid','FACE',1,np.int32)[fi]
    index=attr(mesh,'au_face','FACE',1,np.int32)[fi]
    return solid,index,v.reshape(-1,3,12)

def export(sc):
    require(sc.get('aurora_format')=='AUMESH1','Scene has no Aurora authoring data')
    sc.frame_set(0)
    bpy.context.view_layer.update()
    meshes=[o for o in sc.objects if o.type=='MESH' and o.get('aurora_mesh')]
    require(meshes,'No marked art in scene')
    blocks=[export_object(o) for o in meshes]
    solid,face,values=(np.concatenate(batch,axis=0) for batch in zip(*blocks))
    count=sc['aurora_solid_count']
    require(np.min(solid)>=0 and np.max(solid)<=count,'Bad source solid ID')
    order=np.lexsort((face,solid))
    # Raw face() calls may leave a valid, unclosed tail after the final solid.
    ends=(3*np.searchsorted(solid[order],np.arange(count),side='right')).astype('<u4')
    return Asset(sc['aurora_type'],sc['aurora_slot'],sc['aurora_paint'],sc['aurora_team'],
                 sc['aurora_mm'],ends,values[order].reshape(-1,12))

def render(sc,path,samples,width):
    require(sc.camera,'The file needs a camera for rendering')
    art.settings(sc)
    sc.cycles.samples=samples
    sc.render.resolution_x=width
    sc.render.resolution_y=round(width*9/14)
    sc.render.filepath=str(Path(path).resolve())
    require(sc.cycles.device=='CPU' and not sc.cycles.denoising_use_gpu,'CPU rendering required')
    bpy.ops.render.render(write_still=True)

def summary(asset):
    print(asset.name,'slot',asset.slot,'triangles',len(asset.corners)//3,'solids',len(asset.ends),
          'parts',len(np.unique(asset.corners[:,8])),flush=True)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=['import','export','render'])
    p.add_argument('source',type=Path)
    p.add_argument('destination',type=Path)
    p.add_argument('--poses',type=Path)
    p.add_argument('--samples',type=int,default=24)
    p.add_argument('--width',type=int,default=1400)
    args=p.parse_args()
    require(args.source.resolve()!=args.destination.resolve(),'Choose a separate output path')
    if args.mode=='import':
        asset=Asset.load(args.source)
        make_scene(asset,pose_path=args.poses)
        save(args.destination)
        summary(asset)
    elif args.mode=='export':
        scene=open_scene(args.source)
        asset=export(scene)
        asset.write(args.destination)
        summary(asset)
    else:
        scene=open_scene(args.source)
        render(scene,args.destination,args.samples,args.width)

if __name__=='__main__': main()
