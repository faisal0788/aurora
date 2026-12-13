"""Compare the support of the visible region on the same present."""
from PIL import Image, ImageFilter
import numpy as np

def check_visibility(root, name):
    def mask(suffix,threshold):
        with Image.open(root / (name+suffix+'.bmp')) as image:
            rgb=image.convert('RGB').resize((1280,720),Image.Resampling.BOX)
            return np.asarray(rgb.filter(ImageFilter.MedianFilter(5)))[:688,:1112].max(axis=2)>threshold
    a,b=mask('-native',10),mask('',14)
    active=(a.sum(0)>80)&(b.sum(0)>80)
    for direction in (1,-1):
        delta=(a[::direction].argmax(0)-b[::direction].argmax(0))[active]
        if not len(delta) or abs(np.median(delta))>2:
            raise SystemExit(f'{name} shroud displaced')
    print(f'{name} extra lit pixels {np.count_nonzero(~a&b)}, dark pixels {np.count_nonzero(a&~b)}')
    if np.count_nonzero(~a&b)>.018*a.sum() or np.count_nonzero(a&~b)>.018*a.sum():
        raise SystemExit(f'{name} visibility differs on more than 1.8% of explored area')
