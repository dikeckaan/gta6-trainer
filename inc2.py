import sys,time
from dc import *
heap=lambda x:0x1000000000<=x<0x118f700000
p=P(t=50); p.info(); b=p.base; ped=hx(p)[0]; pid=struct.unpack('<I',p.rd(ped+0x9c,4))[0]; q=p.q(b+0xCC90020); bs,es,cap=struct.unpack('<QII',p.rd(q,16)); ga,am=struct.unpack('<QI',p.rd(q+0x20,12))
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if heap(x) else hex(x))
def sh(x):
    f=struct.unpack('<f',struct.pack('<I',x))[0]; return round(f,3) if f==f and 1e-3<abs(f)<1e6 else hex(x)
g=struct.unpack(f'<{cap}I',p.rd(ga,cap*4)); act=[i for i in range(cap) if not (~g[i]&am)]; print('acik olaylar',act,'havuz basligi',[hex(x) for x in struct.unpack('<8Q',p.rd(q,64))])
def full(i): a=bs+i*es; return b''.join(p.rd(a+k,min(0x1000,es-k)) or bytes(min(0x1000,es-k)) for k in range(0,es,0x1000))
if not act: raise SystemExit
i=act[0]; S=[]; t0=time.time()
while time.time()-t0<4: S.append(struct.unpack(f'<{es//4}I',full(i))); time.sleep(.15)
w=S[-1]; ch={j*4:len({s[j] for s in S}) for j in range(es//4) if len({s[j] for s in S})>1}; print('degisen',len(ch),[(hex(k),v,sh(S[0][k//4]),sh(w[k//4])) for k,v in list(ch.items())[:60]])
def show(lo,hi):
    for o in range(lo,hi,16):
        x=w[o//4:o//4+4]
        if any(x): print(f'  +{o:04x}',[sh(y) for y in x],[name(y) for y in struct.unpack('<2Q',struct.pack('<4I',*x)) if heap(y) or b<=y<b+0xe7c8000],'*' if any(o+4*z in ch for z in range(4)) else '')
show(0,0x140); print('...'); show(0x2a00,0x2d40); print('... son'); show(es-0x120,es)
nz=[o for o in range(0,es,0x100) if any(w[o//4:o//4+64])]; print('dolu bloklar',[hex(o) for o in nz])
