import time
from dc import *
p=P(t=50); p.info(); b=p.base; fl=lambda x: struct.unpack('<f',struct.pack('<I',x))[0]
def sh(x):
    f=fl(x); return round(f,2) if f==f and 1e-3<abs(f)<1e6 else (x if x<100000 else hex(x))
ped,eid,o,N,Y,X=hx(p); a,s=o[0x4a][:2]; print('ped',hex(ped)); d=p.rd(a,s); y=struct.unpack(f'<{s//4}I',d[:s//4*4])
print('ust',{hex(k):sh(y[k//4]) for k in range(0x5ee0,0x5f80,4) if y[k//4] not in (0,0x1ffff,0xffffffff)})
for r in range(3):
    q=0x5f80+r*0x2290; print('bolge',r,hex(q),{hex(k):sh(y[(q+k)//4]) for k in range(0,0x160,4) if y[(q+k)//4] not in (0,0x1ffff,0xffffffff)})
t=time.time(); last=None; n=0
while time.time()-t<14 and n<45:
    d=p.rd(a+0x5ef0,0x4700)
    if not d: continue
    w=struct.unpack_from('<2I',d,8); k=(w,)+tuple((d[q+1],)+struct.unpack_from('<I',d,q+0x48)+(hex(struct.unpack_from('<I',d,q+0x74)[0]),struct.unpack_from('<I',d,q+0xd0)[0],round(struct.unpack_from('<f',d,q+0xd8)[0],1)) for q in (0x90,0x2320,0x45b0))
    if k!=last: print(round(time.time()-t,2),'puan/yildiz',k[0],'bolgeler (kirli,yildiz,bayrak,bitis,yaricap)',k[1:]); n+=1
    last=k; time.sleep(.01)
