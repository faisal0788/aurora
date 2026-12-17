"""Assemble installers from Aurora sources, pinned tools and original art only."""
import argparse, hashlib, os, io, shutil, subprocess, tarfile, tempfile, zipfile
from pathlib import Path
import dependencies
import updater

SRC=Path(__file__).resolve().parents[1]
KIT=SRC/'packaging'

def release_tag(tag):
    """Only published builds should be replaced by GitHub release packages."""
    if not tag:
        try:
            tag = subprocess.check_output(
                ['git','describe','--tags','--exact-match','--match','v[0-9]*'],
                cwd=SRC, stderr=subprocess.DEVNULL, text=True).strip()
        except (OSError, subprocess.CalledProcessError):
            print('Untagged build. Use --release-tag for automatic updates.')
            return ''
    updater.version(tag)
    return tag

def build_online(target,system):
    """Builder-only Go toolchain. Players get a standalone executable."""
    subprocess.run(['go','build','-trimpath','-buildvcs=false','-ldflags=-s -w',
                    '-o',target.resolve(),'.'],cwd=SRC/'online',check=True,
                   env=dict(os.environ,CGO_ENABLED='0',GOOS=system,GOARCH='amd64'))

def app_files():
    # This explicit set intentionally omits generated game C, local profiles,
    # caches, credentials, captures, reviews and private Git history.
    yield SRC/'online/README.md','app/Online.md'
    yield SRC/'online/Go-LICENSE','app/Go-LICENSE'
    for mask in ('*.inc','*.c','*.h','*.vert','*.frag','build.py','Host-LICENSE','mark.png','summit.png',
                 'warroom.png','panel.png','plate.png','radar.png','portraits.png','works.png','earth.png',
                 'maps/aubay.yro','models/*.vxl','models/*.hva','studio/**/*.cpp','studio/**/*.inc','studio/**/*.hpp','studio/**/*.h',
                 'packaging/*.py','packaging/win/*.c','packaging/win/*.h','packaging/win/sys/*.h',
                 'packaging/requirements.txt'):
        for file in sorted(SRC.glob(mask)):
            if file.is_symlink(): raise ValueError('Unexpected link '+str(file))
            yield file,'app/'+file.relative_to(SRC).as_posix()
    for file in sorted((KIT/'geometry').glob('*.tar.xz')):
        yield file,'cache/geometry/'+file.name

def prepare_python(tools,payload):
    dest=payload/'py'
    expected=(KIT/'windows.sha256').read_text().splitlines()
    for line in expected:
        digest,filename=line.split()
        archive=tools/filename
        if hashlib.sha256(archive.read_bytes()).hexdigest()!=digest:
            raise ValueError('Bad checksum for '+filename)
        with zipfile.ZipFile(archive) as z: z.extractall(dest)
    (dest/'python312._pth').write_text('python312.zip\n.\n../app\n')

def prepare_sdk(tools,payload):
    sdk=payload/'sdk'
    for mask in ('bin/SDL2*.dll','include/SDL2/*.h','include/png*.h','include/zlib.h','include/zconf.h',
                 'lib/libSDL2*.dll.a','lib/libpng16.a','lib/libz.a'):
        files=list((tools/'win').glob(mask))
        if not files: raise ValueError('Missing Windows SDK input '+mask)
        for file in files:
            target=sdk/file.relative_to(tools/'win')
            target.parent.mkdir(exist_ok=True,parents=True)
            shutil.copyfile(file,target)
    for name in ('SDL2-2.32.10','SDL2_ttf-2.24.0','libpng-1.6.54','zlib-1.3.1'):
        license_file=next((tools/name).glob('LICENSE*'))
        shutil.copyfile(license_file,sdk/(name+'-LICENSE.txt'))

def package(out,cache,tools,platform,tag=None):
    out.mkdir(parents=True,exist_ok=True)
    cache.mkdir(parents=True,exist_ok=True)
    if not all((cache/file).exists() for file in ('host.tar.xz','pcrecomp.tar.xz')):
        dependencies.prepare(cache)
    stamp=cache/'release.txt'
    stamp.write_text(release_tag(tag)+'\n')
    sources=list(app_files())+[(stamp,'app/packaging/release.txt')]
    sources.extend((cache/f,'cache/'+f) for f in ('host.tar.xz','pcrecomp.tar.xz'))
    if platform in ('linux','both'):
        print('Creating Linux installer',flush=True)
        online=cache/'Aurora Online'
        build_online(online,'linux')
        data=io.BytesIO()
        with tarfile.open(fileobj=data,mode='w:gz',compresslevel=2) as tar:
            for file,name in sources+[(online,'Aurora Online'),(KIT/'play-linux.sh','Play Aurora'),(KIT/'remove-linux.sh','Uninstall Aurora')]:
                meta=tarfile.TarInfo(name)
                raw=file.read_bytes()
                meta.size=len(raw)
                meta.mode=0o755 if name in ('Aurora Online','Play Aurora','Uninstall Aurora') else 0o644
                tar.addfile(meta,io.BytesIO(raw))
        digest=hashlib.sha256(data.getbuffer()).hexdigest()
        run=out/'Aurora-Preview-Linux-x86_64.run'
        run.write_bytes((KIT/'linux.run.in').read_bytes().replace(b'@HASH@',digest.encode())+data.getvalue())
        run.chmod(0o755)
        subprocess.run(['bash',run,'--verify'],check=True)
    if platform in ('windows','both'):
        print('Creating Windows installer',flush=True)
        with tempfile.TemporaryDirectory(dir=cache) as tmp:
            payload=Path(tmp)
            for file,name in sources:
                dest=payload/name
                dest.parent.mkdir(exist_ok=True,parents=True)
                shutil.copyfile(file,dest)
            build_online(payload/'Aurora Online.exe','windows')
            prepare_python(tools,payload)
            prepare_sdk(tools,payload)
            (payload/'Play Aurora.cmd').write_bytes((KIT/'play-windows.cmd').read_text().replace('\n','\r\n').encode())
            installer=out/'Aurora-Preview-Windows-x64-Setup.exe'
            subprocess.run(['makensis','-V2','-DOUTPUT='+str(installer),'-DPAYLOAD='+str(payload),KIT/'windows.nsi'],check=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    parser.add_argument('--platform',choices=('linux','windows','both'),default='both')
    parser.add_argument('--release-tag',help='GitHub release tag, defaults to an exact Git tag')
    parser.add_argument('--cache',type=Path,default=SRC/'work/packages/cache')
    parser.add_argument('--tools',type=Path,default=SRC/'work/packages/tools')
    args=parser.parse_args()
    package(args.out.resolve(),args.cache.resolve(),args.tools.resolve(),args.platform,args.release_tag)
