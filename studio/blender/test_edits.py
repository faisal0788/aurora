"""Exercise real Blender edits in a scratch copy of the authored APOC scene."""
from pathlib import Path
import struct, subprocess
import numpy as np
from bridge import Asset, export, open_scene, save, require

qa=Path('qa')
source=Path('assets/APOC.aumesh')
if not source.exists():
    subprocess.run(['./austudio','dump','APOC',source],check=True)
original=Asset.load(source)
scene=open_scene('assets/APOC.blend')
obj=next(o for o in scene.objects if o.name.endswith('Main hull'))
mesh=obj.data
idx=mesh.attributes['au_face'].data[0].value
j=mesh.polygons[0].vertices[0]
mesh.vertices[j].co.z+=.0625
other=next(m for m in mesh.materials if m['aurora_id']!=int(original.corners[idx*3,6]))
mesh.polygons[0].material_index=list(mesh.materials).index(other)
expect=other['aurora_id']
mesh.attributes['au_edge'].data[mesh.polygons[0].loop_start].value=.375
mesh.update()
wheel=next(o for o in scene.objects if o.get('aurora_part')==11)
wi=wheel.data.attributes['au_face'].data[0].value*3
wheel.location.z+=.125
save(qa/'edited.blend')
scene=open_scene(qa/'edited.blend')
changed=export(scene)
path=qa/'edited.aumesh'
changed.write(path)
subprocess.run(['./austudio','check','APOC',path,qa/'edited-reread.aumesh'],check=True)
require(path.read_bytes()==(qa/'edited-reread.aumesh').read_bytes(),'Edited asset failed studio reload')
c=changed.corners
a=original.corners
require(c[idx*3,2]==a[idx*3,2]+.0625,'Moved vertex was lost')
require(np.all(c[idx*3:idx*3+3,6]==expect),'Changed material was lost')
require(c[idx*3,7]==.375,'Edited wear mask was lost')
require(c[wi,2]==a[wi,2]+.125 and c[wi,10]==a[wi,10]+.125 and c[wi,11]==a[wi,11],
        'Wheel pivot was not updated along with the mesh')
require(np.array_equal(original.ends,changed.ends),'Solid order was lost')
require(not np.allclose(c,a),'Scene edits had no effect')
print('Moved hull point, material assignment, wear mask, wheel transform and pivot verified')
start=64+4*len(original.ends)
buf=source.read_bytes()
tests=[
   ('identity',0,b'not-mesh'),('slot',40,struct.pack('<I',999)),('size',44,struct.pack('<I',2**32-1)),
   ('NaN',start,struct.pack('<f',float('nan'))),('edge',start+28,struct.pack('<f',1.5)),
   ('collapse',start+48,buf[start:start+12]),('part',start+32,struct.pack('<f',99)),
   ('bound',64,struct.pack('<I',1)),('normal',start+12,b'\0'*12)]
bad=qa/'bad.aumesh'
for name,index,payload in tests:
    bad.write_bytes(buf[:index]+payload+buf[index+len(payload):])
    r=subprocess.run(['./austudio','check','APOC',bad],capture_output=True,text=True)
    require(r.returncode==1,'Corrupt input accepted or crashed: '+name)
bad.write_bytes(buf[:-1])
require(subprocess.run(['./austudio','check','APOC',bad],capture_output=True).returncode==1,'Truncated input accepted')
bad.unlink()
print('Ten deliberately invalid files rejected by the C++ studio reader')
