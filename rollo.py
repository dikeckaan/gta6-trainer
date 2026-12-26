import sys,time,json,urllib.request as u
B='http://192.168.2.62:6171/api/'; st=lambda: json.load(u.urlopen(B+'state',timeout=4)); what=sys.argv[1]; key='testup' if what=='rollo' else 'upz'
s=st(); print('once',{k:s[k] for k in ('in_car','upz','testup','flips','flipok','rolls')}); f0=(s['flips'],s['flipok'],s['rolls'])
u.urlopen(u.Request(B+what,data=b'',headers={'X-Trainer':'1'}),timeout=6).read(); t=time.time(); last=None; ters=None; duz=None
while time.time()-t<9:
    s=st(); k=s[key]; n=time.time()-t
    if last is None or abs(k-last)>.12: print('  %.2f sn yukari %.2f takla %d duzelen %d devirme %d'%(n,k,s['flips']-f0[0],s['flipok']-f0[1],s['rolls']-f0[2])); last=k
    if k<-.5 and ters is None: ters=n
    if ters and k>.9 and k<1.5 and duz is None: duz=n
    if duz and n>duz+1.5: break
    time.sleep(.04)
print('ters',ters,'duzeldi',duz,'son',{k:s[k] for k in ('in_car','upz','testup','flips','flipok','rolls','fail')})
