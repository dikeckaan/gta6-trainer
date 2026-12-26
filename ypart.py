import time,urllib.request as u
from vcomp import *
def post(x): return u.urlopen(u.Request('http://192.168.2.62:6171/api/'+x,data=b'',headers={'X-Trainer':'1'}),timeout=5).read()
p=P(t=50); p.info(); b=p.base; hd=p.q(b+0xE68C4F8); rb,rs=struct.unpack('<QQ',p.rd(hd+16*24,16)); rs&=0xffffffff
print('Y degerleri, hasarli/hasarsiz butun satirlar')
def fmt(d,a,z): return [round(x,1) if x==x and abs(x)<1e6 else 'x' for x in struct.unpack_from(f'<{(z-a)//4}f',d,a)]
V=p.q(b+A_VEH) or 0; R=0; n=0
for i in range(120):
    q=p.rd(rb+i*rs,0x80)
    if not q: break
    vt,ow=struct.unpack_from('<QQ',q); y=struct.unpack_from('<Q',q,0x20)[0]
    if vt!=b+0x9f3b780 or not ow or not 0x1000000000<=y<0x118f700000: continue
    if ow==V: R=rb+i*rs
    f=struct.unpack_from('<3f',q,0x68); d=p.rd(y,0x740)
    if n<9 or ow==V: print('  ','BENIM' if ow==V else hex(ow),[round(x,3) for x in f],'4a0',fmt(d,0x490,0x4d0),'700',fmt(d,0x700,0x728)); n+=1
if not R: print('benim satir yok'); raise SystemExit
y=p.q(R+0x20); prev=None; first=None; ev=[]
try:
    post('car/0'); t=time.time()
    while time.time()-t<20:
        if p.q(R+8)!=V: print('satir gitti'); break
        f=struct.unpack('<3f',p.rd(R+0x68,12)); d=struct.unpack('<576I',p.rd(y,0x900)); rr=struct.unpack(f'<{rs//4}I',p.rd(R,rs))
        if first is None: first=(f,d,rr)
        if prev and f!=prev[0]:
            c=[(hex(i*4),round(struct.unpack('<f',struct.pack('<I',a))[0],3),round(struct.unpack('<f',struct.pack('<I',z))[0],3)) for i,(a,z) in enumerate(zip(prev[1],d)) if a!=z and 0x480<=i*4<0x740]
            ev.append((round(time.time()-t,2),[round(x,4) for x in f],c[:12]))
        prev=(f,d); time.sleep(.02)
finally: post('car/1')
print('olay',len(ev))
for e in ev[:14]+ev[-6:]: print(e)
fl=lambda x: struct.unpack('<f',struct.pack('<I',x))[0]
print('Y ilk->son',[(hex(i*4),round(fl(a),3),round(fl(z),3)) for i,(a,z) in enumerate(zip(first[1],d)) if a!=z and all(k==k and (k==0 or 1e-3<abs(k)<1e5) for k in (fl(a),fl(z)))][:40]); print('oran',first[0],f)
