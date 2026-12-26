import time,pickle,sys
from vcomp import *
p=P(t=50); p.info(); b=p.base; V=p.q(b+A_VEH) or 0; t=time.time(); print('arac',hex(V))
if not V: sys.exit()
name=lambda x: hex(x-b)+'*' if b<=x<b+0xe7c8000 else ('H:'+hex(x) if 0x1000000000<=x<0x118f700000 else '-')
hd=p.q(b+0xE68C4F8); H=p.rd(hd,16*61)
# B tablosunun butun turlerinde bu araca ait satirlar
own=[]
for k in range(61):
    bs,s=struct.unpack_from('<QQ',H,16*k); s&=0xffffffff
    if not bs or not s or s>0x10000: continue
    for i in range(600):
        d=p.rd(bs+i*s,16)
        if not d: break
        if (struct.unpack_from('<Q',d,8)[0]&~15)==V: own.append((k,i,bs+i*s,s))
print('B turleri',[(k,hex(a),hex(s)) for k,i,a,s in own],round(time.time()-t,1))
W={}
for k,i,a,s in own:
    W[f'B{k}']=(a,min(s,0x4000))
    if k==24: W['Y']=(p.q(a+0x20),0x800)
def dump(nm,a,n,cap=70):
    d=p.rd(a,n); r=0; print(nm,hex(a))
    if not d: return
    for i in range(0,len(d)-15,16):
        w=struct.unpack_from('<4I',d,i); f=struct.unpack_from('<4f',d,i); q=struct.unpack_from('<2Q',d,i)
        if any(w): print(f'  +{i:03x}',' '.join(f'{x:08x}' for x in w),' '.join(f'{x:.4g}' if 1e-3<abs(x)<1e5 else '.' for x in f),name(q[0]),name(q[1])); r+=1
        if r>cap: break
if 'B24' in W: dump('R',W['B24'][0],0x8b0,60)
if 'Y' in W and W['Y'][0]: dump('Y',W['Y'][0],0x100,20)
pickle.dump((V,W),open('dmg.pkl','wb'))
