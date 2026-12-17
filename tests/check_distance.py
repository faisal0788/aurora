"""Check both shimmer and retained contrast at minimum zoom on a 1080p field."""
import os
import subprocess
import sys

import numpy as np

for preset in ('high', 'balanced'):
    env = dict(os.environ, AURORA_TEST_PAN='1', AURORA_QUALITY=preset)
    result = subprocess.run([sys.argv[1], '1920', '.75', '0', '-9', '30', '13'],
                            env=env, capture_output=True, check=True)
    # Software GL can run High without the 2x target.
    supersampled = b'Mesh target 3840x2160' in result.stderr
    frames = np.frombuffer(result.stdout, np.uint8).reshape(13, 1080, 1920, 4)
    # All three bases, vehicles and infantry, excluding the animated coast.
    luma = frames[:, 403:652, 556:1360, :3] @ np.array([.114, .587, .299], np.float32)
    del result, frames
    # At constant pan speed, spikes relative to the adjacent two frames
    # indicate unstable fine detail. Guard against solving this by blurring
    # the field, or accidentally presenting the same image every frame.
    flicker = np.abs(luma[1:-1] - .5*(luma[2:] + luma[:-2])).mean()
    contrast = np.abs(luma[:, :, 4:] - luma[:, :, :-4]).mean()
    moved = np.abs(luma[4:] - luma[:-4]).mean()
    aligned = np.abs(luma[4:, :, :-1] - luma[:-4, :, 1:]).mean()
    print(f'{preset} 2x={supersampled} flicker={flicker:.2f} contrast={contrast:.2f} '
          f'motion={moved:.2f} aligned={aligned:.2f}')
    if moved < 4 or aligned > .25*moved:
        raise SystemExit('Expected a one-pixel translation every four frames')
    if contrast < 14 or flicker > (2.2 if supersampled else 2.8):
        raise SystemExit('Distant models lost contrast or developed unstable edges')
