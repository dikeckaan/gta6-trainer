from collections import Counter
from vcomp import *
p=P(t=50); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000; W=0x1154775540
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if heap(x) else hex(x))
id0=struct.unpack('<I',p.rd(V+0x9c,4))[0]; vb=V-(id0&0x1ffff)*0x100; rows=p.q(b+0xDBF7FD0); pools=p.q(b+0xDBF7FE0); a9,s9=struct.unpack('<QQ',p.rd(pools+16*9,16)); s9&=0xffffffff
R=b''.join(p.rd(rows+i,min(0x2000,71400-i)) for i in range(0,71400,0x2000)); L=[]
for i in range(700):
    x,=struct.unpack_from('<H',R,i*102+18)
    if x!=0xffff: d=p.rd(a9+x*s9,s9); L.append((vb+i*0x100,d,struct.unpack_from('<H',R,i*102+12)[0]!=0xffff))
print('k9',len(L))
for off in (0x10,0x14,0x18,0x1c,0x40,0x44,0x120,0x124,0xa0,0xa4,0xac):
    c=Counter(struct.unpack_from('<I',d,off)[0] for _,d,_ in L); print(hex(off),[(hex(k),v) for k,v in c.most_common(9)])
for off in (0x18,0x1c):
    n=len(L); print('bit oranlari',hex(off),{j:c for j in range(32) for c in [sum((struct.unpack_from('<I',d,off)[0]>>j)&1 for _,d,_ in L)] if c})
dm=[(v,d) for v,d,_ in L if struct.unpack_from('<Q',d,0x28)[0]]; print('+28 ek kaydi olan',len(dm),[hex(v) for v,_ in dm])
def dump(t,a,n):
    x=p.rd(a,n); print(t,hex(a))
    if not x: return
    for i in range(0,n-15,16):
        w=struct.unpack_from('<4I',x,i); f=struct.unpack_from('<4f',x,i); q=struct.unpack_from('<2Q',x,i)
        if any(w): print(f'  +{i:03x}',' '.join(f'{y:08x}' for y in w),' '.join(f'{y:.4g}' if 1e-4<abs(y)<1e7 else '.' for y in f),[name(y) for y in q if heap(y) or b<=y<b+0xe7c8000])
for v,d in L and [(v,d) for v,d,_ in L if v in (W,V)]:
    print('EZIK' if v==W else 'SIMDIKI',hex(v),[hex(x) for x in struct.unpack_from('<20I',d,0x10)]); q,=struct.unpack_from('<Q',d,0x28)
    if q: dump('ek',q,0x340)
