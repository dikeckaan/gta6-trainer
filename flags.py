from vcomp import *
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); print('oyuncu',hex(ped),hex(eid),'arac',hex(p.q(b+A_VEH) or 0)); RO=(b+0x9e28000,b+0xa34c000)
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if 0x1000000000<=x<0x118f700000 else hex(x))
hd=p.q(b+0xE68C4F8); bs,st=struct.unpack('<QQ',p.rd(hd+16*24,16)); st&=0xffffffff
print('HASAR KAYITLARI +0x10')
for i in range(80):
    d=p.rd(bs+i*st,0x30)
    if not d: break
    q=struct.unpack('<6Q',d)
    if q[1]: print(' ',i,hex(q[1]),{0xa0b7f50:'KISI',0xa2e9948:'ARAC',0xa2ea728:'ARAC2'}.get((p.q(q[1]) or 0)-b,'?'),'bayrak',hex(struct.unpack_from('<I',d,0x10)[0]),hex(struct.unpack_from('<I',d,0x14)[0]),'<<< OYUNCU' if q[1]==ped else '')
for k,off in ((0x26,0x18),(0x0f,0x15d4)):
    if k not in o: print(hex(k),'yok'); continue
    a,s=o[k][0],o[k][1]; print('TUR',hex(k),hex(a),'boy',hex(s),'vt',name(p.q(a)),'sahip',hex(p.q(a+8)),'+off',[hex(x) for x in struct.unpack('<8I',p.rd((a+off-8)&~7,32))])
a=o[0x26][0]; inv=p.q(a+0x18); print('envanter',name(inv),'ilk',[name(x) for x in struct.unpack('<6Q',p.rd(inv,48))]); d=p.rd(inv,0x500)
print('+0x3a0..',[struct.unpack_from('<i',d,i)[0] for i in range(0x3a0,0x3e0,4)]); print('+0x430..',d[0x430:0x470].hex(' ',4)); a=o[0x0f][0]; print('ped +0x15b0..',p.rd(a+0x15b0,0x40).hex(' ',4))
