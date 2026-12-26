import time,pickle,sys,json,urllib.request as u
from vcomp import *
p=P(t=50); p.info(); b=p.base; t0=time.time(); el=lambda: time.time()-t0
def st8(): return json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=3))
V=0
while el()<14:
    V=p.q(b+A_VEH) or 0
    if V: break
    time.sleep(.3)
if not V: print('araca binilmedi'); sys.exit()
id,o=vtable(p,V); W={f'C{k:x}':(a,s) for k,(a,s,x) in o.items() if s<=0x4000}
if 'C0' in W and 'C1' in W and W['C0']==W['C1']: del W['C1']
W['V']=(V,0x100)
nk=61; hd=p.q(b+0xE68C4F8); H=p.rd(hd,16*nk); rows=p.q(b+0xE68C4E8)
for i in range(600):
    bs,s=struct.unpack_from('<QQ',H,16*24); s&=0xffffffff; d=p.rd(bs+i*s,0x30)
    if not d: break
    q=struct.unpack('<6Q',d)
    if q[1]==V: W['R']=(bs+i*s,s); W['Y']=(q[4],0x800); break
print('arac',hex(V),hex(id),'bilesen',len(W),'bekleme',round(el(),1),flush=True)
Yv=W['Y'][0] if 'Y' in W else 0
if Yv:
    for a0,a1 in ((0x1000000000,0x104b700000),):
        h,l=p.scan(a0,a1,8,Yv)
        for a,j in h[:14]:
            c=p.rd(a-0x40,0x100); k='L%x'%a
            if c: W[k]=(a-0x40,0x200); print('Y baglantisi',hex(a),[round(f,2) for f in struct.unpack('<64f',c) if 1<=abs(f)<1e5][:12],flush=True)
prev={k:p.rd(a,n) for k,(a,n) in W.items()}; W={k:v for k,v in W.items() if prev[k]}; prev={k:v for k,v in prev.items() if v}; first=dict(prev); ch={}; n=0; s0=st8(); off=s0['now']/1000-el(); t1=el()
while el()-t1<36 and el()<50:
    if p.q(b+A_VEH)!=V: print('aractan inildi',round(el()-t1,1)); break
    n+=1
    for k,(a,sz) in W.items():
        e=p.rd(a,sz)
        if not e or e==prev[k]: continue
        x=struct.unpack(f'<{sz//4}I',e[:sz//4*4]); y=struct.unpack(f'<{sz//4}I',prev[k][:sz//4*4])
        for i,(m,z) in enumerate(zip(x,y)):
            if m!=z: ch.setdefault((k,i*4),[]).append((round(el(),2),m))
        prev[k]=e
    time.sleep(.05)
s1=st8(); hits=[(round(m/1000-off,2),w,round(a-c_,1)) for m,w,a,c_ in s1['log'] if m>s0['now']]; print('tur',n,'darbeler',hits)
pickle.dump((V,W,first,prev,ch,hits),open('car7.pkl','wb'))
