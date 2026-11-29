#!/usr/bin/env python3
"""Inventory candidate headline gradient span adjacent to the angle.
Independent research CFB reader. No Qt, no artwork-specific renderer rules.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
from verify_binary import inputs, stream, records, u32, check_headline
from probe_graphic_view import section

ROOT = Path(__file__).resolve().parents[1]


def inspect(paths):
    seen, rows = set(), []
    for name, raw in inputs(paths):
        digest = hashlib.sha256(raw).hexdigest()
        if digest in seen:
            continue
        seen.add(digest)
        for rid, (typ, data) in records(stream(raw)).items():
            if typ != 0x22 or data[0x7c:0x85] != b'Headline\0':
                continue
            head = section(data, len(data)-128, b'daeH')
            view = section(data, len(data)-128, b'WEIV')
            end = 0x3c + u32(head, 0x38)
            if u32(head, end+0x40) != 2:
                continue
            angle, span = struct.unpack_from('<2f', head, end+0x4e)
            w, h = struct.unpack_from('<2f', view, 0x370)
            projection = abs(math.cos(angle))*w + abs(math.sin(angle))*h
            rows.append(dict(file=name, record=hex(rid), text=check_headline(data).decode('latin1'),
                             angle=angle, span_view=span, width_view=w, height_view=h,
                             span_scene_candidate=1.25*span, projected_scene=1.25*projection,
                             span_projection_ratio=span/projection))
    return rows


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('paths', nargs='*', default=[str(ROOT/'tests/fixtures')])
    args = p.parse_args()
    print(json.dumps(inspect(args.paths), indent=2, allow_nan=False))
