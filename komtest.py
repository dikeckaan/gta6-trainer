"""kombin.h'yi Mac'te sahte bellekle dener. Konsola bağlanmaz.   python3 komtest.py"""
import re,os,subprocess,sys,tempfile
D=os.path.dirname(os.path.abspath(__file__)); s=open(D+'/outtest.py',encoding='utf8').read(); T=tempfile.mkdtemp()+'/'
c=open(D+'/trainer.c',encoding='utf8').read(); g={'__file__':D+'/outtest.py'}; sys.argv=['x']; exec(s[:s.index("open(T+'o.c','w')")],g); t=g['t']; T2=g['T']
kisi=c[c.index('static const uint32_t MANDY[NM][2]'):c.index('static int g_mandy')]
kafa,ana=t.split('int main(int ac, char **av) {'); kur=ana[ana.index('for (int i = 0; i < 192; i++)'):ana.index('memcpy(G0 + 0x100')]
t='#include <fcntl.h>\n#include <unistd.h>\n#define KOM_FILE "'+T+'k.bin"\n'+kafa+'#define NM 37\n#define NW 35\n'+kisi+r'''
static uint32_t kom_place(int w, const uint32_t p[2]) { return (uint32_t)w + (p[0] & 0xFFFF); }
#include "kombin.h"
static uint8_t A[sizeof S]; static uint64_t GL; /* the worn slot's own list */
static void yeni(void) { kur(); unlink(KOM_FILE); g_komread = 0; memset(&g_kom, 0, sizeof g_kom); kotu = 0; int at[NO]; out_look(at); }
static void giy(int w, int n) { uint32_t c[2] = {30, (uint32_t)n}, key = OKEY[27]; memcpy(S + 4 + 0x80 * (27 + 33 * w) + 0x48, c, 8); GL = 0; memcpy(&GL, S0 + 4 + 0x80 * (80 + w) + 0x50, 8); memcpy(S + 4 + 0x80 * (27 + 33 * w) + 0x50, &GL, 8); memset(S + 4 + 0x80 * (80 + w) + 0x48, 0, 16);
  for (int m = 0; m < nl; m++) if (M[m].p == GL) for (int i = 0; i < 30; i++) { M[m].v[i][0] = 0x50000000u + (uint32_t)(w * 256 + i); M[m].v[i][1] = 0x44E21C90; } memcpy(G + (KAP[w] - WFROM) + 0x10, &key, 4); }
static int var(int w, int s, const uint32_t (*p)[3], uint32_t n) { int at[NO]; uint32_t l[64][2], c; out_look(at); if (out_list(g_or[w][s], l, &c) || c != n) return 0; for (uint32_t i = 0; i < n; i++) if (memcmp(l[i], p[i], 8)) return 0; return 1; }
int main(int ac, char **av) { (void)ac; FILE *f = fopen(av[1], "rb"); if (!f || fread(S0, 1, sizeof S0, f) != sizeof S0) return 9; fclose(f); char ad[80], b[24000]; uint32_t l[64][2], n;
'''+kur+r'''
  for (int w = 0; w < 2; w++) {
    yeni(); giy(w, 7); int y = yaz; snprintf(ad, sizeof ad, "save/%d/4DC3BC ", w); de(!kom_cmd(ad) && g_kom.k[0].n == 7 && g_kom.k[0].who == (uint32_t)w && !strcmp(g_kom.k[0].name, "M\303\274") && g_kom.k[0].part[2][2] == (uint32_t)w + 2 + (uint32_t)w * 256 && yaz == y, "giyileni kaydeder, oyuna yazmaz");
    g_komread = 0; memset(&g_kom, 0, sizeof g_kom); kom_load(); de(g_kom.k[0].used && g_kom.k[0].n == 7, "dosyadan geri okunur");
    outfit(w ? 9 : 0, 1); outfit(w ? 11 : 3, 1); int at[NO]; out_look(at); memcpy(A, S, sizeof S); uint32_t nm = ent(w, OSLOT[0])[2];
    snprintf(ad, sizeof ad, "put/0/0 "); de(!kom_cmd(ad) && var(w, 0, (const uint32_t (*)[3])g_kom.k[0].part, 7) && ent(w, OSLOT[0])[2] == nm && !kotu, "dolu yuvanin yerine gecer, adi kalir");
    g_komread = 0; memset(&g_kom, 0, sizeof g_kom); kom_load(); snprintf(ad, sizeof ad, "back/%d/0 ", w); int k = w ? 9 : 0; de(!kom_cmd(ad) && icin(8 + 33 * w, k) && !kotu && !g_kom.o[w][0].used, "trainer yeniden acildiktan sonra geri alinir");
    y = yaz; de(kom_cmd(ad) == -1 && yaz == y, "ikinci geri alma yazmaz");
    de(!kom_cmd("put/0/5 ") && var(w, 5, (const uint32_t (*)[3])g_kom.k[0].part, 7) && ent(w, OSLOT[5])[2] && !kotu, "bos yuvaya konur, adi olur"); snprintf(ad, sizeof ad, "back/%d/5 ", w); *kapi(w) = OKEY[OSLOT[5]]; de(!kom_cmd(ad) && var(w, 5, 0, 0) && !ent(w, OSLOT[5])[2] && *kapi(w) == ODAILY && !kotu, "bos yuva yeniden bos, kapi gunluge doner");
    kom_cmd("put/0/1 "); { uint32_t k3[4][3] = {{0x61, 1, 0}, {0x62, 1, 0}, {0x63, 1, 0}, {0x64, 1, 0}}; de(!kom_new(w, "b", (const uint32_t (*)[3])k3, 4) && !kom_cmd("put/1/1 ") && var(w, 1, (const uint32_t (*)[3])k3, 4), "ustune ikinci kayit"); } snprintf(ad, sizeof ad, "back/%d/1 ", w); de(!kom_cmd(ad) && icin(12 + 33 * w, w ? 11 : 3) && !kotu, "geri alinca ilk kiyafet gelir");
    kom_cmd("put/0/0 "); out_list(g_or[w][0], l, &n); { uint32_t bes = 5; memcpy(S + 4 + 0x80 * g_or[w][0] + 0x4C, &bes, 4); } snprintf(ad, sizeof ad, "back/%d/0 ", w); de(!kom_cmd(ad) && icin(8 + 33 * w, k), "oyun parca eksiltse de geri alinir");
    kom_cmd("put/0/0 "); kur(); giy(w, 7); outfit(k, 1); y = yaz; de(kom_cmd(ad) == -1 && yaz == y, "baska kayit yuklendi: eski kopyayi yazmaz");
    { uint32_t key = OKEY[OSLOT[0]]; memcpy(G + (KAP[w] - WFROM) + 0x10, &key, 4); y = yaz; de(kom_cmd("put/0/0 ") == -1 && g_komerr == 2 && yaz == y, "giyilen yuvaya yazmaz"); }
    for (int bos = 0; bos < 2; bos++) for (int z = 0; z < 30; z++) { yeni(); giy(w, 7); kom_save(w, "a"); if (!bos) outfit(k, 1); boz = z; int r = kom_put(0, 0), oldu = boz >= 0; boz = -1; if (oldu) { de(!r, "yarida kesme sonu"); break; } out_look(at); int e = bos ? var(w, 0, 0, 0) : icin(8 + 33 * w, k); if (r) de(e && !kotu, "yarida kesilen degistirme eskiyi birakir"); else de(!kotu, "kesik ad yazimi zararsiz"); }
    yeni(); giy(w, 7); kom_save(w, "a"); snprintf(ad, sizeof ad, "door/%d/2 ", w); y = yaz; de(kom_cmd(ad) == -1 && g_komerr == 4 && yaz == y && *kapi(w) == ODAILY, "kapi: bos yuvaya baglanmaz");
    kom_cmd("put/0/2 "); de(!kom_cmd(ad) && *kapi(w) == OKEY[OSLOT[2]] && *kapi(!w) == ODAILY && g_door[w] == -3 && !kotu, "kapi: kendi kiyafete baglanir"); y = yaz; saat += 6000; ward_tick(); de(*kapi(w) == OKEY[OSLOT[2]] && g_door[w] == -3 && yaz == y, "kapi: ayar kalir"); { uint32_t v[64][2], c, ky; de(!kom_at(w, 0x14, v, &c, &ky) && c == 7 && !memcmp(v[3], g_kom.k[0].part[3], 8), "kapi: parcalari okunur"); }
    snprintf(ad, sizeof ad, "door/%d/10 ", w); de(!kom_cmd(ad) && *kapi(w) == ODAILY && g_door[w] == -1, "kapi: gunluge doner"); snprintf(ad, sizeof ad, "door/%d/2 ", w); kom_cmd(ad); snprintf(ad, sizeof ad, "back/%d/2 ", w); de(!kom_cmd(ad) && *kapi(w) == ODAILY && !kotu, "kapi: yuva bosalinca gunluge doner");
    y = yaz; snprintf(ad, sizeof ad, "door/%d/11 ", w); de(kom_cmd(ad) == -1 && kom_cmd("door/2/0 ") == -1 && kom_cmd("door/0 ") == -1 && yaz == y, "kapi: yanlis yer");
    yeni(); giy(w, 30); y = yaz; de(kom_save(w, "a") == -1 && g_komerr == 4, "cok parca"); giy(w, 0); de(kom_save(w, "a") == -1 && g_komerr == 4 && yaz == y, "ustunde giysi yok");
    giy(w, 3); for (int m = 0; m < nl; m++) if (M[m].p == GL) M[m].v[1][0] = w ? LUCIA[20][0] : KBODY[5]; de(kom_save(w, "a") == -1 && g_komerr == 4, "vucut parcasi olan kaydedilmez");
  }
  yeni(); { const char *k[] = {"add/2/41/0000000100000001000000FF ", "add/0//000000010000000100000000 ", "add/0/41/ ", "add/0/41/00000001000000010000000 ", "add/0/41/00000001000000010000000G ", "add/0/22/000000010000000100000000 ", "add/0/5C/000000010000000100000000 ", "add/0/C3/000000010000000100000000 ", "add/0/0A/000000010000000100000000 ", "add/0/41/000000010000000100000000000000010000000100000000 ", "add/0/41/000000000000000100000000 ", "add/0/41/025F155A44E21C9000000000 ", "add/0/41/ADB206B744E21C9000000000 ", "add/0/41/7D49E472339EBDBA00000000 ", "add", "add/", "put/0/0 ", "put/99/0 ", "put/0/11 ", "back/2/0 ", "back/0/10 ", "back/0/0 ", "del/0 ", "del/16 ", "del/-1 ", "x"};
    for (unsigned i = 0; i < sizeof k / sizeof *k; i++) { snprintf(ad, sizeof ad, "reddedilir: %.40s", k[i]); de(kom_cmd(k[i]) == -1 && !g_kom.k[0].used && !yaz, ad); } }
  for (int i = 0; i < NKOM; i++) { char u[1200]; int m = sprintf(u, "add/%d/", i & 1); for (int j = 0; j < 38; j++) m += sprintf(u + m, "41"); u[m++] = '/'; for (int j = 0; j < KPART; j++) m += sprintf(u + m, "%08X44E21C9000000001", 0x60000000 + j); u[m] = ' '; u[m + 1] = 0; if (kom_cmd(u)) de(0, "dolana kadar ekleme"); } de(kom_cmd("add/0/41/000000010000000100000000 ") == -1 && g_komerr == 1, "yer dolu"); int z = kom_json(b, sizeof b); de(z < 23000 && b[z - 1] == '}', "en buyuk liste sigar"); f = fopen(av[2], "w"); fwrite(b, 1, (size_t)z, f); fclose(f);
  de(!kom_cmd("del/3 ") && !g_kom.k[3].used && g_kom.k[4].used, "silme"); { int fd = open(KOM_FILE, O_WRONLY); lseek(fd, 100, SEEK_SET); write(fd, "xx", 2); close(fd); } g_komread = 0; kom_load(); de(!g_kom.k[4].used && !access(KOM_FILE ".bozuk", 0), "bozuk dosya kullanilmaz, saklanir");
  yeni(); g_ward[0] = 0; de(kom_save(0, "a") == -1 && g_komerr == 7 && !yaz, "gardirop bulunmadi"); z = kom_json(b, sizeof b); de(strstr(b, "\"ok\":0") != 0, "liste yokken cevap");
  printf("hata %d\n", hata); return hata != 0; }
'''
open(T+'o.c','w').write(t); kot=0; import json
for ek in ([],['-fsanitize=address,undefined']):
    r=subprocess.run(['clang','-Wall','-Wextra','-O1','-I'+D,*ek,'-o',T+'o',T+'o.c'],capture_output=True,text=True); print(r.stderr[:2500])
    o=subprocess.run([T+'o',T2+'tab.bin',T+'j'],capture_output=True,text=True,timeout=40); L=o.stdout.splitlines(); h=[x for x in L if x.startswith('HATA')]; kot|=o.returncode!=0
    print('bellek denetimiyle' if ek else 'normal',len([x for x in L if x[:5] in('tamam','HATA ')]),'denetim',len(h),'hata',sorted(set(h))[:12],'cikis',o.returncode,o.stderr[:900]); print('json',len(json.load(open(T+'j'))['kayit']))
sys.exit(kot)
