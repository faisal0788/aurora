"""Run one two-player match using two local Linux QA clients.

Use the ordinary offscreen test data from tests/data.sh. Two separate game
directories avoid shared writes. Allow 4 GB on TMPDIR. The default mode
redirects LAN broadcasts to private loopback addresses in the test binary.
Set AURORA_AUDIT_TICKS to a multiple of 30 from 240 to 18000 for longer runs.
Set AURORA_TEST_ROUTE=direct, relay or failover to use two Aurora clients and a private
Preview 13 server through the real online transport. No LAN rewrite in this mode.
Set AURORA_TEST_BOTH=1 to use Aurora on the guest as well as the host.
"""
from contextlib import ExitStack
from pathlib import Path
import base64
import os
import re
import runpy
import secrets
import shutil
import subprocess
import sys
import tempfile
import time
from check_peers import compare
from room_paths import interrupted_link

ROOT = Path(__file__).resolve().parents[1]


def build():
    sys.argv = ['build.py', '--test']
    b = runpy.run_path(str(ROOT/'build.py'))
    runtime = Path(b['cc'][-1]).resolve().parent
    source = (runtime/'wsock32.c').read_text()
    old = 'if (!any) memcpy(&h->sin_addr, g + 6, 4);'
    if source.count(old) != 1:
        raise RuntimeError('Unknown IPX adapter')
    out = b['out']
    adapter = out/'loopback.c'
    adapter.write_text(source.replace(old, '''int peer = getenv("AURORA_TEST_HOST") ? 1 : 2;
    h->sin_addr.s_addr = htonl(0x7f000000u + (any ? peer : 3-peer));'''))
    link = b['link'].copy()
    slot = next(i for i, arg in enumerate(link) if arg.endswith('/win32hle/wsock32.c.o'))
    b['flags'].append('-I'+str(runtime))
    link[slot] = b['compile_unit'](adapter)
    exe = out/'check-loopback'
    link[link.index('-o')+1] = str(exe)
    subprocess.run(link+b['wraps']+['-lpng','-lGL','-s'], cwd=b['obj'], check=True)
    return exe


def main():
    os.chdir(ROOT)
    os.environ.pop('AURORA_BUILD_ROOT', None)
    os.environ.setdefault('YR_NATIVE', str(Path.home()/'Games/yuri-api-test/native-api'))
    subprocess.run(['bash','-ec','source tests/data.sh'], check=True)
    both = os.environ.get('AURORA_TEST_BOTH') == '1'
    duration = int(os.environ.get('AURORA_AUDIT_TICKS', '240'))
    if not 240 <= duration <= 18000 or duration % 30:
        raise SystemExit('Expected 240 to 18000 ticks in steps of 30')
    watchdog = 110 + duration//6
    route = os.environ.get("AURORA_TEST_ROUTE")
    if route:
        if route not in ("direct", "relay", "failover"):
            raise ValueError("Choose direct, relay or failover")
        both = True
        subprocess.run([sys.executable, "build.py", "--test"], check=True)
        exe = ROOT/"work/qa/check"
    else:
        exe = build()
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen', SDL_RENDER_DRIVER='opengl',
               SDL_AUDIODRIVER='dummy', AURORA_ART=str(ROOT/'summit.png'),
               AURORA_CHECK='1', AURORA_3D='1', HLE_NETTRACE='1', AURORA_SKIRMISH_AUDIT='1')
    for key in ('RA2_API_PORT','AURORA_OFF','STEPS','AURORA_TEST_HOST','AURORA_ROOM','AURORA_INVITE'):
        env.pop(key, None)
    logs = Path(tempfile.mkdtemp(prefix='network-', dir=ROOT/'work'))
    print('Recording to', logs, flush=True)
    actions = [
        ['--press','0xBB:1740@4','--press','0xBC:1416@28','--waitlog','Capture_Mouse@29','--move','555,342@30'],
        ['--select','0xBB:1353=1@15','--press','0xBB:1741@17','--press','0xBD:1439@22',
         '--waitlog','Capture_Mouse@23','--move','555,342@24']]
    with ExitStack() as files:
        tmp = Path(files.enter_context(tempfile.TemporaryDirectory(prefix='aurora-peers-')))
        clients = []
        if route:
            bridge = tmp/"online"
            subprocess.run(["go","build","-o",bridge,"."],cwd=ROOT/"online",check=True)
            server = subprocess.Popen([bridge,"serve","--listen","127.0.0.1:0"],
                                      stdout=subprocess.PIPE,text=True)
            files.callback(server.stdout.close)
            files.callback(server.wait)
            files.callback(server.terminate)
            endpoint = server.stdout.readline().split()[-1]
            endpoints = [endpoint, endpoint]
            if route == "failover":
                endpoints = files.enter_context(interrupted_link(endpoint, logs/"Host/state.txt"))
            env["AURORA_INVITE"] = base64.b32encode(secrets.token_bytes(16)).decode().rstrip("=")
        for i, name in enumerate(('Host', 'Guest')):
            path = logs/name
            path.mkdir()
            data = tmp/name
            shutil.copytree(ROOT/'work/qa-data', data)
            profile = Path(files.enter_context(tempfile.TemporaryDirectory(
                prefix='LAN'+name, dir=ROOT/'work/mods/yr')))
            cfg = (Path(env['YR_NATIVE'])/'game/RA2MD.INI').read_text()
            handle = ''.join(f'{ord(c):02x},' for c in name)
            for key, val in [('Handle',handle), ('Color',i+1), ('ScreenWidth',1280),
                             ('ScreenHeight',720), ('Play','no')]:
                cfg = re.sub('^'+key+'=.*$', f'{key}={val}', cfg, flags=re.M)
            (profile/'RA2MD.INI').write_text(cfg.replace('\n','\r\n'))
            args = [exe,'--game',data,'--run','--mod',profile.name,'--hd-voxels','--mute',
                    '--watchdog',str(watchdog),'--press','0xE2:1400@1', *actions[i]]
            settings = dict(env, AURORA_AUDIT=str(path/'state.txt'), SNAPS=str(path))
            if not i:
                settings['AURORA_TEST_HOST'] = '1'
            elif not both:
                settings['AURORA_OFF'] = '1'
            if route:
                args = [bridge, "host" if not i else "join", "--server", endpoints[i],
                        *(["--relay-only"] if route == "relay" and i else []), "--", *args]
            clients.append((args, settings, files.enter_context((path/'log').open('wb'))))
        procs = []
        try:
            for args, settings, log in clients:
                procs.append(subprocess.Popen(args, env=settings, stdout=log, stderr=subprocess.STDOUT,
                                              start_new_session=True))
                if route and len(procs) == 1:
                    deadline = time.monotonic()+12
                    while "[room] registered slot 1" not in (logs/"Host/log").read_text(errors="replace"):
                        if procs[0].poll() is not None or time.monotonic()>deadline:
                            raise RuntimeError(f"Host failed to register. See {logs}")
                        time.sleep(.05)
            if any(p.wait(timeout=watchdog+15) for p in procs):
                raise RuntimeError(f'A client failed. See {logs}')
        finally:
            for p in procs:
                if p.poll() is None:
                    os.killpg(p.pid, 9)
                    p.wait()
    compare(logs/'Host', logs/'Guest', both=both, duration=duration, route=route)


if __name__ == '__main__':
    main()
