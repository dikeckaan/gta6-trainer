import time
from dc import *
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); V=p.q(b+A_VEH) or 0
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if 0x1000000000<=x<0x118f700000 else hex(x))
for e in (ped,0x1154085c00 if ped==0x1154085400 else 0x1154085400):
    _,i2,oo=table(p,e)
    if 0x41 not in oo: print(hex(e),'0x41 yok'); continue
    a,s=oo[0x41][:2]; q=struct.unpack('<16Q',p.rd(a,0x80)); print('0x41',hex(e),hex(a),hex(s),[name(x) for x in q])
    for i in (14,15):
        z=q[i]
        if not 0x1000000000<=z<0x118f700000: print('  slot',i-14,'yok'); continue
        d=p.rd(z,0x100); print('  slot',i-14,hex(z),'vt',name(struct.unpack_from('<Q',d)[0]),'+0xBC',hex(struct.unpack_from('<I',d,0xbc)[0]))
        print('    ondalik',[(hex(k),round(f,3)) for k in range(0,0x100,4) for f in [struct.unpack_from('<f',d,k)[0]] if 1e-3<abs(f)<1e5])
        for off in range(0,0xa0,8):
            w=struct.unpack_from('<2I',d,off)
            if 1<=w[1]<=8 and w[1]<=w[0]<=64 and off+0x54<=0x100:
                try: arr,n,cap,r=records(p,z+off); tt=struct.unpack_from('<4f',d,off+0x44); print('    attribute +',hex(off),n,[round(dcur(r[k*0x44:]),2) for k in range(n)],[round(x,2) for x in tt])
                except Exception as x: pass
if 0x25 in o:
    a,s=o[0x25][:2]; print('0x25',hex(a),hex(s),'vt',name(p.q(a)),'+0x30..',[round(x,3) for x in struct.unpack('<8f',p.rd(a+0x28,32))])
# bayrak havuzu
d=p.rd(b+0xE68C2A4,0x40); pl=struct.unpack_from('<Q',d,0x1c)[0]; T=d[0x3b]; bs,st=struct.unpack('<QQ',p.rd(pl+16*T,16)); print('havuz',hex(bs),hex(st),'T',hex(T)); pp=struct.unpack('<3f',p.rd(ped+0x70,12)); n=0; nr=[]
for i in range(1200):
    q=p.rd(bs+i*(st&0xffffffff),0x18)
    if not q: print('son',i); break
    v,ow,f=struct.unpack('<QQQ',q); 
    if v!=b+0x9f3b810: 
        if v: print('vt farkli',i,name(v)); break
        continue
    ow&=~15
    if not ow: continue
    n+=1; id=struct.unpack('<I',p.rd(ow+0x9c,4))[0]; ty=(id>>17)&0x1f
    if ty==2:
        q=struct.unpack('<3f',p.rd(ow+0x70,12)); ds=sum((x-y)**2 for x,y in zip(q,pp))**.5; nr.append((round(ds,1),hex(ow),hex(f)))
print('dolu',n,'en yakin araclar',sorted(nr)[:10],'arac',hex(V),'arac konum uzaklik',round(sum((x-y)**2 for x,y in zip(struct.unpack('<3f',p.rd(V+0x70,12)),pp))**.5,1) if V else '')
