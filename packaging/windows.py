"""Build the SDL/OpenGL host as a native i686 PE, with a POSIX-thread MinGW GCC."""
from concurrent.futures import ThreadPoolExecutor
import os, re, shutil, subprocess
from pathlib import Path

def adapt(source, out):
    s=source.read_text(encoding='utf-8')
    if source.name=='main.c':
        s=re.sub(r'static void on_fault\(.*?\n}\n', '', s, flags=re.S)
        s=re.sub(r'    signal\(SIGPIPE.*?\n    }\n', '', s, flags=re.S)
        s=s.replace('native Linux','native Windows / SDL')
        s='#include <fcntl.h>\n'+s.replace('int main(int argc, char **argv) {','''int main(int argc, char **argv) {
    _fmode = _O_BINARY;
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");''')
    if source.name=='gdidc.c':
        start=s.index('    char cmd[256];', s.index('const char *hle_font_file('))
        end=s.index('\n}',start)
        s=s[:start]+'''    const char *familyFile = strstr(family, "Mono") ? "cour" :
                            strstr(family,"Serif") ? "times" : "arial";
    snprintf(path,sizeof path,"%s/Fonts/%s%s.ttf", getenv("WINDIR") ? getenv("WINDIR") : "C:/Windows",
             familyFile, bold ? (italic ? "bi" : "bd") : (italic ? "i" : ""));
    return path;'''+s[end:]
    if source.name=='hle_path.c':
        s=s.replace('lstat(', 'stat(')
        s=s.replace("if (host[0] != '/')", "if (host[0] != '/' && !(host[0] && host[1]==':'))")
    if source.name=='kernel32_ext.c':
        s=s.replace('#include <sys/statvfs.h>','')
        s=re.sub(r'st\.st_([am])tim\.tv_sec, st\.st_\1tim\.tv_nsec',r'st.st_\1time, 0',s)
        s=s.replace('timegm(', '_mkgmtime(')
        s=re.sub(r'(gmtime|localtime)_r\(\&([^,]+), \&t\)', r'\1_s(&t, &\2)', s)
        s=s.replace("t.tm_gmtoff", "(_mkgmtime(&t)-now)").replace("O_CLOEXEC","_O_NOINHERIT")
        s=s.replace("UTIME_OMIT", "-1").replace("futimens(", "au_futimens(")
    s=re.sub(r'\bmkdir\((\w+), 0755\)',r'_mkdir(\1)',s)
    target=out/('win-'+source.name)
    target.write_text(s,encoding='utf-8')
    return target

def compile_windows(src, base, out, sdk, wraps):
    tool=Path(os.environ['PCRECOMP'])/'runtime'
    hle=tool/'win32hle'
    gen=base/'src/recomp/gen'
    port=src/'packaging/win'
    cc=os.environ.get('CC','gcc')
    obj=out/'obj'
    obj.mkdir(exist_ok=True)
    flags=[cc,'-std=gnu11','-Wno-error=implicit-function-declaration','-Wno-error=incompatible-pointer-types','-Wno-error=int-conversion','-O1','-msse2','-w','-fno-strict-aliasing','-fwrapv',
           '-DRECOMP_RETADDR=0u','-DRECOMP_LOCAL_REGS','-DRECOMP_FLAT_MEMORY',
           '-DSDL_MAIN_HANDLED','-DWIN32_LEAN_AND_MEAN','-DNOMINMAX']
    flags += ['-I'+str(x) for x in [gen,hle,tool/'recomp32',base/'src/linux',base/'src/runtime',
                                    sdk/'include',sdk/'include/SDL2',out,src,port]]
    files=sorted(gen.glob('*.c'))
    files+=sorted(f for f in hle.glob('*.c') if f.stem not in ('user32','screen','wsock32','bink'))
    files+=sorted((base/'src/linux').glob('*.c'))
    files+=[base/'src/runtime'/x for x in ('gameapi.c','queuefive.c')]
    files+=[src/'room.c',src/'battle.c',src/'aurora.c',port/'compat.c',port/'offline.c',port/'movies.c']
    files+=[out/x for x in ('voxel.c','user-aurora.c','screen-aurora.c')]
    def compile_one(f):
        target=obj/(f.name+'.o')
        if f.parent==gen and target.exists() and target.stat().st_mtime>f.stat().st_mtime:
            return target
        if f.name in ('main.c','kernel32_ext.c','hle_path.c','gdidc.c'):
            f=adapt(f,out)
        args=[] if f.parent==gen else ['-include',str(port/'compat.h'),'-O2']
        subprocess.run(flags+args+['-c',f,'-o',target],check=True)
        return target
    with ThreadPoolExecutor(min(8,os.cpu_count() or 2)) as pool:
        objects=list(pool.map(compile_one,files))
    print('Linking Aurora for Windows',flush=True)
    params=out/'link.rsp'
    params.write_text(''.join('"'+o.as_posix()+'"\n' for o in objects))
    command=[cc,'@'+str(params),'-o',out/'aurora.exe','-s','-mwindows',
             '-Wl,--image-base,0x003f0000,--disable-dynamicbase,--section-start,.auguest=0x00400000,--section-start,.text=0x00c10000,--large-address-aware,--stack,16777216',
             '-L'+str(sdk/'lib')]+wraps+['-lSDL2','-lSDL2_ttf','-lopengl32','-lpng16','-lz',
             '-lws2_32','-lwinpthread','-lm','-static-libgcc']
    subprocess.run(command,check=True)
    for name in ('SDL2.dll','SDL2_ttf.dll','libwinpthread-1.dll','libgcc_s_dw2-1.dll'):
        dep=sdk/'bin'/name
        if not dep.exists():
            dep=Path(shutil.which(cc)).parent/name
        if not dep.is_file() and name.startswith('lib'):
            # Cross compilers often keep runtime DLLs in the target library
            # directory, separate from the compiler's executable directory.
            filename=subprocess.check_output([cc,'-print-file-name='+name],text=True).strip()
            if filename and filename!=name:
                dep=Path(filename)
        if dep.is_file():
            shutil.copyfile(dep,out/name)
        elif name!='libgcc_s_dw2-1.dll':
            raise FileNotFoundError('Missing Windows runtime dependency '+name)
    config=out/'ra2.ini'
    if not config.exists():
        config.write_text('[present]\nscale=sharp\nfullscreen=1\nhdvoxels=1\n')
