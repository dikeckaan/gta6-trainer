#!/usr/bin/env python3
# The list of vehicles the page gets, as trainer.c writes it: python3 -I listtest.py [file to keep it in]
import collections, json, os, re, subprocess, sys, tempfile
D = os.path.dirname(os.path.abspath(__file__)); s = open(D + '/trainer.c', encoding='utf8').read()
i = s.index('static int models_json('); part = s[i:s.index('\n', s.index('static int undriven('))]
size = int(re.search(r'"GET /api/models ".*?static char l\[(\d+)\]', s).group(1))
C = '#include <stdio.h>\n#include <stdint.h>\n#include <string.h>\n#include "%s/cars.h"\n#include "%s/keys2.h"\n' % (D, D) + part + '\nint main(void) { static char l[%d]; fwrite(l, 1, (size_t)models_json(l, sizeof l), stdout); return !undriven(0x812A4F6Fu) || undriven(0x1B8165D3u) || undriven(1); }\n' % size
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-w', '-fsanitize=address,undefined', '-o', t + '/t', t + '/t.c'], check=True); r = subprocess.run([t + '/t'], capture_output=True)
d = json.loads(r.stdout); n = collections.Counter(m[2] for m in d['m']); bad = 0
def ok(what, x):
    global bad
    if not x: bad += 1; print('KALDI:', what)
ok('cikis', r.returncode == 0); ok('327 arac', len(d['m']) == 327); ok('24 tur', len(d['k']) == 24 and sorted(n) == list(range(24))); ok('kimlikler tek', len({m[0] for m in d['m']}) == 327); ok('adlar tek', len({m[1] for m in d['m']}) == 327); ok('yer var', len(r.stdout) < size * .9)
keys = re.findall(r'0x(\w{16})ull', open(D + '/keys2.h').read()); ok('anahtarlar tek', len(set(keys)) == 327)
if len(sys.argv) > 1: open(sys.argv[1], 'wb').write(r.stdout)
print('7 deneme, %d hata' % bad, len(r.stdout), 'bayt', [(k, n[i]) for i, k in enumerate(d['k'])]); raise SystemExit(bad > 0)
