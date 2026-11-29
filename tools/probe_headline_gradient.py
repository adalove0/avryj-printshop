#!/usr/bin/env python3
"""Fit the stored SO COOL color ramp in the archived 1184x595 detail image.
Requires OpenCV and NumPy. The component IDs are specific to this evidence;
this is a research probe, not a general segmentation tool or fidelity score.
"""
import argparse
import hashlib
import json
from pathlib import Path
import cv2
import numpy as np

EXPECTED = 'dac3dff5b01625f333272854d53d1ee512774139761419ad0adb4dd289c1960a'
STOPS = np.array([.05, .23, .41, .59, .77, .95])
COLORS = np.array([[0,255,102], [0,153,255], [102,0,255],
                   [255,0,153], [255,102,0], [153,255,0]], dtype=float)


def fit(im, ids):
    black = (im.max(2)<65).astype('uint8')
    black[:45] = 1
    black[:,0] = black[:,-1] = black[-1,:] = 1
    _, labels, _, _ = cv2.connectedComponentsWithStats(1-black)
    interior = cv2.erode(np.isin(labels, ids).astype('uint8'), np.ones((5,5),np.uint8)) > 0
    y,x = np.where(interior)
    pixels = im[y,x].astype(float)
    # Nearest point on the piecewise-linear RGB ramp; no color-management
    # claims. Exclude pixels far from it and clamped endpoint colors.
    best = np.full(len(x), np.inf)
    ts = np.zeros(len(x))
    for i in range(len(STOPS)-1):
        a,b = COLORS[i:i+2]
        v = b-a
        u = np.clip((pixels-a)@v/(v@v),0,1)
        d = np.linalg.norm(pixels-a-u[:,None]*v,axis=1)
        keep = d < best
        best[keep] = d[keep]
        ts[keep] = STOPS[i]+u[keep]*(STOPS[i+1]-STOPS[i])
    good = (best<15)&(ts>.055)&(ts<.945)
    x,y,ts = x[good],y[good],ts[good]
    A = np.stack([x,y,np.ones_like(x)],axis=1)
    co = np.linalg.lstsq(A,ts,rcond=None)[0]
    for _ in range(4):
        residual = ts-A@co
        keep = np.abs(residual)<max(.015,3*np.median(np.abs(residual)))
        co = np.linalg.lstsq(A[keep],ts[keep],rcond=None)[0]
    residual = ts-A@co
    return {'sample_count':len(ts),'coefficients':co.tolist(),
            'angle_y_down_deg':float(np.degrees(np.arctan2(co[1],co[0]))),
            'unit_ramp_span_px':float(1/np.linalg.norm(co[:2])),
            'median_absolute_t_residual':float(np.median(np.abs(residual))),
            'p90_absolute_t_residual':float(np.quantile(np.abs(residual),.9))}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('detail',type=Path)
    a=p.parse_args()
    if hashlib.sha256(a.detail.read_bytes()).hexdigest()!=EXPECTED:
        p.error('Expected exact archived artist headline detail PNG')
    im=cv2.imread(str(a.detail))[:,:,::-1]
    print(json.dumps({'detail_sha256':EXPECTED,
                      'artist':fit(im[:,:586],[2,3,5,7,10,13]),
                      'previous_candidate':fit(im[:,598:],[2,4,8,10,16,17,19,23,24,25,26,27])},indent=2))

if __name__=='__main__':
    main()
