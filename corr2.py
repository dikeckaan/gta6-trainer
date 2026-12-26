import time,urllib.request as u,numpy as np,warnings
from vcomp import *
warnings.filterwarnings('ignore')
def post(x): return u.urlopen(u.Request('http://192.168.2.62:6171/api/'+x,data=b'',headers={'X-Trainer':'1'}),timeout=5).read()
p=P(t=50); p.info(); b=p.base; hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
V=p.q(b+A_VEH) or 0; R=0; print('arac',hex(V))
for i in range(120):
    q=p.rd(rb+i*rs,16)
    if not q: break
    if struct.unpack('<QQ',q)[1]==V and V: R=rb+i*rs
if not R: print('satir yok'); raise SystemExit
heap=lambda x:0x1000000000<=x<0x118f700000
id,o=vtable(p,V); blk={hex(k):(a,min(s,0x4000)) for k,(a,s,x) in o.items() if k!=1}; blk['R']=(R,rs); blk['V']=(V,0x500); yy0=p.q(R+0x20); blk['Y']=(yy0,0x900) if heap(yy0) else (V,0x10)
seen={a for a,s in blk.values()}
for k,(a,s) in list(blk.items()):
    d=p.rd(a,s)
    if not d: continue
    for i in range(0,s-7,8):
        q=struct.unpack_from('<Q',d,i)[0]
        if heap(q) and not q&7 and q not in seen and not any(a2<=q<a2+s2 for a2,s2 in blk.values()): seen.add(q); blk[f'{k}+{i:x}->']=(q,0x400)
print('blok',len(blk)); S={k:[] for k in blk}; r=[]; pos=lambda: np.array(struct.unpack('<3f',p.rd(V+0x70,12))); q0=pos()
try:
    post('car/0'); time.sleep(.3); t=time.time()
    while time.time()-t<25:
        if p.q(b+A_VEH)!=V or p.q(R+8)!=V: print('arac degisti',round(time.time()-t,1)); break
        q1=pos()
        if np.linalg.norm(q1-q0)>60: print('araba atladi',round(time.time()-t,1)); break
        q0=q1
        f0=struct.unpack('<3f',p.rd(R+0x68,12)); snap={k:p.rd(a,s) for k,(a,s) in blk.items()}; f1=struct.unpack('<3f',p.rd(R+0x68,12))
        r.append([(x+y)/2 for x,y in zip(f0,f1)])
        for k,x in snap.items(): S[k].append(x)
finally: post('car/1')
r=np.array(r); print('ornek',len(r),'oranlar ilk',r[0].round(4),'son',r[-1].round(4))
out=[]
for j in (0,1,2):
    y=r[:,j]; nd=len(set(y.round(4))); print('oran',j,'farkli deger',nd,'aralik',round(float(np.ptp(y)),4) if len(y) else 0)
    if nd<6: continue
    for k,L in S.items():
        if any(x is None or len(x)!=len(L[0]) for x in L): continue
        m=len(L[0])//4*4
        for nm,dt in (('f','<f4'),('i','<i4')):
            A=np.array([np.frombuffer(x[:m],dt) for x in L]).astype('f8'); ok=np.isfinite(A).all(0)&(np.ptp(A,axis=0)>0)&(np.abs(A).max(0)<1e7)&(np.ptp(A,axis=0)>(1e-4 if nm=='f' else 3))
            for i in np.where(ok)[0]:
                a=A[:,i]
                if len(set(a.round(4)))<5: continue
                c=np.polyfit(a,y,1); e=np.abs(np.polyval(c,a)-y); q=np.quantile(e,.9)/np.ptp(y)
                if q<0.12: out.append((j,round(float(q),4),k,hex(i*4),nm,[round(float(v),4) for v in a[::max(1,len(a)//6)]]))
for x in sorted(out,key=lambda z:(z[0],z[1]))[:45]: print(x)
