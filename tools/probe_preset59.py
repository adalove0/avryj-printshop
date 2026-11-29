#!/usr/bin/env python3
"""Diagnostic fit of the SO COOL outer silhouette; not a recovered preset.

Pass the full artist JPEG and native PNG. Fixed crop/registration from
headline-centered-taper.md. No artist images are written or distributed.
The raster remap includes the outline; real vector stroking occurs after
warp, so this is only an estimate of the candidate envelope endpoints.
"""
import argparse
import json
import cv2
import numpy as np
from PIL import Image


def mask(path):
    a = np.array(Image.open(path).convert('RGB').resize((1536, 2048), Image.Resampling.BICUBIC))
    a = cv2.warpAffine(a, cv2.getRotationMatrix2D((1259.04, 1136.78), -17.5374, 1), (1536, 2048))
    a = a[940:1360, 900:1536]
    m = (a.max(2) < 70).astype('uint8')
    # Exclude preceding title, neighboring art and clipped rightmost pixels.
    m[:, :145] = m[:, 615:] = 0
    m[:40] = m[350:] = 0
    m[:110, :154] = 0
    count, labels, stats, _ = cv2.connectedComponentsWithStats(m)
    if count < 3:
        raise ValueError('Expected two headline groups')
    keep = np.argsort(stats[1:, 4])[-2:] + 1
    m = np.isin(labels, keep).astype('uint8')
    contours, _ = cv2.findContours(m, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    cv2.drawContours(m, contours, -1, 1, cv2.FILLED)
    return m


def fit(artist, native):
    target, source = mask(artist), mask(native)
    y, x = np.indices(source.shape, dtype=np.float32)
    u = np.clip((x-159.2)/(609.1-159.2), 0, 1)
    previous = .4 + .6*u
    center = 196.78
    def iou(low, high):
        new = low+(high-low)*u
        sy = (y-center)*previous/new+center
        pred = cv2.remap(source, x, sy.astype('float32'), cv2.INTER_NEAREST)
        return float((pred & target).sum() / (pred | target).sum())
    # No horizontal alignment or font changes allowed in the fit.
    best = max((iou(lo/100, hi/100), lo/100, hi/100)
               for lo in range(20, 51) for hi in range(85, 106))
    return dict(baseline_iou=iou(.4, 1), grid_best_iou=best[0],
                grid_best_short=best[1], grid_best_tall=best[2],
                candidate_short=.30, candidate_tall=.95,
                candidate_iou=iou(.30,.95))


if __name__ == '__main__':
    cv2.setNumThreads(1)
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('artist'); p.add_argument('native')
    a = p.parse_args()
    print(json.dumps(fit(a.artist, a.native), indent=2))
