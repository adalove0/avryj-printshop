#!/usr/bin/env python3
"""Measure native/XP controls without claiming a page-registration score."""
import argparse
import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image
from probe_headline_lab import bounds

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    rgb = np.asarray(Image.open(path).convert('RGB'))
    return rgb, (rgb[:,:,2]>200)&(rgb[:,:,0]<60)&(rgb[:,:,1]<60), np.max(rgb,axis=2)<80, np.min(rgb,axis=2)<240


def stats(path):
    rgb,*masks=read(path)
    return {'size': list(rgb.shape[:2][::-1]),
            'bounds': {n:bounds(m) for n,m in zip(('blue','black','nonwhite'),masks)},
            'pixels': {n:int(m.sum()) for n,m in zip(('blue','black','nonwhite'),masks)}}


def outline_fit(refs, name, headline):
    """Fit XP-to-XP only; no native font fitting or registration."""
    _,base,*_=read(refs/(('hg00_base' if headline else 'to00_base')+'.png'))
    _,face,_,paint=read(refs/(name+'.png'))
    x0,y0,x1,y1=bounds(base)
    region=np.s_[y0-20:y1+20,x0-20:x1+20]
    base,face,paint=base[region],face[region],paint[region]
    Y,X=np.indices(base.shape,dtype=np.float32)
    def iou(a,b): return float((a&b).sum()/max(1,(a|b).sum()))
    scores=[]
    inner=cv2.distanceTransform(base.astype('uint8'),cv2.DIST_L2,5)
    for width in np.arange(0.25,12.01,0.25):
        if headline:
            sx=(x1-x0-2*width)/(x1-x0);sy=(y1-y0-2*width)/(y1-y0)
            xx=((X-(base.shape[1]-1)/2)/sx+(base.shape[1]-1)/2).astype('float32')
            yy=((Y-(base.shape[0]-1)/2)/sy+(base.shape[0]-1)/2).astype('float32')
            f=cv2.remap(base.astype('uint8'),xx,yy,cv2.INTER_NEAREST).astype(bool)
            d=cv2.distanceTransform((~f).astype('uint8'),cv2.DIST_L2,cv2.DIST_MASK_PRECISE)
            full=f|(d<=width)
        else:
            f=inner>width;full=base
        a,b=iou(f,face),iou(full,paint)
        scores.append((a+b,float(width),a,b))
    _,w,a,b=max(scores)
    return {'width_px':w,'blue_iou':a,'silhouette_iou':b}


def compare(refs,native):
    rows={}
    for ref in sorted(refs.glob('*.png')):
        rows[ref.stem]={'xp':stats(ref),'native':stats(native/ref.name)}
    def identical(a,b):
        return bool(np.array_equal(read(native/(a+'.png'))[0],read(native/(b+'.png'))[0]))
    fits={n:outline_fit(refs,n,n.startswith(('hg','ho'))) for n in
          ('ho01_thin','hg07_outline','to01_thin','to02_medium')}
    return {'count':len(rows),'specimens':rows,'xp_only_outline_fits':fits,
            'native_bold_equals_regular':identical('hf01_bold','hg00_base'),
            'native_bold_italic_equals_italic':identical('hf03_bold_italic','hf02_italic')}


if __name__=='__main__':
    cv2.setNumThreads(1)
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('native',type=Path)
    p.add_argument('--references',type=Path,default=ROOT/'tests/reference/headline-lab')
    a=p.parse_args(); print(json.dumps(compare(a.references,a.native),indent=2))
