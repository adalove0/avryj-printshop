#!/usr/bin/env python3
"""Fit candidate synthetic weight to XP masks, not native glyphs.
Aspect correction is provisional (1.85); results are not a font metric.
"""
import json
from pathlib import Path
import cv2
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]


def mask(refs, name):
    a = np.asarray(Image.open(refs / (name + '.png')).convert('RGB'))
    m = (a[:,:,2] > 200) & (a[:,:,0] < 60) & (a[:,:,1] < 60)
    y,x = np.where(m)
    return m[y.min():y.max()+1, x.min():x.max()+1].astype('uint8')


def fit(refs, normal, bold):
    a, t = mask(refs, normal), mask(refs, bold)
    h, w = a.shape
    ratio, scale = 1.85, 4
    x = cv2.resize(a, None, fx=scale*ratio, fy=scale, interpolation=cv2.INTER_NEAREST)
    x = np.pad(x, 100)
    d = cv2.distanceTransform(1-x, cv2.DIST_L2, cv2.DIST_MASK_PRECISE)
    scores = []
    for rad in np.arange(0,15.01,.25):
        f = d <= rad*scale
        y,z = np.where(f)
        f = f[y.min():y.max()+1,z.min():z.max()+1]
        f = cv2.resize(f.astype('uint8'), (t.shape[1],t.shape[0]), interpolation=cv2.INTER_AREA) > .5
        scores.append((float((f&t).sum()/(f|t).sum()),float(rad),int(f.sum())))
    iou, radius, pixels = max(scores)
    return {'normal':normal,'bold':bold,'mask_iou':iou,'radius_px':radius,
            'radius_over_ink_height':radius/h,'model_blue_pixels':pixels,
            'target_blue_pixels':int(t.sum()),'assumed_aspect_correction':ratio}


if __name__ == '__main__':
    refs = ROOT/'tests/reference/headline-lab'
    print(json.dumps([fit(refs,'hg00_base','hf01_bold'),
                      fit(refs,'hf02_italic','hf03_bold_italic')],indent=2))
