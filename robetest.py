"""trainer.c'deki robe() işlevini Mac'te sahte bir tabloyla dener. Konsola bağlanmaz.   python3 robetest.py"""
import os,re,subprocess,sys,tempfile
S=tempfile.mkdtemp()+'/'; c=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'trainer.c')).read()
NR=int(re.search(r'#define NR (\d+)',c).group(1))
IDX=[26,13,2,11,10,28,7,18]       # table rows of ROBE[]: 05680749, 5BE7B61B, 27BED816, 757D6946, 873B0CC1, 3E9BF9B4, 7BCA8030, 16BA2BBD
ROOM=[2,5,8,6,2,2,1,5]            # yer, the room each of their lists has (7 has 5 but wears 1: the watch)
WEAR=[2,4,6,5,2,2,1]              # how many of its parts are put on (all of them)
assert NR<=len(IDX)
kod=c[c.index('#define NR %d'%NR):c.index("/* Mandy's face. The game leaves out")]
t='''#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define VA_SETS 0xB061E1Cull
static uint64_t g_base = 0x4b504000; static int g_rc, g_pid; static unsigned g_fail, g_writes; static int yok, boz = -1, yaz, hata, kotu;
static uint8_t S[4 + 0x80 * 192]; static uint32_t H[8][16][2]; static const int IDX[4] = {26, 13, 2, 11}; static const int ROOM[4] = {2, 5, 8, 6};
#define LIST(k) (0x1037000000ull + 0x1000 * (k))
static int player(void) { return yok; } static int same_player(void) { return 1; } static int naked(int want) { (void)want; return -1; }
static int heap(uint64_t a, size_t n) { (void)n; return a >= LIST(0) && a < LIST(4); }
static int rd(uint64_t a, void *o, size_t n) {
    uint64_t b = g_base + VA_SETS; if (a >= b - 64 && a + n <= b + sizeof S + 64) { for (size_t i = 0; i < n; i++) { uint64_t x = a + i; ((uint8_t *)o)[i] = x >= b && x < b + sizeof S ? S[x - b] : 0; } return 0; }
    for (int k = 0; k < 4; k++) if (a >= LIST(k) && a + n <= LIST(k) + 8u * 16) { memcpy(o, (uint8_t *)H[k] + (a - LIST(k)), n); return 0; }
    return -1; }
static void bak(void); static int set_count(uint64_t a, uint32_t v); static int wr(uint64_t a, const void *v, size_t n);
static int ptwalk_write_checked(uint32_t p, uint64_t a, const void *v, size_t n, const uint8_t *line) {
    (void)p; uint8_t l2[64]; if (boz >= 0 && boz-- == 0) return 5; rd(a & ~63ull, l2, 64); if (memcmp(l2, line, 64) || (a & 63) + n > 64) { kotu++; return 7; }
    uint64_t o = a - g_base - VA_SETS; if (o < 4 || o + n > sizeof S) { kotu++; return 7; } memcpy(S + o, v, n); yaz++; bak(); return 0; }
'''+kod+'''
static int set_count(uint64_t a, uint32_t v) { if (boz >= 0 && boz-- == 0) return -1; memcpy(S + (a - g_base - VA_SETS), &v, 4); yaz++; return 0; }
static int wr(uint64_t a, const void *v, size_t n) { if (boz >= 0 && boz-- == 0) return -1; for (int k = 0; k < 4; k++) if (a >= LIST(k) && a + n <= LIST(k) + 8u * (unsigned)ROOM[k]) { memcpy((uint8_t *)H[k] + (a - LIST(k)), v, n); yaz++; return 0; } kotu++; return -1; }
static uint8_t *rec(int k) { return S + 4 + 0x80 * IDX[k]; }
static void bak(void) { /* after every single write: no record counts more parts than its list has */
    for (int k = 0; k < NR; k++) { uint32_t c; uint64_t l; memcpy(&c, rec(k) + 0x4C, 4); memcpy(&l, rec(k) + 0x50, 8); int j = (int)((l - LIST(0)) / 0x1000); if (j < 0 || j > 3 || c > ROBE[j].n) { printf("HATA sayi listeden buyuk\\n"); hata++; } } }
static void kur(void) { memset(S, 0x11, sizeof S); memset(H, 0xEE, sizeof H); uint32_t n = 192; memcpy(S, &n, 4); boz = -1; yaz = 0; yok = 0;
    for (int k = 0; k < NR; k++) { uint8_t *q = rec(k); uint32_t one = 1, c[2] = {(uint32_t)ROOM[k], ROBE[k].n}; uint64_t l = LIST(k); memcpy(q + 0x10, &ROBE[k].name, 4); memcpy(q + 0x48, c, 8); memcpy(q + 0x50, &l, 8); memcpy(q + 0x60, &one, 4); q[0x7A] = 1; memcpy(H[k], ROBE[k].part, 8 * ROBE[k].n); } }
static void de(int k, const char *ad) { printf("%s  %s\\n", k ? "tamam" : "HATA ", ad); hata += !k; }
static int kimin(int k) { uint64_t l; uint32_t c[2]; memcpy(&l, rec(k) + 0x50, 8); memcpy(c, rec(k) + 0x48, 8); int j = (int)((l - LIST(0)) / 0x1000); return l >= LIST(0) && j < NR && !((l - LIST(0)) % 0x1000) && c[0] == (uint32_t)ROOM[j] && c[1] == (uint32_t)(k ? ROBE[j].n : WEAR[j]) ? j : -9; }
int main(void) {
    static uint8_t ilk[sizeof S], ara[sizeof S]; static uint32_t HI[8][16][2]; char ad[90]; kur(); memcpy(ilk, S, sizeof S); memcpy(HI, H, sizeof H);
    de(!robe(-1) && g_robe == 0 && !yaz, "yalniz bakis: yazmiyor, bornozun kendisi"); de(!robe(0) && !yaz, "zaten kapaliyken kapatmak yazmiyor");
    for (int a = 1; a < NR; a++) { de(!robe(a) && g_robe == a && kimin(0) == a && kimin(a) == 0, "yer degisti"); g_robe = -1; de(!robe(-1) && g_robe == a, "yeniden baslayan trainer da goruyor"); int y = yaz; de(!robe(a) && yaz == y, "ikinci kez secmek yazmiyor"); de(!robe(0) && !memcmp(S, ilk, sizeof S), "kapatinca bayt bayt ilk hali"); }
    for (int a = 0; a < NR; a++) for (int b = 0; b < NR; b++) { kur(); int ok = !robe(a) && !robe(b) && kimin(0) == b; for (int k = 1; k < NR; k++) ok &= kimin(k) == (k == b ? 0 : k); snprintf(ad, sizeof ad, "%d secili iken %d", a, b); de(ok, ad); }
    for (int a = 0; a < NR; a++) for (int b = 0; b < NR; b++) for (int z = 0; z < 8; z++) { kur(); robe(a); memcpy(ara, S, sizeof S); int y0 = yaz; boz = z; int r = robe(b); if (boz >= 0) { boz = -1; continue; } snprintf(ad, sizeof ad, "%d>%d, %d. yazma bozulunca eski hali", a, b, z); if (r != -1 || (memcmp(S, ara, sizeof S) && memcmp(S, ilk, sizeof S))) de(0, ad); (void)y0; }
    /* the console on 2026-12-27: outfit 3 was put on and the game took its second part out */
    for (int a = 1; a < NR; a++) for (int z = 0; z < WEAR[a]; z++) for (int b = 0; b < NR; b++) { kur(); static uint32_t H0[8][16][2]; memcpy(H0, H, sizeof H); robe(a); uint32_t m = WEAR[a] - 1; for (uint32_t i = z; i < m; i++) memcpy(H[a][i], H[a][i + 1], 8); memcpy(rec(0) + 0x4C, &m, 4);
        int ok = !robe(-1) && g_robe == a, y = yaz; ok &= !robe(a) && yaz == y; ok &= !robe(b) && g_robe == b && (b == a || kimin(0) == b); g_robe = -1; ok &= !robe(-1) && g_robe == b && !robe(0) && !memcmp(S, ilk, sizeof S) && !memcmp(H, H0, sizeof H); snprintf(ad, sizeof ad, "ozel %d, oyun %u. parcayi atti, sonra %d, sonra bornoz: hepsi ilk hali", a, z, b); de(ok, ad); }
    for (int a = 1; a < NR; a++) for (int z = 0; z < 14; z++) { kur(); robe(a); uint32_t m = WEAR[a] - 1; for (uint32_t i = 1; i < m; i++) memcpy(H[a][i], H[a][i + 1], 8); memcpy(rec(0) + 0x4C, &m, 4); memcpy(ara, S, sizeof S); boz = z; robe(0); boz = -1; int ok = !robe(-1) && !robe(0) && !memcmp(S, ilk, sizeof S); if (!ok) { snprintf(ad, sizeof ad, "%d: %d. yazma bozuldu, sonra tekrar kapatma", a, z); /* a half repair is only the outfit's own first parts, or nothing changed at all (as it was before the call) */ if (memcmp(S, ara, sizeof S) && (robe(-1) || g_robe)) de(0, ad); } }
    kur(); for (int i = 0; i < 4; i++) H[1][i][0] ^= 1; de(robe(1) == -1 && !yaz && !g_robe, "baska bir seye donusmus takim: yazmiyor");
    kur(); { uint32_t n = 0; memcpy(rec(1) + 0x4C, &n, 4); } de(robe(1) == -1 && !yaz, "bos takim: yazmiyor");
    kur(); rec(2)[0x7A] = 0; de(robe(1) == -1 && !yaz, "takim kullanimda degil: yazmiyor");
    kur(); yok = 1; de(robe(1) == -1 && !yaz, "karakter yok: yazmiyor"); kur(); de(robe(NR + 1) == -1 && !yaz, "olmayan secenek: yazmiyor");
    kur(); de(set_put(g_base + VA_SETS + 4 + 0x10, 1) == -1 && set_put(g_base + VA_SETS + 4 + 0x80 * 192 + 0x48, 1) == -1 && !yaz, "baska alana yazma yok"); de(!kotu, "yazmalar hep dogrulanmis satirda");
    printf("hata %d\\n", hata); return hata != 0; }
'''
t=t.replace('IDX[4] = {26, 13, 2, 11}', 'IDX[%d] = {%s}' % (NR, ', '.join(map(str, IDX[:NR]))))
t=t.replace('ROOM[4] = {2, 5, 8, 6}', 'ROOM[%d] = {%s}; static const int WEAR[%d] = {%s}' % (NR, ', '.join(map(str, ROOM[:NR])), NR, ', '.join(map(str, WEAR[:NR]))))
t=t.replace('k < 4; k++) if (a >= LIST(k)', 'k < %d; k++) if (a >= LIST(k)' % NR).replace('a < LIST(4)', 'a < LIST(%d)' % NR)
t=t.replace('j < 0 || j > 3', 'j < 0 || j >= %d' % NR)
open(S+'robetest.c','w').write(t)
for ek in ([],['-fsanitize=address,undefined']):
    r=subprocess.run(['clang','-Wall','-Wextra','-O1',*ek,'-o',S+'robetest',S+'robetest.c'],capture_output=True,text=True); print(r.stderr[:900])
    o=subprocess.run([S+'robetest'],capture_output=True,text=True,timeout=20); L=o.stdout.splitlines(); print('bellek denetimiyle' if ek else 'normal',len(L)-1,'denetim',[l for l in L if 'HATA' in l][:8],L[-1]); assert not o.returncode,o.stderr[:300]
