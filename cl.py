import socket,struct
H='192.168.2.62'
class P:
    def __init__(s,port=6170,t=60):
        s.k=socket.create_connection((H,port),5); s.k.settimeout(t); s.f=s.k.makefile('rb')
    def cmd(s,c): s.k.sendall(c.encode()+b'\n')
    def info(s):
        s.cmd('I'); l=s.f.readline().decode().strip(); d=dict(x.split('=') for x in l.split()[1:] if '=' in x); d['ok']=l.startswith('OK'); s.base=int(d['base'],16); return d
    def maps(s):
        s.cmd('M'); o=[]
        while True:
            l=s.f.readline().decode().strip()
            if l=='.': return o
            a,b,p,t=l.split(); o.append((int(a,16),int(b,16),int(p,16),int(t)))
    def rd(s,a,n):
        s.cmd(f'R {a:x} {n:x}'); rc,l=struct.unpack('<II',s.f.read(8))
        if rc: return None
        return s.f.read(l)
    def q(s,a):
        b=s.rd(a,8); return struct.unpack('<Q',b)[0] if b else None
    def scan(s,a,b,al,*v,op='S'):
        s.cmd(f'{op} {a:x} {b:x} {al:x} '+' '.join(f'{x:x}' for x in v)); o=[]
        while True:
            l=s.f.readline().decode().strip()
            if l.startswith('.'): return o,l
            x,j=l.split(); o.append((int(x,16),int(j)))
    def load(s,v):
        s.cmd('C'); s.f.readline()
        for i in range(0,len(v),40): s.cmd('L '+' '.join(f'{x:x}' for x in v[i:i+40])); s.f.readline()
    def setscan(s,a,b):
        s.cmd(f'X {a:x} {b:x}'); o=[]
        while True:
            l=s.f.readline().decode().strip()
            if l.startswith('.'): return o,l
            x,v=l.split(); o.append((int(x,16),int(v,16)))
    def box(s,a,b,x0,x1,y0,y1):
        s.cmd(f'V {a:x} {b:x} {x0} {x1} {y0} {y1}'); o=[]
        while True:
            l=s.f.readline().decode().strip()
            if l.startswith('.'): return o,l
            q=l.split(); o.append((int(q[0],16),int(q[1]),float(q[2]),float(q[3]),float(q[4])))
