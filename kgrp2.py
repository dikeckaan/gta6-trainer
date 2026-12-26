from dc import *
p=P(t=50); p.info(); b=p.base; G=b+0xE68C2A4; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if heap(x) else hex(x))
d=p.rd(G,0x40); kinds,=struct.unpack_from('<I',d,0); tab,=struct.unpack_from('<Q',d,0xc); pools,=struct.unpack_from('<Q',d,0x1c); T=d[0x3b]
id,=struct.unpack('<I',p.rd(V+0x9c,4)); vb=V-(id&0x1ffff)*0x100; print('arac dizisi',hex(vb),'senin',hex(id))
tb=b''.join(p.rd(tab+i*0x2000,min(0x2000,700*kinds*2-i*0x2000)) for i in range((700*kinds*2+0x1fff)//0x2000)); hv=b''.join(p.rd(vb+i*0x2000,0x2000) for i in range(700*0x100//0x2000+1))
W=[];O=[]
for n in range(700):
    e=hv[n*0x100:n*0x100+0x100]; i,=struct.unpack_from('<I',e,0x9c)
    if i&0x1ffff!=n or (i>>17)&0x1f!=2: continue
    row=struct.unpack_from(f'<{kinds}H',tb,n*kinds*2)
    if all(x==0xffff for x in row): continue
    (W if row[T]!=0xffff else O).append((n,e,row))
print('kayitli',len(W),'kayitsiz',len(O))
for bit in range(0x100*8):
    f=lambda L: sum((e[bit>>3]>>(bit&7))&1 for _,e,_ in L)
    a,c=f(W),f(O)
    if (a==len(W) and c==0) or (a==0 and c==len(O)): print('AYIRAN BIT',hex(bit>>3),bit&7)
print('diger sutunlar',[(hex(k),sum(r[k]!=0xffff for *_,r in W),sum(r[k]!=0xffff for *_,r in O)) for k in range(kinds) if any(r[k]!=0xffff for *_,r in W+O)][:63])
m=b+0xadf2cd8
def dump(a,n,t):
    x=p.rd(a,n); print(t,hex(a))
    for i in range(0,n-15,16):
        w=struct.unpack_from('<4I',x,i); q=struct.unpack_from('<2Q',x,i)
        if any(w): print(f'  +{i:03x}',' '.join(f'{y:08x}' for y in w),[name(y) for y in q if heap(y) or b<=y<b+0xe7c8000])
dump(m,0x4d8,'yonetici'); dump(0x10166ae950,0xc0,'ortak')
