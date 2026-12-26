import time
from dc import *
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); fl=lambda x: struct.unpack('<f',struct.pack('<I',x))[0]
def sh(x):
    f=fl(x); return round(f,3) if f==f and 1e-3<abs(f)<1e6 else (x if x<100000 else hex(x))
a,s=o[0x4a][:2]; A=p.rd(a,s); t=time.time(); ch={}; prev=A; n=0; tr=[]
print('ped',hex(ped),'kayit',hex(a),'boy',hex(s))
while time.time()-t<12:
    d=p.rd(a,s)
    if not d: continue
    n+=1; w=struct.unpack_from('<2I',d,0x5ef8)
    if not tr or tr[-1][1:]!=w: tr.append((round(time.time()-t,2),)+w)
    if d!=prev:
        x=struct.unpack(f'<{s//4}I',prev[:s//4*4]); y=struct.unpack(f'<{s//4}I',d[:s//4*4])
        for i,(u,v) in enumerate(zip(x,y)):
            if u!=v: ch.setdefault(i*4,[]).append((round(time.time()-t,1),sh(u),sh(v)))
    prev=d
print('okuma',n,'puan/yildiz',tr[:20])
for k in sorted(ch): print('degisen',hex(k),len(ch[k]),ch[k][:4])
y=struct.unpack(f'<{s//4}I',prev[:s//4*4])
for r in range(3):
    q=0x5f80+r*0x2290; print('bolge',r,hex(q),{hex(q+k):sh(y[(q+k)//4]) for k in range(0,0x140,4) if y[(q+k)//4] not in (0,0x1ffff,0xffffffff)})
print('ust',{hex(k):sh(y[k//4]) for k in range(0x5e00,0x5f80,4) if y[k//4] not in (0,0x1ffff,0xffffffff)})
