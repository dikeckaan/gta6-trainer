import json,time,urllib.request as u
def post(x): return u.urlopen(u.Request('http://192.168.2.62:6171/api/'+x,data=b'',headers={'X-Trainer':'1'}),timeout=5).read()
st=lambda: json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
post('flip/1'); time.sleep(.6); s=st(); w0=time.time()
while time.time()-w0<42 and not(s['in_car'] and s['solv'] and s['upz']>.8): time.sleep(.4); s=st()
if s['in_car']: time.sleep(1.5); s=st()
print('bekleme',round(time.time()-w0,1)); print('once',{k:s[k] for k in ('in_car','upz','solv','flips','flipok')})
if not(s['in_car'] and s['solv'] and s['upz']>.6): print('uygun degil, devirmedim'); raise SystemExit
t=time.time(); post('roll'); last=None; n=0
while time.time()-t<13:
    s=st(); k=(s['rolls'],s['solv'],round(s['upz'],1),s['flips'],s['flipok'])
    if k!=last and n<70: print(round(time.time()-t,2),'yukari',s['upz'],'baslayan',s['flips'],'duzelen',s['flipok'],'devirme',s['rolls'],'asil',s['solv'],'red',s['fail']); n+=1
    last=k
    if s['flipok'] and s['upz']>.93 and time.time()-t>5: break
    time.sleep(.04)
print({k:s[k] for k in ('in_car','car_flag','inv','upz','flips','flipok','hits','dmg','fail')})
