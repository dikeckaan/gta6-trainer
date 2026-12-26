import sys,time,json,urllib.request as u
def post(x): return u.urlopen(u.Request('http://192.168.2.62:6171/api/'+x,data=b'',headers={'X-Trainer':'1'}),timeout=5).read()
st=lambda: json.load(u.urlopen('http://192.168.2.62:6171/api/state',timeout=4))
post('law/1'); t=time.time(); p0=st()['laws']; T=float(sys.argv[1])
while time.time()-t<T:
    time.sleep(3); s=st(); print(round(time.time()-t),'sn: son 3 sn kapatilan olay',s['laws']-p0,'acik',s['lawlive'],'yildiz',s['stars'],'can',round(s['hp']),'aracta',s['in_car'],'yuk',s['upz'],'takla',s['flips'],s['flipok'],'red',s['fail']); p0=s['laws']
