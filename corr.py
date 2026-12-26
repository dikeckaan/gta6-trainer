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
id,o=vtable(p,V); blk={hex(k):(a,min(s,0x4000)) for k,(a,s,x) in o.items() if k!=1}; blk['R']=(R,rs); blk['V']=(V,0x500)
seen={a for a,s in blk.values()}
for k,(a,s) in list(blk.items()):
    d=p.rd(a,s)
    if not d: continue
    for i in range(0,s-7,8):
        q=struct.unpack_from('<Q',d,i)[0]
        if heap(q) and not q&7 and q not in seen and not any(a2<=q<a2+s2 for a2,s2 in blk.values()): seen.add(q); blk[f'{k}+{i:x}->']=(q,0x400)
print('blok',len(blk)); S={k:[] for k in blk}; r=[]
try:
    post('car/0'); time.sleep(.3); t=time.time()
    while time.time()-t<25:
        if p.q(b+A_VEH)!=V or p.q(R+8)!=V: print('arac degisti',round(time.time()-t,1)); break
        f0=struct.unpack('<3f',p.rd(R+0x68,12)); snap={k:p.rd(a,s) for k,(a,s) in blk.items()}; f1=struct.unpack('<3f',p.rd(R+0x68,12))
        r.append([(x+y)/2 for x,y in zip(f0,f1)])
        for k,x in snap.items(): S[k].append(x)
finally: post('car/1')
r=np.array(r); print('ornek',len(r),'oranlar ilk',r[0].round(4),'son',r[-1].round(4))
out=[]
for j in (0,1,2):
    y=r[:,j]
    if len(y)<6 or y.max()-y.min()<0.003: print('oran',j,'degismedi'); continue
    for k,L in S.items():
        if any(x is None or len(x)!=len(L[0]) for x in L): continue
        m=len(L[0])//4*4
        for nm,dt in (('f','<f4'),('i','<i4')):
            A=np.array([np.frombuffer(x[:m],dt) for x in L]).astype('f8'); ok=np.isfinite(A).all(0)&(np.ptp(A,axis=0)>0)&(np.abs(A).max(0)<1e9)
            if nm=='f': ok&=(np.abs(A).max(0)>1e-6)
            idx=np.where(ok)[0]
            if not len(idx): continue
            Z=A[:,idx]-A[:,idx].mean(0); yy=y-y.mean(); c=(Z*yy[:,None]).sum(0)/np.sqrt((Z**2).sum(0)*(yy**2).sum())
            for i,cc in zip(idx,c):
                if abs(cc)>0.985: out.append((j,round(float(cc),5),k,hex(i*4),nm,[round(float(v),4) for v in A[::max(1,len(A)//6),i]]))
for x in sorted(out,key=lambda z:(z[0],-abs(z[1])))[:80]: print(x)
