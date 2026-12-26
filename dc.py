from rec import *
def dcomp(p,e):
    b=p.base; id=struct.unpack('<I',p.rd(e+0x9c,4))[0]; ty=(id>>17)&0x1f; d=p.rd(b+0xE68C4DC-(3-ty)*0x238,0x40)
    k=struct.unpack_from('<I',d,0)[0]; t=struct.unpack_from('<Q',d,0xc)[0]; pl=struct.unpack_from('<Q',d,0x1c)[0]; T=d[0x3b]
    if T==0xff: return None
    i=struct.unpack('<H',p.rd(t+((id&0x1ffff)*k+T)*2,2))[0]
    if i==0xffff: return None
    bs,st=struct.unpack('<QQ',p.rd(pl+16*T,16)); st&=0xffffffff
    return bs+i*st,st,T,i
if __name__=='__main__':
    p=P(t=30); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); V=p.q(b+A_VEH) or 0
    name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else hex(x)
    L=[('OYUNCU',ped),('DIGER',0x1154085400)]+([('ARACIN',V)] if V else [])
    hd=p.q(b+0xE68C4F8); bs,st=struct.unpack('<QQ',p.rd(hd+16*24,16)); st&=0xffffffff
    for i in range(40):
        q=p.rd(bs+i*st,16)
        if not q: break
        e=struct.unpack('<QQ',q)[1]
        if e and e not in [x for _,x in L]: L.append(('baska',e))
    # etraftaki kisiler
    pool=p.q(b+A_POOL); ob=p.q(pool)
    for i in range(0,600):
        a=ob+i*0x100; d=p.rd(a+0x9c,4)
        if d and struct.unpack('<I',d)[0]&0x1ffff==i and (struct.unpack('<I',d)[0]&0x3e0000)==0x60000 and a not in [x for _,x in L]: L.append(('kisi',a))
        if len(L)>30: break
    for nm,e in L:
        try: r=dcomp(p,e)
        except Exception as x: r=None
        if not r: print(nm,hex(e),'yok'); continue
        a,st,T,i=r; d=p.rd(a,min(st,0x80)); print(nm,hex(e),'tur',hex(T),hex(a),'boy',hex(st),'vt',name(struct.unpack_from('<Q',d)[0]),'sahip tamam' if (struct.unpack_from('<Q',d,8)[0]&~15)==e else hex(struct.unpack_from('<Q',d,8)[0]),'+0x10',[hex(x) for x in struct.unpack_from('<4I',d,0x10)])
