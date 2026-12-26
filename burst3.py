import time,sys
from collections import Counter
from vcomp import *
p=P(t=50); p.info(); b=p.base; t0=time.time(); el=lambda: round(time.time()-t0,2); T=float(sys.argv[1])
hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
fl=lambda x: struct.unpack('<f',struct.pack('<I',x))[0]
def sh(x):
    f=fl(x); return round(f,4) if f==f and 1e-4<abs(f)<1e6 else (0 if x==0 else hex(x))
def row(V):
    for i in range(120):
        q=p.rd(rb+i*rs,16)
        if not q: return 0
        if struct.unpack('<QQ',q)[1]==V: return rb+i*rs
    return 0
V=0; R=0; Y=0; lr=0; prev=None; C=Counter(); H=Counter(); D={}; n=0; nh=0; fr=0; tr=[]
while time.time()-t0<T:
    v=p.q(b+A_VEH) or 0
    if v!=V:
        V=v; R=0; prev=None
        if V: id,o=vtable(p,V); W={k:(a,min(s,0x4000)) for k,(a,s,x) in o.items() if k!=1}; print(el(),'arac',hex(V),flush=True)
        else: print(el(),'indin',flush=True)
    if not V: time.sleep(.2); continue
    if not R and time.time()-lr>.3:
        R=row(V); lr=time.time(); prev=None
        if R: Y=p.q(R+0x20) or 0; print(el(),'hasar satiri',hex(R),'Y',hex(Y),flush=True)
    if not R: time.sleep(.05); continue
    S={k:p.rd(a,s) for k,(a,s) in W.items()}; S['R']=p.rd(R,rs); S['Y']=p.rd(Y,0x900) if 0x1000000000<=Y<0x118f700000 else None
    if not S['R'] or struct.unpack_from('<Q',S['R'],8)[0]!=V: R=0; prev=None; continue
    S={k:struct.unpack(f'<{len(x)//4}I',x[:len(x)//4*4]) for k,x in S.items() if x}; r=fl(S['R'][0x6c//4]); fr+=1
    if prev:
        hit=abs(r-prev[0])>1e-4
        if hit: n+=1; tr.append((el(),round(prev[0],4),round(r,4)))
        else: nh+=1
        for k,x in S.items():
            y=prev[1].get(k)
            if y and x!=y:
                for i,(u,w) in enumerate(zip(y,x)):
                    if u!=w:
                        if hit: C[(k,i*4)]+=1; D.setdefault((k,i*4),[]).append((sh(u),sh(w)))
                        else: H[(k,i*4)]+=1
    prev=(r,S); time.sleep(.01)
print('okuma',fr,'oran degisti',n,'digerleri',nh); print(tr[:40])
nm=lambda k: k if isinstance(k,str) else hex(k)
for (k,i),c in sorted(C.items(),key=lambda z:(-z[1]/max(n,1)+H[z[0]]/max(nh,1)))[:70]:
    if n and c/n>H[(k,i)]/max(nh,1)*3+0.02: print(nm(k),hex(i),c,'/',n,'baska an',H[(k,i)],D[(k,i)][:6])
if prev:
    r=prev[0]; print('simdiki oran',r)
    for k,x in prev[1].items():
        for i,u in enumerate(x):
            f=fl(u)
            if r>0.01 and any(abs(f-g)<2e-4*max(1,abs(g)) for g in (r,1-r,4*r,1-4*r,2*r,1-2*r,1000*r,1000*(1-r),1000*(1-4*r),350*(1-r),350*(1-4*r))): print('  esit',nm(k),hex(i*4),round(f,4))
