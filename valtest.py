"""trainer.c'deki Mandy ve Valentina değişimini Mac'te sahte bellekle dener. Konsola bağlanmaz.   python3 valtest.py"""
import os,subprocess,tempfile
S=tempfile.mkdtemp()+'/'; c=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'trainer.c')).read()
def al(a,b): i=c.index(a); return c[i:c.index(b,i)]
kod=al('#define VA_SETS 0xB061E1Cull',"/* Another outfit in place")+al("/* Mandy's face. The game leaves out",'static void walk_end')
kod=kod.replace('/data/gta6-trainer-lucia-base.bin',S+'fit').replace('/data/gta6-trainer-walk.bin',S+'walk')
t=r'''#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
typedef struct { uint64_t ped; uint32_t id; } Char; static Char g_p, g_q; static uint64_t g_base = 0x4b504000; static int g_pid = 7, g_rc; static unsigned g_fail, g_writes, saat = 100000;
#define K_INV 0x26
#define VT_INVC 1
#define PED_SIZE 0x100
#define PEDS 4
#define A_POOL 0xDBF0000ull
#define H0 0x1037000000ull
static uint8_t M[0x80000], *KS; static int yok, boz = -1, yaz, hata, kotu;
static int player(void) { return yok; } static int same_player(void) { return 1; } static void other(void) {} static int same_other(void) { return 0; } static unsigned now_ms(void) { return saat; }
static int heap(uint64_t a, size_t n) { return a >= H0 && a + n <= H0 + sizeof M; }
static int rd(uint64_t a, void *o, size_t n); static int wr(uint64_t a, const void *v, size_t n) { if (boz >= 0 && boz-- == 0) return -1; if (!heap(a, n)) { kotu++; return -1; } memcpy(M + (a - H0), v, n); yaz++; return 0; }
static int ptwalk_write_checked(uint32_t p, uint64_t a, const void *v, size_t n, const uint8_t *line);
static uint64_t component(uint64_t ped, uint32_t id, int k, uint64_t vt, size_t n) { (void)ped; (void)vt; (void)n; return H0 + 0x20000 + 0x4000 * (id & 0x1FFFF) + (k == 7 ? 0 : 0x1000); }
static uint64_t model_of(uint32_t num) { return num >= 2600 && num < 2700 ? H0 + 0x40000 + 0x220ull * (num - 2600) : 0; }
'''+kod+r'''
static uint8_t SETS[4 + 0x80 * 192];
static int rd(uint64_t a, void *o, size_t n) {
    uint64_t b = g_base + VA_SETS; if (a >= b - 64 && a + n <= b + sizeof SETS + 64) { for (size_t i = 0; i < n; i++) { uint64_t x = a + i; ((uint8_t *)o)[i] = x >= b && x < b + sizeof SETS ? SETS[x - b] : 0; } return 0; }
    uint64_t v = H0 + 0x60000; uint32_t k = 200; if (a == g_base + VA_KIT) { memcpy(o, &v, 8); return 0; } if (a == g_base + VA_KIT - 0x28) { memcpy(o, &k, 4); return 0; } if (a == g_base + A_POOL) { v = H0 + 0x70000; memcpy(o, &v, 8); return 0; }
    if (!heap(a, n)) return -1; memcpy(o, M + (a - H0), n); return 0; }
static int ptwalk_write_checked(uint32_t p, uint64_t a, const void *v, size_t n, const uint8_t *line) { (void)p; (void)line; if (boz >= 0 && boz-- == 0) return 5; uint64_t o = a - g_base - VA_SETS; if (o < 4 || o + n > sizeof SETS) { kotu++; return 7; } memcpy(SETS + o, v, n); yaz++; return 0; }
#define REC (SETS + 4 + 0x80 * 26)
#define L ((uint32_t (*)[2])(void *)M)
static void de(int k, const char *ad) { if (!k) printf("HATA "); printf("%s\n", ad); hata += !k; }
static uint32_t adet(void) { uint32_t n; memcpy(&n, REC + 0x4C, 4); return n; }
static void giy(int i, const uint32_t (*l)[2], int n) { /* ped i wears this */
    uint8_t *q = M + 0x20000 + 0x4000 * i; uint32_t u = (uint32_t)n; memcpy(q + 0x160, &u, 4);
    for (int k = 0; k < n; k++) { uint64_t blok = H0 + 0x20000 + 0x4000 * i + 0x2000 + 0x80 * (k / 3), it = H0 + 0x20000 + 0x4000 * i + 0x3000 + 0x20 * k; memcpy(q + 0x168 + 8 * (k / 3), &blok, 8); memcpy(M + (blok - H0) + 8 + 40 * (k % 3), &it, 8); memcpy(M + (it - H0), l[k], 8); }
}
static void kur(int yer, int sil) {
    memset(M, 0, sizeof M); memset(SETS, 0, sizeof SETS); uint32_t n = 192, ad = BASE, k[2] = {(uint32_t)yer, 35}; uint64_t l = H0; memcpy(SETS, &n, 4); memcpy(REC + 0x10, &ad, 4); memcpy(REC + 0x48, k, 8); memcpy(REC + 0x50, &l, 8); REC[0x7A] = 1; memcpy(L, LUCIA, sizeof LUCIA); memset(M + 8 * yer, 0xEE, 64);
    boz = -1; yaz = kotu = yok = 0; on_mandy = 0; g_nwalk = 0; g_mandy = -1; if (sil) { unlink(FIT_FILE); unlink(WALK_FILE); }
    g_p.id = 0; g_p.ped = H0 + 0x70100; uint64_t inv = H0 + 0x24000 - 0x1000, pool = H0 + 0x70100, m = 1; uint32_t kim = ID_LUCIA; memcpy(M + 0x21018, &inv, 8); memcpy(M + 0x23000 + 0xC, &kim, 4); memcpy(M + 0x70000, &pool, 8);
    for (uint32_t i = 0; i < PEDS; i++) { memcpy(M + 0x70100 + 0x100 * i + 0x20, &m, 8); memcpy(M + 0x70100 + 0x100 * i + 0x9C, &i, 4); }
    giy(0, LUCIA, 35); for (int i = 1; i < 4; i++) giy(i, LUCIA, 5);
    for (uint32_t i = 0; i < 100; i++) { uint8_t *q = M + 0x40000 + 0x220 * i; uint32_t rig = 0x1403C8F, kind = 0x88065327, bos = 1, key = 0xAA000000u + i; memcpy(q + 0x58, &rig, 4); memcpy(q + 0x110, &kind, 4); memcpy(q + 0x84, &bos, 4); memcpy(q + 0x68, &key, 4); memcpy(q + 0x21C, &key, 4); memcpy(M + 0x60000 + 12 * i, &key, 4); }
}
static int anahtar(uint32_t k) { int n = 0; for (int i = 0; i < 100; i++) { uint32_t a, b; memcpy(&a, M + 0x40000 + 0x220 * i + 0x68, 4); memcpy(&b, M + 0x40000 + 0x220 * i + 0x21C, 4); n += a == b && a == (k ? k : 0xAA000000u + (uint32_t)i); } return n; }
static int tam(int w) { return w ? adet() == (uint32_t)WHOSE[w].put && !memcmp(L, WHOSE[w].l, 8 * (size_t)WHOSE[w].put) : adet() == 35 && !memcmp(L, LUCIA, sizeof LUCIA); }
static void adim(int n) { while (n--) { saat += 1100; mandy_step(); } }
int main(void) {
    char ad[99]; int tasma = 0;
    for (int i = 0; i < NV; i++) for (int j = 0; j < i; j++) if (VALENTINA[i][0] == VALENTINA[j][0]) de(0, "ayni parca iki kez");
    kur(44, 1); de(!mandy(-1) && !g_mandy && !g_mix && !yaz, "bakis yazmiyor, Lucia"); de(!mandy(0) && !yaz, "kapaliyken kapatmak yazmiyor");
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) { kur(44, 1); int ok = !mandy(a) && !mandy(b) && tam(b); g_mandy = -1; ok &= !mandy(-1) && g_mandy == b; int y = yaz; ok &= !mandy(b) && y == yaz; ok &= !mandy(0) && tam(0); snprintf(ad, sizeof ad, "%d'den %d'ye, sonra Lucia'nin kendisi", a, b); de(ok && !kotu, ad); }
    for (int yer = 35; yer <= 64; yer++) for (int a = 1; a < 3; a++) { kur(yer, 1); int ok = !mandy(a) && tam(a) && !mandy(0) && tam(0); for (int i = 0; i < 64; i++) ok &= M[8 * yer + i] == 0xEE; snprintf(ad, sizeof ad, "yer %d, %d: tasma yok", yer, a); de(ok, ad); tasma += !ok; }
    kur(44, 1); k_: ; { uint32_t k[2] = {24, 24}; memcpy(REC + 0x48, k, 8); } de(mandy(2) == -1 && !yaz, "yer yetmeyince yazmiyor");
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) if (a != b) for (int z = 0; z < 40; z++) { kur(44, 1); if (a) mandy(a); static uint8_t s0[sizeof SETS], m0[8 * 35]; memcpy(s0, SETS, sizeof s0); memcpy(m0, M, 8 * adet()); uint32_t n = adet(); boz = z; int r = mandy(b); if (boz >= 0) break; if (r != -1 || memcmp(s0, SETS, sizeof s0) || memcmp(m0, M, 8 * n)) { snprintf(ad, sizeof ad, "%d'den %d'ye %d. yazma bozuldu", a, b, z); de(0, ad); } } de(1, "bozulan yazma: eski liste geri geldi");
    kur(44, 1); mandy(2); { uint32_t yari[35][2]; memcpy(yari, LUCIA, sizeof yari); memcpy(yari[24], VALENTINA[8], 88); memcpy(L, yari, sizeof yari); uint32_t n = 35; memcpy(REC + 0x4C, &n, 4); } de(!mandy(-1) && !g_mandy && g_mix > 0, "kayittan gelen karisik liste taniniyor"); de(!mandy(2) && tam(2) && !mandy(0) && tam(0), "karisik liste Lucia dosyasini bozmuyor");
    /* the face */
    for (int a = 1; a < 3; a++) { kur(44, 1); mandy(a); on_mandy = a; adim(30); snprintf(ad, sizeof ad, "%d: yayalar cagrildi", a); de(anahtar(WHOSE[a].key) == 100 && !g_ready, ad); giy(1, WHOSE[a].l, 20); adim(2); de(g_ready, "yakinda yuzu var: hazir"); giy(2, WHOSE[3 - a].l, 20); giy(1, LUCIA, 9); adim(2); de(!g_ready, "digerinin yuzu hazir saydirmiyor");
        giy(0, WHOSE[a].l, WHOSE[a].put); adim(30); de(g_worn == WHOSE[a].put && g_head == 2 && anahtar(0) == 100 && !g_nwalk && access(WALK_FILE, 0), "yuz gelince yayalar kendine donuyor"); }
    for (int a = 1; a < 3; a++) { kur(44, 1); mandy(a); on_mandy = a; adim(6); int once = anahtar(WHOSE[a].key); mandy(3 - a); on_mandy = 3 - a; adim(60); de(once > 0 && once < 100 && !anahtar(WHOSE[a].key) && anahtar(WHOSE[3 - a].key) == 100, "yarida digerine gecis"); on_mandy = 0; mandy(0); adim(60); de(anahtar(0) == 100 && tam(0), "kapatinca hepsi eski hali"); }
    kur(44, 1); mandy(2); on_mandy = 2; adim(6); g_nwalk = 0; g_walkkey = 0; walk_load(); de(g_nwalk > 0, "yarida kalan trainer'in listesi okundu"); on_mandy = 0; adim(60); de(anahtar(0) == 100, "sonraki trainer yayalari duzeltiyor");
    kur(44, 1); mandy(2); on_mandy = 2; memcpy(L, LUCIA, sizeof LUCIA); { uint32_t n = 35; memcpy(REC + 0x4C, &n, 4); } saat += 9000; adim(7); de(tam(2), "kayit yuklenince yeniden yaziliyor"); kur(44, 0); yok = 1; de(mandy(2) == -1 && !yaz, "karakter yok: yazmiyor");
    de(!kotu, "yazmalar hep yerinde"); goto son; goto k_; son: printf("hata %d\n", hata); return hata != 0; }
'''
t=t.replace(' k_: ;','').replace(' goto son; goto k_; son:','').replace(', *KS','').replace(', tasma = 0','').replace('int tasma = 0;','').replace(' tasma += !ok;','')
open(S+'v.c','w').write(t)
for ek in ([],['-fsanitize=address,undefined']):
    r=subprocess.run(['clang','-Wall','-Wextra','-O1',*ek,'-o',S+'v',S+'v.c'],capture_output=True,text=True); print(r.stderr[:1800])
    o=subprocess.run([S+'v'],capture_output=True,text=True,timeout=40); l=o.stdout.splitlines(); print('bellek denetimiyle' if ek else 'normal',len(l)-1,'denetim',[x for x in l if 'HATA' in x][:12],l[-1:],o.stderr[:600]); assert not o.returncode
