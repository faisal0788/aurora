"""Collect only build tools and host sources from pinned upstream Git objects."""
import argparse, os, re, subprocess, tarfile, tempfile
from pathlib import Path
from io import BytesIO
ROOT = Path(__file__).resolve().parent
COMPONENTS = {
    'host': ('redalert2-recomp', '3cdf92810482f19aa6475bc98ee2233cf91e3005',
             r'LICENSE|NOTICE.md|CMakeLists.txt|cmake/linux-i386.cmake|run_lift.py|src/linux/[a-z]+\.[hc]|src/runtime/(?:hdvox\.[ch]|resolutions.h|queuefive.c)'),
    'pcrecomp': ('pcrecomp', 'e3c9e025a9093242487c96b47eec321792dc0928',
                  r'LICENSE|NOTICE|LICENSES/blast-zlib.txt|runtime/(?:win32hle|recomp32)/(?!.*_selftest)[a-zA-Z_0-9]+\.[ch]|tools/(?:cpp/rtti|pe/(?:pe_analyze|merge_names)|disasm/disasm32|lift/(?:generate|lift32(?:_cpu|_sse)?|name_lift|eh32|recover|translator))\.py')
}
def source(name, destination, repo):
    project, pin, pattern = COMPONENTS[name]
    if not repo:
        repo = destination / 'fetch'
        subprocess.run(['git','init','-q',repo],check=True)
        subprocess.run(['git','-C',repo,'fetch','--depth=1','--no-tags',f'https://github.com/sp00nznet/{project}.git',pin],check=True)
    def git(*args):
        return subprocess.check_output(['git','-C',repo,*args])
    files = sorted(p for p in git('ls-tree','-r','--name-only',pin).decode().splitlines()
                   if re.fullmatch(pattern,p))
    for path in files:
        out = destination / name / path
        out.parent.mkdir(exist_ok=True,parents=True)
        out.write_bytes(git('show',pin+':'+path))
    subprocess.run(['patch','-s','--batch','-p1','-i',ROOT/(name+'.patch')],cwd=destination/name,check=True)
def prepare(destination):
    with tempfile.TemporaryDirectory() as tmp:
        for name, env in [('host','YR_NATIVE'),('pcrecomp','PCRECOMP')]:
            d = Path(tmp)/name
            d.mkdir()
            source(name,d,os.getenv(env))
            with tarfile.open(destination/(name+'.tar.xz'),'w:xz',preset=6) as tar:
                for p in sorted((d/name).rglob('*')):
                    if p.is_file():
                        info=tarfile.TarInfo(p.relative_to(d).as_posix())
                        data=p.read_bytes()
                        info.size=len(data)
                        info.mode=0o644
                        tar.addfile(info,BytesIO(data))
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    prepare(args.out)
