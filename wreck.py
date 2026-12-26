from collections import Counter
from vcomp import *
p=P(t=50); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000
id0=struct.unpack('<I',p.rd(V+0x9c,4))[0]; vb=V-(id0&0x1ffff)*0x100; W=0x1154775540
def tab(rows,kinds):
    N=700*kinds*2; R=b''.join(p.rd(rows+i,min(0x2000,N-i)) for i in range(0,N,0x2000)); return [struct.unpack_from(f'<{kinds}H',R,i*kinds*2) for i in range(700)]
rA=tab(p.q(b+0xDBF7FD0),51); G=p.rd(b+0xE68C2A4,0x40); rB=tab(struct.unpack_from('<Q',G,0xc)[0],63); plA=p.q(b+0xDBF7FE0); plB,=struct.unpack_from('<Q',G,0x1c)
w=(W-vb)//0x100; n=(V-vb)//0x100; phys=[i for i in range(700) if rA[i][6]!=0xffff and rA[i][0x2c]!=0xffff and i not in (w,n)]
q=p.rd(W,0x100); print('ezik araba var mi',rA[w][6]!=0xffff, hex(struct.unpack_from('<I',q,0x9c)[0]),'konum',[round(x,1) for x in struct.unpack_from('<3f',q,0x70)],'| su anki',hex(V),'| karsilastirma',len(phys))
def fl(x): return struct.unpack('<f',struct.pack('<I',x))[0]
def sh(x):
    f=fl(x); return round(f,3) if f==f and 1e-3<abs(f)<1e6 else (x if x<100000 else hex(x))
smp=phys[:60]
for nm,r,pl,K,skip in (('A',rA,plA,51,{1}),('B',rB,plB,63,{6,8,0xb,0xf,0x14,0x2f,0x3b})):
    for k in range(K):
        if k in skip: continue
        a,s=struct.unpack('<QQ',p.rd(pl+16*k,16)); s&=0xffffffff
        if not s or s>0x4000: continue
        L=[x for i in smp if r[i][k]!=0xffff for x in [p.rd(a+r[i][k]*s,s)] if x]
        if len(L)<12: continue
        O=[struct.unpack(f'<{s//4}I',x[:s//4*4]) for x in L]; C=[Counter(z[i] for z in O).most_common(1)[0] for i in range(s//4)]
        for t,i in (('EZIK',w),('SIMDIKI',n)):
            if r[i][k]==0xffff: continue
            m=p.rd(a+r[i][k]*s,s)
            if not m: continue
            M=struct.unpack(f'<{s//4}I',m[:s//4*4]); out=[(hex(j*4),sh(C[j][0]),sh(M[j])) for j in range(4,s//4) if C[j][1]>=.93*len(O) and M[j]!=C[j][0] and not(M[j] in(0x10,0x11) and j%2) and not (j+1<s//4 and M[j+1] in (0x10,0x11))]
            if out: print(t,nm,hex(k),len(L),out[:26])
