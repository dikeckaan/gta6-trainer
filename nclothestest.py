#!/usr/bin/env python3
# Kiyafetsiz (kisi.c, KI_NAKED) in a made-up game: Malice's appearance request calls, in order, on fake request slots.
# python3 -I nclothestest.py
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
#include "@@D@@/kisi.c"
static uint8_t *G; static uint64_t B; static Kisi *M; static Kisi KM; static int bad, all; static uint32_t CLOCK;
static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %s\n", n); } }

/* the ped, its pool and its archetype */
static uint8_t peds[8][0x100] __attribute__((aligned(16)));
static uint8_t poolm[0x40] __attribute__((aligned(16))), arch[0x240] __attribute__((aligned(16)));
static uint32_t refs[8];
static int vt_ok = 1, vt_hash;
static int vt_test(uint64_t ped, uint32_t hash) { vt_hash = (int)hash; (void)ped; return vt_ok; }
static void *vtable[3];

/* logs of what the game functions were called with */
static unsigned allocs, frees, applies, fills, sets, asset_lookups, asset_reqs, hash_lookups, busy_calls;
static uint32_t alloc_h[8], free_h[8], fill_h[8]; static int fill_mode[8]; static uint64_t fill_ped[8];
static uint32_t apply_h[8], apply_logic[8];
static uint32_t set_h[32], set_item[32], set_var[32];
static uint32_t apply_block[8][3]; static int apply_ctx_ok[8], apply_cb_ok[8];
static int alloc_ret_ffff, fail_fill_mode = -1, fail_fill_cnt, busy_slot, mandy_ready = 1, mandy_lookup_ok;
static uint8_t *mandy_entry;
static uint64_t lock_seq[128], unlock_seq[128]; static unsigned nlock, nunlock;

#define K_TOK 0x999900000001ull
static void m_lock(uint64_t obj) { if (nlock < 128) lock_seq[nlock++] = obj; }
static void m_unlock(uint64_t obj) { if (nunlock < 128) unlock_seq[nunlock++] = obj; }
static int slot_i(uint32_t h) { return (int)(uint16_t)h; }
static uint8_t *slot_p(int i) { return G + NC_SLOTS + (size_t)i * 0x80; }
static int slot_free(int i) { uint8_t *s = slot_p(i); return !s[0x7A]; }
static uint64_t TARGET;

static void m_alloc(uint32_t *handle, uint8_t *shared, int kind) {
    allocs++;
    if (kind != 2) { bad++; printf("KALDI: alloc kind\n"); }
    if (alloc_ret_ffff) { *handle = 0xFFFF; return; }
    int i, n = *(uint32_t *)(G + NC_COUNT);
    for (i = 4; i < n && !slot_free(i); i++) { }
    if (i >= n) { *handle = 0xFFFF; return; }
    uint8_t *s = slot_p(i);
    memset(s, 0, 0x80);
    *(uint16_t *)(s + 0x78) = (uint16_t)(0x10 + i);
    s[0x7A] = 1;
    if (busy_slot) { *(uint64_t *)(s + 0) = K_TOK; *(uint32_t *)(s + 8) = 3; }
    *shared = 0;
    *handle = ((uint32_t)(0x10 + i) << 16) | (uint32_t)i;
    if (allocs <= 8) alloc_h[allocs - 1] = *handle;
}
static void m_free(uint32_t handle) {
    if (frees < 8) free_h[frees] = handle;
    frees++;
    int i = slot_i(handle);
    if (i >= 4 && i < (int)*(uint32_t *)(G + NC_COUNT)) slot_p(i)[0x7A] = 0;
}
static int m_fill(uint64_t ped, uint32_t handle, int mode) {
    int n = (int)fills;
    if (n < 8) { fill_h[n] = handle; fill_mode[n] = mode; fill_ped[n] = ped; }
    fills++;
    if (mode == fail_fill_mode && ++fail_fill_cnt >= 1) return 0;
    return 1;
}
static int m_set(uint32_t *pair, uint32_t handle, int a, int b) {
    (void)a; (void)b;
    if (sets < 32) { set_h[sets] = handle; set_item[sets] = pair[0]; set_var[sets] = pair[1]; }
    sets++;
    return 1;
}
static int m_apply(uint32_t handle, int mode, NcClosure on_load, NcClosure on_done) {
    int n = (int)applies;
    if (n < 8) {
        apply_h[n] = handle; apply_logic[n] = (uint32_t)mode;
        apply_cb_ok[n] = on_load.invoke == B + NC_CB_PED && on_load.copy == B + NC_CB_COPY8 && on_load.destroy == B + NC_CB_NOOP &&
                         on_done.invoke == B + NC_CB_COMMIT && on_done.copy == B + NC_CB_COPY4 && on_done.destroy == B + NC_CB_NOOP;
        const uint32_t *blk = (const uint32_t *)on_load.context;
        apply_ctx_ok[n] = blk && (const uint32_t *)on_done.context == blk + 2 && blk[2] == handle;
        if (blk) { apply_block[n][0] = blk[0]; apply_block[n][1] = blk[1]; apply_block[n][2] = blk[2]; }
    }
    applies++;
    return 1;
}
static int m_busy(uint64_t tok, uint32_t type) { busy_calls++; return tok == K_TOK && type == 3; }
static uint64_t m_asset_lookup(uint64_t asset, uint32_t *sid, uint32_t owner) {
    (void)owner; asset_lookups++;
    if (asset != NC_MANDY_ID) { bad++; printf("KALDI: asset id\n"); }
    *sid = 77; return 0x1234;
}
static void m_asset_req(const void *sa, const uint32_t *sid, const void *sb, uint32_t hash, uint32_t type, uint32_t f6, uint32_t f7, void *res) {
    (void)sa; (void)sb; (void)res;
    asset_reqs++;
    if (*sid != 77 || hash != NC_MANDY_STREAM || type != 6 || f6 != 1 || f7 != 1) { bad++; printf("KALDI: asset req\n"); }
}
static uint8_t *m_hash_lookup(uint64_t table, uint32_t hash) {
    hash_lookups++;
    mandy_lookup_ok = table == 0xABCD && hash == NC_MANDY_OUTFIT_HASH;
    return mandy_entry;
}

/* the script native hooks kisi_step asks through (Ctx calls) */
static void m_who(Ctx *c) { uint64_t *r = c->result; r[0] = 1; r[1] = 0xBB; }
static uint64_t m_entity(uint64_t *h) { return h[0] == 1 ? (uint64_t)peds[5] : 0; }
static void hook(uint64_t at, void *f) {
    uint32_t s[4] = {0x58000050u, 0xD61F0200u}; memcpy(s + 2, &f, 8);
    mprotect(G + (at & ~0x3FFFull), 0x4000, PROT_READ | PROT_WRITE);
    memcpy(G + at, s, 16);
    if (mprotect(G + (at & ~0x3FFFull), 0x4000, PROT_READ | PROT_EXEC)) { puts("izin yok"); _exit(2); }
    __builtin___clear_cache((char *)G + at, (char *)G + at + 16);
}
static void reset(void) {
    memset(peds, 0, sizeof peds); memset(arch, 0, sizeof arch); memset(refs, 0, sizeof refs);
    *(uint64_t *)(peds[5]) = (uint64_t)vtable; *(uint64_t *)(peds[5] + 0x20) = (uint64_t)arch;
    *(uint64_t *)(peds[6]) = (uint64_t)vtable;
    memset(poolm, 0, sizeof poolm);
    *(uint64_t *)(poolm + 0) = (uint64_t)peds[0]; *(uint32_t *)(poolm + 8) = 0x100; *(uint64_t *)(poolm + 0x20) = (uint64_t)refs;
    refs[5] = 0xDEAD0000u; refs[6] = 0x22340000u;
    *(uint64_t *)(G + AR_PED) = (uint64_t)peds[5];
    *(uint64_t *)(G + NC_PED_POOL) = (uint64_t)poolm;
    *(uint32_t *)(G + NC_COUNT) = 192;
    memset(G + NC_SLOTS, 0, 192 * 0x80);
    vt_ok = 1; vt_hash = 0; allocs = frees = applies = fills = sets = asset_lookups = asset_reqs = hash_lookups = busy_calls = 0;
    nlock = nunlock = 0; alloc_ret_ffff = 0; fail_fill_mode = -1; fail_fill_cnt = 0; busy_slot = 0; mandy_ready = 1; mandy_lookup_ok = 0;
    memset(apply_block, 0, sizeof apply_block);
    memset(M, 0, sizeof *M); M->base = B; TARGET = (uint64_t)peds[5];
}
static void go(int want) { M->mode = KI_NAKED; M->key = (uint64_t)want; M->state = KI_ASKED; M->busy = 0; M->last = 0; M->target = TARGET; }
static void frame(void) { CLOCK += 16; *(uint32_t *)(G + AR_CLOCK) = CLOCK; kisi_step(M); kisi_step(M); }
static int locks_ok(void) { return nlock == nunlock && nlock >= 1 && lock_seq[0] == B + AR_LOCKED && unlock_seq[nunlock - 1] == B + AR_LOCKED; }
static int parked(int idx, uint32_t tag) { uint8_t *s = slot_p(idx); return s[0x7A] == 1 && !s[0x7D] && s[0x60] == (uint8_t)tag; }
static int no_parked(void) { for (int i = 0; i < 192; i++) { uint8_t *s = slot_p(i); if (s[0x7A] == 1 && !s[0x7D] && (s[0x60] & 0x80)) return 0; } return 1; }

int main(void) {
    G = mmap(0, 0xE800000, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0); B = (uint64_t)G; M = &KM;
    vtable[2] = (void *)vt_test;
    hook(AR_LOCK, m_lock); hook(AR_UNLOCK, m_unlock); hook(AR_WHO, m_who); hook(AR_ENTITY, m_entity);
    hook(NC_ALLOC, m_alloc); hook(NC_FREE, m_free); hook(NC_FILL, m_fill); hook(NC_SET_ITEM, m_set); hook(NC_APPLY, m_apply);
    hook(NC_REQUEST_BUSY, m_busy); hook(NC_ASSET_LOOKUP, m_asset_lookup); hook(NC_ASSET_REQUEST, m_asset_req); hook(NC_HASH_LOOKUP, m_hash_lookup);
    static uint8_t ent[0x40]; mandy_entry = ent; *(uint64_t *)(G + NC_MANDY_OUTFIT) = 0xABCD;

    /* ---- Jason or Lucia (not Mandy): on, parked, off ---- */
    reset(); go(1); frame();
    ok(M->state == KI_DONE, "ac: bitti"); ok(allocs == 2 && fills == 2 && applies == 1 && sets == 0, "ac: iki istek, bir uygulama");
    ok(fill_mode[0] == 2 && fill_h[0] == alloc_h[0] && fill_ped[0] == (uint64_t)peds[5], "ac: once ne varsa yedek (mod 2)"); ok(fill_mode[1] == 0 && fill_h[1] == alloc_h[1] && fill_ped[1] == (uint64_t)peds[5], "ac: sonra yalniz beden (mod 0)");
    ok(apply_h[0] == alloc_h[1] && apply_logic[0] == 1 && apply_ctx_ok[0] && apply_cb_ok[0], "ac: beden istegi uygulanir, geri cagrimlar dogru");
    ok(apply_block[0][0] == (0xDEAC0005u), "ac: ped tutamaci havuzdan"); ok(apply_block[0][1] == alloc_h[1] && apply_block[0][2] == alloc_h[1], "ac: geri cagrim baglami");
    { int b = slot_i(alloc_h[0]); ok(parked(b, 0x85), "ac: yedek yuva 0x80|ped ile isaretli"); ok(*(uint16_t *)(slot_p(b) + 0x78) == (uint16_t)(alloc_h[0] >> 16) && slot_p(b)[0x7B] == 1 && !slot_p(b)[0x7D], "ac: yuva surumu, sahiplenme"); }
    ok(locks_ok() && lock_seq[1] == B + NC_APPEARANCE_LOCK, "ac: kilitler esli, once oyun kilitleri"); ok(vt_hash == (int)NC_CPED_HASH, "ac: CPed denetimi");

    go(1); frame(); ok(M->state == KI_DONE && allocs == 2 && applies == 1 && frees == 0, "ac tekrar: yeni istek yok");

    go(0); frame(); ok(M->state == KI_DONE && applies == 2 && apply_h[1] == alloc_h[0] && apply_logic[1] == 1 && apply_ctx_ok[1], "kapat: yedek geri uygulanir");
    ok(apply_block[1][1] == alloc_h[0] && apply_block[1][2] == alloc_h[0] && slot_p(slot_i(alloc_h[0]))[0x60] == 2 && no_parked(), "kapat: isaret kalkar");

    go(0); frame(); ok(M->state == KI_DONE && applies == 2 && frees == 0, "zaten kapali: bos is");

    /* ---- two characters, each with his own parked request ---- */
    reset(); go(1); frame(); ok(parked(slot_i(alloc_h[0]), 0x85), "jason soyundu");
    TARGET = (uint64_t)peds[6]; go(1); frame();
    ok(M->state == KI_DONE && allocs == 4 && applies == 2 && frees == 0 && apply_h[1] == alloc_h[3], "lucia da soyunur, jason'un yedegi durur");
    ok(apply_block[1][0] == 0x22340006u && fill_ped[2] == (uint64_t)peds[6] && fill_ped[3] == (uint64_t)peds[6], "lucia'nin ped'i ve tutamaci");
    ok(parked(slot_i(alloc_h[0]), 0x85) && parked(slot_i(alloc_h[2]), 0x86), "iki yedek, iki etiket");
    TARGET = (uint64_t)peds[5]; go(1); frame(); ok(M->state == KI_DONE && allocs == 4 && applies == 2, "jason tekrar: bos is");
    go(0); frame(); ok(M->state == KI_DONE && applies == 3 && apply_h[2] == alloc_h[0] && parked(slot_i(alloc_h[2]), 0x86), "jason giyinir, lucia soyunmus kalir");
    ok(!parked(slot_i(alloc_h[0]), 0x85) && slot_p(slot_i(alloc_h[0]))[0x60] == 2, "jason'un isareti kalkar");
    TARGET = (uint64_t)peds[6]; go(0); frame(); ok(M->state == KI_DONE && applies == 4 && apply_h[3] == alloc_h[2] && no_parked(), "lucia da giyinir");
    /* a parked request of a ped we do not touch now stays untouched */
    reset(); { uint8_t *s = slot_p(9); *(uint16_t *)(s + 0x78) = 3; s[0x7A] = 1; s[0x60] = 0x86; }
    go(1); frame(); ok(M->state == KI_DONE && frees == 0 && allocs == 2 && applies == 1 && parked(slot_i(alloc_h[0]), 0x85) && slot_p(9)[0x60] == 0x86, "baska yedek silinmez, kendi yedegi acilir");
    go(0); frame(); ok(M->state == KI_DONE && applies == 2 && apply_h[1] == alloc_h[0] && slot_p(9)[0x60] == 0x86, "kapatmak baskasina dokunmaz");

    /* ---- failures ---- */
    reset(); vt_ok = 0; go(1); frame(); ok(M->state == KI_FAILED && allocs == 0 && applies == 0 && locks_ok(), "CPed degilse olmaz"); vt_ok = 1;
    reset(); *(uint64_t *)(G + AR_PED) = 0; ok(nc_naked(B, 0, 1) == KI_FAILED && allocs == 0, "ped yoksa olmaz"); *(uint64_t *)(G + AR_PED) = (uint64_t)peds[5];
    reset(); fail_fill_mode = 0; go(1); frame(); ok(M->state == KI_FAILED && applies == 0 && frees == 2 && free_h[0] == alloc_h[1] && free_h[1] == alloc_h[0] && no_parked(), "beden istegi yapilmazsa yedek de birakilir");
    reset(); fail_fill_mode = 2; go(1); frame(); ok(M->state == KI_FAILED && applies == 0 && allocs == 1 && frees == 1 && free_h[0] == alloc_h[0], "yedek yapilmazsa birakilir");
    reset(); busy_slot = 1; go(1); frame(); ok(M->state == KI_FAILED && applies == 0 && frees == 1 && allocs == 1 && busy_calls == 1 && no_parked(), "mesgul istek sahiplenilemez");

    /* ---- Mandy's model ---- */
    reset(); *(uint32_t *)(arch + 0x21C) = NC_MANDY_MODEL; *(uint32_t *)(ent + 0x3C) = 1;
    go(1); frame();
    ok(M->state == KI_DONE && asset_lookups == 1 && asset_reqs == 1 && hash_lookups == 1 && mandy_lookup_ok, "mandy: akis ve kiyafet tablosu");
    ok(allocs == 2 && fills == 2 && fill_mode[0] == 2 && fill_mode[1] == 0 && applies == 1 && apply_h[0] == alloc_h[1], "mandy: yedek ve beden istegi");
    ok(sets == 10 && set_h[0] == alloc_h[1] && set_item[0] == NC_BODY_ITEM && set_var[0] == 0, "mandy: beden parcasi");
    { int ok9 = 1; for (int i = 0; i < 9; i++) ok9 &= set_h[i + 1] == alloc_h[1] && set_item[i + 1] == NC_SLOT9[i] && set_var[i + 1] == NC_BASE_VARIANT; ok(ok9, "mandy: dokuz giysi yuvasi base"); }
    ok(parked(slot_i(alloc_h[0]), 0x85), "mandy: yedek isaretli");
    { unsigned f0 = frees, a0 = allocs, s0 = sets; uint32_t old = alloc_h[0];
      go(0); frame(); ok(M->state == KI_DONE && frees == f0 + 1 && free_h[frees - 1] == old, "mandy kapat: eski yedek birakilir");
      ok(allocs == a0 + 1 && apply_h[applies - 1] == alloc_h[a0] && fill_mode[fills - 1] == 0, "mandy kapat: kendi kiyafeti istegi");
      ok(sets == s0 + 1 && set_item[sets - 1] == NC_MANDY_OUTFIT_HASH && set_var[sets - 1] == 0 && set_h[sets - 1] == alloc_h[a0], "mandy kapat: 0x8241E9C0"); }
    reset(); *(uint32_t *)(arch + 0x21C) = NC_MANDY_MODEL; *(uint32_t *)(ent + 0x3C) = 0;
    go(1); frame(); ok(M->state == KI_FAILED && allocs == 0 && applies == 0 && asset_reqs == 1, "mandy hazir degilse olmaz");

    printf("%d deneme, %d hata\n", all, bad); return !!bad;
}
""".replace('@@D@@', D)
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C)
    subprocess.run(['/usr/bin/cc', '-O1', '-w', '-o', t + '/t', t + '/t.c'], check=True)
    raise SystemExit(subprocess.run([t + '/t']).returncode)
