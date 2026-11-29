#!/usr/bin/env python3
"""Independent, read-only research inventory for Path/Headline VIEW sections.

Uses the research CFB reader, not the production decoder. Raw field names
identify offsets, not established semantics. No native Qt or Pillow required.
"""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import struct

from verify_binary import inputs, stream, records, check_scene, u16, u32, check_headline

ROOT = Path(__file__).resolve().parents[1]


def section(data, directory, tag):
    for entry in range(directory, len(data), 32):
        if data[entry:entry+4] != tag:
            continue
        start = 0x78 + u32(data, entry+12)
        size = u32(data, entry+16)
        if start < 0x78 or start+size > directory:
            raise ValueError(f'Invalid {tag!r} section extent')
        return data[start:start+size]
    raise ValueError(f'Missing {tag!r} section')


def inspect(paths):
    rows, seen = [], set()
    stats = Counter()
    for name, raw in inputs(paths):
        digest = hashlib.sha256(raw).hexdigest()
        if digest in seen:
            continue
        seen.add(digest)
        stats['unique_documents'] += 1
        rec = records(stream(raw))
        refs = defaultdict(list)
        for t, obj, depth in check_scene(rec, rec[u32(rec[2][1], 0x12)][1]):
            if t == 0x16:
                refs[u32(obj, 0xe0)].append(obj)
        for rid, (typ, data) in rec.items():
            if typ != 0x22:
                continue
            if data[0x7c:0x81] == b'Path\0':
                kind, size = 'Path', 192
            elif data[0x7c:0x85] == b'Headline\0':
                kind, size = 'Headline', 128
            else:
                continue
            view = section(data, len(data)-size, b'WEIV')
            cdoc = section(data, len(data)-size, b'CODC')
            w, h = struct.unpack_from('<2f', view, 0x370)
            a, b, c = struct.unpack_from('<3f', view, 0xb1)
            row = dict(file=name, sha256=digest, record_id=hex(rid), kind=kind,
                       text=check_headline(data).decode('latin1') if kind == 'Headline' else None,
                       cdoc_98_u16=u16(cdoc, 0x98), view_b0_u8=view[0xb0],
                       view_b1_b5_b9_f32=[a,b,c], view_bd_c7_hex=view[0xbd:0xc7].hex(),
                       view_370_374_f32=[w,h], view_378_matrix=list(struct.unpack_from('<4f', view, 0x378)),
                       references=[])
            stats[kind] += 1
            stats[f'view_b0_{view[0xb0]}'] += 1
            for obj in refs[rid]:
                x,y,x2,y2 = struct.unpack_from('<4i', obj, 0xb8)
                flags = u32(obj, 0x60)
                scale_match = abs(1.25*w-(x2-x)) < .02 and abs(1.25*h-(y2-y)) < .02
                flag_match = bool(flags & 0x10000) == bool(view[0xb0])
                stats['scene_references'] += 1
                stats['scale_1_25_matches'] += scale_match
                stats['shadow_bit_agreements'] += flag_match
                row['references'].append(dict(bounds=[x,y,x2,y2], flags_60=hex(flags),
                                               scale_1_25_match=scale_match,
                                               shadow_bit_agreement=flag_match))
            rows.append(row)
    return {'summary':dict(stats), 'records':rows}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('paths', nargs='*', default=[str(ROOT/'tests/fixtures')])
    p.add_argument('--out', type=Path, default=ROOT/'build/research/graphic-view.json')
    args=p.parse_args()
    report=inspect(args.paths)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(report['summary'], indent=2))
    print('Report:', args.out)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
