#!/usr/bin/env python3
"""Compare raster renders without silently aligning or stretching artwork.
Requires Pillow. A score is valid only when the caller has established that
both rasters represent the same physical region, fonts and render intent.
"""
import argparse
import json
import math
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageDraw, ImageStat
except ModuleNotFoundError as exc:
    if exc.name != "PIL":
        raise
    raise SystemExit("Pillow required: install python3-pillow in your Fedora toolbox, or python -m pip install -r tools/requirements.txt in a venv.") from exc


def load_rgb(path):
    with Image.open(path) as src:
        info = {'path': str(path), 'size': list(src.size),
                'dpi': list(src.info['dpi']) if 'dpi' in src.info else None}
        rgba = src.convert('RGBA')
        rgb = Image.new('RGBA', rgba.size, 'white')
        rgb.alpha_composite(rgba)
        return rgb.convert('RGB'), info


def side_by_side(ref, candidate, path, limit=1000):
    # Same display scale, independent image extents. No aspect-ratio distortion.
    scale = min(1., limit / max(ref.height, candidate.height))
    thumbs = [im.resize((max(1, round(im.width*scale)), max(1, round(im.height*scale))),
                        Image.Resampling.LANCZOS) for im in (ref, candidate)]
    a, b = thumbs
    canvas = Image.new('RGB', (a.width+b.width+36, max(a.height,b.height)+44), '#e6e6e6')
    draw = ImageDraw.Draw(canvas)
    draw.text((12, 9), 'Reference', fill='black')
    draw.text((a.width+24, 9), 'Candidate', fill='black')
    canvas.paste(a, (12,32)); canvas.paste(b, (a.width+24,32))
    canvas.save(path)


def metrics(diff, threshold=8):
    stat = ImageStat.Stat(diff)
    r,g,b = diff.split()
    maximum = ImageChops.lighter(ImageChops.lighter(r,g),b)
    hist = maximum.histogram()
    count = diff.width*diff.height
    return {'mean_abs_rgb': sum(stat.mean)/3,
            'rms_rgb': math.sqrt(sum(x*x for x in stat.rms)/3),
            'changed_pixels': count-hist[0],
            'changed_fraction': (count-hist[0])/count,
            'above_threshold_fraction': sum(hist[threshold+1:])/count,
            'threshold_8bit': threshold, 'pixels': count}


def crop_checked(im, rect):
    x,y,w,h = rect
    if min(x,y)<0 or min(w,h)<=0 or x+w>im.width or y+h>im.height:
        raise ValueError(f'Crop {rect} is outside {im.size}')
    return im.crop((x,y,x+w,y+h))


def compare(reference, candidate, out, *, preview_only=False, reason=None,
            reference_crop=None, candidate_crop=None, resample_candidate=False,
            regions=None, threshold=8):
    if not 0 <= threshold <= 255:
        raise ValueError('threshold must be in 0..255')
    out = Path(out); out.mkdir(parents=True,exist_ok=True)
    # Avoid stale overlays/metrics from a previous invocation.
    for name in ('overlay.png','difference.png','difference-amplified.png','report.json'):
        (out/name).unlink(missing_ok=True)
    ref, ri = load_rgb(reference); cand, ci = load_rgb(candidate)
    report = {'reference':ri, 'candidate':ci, 'reference_crop':reference_crop,
              'candidate_crop':candidate_crop, 'resampled_candidate':False,
              'status':'preview-only' if preview_only else 'unregistered', 'reason':reason}
    if reference_crop: ref = crop_checked(ref,reference_crop)
    if candidate_crop: cand = crop_checked(cand,candidate_crop)
    side_by_side(ref,cand,out/'side-by-side.png')
    if not preview_only:
        if ref.size != cand.size and resample_candidate:
            cand = cand.resize(ref.size,Image.Resampling.LANCZOS)
            report['resampled_candidate']=True
        if ref.size == cand.size:
            diff = ImageChops.difference(ref,cand)
            report['status']='explicitly-resampled' if report['resampled_candidate'] else 'same-grid'
            report['compared_size']=list(ref.size)
            report['metrics']=metrics(diff,threshold)
            report['regions']={name: metrics(crop_checked(diff,rect),threshold)
                               for name,rect in (regions or {}).items()}
            Image.blend(ref,cand,0.5).save(out/'overlay.png')
            diff.save(out/'difference.png')
            diff.point(lambda n:min(n*4,255)).save(out/'difference-amplified.png')
        else:
            report['reason']=reason or 'Different raster extents; explicit crops/resampling required. No score.'
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    return report


def rectangle(text):
    try:
        rect=tuple(map(int,text.split(',')))
        if len(rect)!=4: raise ValueError
        return rect
    except ValueError:
        raise argparse.ArgumentTypeError('Expected x,y,width,height')


def region(text):
    name, sep, rect = text.partition(':')
    if not name or not sep: raise argparse.ArgumentTypeError('Expected name:x,y,width,height')
    return name, rectangle(rect)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('reference',type=Path); p.add_argument('candidate',type=Path)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--preview-only',action='store_true')
    p.add_argument('--reason')
    p.add_argument('--reference-crop',type=rectangle)
    p.add_argument('--candidate-crop',type=rectangle)
    p.add_argument('--resample-candidate',action='store_true',help='Explicit opt-in; metrics are marked resampled')
    p.add_argument('--region',action='append',type=region,default=[])
    p.add_argument('--threshold',type=int,default=8)
    p.add_argument('--max-mae',type=float,help='Optional regression gate on same-grid metrics only')
    args=p.parse_args()
    report=compare(args.reference,args.candidate,args.out,preview_only=args.preview_only,
                   reason=args.reason,reference_crop=args.reference_crop,candidate_crop=args.candidate_crop,
                   resample_candidate=args.resample_candidate,regions=dict(args.region),threshold=args.threshold)
    print(json.dumps(report,indent=2))
    if args.max_mae is not None:
        return int(report['status']!='same-grid' or report['metrics']['mean_abs_rgb']>args.max_mae)
    return 0


if __name__=='__main__':
    raise SystemExit(main())
