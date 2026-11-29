#!/usr/bin/env python3
"""Reproduce the paired gradient-extent measurement for the supplied renders.
Requires numpy/OpenCV. Exact crop/component IDs are tied to the two hashes;
not a general-purpose glyph segmentation or whole-image fidelity metric.
"""
import argparse
import hashlib
import json
from pathlib import Path
import cv2
import numpy as np
from probe_headline_gradient import STOPS, COLORS

HASHES = ('81fde32a15ee126d6602aa6c4f2efc179a3cef98449b992e55f29ee131fb114d',
          '36ca5690b9fda5cc6a3b04bc46201bd98edc1d77d9372c3c8838cf5a2ab18e76')
# Common narrow colored connected components. Exclude the right-edge 39
# component in both samples (new ramp clamps some of its colors).
IDS = [2,4,7,18,22,30,32,42,44,46,49]

def fit(path, expected):
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError('Expected the exact archived native render: ' + expected)
    im = cv2.imread(str(path))[:,:,::-1][805:1200,870:1350]
    black = (im.max(2)<65).astype('uint8')
    black[0]=black[-1]=black[:,0]=black[:,-1]=1
    _, labels, _, _ = cv2.connectedComponentsWithStats(1-black)
    mask = np.zeros_like(black)
    for idx in IDS:
        mask |= cv2.erode((labels==idx).astype('uint8'),np.ones((3,3),np.uint8))
    y,x = np.where(mask)
    px = im[y,x].astype(float)
    best = np.full(len(x), np.inf)
    ts = np.zeros(len(x))
    for i in range(len(STOPS)-1):
        a,b = COLORS[i:i+2]; v=b-a
        u=np.clip((px-a)@v/(v@v),0,1)
        d=np.linalg.norm(px-a-u[:,None]*v,axis=1)
        k=d<best;best[k]=d[k];ts[k]=STOPS[i]+u[k]*(STOPS[i+1]-STOPS[i])
    k=(best<2)&(ts>.055)&(ts<.945)
    A=np.stack([x[k],y[k],np.ones(k.sum())],axis=1);t=ts[k]
    co=np.linalg.lstsq(A,t,rcond=None)[0]
    return dict(samples=int(k.sum()), angle_deg=float(np.degrees(np.arctan2(co[1],co[0]))),
                span_artist_px=float(1536/1350/np.linalg.norm(co[:2])),
                median_t_residual=float(np.median(abs(t-A@co))))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('before',type=Path);p.add_argument('after',type=Path);a=p.parse_args()
    print(json.dumps(dict(before=fit(a.before,HASHES[0]),after=fit(a.after,HASHES[1])),indent=2))
