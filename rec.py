from hp import *
M=0xffffffff
rol=lambda x,c:((x<<(c&31))|(x>>(32-(c&31))))&M if c&31 else x
ror=lambda x,c:rol(x,32-(c&31))
f32=lambda u:struct.unpack('<f',struct.pack('<I',u&M))[0]
u32=lambda f:struct.unpack('<I',struct.pack('<f',f))[0]
def W(r,o): return struct.unpack_from('<I',r,o)[0]
def dbase(r): k=ror(W(r,0x10),18); return f32(~ror(rol(W(r,0xc)^k,(k&15)+3),16))
def dcap(r): k=ror(W(r,0x18),17); return f32(~rol(ror(W(r,0x14)^k,16),(k&15)+4))
def dscale(r): k=ror(W(r,0x20),17); return f32(~ror(rol(W(r,0x1c)^k,(k&15)+5),16))
def dcur(r): k=ror(W(r,8),18); return f32(~rol(ror(W(r,4)^k,16),(k&15)+2))
def ecur(r,v): k=ror(W(r,8),18); return rol(ror(~u32(v)&M,(k&15)+2),16)^k
def records(p,at):
    cap,n=struct.unpack('<2I',p.rd(at,8)); arr=p.q(at+8); return arr,n,cap,(p.rd(arr,n*0x44) if n and n<=16 else b'')
if __name__=='__main__':
    p=P(t=20); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p)
    for name,at in (('CAN',X),('KONDISYON',o[0x44][0]+0x18)):
        arr,n,cap,d=records(p,at); print(name,hex(arr),n,cap,'toplamlar',[round(x,2) for x in struct.unpack('<4f',p.rd(at+0x44,16))])
        for i in range(n):
            r=d[i*0x44:(i+1)*0x44]; print('  ',i,'taban',dbase(r),'tavan',dcap(r),'olcek',dscale(r),'|',' '.join(f'{x:08x}' for x in struct.unpack('<17I',r)))
