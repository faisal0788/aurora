"""Build a direct, CPU-only studio picture from saved Blender models."""
import sys
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector
import au_surface as art

mode=sys.argv[1] if len(sys.argv)>1 else 'personnel'
sets={
   'personnel':[
       ('TANY',-44.,.21,1.02),('E1',-30.,.08,1.03),('SHK',-16.,.19,1.11),
       ('BORIS',-2.,.25,1.06),('BRUTE',13.,.32,1.24),('YURIPR',30.,.27,1.15),
       ('VIRUS',46.,.22,1.)],
   'armor':[('MTNK',-69.,-.05,1.),('APOC',4.,.03,1.),('LTNK',69.,-.11,1.)]
}
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
art.settings(s)
s['aurora_slot']=200 if mode=='personnel' else 90
front=Vector((1.08,1.07,.49) if mode=='personnel' else (.79,1.12,.76))
right=Vector((-front.y,front.x,0)).normalized()
near=Vector((front.x,front.y,0)).normalized()
for name,x,yaw,scale in sets[mode]:
    blend=Path('assets',name+'.blend').resolve()
    with bpy.data.libraries.load(str(blend),link=False) as (src,dst):
        dst.collections=[k for k in src.collections if k.startswith('00   ')]
    c=dst.collections[0]
    s.collection.children.link(c)
    rig=art.obj(name+'    •    Pose',s.collection)
    rig.location=right*x+near*(-.0017*x*x)
    rig.rotation_euler[2]=yaw
    rig.scale=(scale,scale,scale)
    for o in c.all_objects:
        if o.parent is None:o.parent=rig
s.frame_set(1)
bpy.context.view_layer.update()
points=[]
for o in s.objects:
    if o.type!='MESH' or not o.get('aurora_mesh') or o.hide_render:continue
    verts=np.empty(len(o.data.vertices)*3,dtype='f4')
    o.data.vertices.foreach_get('co',verts)
    m=np.asarray(o.matrix_world)
    points.append(verts.reshape(-1,3)@m[:3,:3].T+m[:3,3])
pts=np.concatenate(points,axis=0)
art.stage(s,pts)
s.frame_set(1)
bpy.context.view_layer.update()
camera=s.camera
p=(pts-np.asarray(camera.matrix_world.translation))@np.array(camera.matrix_world.to_3x3())
dx,dy=np.ptp(p,axis=0)[:2]
mid=(p.max(axis=0)+p.min(axis=0))/2
width=int(sys.argv[2]) if len(sys.argv)>2 else 2100
height=round(width*dy/dx*1.22)
s.render.resolution_x=width
s.render.resolution_y=height
camera.data.ortho_scale=float(dx*1.086)
camera.data.shift_x=float(mid[0]/camera.data.ortho_scale)
camera.data.shift_y=float(mid[1]/camera.data.ortho_scale)
s.view_settings.exposure=-1.46 if mode=='personnel' else -1.72
s.cycles.samples=int(sys.argv[3]) if len(sys.argv)>3 else 20
s.render.filepath=str(Path('assets',mode+'.png').resolve())
assert s.cycles.device=='CPU' and not s.cycles.denoising_use_gpu
bpy.ops.render.render(write_still=True)
