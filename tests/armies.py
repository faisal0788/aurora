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


def run(exe, index, timeout, sample=None, record=False, replay=None, *,
        combat=False, balanced=False):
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
        bootstrap = ['--waitlog', 'Capture_Mouse@1', '--move', '555,342@1']
        if sample:
            # Scale lobby and world inputs to the actual display, leaving the
            # host's logical playfield unchanged. No capture during timing.
            steps = folder / 'sample.steps'

            def point(x, y):
                return f'{round(x * sample / 1920)},{round(y * sample / 1920)}'

            lobby = f"""e2 630 Return
100 840 Return
102 1670 *{point(1527,474)}
"""
            if replay:
                # The load menu is the same path used for parity tests. The
                # temporary game copy has no other saves competing for slot 0.
                shutil.copyfile(replay, game / 'ALL01UMD.sav')
                bootstrap = ['--press','0xE2:1667@1','--press','0x100:1673@2',
                             '--select','0xB7:1317=0@3','--press','0xB7:1039@4',
                             '--waitlog','Capture_Mouse@5','--move','555,342@6']
                lobby = ''
            if record:
                steps.write_text(lobby + f"""ffff 680 H
ffff 780 !field
ffff 300 Escape
b5 450 !pause
b5 100 *{point(349,700)}
2b4 450 !save
2b4 120 *{point(1790,360)}
ce 350 !done
ce 120 #
""")
            else:
                opening = lobby + """ffff 720 H
ffff 510 mcv
ffff 180 D
ffff 5800 P
"""
                if combat:
                    env['AURORA_FX_TRACE'] = '1'
                    # Keep the same formation and effects pipeline in both
                    # tests. Losing the sole yard also triggers defeat.
                    field = combat == 'field'
                    steps.write_text(opening + f"""ffff 250 ctrlDown
ffff 300 {'soldier' if field else 'yard'}
ffff 220 measure
ffff 50 {'pick' if field else 'pickYard'}
ffff 640 ctrlUp
ffff {'2400 measured' if field else '10 measured+destruction'}
ffff 100 !end
ffff 100 #
""")
                else:
                    steps.write_text(opening + f"""ffff 650 *{point(1161,534)}
ffff 680 ^-
ffff 500 ^-
ffff 500 ^-
ffff 1250 measure
ffff 12000 measured
ffff 100 !group
ffff 200 #
""")
            env.update(STEPS=str(steps), AURORA_QUALITY='balanced' if balanced else 'high')
            for key in ('AURORA_NATIVE_AA', 'AURORA_FIELD_WIDTH'):
                env.pop(key, None)
        with (folder / 'log').open('wb') as out:
            subprocess.run([exe, '--game', game, '--run', '--mod', profile.name,
                            '--hd-voxels', '--mute', '--watchdog', str(timeout),
                            *bootstrap],
                           env=env, stdout=out, stderr=subprocess.STDOUT, timeout=timeout+30, check=True)
        if record:
            saves = [p for p in game.iterdir() if p.suffix.lower() == '.sav']
            if len(saves) != 1 or not saves[0].stat().st_size:
                raise ValueError('Expected one new skirmish save')
            shutil.copy2(saves[0], folder / 'opening.sav')
    return folder


def benchmark(folder, width, combat=False):
    lines = (folder / 'log').read_text(errors='replace').splitlines()
    sample, = [line.split() for line in lines if line.startswith('[intervals] ')]
    w, h, freq, *dt = map(int, sample[1:])
    # Combat runs from the first order through the destruction effect.
    min_seconds = 3 if combat == 'field' else 1 if combat else 11.9
    if (w, h) != (width, width * 9 // 16) or not dt or freq <= 0 or sum(dt) < freq * min_seconds:
        raise ValueError('Wrong display size or incomplete timing interval')
    if not any(line.startswith('[test] PASSED') for line in lines) or any(
            re.search(r'error=[1-9a-f]|invalid actor span|link failed|\[watchdog\]|=== fault', line)
            for line in lines):
        raise ValueError('Failed timing run')
    begin = next(i for i, line in enumerate(lines) if ' measure ' in line and line.startswith('[test]'))
    end = next(i for i, line in enumerate(lines) if line.startswith('[intervals]'))
    active = lines[begin:end]
    if combat:
        shots = sum(' projectile ' in line and line.startswith('[cue]') for line in active)
        debris = any(line.startswith('[wreckage]') for line in active)
        if not shots or not debris:
            raise ValueError(f'Missing combat events ({shots} projectiles, debris {debris})')
        label = f'{shots} projectile events with debris'
        if combat == 'field':
            if (not any(line.startswith('[wreckage]') and ' role 0 ' in line for line in active)
                    or any(' local 1 defeated 1 ' in line for line in lines)
                    or any(line.startswith('[destruction]') and ' role 2 ' in line for line in active)):
                raise ValueError('Expected vehicle loss without defeat or building loss')
            label += ', vehicle loss without defeat'
    else:
        # Lobby slots also include neutral houses. Only count the initial
        # mobile forces. Do not report empty or building-only slots as armies.
        houses = {}
        for line in lines:
            if line.startswith('[match] '):
                row = line.split()
                if int(row[3]) < 8:
                    houses.setdefault(int(row[3]), int(row[9]) - int(row[11]))
        armies = [n for n in houses.values() if n > 0]
        if len(armies) < 2 or sum(armies) < 500:
            raise ValueError(f'Insufficient force count {houses}')
        label = f'{sum(armies)} starting units across {len(armies)} armies'
    print(f'{w}x{h}, {label}, {len(dt)} intervals in {sum(dt)/freq:.2f}s, '
          f'{len(dt)*freq/sum(dt):.2f} FPS, p95 {1000*sorted(dt)[(95*len(dt)-1)//100]/freq:.2f} ms, '
          f'max {1000*max(dt)/freq:.2f} ms')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, default=ROOT / 'work/qa/check')
    parser.add_argument('--map-index', type=int, default=166, help='Irvine in the standard QA map list')
    parser.add_argument('--timeout', type=int, default=2400)
    parser.add_argument('--check', type=Path, help='verify logs from an existing run')
    parser.add_argument('--sample', type=int, choices=(1920,2560,3840),
                        help='Time a skirmish on a QA build with a matching display width')
    scene = parser.add_mutually_exclusive_group()
    scene.add_argument('--combat', action='store_const', dest='combat', const='yard',
                       help='Time a group order through the first destruction')
    scene.add_argument('--field-combat', action='store_const', dest='combat', const='field',
                       help='Measure combat without ending the match')
    parser.add_argument('--balanced', action='store_true', help='Use Balanced for the timed sample')
    paired = parser.add_mutually_exclusive_group()
    paired.add_argument('--record', action='store_true', help='Save the opening for later samples')
    paired.add_argument('--replay', type=Path, help='Measure from an existing opening.sav')
    args = parser.parse_args()
    if (args.record or args.replay) and (not args.sample or args.check):
        parser.error('Use --record or --replay with --sample and without --check')
    if (args.combat or args.balanced) and (args.record or not args.sample):
        parser.error('--balanced, --combat and --field-combat require --sample without --record')
    folder = args.check or run(args.exe.resolve(), args.map_index, args.timeout,
                               args.sample, args.record, args.replay,
                               combat=args.combat, balanced=args.balanced)
    if args.record:
        print('Saved', folder / 'opening.sav')
    elif args.sample:
        if args.balanced:
            target = min(args.sample, 2560)
            marker = f'[Aurora] Mesh target {target}x{target * 9 // 16} for {args.sample}x'
            if marker not in (folder / 'log').read_text(errors='replace'):
                raise ValueError('Missing Balanced resolution target')
        benchmark(folder, args.sample, args.combat)
    else:
        verify(folder)
