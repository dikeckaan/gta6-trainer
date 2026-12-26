import pickle
from vcomp import *
p=P(t=50); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if heap(x) else hex(x))
id,o=vtable(p,V); print('arac',hex(V))
def dump(t,a,n):
    x=p.rd(a,n); print(t,hex(a))
    for i in range(0,n-15,16):
        w=struct.unpack_from('<4I',x,i); f=struct.unpack_from('<4f',x,i); q=struct.unpack_from('<2Q',x,i)
        if any(w): print(f'  +{i:03x}',' '.join(f'{y:08x}' for y in w),' '.join(f'{y:.4g}' if 1e-6<abs(y)<1e7 else '.' for y in f),[name(y) for y in q if heap(y) or b<=y<b+0xe7c8000])
dump('k9',o[9][0],0x140)
# ayni kaydi tasiyan diger araclar
rows=p.q(b+0xDBF7FD0); pools=p.q(b+0xDBF7FE0); a9,s9=struct.unpack('<QQ',p.rd(pools+16*9,16)); s9&=0xffffffff; n=0; same=[]
R=p.rd(rows,0x2000)
for k in range(1,9): R+=p.rd(rows+k*0x2000,0x2000)
vb=V-(id&0x1ffff)*0x100; L=[]
for i in range(700):
    x,=struct.unpack_from('<H',R,i*102+18)
    if x==0xffff: continue
    d=p.rd(a9+x*s9,s9); own=struct.unpack_from('<Q',d,8)[0]&~15; L.append((own,[round(z,3) for z in struct.unpack_from('<13f',d,0xd0)],struct.unpack_from('<4I',d,0x100)))
print('k9 tasiyan',len(L)); 
for x in sorted(L,key=lambda z:-sum(abs(v) for v in z[1] if v==v and abs(v)<10))[:14]: print('BENIM' if x[0]==V else hex(x[0]),x[1],[hex(y) for y in x[2]])
