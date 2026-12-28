#!/usr/bin/env python3
# Runs what goes into the game (araba.c, built for this machine) in a made-up game: python3 -I spawntest.py
import os, subprocess, tempfile
D = os.path.dirname(os.path.abspath(__file__))
C = r'''
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include "%s/araba.h"
#include <math.h>
#define TEST
static float turn(float y, float x) { return atan2f(y, x); }
static float root(float v) { return sqrtf(v); }
#include "%s/araba.c"
static uint8_t *G; static uint64_t B; static Mail *M; static int bad, all;
static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %%s\n", n); } }
static uint8_t cars[700][256] __attribute__((aligned(16))), ped[256], info[2][256]; static uint32_t flags[700], CLOCK; static uint64_t pool[5];
static int games, req, rel, made_at = 3, polls, refuse, del, maxs = 5, stars, cap, ign[3], nev[3], whom = 1, forget, clr, ra, rb, dead; static float want[4], head; static uint64_t K = 0x1122334455667788ull;
static void slot(int i, uint64_t key, float x, float y) { int16_t s[2] = {(int16_t)(x / 32), (int16_t)(y / 32)}; float p[3] = {x - 32.f * s[0], y - 32.f * s[1], 3}; memset(cars[i], 0, 256); int k = key == K; *(uint64_t *)(info[k] + 0x60) = key; *(void **)(cars[i] + 0x20) = info[k]; cars[i][0x30] = 2; memcpy(cars[i] + 0x70, p, 12); memcpy(cars[i] + 0x7C, s, 4); flags[i] = 0x1FFFF; }
static void f_game(uint64_t a, uint64_t b) { ok(a == 0x77 && b == 0x55, "oyunun islevi ayni degerlerle"); games++; }
static void f_req(Ctx *c) { ok(c->args[0] == K, "model istegi"); req++; } static void f_rel(Ctx *c) { ok(c->args[0] == K, "model birakma"); rel++; }
static int f_create(uint8_t *q, void *r, int *st) {
    (void)r; ok(((uintptr_t)__builtin_frame_address(0) & 15) == 0, "yigin hizasi"); memcpy(want, q + 0x20, 12); memcpy(&head, q + 0x30, 4); ok(*(uint64_t *)q == K && q[0x3A] == 1 && q[0x45] == 1, "istek");
    if (refuse) { *st = 3; return -1; } if (++polls < made_at) { *st = 1; return -1; } slot(9, 5, want[0], want[1]); slot(10, K, want[0], want[1]); *st = 5; return 0; }
static uint64_t f_ent(uint64_t *h) { return dead ? 0 : h[1] == 0xCA ? (uint64_t)cars[h[0]] : h[1] == 0xBB ? (uint64_t)ped : 0; }
static void f_hand(uint64_t e, uint64_t *h, int k) { ok(k == 2, "tutamac"); h[0] = (e - (uint64_t)cars) / 256; h[1] = 0xCA; } static void f_del(uint64_t e) { del = (int)((e - (uint64_t)cars) / 256); }
static void f_who(Ctx *c) { ((uint64_t *)c->result)[0] = whom; ((uint64_t *)c->result)[1] = 0xBB; } static int W(Ctx *c) { ok(c->args[1] == 0xBB && c->args[0] < 3, "kisi"); return (int)c->args[0]; }
static void f_max(Ctx *c) { *(int32_t *)c->result = maxs; } static void f_smax(Ctx *c) { maxs = (int)c->args[0]; } static void f_cap(Ctx *c) { cap = (int)c->args[0]; }
static void f_st(Ctx *c) { W(c); *(int32_t *)c->result = stars; } static void f_sst(Ctx *c) { W(c); stars = (int)c->args[2]; }
static void f_ign(Ctx *c) { ok(c->n == 3, "sayi"); ign[W(c)] = (int)c->args[2]; } static void f_nev(Ctx *c) { nev[W(c)] = (int)c->args[2]; }
static void f_for(Ctx *c) { ok(c->n == 5 && c->args[2] == 0x11CA4541, "unut"); forget++; } static void f_clr(Ctx *c) { W(c); clr++; } static void f_ra(Ctx *c) { W(c); ra++; } static void f_rb(Ctx *c) { W(c); rb++; }
static int incar_, hl[8], ty[8], sh[8], br[8], rep, broken, incurable, has[4096], give, amm, lk, put_n, settle, scene_end, gr = 1, sceneok = 1, rdy, road_, coll; static float putp[3], puth, eng = 1.f, probez;
static int C(Ctx *c) { ok(c->args[1] == 0xCA && c->args[0] < 8, "araba tutamaci"); return (int)c->args[0]; }
static void f_in(Ctx *c) { ok(c->n == 3, "icinde"); ((uint64_t *)c->result)[0] = incar_ > 0 ? incar_ : 0; ((uint64_t *)c->result)[1] = incar_ > 0 ? 0xCA : 0; }
static void f_hl(Ctx *c) { hl[C(c)] = (int)c->args[2]; } static void f_ty(Ctx *c) { ty[C(c)] = (int)c->args[2]; } static void f_sh(Ctx *c) { sh[C(c)] = (int)c->args[2]; } static void f_br(Ctx *c) { br[C(c)] = (int)c->args[2]; }
static void f_rep(Ctx *c) { C(c); rep++; if (!incurable) { eng = 1.f; broken = 0; } } static void f_eng(Ctx *c) { *(float *)c->result = eng; } static void f_one(Ctx *c) { *(float *)c->result = 1000.f; } static void f_bu(Ctx *c) { ok(c->n == 4 && c->args[2] < 8, "lastik"); *(int *)c->result = broken && c->args[2] == 2; }
static int hx(uint64_t v) { for (unsigned i = 0; i < GUNS; i++) if (GUN[i] == v) return (int)i; ok(0, "bilinmeyen silah"); return 4000; } static void f_has(Ctx *c) { ok(c->n == 5, "var mi"); *(int *)c->result = has[hx(c->args[2])]; } static void f_kind(Ctx *c) { *(uint32_t *)c->result = 0xA0; } static void f_mx(Ctx *c) { ok(c->n == 4 && c->args[3], "en cok"); *(int32_t *)c->args[2] = 300; } static void f_sa(Ctx *c) { ok(c->args[2] == 0xA0 && c->args[3] == 300, "doldurma"); amm++; }
static uint8_t body_[0x20], bag_[0x400]; static uint64_t f_pd(uint32_t id) { *(void **)(body_ + 0x18) = bag_; return (uint64_t)body_; } static int32_t f_bc(uint64_t b, uint32_t k) { ok(b == (uint64_t)bag_ + 0x190 && k == 0xA0, "canta"); return 200; }
static void f_lk(uint64_t a) { ok(a == B + AR_LOCKED, "kilit"); lk++; } static void f_ul(uint64_t a) { lk--; } static void f_ba(void *o, uint64_t b, uint8_t *it, void *e) { ok(lk == 1 && b == (uint64_t)bag_ + 0x190 && !((uintptr_t)it & 15), "ekleme"); uint32_t h; int32_t n; memcpy(&h, it + 0x64, 4); memcpy(&n, it + 0x74, 4); ok(n == (give < 4 ? 5 : 100), "mermi sayisi"); has[hx(h)] = 1; give++; }
static void f_put(Ctx *c) { ok(c->n == 8 && c->args[1] == (incar_ && !(M->exact & TP_ALONE) ? 0xCA : 0xBB), "tasinan"); memcpy(putp, c->args + 2, 12); memcpy(&puth, c->args + 4, 4); put_n++; } static void f_coll(Ctx *c) { coll++; } static void f_no(Ctx *c) { } static void f_rdy(Ctx *c) { *(int *)c->result = rdy; } static void f_set(Ctx *c) { ok(c->args[1] == 0xCA, "oturt"); settle++; } static void f_se(Ctx *c) { scene_end++; }
static void f_gr(Ctx *c) { float p[3]; memcpy(p, c->args, 12); probez = p[2]; ok(c->n == 4 && c->args[2] == 1, "zemin"); if (gr) *(float *)c->args[3] = 12; *(int *)c->result = gr; }
static void f_road(Ctx *c) { float n[3] = {101, 202, 12}, h = 90; ok(c->n == 7 && c->args[4] == 1, "yol"); memcpy((void *)c->args[2], n, 12); memcpy((void *)c->args[3], &h, 4); *(int *)c->result = 1; road_++; } static void f_sc(Ctx *c) { *(int *)c->result = 7; } static void f_so(Ctx *c) { ok(c->args[0] == 7, "sahne"); *(int *)c->result = sceneok; }
static int knock[3], proof[3] = {0, 5, 6}, hurtable[3] = {1, 1, 1}, wall, seatn = 4, seated; static uint8_t lay[0x700], laye[0x900]; static uint32_t seats[700][20];
static void f_kn(Ctx *c) { knock[W(c)] = (int)c->args[2]; } static void f_pr(Ctx *c) { *(int *)c->result = proof[W(c)]; } static void f_sp(Ctx *c) { proof[W(c)] = (int)c->args[2]; ok(!c->args[3], "son deger"); } static void f_hu(Ctx *c) { hurtable[W(c)] = (int)c->args[2]; }
static void f_ray(Ctx *c) { float p[8]; memcpy(p, c->args, 32); ok(c->n == 8 && c->args[4] == 19 && c->args[6] == (incar_ ? 0xCA : 0xBB) && p[2] == p[6], "isin"); *(int *)c->result = 55; } static void f_rr(Ctx *c) { float h[3] = {-316, 645 + 11, 3}; ok(c->n == 6 && c->args[0] == 55, "isin sonucu"); if (wall) { *(int *)c->args[1] = 1; memcpy((void *)c->args[2], h, 12); } *(int *)c->result = 2; }
static uint64_t f_seats(uint32_t id) { return (uint64_t)seats[id - 1000]; } static uint64_t f_lay(uint32_t id) { *(void **)(lay + 0x668) = laye; laye[0x83D] = id == 1011 ? 0 : seatn; return (uint64_t)lay; }
static void f_into(Ctx *c) { ok(c->n == 5 && c->args[1] == 0xBB && c->args[3] == 0xCA, "bindirme"); if (++seated > 2) seats[c->args[2]][0x88 / 4 + (int)c->args[4]] = 42; }
static void go(float x, float y, float z, int exact) { M->to[0] = x; M->to[1] = y; M->to[2] = z; M->exact = exact; M->face = 1e9f; put_n = settle = scene_end = road_ = 0; M->go = TP_ASKED; }
static void hook(uint64_t at, void *f) { uint32_t s[4] = {0x58000050u, 0xD61F0200u}; memcpy(s + 2, &f, 8); mprotect(G + (at & ~0x3FFFull), 0x8000, PROT_READ | PROT_WRITE); memcpy(G + at, s, 16); if (mprotect(G + (at & ~0x3FFFull), 0x8000, PROT_READ | PROT_EXEC)) { puts("izin yok"); _exit(2); } __builtin___clear_cache((char *)G + at, (char *)G + at + 16); }
static void frame(int n) { while (n--) { CLOCK += 16; *(uint32_t *)(G + AR_CLOCK) = CLOCK; for (int i = 0; i < 3; i++) { araba_step(M); ((void (*)(uint64_t, uint64_t))M->go_on)(0x77, 0x55); } } }
static void ask(void) { polls = 0; req = rel = 0; M->key = K; M->dist = 6; M->state = AR_ASKED; }
int main(void) {
    G = mmap(0, 0xE800000, 3, MAP_ANON | MAP_PRIVATE, -1, 0); if (G == MAP_FAILED) { puts("bellek yok"); return 2; } B = (uint64_t)G;
    M = (Mail *)(G + AR_ROOM + AR_MAIL); M->go_on = B + AR_ORIG; M->base = B;
    hook(AR_ORIG, f_game); hook(AR_REQUEST, f_req); hook(AR_RELEASE, f_rel); hook(AR_CREATE, f_create); hook(AR_ENTITY, f_ent); hook(AR_HANDLE, f_hand); hook(AR_DELETE, f_del); hook(AR_WHO, f_who); hook(AR_MAX, f_max); hook(AR_SETMAX, f_smax);
    hook(AR_CAP, f_cap); hook(AR_STARS, f_st); hook(AR_SETSTARS, f_sst); hook(AR_IGNORE, f_ign); hook(AR_NEVER, f_nev); hook(AR_FORGET, f_for); hook(AR_CLEAR, f_clr); hook(AR_RESETA, f_ra); hook(AR_RESETB, f_rb);
    hook(AR_INCAR, f_in); hook(AR_HURTLESS, f_hl); hook(AR_TYRES, f_ty); hook(AR_SHOW, f_sh); hook(AR_BREAK, f_br); hook(AR_REPAIR, f_rep); hook(AR_ENGINE, f_eng); hook(AR_SHELL, f_one); hook(AR_TANK, f_one); hook(AR_BURST, f_bu); hook(AR_HASGUN, f_has); hook(AR_AMMOKIND, f_kind); hook(AR_MAXAMMO, f_mx); hook(AR_SETAMMO, f_sa);
    hook(AR_PEDDATA, f_pd); hook(AR_BAGCOUNT, f_bc); hook(AR_BAGADD, f_ba); hook(AR_LOCK, f_lk); hook(AR_UNLOCK, f_ul); hook(AR_PUT, f_put); hook(AR_COLL, f_coll); hook(AR_STREAM, f_no); hook(AR_READY, f_rdy); hook(AR_SETTLE, f_set); hook(AR_SCENEEND, f_se); hook(AR_GROUND, f_gr); hook(AR_ROAD, f_road); hook(AR_SCENE, f_sc); hook(AR_SCENELOAD, f_no); hook(AR_SCENEOK, f_so);
    hook(AR_KNOCKED, f_kn); hook(AR_PROOFS, f_pr); hook(AR_SETPROOFS, f_sp); hook(AR_HURTABLE, f_hu); hook(AR_RAY, f_ray); hook(AR_RAYRES, f_rr); hook(AR_SEATS, f_seats); hook(AR_LAYOUT, f_lay); hook(AR_SEATED, f_into);
    pool[0] = (uint64_t)cars; ((uint32_t *)pool)[2] = 256; ((uint32_t *)pool)[3] = 700; pool[4] = (uint64_t)flags; *(void **)(G + AR_POOL) = pool; *(void **)(G + AR_PED) = ped;
    { float f[3] = {0, 1, 0}, p[3] = {4, 5, 3}; int16_t s[2] = {-10, 20}; memcpy(ped + 0x50, f, 12); memcpy(ped + 0x70, p, 12); memcpy(ped + 0x7C, s, 4); }
    slot(3, K, -316, 651); /* AR_x are places of the PS5's code: here each is a jump to a function above */ /* one of the same model stands there already */
    frame(5); ok(games == 15 && !req && maxs == 5, "bostayken yalniz oyunun isi");
    ask(); frame(20); ok(M->state == AR_DONE && req == 1 && rel == 1, "araba gelir"); ok(M->got[0] == 10 && M->car == (uint64_t)cars[10], "dogru araba"); ok(want[0] == -316 && want[1] == 651 && want[2] > 2.09f && want[2] < 2.11f && head == 0, "yer ve yon");
    M->old[0] = 10; M->old[1] = 0xCA; flags[10] = flags[9] = 0; slot(10, K, 0, 0); slot(9, 5, 0, 0); del = -1; flags[9] = 0; { float f[3] = {1, 0, 0}; memcpy(ped + 0x50, f, 12); } ask(); frame(1); ok(del == 10, "onceki gider"); flags[10] = 0; frame(20); ok(M->state == AR_DONE && want[0] == -310 && want[1] == 645 && head < -1.57f && head > -1.58f, "yana bakarken");
    *(void **)(G + AR_MYCAR) = cars[10]; del = -1; made_at = 1; ask(); frame(1); ok(del == -1, "icindeki silinmez"); frame(600); ok(M->state == AR_NOTSEEN && rel == 1, "gorunmezse biter");
    made_at = 1 << 30; ask(); frame(700); ok(M->state == AR_REFUSED && rel == 1, "yuklenmezse biter"); refuse = 1; ask(); frame(3); ok(M->state == AR_REFUSED && rel == 1, "olmaz denirse biter"); M->state = 0;
    stars = 4; M->want = 1; frame(2); ok(!stars && !maxs && ign[1] && nev[1] && M->on == 1 && M->max == 5, "aranma kapanir"); stars = 2; maxs = 5; frame(1); ok(!stars && !maxs, "geri gelirse yine"); ign[1] = 0; frame(40); ok(ign[1], "yarim saniyede bir yine");
    whom = 2; frame(2); ok(!ign[1] && !nev[1] && ign[2] && nev[2], "oteki karaktere gecince"); { int g = games; dead = 1; frame(2); ok(games == g + 6, "karakter yokken"); dead = 0; }
    M->want = 0; frame(1); ok(maxs == 5 && M->on == 2, "sinir geri"); ign[2] = 1; frame(40); ok(!ign[2] && !nev[2] && !M->on, "kapaninca iz kalmaz"); { int a = ra; stars = 3; frame(40); ok(stars == 3 && ra == a, "kapaliyken dokunmaz"); }
    M->clear++; frame(3); ok(!stars && forget == 1 && clr == 1 && rb == 1 && M->cleared == M->clear, "bir kere silme"); maxs = 6; M->want = 1; frame(2); M->want = 0; frame(2); ok(maxs == 6 && cap == 20000, "alti yildiz siniri");
    whom = 1; for (int i = 1; i < 6; i++) { slot(i, 5, 0, 0); ty[i] = sh[i] = br[i] = 1; } incar_ = 2; eng = .5f; rep = 0; M->want = AR_CARE; frame(2); ok(hl[2] && !ty[2] && !sh[2] && !br[2] && rep == 1 && eng == 1.f, "araba korunur ve onarilir"); broken = 1; frame(40); ok(rep == 2 && !broken, "patlak lastik");
    incar_ = 0; frame(40); ok(hl[2], "inince de korunur"); incar_ = 3; frame(2); ok(!hl[2] && ty[2] && sh[2] && br[2] && hl[3], "yeni araba"); incurable = 1; eng = .5f; rep = 0; frame(400); ok(rep == 4, "onarilamayan surekli denenmez"); incurable = 0; eng = 1.f;
    M->want = 0; frame(2); ok(!hl[3] && ty[3] && sh[3] && br[3] && !M->con, "kapaninca eski hali"); rep = 0; M->repair++; frame(3); ok(rep == 1 && M->repaired == M->repair, "onar dugmesi"); ok(maxs == 6 && !M->on, "polis karismaz");
    M->guns = 1; frame(1200); ok(M->guns == 10 && give == GUNS && M->given == GUNS && amm == GUNS && !lk, "butun silahlar"); if (M->given != GUNS) printf("%%u %%d %%d %%u\n", M->guns, give, amm, M->gun); amm = 0; M->guns = 1; frame(1200); ok(M->guns == 10 && give == GUNS && !M->given && amm == GUNS, "ikinci kez yalniz mermi");
    incar_ = 0; M->ped[0] = 0; go(500, 600, 0, 0); frame(5); ok(M->go == TP_THERE && putp[0] == 500 && putp[1] == 600 && putp[2] == 13 && !road_ && !settle && scene_end == 1 && puth == 1e9f && probez == 1000, "yaya, isarete");
    incar_ = 3; go(500, 600, 0, 0); frame(6); ok(M->go == TP_THERE && road_ == 1 && putp[0] == 101 && putp[1] == 202 && settle == 1 && puth > 1.57f && puth < 1.58f, "arabayla yola"); go(500, 600, 20, 1); frame(5); ok(M->go == TP_THERE && !road_ && putp[0] == 500 && probez == 22, "kayitli yere tam");
    gr = 0; rdy = 0; go(500, 600, 0, 0); frame(3); ok(M->go == TP_GROUND && putp[2] == 40, "zemin beklenir"); gr = 1; frame(6); ok(M->go == TP_THERE, "zemin gelince"); gr = 0; rdy = 1; go(500, 600, 0, 0); frame(40); ok(M->go == TP_BACK && putp[0] == 0 && putp[2] == 3, "zemin yoksa geri"); go(500, 600, 20, 1); frame(40); ok(M->go == TP_THERE && putp[2] == 20, "yuksekligi bilinen yere yine konur"); rdy = 0; go(500, 600, 0, 0); frame(950); ok(M->go == TP_BACK, "hic yuklenmezse geri");
    gr = 1; sceneok = 0; go(500, 600, 0, 0); frame(100); ok(M->go == TP_SEEN, "goruntu beklenir"); frame(80); ok(M->go == TP_THERE, "ama sonsuza kadar degil"); sceneok = 1; dead = 1; go(500, 600, 0, 0); frame(2); ok(M->go == TP_NOBODY, "karakter yok"); dead = 0;
    go(500, 600, 20, TP_PLACE); M->face = 2.f; incar_ = 0; frame(5); ok(M->go == TP_THERE && putp[0] == 500 && puth == 2.f && probez == 22 && !road_, "yere, yonuyle"); incar_ = 3; go(500, 600, 20, TP_PLACE); frame(6); ok(M->go == TP_THERE && road_ == 1 && putp[0] == 101, "yere, arabayla yola"); gr = 0; rdy = 1; go(500, 600, 20, TP_PLACE); frame(40); ok(M->go == TP_BACK && probez == 1000, "yer yoksa geri"); gr = 1; rdy = 0;
    incar_ = 0; { float f[3] = {0, .5f, .1f}; memcpy(ped + 0x50, f, 12); } go(0, 0, 0, TP_AHEAD); frame(5); ok(M->go == TP_THERE && fabsf(putp[1] - 670) < .01f && putp[0] == -316, "25 m ileri"); wall = 1; go(0, 0, 0, TP_AHEAD); frame(5); ok(fabsf(putp[1] - 655) < .01f, "duvarin onune"); { float f[3] = {0, 0, 1}; memcpy(ped + 0x50, f, 12); } go(0, 0, 0, TP_AHEAD); frame(2); ok(M->go == TP_BACK && !put_n, "yonu yoksa yerinde"); { float f[3] = {0, 1, 0}; memcpy(ped + 0x50, f, 12); }
    whom = 1; proof[1] = 5; proof[2] = 6; M->want = AR_GOD; frame(2); ok(knock[1] && proof[1] == 0xFF && !hurtable[1] && M->safe == 1, "karakter korunur"); hurtable[1] = 1; frame(30); ok(!hurtable[1], "yenilenir"); whom = 2; frame(2); ok(!knock[1] && proof[1] == 5 && hurtable[1] && proof[2] == 0xFF && !hurtable[2], "karakter degisince"); M->want = 0; frame(1); hurtable[2] = 0; frame(40); ok(proof[2] == 6 && hurtable[2] && !knock[2] && !M->safe, "kapaninca eski hali"); { proof[2] = 9; frame(40); ok(proof[2] == 9, "kapaliyken dokunmaz"); }
    memset(flags, 0, sizeof flags); for (int i = 0; i < 700; i++) for (int k = 0; k < 20; k++) seats[i][k] = 0x1FFFF; *(uint32_t *)(ped + 0x9C) = 42; for (int i = 10; i < 15; i++) { slot(i, 5, -316 + (i - 9) * 5, 645); *(uint32_t *)(cars[i] + 0x9C) = 1000 + i; } *(void **)(G + AR_MYCAR) = cars[10]; seats[12][0x84 / 4] = 7;
    M->passenger = 0; M->ride = 1; frame(6); ok(M->ride == 10 && M->rcar[0] == 13 && M->seat == -1, "en yakin bos arac"); seated = 0; seats[12][0x88 / 4] = 8; M->passenger = 1; M->ride = 1; frame(6); ok(M->ride == 10 && M->rcar[0] == 12 && M->seat == 1, "yolcu"); seated = -1000; M->ride = 1; frame(200); ok(M->ride == 11, "binilemezse biter"); memset(flags, 0, sizeof flags); M->ride = 1; frame(2); ok(M->ride == 11, "arac yok");
    whom = 1; *(void **)(G + AR_MYCAR) = 0; incar_ = 3; road_ = 0; go(500, 600, 20, TP_PLACE | TP_ALONE); frame(6); ok(M->go == TP_THERE && !road_ && putp[0] == 500, "yalniz kendisi"); incar_ = 0;
    printf("%%d deneme, %%d hata\n", all, bad); return !!bad; }
''' % (D, D)
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-O1', '-w', '-o', t + '/t', t + '/t.c'], check=True); raise SystemExit(subprocess.run([t + '/t']).returncode)
