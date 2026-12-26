import math
from vcomp import *
p=P(t=50); p.info(); b=p.base; heap=lambda x:0x1000000000<=x<0x118f700000
rows=p.q(b+0xDBF7FD0); pools=p.q(b+0xDBF7FE0); a,s=struct.unpack('<QQ',p.rd(pools+16*0x32,16)); s&=0xffffffff; mine=p.q(b+A_VEH) or 0
R=b''.join(p.rd(rows+i,min(0x2000,71400-i)) for i in range(0,71400,0x2000)); n=0; worst=0; tot=0
for i in range(700):
    x,=struct.unpack_from('<H',R,i*102+100)
    if x==0xffff: continue
    q=p.rd(a+x*s,0x100); c,=struct.unpack_from('<Q',q,0xc0); v=struct.unpack_from('<Q',q,8)[0]&~15
    if not heap(c) or p.q(c)!=b+0xa1e0140: continue
    e=p.q(c+0x40); g=p.q(e+0x20) if heap(e) else 0
    if not heap(g or 0): continue
    E=p.rd(e+0x50,0x70); G=p.rd(g+0x90,0x40); C=p.rd(v+0x40,0x40); f=struct.unpack('<28f',E); m=struct.unpack('<16f',G); vm=struct.unpack('<16f',C); tot+=1
    if n<4 or v==mine:
        print('BENIM' if v==mine else hex(v)); 
        for k in range(0,28,4): print('  e+%03x'%(0x50+k*4),[round(z,4) if abs(z)<1e7 else '-' for z in f[k:k+4]],E[k*4+12:k*4+16].hex())
        for k in range(0,16,4): print('  g+%03x'%(0x90+k*4),[round(z,4) if abs(z)<1e7 else '-' for z in m[k:k+4]])
        for k in range(0,16,4): print('  v+%03x'%(0x40+k*4),[round(z,4) if abs(z)<1e7 else '-' for z in vm[k:k+4]])
        n+=1
print('toplam',tot)
