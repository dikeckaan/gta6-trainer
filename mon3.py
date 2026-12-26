import json,time,urllib.request as u,sys
last=None; t=time.time(); T=float(sys.argv[1]); s=None; n=0
while time.time()-t<T:
    try: s=json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
    except Exception as e: print(round(time.time()-t,1),'yanit yok',e,flush=True); time.sleep(1); continue
    k=(s['guard'],s['car_flag'],s['in_car'],s['car_rec'],tuple(s['peak']),tuple(s['hits']),round(s['fo']),s['fixes']//200)
    if k!=last and n<50: print(round(time.time()-t,1),'korumali',s['guard'],'benim araba bayrakli',s['car_flag'],'kayit',s['car_rec'],'hasar',s['dmg'],'| can dusus',s['hits'],s['low'],'| deadeye',s['fo'],'| duzeltme',s['fixes'],'red',s['fail'],s['msg'],flush=True); n+=1
    last=k; time.sleep(.15)
print('son',json.dumps(s,ensure_ascii=False))
