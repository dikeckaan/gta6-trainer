import pickle,struct
V,W,first,prev,ch,hits=pickle.load(open('car6.pkl','rb')); f=lambda m: struct.unpack('<f',struct.pack('<I',m))[0]; r=[]
for (k,i),v in ch.items():
    if len(v)>25: continue
    m0=struct.unpack_from('<I',first[k],i)[0]; s=[f(m0)]+[f(m) for _,m in v]; isf=all(x==x and (x==0 or 1e-3<abs(x)<1e5) for x in s); near=sum(any(-0.3<=t-h[0]<=0.6 for h in hits) for t,_ in v)
    dn=isf and all(s[j]>=s[j+1]-1e-3 for j in range(len(s)-1)); up=isf and all(s[j]<=s[j+1]+1e-3 for j in range(len(s)-1))
    r.append((dn and max(s)>=1, up, near/len(v), k,hex(i),len(v),[round(x,3) for x in s[:6]] if isf else [hex(m0)]+[hex(m) for _,m in v[:4]],v[0][0],v[-1][0]))
r.sort(key=lambda x:(-x[0],-x[1],-x[2])); print(len(r))
for x in r[:75]: print('DUS' if x[0] else 'ART' if x[1] else '   ',round(x[2],2),*x[3:])
