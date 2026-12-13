"""Export selected editable Blender sources into Aurora's local build inputs."""
from pathlib import Path
import argparse,subprocess,tempfile,os
import bpy
from bridge import open_scene,export,require
cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('ids',nargs='*')
cli.add_argument('--all', action='store_true')
cli.add_argument('--replace',action='store_true',help='Replace previous exports, keeping source scenes unchanged')
args=cli.parse_args()
assets=Path('assets')
root=Path('../mesh-edits')
root.mkdir(exist_ok=True)
ids=sorted(p.stem for p in assets.glob('*.blend')) if args.all else args.ids
require(len(ids)>0,'Give model IDs or --all')
with tempfile.TemporaryDirectory(dir=root) as staging:
    pending=[]
    for name in ids:
        require(name.replace('_','').isalnum(),'Invalid ID')
        source=assets/(name+'.blend')
        dest=root/(name+'.aumesh')
        require(args.replace or not dest.exists(),'Export exists, use --replace to update it')
        output=Path(staging)/dest.name
        model=export(open_scene(source))
        model.write(output)
        subprocess.run(['./austudio','check',name,output],check=True,stdout=subprocess.DEVNULL)
        pending.append((output,dest))
    for src,dest in pending: os.replace(src,dest)
print(f'Blender {bpy.app.version_string} exported {len(ids)} checked scenes')
