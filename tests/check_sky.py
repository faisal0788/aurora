"""Check presented pixels as well as the internal animation state."""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

root = Path(sys.argv[1])
def frame(name):
    with Image.open(root / (name + '.bmp')) as im:
        buf = im.convert('RGB').resize((1280, 720), Image.Resampling.BOX)
        return np.asarray(buf, dtype=np.int16)[:688, :1112]

before, burst, bank, strike, clear = map(frame, ('before', 'burst', 'bank', 'strike', 'clear'))
# The same red silhouette should move vertically between the two samples.
def drop_center(name):
    sample = frame(name)
    r, g, b = sample.transpose(2, 0, 1)
    y, x = np.where((r > 126) & (r > g*2) & (r > b*2) &
                    (np.max(abs(sample-before), axis=2) > 55))
    inside = (abs(x-556) < 15) & (y > 152) & (y < 395)
    if inside.sum() < 40:
        raise SystemExit('Missing descending sprite in '+name)
    return np.median(y[inside])
high, low = drop_center('descending'), drop_center('incoming')
print('[sky] descent rows', high, low)
if not 90 < low-high < 140:
    raise SystemExit('Descent did not follow the two observed heights')

def hot(image):
    r, g, b = image.transpose(2, 0, 1)
    return np.count_nonzero((r > 220) & (r-b > 120) & (r-g > 30))
def electric(image):
    r, g, b = image.transpose(2, 0, 1)
    return np.count_nonzero((b > 238) & (b-r > 55) & (g > 120))

if hot(burst) < hot(before) + 4000:
    raise SystemExit('Missing fireball in the presented frame')
if electric(strike) < electric(bank) + 600:
    raise SystemExit('Missing lightning in the presented frame')
if hot(clear) > hot(before) + 1000 or electric(clear) > electric(before) + 500:
    raise SystemExit('The effect is still visible after expiry')
# The strike can light up the clouds beyond the visible land. Check the
# outer margins, away from the cloud, for unwanted full-screen rain/tint.
hidden = (before.max(2) < 9) & (clear.max(2) < 9)
hidden[:, 100:-100] = False
if hidden.sum() > 2000 and np.median(strike[hidden, 2]) > 12:
    raise SystemExit('Storm lights extend past the shroud')
def lime(image):
    r, g, b = image.transpose(2, 0, 1)
    return np.count_nonzero((g > 130) & (g-r > 65) & (g-b > 80))

strong, rotated, weak, gone = map(lambda name: lime(frame(name)),
                                 ('fallout', 'rotated-glow', 'waning', 'cooled'))
print('[sky] fallout pixels', strong, rotated, weak, gone)
if min(strong, rotated) < gone + 3000 or weak >= strong or gone > lime(before)+600:
    raise SystemExit('Radiation lighting missing, stuck or not following level')
print('[sky] hot pixels', hot(burst), 'lightning pixels', electric(strike))
