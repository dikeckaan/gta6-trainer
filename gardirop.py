#!/usr/bin/env python3
"""Gardırop tablosunu okur. Oyuna hiçbir şey yazmaz. Konsolda probe.elf açık olmalı (6170).
  python3 gardirop.py 192.168.1.50 oku        hazır kıyafetler ve karakterlerin üstündekiler
  python3 gardirop.py 192.168.1.50 izle 60    60 saniye boyunca kıyafet değişimini yazar
  python3 gardirop.py 192.168.1.50 kapat      okuyucuyu kapatır"""
import struct, sys, time
import cl
if len(sys.argv) < 3 or sys.argv[2] not in ('oku', 'izle', 'kapat'): sys.exit(__doc__)
cl.H = sys.argv[1]; p = cl.P(t=15)
if sys.argv[2] == 'kapat': p.k.sendall(b'Q\n'); print('okuyucu kapandı'); sys.exit()
p.info(); B = p.base
TABLO, PED, SIRA, BILESEN = B + 0xB061E1C, B + 0xDBF8000, B + 0xDC09288, B + 0xDC09298   # 01.003.001
AD = {0xDEA71BFA: 'Lucia', 0xD07C7F8D: 'Jason'}
heap = lambda a: 0x1000000000 <= a < 0x1200000000

def bilesen(kimlik, k):
    i, = struct.unpack('<H', p.rd(p.q(SIRA) + ((kimlik & 0x1FFFF) * 77 + k) * 2, 2))
    if i == 0xFFFF: return None
    a, s = struct.unpack('<QQ', p.rd(p.q(BILESEN) + 16 * k, 16)); return a + i * (s & 0xFFFFFFFF)

def kim(kimlik):
    c = bilesen(kimlik, 0x26); e = p.q(c + 0x18) if c else 0
    return struct.unpack('<I', p.rd(e + 0xC, 4))[0] if e and heap(e) else 0

def karakterler():
    ped = p.q(PED); b = struct.unpack('<I', p.rd(ped + 0x9C, 4))[0]; o = {kim(b): b}; v = p.rd(ped - 0x100 * 600, 0x100 * 1200) or b''
    for i in range(len(v) // 256):
        k, = struct.unpack_from('<I', v, i * 256 + 0x9C)
        if k & 0x3E0000 != b & 0x3E0000 or (k & 0x1FFFF) - (b & 0x1FFFF) != i - 600: continue   # yeri kimliğiyle uyuşmayan kayıt çöptür
        try: h = kim(k)
        except Exception: continue
        if h in AD: o.setdefault(h, k)
    return {AD[h]: k for h, k in o.items() if h in AD}

def ustunde(kimlik):
    c = bilesen(kimlik, 7); n, = struct.unpack('<I', p.rd(c + 0x160, 4)); o = []
    if not 0 < n <= 57: return o
    g = struct.unpack(f'<{(n + 2) // 3}Q', p.rd(c + 0x168, 8 * ((n + 2) // 3)))
    for i in range(n): o.append(struct.unpack('<6I', p.rd(p.q(g[i // 3] + 8 + 40 * (i % 3)), 0x18)))
    return o

def takimlar():
    s = p.rd(TABLO, 4 + 0x80 * 192); o = {}
    for i in range(192):
        q = s[4 + 0x80 * i:4 + 0x80 * (i + 1)]; h, = struct.unpack_from('<I', q, 0x10); yer, n = struct.unpack_from('<2I', q, 0x48); l, = struct.unpack_from('<Q', q, 0x50)
        if q[0x7A] != 1 or struct.unpack_from('<I', q, 0x60)[0] != 1 or not 0 < n <= 12 or not heap(l): continue
        o[h] = (i, yer, [x for x in struct.iter_unpack('<2I', p.rd(l, 8 * n))])
    return o

def yaz(h, t): print('  %3d  %08X  yer %2d  ' % (t[0], h, t[1]) + ' '.join('%08X/%08X' % x for x in t[2]), flush=True)

def giydigi(L, T):
    v = {(x[0], x[1]) for x in L}; return ['%08X' % h for h, t in T.items() if set(t[2]) <= v]

K = karakterler(); T = takimlar()
if sys.argv[2] == 'oku':
    print('hazır kıyafetler: sıra, ad, yer, parça/kütüphane')
    for h, t in T.items(): yaz(h, t)
    for w, k in K.items(): L = ustunde(k); print(w, 'üstünde', len(L), 'parça, içinde geçen hazır kıyafetler:', giydigi(L, T))
else:
    son = {}; bas = time.time(); sure = float(sys.argv[3]) if len(sys.argv) > 3 else 60
    print('izleniyor (%s), gardıropta kıyafet değiştir' % ', '.join(K), flush=True)
    while time.time() - bas < sure:
        for h, t in takimlar().items():
            if T.get(h) != t: print('%6.2f  tablo değişti' % (time.time() - bas)); yaz(h, t); T[h] = t
        for w, k in K.items():
            try: L = ustunde(k)
            except TypeError: continue          # oyun listeyi o an yeniden kuruyor
            g = giydigi(L, T)
            if son.get(w) != g: print('%6.2f  %s: %d parça, hazır kıyafet %s' % (time.time() - bas, w, len(L), g), flush=True); son[w] = g
