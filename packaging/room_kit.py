"""Build a self-contained Aurora room server kit without any game inputs."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile

SOURCE = Path(__file__).resolve().parents[1] / 'online'


def build(destination):
    destination.mkdir(parents=True, exist_ok=True)
    archive = destination/'Aurora-Preview-13-Server.zip'
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        files = ('go.mod', 'room.html', 'Go-LICENSE', 'Dockerfile', '.dockerignore', 'README.md')
        for src in [SOURCE/f for f in files] + sorted(SOURCE.glob('*.go')):
            shutil.copyfile(src, root/src.name)
        subprocess.run(['go', 'test', './...'], cwd=root, check=True)
        for system, arch in [('linux', 'amd64'), ('linux', 'arm64'), ('windows', 'amd64')]:
            binary = f'aurora-online-{system}-{arch}' + ('.exe' if system=='windows' else '')
            subprocess.run(['go', 'build', '-trimpath', '-buildvcs=false', '-ldflags=-s -w',
                            '-o', binary, '.'], cwd=root, check=True,
                           env=dict(os.environ, GOOS=system, GOARCH=arch, CGO_ENABLED='0'))
        sums = ''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.name}\n'
                       for f in sorted(root.iterdir()))
        (root/'SHA256SUMS.txt').write_text(sums)
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
            for f in sorted(root.iterdir()):
                z.write(f, 'Aurora-Server/'+f.name)
    print(archive)


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('out', type=Path)
    build(parser.parse_args().out.resolve())
