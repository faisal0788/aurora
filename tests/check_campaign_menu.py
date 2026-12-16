"""The faction statics must be visible and the host trackbar must respond."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

folder = Path(sys.argv[1])
log = (folder/'log').read_text(errors='replace')
if '[test] PASSED' not in log or not (folder/'returned.bmp').exists():
    raise SystemExit('Back did not restore Single Player')
for name in ('choices', 'difficulty'):
    with Image.open(folder/(name+'.bmp')) as image:
        if image.size != (1920, 1080):
            raise SystemExit('Run the campaign menu fixture at 1080p')
        pixels = np.array(image.convert('RGB'), dtype=np.int16)
    for top, channel in ((104, 2), (655, 0)):
        # Inside the native click target, measure the faction-coloured
        # title and the emblem separately. A panel alone must never pass.
        r = pixels[top+65:top+150, 843:1071]
        title = (r[:, :, channel] > 210) & (r[:, :, channel]-r[:, :, 2-channel] > 70)
        crest = pixels[top+48:top+185, 530:802]
        if title.sum() < 200 or crest.std() < 16:
            raise SystemExit(f'Missing campaign choice at y={top}')
    slider = pixels[481:514, 555:1050].mean(axis=2).mean(axis=0)
    if name == 'choices':
        origin = int(slider.argmax())
    elif abs(int(slider.argmax()) - origin) < 80:
        raise SystemExit('Difficulty slider did not move')
print('Allied and Soviet choices, difficulty adjustment and return passed')
