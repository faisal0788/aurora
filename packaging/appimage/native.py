"""Compile the privately generated host with only the AppImage's SDK."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import json
import os
import subprocess


def compile_linux(src, host, out, sdk, wraps):
    runtime = Path(os.environ['PCRECOMP']) / 'runtime'
    hle = runtime / 'win32hle'
    gen = host / 'src/recomp/gen'
    linux = host / 'src/linux'
    system = host / 'src/runtime'
    tools = sdk / 'bin'
    linker = sdk / 'link'
    inc = sdk / 'include'
    obj = out / 'obj'
    obj.mkdir(exist_ok=True)
    flags = [tools/'gcc', '-B'+str(tools)+'/', '-m32', '-std=gnu17', '-pipe',
             '-fno-strict-aliasing', '-fwrapv', '-w', '-DNDEBUG',
             '-DRECOMP_RETADDR=0u', '-DRECOMP_LOCAL_REGS', '-DRECOMP_FLAT_MEMORY',
             '-DHLE_WITH_FFMPEG', '-nostdinc', '-DAU_BUNDLED_FONTS='+json.dumps(str(src/'fonts'))]
    flags += ['-I'+str(f) for f in (linux, system, gen, hle, runtime/'recomp32', src, out)]
    for folder in (inc/'gcc', inc/'SDL2', inc/'i386-linux-gnu', inc):
        flags += ['-isystem', folder]
    files = sorted(gen.glob('*.c'), key=lambda f: -f.stat().st_size)
    if not files:
        raise RuntimeError('Native code generation returned no C files')
    files += sorted(linux.glob('*.c')) + [system/'gameapi.c', system/'queuefive.c']
    files += sorted(f for f in hle.glob('*.c') if f.stem not in ('user32','screen','bink'))
    files += [src/'aurora.c',src/'room.c',src/'battle.c'] + [out/name for name in
             ('screen-aurora.c','user-aurora.c','bink-aurora.c','voxel.c')]
    # The generated game is independent of the art. Reuse only successfully
    # compiled objects for matching compiler, generator, headers and game.
    key = hashlib.sha256((host/'work/build-input').read_bytes())
    key.update((sdk/'version').read_bytes())
    key.update(Path(__file__).read_bytes())
    for f in sorted(gen.glob('*.h')):
        key.update(f.read_bytes())
    prefix = key.hexdigest()[:20]
    def compile_one(f):
        translated = f.parent == gen
        dest = obj/((prefix if translated else f.parent.name)+'-'+f.stem+'.o')
        if not translated or not dest.is_file():
            tmp = dest.with_suffix('.part')
            opt = ['-O1'] if translated else ['-O3','-msse2']
            subprocess.run(flags+opt+['-c',f,'-o',tmp], check=True, cwd=out)
            tmp.replace(dest)
        return dest
    parallel = min(len(os.sched_getaffinity(0)), 8)
    for path in ('/proc/meminfo','/sys/fs/cgroup/memory.max'):
        try:
            data = Path(path).read_text()
            available = int(data.split('MemAvailable:')[1].split()[0])*1024 if path.endswith('meminfo') else int(data)
            parallel = min(parallel, max(1, available//(1024**3)))
        except (OSError, ValueError, IndexError):
            pass
    with ThreadPoolExecutor(max_workers=parallel) as pool:
        objs = list(pool.map(compile_one, files))
    libs = (sdk/'libraries').read_text().splitlines()
    temp = out/'aurora.new'
    command = [tools/'ld', '-m', 'elf_i386', '-s', '--eh-frame-hdr',
               '-dynamic-linker', '/lib/ld-linux.so.2', '-o', temp,
               linker/'crt1.o',linker/'crti.o',linker/'crtbegin.o', *objs]
    for flag in wraps:
        command.extend(flag.removeprefix('-Wl,').split(','))
    command += ['--as-needed','-rpath-link',str(sdk/'lib32')+':'+str(linker)]
    command += [sdk/'lib32'/f if (sdk/'lib32'/f).is_file() else linker/f for f in libs]
    command += ['--start-group',linker/'libgcc.a',linker/'libgcc_eh.a',
                linker/'libc.so.6',linker/'libc_nonshared.a','--end-group',
                linker/'crtend.o',linker/'crtn.o']
    subprocess.run(command, check=True, cwd=out)
    temp.replace(out/'aurora')
