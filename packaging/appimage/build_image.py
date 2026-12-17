"""Create the x86-64 Aurora AppImage on an Ubuntu 24.04 multilib builder."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[1]
sys.path.insert(0, str(HERE.parent))
import dependencies
import package
from setup import unpack

RUNTIME = '95fcae18298788ee08e8fc29c4e33ac85dcd2b01fb631dda33d60b8ab8e5b4a5'
LICENSE = 'c4b670b0607ef626e670733093c9e4304b3bacc5076742de826d45f83e12e9d3'
LICENSE_URL = 'https://raw.githubusercontent.com/VHSgunzo/uruntime/v0.8.5/LICENSE'
RUNTIME_URL = 'https://github.com/VHSgunzo/uruntime/releases/download/v0.8.5/uruntime-appimage-squashfs-lite-x86_64'
ARCH = Path('/usr/lib/i386-linux-gnu')
OS_LIBS = re.compile(r'^(ld-linux.*|lib(c|m|dl|pthread|rt|resolv|util|anl)\.so\..*)$')
DRIVERS = re.compile(r'^lib(GL|GLX|GLdispatch|drm|gbm|stdc\+\+|gcc_s)\.so\..*')
def output(*args):
    return subprocess.check_output(args,text=True).strip()

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def copy(src, dest):
    src, dest = Path(src), Path(dest)
    dest.parent.mkdir(exist_ok=True,parents=True)
    if src.is_dir():
        shutil.copytree(src,dest,dirs_exist_ok=True,ignore=shutil.ignore_patterns(
            '__pycache__','*.pyc','*.pyo','site-packages','dist-packages','*.a.bak'))
    else:
        shutil.copy(src,dest)

def runtime(folder):
    for name, url, sha in [('uruntime', RUNTIME_URL, RUNTIME), ('uruntime.LICENSE', LICENSE_URL, LICENSE)]:
        path=folder/name
        if not path.exists():
            urllib.request.urlretrieve(url, path)
        if digest(path)!=sha:
            raise ValueError('Unexpected checksum for '+name)
    # Documented uruntime extraction policy. No FUSE or namespace setup
    # needed. Extract to temporary storage, cleaned up on exit.
    stub=(folder/'uruntime').read_bytes()
    if stub.count(b'URUNTIME_EXTRACT=3')!=1:
        raise ValueError('Unexpected uruntime configuration')
    return stub.replace(b'URUNTIME_EXTRACT=3', b'URUNTIME_EXTRACT=1')

def collect(usr, files, is32):
    # Resolve the closure on the builder. Graphics dispatch and the glibc
    # runtime come from the user's OS. Only keep their stubs for the linker.
    paths=set()
    for f in files:
        text=output('ldd',f)
        if 'not found' in text: raise ValueError(text)
        for soname, lib in re.findall(r'^\s*(\S+) => (/\S+) ',text,re.M):
            if OS_LIBS.fullmatch(soname) or (is32 and DRIVERS.match(soname)):
                if not is32: continue
                folder=usr/'link'
            else: folder=usr/('lib32' if is32 else 'lib64')
            if not (folder/soname).exists():
                copy(lib,folder/soname)
            paths.add(Path(lib).resolve())
    return paths

def sdk(usr, env):
    py='python3.12'
    copy('/usr/bin/'+py,usr/'bin'/py)
    copy('/usr/lib/'+py,usr/'lib'/py)
    site=env/'lib'/py/'site-packages'
    for line in (HERE.parent/'requirements.txt').read_text().splitlines():
        name,ver=line.split('==')
        copy(site/(name+'-'+ver+'.dist-info'),usr/'lib'/py/(name+'-'+ver+'.dist-info'))
    for name in ('blowfish.py','pefile.py','peutils.py','ordlookup','capstone','ra2mix'):
        copy(site/name,usr/'lib'/py/name)
    for name in ('tcl8.6','tk8.6'):copy('/usr/share/tcltk/'+name,usr/'share'/name)
    compiler=Path(output('gcc-13','-print-prog-name=cc1'))
    for name,source in [('gcc','/usr/bin/gcc-13'),('cc1',compiler),
                        ('as','/usr/bin/as'),('ld','/usr/bin/ld.bfd')]:
        copy(source,usr/'bin'/name)
    (usr/'version').write_text(output('gcc-13','-v','-dumpfullversion')+'\n')
    gcc=Path(output('gcc-13','-print-libgcc-file-name')).parent
    inc=usr/'include'
    copy(gcc/'include',inc/'gcc')
    for name in ('i386-linux-gnu','asm-generic','linux','GL','KHR','SDL2',
                 'zconf.h','zlib.h','png.h','pnglibconf.h','pngconf.h'):
        copy(Path('/usr/include')/name,inc/name)
    for name in output('dpkg-query','-L','libc6-dev:amd64').splitlines():
        f=Path(name)
        if f.is_relative_to('/usr/include') and 'x86_64-linux-gnu' not in f.parts and f.is_file():
            copy(f,inc/f.relative_to('/usr/include'))
    for name in ('crtbegin.o','crtend.o','libgcc.a','libgcc_eh.a'):
        copy(gcc/'32'/name,usr/'link'/name)
    for name in ('crti.o','crtn.o','crt1.o','libc_nonshared.a','ld-linux.so.2'):
        copy(ARCH/name,usr/'link'/name)
    targets=['SDL2_ttf','SDL2','avformat','avcodec','avutil','swresample','png16','GL','m','c']
    libs=[ARCH/('lib'+l+'.so') for l in targets[:-1]]+[ARCH/'libc.so.6']
    names=[re.search(r'SONAME.*?\[(.*?)\]',output('readelf','-d',l))[1] for l in libs]
    (usr/'libraries').write_text('\n'.join(names)+'\n')
    paths=collect(usr,libs,True)
    for name,source in zip(names,libs):
        copy(source,usr/('link' if OS_LIBS.fullmatch(name) or DRIVERS.match(name) else 'lib32')/name)
        paths.add(source.resolve())
    paths.update(collect(usr,list((usr/'bin').iterdir())+list((usr/'lib'/py/'lib-dynload').glob('*.so')),False))
    packages={'gcc-13','gcc-13-base','libgcc-13-dev','lib32gcc-13-dev','binutils','binutils-x86-64-linux-gnu',
        'libc6','libc6-dev','linux-libc-dev','python3.12','libpython3.12-stdlib','python3-tk','tk8.6','tcl8.6',
        'fonts-ubuntu','fonts-liberation-sans-narrow','libgl-dev','libsdl2-dev','libpng-dev','zlib1g-dev'}
    owners=output('dpkg-query','-W','-f=${binary:Package} ${Version}\\n').splitlines()
    inventory=[]
    wanted={str(f) for f in paths}
    for name,version in (s.split(maxsplit=1) for s in owners):
        pkg=name.partition(':')[0]
        if pkg not in packages:
            listing=Path('/var/lib/dpkg/info')/(name+'.list')
            if not listing.is_file() or not wanted.intersection(listing.read_text(errors='replace').splitlines()):continue
        notice=Path('/usr/share/doc')/pkg/'copyright'
        if notice.exists(): copy(notice,usr/'licenses'/pkg/'copyright')
        inventory.append(name+' '+version)
    copy('/usr/share/common-licenses',usr/'licenses/common-licenses')
    (usr/'licenses/packages.txt').write_text('\n'.join(inventory)+'\n')

def payload(usr,cache,tag=None):
    data=usr/'payload'
    if data.exists():shutil.rmtree(data)
    for source,rel in package.app_files():
        if rel.startswith('cache/'):continue
        copy(source,data/rel)
    copy(HERE/'native.py',data/'app/packaging/appimage/native.py')
    (data/'app/packaging/release.txt').write_text(package.release_tag(tag)+'\n')
    for name in ('LiberationSansNarrow-Regular.ttf','LiberationSansNarrow-Bold.ttf','UbuntuMono-R.ttf'):
        folder='ubuntu' if name.startswith('Ubuntu') else 'liberation'
        copy(Path('/usr/share/fonts/truetype')/folder/name,data/'app/fonts'/name)
    for name in ('host.tar.xz','pcrecomp.tar.xz'):copy(cache/name,data/'cache'/name)
    for name in ('host','pcrecomp'):
        unpack(cache/(name+'.tar.xz'),usr/'upstream')
        for f in (usr/'upstream'/name).glob('*'):
            if f.name.startswith(('LICENSE','NOTICE')):copy(f,usr/'licenses'/name/f.name)
    shutil.rmtree(usr/'upstream')

def models(usr):
    with tempfile.TemporaryDirectory(dir=usr.parent.parent) as tmp:
        tmp=Path(tmp)
        for archive in sorted((HERE.parent/'geometry').glob('*.tar.xz')):
            unpack(archive,tmp/'meshes')
        assert len(list((tmp/'meshes').glob('*.aumesh')))>=532
        subprocess.run(['g++','-O2','-std=c++17',SRC/'studio/export.cpp','-o',tmp/'export'],check=True)
        with (usr/'fleet.dat').open('wb') as dst:
            subprocess.run([tmp/'export',tmp/'meshes'],stdout=dst,check=True)

def finish(app,cache,out):
    usr=app/'usr'
    for file in ('AppRun','aurora.desktop','aurora.svg'):copy(HERE/file,app/file)
    copy(HERE/'launch.py',usr/'launch.py')
    package.build_online(usr/'bin/aurora-online','linux')
    copy(HERE/'aurora.svg',app/'.DirIcon')
    (app/'AppRun').chmod(0o755)
    stub=runtime(cache)
    copy(cache/'uruntime.LICENSE',usr/'licenses/uruntime/LICENSE')
    manifest=app/'SHA256SUMS'
    with manifest.open('w') as stream:
        for f in sorted(app.rglob('*')):
            if f.is_symlink() or f.suffix.lower() in {'.mix','.exe','.dll','.sav','.yrm','.map','.mpr'} or f.name.startswith('recomp_0'):
                raise ValueError('Unexpected payload '+str(f))
            if f.is_file() and f!=manifest:print(digest(f),f.relative_to(app),sep='  ',file=stream)
    out.mkdir(parents=True,exist_ok=True)
    image=out/'Aurora-Preview-x86_64.AppImage'
    part=image.with_suffix('.part')
    part.unlink(missing_ok=True)
    subprocess.run(['mksquashfs',app,part,'-noappend','-all-root','-no-xattrs','-no-progress',
                    '-comp','zstd','-Xcompression-level','12','-b','1M','-offset',str(len(stub))],check=True)
    with part.open('r+b') as f:f.write(stub)
    part.chmod(0o755)
    subprocess.run([part,'--verify'],check=True)
    part.replace(image)
    image.with_suffix('.AppImage.sha256').write_text(digest(image)+'  '+image.name+'\n')
    print(image)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('out',type=Path)
    p.add_argument('--work',type=Path,default=SRC/'work/appimage')
    p.add_argument('--env',type=Path,default=SRC/'work/packages/env')
    p.add_argument('--step',choices=['prepare','pack','all'],default='all')
    p.add_argument('--release-tag',help='GitHub release tag, defaults to an exact Git tag')
    args=p.parse_args()
    cache=args.work.resolve()
    app=cache/'AppDir'
    cache.mkdir(parents=True,exist_ok=True)
    if args.step!='pack':
        if app.exists():raise SystemExit('Use an empty build folder or --step pack for an existing SDK')
        runtime(cache)
        dependencies.prepare(cache)
        sdk(app/'usr',args.env.resolve())
    # A cached SDK can predate the current meshes or exporter. Rebuild the
    # model library on every pack, including incremental --step pack runs.
    models(app/'usr')
    payload(app/'usr',cache,args.release_tag)
    if args.step!='prepare':finish(app,cache,args.out.resolve())
