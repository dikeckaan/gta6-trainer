"""outfits.h'yi Mac'te sahte bellekle dener. Konsola bağlanmaz.   python3 outtest.py [tablo.bin]
Gardırop listeleri (yuva, satır, ad) uydurulur. tablo.bin verilirse konsoldan okunmuş gerçek takım tablosu kullanılır, yoksa aynı düzende bir tane uydurulur."""
import os,struct,subprocess,sys,tempfile
D=os.path.dirname(os.path.abspath(__file__)); T=tempfile.mkdtemp()+'/'; c=open(D+'/trainer.c').read()
mv=c[c.index('static int set_move('):c.index('static int robe_like(')]
if len(sys.argv)>1: tab=bytearray(open(sys.argv[1],'rb').read())
else:
    tab=bytearray(struct.pack('<I',192)+bytes(0x80*192)); R=[8,12,15,17,19,22,23,25,29,30]
    def yaz(i,name,room,n,lst,kind,use): struct.pack_into('<I',tab,4+0x80*i+0x10,name); struct.pack_into('<IIQ',tab,4+0x80*i+0x48,room,n,lst); struct.pack_into('<I',tab,4+0x80*i+0x60,kind); tab[4+0x80*i+0x78]=1; tab[4+0x80*i+0x7A]=use
    for i in range(65): yaz(i,0x1000+i,4,2,0x1030000000+0x400*i,1,1)
    for w in (0,1):
        for s in range(10): yaz(R[s]+33*w,0x4000+R[s]+33*w,0,0,0,1,1)
    yaz(32,0xF3CB6398,35,35,0x1030100000,1,1); yaz(65,0x97D7B162,45,45,0x1030101000,1,1)
    for i in range(66,110): yaz(i,0x2000+i,44,40,0x1030200000+0x400*i,6,1)
    for i in range(110,136): yaz(i,0x3000+i,44,0,0x1030300000+0x400*i,6,0)
open(T+'tab.bin','wb').write(tab)
t='''#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define VA_SETS 0xB061E1Cull
static uint64_t g_base = 0x4b504000; static uint8_t S[4 + 0x80 * 192], S0[sizeof S]; static int yok, boz = -1, yaz, kotu, hata, calin = -1, nl;
static struct { uint64_t p; uint32_t room, v[64][2]; } M[200], M0[200];
#define WPART 4096
#define WFROM 0x1000000000ull
#define WTO 0x1000010000ull
static uint8_t G[0x10000], G0[sizeof G]; static unsigned saat; static unsigned now_ms(void) { return saat; } /* the heap the wardrobe's lists are in */
static const uint64_t LST[2] = {WFROM + 0x5020, WFROM + 0x9310}, KAP[2] = {WFROM + 0x2FF8, WFROM + 0x3938}; /* the first {list, 31, 31} lies across two parts of the search */
static int in_g(uint64_t a, size_t n) { return a >= WFROM && a + n <= WTO; }
static uint32_t *ent(int w, int s) { return (uint32_t *)(void *)(G + (LST[w] - WFROM) + 16 * s); }
static uint32_t *kapi(int w) { return (uint32_t *)(void *)(G + (KAP[w] - WFROM) + 0x14); }
static int player(void) { return yok; }
static int heap(uint64_t a, size_t n) { if (in_g(a, n)) return 1; for (int i = 0; i < nl; i++) if (a >= M[i].p && a + n <= M[i].p + 8ull * M[i].room) return 1; return 0; }
static int rd(uint64_t a, void *o, size_t n) { if (in_g(a, n)) { memcpy(o, G + (a - WFROM), n); return 0; } uint64_t b = g_base + VA_SETS; if (a >= b && a + n <= b + sizeof S) { memcpy(o, S + (a - b), n); if (n == 0x80 && calin >= 0) ((uint8_t *)o)[0x7A] = 1; return 0; }
    for (int i = 0; i < nl; i++) if (a >= M[i].p && a + n <= M[i].p + 8ull * M[i].room) { memcpy(o, (uint8_t *)M[i].v + (a - M[i].p), n); return 0; } return -1; }
static void bak(void) { /* after every single write: no two records share a list, and none counts more than its list holds */
    static uint64_t son[192]; for (int i = 0; i < 192; i++) { uint32_t c[2]; uint64_t l; memcpy(c, S + 4 + 0x80 * i + 0x48, 8); memcpy(&l, S + 4 + 0x80 * i + 0x50, 8); son[i] = l; uint32_t r = 0; for (int k = 0; k < nl; k++) if (M[k].p == l) r = M[k].room;
        if (c[1] > c[0] || c[1] > r || (c[0] > r)) { if (c[1]) { kotu++; } else if (l && c[0] > r) kotu++; } for (int j = 0; j < i && l; j++) if (son[j] == l) kotu++; } }
static int wr(uint64_t a, const void *v, size_t n) { if (boz >= 0 && boz-- == 0) return -1; if (in_g(a, n)) { int t = 0; for (int w = 0; w < 2; w++) for (int s = 0; s < 31; s++) t += n == 4 && a == LST[w] + 16ull * (unsigned)s + 8; for (int w = 0; w < 2; w++) t += n == 4 && a == KAP[w] + 0x14; if (!t) kotu++; memcpy(G + (a - WFROM), v, n); yaz++; return 0; } for (int i = 0; i < nl; i++) if (a >= M[i].p && a + n <= M[i].p + 8ull * M[i].room) { memcpy((uint8_t *)M[i].v + (a - M[i].p), v, n); yaz++; bak(); return 0; } kotu++; return -1; }
static int set_put(uint64_t a, uint64_t v) { uint64_t o = a - g_base - VA_SETS - 4; if (o >= 0x80 * 192 || (o % 0x80 != 0x48 && o % 0x80 != 0x50)) { kotu++; return -1; } if (boz >= 0 && boz-- == 0) return -1; memcpy(S + 4 + o, &v, 8); yaz++; bak(); return 0; }
static int set_count(uint64_t a, uint32_t v) { uint64_t o = a - g_base - VA_SETS - 4; if (o >= 0x80 * 192 || o % 0x80 != 0x4C) { kotu++; return -1; } if (boz >= 0 && boz-- == 0) return -1; memcpy(S + 4 + o, &v, 4); yaz++; bak(); return 0; }
'''+mv+'''#include "outfits.h"
static void kur(void) { memcpy(S, S0, sizeof S); memcpy(G, G0, sizeof G); g_ward[0] = KAP[0]; g_ward[1] = KAP[1]; g_wardat = 0; memcpy(M, M0, sizeof M); boz = calin = -1; yaz = yok = 0; }
static void de(int k, const char *ad) { if (!k) { printf("HATA  %s\\n", ad); hata++; } else printf("tamam  %s\\n", ad); }
static int say(int x) { return __builtin_popcount((unsigned)x); }
static int slot(int i) { for (int w = 0; w < 2; w++) for (int s = 0; s < 10; s++) if (i == OSLOT[s] + 33 * w) return 1; return 0; }
static int icin(int i, int k) { uint32_t c[2]; uint64_t l; memcpy(c, S + 4 + 0x80 * i + 0x48, 8); memcpy(&l, S + 4 + 0x80 * i + 0x50, 8); uint32_t v[64][2]; return c[1] == OUT[k].n && !rd(l, v, 8 * c[1]) && !memcmp(v, OUT[k].part, 8 * c[1]); }
static uint32_t adi(int k) { return ent(OUT[k].who, OSLOT[0])[2]; }
static int diger(void) { { uint8_t a[sizeof G]; memcpy(a, G, sizeof G); for (int w = 0; w < 2; w++) for (int s = 0; s < 10; s++) memset(a + (LST[w] - WFROM) + 16 * OSLOT[s] + 8, 0, 4); if (memcmp(a, G0, sizeof G)) return 0; } /* in the wardrobe's lists only names of saved outfits */ for (int i = 0; i < 192; i++) { uint8_t *a = S + 4 + 0x80 * i, *b = S0 + 4 + 0x80 * i; if (memcmp(a, b, 0x48) || memcmp(a + 0x58, b + 0x58, 0x28)) return 0; if (memcmp(a + 0x48, b + 0x48, 16) && !slot(i) && (b[0x7A] || *(uint32_t *)(void *)(b + 0x4C))) return 0; }
    for (int m = 0; m < nl; m++) for (int i = 0; i < 192; i++) { uint64_t l; memcpy(&l, S0 + 4 + 0x80 * i + 0x50, 8); if (l == M[m].p && S0[4 + 0x80 * i + 0x7A] && memcmp(M[m].v, M0[m].v, sizeof M[m].v)) return 0; } return 1; }
int main(int ac, char **av) { (void)ac; FILE *f = fopen(av[1], "rb"); if (!f || fread(S0, 1, sizeof S0, f) != sizeof S0) return 9; fclose(f); char ad[120]; int at[NO];
    for (int i = 0; i < 192; i++) { uint32_t c[2]; uint64_t l; memcpy(c, S0 + 4 + 0x80 * i + 0x48, 8); memcpy(&l, S0 + 4 + 0x80 * i + 0x50, 8); if (l) { M0[nl].p = l; M0[nl].room = c[0]; for (uint32_t j = 0; j < 64; j++) { M0[nl].v[j][0] = 0x70000000u + (uint32_t)(i * 64) + j; M0[nl].v[j][1] = 0x44E21C90; } nl++; } }
    for (int w = 0; w < 2; w++) { uint32_t v[4] = {(uint32_t)LST[w], (uint32_t)(LST[w] >> 32), 0x001F001F, 7}; memcpy(G0 + (KAP[w] - WFROM), v, 16); { uint32_t c[2] = {0xE2C176D8, ODAILY}; memcpy(G0 + (KAP[w] - WFROM) + 16, c, 8); } for (int i = 0; i < 31; i++) { uint16_t y; int r = i + 33 * w; memcpy(&y, S0 + 4 + 0x80 * r + 0x78, 2); uint32_t e[4] = {OKEY[i], (uint32_t)r | (uint32_t)y << 16, 0, 0}; memcpy(G0 + (LST[w] - WFROM) + 16 * i, e, 16); } }
    memcpy(G0 + 0x100, G0 + (KAP[0] - WFROM), 16); G0[0x108] = 30; { uint32_t v[4] = {0x700, 0x10, 0x001F001F, 0}; memcpy(G0 + 0x200, v, 16); } /* two that only look like it */
    kur(); g_ward[0] = g_ward[1] = 0; de(out_look(at) == -1 && g_out == -1 && outfit(0, 1) == -1 && !yaz, "liste daha bulunmadi: yazmiyor"); saat = 1000; for (int i = 0; i < 9; i++) ward_tick(); de(g_ward[0] == KAP[0] && g_ward[1] == KAP[1] && !g_wardat && !yaz, "arama iki listeyi buluyor");
    { int son[2]; uint64_t e = LST[0]; kur(); saat += 6000; ward_tick(); memset(G + (KAP[1] - WFROM), 0, 16); saat += 6000; int arama = 0; for (int i = 0; i < 400; i++) { saat += 1000; int o = !!g_wardat; ward_tick(); arama += !o && g_wardat; } son[0] = arama; de(son[0] == 4 && !yaz && !g_wardat, "liste yoksa once 3 arama, sonra 5 dakikada bir"); memcpy(G + (KAP[1] - WFROM), G0 + (KAP[1] - WFROM), 16); saat += 5000; ward_tick(); de(ward_ok() && !g_wardat && !yaz, "liste geri gelince aramadan taniniyor");
      kur(); { uint32_t *q = ent(0, 3); q[1] = (q[1] & 0xFFFF0000u) | 36; } de(ward_ok(), "bir yuva otekinin satirinda: liste yine taniniyor"); kur(); memcpy(G + (KAP[1] - WFROM), G0 + (KAP[1] - WFROM), 16); outfit(NO, 1); (void)e; g_ward[0] = 0; outfit(0, 1); for (int i = 0; i < 40; i++) { saat += 1000; ward_tick(); } de(ward_ok(), "istenince yeniden ariyor"); }
    kur(); de(!out_look(at) && g_out == 0 && g_ofree[0] == 10 && g_ofree[1] == 10 && !yaz, "bakis: hepsi bos, yazma yok");
    for (int k = 0; k < NO; k++) { kur(); outfit(k, 1); de(adi(k) == OLAB[k], "adi yazildi"); ent(OUT[k].who, 8)[2] = 0; saat += 6000; ward_tick(); de(adi(k) == OLAB[k] && diger() && !kotu, "adsiz kalmis: kendiliginden adlandi"); ent(OUT[k].who, 8)[2] = 0x12345678; saat += 6000; ward_tick(); outfit(k, 1); de(adi(k) == 0x12345678, "oyuncunun sectigi ad kaliyor"); outfit(k, 0); de(!adi(k), "cikarilinca ad da gidiyor"); }
    for (int k = 0; k < NO; k++) { int w = OUT[k].who; kur(); int y = yaz; de(door(k, 0) == -1 && yaz == y && *kapi(w) == ODAILY, "kapi: yuvada olmayan takima baglanmiyor"); outfit(k, 1); uint8_t a[sizeof G]; memcpy(a, G, sizeof G); de(!door(k, 0) && *kapi(w) == OKEY[OSLOT[0]] && *kapi(!w) == ODAILY && g_door[w] == k && g_door[!w] == -1 && !kotu, "kapi: takima baglandi, oteki karakter ayni"); y = yaz; de(!door(k, 0) && yaz == y, "kapi: ayni secim yazmiyor"); de(!door(-1, w) && !memcmp(a, G, sizeof G) && g_door[w] == -1, "kapi: gunluk kiyafete dondu"); door(k, 0); de(!outfit(k, 0) && *kapi(w) == ODAILY && !g_out && diger() && !kotu, "takim cikarilinca kapi da eski haline dondu");
      outfit(k, 1); door(k, 0); out_look(at); { uint32_t sifir = 0; memcpy(S + 4 + 0x80 * at[k] + 0x4C, &sifir, 4); } saat += 6000; ward_tick(); de(*kapi(w) == ODAILY && !kotu, "oyun yuvayi bosaltti: kapi kendiliginden gunluge dondu");
      kur(); outfit(k, 1); *kapi(w) = 0x12345678; y = yaz; de(door(k, 0) == -1 && yaz == y && g_door[w] == -2, "kapi: tanimadigi deger, yazmiyor"); *kapi(w) = OKEY[3]; y = yaz; saat += 6000; ward_tick(); de(*kapi(w) == OKEY[3] && yaz == y, "kapi: oyunun kendi secimine dokunmuyor"); }
    { kur(); uint32_t v[2] = {40, 3}; memcpy(S + 4 + 0x80 * 8 + 0x50, S0 + 4 + 0x80 * 66 + 0x50, 8); memcpy(S + 4 + 0x80 * 8 + 0x48, v, 8); saat += 6000; ward_tick(); de(!adi(0) && !yaz, "oyuncunun kendi kiyafetine ad yazmiyor"); }
    { kur(); outfit(1, 1); kur(); /* the game gave two slots other rows: 12 the row of 8, 8 a new one, and wears row 12 itself */ int yeni = -1; for (int i = 66; i < 192 && yeni < 0; i++) { uint32_t c; memcpy(&c, S + 4 + 0x80 * i + 0x4C, 4); if (!c && !S[4 + 0x80 * i + 0x7A]) yeni = i; } S[4 + 0x80 * yeni + 0x7A] = 1; uint16_t y = 0x14A, y2 = 0x4B, y3 = 2; memcpy(S + 4 + 0x80 * yeni + 0x78, &y, 2); memcpy(S + 4 + 0x80 * 12 + 0x78, &y2, 2); memcpy(S + 4 + 0x80 * 8 + 0x78, &y3, 2); ent(0, 8)[1] = (uint32_t)yeni | 0x14Au << 16; ent(0, 12)[1] = 8 | 2u << 16; uint8_t w12[0x80]; memcpy(w12, S + 4 + 0x80 * 12, 0x80);
      int r = out_all(0, 1), g = say(g_out); de(!r && g == 10 && icin(yeni, 0) && icin(8, 1) && !memcmp(w12, S + 4 + 0x80 * 12, 0x80) && ent(0, 8)[2] == OLAB[0] && ent(0, 12)[2] == OLAB[1] && !kotu, "oyun satirlari degistirdi: listeyi izliyor, giyilen satira dokunmuyor");
      de(!door(0, 0) && *kapi(0) == OKEY[8] && !door(1, 0) && *kapi(0) == OKEY[12] && !kotu, "satirlar degisince de kapi dogru yuvayi gosteriyor");
      ent(0, 12)[1] = 8 | 9u << 16; int yz = yaz; de(out_look(at) == -1 && outfit(2, 0) == -1 && yaz == yz, "satirin yasi tutmuyor: yazmiyor"); }
    kur();
    for (int k = 0; k < NO; k++) { kur(); int r = outfit(k, 1); snprintf(ad, sizeof ad, "takim %d eklendi (%d parca)", k, OUT[k].n); de(!r && g_out == 1 << k && icin(8 + 33 * OUT[k].who, k) && diger() && !kotu, ad); int y = yaz; de(!outfit(k, 1) && yaz == y, "bir daha eklemek yazmiyor"); de(!outfit(k, 0) && !g_out && g_ofree[OUT[k].who] == 10 && diger(), "cikarildi"); de(!outfit(k, 1) && g_out == 1 << k && icin(8 + 33 * OUT[k].who, k) && diger() && !kotu, "ayni yere geri eklendi"); }
    kur(); de(!out_all(0, 1) && !out_all(1, 1) && say(g_out) == NO && diger() && !kotu, "hepsi eklendi, bornoz ve digerleri ayni"); { int y = yaz; out_look(at); de(yaz == y && say(g_out) == NO, "yeniden baslayan trainer hepsini goruyor"); } de(!out_all(0, 0) && !out_all(1, 0) && !g_out && diger() && !kotu, "hepsi cikarildi");
    for (int k = 0; k < NO; k++) { kur(); out_all(OUT[k].who, 1); out_look(at); uint8_t *w = S + 4 + 0x80 * (OUT[k].who ? 65 : 32); uint64_t l; memcpy(&l, w + 0x50, 8); for (int m = 0; m < nl; m++) if (M[m].p == l) memcpy(M[m].v[10], OUT[k].part, 8 * OUT[k].n); int y = yaz; de(outfit(k, 0) == -1 && g_oerr == 2 && yaz == y, "ustundeyken cikarilmiyor"); }
    for (int k = 0; k < NO; k++) for (int z = 0; z < OUT[k].n; z++) { if (OUT[k].n == 1) continue; kur(); outfit(k, 1); /* one-part outfit emptied is an empty slot */ out_look(at); int i = at[k]; uint64_t l; uint32_t c = OUT[k].n - 1u; memcpy(&l, S + 4 + 0x80 * i + 0x50, 8); for (int m = 0; m < nl; m++) if (M[m].p == l) memmove(M[m].v[z], M[m].v[z + 1], 8 * (c - (uint32_t)z)); memcpy(S + 4 + 0x80 * i + 0x4C, &c, 4); de(!out_look(at) && g_out == 1 << k && !outfit(k, 1) && icin(i, k) && g_out == 1 << k && diger() && !kotu, "oyun bir parcayi almisti: taniyor ve tamamliyor"); }
    int nb = 0; for (int k = 0; k < NO; k++) for (int z = 0; z < 24; z++) { kur(); boz = z; int r = outfit(k, 1); int oldu = boz >= 0; boz = -1; if (oldu) break; nb++; out_look(at); de(r == -1 && !g_out && diger() && !kotu && !outfit(k, 1) && g_out == 1 << k && diger() && !kotu, "yarida kesilen yazma: bozulma yok, sonra ekleniyor"); } printf("kesme %d\\n", nb);
    kur(); calin = 1; { uint8_t a[sizeof S]; memcpy(a, S, sizeof S); de(outfit(0, 1) == -1 && !memcmp(a, S, sizeof S), "liste o sirada kapildi: tabloya yazmiyor"); }
    kur(); for (int i = 66; i < 192; i++) S[4 + 0x80 * i + 0x7A] = 1; de(outfit(0, 1) == -1 && g_oerr == 3 && !yaz, "bos liste yok: yazmiyor");
    kur(); for (int s = 0; s < 10; s++) { uint32_t c[2] = {64, 1}; uint64_t l; int i = OSLOT[s]; memcpy(&l, S0 + 4 + 0x80 * (66 + s) + 0x50, 8); memcpy(S + 4 + 0x80 * i + 0x50, &l, 8); c[0] = 40; memcpy(S + 4 + 0x80 * i + 0x48, c, 8); } yaz = 0; kotu = 0; de(outfit(0, 1) == -1 && g_oerr == 1 && !yaz && g_ofree[0] == 0, "oyuncunun 10 kiyafeti var: dokunmuyor");
    kotu = 0; kur(); outfit(1, 1); S[4 + 0x80 * 8 + 0x60] = 6; { uint32_t sifir = 0; memcpy(S + 4 + 0x80 * 8 + 0x48, &sifir, 4); memcpy(S + 4 + 0x80 * 8 + 0x4C, &sifir, 4); memset(S + 4 + 0x80 * 8 + 0x50, 0, 8); } de(!out_look(at) && g_out == 0 && g_ofree[0] == 10 && !outfit(0, 1) && icin(8, 0) && !kotu, "oyunun bosalttigi yuva (tur 6) yeniden doluyor");
    kotu = 0; kur(); ent(0, 3)[0] ^= 1; de(outfit(0, 1) == -1 && !yaz && g_out == -1, "tablo beklenen gibi degil: yazmiyor"); kur(); yok = 1; de(outfit(0, 1) == -1 && !yaz, "karakter yok: yazmiyor"); kur(); de(outfit(NO, 1) == -1 && outfit(-1, 1) == -1 && !yaz, "olmayan takim"); de(!kotu, "her yazmadan sonra liste sahipligi dogru, baska yere yazma yok");
    printf("hata %d\\n", hata); return hata != 0; }
'''
open(T+'o.c','w').write(t); kot=0
for ek in ([],['-fsanitize=address,undefined']):
    r=subprocess.run(['clang','-Wall','-Wextra','-O1','-I'+D,*ek,'-o',T+'o',T+'o.c'],capture_output=True,text=True); print(r.stderr[:1500])
    o=subprocess.run([T+'o',T+'tab.bin'],capture_output=True,text=True,timeout=40); L=o.stdout.splitlines(); h=[x for x in L if x.startswith('HATA')]; kot|=o.returncode!=0
    print('bellek denetimiyle' if ek else 'normal',sum(x.startswith('tamam') for x in L)+len(h),'denetim',len(h),'hata',sorted(set(h))[:8],[x for x in L if x.startswith('kesme')],'cikis',o.returncode,o.stderr[:600])
sys.exit(kot)
