#!/usr/bin/env python3
# Tests the search for parking places (trainer.c, "Calling a car") on made-up game memory: python3 -I calltest.py
import os, subprocess, tempfile
D = os.path.dirname(os.path.abspath(__file__)); s = open(D + '/trainer.c', encoding='utf8').read()
part = s[s.index('#define VT_PARK'):s.index('static int car_near(uint32_t model)')]
C = r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "%s/keys.h"
#define BASE 0x1040000000ull
#define SZ 0x300000u
static uint8_t M[SZ]; static uint64_t g_base = 0x400000; static struct { uint64_t s, e; } g_r[2] = {{0x500000, 0x600000}, {BASE, BASE + SZ}}; static unsigned g_nr = 2;
static struct { uint64_t ped; } g_p; static struct { int phase; } g_go; static float ME[3], WENT[3]; static unsigned NOW = 1000; static int CAR = 1, SAID;
static int heap(uint64_t a, uint64_t n) { return a >= 0x500000 && a + n < 1ull << 40; }
static int rd(uint64_t a, void *p, size_t n) { if (a < BASE || a + n > BASE + SZ) return -1; memcpy(p, M + (a - BASE), n); return 0; }
static int world(uint64_t a, float *w) { (void)a; memcpy(w, ME, 12); return 0; }
static int player(void) { return 0; }
static unsigned now_ms(void) { return NOW; }
static float root(float x) { return sqrtf(x); }
static int go_to(const float *w) { if (!CAR) return -1; memcpy(WENT, w, 12); return 0; }
static void say(const char *t) { (void)t; SAID++; }
%s
static int bad, all; static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %%s\n", n); } }
static void list(uint32_t off, uint32_t n, const uint32_t *m, float x, float y, float z) {
    uint64_t q[3] = {g_base + VT_PARK, n | (uint64_t)n << 32, BASE + off + 0x30}; memcpy(M + off, q, 24);
    for (uint32_t i = 0; i < n; i++) { uint8_t *r = M + off + 0x30 + i * 0x60; uint64_t k = key_of(m[i]); float w[3] = {x, y, z}; uint32_t f = 4; memcpy(r, &m[i], 4); memcpy(r + 8, &k, 8); memcpy(r + 0x20, w, 12); memcpy(r + 0x40, &f, 4); memcpy(r + 0x44, &f, 4); }
}
static void scan(uint32_t want) { memset(&g_ca, 0, sizeof g_ca); memcpy(g_ca.me, ME, 12); g_ca.want = want; g_ca.key = key_of(want); g_ca.pos = PK_FROM; g_ca.phase = 1; for (int i = 0; i < 100 && g_ca.phase == 1; i++) park_find(); }
int main(void) {
    uint32_t W = 0x8CF5CAE1u, O = KEYS[0].h, X = 0x12345678u, l1[] = {W}, l2[] = {W, O}, l3[] = {W, O, O}, l4[] = {O}, l5[] = {X}; float w[3];
    ok(key_of(W) != 0, "Windsor'un adi");
    list(0x1000, 1, l1, 3700, 0, 3); list(0xFFFF0, 1, l1, 5000, 0, 3); list(0x120000, 2, l2, -4000, 0, 3); list(0x130000, 3, l3, 100, 0, 3); /* the second lies across two pieces */
    list(0x140000, 1, l4, 3800, 40, 3); list(0x150000, 1, l4, 3710, 0, 3); list(0x160000, 1, l4, 3790, 0, 60); list(0x170000, 1, l5, 3805, 5, 3); list(0x180000, 1, l1, 1e30f, 0, 3); list(0x190000, 1, l1, 3720, 20, 3);
    { uint64_t q[3] = {g_base + VT_PARK, 1ull << 32 | 1, BASE + SZ - 0x10}; memcpy(M + SZ - 0x40, q, 24); } /* its rows are past the end */
    scan(W); ok(g_ca.phase == 3, "arama biter"); ok(g_ca.n == 4, "dort yer"); ok(g_pk[park_next(ME)][0] == 3700.f, "en yakini"); ok(g_ca.all == 8, "arabalarin yerleri");
    ok(!park_go() && WENT[0] == 3800.f && WENT[1] == 40.f, "yakindaki baska bir yere inilir"); CAR = 0; ok(park_go() == -1, "yaya gidilmez"); CAR = 1;
    memcpy(ME, WENT, 12); world(0, w); park_miss(w); ok(g_ca.n == 4 && g_ca.near, "beklemeye baslar"); NOW += 24000; park_miss(w); ok(g_ca.n == 4, "erken vazgecmez"); NOW += 2000; park_miss(w); ok(g_ca.n == 2 && SAID == 1, "bos yer ve komsusu duser"); ok(g_pk[park_next(w)][0] == 5000.f, "siradaki");
    park_miss(w); ok(!g_ca.near && fabsf(g_ca.d - 1200.67f) < .1f, "uzaklik"); ok(!park_go() && WENT[0] == 5000.f && WENT[2] == 4.5f, "baska yer yoksa tam oraya, biraz ustune");
    ME[0] = ME[1] = 0; scan(KEYS[1].h); ok(g_ca.phase == 3 && !g_ca.n && park_go() == -1, "yeri olmayan model"); w[0] = 0; park_miss(w); ok(g_ca.d == -1.f, "uzaklik yok");
    memset(M, 0, SZ); for (int i = 0; i < 30; i++) list((uint32_t)i * 0x1000, 1, l1, 8000.f - (float)i * 200.f, 0, 3);
    scan(W); ok(g_ca.n == PK_BEST, "en cok on alti"); { float m = 0; for (uint32_t i = 0; i < g_ca.n; i++) if (g_pk[i][0] > m) m = g_pk[i][0]; ok(m == 2200.f + 15 * 200.f, "yakin olanlar tutulur"); }
    printf("calltest: %%d gecti, %%d kaldi\n", all - bad, bad); return bad != 0;
}
''' % (D, part)
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['clang', '-Wall', '-Wextra', '-Wno-unused-function', '-g', '-fsanitize=address,undefined', '-o', t + '/t', t + '/t.c'], check=True)
    raise SystemExit(subprocess.run([t + '/t']).returncode)
