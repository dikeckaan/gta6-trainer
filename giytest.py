#!/usr/bin/env python3
# giy.h with a made-up character: what goes on, what comes off, and what is not put on. python3 -I giytest.py
import json, os, re, subprocess, tempfile
D = os.path.dirname(os.path.abspath(__file__)); s = open(D + '/trainer.c', encoding='utf8').read(); G = json.load(open(D + '/giysiler.json', encoding='utf8')); O = open(D + '/outfits.h', encoding='utf8').read()
out = O[O.index('#define NO 20'):O.index('static const uint32_t OLAB')]
one = lambda t: next(iter(G[t]))
kinds = ','.join('{0x%s,0x%s}' % (one(t), t[:8]) for t in G if t != '_J' and not t.endswith('+'))
C = r"""
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "%s/page.h"
#include "%s/kisi.h"
%s
#define KPART 24
#define NKOM 16
#define VT_WORN 0
typedef struct { uint64_t ped; uint32_t id; } Char; static Char g_p = {5, 0};
static int g_komerr, LU = 1, g_or[2][10]; static struct { int st; uint64_t now; } g_ki; static struct { uint32_t n, noff, set[KI_SET][2], off[KI_OFF]; int res; } g_giy; static struct { struct { uint32_t used, who, n, part[KPART][3]; } k[NKOM]; } g_kom;
static uint32_t ON[57][4], NON, SLOT[64][2], NSLOT, OWN[9][2]; static int NOWN; static uint64_t askkey;
static int player(void) { return 0; } static int is_lucia(const Char *c) { return LU; } static void kom_load(void) { } static int heap(uint64_t a, size_t n) { return 1; } static uint64_t component(uint64_t p, uint32_t i, int k, uint64_t v, uint32_t z) { return 0x1000000; }
static int rd(uint64_t a, void *o, size_t n) { if (a == 0x1000160) memcpy(o, &NON, 4); else if (a == 0x1000168) for (unsigned i = 0; i < n / 8; i++) ((uint64_t *)o)[i] = 0x2000000 + i * 0x1000; else if (a < 0x3000000) { a -= 0x2000008; ((uint64_t *)o)[0] = 0x3000000 + 16 * (a / 0x1000 * 3 + a %% 0x1000 / 40); } else memcpy(o, ON[(a - 0x3000000) / 16], 16); return 0; }
static int kom_body(uint32_t c) { return c < 100; } static int kom_ok(const uint32_t (*p)[3], uint32_t n) { return n && n <= KPART; } static int out_look(int *a) { return 0; } static int kom_worn(int w, uint32_t l[64][2], uint32_t *n, uint32_t *k) { memcpy(l, SLOT, sizeof SLOT); *n = NSLOT; return 0; }
static int out_in(const uint32_t (*l)[2], uint32_t n, int k) { int m = 0; for (uint32_t i = 0; i < n; i++) for (uint32_t j = 0; j < OUT[k].n; j++) m += !memcmp(l[i], OUT[k].part[j], 8); return m; } static int out_list(int r, uint32_t l[64][2], uint32_t *n) { memcpy(l, SLOT, sizeof SLOT); *n = NSLOT; return 0; }
static int dolap_own(int w, uint32_t (*o)[2], int max) { memcpy(o, OWN, sizeof OWN); return NOWN; } static int ki_ask(uint64_t k, int m) { askkey = k; return 0; }
#include "%s/giy.h"
static int bad, all; static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %%s\n", n); } } static int off(uint32_t c) { for (uint32_t i = 0; i < g_giy.noff; i++) if (g_giy.off[i] == c) return 1; return 0; }
static int wear(int w, uint32_t a, uint32_t b, uint32_t c) { uint32_t v[3] = {a, b, c}; g_kom.k[2].used = 1; g_kom.k[2].who = w; g_kom.k[2].n = 0; for (int i = 0; i < 3; i++) if (v[i]) { g_kom.k[2].part[g_kom.k[2].n][0] = v[i]; g_kom.k[2].part[g_kom.k[2].n++][1] = 7; } return giy_cmd("k/2 "); }
int main(void) { static const uint32_t K[][2] = {%s}; for (unsigned i = 0; i < sizeof K / 8; i++) ok(giy_kind(K[i][0]) == K[i][1], "tur"); ok(!giy_kind(0x12345679), "bilinmeyen");
    enum { SHOE = 0x%s, SHIRT = 0x%s, TROUSER = 0x%s, DRESS = 0x%s, SUIT = 0x%s, HAT = 0x%s }; ok(giy_dress(DRESS) && !giy_dress(TROUSER), "elbise");
    uint32_t on[5][4] = {{7, 1, 0, 0x111}, {SHOE, 1, 0, 0xD7C6BADD}, {0x9999AAAA, 1, 0, 0x1D4C528A}, {0x8888AAAA, 1, 0, 0x222}, {0x7777AAAA, 1, 0, 0x333}}; memcpy(ON, on, sizeof on); NON = 5; SLOT[0][0] = 0x8888AAAA; SLOT[0][1] = 1; NSLOT = 1;
    ok(!wear(1, SHIRT, TROUSER, SHOE) && askkey == KI_LUCIA && g_giy.n == 3 && g_giy.set[0][0] == SHIRT && g_giy.set[0][1] == 7, "tam kiyafet"); ok(off(SHOE) && off(0x9999AAAA) && off(0x8888AAAA) && !off(7) && !off(0x7777AAAA) && g_giy.noff == 3, "yalniz giysi cikar");
    askkey = 0; ok(wear(1, SHIRT, SHOE, HAT) && g_komerr == 9 && wear(1, TROUSER, SHOE, 0) && g_komerr == 9 && wear(1, SHOE, 0, 0) && g_komerr == 9 && !askkey, "eksik kiyafet"); ok(!wear(1, DRESS, 0, 0) && !wear(1, SUIT, 0, 0), "elbise ve tulum"); OWN[0][0] = 0x5555AAAA; OWN[0][1] = 0x025DD593; NOWN = 1; ok(!wear(1, 0x5555AAAA, TROUSER, 0), "dolaptaki tur");
    ok(wear(0, TROUSER, 0, 0) && g_komerr == 8, "Jason degil"); LU = 0; ok(!wear(0, TROUSER, 0, 0) && askkey == KI_JASON && wear(0, SHIRT, 0, 0) && g_komerr == 9, "Jason"); g_ki.now = 4; ok(wear(0, TROUSER, 0, 0) && g_komerr == 8, "baska biriyken"); g_ki.now = 0; g_ki.st = 1; ok(wear(0, TROUSER, 0, 0) && g_komerr == 10, "mesgul"); g_ki.st = 0;
    { LU = 1; g_ki.st = 0; NSLOT = 0; enum { LIB = 7 }; char b[90]; uint32_t o[5][4] = {{7, 1, 0, 0x111}, {SHOE, 1, 0, 0xD7C6BADD}, {SHIRT, 2, 0, 0xB7174333}, {TROUSER, 3, 0, 0x1D4C528A}, {0x7777AAAA, 1, 0, 0x333}}; memcpy(ON, o, sizeof o); NON = 5;
    uint32_t own[5] = {SHOE, SHIRT, TROUSER, DRESS, HAT}; for (int i = 0; i < 5; i++) { OWN[i][0] = own[i]; OWN[i][1] = giy_kind(own[i]); } OWN[5][0] = 0x5555AAAA; OWN[5][1] = 0x025DD593; OWN[6][0] = 0x6666AAAA; OWN[6][1] = 0x7B3AF719; NOWN = 7;
    #define PICK(...) (snprintf(b, sizeof b, "p/1/" __VA_ARGS__), giy_cmd(b))
    #define IN(c, l) ({ int r = 0; for (uint32_t i = 0; i < g_giy.n; i++) r |= g_giy.set[i][0] == (c) && g_giy.set[i][1] == (l); r; })
    ok(!PICK("5555AAAA00000007 ") && IN(0x5555AAAA, 7) && !IN(SHIRT, 2) && IN(TROUSER, 3) && IN(SHOE, 1) && g_giy.n == 3 && off(SHIRT) && !off(7) && !off(0x7777AAAA), "tek ust degisir");
    ok(!PICK("%%08X00000007 ", HAT) && IN(HAT, 7) && g_giy.n == 4, "sapka eklenir"); ok(!PICK("%%08X00000007 ", DRESS) && IN(DRESS, 7) && IN(SHOE, 1) && g_giy.n == 2, "elbise ust ve altin yerine");
    ok(!PICK("5555AAAA000000076666AAAA00000007 ") && g_giy.n == 3 && IN(0x6666AAAA, 7), "iki parca birden");
    ON[2][0] = DRESS; ON[2][3] = 0xE067789F; ON[3][0] = 9; ok(PICK("6666AAAA00000007 ") && g_komerr == 11, "elbiseden yalniz alta gecilmez"); ok(!PICK("5555AAAA000000076666AAAA00000007 ") && !IN(DRESS, 1) && off(DRESS), "elbiseden iki parcaya"); ok(!PICK("%%08X00000007 ", SHOE) && IN(DRESS, 2) && IN(SHOE, 7) && !IN(SHOE, 1), "elbise kalir");
    ok(PICK("1234AAAA00000007 ") && g_komerr == 5 && PICK(" ") && PICK("5555AAAA0000 ") && PICK("5555aaaa00000007 "), "dolapta olmayan, bozuk"); LU = 0; ok(PICK("5555AAAA00000007 ") && g_komerr == 8, "secilen baskasi"); NOWN = -1; LU = 1; ok(PICK("5555AAAA00000007 ") && g_komerr == 7, "dolap yok"); NOWN = 0; }
    for (int k = 0; k < NO; k++) { LU = OUT[k].who; NSLOT = OUT[k].n; memcpy(SLOT, OUT[k].part, 8 * NSLOT); char b[16]; sprintf(b, "s/%%d/3 ", LU); int r = giy_cmd(b); ok(k < 19 ? !r : r && 1, "hazir kiyafet"); } NSLOT = 0; ok(giy_cmd("s/1/3 ") && g_komerr == 4 && giy_cmd("s/2/3 ") && giy_cmd("s/1/10 ") && giy_cmd("k/99 ") && giy_cmd("x"), "bozuk istek");
    printf("%%d deneme, %%d hata\n", all, bad); return !!bad; }
""" % (D, D, out, D, kinds, one('85FC2386'), one('025DD593'), next(c for c in G['7B3AF719'] if c not in G['7B3AF719+']), next(iter(G['7B3AF719+'])), one('1023711E'), one('A037E99F'))
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-O1', '-w', '-fsanitize=address,undefined', '-o', t + '/t', t + '/t.c'], check=True); raise SystemExit(subprocess.run([t + '/t']).returncode)
