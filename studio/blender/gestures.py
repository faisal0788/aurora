"""Author and bake additive gestures on the existing Aurora Blender controls.

Run with studio/blender/run.sh gestures.py create <fresh directory> <header>.
Edit the pivot objects, then use bake <directory> <header> to resample.
The editable originals under assets/ are never saved over.
"""
from argparse import ArgumentParser
from math import radians, isfinite
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

# Times in Blender frames. Each tuple contains frame, chest pitch/yaw/roll,
# head pitch/yaw, shoulder and free arm angles, in degrees. The feet remain
# under distance-based IK. Cubic handles ease the anticipation and recovery.
CLIPS = {
    'STRIDE': ('E1', 24, [
        (0,-3,0,2,2,0,-2,0), (3,-6,5,4,4,-4,2,0),
        (7,1,7,1,-2,-5,5,0), (10,0,3,-1,0,-3,0,0),
        (12,-3,0,-2,2,0,-2,0), (15,-6,-5,-4,4,4,2,0),
        (19,1,-7,-1,-2,5,5,0), (22,0,-3,1,0,3,0,0),
        (24,-3,0,2,2,0,-2,0)]),
    'LOWER': ('E1', 18, [
        (3,2,0,0,2,0,1,0), (7,-13,7,4,5,-6,-9,0),
        (11,-9,10,5,9,-9,6,0), (14,2,-1,-2,-1,0,-1,0)]),
    'RECOIL': ('E1', 15, [
        (2,10,-9,-7,8,-11,7,0), (5,-13,-5,5,-12,8,-6,0),
        (9,-6,4,2,3,12,2,0), (12,1,1,0,0,4,1,0)]),
    'SURVEY': ('E1', 72, [
        (9,0,0,0,6,26,-2,0), (17,4,18,2,5,33,-9,0),
        (29,3,16,2,8,29,-8,0), (38,-1,3,-2,-3,-13,-3,0),
        (46,-4,-9,-3,-6,-25,3,0), (59,0,-7,-1,1,-23,2,0)]),
    'SETTLE': ('E2', 64, [
        (10,2,6,0,-7,-13,-2,0), (19,-9,-9,6,-13,-16,17,0),
        (26,-7,-9,4,-14,3,18,0), (33,2,7,-4,0,6,7,0),
        (42,3,3,-1,1,14,-3,0), (51,0,2,1,0,8,-2,0)]),
    'FOCUS': ('INIT', 76, [
        (11,-6,1,0,-11,2,12,9), (25,3,-12,-4,12,8,39,50),
        (34,8,-12,-3,11,0,48,53), (50,4,-8,0,9,-8,42,47),
        (63,-5,2,2,-7,6,7,12)]),
    'CHECK': ('ENGINEER', 66, [
        (6,1,0,0,-6,14,0,0), (18,-12,14,4,-16,14,6,42),
        (31,-10,12,2,-15,10,5,45), (38,-8,11,3,6,-4,3,41),
        (53,-1,-2,0,2,-18,1,4)]),
    'WAVE': ('CIV3', 57, [
        (7,-4,-5,-2,5,-24,0,27), (13,2,-11,-4,3,-19,0,121),
        (18,3,-10,-3,4,-13,0,149), (24,1,-9,-4,2,-15,0,118),
        (30,4,-10,-2,6,-18,0,147), (35,2,-9,-4,3,-13,0,119),
        (39,1,-8,-3,3,-12,0,138), (49,-3,1,1,0,-9,0,17)]),
    'SERVICE': ('CIV3', 48, [
        (8,-12,3,2,-9,4,41,51), (16,-19,6,3,-9,-3,55,71),
        (21,-18,2,1,-4,7,60,42), (27,-20,5,3,-9,0,48,65),
        (33,-16,1,2,-4,6,46,44), (43,-3,0,0,2,-6,11,12)]),
}

PIVOTS = [('Spine', (0, 0, 11.4)), ('Gaze', (.3, 0, 19.1)),
          ('Shoulders', (.51, 0, 17.66)), ('Free arm', (.51, 0, 17.66))]
CHANNELS = [(0,1,-1),(0,2,1),(0,0,1),(1,1,-1),(1,2,1),(2,1,-1),(3,1,-1)]

def create(name, path):
    if path.exists():
        raise FileExistsError(path)
    source = Path('assets', name+'.blend').resolve()
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    scene = bpy.context.scene
    scene.frame_set(0)
    scene.render.fps = 24
    scene.timeline_markers.clear()
    original = [obj for obj in scene.objects if 40 <= obj.get('aurora_controller',0) <= 56]
    if not original:
        raise ValueError('Missing personnel controllers in '+name)
    rig = bpy.data.collections.new('Motion layers')
    scene.collection.children.link(rig)
    pivots = []
    for label, centre in PIVOTS:
        ctrl = bpy.data.objects.new('Gesture • '+label, None)
        rig.objects.link(ctrl)
        ctrl.empty_display_type='CIRCLE'
        ctrl.empty_display_size=1.55
        ctrl.rotation_mode='ZYX'
        ctrl.location=centre
        if pivots:
            ctrl.parent=pivots[0]
            ctrl.matrix_parent_inverse=Matrix.Translation(-Vector(PIVOTS[0][1]))
        pivots.append(ctrl)
    for obj in original:
        obj.animation_data_clear()
        obj.matrix_basis=Matrix.Identity(4)
        bone=obj['aurora_controller']-40
        if bone<7:
            continue
        group=0
        if bone in (8,15): group=1
        if 9<=bone<=13: group=2
        if name in ('INIT','ENGINEER','CIV3') and bone in (10,12): group=3
        obj.parent=pivots[group]
        obj.matrix_parent_inverse=Matrix.Translation(-Vector(PIVOTS[group][1]))
    start=1
    for key,(model,length,keys) in CLIPS.items():
        if model!=name: continue
        scene.timeline_markers.new(key,frame=start)
        for pose in sorted({0:(0,)*7, length:(0,)*7, **{k[0]:k[1:] for k in keys}}.items()):
            frame,values=pose
            for value,(group,component,sign) in zip(values,CHANNELS):
                ob=pivots[group]
                ob.rotation_euler[component]=radians(value)*sign
                ob.keyframe_insert('rotation_euler',index=component,frame=start+frame)
        start+=length+12
    for ob in pivots:
        for curve in ob.animation_data.action.fcurves:
            for k in curve.keyframe_points:
                k.interpolation='BEZIER'
                k.handle_left_type=k.handle_right_type='AUTO_CLAMPED'
    scene.frame_start=1
    scene.frame_end=start-13
    scene.frame_set(16)
    scene['aurora_clip']='Additive upper body layers. Select Motion layers and edit the Graph Editor curves.'
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True,relative_remap=False)

def bake(folder):
    lines=['// Generated with studio/blender/gestures.py. Angles in 0.0001 radians.',
           '#pragma once', 'enum AUGesture { '+', '.join('AU_CLIP_'+k for k in CLIPS)+', AU_CLIPS };',
           'static const short auAngles[][7]={']
    info=[]
    active=None
    for key,(name,length,_) in CLIPS.items():
        if active!=name:
            bpy.ops.wm.open_mainfile(filepath=str(folder/(name+'.blend')),load_ui=False,use_scripts=False)
            active=name
        sc=bpy.context.scene
        start=sc.timeline_markers[key].frame
        objects=[sc.objects['Gesture • '+label] for label,_ in PIVOTS]
        base=sum(x[1]+1 for x in info)
        info.append((base,length))
        lines.append('    // '+key)
        samples=[]
        for f in range(length+1):
            sc.frame_set(start+f)
            row=[objects[g].rotation_euler[c]*sgn for g,c,sgn in CHANNELS]
            if not all(isfinite(v) and abs(v)<3.2 for v in row):raise ValueError(key)
            samples.append([round(v*10000) for v in row])
            lines.append('    {'+','.join(map(str,samples[-1]))+'},')
        if samples[0]!=samples[-1] or (key!='STRIDE' and any(samples[0])) or len(set(map(tuple,samples)))<6:
            raise ValueError('Unclosed or static action '+key)
    lines+=['};','static const unsigned short auKeys[AU_CLIPS][2]={',
            *['    {%d,%d},'%x for x in info],'};']
    return '\n'.join(lines)+'\n'

if __name__=='__main__':
    p=ArgumentParser()
    p.add_argument('mode',choices=['create','bake'])
    p.add_argument('folder',type=Path)
    p.add_argument('header',type=Path)
    args=p.parse_args()
    folder=args.folder.resolve()
    if args.mode=='create':
        folder.mkdir(parents=True,exist_ok=True)
        for name in dict.fromkeys(v[0] for v in CLIPS.values()):
            create(name,folder/(name+'.blend'))
    args.header.write_text(bake(folder))
