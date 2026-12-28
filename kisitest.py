#!/usr/bin/env python3
# Runs kisi.c, built for this machine, in a made-up game: python3 -I kisitest.py
import os, subprocess, tempfile
D = os.path.dirname(os.path.abspath(__file__))
C = r"""
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <sys/mman.h>
#define TEST
static float root(float v) { return sqrtf(v); }
#include "%s/kisi.c"
static uint8_t *G; static uint64_t B; static Kisi *M; static int bad, all; static uint32_t CLOCK;
static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %%s\n", n); } }
static uint8_t peds[8][0x200] __attribute__((aligned(16))); static int used[8], hurtless[8], me_ = 1, inscene, seated, known = 1, isped = 1, loaded = 3, looks = 3, req, rel, dressed, nocreate, nochange, freed, refs, removed; static float at_[8][3];
#define K 0x1122334455667788ull
static uint64_t e_of(uint64_t *h) { return h[1] == 0xBB && h[0] < 8 && used[h[0]] ? (uint64_t)peds[h[0]] : 0; }
static void h_of(uint64_t e, uint64_t *h, int k) { ok(k == 2, "tutamac"); h[0] = (e - (uint64_t)peds) / 0x200; h[1] = 0xBB; }
#define N(f, body) static void f(Ctx *c) { const uint64_t *a = c->args; uint64_t *r = c->result; (void)a; (void)r; ok(((uintptr_t)__builtin_frame_address(0) & 15) == 0, "hiza"); body }
N(who_, r[0] = me_; r[1] = 0xBB;) N(incar_, r[0] = 3; r[1] = seated ? 0xBB : 0; if (seated) used[3] = 1;) N(scene_, r[0] = inscene;) N(nil_, r[0] = 0;) N(known_, ok(a[0] == K, "model"); r[0] = known;) N(isped_, r[0] = isped;)
N(req_, ok(a[0] == K, "istek"); req++;) N(rel_, rel++;) N(load_, r[0] = --loaded <= 0;) N(lookok_, ok(a[0] == 0x50000007 && a[1] == 9, "gorunus"); r[0] = --looks <= 0;) N(hurt_, ok(a[1] == 0xBB && c->n == 3, "koruma"); hurtless[a[0]] = (int)a[2];)
N(put_, ok(c->n == 8 && a[1] == 0xBB, "koy"); float f[3]; memcpy(f, a + 2, 12); float h; memcpy(&h, a + 4, 4); ok(h == 1e9f, "yon"); memcpy(at_[a[0]], f, 12);) N(change_, ok(c->n == 6 && !a[0] && a[2] == 0xBB && !a[3] && !a[4] && !a[5], "degistir"); if (!nochange) { me_ = (int)a[1]; *(uint64_t *)(G + AR_PED) = (uint64_t)peds[me_]; } r[0] = !nochange;)
N(remove_, uint64_t *h = (uint64_t *)a[0]; ok(h[1] == 0xBB && (int)h[0] != me_, "oynanan silinmez"); used[h[0]] = 0; removed = (int)h[0];)
static Look look_(uint64_t k, int z) { ok(k == K && !z, "gorunus istegi"); Look l = {0x50000007, 9}; return l; } static void lstart_(Look *l, int z, uint8_t *n, Blank b) { ok(l->hi == 9 && !z && !n[0], "gorunus basla"); for (int i = 0; i < 64; i++) ok(!b.b[i], "bos"); dressed++; } static void lend_(Look *l) { ok(l->hi == 9, "gorunus birak"); dressed--; }
static void ref_(uint64_t r) { (void)r; refs++; } static void *vt[3] = {0, 0, ref_}; static void **obj = vt; static void free_(uint64_t a, void *p) { ok(a == 0x99, "istek birak"); (void)p; freed++; } static void init_(uint64_t e, int a, int b) { ok(e && !a && !b, "kur"); }
static uint64_t create_(uint8_t *q) { ok(((uintptr_t)q & 31) == 0 && *(uint16_t *)q == 1 && *(uint32_t *)(q + 12) == 77 && *(uint32_t *)(q + 0x54) == 0x50000007 && *(uint32_t *)(q + 0x5C) == 9 && *(uint32_t *)(q + 0x15C) == 0x1FFFF && !*(uint32_t *)(q + 0x160) && *(uint32_t *)(q + 0x164) == 0x1FFFF && *(uint32_t *)(q + 0x168) == 0xFFFFFFFFu && q[0x10] == 0x5A, "yapim kagidi"); *(uint64_t *)(q + 0x130) = 0x99; *(void **)(q + 0x110) = &obj; if (nocreate) return 0; int i = 4; while (used[i]) i++; used[i] = 1; memcpy(at_[i], q + 0x40, 12); return (uint64_t)peds[i]; }
static uint32_t copy_l[64][2], body_l[64][2], body_n, refuse, valid = 1, copies, pushes; static int freshlook;
#define CP (G + KI_COPIES + 3 * 0x80)
N(copy_, r[0] = 0x70003; copies++;) N(copyof_, ok((uint32_t)a[2] == 0x70003 && a[1] == 0xBB, "kopya"); memcpy(copy_l, body_l, sizeof body_l); *(uint32_t *)(CP + 0x4C) = body_n; *(void **)(CP + 0x50) = copy_l; *(uint64_t *)CP = 0x50000007; *(uint32_t *)(CP + 8) = 9; r[0] = 1;) N(drop_, ok((uint32_t)a[0] == 0x70003, "kopya birak"); copies--;)
N(take_, uint32_t *n = (uint32_t *)(CP + 0x4C); for (uint32_t i = 0; i < *n; i++) if (copy_l[i][0] == (uint32_t)a[1]) { memmove(copy_l[i], copy_l[i + 1], 8 * (*n - i - 1)); --*n; break; })
N(add_, uint32_t *n = (uint32_t *)(CP + 0x4C); if ((uint32_t)a[1] == refuse) r[0] = 0; else { if (pushes) --*n; copy_l[*n][0] = (uint32_t)a[1]; copy_l[*n][1] = (uint32_t)(a[1] >> 32); ++*n; r[0] = 1; })
N(wear_, ok(c->n == 5 && a[0] == me_ && a[2] == 0x50000007 && a[3] == 9 && !a[4], "giydir"); body_n = *(uint32_t *)(CP + 0x4C); memcpy(body_l, copy_l, sizeof body_l); r[0] = 1;)
static int valid_(uint64_t s) { ok(s == (uint64_t)CP, "gecerli"); return valid; } static void wstart_(uint8_t *s, int k, uint8_t *z, Blank b) { ok(s == CP && k == 6, "yukle"); dressed++; } static void wend_(uint8_t *s) { ok(s == CP, "birak"); dressed--; }
static int has(uint32_t c, uint32_t l) { for (uint32_t i = 0; i < body_n; i++) if (body_l[i][0] == c && body_l[i][1] == l) return 1; return 0; }
static void hook(uint64_t at, void *f) { uint32_t s[4] = {0x58000050u, 0xD61F0200u}; memcpy(s + 2, &f, 8); mprotect(G + (at & ~0x3FFFull), 0x8000, PROT_READ | PROT_WRITE); memcpy(G + at, s, 16); if (mprotect(G + (at & ~0x3FFFull), 0x8000, PROT_READ | PROT_EXEC)) { puts("izin yok"); _exit(2); } __builtin___clear_cache((char *)G + at, (char *)G + at + 16); }
static uint64_t keys[2] = {5, K}; static uint32_t vals[2] = {3, 77 | 0x400000}, no[1] = {12};
static void go(int mode) { M->mode = mode; M->key = K; M->state = KI_ASKED; loaded = 3; looks = 3; } static void frame(int n) { while (n--) { CLOCK += 16; *(uint32_t *)(G + AR_CLOCK) = CLOCK; kisi_step(M); kisi_step(M); } }
int main(void) {
    G = mmap(0, 0xE800000, 3, MAP_ANON | MAP_PRIVATE, -1, 0); B = (uint64_t)G; static Kisi m; M = &m; m.base = B;
    hook(AR_WHO, who_); hook(AR_INCAR, incar_); hook(AR_ENTITY, e_of); hook(AR_HANDLE, h_of); hook(KI_SCENE, scene_); hook(KI_SWITCH, nil_); hook(KI_BLACK, nil_); hook(KI_KNOWN, known_); hook(KI_ISPED, isped_); hook(AR_REQUEST, req_); hook(AR_RELEASE, rel_); hook(KI_LOADED, load_); hook(KI_LOOK, look_); hook(KI_LOOKSTART, lstart_); hook(KI_LOOKOK, lookok_); hook(KI_LOOKEND, lend_); hook(KI_CREATE, create_); hook(KI_INIT, init_); hook(KI_RELEASE, free_); hook(KI_CHANGE, change_); hook(KI_REMOVE, remove_); hook(AR_PUT, put_); hook(AR_HURTLESS, hurt_);
    *(uint32_t *)(G + KI_REG) = 7; uint8_t *b = G + KI_REG + 4 + K %% 7 * 0x58; *(uint32_t *)(b + 4) = 2; *(void **)(b + 8) = keys; *(void **)(b + 0x18) = vals; *(uint32_t *)(b + 0x24) = 1; *(void **)(b + 0x28) = no;
    for (int i = 0; i < 8; i++) { float p[3] = {10, 20, 3}, f[3] = {0, 1, 0}; int16_t s[2] = {2, -1}; memcpy(peds[i] + 0x70, p, 12); memcpy(peds[i] + 0x7C, s, 4); memcpy(peds[i] + 0x50, f, 12); peds[i][0x40] = 0x5A; } used[1] = used[2] = 1; *(uint64_t *)(G + AR_PED) = (uint64_t)peds[1];
    frame(3); ok(!req && me_ == 1, "istenmeden olmaz");
    go(KI_BE); frame(20); ok(M->state == KI_DONE && me_ == 4 && M->mine[0] == 4 && M->lead[0] == 1 && hurtless[1] && at_[4][0] == 74 && at_[4][1] == -12 && at_[1][0] == 75.5f && req == 1 && rel == 1 && !dressed && refs == 1 && freed == 1, "gecis");
    go(KI_BE); frame(20); ok(M->state == KI_DONE && me_ == 5 && !used[4] && M->lead[0] == 1 && used[1] && hurtless[1] && removed == 4, "baskasina gecis");
    inscene = 1; go(KI_SELF); frame(3); ok(M->state == KI_INSCENE && me_ == 5, "sahnede olmaz"); inscene = 0; seated = 1; go(KI_BE); frame(3); ok(M->state == KI_INCAR, "aracta olmaz"); seated = 0;
    nochange = 1; go(KI_SELF); frame(3); ok(M->state == KI_FAILED && hurtless[1] && M->lead[0] == 1, "donus olmazsa"); go(KI_BE); frame(20); ok(M->state == KI_FAILED && me_ == 5 && !used[4] && !dressed && M->mine[0] == 5, "degismezse yapilan silinir"); nochange = 0;
    go(KI_SELF); frame(3); ok(M->state == KI_DONE && me_ == 1 && !hurtless[1] && !used[5] && !M->lead[0] && !M->mine[1], "kendine donus"); go(KI_SELF); frame(3); ok(M->state == KI_NOLEAD, "zaten kendisi");
    go(KI_BESIDE); frame(20); ok(M->state == KI_DONE && me_ == 1 && used[4] && at_[4][1] == -9 && !M->lead[0], "yanina"); used[4] = 0;
    go(KI_BE); frame(20); me_ = 2; *(uint64_t *)(G + AR_PED) = (uint64_t)peds[2]; go(KI_BE); frame(20); ok(me_ == 5 && M->lead[0] == 2 && hurtless[2] && !hurtless[1] && !used[4], "oyun Lucia'ya gecirmisse"); used[2] = 0; go(KI_SELF); frame(3); ok(M->state == KI_NOLEAD && me_ == 5, "karakter kaybolmus");
    int r0 = rel, q0 = req; known = 0; go(KI_BE); frame(3); ok(M->state == KI_NOMODEL && req == q0, "olmayan"); known = 1; isped = 0; go(KI_BE); frame(3); ok(M->state == KI_NOMODEL, "kisi degil"); isped = 1;
    go(KI_BE); loaded = 1 << 30; frame(700); ok(M->state == KI_NOMODEL && rel == r0 + 1 && !dressed, "yuklenmezse"); go(KI_BE); looks = 1 << 30; frame(700); ok(M->state == KI_FAILED && rel == r0 + 2 && !dressed, "giyinmezse"); nocreate = 1; go(KI_BE); frame(40); ok(M->state == KI_FAILED && !dressed && me_ == 5, "yapilamazsa"); nocreate = 0; no[0] = 77; go(KI_BE); frame(40); ok(M->state == KI_FAILED, "kapali model"); no[0] = 12;
    go(KI_BE); frame(4); inscene = 1; frame(20); ok(M->state == KI_INSCENE && !dressed && me_ == 5, "yuklenirken sahne"); inscene = 0;
    { static uint8_t info[0x100]; *(uint64_t *)(info + 0x60) = KI_LUCIA; *(void **)(peds[5] + 0x20) = info; hook(KI_COPY, copy_); hook(KI_COPYOF, copyof_); hook(KI_DROP, drop_); hook(KI_TAKE, take_); hook(KI_ADD, add_); hook(KI_WEARIT, wear_); hook(KI_VALID, valid_); hook(KI_LOOKSTART, wstart_); hook(KI_LOOKEND, wend_);
    uint32_t bas[5][2] = {{1, 9}, {2, 9}, {50, 9}, {51, 9}, {52, 9}}; memcpy(body_l, bas, sizeof bas); body_n = 5; uint32_t s0[3][2] = {{60, 8}, {61, 9}, {52, 7}}; memcpy(M->set, s0, sizeof s0); M->n = 3; M->off[0] = 50; M->off[1] = 51; M->off[2] = 52; M->noff = 3;
    #define WEAR(key_) (M->mode = KI_WEAR, M->key = key_, M->state = KI_ASKED, looks = 3, frame(10))
    WEAR(KI_JASON); ok(M->state == KI_OTHER && body_n == 5 && !copies, "baska karakter"); refuse = 61; WEAR(KI_LUCIA); ok(M->state == KI_REFUSED && body_n == 5 && has(50, 9) && !copies && !dressed, "kabul edilmeyen parca: hicbir sey degismez"); refuse = 0; pushes = 1; WEAR(KI_LUCIA); ok(M->state == KI_REFUSED && has(50, 9) && !copies, "parca baskasini atarsa"); pushes = 0; valid = 0; WEAR(KI_LUCIA); ok(M->state == KI_REFUSED && has(51, 9) && !copies, "gecersiz kopya"); valid = 1; inscene = 1; WEAR(KI_LUCIA); ok(M->state == KI_INSCENE && body_n == 5, "giyerken sahne"); inscene = 0;
    M->mode = KI_WEAR; M->state = KI_ASKED; looks = 1 << 30; frame(700); ok(M->state == KI_FAILED && has(50, 9) && !copies && !dressed, "giysi yuklenmezse");
    WEAR(KI_LUCIA); ok(M->state == KI_DONE && body_n == 5 && has(1, 9) && has(2, 9) && has(60, 8) && has(61, 9) && has(52, 7) && !has(50, 9) && !copies && !dressed, "giydi, beden ayni"); WEAR(KI_LUCIA); ok(M->state == KI_DONE && body_n == 5, "ayni kiyafet"); }
    printf("%%d deneme, %%d hata\n", all, bad); return !!bad; }
""" % D
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-O1', '-w', '-o', t + '/t', t + '/t.c'], check=True); raise SystemExit(subprocess.run([t + '/t']).returncode)
