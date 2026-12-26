import time,sys
from dc import *
p=P(t=50); p.info(); T=float(sys.argv[1]); t=time.time(); last=None; R=[]
for e in (0x1154085c00,0x1154085400):
    oo=table(p,e)[2]
    if 0x4a in oo: R.append(oo[0x4a][0])
while time.time()-t<T:
    k=[]
    for a in R:
        for r in range(3):
            d=p.rd(a+0x5f80+r*0x2290,0xe0); w=struct.unpack('<56I',d)
            if w[0x74//4]: k.append((hex(a)[-4:],r,hex(w[0]),hex(w[0x48//4]),hex(w[0x74//4]),hex(w[0xcc//4]),hex(w[0xd0//4]),hex(w[0xd4//4])))
    if k!=last: print(round(time.time()-t,2),k)
    last=k; time.sleep(.1)
