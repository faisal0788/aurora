"""Check initial private profile names, upgrades and custom settings."""
from pathlib import Path
from tempfile import TemporaryDirectory
import runpy

setup = runpy.run_path(str(Path(__file__).resolve().parents[1]/'packaging/setup.py'))
prepare = setup['prepare_names']
update = setup['multiplayer_name']
name = b'41,63,65,33,'
old = b'5b,4e,65,77,20,50,6c,61,79,65,72,5d,'
header = b'[MultiPlayer]\r\n'
assert update(header+b'Handle='+old+b'\r\n',name)==header+b'Handle='+name+b'\r\n'
assert update(b'[multiplayer]\nColor=3\n',name)==b'[multiplayer]\nHandle='+name+b'\nColor=3\n'
for value in (b'42,6f,62,',b'custom name'):
    raw=header+b'hAndle='+value+b'\r\n'
    assert update(raw,name)==raw
with TemporaryDirectory() as folder:
    root=Path(folder).resolve()
    game=root/'runtime/host/game/RA2MD.INI'
    profile=root/'work/mods/yr/Aurora/RA2MD.INI'
    for path in (game,profile):
        path.parent.mkdir(parents=True)
        path.write_bytes(b'[Intro]\r\nPlay=no\r\n')
    prepare(root)
    saved=profile.read_bytes()
    assert saved==game.read_bytes() and b'Handle=41,63,65,' in saved
    prepare(root)
    assert profile.read_bytes()==saved
print('New player names, existing names and repeat setup passed.')
