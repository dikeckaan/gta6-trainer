import json,time,urllib.request as u,sys
last=None; t=time.time(); T=float(sys.argv[1]); s=None; n=0
while time.time()-t<T:
    try: s=json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
    except Exception as e: print(round(time.time()-t,1),'yanit yok',e,flush=True); time.sleep(1); continue
    k=(s['in_car'],s['car_rec'],tuple(s['peak']),s['fixes'],tuple(s['hits']))
    if k!=last and n<60: print(round(time.time()-t,1),'arac',s['in_car'],s['car_rec'],'hasar',s['dmg'],'tepe',s['peak'],'duzeltme',s['fixes'],'| can',s['hp'],s['hp2'],'darbe',s['hits'],s['msg'],'red',s['fail'],flush=True); n+=1
    last=k; time.sleep(.1)
print('son',json.dumps(s))
