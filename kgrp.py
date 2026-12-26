from dc import *
from collections import Counter
p=P(t=50); p.info(); b=p.base; G=b+0xE68C2A4; V=p.q(b+A_VEH) or 0; heap=lambda x:0x1000000000<=x<0x118f700000
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if heap(x) else hex(x))
g=p.rd(G-0x24,0x238); d=g[0x24:]; kinds,=struct.unpack_from('<I',d,0); tab,=struct.unpack_from('<Q',d,0xc); pools,=struct.unpack_from('<Q',d,0x1c); T=d[0x3b]; print('kinds',kinds,'tab',hex(tab),'pools',hex(pools),'T',hex(T))
bs,st=struct.unpack('<QQ',p.rd(pools+16*T,16)); print('havuz',hex(bs),hex(st)); rec={}; free=0
for i in range(900):
    q=p.rd(bs+i*0x28,0x28)
    v,ow=struct.unpack_from('<QQ',q)
    if v!=b+0x9f3b810: print('havuz sonu',i); break
    if not ow&~15: free+=1; 
    if i<3 or (not ow&~15 and free<4): print('  slot',i,q.hex(' ',4))
    if ow&~15: rec[ow&~15]=(i,ow&15,q[0x10:0x28].hex())
print('dolu',len(rec),'bos',free)
# arac tablosu satirlari
VP=p.q(b+0xE68C2A4+0) ; vs={}
for ow,(i,fl,h) in rec.items():
    id,=struct.unpack('<I',p.rd(ow+0x9c,4)); ty=(id>>17)&0x1f; n=id&0x1ffff
    if ty!=2: continue
    e,=struct.unpack('<H',p.rd(tab+(n*kinds+T)*2,2)); vs[ow]=(i,e,fl,h)
print('kayitli arac',len(vs),'tablo uyuyor',sum(i==e for i,e,_,_ in vs.values()),'sahip alt bitleri',Counter(f for _,_,f,_ in vs.values()),Counter(h for *_,h in vs.values()).most_common(6))
print('senin arac',hex(V),vs.get(V))

mg,=struct.unpack('<Q',p.rd(G-0xc,8)); print('yonetici dizisi',hex(mg)); m,=struct.unpack('<Q',p.rd(mg+8*T,8)); print('T yonetici',name(m), 'komsular',[name(x) for x in struct.unpack('<6Q',p.rd(mg+8*(T-2),48))])
def dump(a,n):
    x=p.rd(a,n)
    if not x: print('okunmadi'); return
    for i in range(0,n-15,16):
        w=struct.unpack_from('<4I',x,i); q=struct.unpack_from('<2Q',x,i)
        if any(w): print(f'  +{i:03x}',' '.join(f'{y:08x}' for y in w),[name(y) for y in q if heap(y) or b<=y<b+0xe7c8000])
if heap(m) or b<=m<b+0xe7c8000: dump(m,0x140)
# ped grubu ayni yoneticiyi mi kullaniyor
GP=b+0xE68C4DC; gp=p.rd(GP-0x24,0x80); mp,=struct.unpack_from('<Q',gp,0x18); Tp=gp[0x24+0x3b]; print('ped T',hex(Tp),'yonetici',name(struct.unpack('<Q',p.rd(mp+8*Tp,8))[0]))
