#!/usr/bin/env python3
"""Independent checks for the observed polygon-only WMF and headline fills."""
import collections
import math
import struct
import sys
from verify_binary import inputs, records, stream, u16, u32, check_headline


def wmf(data):
    assert data[:4] == bytes.fromhex('d7cdc69a')
    assert u16(data, 24) == 9 and u16(data, 22) in (1, 2)
    end = 22 + 2*u32(data, 28)
    assert 40 <= end <= len(data)
    slots = [None]*u16(data, 32)
    x0, y0, x1, y1 = struct.unpack_from('<4h', data, 6)
    dx, dy = x1-x0, y1-y0
    polygons = points = 0
    offset = 40
    eof = False
    while offset < end:
        words, op = struct.unpack_from('<IH', data, offset)
        assert words >= 3 and offset+2*words <= end
        p = data[offset+6:offset+2*words]
        offset += 2*words
        if op == 0:
            assert not p and offset == end
            eof = True
            break
        if op == 0x103:
            assert u16(p, 0) == 8
        elif op == 0x20b:
            y0, x0 = struct.unpack_from('<hh', p)
        elif op == 0x20c:
            dy, dx = struct.unpack_from('<hh', p)
        elif op in (0x106, 0x102):
            assert u16(p, 0) in (1, 2)
        elif op == 0x104:
            assert u16(p, 0) == 13
        elif op in (0x105, 0x201, 0x12e):
            u16(p, 0)
        elif op in (0x2fa, 0x2fc):
            assert u16(p, 0) in ((0, 5) if op == 0x2fa else (0, 1))
            assert len(p) >= (10 if op == 0x2fa else 8)
            slots[slots.index(None)] = op
        elif op in (0x12d, 0x1f0):
            i = u16(p, 0)
            assert slots[i] is not None
            if op == 0x1f0:
                slots[i] = None
        elif op == 0x324:
            count = u16(p, 0)
            assert count >= 2 and len(p) == 2+4*count and dx and dy
            points += count
            polygons += 1
            for x, y in struct.iter_unpack('<hh', p[2:]):
                assert math.isfinite((x-x0)/dx) and math.isfinite((y-y0)/dy)
        else:
            raise ValueError(f'Unsupported WMF opcode {op:#x}')
    assert eof and polygons
    return polygons, points


def headline(data):
    d = len(data)-128
    e = d+64
    start = 0x78+u32(data,e+12)
    q = data[start:start+u32(data,e+16)]
    font_end = 0x3c+u32(q,0x38)
    text = check_headline(data)
    if u32(q,font_end+0x40) != 2:
        return text, []
    n = u32(q,font_end+0x90)
    assert 0 < n <= 256 and font_end+0x94+14*n <= len(q)
    stops=[]
    for i in range(n):
        r,g,b,mid,pos=struct.unpack_from('<3Hff',q,font_end+0x94+14*i)
        assert 0 <= pos <= 1 and 0 <= mid <= 1
        stops.append((f'#{round(r/257):02x}{round(g/257):02x}{round(b/257):02x}',round(pos,4)))
    return text,stops


if __name__ == '__main__':
    totals=collections.Counter()
    unique=set()
    for name,raw in inputs(sys.argv[1:]):
        totals['documents']+=1
        for rid,(t,data) in records(stream(raw)).items():
            if t==0xb:
                start=10+u16(data,8)
                image=data[start:start+u32(data,4)]
                if image[:4]==bytes.fromhex('d7cdc69a'):
                    p,n=wmf(image)
                    totals.update(wmf_records=1,polygons=p,points=n)
                    unique.add(image)
                    print(f'{name}: asset {rid:#x}: {p} polygons, {n} points')
            if t==0x22 and data[0x7c:0x85]==b'Headline\0':
                text,stops=headline(data)
                if stops:
                    totals.update(gradient_headlines=1,gradient_stops=len(stops))
                    print(f'{name}: headline {rid:#x}: {text!r}: {stops}')
    totals['unique_wmf_assets']=len(unique)
    print(dict(totals))
