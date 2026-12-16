"""Run a large eight-player skirmish in a temporary QA profile, or check an existing run."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def verify(folder):
    # Only the first eight houses belong to players. Civilians, scenery
    # and structures must not satisfy the starting force requirement.
    records = []
    selected = 0
    result = False
    errors = []
    with (folder / 'log').open(errors='replace') as log:
        for line in log:
            if line.startswith('[match]'):
                parts = line.split()
                tick, house, local, defeated, count, sites = (int(parts[i]) for i in (1, 3, 5, 7, 9, 11))
                if house < 8:
                    records.append((tick, house, local, defeated, count - sites, sites))
            if line.startswith('[test] frame ') and ' selected ' in line:
                selected = max(selected, int(line.split(' selected ')[1].split()[0]))
            if re.search(r'error=[1-9a-f]|invalid actor span|link failed|\[watchdog\]|=== fault', line):
                errors.append(line[:160])
            result |= line.startswith('[test] PASSED')
    if not records:
        raise ValueError('No player counts in ' + str(folder))
    start = {h: n for tick, h, _, _, n, _ in records if tick == records[0][0]}
    if len(start) != 8 or min(start.values()) == 0 or sum(start.values()) < 500:
        raise ValueError(f'Check lobby.bmp and the map index. Opening armies {start}')
    if not selected or not any(me and sites for _, _, me, _, _, sites in records):
        raise ValueError('No local deployment or group selection')
    if errors or not result or not (folder / 'result.bmp').is_file():
        raise ValueError(f'Incomplete match in {folder}. {errors[:2]}')
    if not any(lost for _, _, _, lost, _, _ in records):
        raise ValueError('Results without a recorded defeat')
    print(f'{sum(start.values())} starting units across eight players. '
          f'Largest selection {selected}. Last observed match tick {records[-1][0]}.')


def run(exe, index, timeout):
    import ra2mix

    host = Path(os.environ.get('YR_NATIVE', Path.home() / 'Games/yuri-api-test/native-api'))
    folder = Path(tempfile.mkdtemp(prefix='armies-', dir=ROOT / 'work'))
    print('Recording to', folder, flush=True)
    with tempfile.TemporaryDirectory(prefix='aurora-armies-') as tmp, \
            tempfile.TemporaryDirectory(prefix='Army', dir=exe.parents[1] / 'mods/yr') as mod:
        game, profile = Path(tmp), Path(mod)
        shutil.copytree(host / 'game', game, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('*.[sS][aA][vV]', 'SavesDir'))
        # Change starting counts only, exclusively in the temporary copy.
        archive = next(f for f in game.iterdir() if f.name.lower() == 'ra2md.mix')
        rules = ra2mix.read(mix_data=ra2mix.read(str(archive))['localmd.mix'])['rulesmd.ini']
        for key, value in [(b'MinUnitCount', b'65'), (b'UnitCount', b'70'), (b'MaxUnitCount', b'80')]:
            rules, changes = re.subn(b'(?m)^' + key + b'=[0-9]+', key + b'=' + value, rules)
            if changes != 1:
                raise ValueError(f'Unexpected starting count settings for {key!r}')
        (game / 'rulesmd.ini').write_bytes(rules)
        ini = (game / 'RA2MD.INI').read_text(encoding='latin-1')
        options = dict(ScreenWidth=1280, ScreenHeight=720, Play='no', Side='Americans',
                       Color=2, GameMode=1, GameSpeed=0, ScenIndex=index, UnitCount=70, ShortGame='yes')
        for i in range(1, 8):
            options[f'Slot0{i}'] = '4,-2,-2'
        for key, value in options.items():
            ini = re.sub('^' + key + '=.*', key + '=' + str(value), ini, flags=re.M)
        (profile / 'RA2MD.INI').write_bytes(ini.replace('\n', '\r\n').encode('latin-1'))
        env = dict(os.environ, SNAPS=str(folder), STEPS=str(ROOT / 'tests/armies'),
                   AURORA_CHECK='1', AURORA_3D='1', AURORA_ART=str(ROOT / 'summit.png'),
                   AURORA_MATCH_TRACE='1', SDL_VIDEODRIVER='offscreen',
                   SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='opengl')
        for key in ('RA2_API_PORT', 'AURORA_OFF', 'AURORA_AUDIT'):
            env.pop(key, None)
        env.setdefault('AURORA_QUALITY', 'economy')
        env.setdefault('AURORA_NATIVE_AA', '1')
        env.setdefault('AURORA_FIELD_WIDTH', '960')
        with (folder / 'log').open('wb') as out:
            subprocess.run([exe, '--game', game, '--run', '--mod', profile.name,
                            '--hd-voxels', '--mute', '--watchdog', str(timeout),
                            '--waitlog', 'Capture_Mouse@1', '--move', '555,342@1'],
                           env=env, stdout=out, stderr=subprocess.STDOUT, timeout=timeout+30, check=True)
    return folder


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, default=ROOT / 'work/qa/check')
    parser.add_argument('--map-index', type=int, default=166, help='Irvine in the standard QA map list')
    parser.add_argument('--timeout', type=int, default=2400)
    parser.add_argument('--check', type=Path, help='verify logs from an existing run')
    args = parser.parse_args()
    verify(args.check or run(args.exe.resolve(), args.map_index, args.timeout))
