#!/usr/bin/env python3
"""Inspect candidate Head effect fields and VIEW geometry, without Qt.

Offsets are observations, not decoded rendering semantics. Includes allocated
but unreferenced records, identified separately from actual drawable objects.
"""
import argparse
import hashlib
import json
import math
import struct
from collections import Counter
from pathlib import Path

from verify_binary import inputs, stream, records, check_scene, check_headline, u16, u32
from probe_graphic_view import section

ROOT = Path(__file__).resolve().parents[1]


def inspect(paths):
    result, seen = [], set()
    stats = Counter()
    for name, raw in inputs(paths):
        digest = hashlib.sha256(raw).hexdigest()
        if digest in seen:
            continue
        seen.add(digest)
        rec = records(stream(raw))
        refs = Counter(u32(obj, 0xe0) for typ, obj, _ in
                       check_scene(rec, rec[u32(rec[2][1], 0x12)][1]) if typ == 0x16)
        for rid, (typ, data) in rec.items():
            if typ != 0x22 or data[0x7c:0x85] != b'Headline\0':
                continue
            head = section(data, len(data)-128, b'daeH')
            view = section(data, len(data)-128, b'WEIV')
            end = 0x3c + u32(head, 0x38)
            tail = head[end:]
            fill = u32(tail, 0x40)
            stroke = (0x4a if fill == 1 else 0x94+14*u32(tail, 0x90)
                      if fill == 2 else None)
            if stroke is None or stroke+46 > len(tail):
                continue
            secondary = stroke+36
            kind = u32(tail, secondary)
            if kind == 1:
                effect = secondary+10
            elif kind == 2 and secondary+0x54 <= len(tail):
                count = u32(tail, secondary+0x50)
                if not 0 < count <= 256:
                    continue
                effect = secondary+0x54+14*count
            else:
                continue
            if effect+48 > len(tail):
                continue
            mode1, mode2, x, y, scalar = struct.unpack_from('<HHhhd', tail, effect)
            x2, y2, scalar2 = struct.unpack_from('<hhd', tail, effect+36)
            w, h = struct.unpack_from('<2f', view, 0x370)
            view_scalar, angle, opacity = struct.unpack_from('<3f', view, 0xb1)
            direction_error = None
            if x or y:
                direction_error = math.degrees(math.remainder(math.atan2(-y, x)-angle, 2*math.pi))
            gradient = None
            if fill == 2:
                a, span = struct.unpack_from('<2f', tail, 0x4e)
                projection = abs(math.cos(a))*w+abs(math.sin(a))*h
                gradient = dict(angle=a, span=span, projection=projection,
                                projection_deficit=projection-span,
                                raw_coordinates=list(struct.unpack_from('<2i', tail, 0x46)))
            row = dict(file=name, sha256=digest, record=hex(rid),
                       text=check_headline(data).decode('latin1'), references=refs[rid],
                       view_size=[w,h], view_flag=view[0xb0], view_parameters=[view_scalar,angle,opacity],
                       warp=[u16(tail,0x26),u16(tail,0x28)],
                       effect_offset_head=end+effect, modes=[mode1,mode2],
                       displacement=[x,y], scalar_at_8=scalar,
                       displacement_at_36=[x2,y2], scalar_at_40=scalar2,
                       magnitude=math.hypot(x,y), direction_error_deg=direction_error,
                       gradient=gradient)
            result.append(row)
            stats['records'] += 1
            stats['referenced_records'] += bool(refs[rid])
            stats['repeated_displacement'] += (x,y)==(x2,y2)
            stats['repeated_scalar'] += scalar==scalar2
            stats['mode_1_5'] += (mode1,mode2)==(1,5)
    return dict(summary=dict(stats), records=result)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('paths', nargs='*', default=[str(ROOT/'tests/fixtures')])
    args = p.parse_args()
    print(json.dumps(inspect(args.paths), indent=2, allow_nan=False))
