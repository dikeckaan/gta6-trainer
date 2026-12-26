import subprocess,sys,re
O='/opt/homebrew/opt/llvm/bin/llvm-objdump'
V={'14.00':0x14000000,'14.10':0x14100000,'14.20':0x14200000,'14.22':0x14220000,'14.23':0x14230000,'14.40':0x14400000,'14.42':0x14420000}
for f in sys.argv[1:]:
    t=subprocess.run([O,'-d','--no-show-raw-insn',f],capture_output=True,text=True).stdout.split('\n'); r={}
    for ad,v in V.items():
        # any instruction that carries the version, as compare, subtract or range limit
        h=[l.split('\t',1)[-1].strip()[:46] for l in t if re.search(r'\$-?(0x%x|0x%x|0x%x)\b'%(v,v>>16,(1<<32)-v),l)]
        r[ad]=h[:2]
    print('==',f.split('/')[-1],len(t)); [print('  ',k,x) for k,x in r.items()]
