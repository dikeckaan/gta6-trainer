import time
from dc import *
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); a=o[0x41][0]; z=struct.unpack('<2Q',p.rd(a+0x70,16)); print('ped',hex(ped),[hex(x) for x in z])
arr,n,cap,r=records(p,z[0]+8); print('kayit dizisi',hex(arr),n)
t=time.time(); L=[]; ch={}; prev={}
while time.time()-t<14:
    d=p.rd(z[0],0x100); e=p.rd(z[1],0x100); c=p.rd(a,0x80); R=p.rd(arr,n*0x44)
    if not(d and e and c and R): continue
    T=time.time()-t; L.append((round(T,2),round(struct.unpack_from('<f',d,0x58)[0],3),[round(dcur(R[k*0x44:]),2) for k in range(n)]))
    for nm,x in (('s0',d),('s1',e),('c',c)):
        q=struct.unpack(f'<{len(x)//4}I',x)
        if nm in prev:
            for i,(u,v) in enumerate(zip(prev[nm],q)):
                if u!=v: ch.setdefault((nm,hex(i*4)),[]).append((round(T,1),hex(u),hex(v)))
        prev[nm]=q
    time.sleep(.02)
print('okuma',len(L)); print(L[:40]); print('seyrek',[(x[0],x[1]) for x in L[::max(1,len(L)//50)]])
for k,v in sorted(ch.items()): print(k,len(v),v[:4])
