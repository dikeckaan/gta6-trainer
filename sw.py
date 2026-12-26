import time
from vcomp import *
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); V=p.q(b+A_VEH) or 0; name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if 0x1000000000<=x<0x118f700000 else hex(x))
print('oyuncu',hex(ped),hex(eid),'C3155E8',hex(p.q(b+0xC3155E8)),'arac',hex(V)); f4=lambda a,n=4: [round(x,3) for x in struct.unpack(f'<{n}f',p.rd(a,4*n))]
# Dead Eye: iki karakterde de 0x34 var mi
for e in (0x1154085c00,0x1154085400):
    _,i2,oo=table(p,e); print(hex(e),hex(i2),'0x34' , [hex(x) for x in oo[0x34]] if 0x34 in oo else 'YOK', f4(oo[0x34][0]+0x20) if 0x34 in oo else '', 'turler',len(oo),'0x44' in map(hex,oo))
# 0x34 havuzunda dolu yuvalar
cs=p.q(b+0xDC09298); bs,st=struct.unpack('<QQ',p.rd(cs+16*0x34,16)); st&=0xffffffff
for i in range(8):
    q=p.rd(bs+i*st,0x30)
    if not q: break
    print('  yuva',i,hex(bs+i*st),[name(x) for x in struct.unpack_from('<2Q',q)],[round(x,2) for x in struct.unpack_from('<4f',q,0x20)])
# araba: hasar oranlari ne siklikta geri geliyor, hangi alanlarla birlikte
hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff; R=0
for i in range(120):
    q=p.rd(rb+i*rs,16)
    if not q: break
    if struct.unpack('<QQ',q)[1]==V: R=rb+i*rs; break
print('hasar satiri',hex(R))
if R:
    t=time.time(); seq=[]
    while time.time()-t<3:
        v=f4(R+0x68,3)
        if not seq or seq[-1][1]!=v: seq.append((round(time.time()-t,3),v))
    print('3 sn icinde',len(seq),seq[:14])
    Yv=p.q(R+0x20); d=p.rd(Yv,0x800); r=p.rd(R,rs)
    v=[struct.unpack_from('<f',r,i)[0] for i in range(0,rs,4)]
    tgt=[x for _,s in seq for x in s if 0<x<1][:6]; print('hedef',tgt)
    for nm,dd in (('R',r),('Y',d)):
        print(nm,[(hex(i),round(x,4)) for i in range(0,len(dd)-3,4) for x in [struct.unpack_from('<f',dd,i)[0]] if 0.001<abs(x)<2000][:40])
