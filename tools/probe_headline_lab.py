#!/usr/bin/env python3
"""Reproduce the controlled XP headline lab measurements, not a pixel fidelity score."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

import cv2
import numpy as np
from PIL import Image
from verify_binary import records, stream, texts, u16, u32, check_scene
from probe_graphic_view import section
from probe_headline_effect_geometry import inspect

ROOT = Path(__file__).resolve().parents[1]


def mask(path):
    a = np.asarray(Image.open(path).convert('RGB'))
    return (a[:, :, 2] > 200) & (a[:, :, 0] < 60) & (a[:, :, 1] < 60)


def bounds(m):
    y, x = np.where(m)
    return [int(x.min()), int(y.min()), int(x.max()+1), int(y.max()+1)] if len(x) else None


def taper_fit(base, target, reverse=False):
    x0,y0,x1,y1 = bounds(base)
    X,Y = np.meshgrid(np.arange(x0,x1,dtype=np.float32),np.arange(y0,y1,dtype=np.float32))
    u = (X-x0)/(x1-x0)
    if reverse: u=1-u
    center=(y0+y1-1)/2
    target=target[y0:y1,x0:x1]
    # Sweep only the short-edge height ratio; no font, position or size fitting.
    best=(0,0)
    source=base.astype(np.uint8)
    for k in np.arange(.45,.651,.001):
        y=((Y-center)/(k+(1-k)*u)+center).astype(np.float32)
        warped=cv2.remap(source,X,y,cv2.INTER_NEAREST).astype(bool)
        score=float((warped&target).sum()/(warped|target).sum())
        if score>best[1]: best=(float(k),score)
    return {'short_edge_factor':best[0], 'mask_iou':best[1]}


def analyze(fixtures, refs):
    rows=[]
    for f in sorted(fixtures.glob('*.sig')):
        raw=f.read_bytes(); rec=records(stream(raw)); png=refs/(f.stem+'.png')
        with Image.open(png) as im:
            image_size=list(im.size)
        row={'file':f.name,'sha256':hashlib.sha256(raw).hexdigest(),
             'reference_sha256':hashlib.sha256(png.read_bytes()).hexdigest(),
             'image_size':image_size,'blue_bounds':bounds(mask(png))}
        refs_active={u32(o,0xe0) for t,o,_ in check_scene(rec,rec[u32(rec[2][1],0x12)][1]) if t in (0xe,0x16)}
        for rid,(typ,v) in rec.items():
            if rid not in refs_active or typ!=0x22: continue
            is_head=v[0x7c:0x85]==b'Headline\0'
            view=section(v,len(v)-(128 if is_head else 192),b'WEIV')
            row['view']={'flag':view[0xb0],'magnitude_angle_opacity':list(struct.unpack_from('<3f',view,0xb1)),
                         'rgb16':list(struct.unpack_from('<3H',view,0xbd)), 'softness':struct.unpack_from('<f',view,0xc3)[0]}
            if not is_head: continue
            h=section(v,len(v)-128,b'daeH'); q=h[0x3c+u32(h,0x38):]
            fill=u32(q,0x40); stroke=0x4a if fill==1 else 0x94+14*u32(q,0x90)
            row['head']={'weight_slant':list(struct.unpack_from('<HH',q,2)),
                         'warp':list(struct.unpack_from('<HH',q,0x26)), 'warp_flag':u16(q,0x36),
                         'outline':list(struct.unpack_from('<HH',q,stroke)), 'fill':fill}
            if fill==2:
                row['head']['gradient']={'type':u16(q,0x44),'angle_span':list(struct.unpack_from('<2f',q,0x4e)),
                    'stops':[list(struct.unpack_from('<3H',q,0x94+14*i))+list(struct.unpack_from('<2f',q,0x94+14*i+6)) for i in range(u32(q,0x90))]}
        for rid,layout,res,txt,fmt,paragraphs,lines,frags in texts(rec):
            if rid not in refs_active: continue
            row['text']={'value':txt,'outline_attrs':[[u16(e,8),u32(e,12)] for e in fmt if u16(e,8) in (0x10,0x11,0x12,0x14)]}
            if u32(layout,0x6c):
                warp=rec[u32(layout,0x6c)][1]
                row['text']['warp_header']=list(struct.unpack_from('<3H',warp))
        rows.append(row)
    by={r['file'][:-4]:r for r in rows}
    base=mask(refs/'hg00_base.png'); base_box=bounds(base)
    taper={n:taper_fit(base,mask(refs/(n+'.png')),n=='hg08_taper_reverse') for n in ('hg05_taper','hg08_taper_reverse')}
    depth={n:{'face_inset_left_px':by[n]['blue_bounds'][0]-base_box[0],
              'face_inset_bottom_px':base_box[3]-by[n]['blue_bounds'][3]} for n in ('hg01_extrude_color_angle_set','hg03_direction','hg04_resize','hg02_depth_hg01')}
    return {'count':len(rows),'taper_fit':taper,'depth_face_insets':depth,'head_effects':inspect([fixtures]),'specimens':rows}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--fixtures',type=Path,default=ROOT/'tests/fixtures/headline-lab')
    p.add_argument('--references',type=Path,default=ROOT/'tests/reference/headline-lab')
    a=p.parse_args(); print(json.dumps(analyze(a.fixtures,a.references),indent=2,allow_nan=False))
