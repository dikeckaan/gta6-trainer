import struct
from cl import P
A_STRIDE,A_TAB,A_COMP,A_POOL,A_PED,A_VEH=0xDC0927C,0xDC09288,0xDC09298,0xDC092B0,0xDBF8000,0xDC08030
ok=lambda x:x and 0x1000000000<=x<0x118f700000 and not x&7
def fl(d,o): return struct.unpack_from('<f',d,o)[0]
def table(p,ped=None):
    b=p.base; ped=ped or p.q(b+A_PED); eid=struct.unpack('<I',p.rd(ped+0x9c,4))[0]; slot=eid&0x1ffff
    ss=struct.unpack('<I',p.rd(b+A_STRIDE,4))[0]; tab=p.q(b+A_TAB); cs=p.q(b+A_COMP)
    row=struct.unpack(f'<{ss}H',p.rd(tab+slot*ss*2,ss*2)); hdr=p.rd(cs,16*ss); o={}
    for T,i in enumerate(row):
        base,st=struct.unpack_from('<QQ',hdr,16*T); st&=0xffffffff
        if i!=0xffff and ok(base) and st: o[T]=(base+i*st,st,i)
    return ped,eid,o
