import time
from vcomp import *
p=P(t=50); p.info(); b=p.base; hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
V=p.q(b+A_VEH) or 0; R=0; print('arac',hex(V))
for i in range(120):
    q=p.rd(rb+i*rs,16)
    if not q: break
    if V and struct.unpack('<QQ',q)[1]==V: R=rb+i*rs
if not V: raise SystemExit
id,o=vtable(p,V); a9,s9,_=o[9]; name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else hex(x)
print('kind9',hex(a9),hex(s9),'vt',name(p.q(a9)),'sahip',hex(p.q(a9+8)))
t=time.time(); last=None; n=0; z=0; hold={}
while time.time()-t<16:
    d=p.rd(a9,s9); r=p.rd(R,0x1e0) if R else None
    if not d: break
    f=[round(x,4) for x in struct.unpack_from('<16f',d,0xc4)]; g=[round(x,4) for x in struct.unpack_from('<3f',r,0x68)] if r else None; c=struct.unpack_from('<4I',r,0x1c8) if r else None
    if g and g[0]==0: z+=1; hold.setdefault('R68=0 iken +d4',set()).add(f[4]); hold.setdefault('R68=0 iken +e8',set()).add(f[9])
    if (f,g,c)!=last and n<45: print(round(time.time()-t,2),'k9+c4..100',f,'R',g,'R1c8',c); n+=1
    last=(f,g,c); time.sleep(.015)
print('sifir okuma',z,{k:sorted(v)[:12] for k,v in hold.items()})
