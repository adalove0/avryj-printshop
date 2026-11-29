#!/usr/bin/env python3
"""Independent PMW research checker. CFB v3 regular streams, not production decoder.
Usage: python3 tools/verify_binary.py <fixture directories, .sig files or zip files>.
"""
import struct as s, zipfile, pathlib, collections, hashlib
u16=lambda b,o:s.unpack_from('<H',b,o)[0]
u32=lambda b,o:s.unpack_from('<I',b,o)[0]
i32=lambda b,o:s.unpack_from('<i',b,o)[0]
def stream(b):
 ss=1<<u16(b,30)
 sec=lambda i:b[(i+1)*ss:(i+2)*ss]
 fat=[]
 for i in s.unpack_from('<109I',b,76):
  if i<0xfffffffa:fat.extend(s.unpack('<%dI'%(ss//4),sec(i)))
 def chain(i):
  out=[];seen=set()
  while i<0xfffffffa:
   assert i not in seen;seen.add(i);out.append(sec(i));i=fat[i]
  return b''.join(out)
 d=chain(u32(b,48))
 for o in range(0,len(d),128):
  n=u16(d,o+64)
  if n and d[o:o+n-2].decode('utf-16le')=='PMW Document':
   return chain(u32(d,o+116))[:u32(d,o+120)]
 raise Exception('not found')
def records(b):
 r={}
 root=u32(b,0x37)
 assert b[root-8:root-4]==bytes.fromhex("04 44 00 00")
 for o in range(root+4,root+68,4):
  p=u32(b,o)
  if not p:continue
  assert p>=8 and p+384<=len(b) and b[p-8:p-4]==bytes.fromhex("03 80 01 00")
  for j in range(64):
   t,off=s.unpack_from('<HI',b,p+j*6)
   if t:
    n=int.from_bytes(b[off-7:off-4],'little'); i=u32(b,off-4);assert off+n<=len(b);assert i not in r;r[i]=(t,b[off:off+n])
 return r
def arr(r,id):
 t,b=r[id]; es,n,_,bid=s.unpack_from('<IIII',b,2);out=b'';seen=set()
 while bid:
  assert bid not in seen;seen.add(bid);bt,bb=r[bid];assert bt==t+1; e,c,bid=s.unpack_from('<III',bb,2);assert e==es;out+=bb[14:14+c*e]
 assert len(out)==n*es
 return [out[i:i+es] for i in range(0,len(out),es)]
def texts(r):
 for id,(t,b) in r.items():
  if t==0x1f:
   res=r[u32(b,2)][1]; text=b''.join(arr(r,u32(res,4))).decode('utf-16le'); yield id,b,res,text,arr(r,u32(res,8)),arr(r,u32(res,12)),arr(r,u32(b,0x12)),arr(r,u32(b,0x16))
def chain(f,root):
 seen=set()
 while root:
  assert root not in seen and root<=len(f);seen.add(root); e=f[root-1];yield root,s.unpack('<IIHHII',e);root=u32(e,4)

def check_scene(r, data, depth=0):
    assert depth <= 32
    o=0; objects=[]
    while o<len(data):
        t,n=s.unpack_from('<HI',data,o); end=o+6+n; assert end<=len(data)
        raw=data[o:end]; o=end
        if t==0:
            assert n==0
            return objects
        if t==5:
            objects.extend(check_scene(r,raw[0xf0:],depth+1)); continue
        if t in (0xfa0,0xfa1): continue
        if t in (0xe,0x16):
            rid=u32(raw,0xe0); assert r[rid][0]=={0xe:0x1f,0x16:0x22}[t]
        objects.append((t,raw,depth))
    assert depth>0
    return objects

def check_path(b):
    d=len(b)-192; assert b[d:d+4]==b'CODC' and b[d+160:d+164]==b'PMOC'
    sec={}
    for i in range(5):
        e=d+i*32; start=0x78+u32(b,e+12); length=u32(b,e+16)
        assert start+length<=d
        sec[b[e:e+4]]=b[start:start+length]
    p=sec[b'HTAP']; q=sec[b'PORP']; assert p[12:20]==q[12:20]==b'5DSPCODR'
    n=u32(p,0x38); cmds=list(s.unpack_from('<%dH'%n,p,0x3c)); off=0x3c+2*n
    c=u32(p,off); off+=4; tail=off+c*8; assert tail+48<=len(p)
    i=0; used=0; ended=False
    while i<n and not ended:
        op=cmds[i]; i+=1
        if op==0: used+=1
        elif op==1: pass
        elif op in (2,3): used+=cmds[i]*(1 if op==2 else 3); i+=1
        elif op==4: ended=True
        else: raise ValueError(op)
    assert ended and i==n and used==c
    import math
    assert all(math.isfinite(v) for v in s.unpack_from('<%df'%(c*2),p,off))
    if u32(q,0x38)==2:
        count=u32(q,0x88); assert 0<count<=256 and 0x8c+14*count<=len(q)
        assert all(0<=s.unpack_from('<f',q,0x8c+14*i+10)[0]<=1 for i in range(count))
        return True
    return False

def check_headline(b):
    d=len(b)-128; e=d+64; assert b[e:e+4]==b'daeH'
    start=0x78+u32(b,e+12); q=b[start:start+u32(b,e+16)]
    end=0x3c+u32(q,0x38); assert q[end-1]==0
    candidates=[]
    for o in range(max(end,len(q)-4096),len(q)-8):
        if u32(q,o)!=0xffff: continue
        n=u32(q,o+4)
        if not n or not 40<=len(q)-o-8-n<=43: continue
        text=q[o+8:o+8+n]
        if text[-1:] == b'\0' and b'\0' not in text[:-1]: candidates.append(text[:-1])
    assert len(candidates)==1, candidates
    return candidates[0]

def inspect(raw):
    b=stream(raw); r=records(b); counts=collections.Counter(documents=1,records=len(r))
    root=u32(b,0x37)
    for k in range(16):
        p=u32(b,root+4+4*k)
        if p:
            for j in range(64):
                t,o=s.unpack_from('<HI',b,p+6*j)
                if t: assert b[o-8]==2 and u32(b,o-4)==k*64+j+1
    for id,(t,v) in r.items():
        if t in (0x12,0x14,0x16,0x18,0x1a,0x1c): arr(r,id); counts['arrays']+=1
        if t==0x22 and v[0x7c:0x81]==b'Path\0':
            counts['paths']+=1; counts['gradients']+=check_path(v)
        if t==0x22 and v[0x7c:0x85]==b'Headline\0':
            check_headline(v); counts['headlines']+=1
            e=len(v)-128+64; start=0x78+u32(v,e+12)
            q=v[start:start+u32(v,e+16)]; tail=q[0x3c+u32(q,0x38):]
            assert len(tail)>=0x4a
            weight,slant=u16(tail,2),u16(tail,4)
            if (weight,slant)!=(0,0): counts['styled_headlines']+=1
            if u16(tail,0x26): counts['warped_headlines']+=1
            fill=u32(tail,0x40)
            off=0x4a if fill==1 else (0x94+14*u32(tail,0x90) if fill==2 else None)
            if off is not None:
                assert off+10<=len(tail)
                counts['headline_stroke_blocks']+=1
                secondary=off+36
                if secondary+10<=len(tail):
                    kind=u32(tail,secondary)
                    effect=None
                    if kind==1: effect=secondary+10
                    elif kind==2:
                        n=u32(tail,secondary+0x50)
                        assert 0<n<=256
                        effect=secondary+0x54+14*n
                        assert effect<=len(tail)-8
                        positions=[s.unpack_from('<f',tail,secondary+0x54+14*i+10)[0] for i in range(n)]
                        assert all(0<=v<=1 for v in positions) and positions==sorted(positions)
                        counts['headline_secondary_gradient_stops']+=n
                    if effect is not None:
                        assert effect+8<=len(tail)
                        counts['headline_secondary_effect_blocks']+=1
                        if u16(tail,effect)==1 and u16(tail,effect+2)==5:
                            counts['headline_candidate_extrusions']+=1
        if t==0x22 and v[0x78:0x7c]==b'DIPL':
            d=len(v)-256; e=d+32; assert v[e:e+4]==b'WEIV'
            start=0x78+u32(v,e+12); a,b_,c,d_=s.unpack_from('<4f',v,start+0x3d8)
            assert abs(abs(a*d_-b_*c)-1)<1e-5; counts['images']+=1
            if a*d_-b_*c<0: counts['reflected_images']+=1
    for id,layout,res,text,f,p,l,fr in texts(r):
        counts['text_layouts']+=1; counts['paragraphs']+=len(p)
        if len(layout)>=0x70 and u32(layout,0x6c):
            typ,warp=r[u32(layout,0x6c)]; assert typ==0x0e and len(warp)>=0x90
            length=u16(warp,0x8e); assert 0<length<=len(warp)-0x90
            name=warp[0x90:0x90+length].rstrip(b'\0').decode('latin1')
            assert name
            counts['text_warp_references']+=1
            if name in ('Arch Up','Arch Down'):
                up=name=='Arch Up'
                assert u16(warp,0)==140 and u16(warp,2) in ((1,2) if up else (1,))
                assert u16(warp,0x4a)==(2 if up else 0)
                for offset,n in ((0x0a,2 if up else 4),(0x4e,4 if up else 2)):
                    pts=[s.unpack_from('<2i',warp,offset+8*i) for i in range(n)]
                    if n==2:
                        # Straight boundary second Y is a 16-bit coordinate.
                        pts[1]=(pts[1][0],pts[1][1]&0xffff)
                    assert all(0<=x<=1000 and 0<=y<=1000 for x,y in pts)
                    assert {pts[0][0],pts[-1][0]}=={0,1000}
                    xs=[x for x,y in pts]; assert xs==sorted(xs) or xs==sorted(xs,reverse=True)
                counts['recorded_arch_envelopes']+=1
        text_units=len(text.encode('utf-16le'))//2
        assert sum(u32(x,0) for x in p)==sum(u32(x,0) for x in l)==text_units
        cursor=0
        for x in l:
            n=u32(x,4); assert sum(u32(a,0) for a in fr[cursor:cursor+n])==u32(x,0); cursor+=n
        assert cursor==len(fr)
        for x in p:
            assert r[u32(x,4)][0]==0x20 and r[u32(x,32)][0]==3
            list(chain(f,u32(x,28)))
            assert u32(x,8)+sum(a[0] for _,a in chain(f,u32(x,12)))==u32(x,0)
    scene=check_scene(r,r[u32(r[2][1],0x12)][1]); counts['drawable_entries']+=len(scene)
    counts['group_children']+=sum(depth>0 for _,_,depth in scene)
    return counts

def inputs(paths):
    for path in map(pathlib.Path,paths):
        if path.is_dir(): yield from inputs(sorted(path.rglob('*.sig')))
        elif path.suffix.lower()=='.zip':
            with zipfile.ZipFile(path) as z:
                for n in z.namelist():
                    if n.lower().endswith('.sig'): yield f'{path.name}:{n}',z.read(n)
        else: yield str(path),path.read_bytes()

if __name__=='__main__':
    import sys
    counts=collections.Counter(); failures=[]
    for name,raw in inputs(sys.argv[1:]):
        try: counts.update(inspect(raw))
        except Exception as e: failures.append(name); print('FAIL',name,repr(e))
    print(dict(counts)); print('failures:',len(failures))
    raise SystemExit(bool(failures) or not counts['documents'])
