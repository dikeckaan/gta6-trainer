import math
from vcomp import *
from dc import hx
p=P(t=50); p.info(); b=p.base; heap=lambda x:0x1000000000<=x<0x118f700000; V=p.q(b+A_VEH) or 0; ped=hx(p)[0]; pos=lambda e: struct.unpack('<3f',p.rd(e+0x70,12)); me=pos(ped)
rows=p.q(b+0xDBF7FD0); pools=p.q(b+0xDBF7FE0); a,s=struct.unpack('<QQ',p.rd(pools+16*0x32,16)); s&=0xffffffff
R=b''.join(p.rd(rows+i,min(0x2000,71400-i)) for i in range(0,71400,0x2000)); L=[]
for i in range(700):
    x,=struct.unpack_from('<H',R,i*102+100)
    if x==0xffff: continue
    q=p.rd(a+x*s,0x100); cc,=struct.unpack_from('<Q',q,0xc0)
    if not heap(cc): continue
    d=p.rd(cc,0x200)
    if not d or struct.unpack_from('<Q',d,0)[0]!=b+0xa1e0140: continue
    e,=struct.unpack_from('<Q',d,0x40); g=p.q(e+0x20) if heap(e) else 0
    if not g or not heap(g): continue
    G=p.rd(g,0x100); v=struct.unpack_from('<Q',q,8)[0]&~15; idx=struct.unpack('<H',p.rd(e+0x12a,2))[0]
    L.append((round(math.hypot(*struct.unpack_from('<3f',G,0xd0)),2),struct.unpack_from('<I',G,0x10)[0],hex(idx),hex(v),round(math.dist(pos(v),me)),struct.unpack_from('<2H',G,0x24),hex(p.q(g)-b)))
print('oyuncu',[round(z) for z in me],'arac',hex(V))
for x in sorted(L)[:26]: print(x)
