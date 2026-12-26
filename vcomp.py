from rec import *
def vtable(p,V):
    b=p.base; k=struct.unpack('<I',p.rd(b+0xDBF7FB0,4))[0]; cap=struct.unpack('<I',p.rd(b+0xDBF7FC0,4))[0]
    assert k==51 and cap==700,(k,cap)
    rows=p.q(b+0xDBF7FD0); pools=p.q(b+0xDBF7FE0); id=struct.unpack('<I',p.rd(V+0x9c,4))[0]; slot=id&0x1ffff
    r=struct.unpack('<51H',p.rd(rows+slot*102,102)); h=p.rd(pools,51*16); o={}
    for i,x in enumerate(r):
        a,s=struct.unpack_from('<QQ',h,16*i); s&=0xffffffff
        if x!=0xffff and a and s: o[i]=(a+x*s,s,x)
    return id,o
if __name__=='__main__':
    p=P(t=40); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; print('arac simdi',hex(V))
    hd=p.q(b+0xE68C4F8); bs,st=struct.unpack('<QQ',p.rd(hd+16*24,16)); st&=0xffffffff; vs=[V] if V else []
    for i in range(120):
        d=p.rd(bs+i*st,0x30)
        if not d: break
        q=struct.unpack('<6Q',d)
        if q[4] and (p.q(q[1]) or 0)-b in (0xa2e9948,0xa2ea728) and q[1] not in vs: vs.append(q[1])
    for v in vs[:4]:
        id,o=vtable(p,v); print('ARAC',hex(v),hex(id),len(o),'SENIN' if v==V else '')
        for k,(a,s,x) in o.items():
            d=p.rd(a,s) or b''; vt=[(hex(i),hex(struct.unpack_from('<Q',d,i)[0]-b)) for i in range(0,min(len(d),0x40)-7,8) if b+0x9e28000<=struct.unpack_from('<Q',d,i)[0]<b+0xa34c000]
            own=[hex(i) for i in range(0,min(len(d),0x60)-7,8) if (struct.unpack_from('<Q',d,i)[0]&~15)==v]
            th=[(hex(i),f) for i in range(0,len(d)-3,4) for f in [struct.unpack_from('<f',d,i)[0]] if 100<=f<=2000 and f==round(f)]
            if v==vs[0] or th and s in (0x14c0,0x260): print('  ',hex(k),hex(a),hex(s),x,vt[:2],own[:2],th[:16])
