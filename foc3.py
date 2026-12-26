import time,urllib.request as u
from dc import *
def post(x): 
    r=u.Request('http://192.168.2.62:6171/api/'+x,data=b'',headers={'X-Trainer':'1'}); return u.urlopen(r,timeout=5).read()
p=P(t=50); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); a=o[0x41][0]; z=struct.unpack('<2Q',p.rd(a+0x70,16))
def snap():
    c=p.rd(a,0x80); d=p.rd(z[0],0x100); e=p.rd(z[1],0x100); return c,d,e
def show(t,s):
    c,d,e=s; print(t,'sayac',round(struct.unpack_from('<f',d,0x58)[0],2),'c+20..70',' '.join(f'{x:x}' for x in struct.unpack_from('<20I',c,0x20)),'| s0+bc',hex(struct.unpack_from('<I',d,0xbc)[0]),'s1+bc',hex(struct.unpack_from('<I',e,0xbc)[0]))
s=snap(); show('acik',s)
try:
    post('focus/0'); t=time.time(); last=None; k=0
    while time.time()-t<11:
        s=snap(); f=struct.unpack_from('<f',s[1],0x58)[0]; key=(s[0][0x20:0x70],s[1][0x5c:],s[2][0x5c:])
        if key!=last or time.time()-t>k*1.0: 
            if k<40: show(round(time.time()-t,2),s)
            if time.time()-t>k*1.0: k+=1
        last=key; time.sleep(.03)
finally: post('focus/1')
time.sleep(1); show('yeniden acik',snap())
