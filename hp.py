from comps import *
def hx(p):
    b=p.base; ped,eid,o=table(p); slot=eid&0x1ffff; cap,k=struct.unpack('<2I',p.rd(b+0xE68C4D8,8)); tab=p.q(b+0xE68C4E8); cs=p.q(b+0xE68C4F8)
    i=struct.unpack('<H',p.rd(tab+(slot*k+24)*2,2))[0]; bs,st=struct.unpack('<QQ',p.rd(cs+16*24,16)); N=bs+i*(st&0xffffffff); Y=p.q(N+0x20); return ped,eid,o,N,Y,p.q(Y+0x68)
if __name__=='__main__':
    p=P(t=20); p.info(); b=p.base; ped,eid,o,N,Y,X=hx(p); print('ped',hex(ped),hex(eid),'N',hex(N),'Y',hex(Y),'X',hex(X)); RO=(b+0x9e28000,b+0xa34c000)
    c=o[0x40][0]; w=struct.unpack('<70I',p.rd(c+0x10,280)); print('bayrak',(w[32]>>25)&1,(w[16]>>28)&1,' '.join(f'{x:x}' for x in w[:35]))
    for n,a,l in (('N',N,0x8b0),('Y',Y,0xc0),('X',X,0x120)):
        d=p.rd(a,l); print('==',n)
        for i in range(0,l,16):
            q=struct.unpack_from('<2Q',d,i); f=struct.unpack_from('<4f',d,i)
            if q!=(0,0): print(f'  +{i:03x}',*(f'{x:016x}' for x in q),' '.join(f'{x:.4g}' if 1e-3<abs(x)<1e7 else '.' for x in f),' '.join(f'vt:{x-b:#x}' for x in q if RO[0]<=x<RO[1]))
