import json,time,urllib.request as u,sys
last=None; t=time.time(); T=float(sys.argv[1]); s=None; n=0; done=0
while time.time()-t<T:
    try: s=json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
    except Exception as e: print(round(time.time()-t,1),'yanit yok',e,flush=True); time.sleep(1); continue
    k=(s['car_flag'],s['in_car'],s['lent'],s['lentbad'],s['lost'],tuple(round(x,2) for x in s['peak']),tuple(s['hits']))
    if k!=last and n<40: print(round(time.time()-t,1),'arabada',s['in_car'],'bayrak',s['car_flag'],'devredilen',s['lent'],'basarisiz',s['lentbad'],'kayip',s['lost'],'hazir',s['donors'],'hasar',s['dmg'],'en cok',s['peak'],'can dusus',s['hits'],'red',s['fail'],flush=True); n+=1
    last=k
    if s['lent'] and not done: done=time.time()
    if done and time.time()-done>25: break
    time.sleep(.2)
print('son',{k:s[k] for k in ('msg','in_car','car_flag','kept','lent','lentbad','donors','lost','dmg','peak','hits','fail','rc')})
print(u.urlopen('http://192.168.2.62:6160/api/status',timeout=5).read().decode()[:90])
