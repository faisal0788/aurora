"""Editable surface materials and a CPU-only Blender studio for Aurora meshes."""
from pathlib import Path
from math import pi, radians
import re
import bpy
from mathutils import Vector
import numpy as np

NAMES = ['Unset', 'Hull paint', 'Panel paint', 'Recess paint', 'Exposed edge',
         'Rubber', 'Tread steel', 'Hub paint', 'Fasteners', 'Grille', 'Player remap',
         'Ivory enamel', 'Blue glass', 'Work light', 'Red enamel', 'Amber enamel',
         'Canvas', 'Brushed steel', 'Bronze', 'Blue signal', 'Faded paint', 'Tan fabric',
         'Skin', 'Boot leather', 'Field cloth', 'Blue visor', 'Leaves', 'Light foliage',
         'Bark', 'Stone', 'Render', 'Brick', 'Roof', 'Concrete', 'Red trim',
         'Deep grille', 'Light alloy', 'Concrete pad', 'Cladding', 'Hot orange',
         'Safety yellow', 'Pewter', 'Gunmetal', 'Blue steel', 'Bright alloy', 'Dark glass',
         'Shale', 'Cliff', 'Blackened steel', 'Edge alloy', 'Basalt']
PIGMENTS = [
    0x15181a,0,0,0,0x767674,0x211e1b,0x393834,0,0x777876,0x131718,
    0,0xddd6c7,0x224557,0xffe8b3,0xbb1c11,0xbd7c26,0x57523c,0x787d7f,0xb17b36,0x39a1ce,
    0,0x5e563f,0xb57453,0x201c1a,0x4c5345,0x295368,0x263b1b,0x434921,0x48352b,0x8b7460,
    0xaea294,0x5d3930,0x454e52,0x8b8076,0x803736,0x101415,0xb5babd,0x686157,0x583e2f,0xf8921b,
    0xe7a540,0x86847f,0x343840,0x293848,0x80827f,0x16303a,0x635d60,0x78828b,0x1c1e23,0x8e8276,0x3b3a35]
def pigments(data):
    table=dict(enumerate(zip(NAMES,PIGMENTS)))
    dye=Path(__file__).resolve().parent.parent/'personal_dyes.inc'
    if dye.exists():
        for i,(name,hx) in enumerate(re.findall(r'AU_DYE\((\w+),(0x\w+)\)',dye.read_text()),64):
            table[i]=(name.title(),int(hx,16))
    for key,k in ((1,1.),(2,1.12),(3,.68),(7,.77),(20,.88)):
        paint=sum(round(min(255,((data.paint>>s)&255)*k))<<s for s in [0,8,16])
        table[key]=(NAMES[key],paint)
    building=[
        ('Rolled metal',0xc9d6ef),('Brick',0xc8512d),('Copper',0xe4772d),('Sandstone',0xc9b79a),
        ('Slate',0x293a58),('Plum enamel',0x451864),('Jade glass',0x10ce88),('Brass',0xf69b1f),
        ('Prism',0xc431f0),('Carbon',0x373238),('Facade glazing',0x1082cb),('Canvas',0x7d7757),
        ('Green beacon',0x4bf87c),('Iridescent sheet',0x9352ca),('Tarnished metal',0x9a4a22),
        ('Exterior',data.paint),('Brickwork',data.paint),('Cream',0xe1d3ad),('Tile',0x883521),
        ('Verdigris',0x456b5e),('Marble',0xd1cabc),('Stucco',0xd6cba9),('Posts',0x4c321f),
        ('Civil glazing',0x203449),('Window light',0xb99660),('Tar',0x373533),('Roof slate',0x353c41),
        ('Mortar',0x857e74),('Terracotta',0x8b492b),('Water',0x276a7f),('Sand',0xb69560),
        ('Vines',0x354620),('Civil blue',0x203a6a),('Ink',0x171a1c),
        ('Arc glass',0x389afa),('Bioreactor',0x60ed85),('Malachite lens',0x08da96),
        ('Royal violet',0x572379),('Gilt',0xffaf26),('Storm silver',0x8d97c2)]
    table.update(dict(enumerate(building,116)))
    table[10]=(NAMES[10],data.team)
    return table
def linear(h):
    c=np.asarray([(h>>i)&255 for i in (16,8,0)],dtype=float)/255.
    return np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)
def node(nt,kind,at,label=''):
    n=nt.nodes.new('ShaderNode'+kind)
    n.location=at
    if label:
        n.label=label
    return n
def material(index,palette,person):
    name,color=palette.get(index,('Studio paint',0x818685))
    m=bpy.data.materials.new(f'{index:02d}   {name}')
    m['aurora_id']=int(index)
    m['aurora_srgb']=f'#{color:06x}'
    m.use_nodes=True
    nt=m.node_tree
    bs=nt.nodes.get('Principled BSDF')
    bs.location=(440,110)
    out=nt.nodes.get('Material Output')
    out.location=(750,110)
    glass=index in (12,25,45,122,124,126,128,139,140,145,150,151,152)
    metal=index in (4,6,8,17,18,41,42,43,44,47,48,49,116,118,123,129,130,135,154,155)
    armor=index in (1,2,3,7,10,20) and not person
    light=index in (13,19,122,124,128,140,150,151,152)
    c=linear(color)
    m.diffuse_color=(*c,1.)
    m.metallic=.76 if metal else .45 if armor else .05 if glass else 0.
    m.roughness=.18 if glass or index==155 else .44 if metal else .58 if armor else .82
    bs.inputs['Base Color'].default_value=m.diffuse_color
    bs.inputs['Metallic'].default_value=m.metallic
    bs.inputs['Roughness'].default_value=m.roughness
    if light:
        bs.inputs['Emission Color'].default_value=(*c,1.)
        bs.inputs['Emission Strength'].default_value=7.4 if index<100 else 1.7
    if glass:
        bs.inputs['Coat Weight'].default_value=.5
        bs.inputs['Coat Roughness'].default_value=.1
    if not (light or glass):
        coords=node(nt,'TexCoord',(-1120,150))
        mottled=node(nt,'TexNoise',(-860,260),'Paint variation' if armor or metal else 'Surface variations')
        mottled.inputs['Scale'].default_value=.48 if armor else 1.55
        mottled.inputs['Detail'].default_value=4.
        mottled.inputs['Roughness'].default_value=.72
        nt.links.new(coords.outputs['Object'],mottled.inputs['Vector'])
        ramp=node(nt,'ValToRGB',(-560,260),'Base pigment')
        a,b=ramp.color_ramp.elements
        a.position=.285
        b.position=.729
        a.color=(*(c*.66),1.)
        b.color=(*np.minimum(c*1.32,1.),1.)
        nt.links.new(mottled.outputs['Fac'],ramp.inputs['Fac'])
        result=ramp.outputs['Color']
        if armor or metal:
            edge=node(nt,'Attribute',(-570,30),'Aurora wear mask')
            edge.attribute_name='au_edge'
            cut=node(nt,'Math',(-312,36),'Wear strength')
            cut.operation='MULTIPLY'
            cut.inputs[1].default_value=.084
            nt.links.new(edge.outputs['Fac'],cut.inputs[0])
            wear=node(nt,'MixRGB',(60,270),'Exposed edge paint')
            nt.links.new(cut.outputs[0],wear.inputs[0])
            nt.links.new(result,wear.inputs[1])
            wear.inputs[2].default_value=(.37,.33,.29,1.)
            result=wear.outputs[0]
            if armor:
                # Clusters of paint loss model a worn surface at close zoom.
                grit=node(nt,'TexNoise',(-851,690),'Chipped enamel')
                grit.inputs['Scale'].default_value=1.254
                grit.inputs['Detail'].default_value=2.74
                grit.inputs['Roughness'].default_value=.681
                nt.links.new(coords.outputs['Object'],grit.inputs['Vector'])
                cutmark=node(nt,'ValToRGB',(-585,690),'Flaked areas')
                low,high=cutmark.color_ramp.elements
                low.position=.629
                high.position=.684
                high.color=(.73,.73,.73,1.)
                nt.links.new(grit.outputs['Fac'],cutmark.inputs['Fac'])
                aged=node(nt,'MixRGB',(-240,705),'Oxidized primer')
                nt.links.new(cutmark.outputs['Color'],aged.inputs[0])
                nt.links.new(result,aged.inputs[1])
                aged.inputs[2].default_value=(.285,.263,.221,1.)
                result=aged.outputs[0]
        nt.links.new(result,bs.inputs['Base Color'])
        surface=node(nt,'TexNoise',(-543,-249),'Micrograin')
        surface.inputs['Scale'].default_value=5.45 if metal or armor else 7.
        surface.inputs['Detail'].default_value=2.
        nt.links.new(coords.outputs['Object'],surface.inputs['Vector'])
        bump=node(nt,'Bump',(48,-185),'Fine surface relief')
        bump.inputs['Distance'].default_value=.028
        bump.inputs['Strength'].default_value=.24 if armor or metal else .09
        nt.links.new(surface.outputs['Fac'],bump.inputs['Height'])
        nt.links.new(bump.outputs[0],bs.inputs['Normal'])
    return m

def group(name,parent):
    c=bpy.data.collections.new(name)
    parent.children.link(c)
    return c

def obj(name,collection,data=None):
    o=bpy.data.objects.new(name,data)
    collection.objects.link(o)
    if data is None:
        o.empty_display_type='PLAIN_AXES'
        o.empty_display_size=1.05
    return o

def settings(sc,threads=3):
    sc.render.engine='CYCLES'
    sc.cycles.device='CPU'
    sc.cycles.samples=24
    sc.cycles.use_denoising=True
    sc.cycles.denoiser='OPENIMAGEDENOISE'
    sc.cycles.denoising_use_gpu=False
    sc.cycles.preview_denoising_use_gpu=False
    sc.cycles.max_bounces=4
    sc.cycles.diffuse_bounces=2
    sc.cycles.glossy_bounces=2
    sc.render.resolution_x=1400
    sc.render.resolution_y=900
    sc.render.resolution_percentage=100
    sc.render.threads_mode='FIXED'
    sc.render.threads=threads
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.view_settings.exposure=-1.76
    sc.render.fps=24
    sc.frame_start=1
    sc.frame_end=144
    sc.frame_set(1)

def stage(sc,positions):
    """One six second orbit. Authoring poses remain in the original bind space."""
    coll=group('90   Photo studio     •     excluded from export',sc.collection)
    coll.color_tag='COLOR_04'
    lo=positions.min(axis=0)
    hi=positions.max(axis=0)
    center=Vector((lo+hi)*.5)
    span=float(max(hi-lo))
    lightgroup=group('92   Area lights',coll)
    camgroup=group('91   Cameras and orbit',coll)
    rig=obj('Orbit    •    144 frames',camgroup)
    rig.location=center
    rig.empty_display_size=.07*span
    for frame,turn in ((1,0),(145,2*pi)):
        rig.rotation_euler[2]=turn
        rig.keyframe_insert('rotation_euler',index=2,frame=frame)
    for curve in rig.animation_data.action.fcurves:
        for k in curve.keyframe_points:
            k.interpolation='LINEAR'
    sc.frame_set(1)
    for frame,name in ((1,'Hero   •   Idle'),(37,'Quarter turn'),(73,'Rear'),(109,'Three quarters')):
        sc.timeline_markers.new(name,frame=frame)
    def camera(name,dir):
        cam=obj(name,camgroup,bpy.data.cameras.new(name))
        cam.parent=rig
        v=Vector(dir).normalized()
        cam.location=v*(span*3.75)
        cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler()
        cam.data.type='ORTHO'
        cam.data.clip_start=.005*span
        cam.data.clip_end=100.*span
        cam.data.display_size=.1*span
        # Frame the actual silhouette. Include room for the rest of the orbit.
        aspect=sc.render.resolution_x/sc.render.resolution_y
        radius=np.linalg.norm(positions[:,:2]-np.array(center)[:2],axis=1).max()
        # Analytic extrema at every orbit angle, for every vertex.
        vertical=cam.rotation_euler.to_matrix()[2][1]
        radial=np.sqrt(max(0.,1.-vertical*vertical))
        radii=np.linalg.norm(positions[:,:2]-np.array(center)[:2],axis=1)
        z=(positions[:,2]-center.z)*vertical
        vmin=float(np.min(z-radii*radial))
        vmax=float(np.max(z+radii*radial))
        target=max(2*radius,(vmax-vmin)*aspect)
        cam.data.ortho_scale=float(target*1.084)
        cam.data.shift_x=0.
        cam.data.shift_y=(vmin+vmax)*.5/cam.data.ortho_scale
        return cam
    viewpoint=(1.08,1.07,.49) if 200<=sc.get('aurora_slot',0)<267 else (.79,1.12,.76)
    if sc.get('aurora_slot',0)>=300:viewpoint=(1.03,1.03,.96)
    sc.camera=camera('Hero   •   Three-quarter view',viewpoint)
    alt=camera('Inspection   •   Low angle',(1.01,.59,.328))
    alt.hide_set(True)
    def area(name,offset,size,power,color):
        data=bpy.data.lights.new(name,'AREA')
        data.energy=power*span*span
        data.color=color
        data.shape='DISK'
        data.size=size*span
        ob=obj(name,lightgroup,data)
        ob.location=center+Vector(offset)*span
        ob.rotation_euler=(center-ob.location).to_track_quat('-Z','Y').to_euler()
    area('Key   •   warm softbox',(1.21,-.72,1.73),.82,121,(1.,.872,.756))
    area('Fill   •   sky',(.15,1.34,1.07),1.23,55,(.73,.839,1.))
    area('Edge   •   silver',(-1.27,-.44,1.02),.67,139,(.87,.93,1.))
    world=bpy.data.worlds.new('Atelier   •   slate')
    world.use_nodes=True
    world.node_tree.nodes['Background'].inputs[0].default_value=(.47,.58,.71,1.)
    world.node_tree.nodes['Background'].inputs[1].default_value=.31
    sc.world=world
    floor=bpy.data.meshes.new('Sweep')
    floor.from_pydata([(x*span*12,y*span*12,float(lo[2]-.001)) for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]],[],[(0,1,2,3)])
    ground=obj('Sweep   •   neutral slate',coll,floor)
    matte=bpy.data.materials.new('Studio only   •   slate')
    matte.diffuse_color=(.121,.112,.107,1.)
    matte.use_nodes=True
    nt=matte.node_tree
    bs=nt.nodes['Principled BSDF']
    bs.inputs['Roughness'].default_value=.92
    coords=node(nt,'TexCoord',(-1030,20))
    grit=node(nt,'TexNoise',(-787,30),'Ground grain')
    grit.inputs['Scale'].default_value=7./span
    grit.inputs['Detail'].default_value=10.
    grit.inputs['Roughness'].default_value=.82
    nt.links.new(coords.outputs['Object'],grit.inputs['Vector'])
    tone=node(nt,'ValToRGB',(-500,95),'Warm concrete')
    a,b=tone.color_ramp.elements
    a.position=.28
    b.position=.719
    a.color=(.059,.061,.063,1.)
    b.color=(.226,.201,.185,1.)
    nt.links.new(grit.outputs['Fac'],tone.inputs['Fac'])
    nt.links.new(tone.outputs['Color'],bs.inputs['Base Color'])
    relief=node(nt,'Bump',(-427,-201),'Concrete texture')
    relief.inputs['Distance'].default_value=.085
    relief.inputs['Strength'].default_value=.32
    nt.links.new(grit.outputs['Fac'],relief.inputs['Height'])
    nt.links.new(relief.outputs[0],bs.inputs['Normal'])
    floor.materials.append(matte)
    ground.hide_select=True
    ground.hide_set(True)
    for area_view in bpy.context.screen.areas if bpy.context.screen else ():
        if area_view.type=='VIEW_3D':
            sp=area_view.spaces.active
            sp.overlay.show_overlays=False
            sp.shading.type='SOLID'
            sp.shading.color_type='MATERIAL'
            sp.shading.show_cavity=True
            sp.shading.cavity_type='BOTH'
            sp.region_3d.view_perspective='CAMERA'
            sp.region_3d.view_camera_zoom=8
            sp.region_3d.view_location=center
            sp.region_3d.view_distance=span*1.2
