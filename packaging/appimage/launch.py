"""Read-only AppImage entry point. Keep all persistent files in XDG data."""
from pathlib import Path
import argparse
import fcntl
import hashlib
import os
import queue
import re
import shutil
import subprocess
import sys
import threading
import time

APP = Path(os.environ['AURORA_APPDIR'])
USR = APP/'usr'
PAYLOAD = USR/'payload'
sys.path.insert(0, str(PAYLOAD/'app'))
from packaging import setup, updater

def verify_image():
    for line in (APP/'SHA256SUMS').read_text().splitlines():
        expected,path=line.split('  ',1)
        with (APP/path).open('rb') as f:
            if hashlib.file_digest(f,'sha256').hexdigest()!=expected:
                raise RuntimeError('Damaged AppImage file '+path)
    import capstone, pefile, tkinter, ra2mix, blowfish
    print('Aurora AppImage verified. All bundled files match their checksums.')

def candidates():
    yield from setup.games()
    home=Path.home()
    for root in (home/'.steam/steam', home/'.local/share/Steam',
                 home/'.var/app/com.valvesoftware.Steam/.local/share/Steam'):
        try:
            paths=re.findall(r'"path"\s+"([^"]+)"',(root/'steamapps/libraryfolders.vdf').read_text())
        except (OSError,UnicodeError):
            continue
        for path in paths:
            if not Path(path).is_absolute():continue
            common=Path(path)/'steamapps/common'
            try:
                yield from (f for f in common.iterdir() if re.search('red alert|yuri',f.name,re.I))
            except OSError:
                continue

def find_game():
    for folder in candidates():
        try:setup.verify(folder)
        except (ValueError,OSError):continue
        return folder.resolve()

def preflight():
    if not Path('/lib/ld-linux.so.2').exists():
        raise RuntimeError('This PC needs 32-bit Linux application support. The x86 loader is missing.')
    # Use the host loader to check the actual 32-bit graphics stack.
    for lib in ('libGL.so.1','libSDL2-2.0.so.0','libavformat.so.60'):
        cmd=['/lib/ld-linux.so.2','--library-path',str(USR/'lib32'),'--list',lib]
        result=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
        if result.returncode or 'not found' in result.stdout:
            missing=[s.strip() for s in result.stdout.splitlines() if 'not found' in s]
            raise RuntimeError('Cannot load the 32-bit graphics or media libraries. Check your 32-bit OpenGL driver.\n'+
                               ('\n'.join(missing) or result.stdout[:380]))

def install(root, source, report):
    private=root/'runtime/host/game'
    if not private.exists():
        setup.verify(source)
        size=sum(f.stat().st_size for f in source.iterdir() if f.is_file() and f.suffix.lower() in
                 ('.mix','.yrm','.mpr','.map','.pkt','.csf','.fnt','.vqa','.bik'))
        if shutil.disk_usage(root).free<size+2*1024**3:
            raise RuntimeError('Free more disk space for the private game copy and build files.')
    (root/'.image-version').unlink(missing_ok=True)
    report('Preparing Aurora files …')
    shutil.copytree(PAYLOAD,root,dirs_exist_ok=True)
    script=root/'app/packaging/setup.py'
    cmd=[sys.executable,'-u',script,'--root',root,'--game',source]
    log=root/'logs/setup.log'
    with log.open('w') as stream:
        with subprocess.Popen(cmd,cwd=root,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                              text=True,errors='replace') as process:
            for line in process.stdout:
                stream.write(line)
                stream.flush()
                if line.endswith('...\n'):
                    report(line.strip())
            if process.wait():
                raise RuntimeError(f'Could not finish setup. See {log}')
    marker=root/'.image-version'
    marker.with_suffix('.new').write_text(version(root))
    marker.with_suffix('.new').replace(marker)
    report('Aurora is ready.')

def version(root):
    # Compiled-in paths are stable across AppImage downloads and mount names.
    return hashlib.sha256((APP/'SHA256SUMS').read_bytes()+os.fsencode(root)).hexdigest()

class Window:
    def __init__(self):
        import tkinter as tk
        from tkinter import ttk, filedialog, messagebox
        self.tk,self.picker,self.alert=tk,filedialog,messagebox
        w=self.win=tk.Tk()
        w.withdraw()
        w.title('Aurora  •  Linux preview')
        w.configure(bg='#101921',padx=32,pady=28)
        w.resizable(False,False)
        self.body=tk.Frame(w,bg='#101921')
        self.body.pack(fill='x')
        self.width=530
        self.text('A U R O R A     /     3 D    P R E V I E W',10,'#eab95b',True)
        self.heading=self.text('First launch',21,'#ffffff',True)
        self.info=self.text('Choose the folder containing gamemd.exe and the MIX files. Aurora will prepare a private copy and leave your original game and saves alone.',11,'#c9d6df')
        self.path=self.text('',10,'#94b5c8')
        self.path.config(width=64)
        self.row=tk.Frame(self.body,bg='#101921')
        self.row.pack(fill='x',pady=(12,0))
        self.go=self.button('Prepare and play',self.accept,True)
        self.button('Browse…',self.browse,False)
        self.bar=ttk.Progressbar(self.body,mode='indeterminate',length=self.width)
        self.selected=None
        self.decision=tk.IntVar()
        w.protocol('WM_DELETE_WINDOW',lambda:self.decision.set(-1))
    def text(self,value,size,color,bold=False):
        t=self.tk.Label(self.body,text=value,bg='#101921',fg=color,justify='left',anchor='w',
                        font=('Sans',size,'bold' if bold else 'normal'),wraplength=self.width)
        t.pack(anchor='w',pady=(0,12))
        return t
    def button(self,caption,action,primary):
        b=self.tk.Button(self.row,text=caption,bg='#f4be60' if primary else '#294354',
                         fg='#101921' if primary else '#ffffff',font=('Sans',11,'bold'),
                         relief='flat',padx=20,pady=9,command=action)
        b.pack(side='right',padx=4)
        return b
    def browse(self):
        path=self.picker.askdirectory(parent=self.win,title="Select your Yuri's Revenge folder",mustexist=True)
        if path:
            try:setup.verify(Path(path))
            except (OSError,ValueError) as exc:
                self.error(exc)
                return
            self.selected=Path(path)
            self.path.config(text=path)
            self.go.config(state='normal')
    def accept(self):
        self.decision.set(1)
    def choose(self,folder,setup_only):
        self.selected=folder
        self.path.config(text=str(folder) if folder else 'No compatible installation found automatically.')
        if setup_only:self.go.config(text='Prepare game')
        if not folder:self.go.config(state='disabled')
        self.win.deiconify()
        self.win.wait_variable(self.decision)
        if self.decision.get()!=1:raise SystemExit(0)
        return self.selected
    def prepare(self,root,source):
        self.row.pack_forget()
        self.bar.pack(fill='x',pady=(8,6))
        self.bar.start(14)
        self.heading.config(text='Preparing your game')
        self.info.config(text='The first build can take several minutes. Next time, open this same AppImage to play.')
        self.win.protocol('WM_DELETE_WINDOW',self.win.iconify)
        self.win.deiconify()
        messages=queue.Queue()
        def run():
            try:install(root,source,messages.put)
            except Exception as exc:messages.put(exc)
            finally:messages.put(None)
        started=time.monotonic()
        self.elapsed=self.text('',10,'#eab95b')
        threading.Thread(target=run).start()
        while True:
            seconds=int(time.monotonic()-started)
            self.elapsed.config(text=f'Elapsed   {seconds//60} min {seconds%60:02d} sec')
            self.win.update()
            try:item=messages.get(timeout=.05)
            except queue.Empty:continue
            if item is None:break
            if isinstance(item,Exception):raise item
            self.path.config(text=item)
        self.win.withdraw()
    def error(self,e):
        self.alert.showerror('Aurora Preview',str(e),parent=self.win)

def main():
    parser=argparse.ArgumentParser(prog='Aurora-Preview-x86_64.AppImage',description='Set up and play Aurora.')
    parser.add_argument('--game',type=Path,help='Folder with your own compatible gamemd.exe and archives')
    parser.add_argument('--verify',action='store_true',help='Check all packaged files without setting up a game')
    parser.add_argument('--check',action='store_true',help='Check host dependencies and game detection only')
    parser.add_argument('--check-updates',action='store_true',help='Check GitHub for a newer AppImage without installing')
    parser.add_argument('--update-only',action='store_true',help='Update an existing profile without starting a game')
    parser.add_argument('--online',action='store_true',help='Create or join a private room')
    parser.add_argument('--setup-only',action='store_true',help='Prepare the local build without launching')
    parser.add_argument('--no-gui',action='store_true',help='Print progress to the terminal')
    args,forward=parser.parse_known_args()
    if args.verify:
        verify_image()
        return 0
    root=updater.appimage_root().expanduser().resolve()
    private=root/'runtime/host/game'
    binary=root/'work/aurora/aurora'
    if args.check:
        preflight()
        source=args.game or (private if private.exists() else find_game())
        if not source:raise ValueError('No compatible game found. Choose a folder on first launch or use --game.')
        setup.verify(source)
        print('Linux runtime and game files detected at',source)
        return 0
    ui=None
    if not args.no_gui and os.getenv('DISPLAY'):
        try:ui=Window()
        except Exception as exc:print('Graphical setup unavailable:',exc,file=sys.stderr)
    try:
        preflight()
        root.mkdir(parents=True,exist_ok=True,mode=0o700)
        lock=(root/'.lock').open('a')
        try:fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:raise RuntimeError('Aurora is already running or preparing this profile.')
        (root/'logs').mkdir(exist_ok=True)
        stamp=root/'.image-version'
        if args.game:
            setup.verify(args.game)
            if private.exists():print('Using the existing private game copy in',private)
        if private.exists():setup.verify(private)
        needed=not (stamp.is_file() and stamp.read_text()==version(root) and private.is_dir() and
                    os.access(binary,os.X_OK) and (binary.parent/'fleet.dat').is_file() and
                    (root/'app/summit.png').is_file() and (root/'work/tiles.dat').is_file())
        if needed:
            source=private if private.exists() else (args.game.resolve() if args.game else find_game())
            if ui and not private.exists() and not args.game:source=ui.choose(source,args.setup_only)
            if not source:raise RuntimeError('Select your game with --game "/path/to/Red Alert 2".')
            if ui:ui.prepare(root,source)
            else:install(root,source,print)
        if args.setup_only:return 0
        env=dict(os.environ,LD_LIBRARY_PATH=str(USR/'lib32'),AURORA_3D='1',
                 AURORA_ART=str(root/'app/summit.png'),SDL_RENDER_DRIVER='opengl')
        log=root/'logs/play.log'
        cmd=[binary,'--run','--game',private,'--mod','Aurora',*forward]
        if args.online:
            if ui:
                ui.win.destroy()
                ui=None
            rc=subprocess.call([USR/'bin/aurora-online','play','--',*cmd],cwd=root,env=env,pass_fds=(lock.fileno(),))
        else:
            with log.open('wb') as output:
                rc=subprocess.call(cmd,cwd=root,env=env,stdout=output,stderr=subprocess.STDOUT,pass_fds=(lock.fileno(),))
        if rc:raise RuntimeError(f'Aurora stopped with code {rc}. See {log}')
        return 0
    except Exception as exc:
        if ui:ui.error(exc)
        raise
    finally:
        if ui:ui.win.destroy()

def launch():
    args=sys.argv[1:]
    if '--verify' in args or '--help' in args or '-h' in args:
        return main()
    tag=(PAYLOAD/'app/packaging/release.txt').read_text().strip()
    return updater.Launcher(updater.appimage_root(), 'appimage', args).run(tag, main)

if __name__=='__main__':
    try:sys.exit(launch())
    except Exception as exc:
        print('Aurora:',exc,file=sys.stderr)
        sys.exit(1)
