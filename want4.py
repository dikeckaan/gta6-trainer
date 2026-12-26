import time
from dc import *
p=P(t=50); p.info(); b=p.base; R=[]
for e in (0x1154085c00,0x1154085400):
    oo=table(p,e)[2]
    if 0x4a in oo: R.append((e,oo[0x4a][0]))
t=time.time(); last=None; n=0; up=0
while time.time()-t<20:
    k=tuple(struct.unpack('<4I',p.rd(a+0x5ef8,16)) for e,a in R)
    if k!=last:
        if any(x[1] for x in k): up+=1
        if n<20: print(round(time.time()-t,2),{hex(e):x for (e,a),x in zip(R,k)}); n+=1
    last=k; time.sleep(.008)
print('yildiz cikan an',up)
