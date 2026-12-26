import json,time,urllib.request as u,sys
last=None; t=time.time(); T=float(sys.argv[1]) if len(sys.argv)>1 else 45
while time.time()-t<T:
    try: s=json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
    except Exception as e: print(round(time.time()-t,1),'yanit yok',e,flush=True); time.sleep(2); continue
    k=(s['hp'],s['hp2'],s['hits'],s['god_live'],s['msg'])
    if k!=last: print(round(time.time()-t,1),'oyuncu',s['hp'],'/',s['hp_max'],'| diger',s['hp2'],'/',s['hp2_max'],'| darbe',s['hits'],'en dusuk',s['low'],'olumsuz',s['god'],s['god_live'],'yazma',s['writes'],'red',s['fail'],s['rc'],s['msg'],flush=True); last=k
    time.sleep(.12)
print('son',s)
