import time
from vcomp import *
p=P(t=50); p.info(); b=p.base; hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
V=p.q(b+A_VEH) or 0; R=0; print('arac',hex(V))
for i in range(120):
    q=p.rd(rb+i*rs,16)
    if not q: break
    if V and struct.unpack('<QQ',q)[1]==V: R=rb+i*rs
if not R: print('satir yok'); raise SystemExit
z=struct.unpack('<2Q',p.rd(R+0x1d8,16)); hdr=lambda: struct.unpack('<6I',p.rd(R+0x1c0,24)); print('bas',[hex(x) for x in hdr()],[hex(x) for x in z])
def fmt(d,a,n):
    o=[]
    for i in range(a,a+n,4):
        u,=struct.unpack_from('<I',d,i); f,=struct.unpack_from('<f',d,i); o.append(f'{f:.4g}' if 1e-4<abs(f)<1e6 else ('0' if u==0 else f'{u:x}'))
    return ' '.join(o)
for nm,a in zip(('A','B'),z):
    A=p.rd(a,0x2000); h0=hdr(); t=time.time()
    while time.time()-t<8 and hdr()[4]==h0[4]: time.sleep(.05)
    B=p.rd(a,0x2000); h1=hdr(); print(nm,hex(a),'sayac',h0[4],'->',h1[4],'(mod128)',h0[4]%128,h1[4]%128)
    if A and B: print('  degisen',[hex(i) for i in range(0,0x2000,4) if A[i:i+4]!=B[i:i+4]][:70])
    if B:
        for i in range(0,0x180,0x30): print('  ',hex(i),fmt(B,i,0x30))
