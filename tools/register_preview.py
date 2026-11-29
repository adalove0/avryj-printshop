#!/usr/bin/env python3
"""Diagnostic affine registration of two previews; never a physical fidelity gate.

Optional dependency: opencv-python-headless (and NumPy). Does not modify the
originals, reference manifest, or render_regression.py scoring policy.
"""
import argparse
import hashlib
import json
from pathlib import Path

import cv2
import numpy as np


def estimate(reference, candidate):
    # Match local structure, without assuming matching physical page geometry.
    sift = cv2.SIFT_create(nfeatures=5000)
    rk, rd = sift.detectAndCompute(reference, None)
    ck, cd = sift.detectAndCompute(candidate, None)
    if rd is None or cd is None or len(rd) < 2 or len(cd) < 2:
        raise ValueError('Insufficient features for registration')
    pairs = cv2.BFMatcher().knnMatch(cd, rd, k=2)
    good = [p[0] for p in pairs if len(p) == 2 and p[0].distance < .7*p[1].distance]
    if len(good) < 12:
        raise ValueError('Insufficient distinct feature matches')
    src = np.float32([ck[m.queryIdx].pt for m in good])
    dst = np.float32([rk[m.trainIdx].pt for m in good])
    cv2.setRNGSeed(0)
    matrix, mask = cv2.estimateAffine2D(src, dst, method=cv2.RANSAC,
                                         ransacReprojThreshold=3)
    if matrix is None or mask is None or not np.isfinite(matrix).all():
        raise ValueError('No finite affine transform')
    accepted = mask.ravel().astype(bool)
    if accepted.sum() < 12 or accepted.mean() < .25:
        raise ValueError('Insufficient registration consensus')
    if np.linalg.det(matrix[:, :2]) <= 0:
        raise ValueError('Registration reflection or singular transform')
    # Reject matches confined to a tiny area of either image.
    for pts, im in ((src, candidate), (dst, reference)):
        spread = np.ptp(pts[accepted], axis=0)
        if np.any(spread < .15*np.array([im.shape[1], im.shape[0]])):
            raise ValueError('Registration features poorly distributed')
    residual = np.linalg.norm(cv2.transform(src[:, None, :], matrix)[:, 0, :]-dst, axis=1)[accepted]
    return matrix, {'ratio_matches':len(good), 'inliers':int(accepted.sum()),
                    'median_residual_px':float(np.median(residual)),
                    'p90_residual_px':float(np.percentile(residual,90))}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('reference', type=Path)
    p.add_argument('candidate', type=Path)
    p.add_argument('--out', required=True, type=Path)
    a = p.parse_args()
    if a.out.exists() and any(a.out.iterdir()):
        p.error('Output directory must be empty')
    from compare_render import load_rgb, side_by_side
    from PIL import Image
    ref, ri = load_rgb(a.reference)
    cand, ci = load_rgb(a.candidate)
    r, c = np.asarray(ref), np.asarray(cand)
    matrix, stats = estimate(cv2.cvtColor(r, cv2.COLOR_RGB2GRAY),
                             cv2.cvtColor(c, cv2.COLOR_RGB2GRAY))
    registered = cv2.warpAffine(c, matrix, ref.size, flags=cv2.INTER_LINEAR,
                                 borderValue=(255,255,255))
    coverage = cv2.warpAffine(np.full(c.shape[:2],255,np.uint8), matrix, ref.size,
                              flags=cv2.INTER_NEAREST, borderValue=0)
    a.out.mkdir(parents=True, exist_ok=True)
    aligned = Image.fromarray(registered)
    aligned.save(a.out/'registered-candidate.png')
    Image.fromarray(coverage).save(a.out/'coverage.png')
    side_by_side(ref, aligned, a.out/'side-by-side.png')
    report = {'status':'diagnostic-registration-only',
              'warning':'Affine resampling conceals physical size and transform differences. Not a fidelity score.',
              'reference':ri, 'candidate':ci,
              'reference_sha256':hashlib.sha256(a.reference.read_bytes()).hexdigest(),
              'candidate_sha256':hashlib.sha256(a.candidate.read_bytes()).hexdigest(),
              'candidate_to_reference':matrix.tolist(), **stats,
              'coverage_fraction':float(np.count_nonzero(coverage)/coverage.size)}
    (a.out/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__ == '__main__':
    main()
