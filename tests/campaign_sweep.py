"""Exercise the 14 campaign openings on a 1080p QA build with private game data."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MISSIONS = ('ALL01UMD ALL02UMD ALL03UMD ALL04DMD ALL05UMD ALL06UMD ALL07SMD '
            'SOV01UMD SOV02SMD SOV03UMD SOV04DMD SOV05UMD SOV06LMD SOV07TMD').split()
STEPS = """ffff 1300 !start
ffff 850 ^Right
ffff 420 ^=
ffff 920 !orbit
ffff 260 ^0
ffff 1200 H
ffff 14000 !mission
ffff 600 ^Left
ffff 1800 ^Down
ffff 12000 !later
ffff 600 #
"""


def run_mission(exe, name, data, logs, profile, save=None, host_only=False):
    logdir = logs / name
    logdir.mkdir()
    steps = logdir / 'steps'
    intro = ''
    controls = ['--waitlog', 'Capture_Mouse@1', '--move', '555,342@1']
    if save:
        controls = ['--press', '0xE2:1667@1', '--press', '0x100:1673@2',
                    '--select', '0xB7:1317=0@3', '--press', '0xB7:1039@4',
                    '--waitlog', 'Capture_Mouse@5', '--move', '555,342@6']
    else:
        # Only the campaign entry point changes. All maps and events come
        # from the installed data. Escape skips the introductory video.
        entry = '[Battles]\n1=ALL1\n2=SOV1\n'
        for key in ('ALL1', 'SOV1'):
            entry += f'[{key}]\nCD=2\nScenario={name}.MAP\nDescription=DESC:{key}\n'
        (profile / 'battlemd.ini').write_bytes(entry.replace('\n', '\r\n').encode())
        y = 201 if name.startswith('ALL') else 756
        intro = (f'e2 730 Return\n100 910 *320,577\n94 1120 !choices\n'
                 f'94 320 *653,{y}\n0 1250 Escape\n')
    steps.write_text(intro + STEPS)
    with tempfile.TemporaryDirectory(prefix='aurora-mission-') as path:
        copy = Path(path)
        shutil.copytree(data, copy, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('*.[sS][aA][vV]', 'SavesDir'))
        if save:
            shutil.copyfile(save, copy / save.name)
        env = dict(os.environ, SNAPS=str(logdir), STEPS=str(steps),
                   AURORA_ART=str(ROOT / 'summit.png'), AURORA_CHECK='1',
                   AURORA_3D='1', AURORA_MATCH_TRACE='1', AURORA_QUALITY='economy',
                   SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='opengl')
        for key in ('RA2_API_PORT', 'AURORA_OFF', 'AURORA_AUDIT'):
            env.pop(key, None)
        if host_only:
            env['AURORA_OFF'] = '1'
        with (logdir / 'log').open('wb') as log:
            proc = subprocess.run([exe, '--game', copy, '--run', '--mod', profile.name,
                                   '--hd-voxels', '--mute', '--watchdog', '220', *controls],
                                  env=env, stdout=log, stderr=subprocess.STDOUT, timeout=250)
        # Verify the actual mission from its autosave, even if the menu
        # silently ignored an unavailable scenario and started mission one.
        loaded = save or any(f.stem.upper() == name and f.suffix.lower() == '.sav'
                             for f in copy.iterdir())
    return verify(logdir, loaded and proc.returncode == 0, host_only)


def verify(logdir, loaded, host_only):
    text = (logdir / 'log').read_text(errors='replace')
    # The host-only control does not run the renderer's frame observer.
    pattern = r'^\[record\].* game frame (\d+)' if host_only else r'^\[test\] frame (\d+)'
    frames = [int(t) for t in re.findall(pattern, text, re.M) if int(t) > 0]
    ok = (loaded and '[test] PASSED' in text and len(frames) > 1
          and frames[-1] - frames[0] >= 80 and (host_only or '[land]' in text)
          and not re.search('error=[1-9a-f]|invalid actor span|link failed', text)
          and all((logdir / (s + '.bmp')).is_file() for s in ['start', 'orbit', 'mission', 'later']))
    print(logdir.name, 'PASS' if ok else 'FAIL', 'ticks', frames[:1], frames[-1:], flush=True)
    return ok


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, default=ROOT / 'work/qa/check')
    select = parser.add_mutually_exclusive_group()
    select.add_argument('--side', choices=['ALL', 'SOV'])
    select.add_argument('--missions', nargs='+', choices=MISSIONS)
    parser.add_argument('--host-only', action='store_true', help='compare with Aurora disabled')
    parser.add_argument('--save-dir', type=Path, help='test existing saves instead of fresh starts')
    args = parser.parse_args()
    host = Path(os.environ.get('YR_NATIVE', Path.home() / 'Games/yuri-api-test/native-api'))
    data = host / 'game'
    names = args.missions or [s for s in MISSIONS if s.startswith(args.side or '')]
    saves = {}
    if args.save_dir:
        saves = {f.stem.upper(): f for f in args.save_dir.iterdir() if f.suffix.lower() == '.sav'}
        missing = set(names) - saves.keys()
        if missing:
            parser.error('Missing saves for ' + ', '.join(sorted(missing)))
    logs = Path(tempfile.mkdtemp(prefix='campaign-', dir=ROOT / 'work'))
    print('Recording to', logs, flush=True)
    ini = (data / 'RA2MD.INI').read_text(encoding='latin-1')
    for key, value in [('ScreenWidth', 1280), ('ScreenHeight', 720), ('Play', 'no'), ('GameSpeed', 0)]:
        ini = re.sub('^' + key + '=.*', key + '=' + str(value), ini, flags=re.M)
    failed = []
    exe = args.exe.resolve()
    for name in names:
        with tempfile.TemporaryDirectory(prefix='Mission', dir=exe.parents[1] / 'mods/yr') as mod:
            profile = Path(mod)
            (profile / 'RA2MD.INI').write_bytes(ini.replace('\n', '\r\n').encode('latin-1'))
            try:
                ok = run_mission(exe, name, data, logs, profile, saves.get(name), args.host_only)
            except subprocess.TimeoutExpired:
                ok = False
            if not ok:
                failed.append(name)
    if failed:
        raise SystemExit('Review ' + ', '.join(failed))


if __name__ == '__main__':
    main()
