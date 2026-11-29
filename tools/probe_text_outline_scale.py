#!/usr/bin/env python3
"""Measure effective ordinary blue/black outline coverage on white.

These are isolated controlled specimens only, not general artwork masks.
Equivalent inset is a discrete distance-transform proxy, not a decoded
physical width or a cross-image registration metric.
"""
import argparse
import json
from pathlib import Path
import cv2
import numpy as np
from PIL import Image
from verify_binary import records, stream, texts, u32

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('to02_medium', 'to04_arch', 'tw04_arch_stretch')


def coverage(path):
    rgb = np.asarray(Image.open(path).convert('RGB'), dtype=np.float32) / 255
    # For blue and black over white, R=G=1-total coverage, B=1-black coverage.
    # Reject unrelated colors rather than applying this identity to other art.
    if np.max(np.abs(rgb[:,:,0]-rgb[:,:,1])) > 1/255 + 1e-6 or np.any(rgb[:,:,2] < rgb[:,:,0]-1/255-1e-6):
        raise ValueError(f'Not a blue/black-on-white specimen: {path}')
    ink = 1-rgb[:,:,0]
    face = np.maximum(rgb[:,:,2]-rgb[:,:,0], 0)
    ink_area, face_area = float(ink.sum()), float(face.sum())
    if not ink_area:
        raise ValueError(f'Empty specimen: {path}')
    ratio = face_area/ink_area
    mask = ink > .5
    y,x = np.nonzero(mask)
    if not len(x):
        raise ValueError(f'No opaque ink: {path}')
    # Crop to the mask and preserve a one-pixel zero border for the transform.
    mask = np.pad(mask[y.min():y.max()+1, x.min():x.max()+1], 1)
    d = cv2.distanceTransform(mask.astype('uint8'), cv2.DIST_L2, cv2.DIST_MASK_PRECISE)
    # One-pixel ramp approximates coverage at the inner contour. Discrete
    # distances and the .5 silhouette threshold introduce sampling error.
    widths = np.arange(.5,12.001,.05)
    errors = [abs(float(np.clip(d-w,0,1).sum())/ink_area-ratio) for w in widths]
    return {'ink_area': ink_area, 'blue_area': face_area,
            'black_area': ink_area-face_area, 'blue_fraction': ratio,
            'equivalent_inset_px': round(float(widths[np.argmin(errors)]),2)}


def scale(path):
    r = records(stream(path.read_bytes()))
    matches = [res for _,_,res,t,*_ in texts(r) if t == 'HOOH']
    if len(matches) != 1:
        raise ValueError(f'Expected one HOOH text record: {path}')
    res = matches[0]
    return u32(res,0x14)/65536 if u32(res,0x18)==65536 else 1.0


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('native',type=Path)
    p.add_argument('--references',type=Path,default=ROOT/'tests/reference/headline-lab')
    p.add_argument('--fixtures',type=Path,default=ROOT/'tests/fixtures/headline-lab')
    a=p.parse_args()
    cv2.setNumThreads(1)
    result={n:{'scale_y':scale(a.fixtures/(n+'.sig')),
               'xp':coverage(a.references/(n+'.png')),
               'native':coverage(a.native/(n+'.png'))} for n in NAMES}
    print(json.dumps(result,indent=2,allow_nan=False))

if __name__=='__main__': main()
