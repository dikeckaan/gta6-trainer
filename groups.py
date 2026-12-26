import time
from vcomp import *
t0=time.time(); p=P(t=50); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000
id0=struct.unpack('<I',p.rd(V+0x9c,4))[0]; n=id0&0x1ffff; print('arac',hex(V),'sira',n)
lo,hi=0xD800000,0xE7C8000; bad=0; seen={}; found=[]
D={}
for o in range(lo,hi,0x2000):
    d=p.rd(b+o,0x2000)
    if d is None: bad+=1; continue
    D[o]=d
print('okunan',len(D),'okunmayan',bad,round(time.time()-t0,1))
cand=0
for o,d in D.items():
    d=d+(D.get(o+0x2000,b'')[:32])
    for i in range(0,0x2000,4):
        if i+24>len(d): break
        if d[i+4]!=0x10 and d[i+4]!=0x11 or d[i+20]!=0x10 and d[i+20]!=0x11: continue
        r,=struct.unpack_from('<Q',d,i); q,=struct.unpack_from('<Q',d,i+16)
        if not(heap(r) and heap(q)) or q&7 or r&1 or (r,q) in seen: continue
        seen[(r,q)]=o+i; cand+=1
        if time.time()-t0>50: break
        h=p.rd(q,48)
        if not h: continue
        z=struct.unpack('<6Q',h); ok=sum(heap(z[j]) and 8<=(z[j+1]&0xffffffff)<=0x20000 for j in (0,2,4))
        if ok<2: continue
        found.append((o+i,r,q))
print('aday',cand,'tablo gibi',len(found),round(time.time()-t0,1))
for o,r,q in found:
    pre=p.rd(b+o-0x20,0x20); w=struct.unpack('<8I',pre); print(hex(o),hex(r),hex(q),'once',[hex(x) for x in w])
