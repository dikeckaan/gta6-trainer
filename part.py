import time,numpy as np,warnings
from vcomp import *
warnings.filterwarnings('ignore')
p=P(t=50); p.info(); b=p.base; hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
V=p.q(b+A_VEH) or 0; R=0; print('arac',hex(V)); heap=lambda x:0x1000000000<=x<0x118f700000
for i in range(120):
    q=p.rd(rb+i*rs,16)
    if not q: break
    if V and struct.unpack('<QQ',q)[1]==V: R=rb+i*rs
if not R: print('satir yok'); raise SystemExit
d=p.rd(R,rs); print('R+190..1f0',[hex(x) for x in struct.unpack_from('<12Q',d,0x190)])
print('R gostergeler',[(hex(i),hex(struct.unpack_from('<Q',d,i)[0])) for i in range(0,rs-7,8) if heap(struct.unpack_from('<Q',d,i)[0])])
id,o=vtable(p,V); blk={hex(k):(a,min(s,0x4000)) for k,(a,s,x) in o.items() if k!=1}; blk['R']=(R,rs); blk['V']=(V,0x500); seen=set()
def add(k,a,s,z):
    x=p.rd(a,s)
    if not x: return
    for i in range(0,s-7,8):
        q=struct.unpack_from('<Q',x,i)[0]
        if heap(q) and not q&7 and q not in seen and not any(a2<=q<a2+s2 for a2,s2 in blk.values()): seen.add(q); blk[f'{k}+{i:x}->']=(q,z)
for k,(a,s) in list(blk.items()): add(k,a,s,0xc00 if k=='R' else 0x600)
for k in [k for k in blk if k.startswith('R+')]: add(k,*blk[k],0x400)
print('blok',len(blk)); S={k:[] for k in blk}; C=[]; t=time.time()
while time.time()-t<26:
    if p.q(b+A_VEH)!=V or p.q(R+8)!=V: print('arac degisti',round(time.time()-t,1)); break
    c0=p.q(R+0x1cc); sn={k:p.rd(a,s) for k,(a,s) in blk.items()}; c1=p.q(R+0x1cc)
    C.append((c0&0xffffffff,c1&0xffffffff)); 
    for k,x in sn.items(): S[k].append(x)
print('ornek',len(C),'sayac',C[0],C[-1]); n=len(C)
# iki ornek arasinda (once.c0 == sonra.c1) ise darbe yok
quiet=np.array([C[i][0]==C[i+1][1] for i in range(n-1)]); print('sakin aralik',int(quiet.sum()),'darbeli',int((~quiet).sum()))
out=[]
for k,L in S.items():
    if any(x is None or len(x)!=len(L[0]) for x in L): continue
    m=len(L[0])//4*4; I=np.array([np.frombuffer(x[:m],'<u4') for x in L]); ch=I[1:]!=I[:-1]
    ok=(ch[quiet].sum(0)==0)&(ch[~quiet].sum(0)>=2)
    for i in np.where(ok)[0]:
        f=np.array([np.frombuffer(x[i*4:i*4+4],'<f4')[0] for x in L]).astype('f8'); dv=np.diff(f); fin=np.isfinite(f).all() and np.abs(f).max()<1e6 and np.abs(f).max()>1e-4
        mono='artan' if fin and (dv>=0).all() else 'azalan' if fin and (dv<=0).all() else ''
        out.append((0 if mono else 1,k,hex(i*4),hex(blk[k][0]+i*4),int(ch[:,i].sum()),mono,[round(float(v),4) for v in f[::max(1,n//6)]] if fin else [hex(int(v)) for v in I[::max(1,n//5),i]]))
for x in sorted(out)[:60]: print(x[1:])
