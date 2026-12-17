"""Assert visible thumb positions as well as the game's persisted values."""
import configparser
from pathlib import Path
import sys
from PIL import Image

folder, profile = map(Path, sys.argv[1:3])
scale = int(sys.argv[3])
assert '[test] PASSED' in (folder / 'log').read_text(errors='replace')
assert (folder / 'resumed.bmp').exists()

def rails(name, expected):
    with Image.open(folder / (name + '.bmp')) as image:
        assert image.size == (1920 * scale, 1080 * scale)
        for x, y, fraction in expected:
            # Probe inside the knob, above the gold rail. A correct INI
            # alone cannot catch the original stuck-at-zero rendering bug.
            cx = round((x + 482 * fraction) * 1.5 * scale)
            cy = round((y - 6) * 1.5 * scale)
            r, g, b = image.getpixel((cx, cy))[:3]
            assert r > 220 and g > 175 and b > 75, (name, x, y, fraction, r, g, b)

rails('options', [(110, 234, 1)])
for screen in ('adjusted', 'reopened'):
    rails(screen, [(110, 234, 0), (110, 439, 1), (110, 521, 5/6),
                   (688, 234, .5), (688, 312, .1), (688, 390, .9)])
for screen in ('controls-after', 'retcontrols'):
    rails(screen, [(110, 252, 2/6), (110, 351, 5/6)])
for screen in ('sound-after', 'retsound'):
    rails(screen, [(110, 234, .1), (110, 312, .3), (110, 390, 1)])

cfg = configparser.ConfigParser(strict=False, interpolation=None)
cfg.read([profile / 'RA2MD.INI', profile / 'KeyboardMD.ini'], encoding='latin1')
assert cfg.getint('Hotkey', 'ToggleAlliance') == ord('J')
assert (cfg.getint('Video', 'ScreenWidth'), cfg.getint('Video', 'ScreenHeight')) != (1280, 720)
for name, value in dict(Difficulty=2, DetailLevel=0, ScrollRate=1, GameSpeed=4).items():
    assert cfg.getint('Options', name) == value, name
assert not cfg.getboolean('Options', 'ToolTips')
assert cfg.getboolean('Options', 'ShowHidden')
assert cfg.getboolean('Audio', 'IsScoreShuffle')
for name, value in dict(ScoreVolume=.1, SoundVolume=.3, VoiceVolume=1).items():
    assert abs(cfg.getfloat('Audio', name) - value) < .001, name
print(f'Options, keyboard, game controls, sound and resume passed at {1080*scale}p')
