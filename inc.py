import time
from dc import *
heap=lambda x:0x1000000000<=x<0x118f700000
t0=time.time(); p=P(t=50); p.info(); b=p.base; ped=hx(p)[0]; pid=struct.unpack('<I',p.rd(ped+0x9c,4))[0]; print('oyuncu',hex(ped),'numara',hex(pid)); seen=set(); out=[]; n=0
for o in range(0xCC40000,0xCD40000,0x2000):
    if time.time()-t0>52: print('sure doldu',hex(o)); break
    d=p.rd(b+o,0x2000)
    if not d: continue
    for i in range(0,0x2000,8):
        if d[i+4]&0xfe!=0x10 or d[i+5]: continue
        q,=struct.unpack_from('<Q',d,i)
        if q in seen or not heap(q) or q&7: continue
        seen.add(q); n+=1; h=p.rd(q,0x30)
        if not h: continue
        bs,es,cap=struct.unpack_from('<QII',h,0); ga,am=struct.unpack_from('<QI',h,0x20)
        if heap(bs) and 0x9000<=es<=0x10000 and 0<cap<=256: out.append((o+i,q,bs,es,cap,ga,am)); print('havuz adayi',hex(o+i),hex(q),'taban',hex(bs),'boy',hex(es),'adet',cap,'nesil',hex(ga),hex(am))
print('bakilan',n,round(time.time()-t0,1))

for o,q,bs,es,cap,ga,am in out:
    if not heap(ga): continue
    g=struct.unpack(f'<{cap}I',p.rd(ga,cap*4)); act=[i for i in range(cap) if not (~g[i]&am)]; print(hex(o),'canli',act[:20])
    for i in act[:12]:
        a=bs+i*es; D=b''.join(p.rd(a+k,min(0x1000,es-k)) or bytes(min(0x1000,es-k)) for k in range(0,es,0x1000)); w=struct.unpack(f'<{es//4}I',D[:es//4*4])
        at=[hex(j*4) for j in range(es//4) if w[j]==pid]; print('  olay',i,hex(a),'vt',hex(struct.unpack_from('<Q',D)[0]-b),'oyuncu numarasi',at[:12],'2a78:',hex(w[0x2a78//4]),'2c2c:',hex(w[0x2c2c//4]))
