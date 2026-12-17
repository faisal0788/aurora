"""Build a private Aurora installation using one local copy of Yuri's Revenge."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile
import urllib.request

SRC=Path(__file__).resolve().parents[1]
WINDOWS=os.name=='nt'
REQUIRED={'gamemd.exe','ra2.mix','ra2md.mix','language.mix','langmd.mix','multimd.mix','blowfish.dll'}
GCC_URL='https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-msvcrt-r3/winlibs-i686-posix-dwarf-gcc-16.2.0-mingw-w64msvcrt-14.0.0-r3.zip'
GCC_SHA='805d3e022d005fe05a4bd53d80fef72fbb1f2ed8db6e14d51b6fa227980ffa8a'

def games():
    home=Path.home()
    if os.getenv('YR_NATIVE'): yield Path(os.environ['YR_NATIVE'])/'game'
    yield home/'Games/yuri-api-test/native-api/game'
    yield home/'Games/redalert2-recomp/game'
    yield home/'Games/Red Alert 2'
    roots=[home/'.steam/steam',home/'.local/share/Steam',home/'.var/app/com.valvesoftware.Steam/.local/share/Steam']
    if WINDOWS:
        for prefix in ('ProgramFiles(x86)','ProgramFiles','ProgramW6432'):
            if prefix not in os.environ: continue
            folder=Path(os.environ[prefix])
            roots.append(folder/'Steam')
            for vendor in ('EA Games','Origin Games'):
                for name in ('Command and Conquer Red Alert II','Command and Conquer Red Alert II and Yuri’s Revenge','Red Alert 2'):
                    yield folder/vendor/name
        yield Path('C:/Westwood/RA2')
        yield Path('C:/Games/Red Alert 2')
    for root in roots:
        common=root/'steamapps/common'
        if common.is_dir():
            yield from (d for d in common.iterdir() if 'red alert' in d.name.lower() or 'yuri' in d.name.lower())

def verify(folder):
    files={p.name.lower():p for p in folder.iterdir() if p.is_file()}
    missing=REQUIRED-files.keys()
    if WINDOWS and 'binkw32.dll' not in files: missing.add('binkw32.dll')
    if missing: raise ValueError('Missing '+', '.join(sorted(missing))+' in '+str(folder))
    with files['gamemd.exe'].open('rb') as f:
        header=f.read(64)
        if len(header)!=64 or header[:2]!=b'MZ': raise ValueError('Invalid gamemd.exe')
        f.seek(struct.unpack_from('<I',header,60)[0])
        pe=f.read(12)
        if len(pe)!=12 or pe[:4]!=b'PE\0\0' or struct.unpack_from('<I',pe,8)[0]!=0x3bdf544e:
            raise ValueError("Aurora requires the Yuri's Revenge 1.001 gamemd.exe build supported by redalert2-recomp.")
    return files

def choose(given):
    if given:
        verify(given)
        return given
    for d in games():
        try: verify(d)
        except (ValueError,OSError): continue
        return d
    if not WINDOWS and shutil.which('zenity') and os.getenv('DISPLAY'):
        result=subprocess.run(['zenity','--file-selection','--directory',"--title=Choose your Yuri's Revenge folder"],text=True,stdout=subprocess.PIPE)
        if result.returncode: raise SystemExit('Cancelled.')
        return choose(Path(result.stdout.strip()))
    if not sys.stdin.isatty(): raise SystemExit('Supply --game with the directory containing gamemd.exe and the MIX archives.')
    return choose(Path(input("Path to the folder containing gamemd.exe: ").strip().strip('"')))

def copy_game(source, dest):
    if dest.exists():
        verify(dest)
        print('Keeping the existing game profile.')
        return
    files=verify(source)
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        profile=Path(tmp)/'game'
        profile.mkdir()
        for name,f in files.items():
            if name in ('gamemd.exe','blowfish.dll') or (WINDOWS and name=='binkw32.dll') or f.suffix.lower() in ('.mix','.yrm','.mpr','.map','.pkt','.csf','.fnt','.vqa','.bik'):
                shutil.copyfile(f,profile/name)
        (profile/'RA2MD.INI').write_bytes(b'[Intro]\r\nPlay=no\r\n[Video]\r\nAllowHiResModes=yes\r\nScreenWidth=1280\r\nScreenHeight=720\r\n')
        verify(profile)
        profile.rename(dest)

def multiplayer_name(raw, fallback):
    """Preserve other settings, encoding, custom names and line endings."""
    lines=raw.splitlines(keepends=True)
    start=None
    newline=b'\r\n' if b'\r\n' in raw else b'\n'
    for i,line in enumerate(lines):
        if line.strip().lower()==b'[multiplayer]':
            start=i+1
            break
    if start is not None:
        for i in range(start,len(lines)):
            line=lines[i]
            if line.lstrip().startswith(b'['):
                break
            key,sep,value=line.partition(b'=')
            if sep and key.strip().lower()==b'handle':
                try:
                    name=bytes(int(c,16) for c in value.strip().split(b',') if c.strip())
                except ValueError:
                    return raw
                if name.strip(b' \0').lower() not in (b'',b'[new player]'):
                    return raw
                lines[i]=b'Handle='+fallback+newline
                return b''.join(lines)
    if raw and not raw.endswith((b'\n',b'\r')):
        lines[-1]+=newline
    entry=b'Handle='+fallback+newline
    if start is None:
        lines.extend([b'[MultiPlayer]'+newline,entry])
    else:
        lines.insert(start,entry)
    return b''.join(lines)

def prepare_names(root):
    # The host can read the base file before mounting the mod profile.
    # Change only placeholders in the two private installation copies.
    name='Ace'+os.urandom(3).hex().upper()[:5]
    fallback=''.join(f'{ord(c):02x},' for c in name).encode('ascii')
    for path in (root/'runtime/host/game/RA2MD.INI', root/'work/mods/yr/Aurora/RA2MD.INI'):
        if not path.is_file() or path.resolve()!=path:
            continue
        raw=path.read_bytes()
        updated=multiplayer_name(raw,fallback)
        if updated!=raw:
            with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as output:
                output.write(updated)
            Path(output.name).replace(path)

def windows_compiler(root):
    tools=root/'toolchain'
    compiler=tools/'mingw32/bin/gcc.exe'
    if not compiler.is_file():
        tools.mkdir(parents=True,exist_ok=True)
        archive=tools/'gcc.zip'
        if not archive.exists():
            print('Downloading WinLibs GCC for this installation (271 MiB)...',flush=True)
            part=archive.with_suffix('.part')
            with urllib.request.urlopen(GCC_URL,timeout=120) as response,part.open('wb') as out:
                shutil.copyfileobj(response,out)
            part.replace(archive)
        with archive.open('rb') as f:
            if hashlib.file_digest(f,'sha256').hexdigest()!=GCC_SHA:
                archive.unlink()
                raise RuntimeError('Compiler download did not match the pinned SHA-256.')
        with zipfile.ZipFile(archive) as z: z.extractall(tools)
        archive.unlink()
    os.environ['PATH']=str(compiler.parent)+os.pathsep+os.environ['PATH']
    os.environ['CC']=str(compiler)
    os.environ['AURORA_WINDOWS']=str(root/'sdk')

def unpack(archive, folder):
    with tarfile.open(archive) as tar:
        for entry in tar:
            if not entry.isfile() or '..' in Path(entry.name).parts or Path(entry.name).anchor:
                raise ValueError('Unexpected entry in '+str(archive))
            path=folder/entry.name
            path.parent.mkdir(exist_ok=True,parents=True)
            data=tar.extractfile(entry).read()
            if not path.is_file() or path.read_bytes()!=data: path.write_bytes(data)

def run_build(root,given):
    root=root.resolve()
    portable=os.environ.get('AURORA_APPDIR')
    runtime=root/'runtime'
    cache=root/'cache'
    work=root/'work'
    host=runtime/'host'
    game=host/'game'
    pc=runtime/'pcrecomp'
    logs=root/'logs'
    logs.mkdir(exist_ok=True,parents=True)
    def run(stage,*cmd,cwd=host):
        print(stage.replace('-',' ').capitalize()+' ...',flush=True)
        log=logs/(stage+'.log')
        with log.open('wb') as dst:
            env=None
            if portable and stage=='testing-startup':
                env=dict(os.environ,LD_LIBRARY_PATH=str(Path(portable)/'usr/lib32'))
            rc=subprocess.call([str(arg) for arg in cmd],cwd=cwd,stdout=dst,stderr=subprocess.STDOUT,env=env)
        if rc:
            print(log.read_bytes()[-1800:].decode(errors='replace'),file=sys.stderr)
            raise SystemExit(f'Installation stopped. See {log}')
    source=game if game.exists() else choose(given)
    print('Using',source,flush=True)
    copy_game(source,game)
    prepare_names(root)
    if not (game/'aubay.yro').exists():
        shutil.copyfile(SRC/'maps/aubay.yro',game/'aubay.yro')
    if WINDOWS: windows_compiler(root)
    os.environ.update(PCRECOMP=str(pc),YR_NATIVE=str(host),AURORA_BUILD_ROOT=str(work),PYTHONUTF8='1')
    for name in ('host','pcrecomp'): unpack(cache/(name+'.tar.xz'),runtime)
    print('Preparing the Aurora model library ...',flush=True)
    if portable:
        dest=work/'aurora/fleet.dat'
        dest.parent.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(Path(portable)/'usr/fleet.dat',dest.with_suffix('.tmp'))
        dest.with_suffix('.tmp').replace(dest)
    else:
        for file in sorted((cache/'geometry').glob('*.tar.xz')):
            unpack(file,work/'mesh-edits')
        if len(list((work/'mesh-edits').glob('*.aumesh')))<532:
            raise SystemExit('Model pack is incomplete.')
    stage=host/'work'
    stage.mkdir(exist_ok=True)
    py=sys.executable
    exe=game/'gamemd.exe'
    key=hashlib.sha256()
    for file in [exe,cache/'host.tar.xz',cache/'pcrecomp.tar.xz']:
        key.update(file.read_bytes())
    stamp=stage/'build-input'
    generated=host/'src/recomp/gen/recomp_funcs.h'
    if not stamp.exists() or stamp.read_text()!=key.hexdigest() or not generated.exists():
        run('reading-classes',py,pc/'tools/cpp/rtti.py',exe,'-o','work/rtti.json','--seeds','work/rtti_seeds.json')
        run('analyzing-game',py,pc/'tools/disasm/disasm32.py',exe,'-o','work/functions.json','--seed-functions','work/rtti_seeds.json')
        run('generating-native-code',py,'run_lift.py','--all','--target','gamemd')
        if b'TechnoClass__virtual_68' not in generated.read_bytes():
            raise SystemExit('Missing rendering hooks. See '+str(logs/'generating-native-code.log'))
        stamp.write_text(key.hexdigest())
    if not (work/'tiles.dat').is_file():
        run('sampling-terrain',py,SRC/'packaging/tiles.py',game,work/'tiles.tmp')
        (work/'tiles.tmp').replace(work/'tiles.dat')
    if not WINDOWS and not portable:
        run('configuring-host','cmake','-S','.','-B','build-linux','-G','Ninja','-DCMAKE_TOOLCHAIN_FILE=cmake/linux-i386.cmake',
            '-DPCRECOMP='+str(pc),'-DCMAKE_BUILD_TYPE=Release','-DGEN_OPT=-O1')
        run('compiling-game','cmake','--build','build-linux','--parallel',min(os.cpu_count() or 2,8))
    run('building-aurora',py,SRC/'build.py',cwd=SRC)
    binary=work/'aurora'/('aurora.exe' if WINDOWS else 'aurora')
    run('testing-startup',binary,'--game',game,cwd=binary.parent)
    print('Aurora preview installed.',flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--game',type=Path)
    parser.add_argument('--root',type=Path,default=SRC.parent)
    parser.add_argument('--detect',action='store_true')
    args=parser.parse_args()
    if args.detect:
        for candidate in games():
            try: verify(candidate)
            except (OSError,ValueError): continue
            print(candidate)
            break
    else:
        run_build(args.root,args.game)
