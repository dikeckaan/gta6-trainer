/* Runs inside the game for the few seconds in which the player becomes somebody else: the game loads the model and its clothes, makes
 * that person and is told that the player is this one now. The real Jason or Lucia stays where he stood, nothing hurts him meanwhile,
 * and he is the one that is gone back to. Loaded as araba.c is, in its place, and only while araba.c is out. */
#include "kisi.h"
#define BIG __attribute__((noinline))
_Static_assert(sizeof(Kisi) <= AR_BOX && sizeof(Ctx) == 0x48, "sizes");
#ifndef TEST
__asm__(".section .head,\"awx\"\n.globl kisi_in\nkisi_in:\n push %rdi\n push %rsi\n sub $8, %rsp\n lea kisi_mail(%rip), %rdi\n call kisi_step\n"
        " add $8, %rsp\n pop %rsi\n pop %rdi\n jmp *kisi_mail(%rip)\n .balign 64\n.globl kisi_mail\n.hidden kisi_mail\nkisi_mail: .fill 512, 1, 0\n.text\n");
static float root(float v) { __asm__("sqrtss %0, %0" : "+x"(v)); return v; }
#endif
typedef struct { uint64_t lo; uint32_t hi; } Look;
typedef struct { uint8_t b[64]; } Blank;
static __attribute__((noinline)) void zero(void *p, unsigned n) { volatile unsigned char *b = p; while (n--) *b++ = 0; }
static void copy(void *to, const void *from, unsigned n) { volatile unsigned char *b = to; const unsigned char *a = from; while (n--) *b++ = *a++; }
static uint64_t u64(uint64_t a) { return *(volatile uint64_t *)a; }
static uint32_t u32(uint64_t a) { return *(volatile uint32_t *)a; }
static uint64_t bits(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static __attribute__((noinline)) uint64_t call(uint64_t fn, int n, uint64_t a, uint64_t b, uint64_t v, uint64_t *two) {
    uint64_t args[8], out[4]; Ctx c; zero(args, sizeof args); zero(out, sizeof out); zero(&c, sizeof c); args[0] = a; args[1] = b; args[2] = v;
    c.args = args; c.result = out; c.n = n; ((void (*)(Ctx *))fn)(&c); if (two) { two[0] = out[0]; two[1] = out[1]; } return out[0];
}
static uint64_t thing(uint64_t g, uint64_t *h) { return h[0] | h[1] ? ((uint64_t (*)(uint64_t *))(g + AR_ENTITY))(h) : 0; }
static int same(const uint64_t *a, const uint64_t *b) { return a[0] == b[0] && a[1] == b[1]; }
static void place(uint64_t e, float *w) { /* 32 m squares, and the rest */
    const float *p = (const float *)(e + 0x70); const int16_t *s = (const int16_t *)(e + 0x7C); w[0] = p[0] + 32.f * (float)s[0]; w[1] = p[1] + 32.f * (float)s[1]; w[2] = p[2];
}
static void put(uint64_t g, const uint64_t *e, const float *w, float aside) { /* turned as he is */
    uint64_t a[8], out[4]; Ctx c; zero(a, sizeof a); zero(out, sizeof out); zero(&c, sizeof c);
    a[0] = e[0]; a[1] = e[1]; a[2] = bits(w[0] + aside) | bits(w[1]) << 32; a[3] = bits(w[2]); a[4] = bits(1e9f); c.args = a; c.result = out; c.n = 8; ((void (*)(Ctx *))(g + AR_PUT))(&c);
}
static void away(uint64_t g, uint64_t *h) { uint64_t q[2]; q[0] = h[0]; q[1] = h[1]; if (thing(g, q)) call(g + KI_REMOVE, 1, (uint64_t)q, 0, 0, 0); h[0] = h[1] = 0; }
static uint32_t number(uint64_t g, uint64_t key) { /* the model's place in the list of all of them */
    uint32_t n = u32(g + KI_REG), i, k, v; uint64_t b, keys, vals, no; if (!n) return 0;
    b = g + KI_REG + 4 + key % n * 0x58; n = u32(b + 4); keys = u64(b + 8); vals = u64(b + 0x18); if (!keys || !vals) return 0;
    for (i = 0; i < n; i++) {
        if (u64(keys + 8ull * i) != key) continue;
        v = u32(vals + 4ull * i) & 0x3FFFFF; no = u64(b + 0x28); if (no) for (k = 0; k < u32(b + 0x24); k++) if (!((u32(no + 4ull * k) ^ v) & 0x3FFFFF)) return 0;
        return v == 0x3FFFFF ? 0 : v;
    }
    return 0;
}
static uint8_t g_q[0x400] __attribute__((aligned(32))), g_none[16] __attribute__((aligned(16)));
static uint64_t make(Kisi *m, uint64_t me, uint32_t model) {
    uint64_t g = m->base, ped, r; uint8_t *q = g_q; zero(q, sizeof g_q);
    copy(q + 0x10, (const void *)(me + 0x40), 0x30); copy(q + 0x40, m->at, 12);
    *(uint16_t *)q = 1; *(uint32_t *)(q + 4) = 7; *(uint16_t *)(q + 8) = 6; *(uint32_t *)(q + 0xC) = model; copy(q + 0x54, &m->look, 12); q[0x64] = q[0x69] = 1;
    *(uint64_t *)(q + 0x78) = 0x0DFFFFFFFFull; *(uint32_t *)(q + 0xA4) = 0x10; *(uint32_t *)(q + 0x10C) = 0x1FFFF; *(uint64_t *)(q + 0x128) = 0xFFFFFFFF0001FFFFull;
    *(uint32_t *)(q + 0x15C) = 0x1FFFF; *(uint32_t *)(q + 0x164) = 0x1FFFF; *(uint32_t *)(q + 0x168) = 0xFFFFFFFFu;
    ped = ((uint64_t (*)(void *))(g + KI_CREATE))(q); if (ped) ((void (*)(uint64_t, int, int))(g + KI_INIT))(ped, 0, 0);
    if ((r = u64((uint64_t)q + 0x130))) ((void (*)(uint64_t, void *))(g + KI_RELEASE))(r, q + 0x130);
    r = u64((uint64_t)q + 0x110); if (r > 0x100000 && !(r >> 39)) (*(void (***)(uint64_t))r)[2](r);
    return ped;
}
static int scene(uint64_t g) { return (int)((call(g + KI_SCENE, 0, 0, 0, 0, 0) | call(g + KI_SWITCH, 0, 0, 0, 0, 0) | call(g + KI_BLACK, 0, 0, 0, 0, 0)) & 1); }
static int change(uint64_t g, const uint64_t *e) { return (int)(call(g + KI_CHANGE, 6, 0, e[0], e[1], 0) & 0xFF); }
static void unload(Kisi *m, uint32_t state) { call(m->base + AR_RELEASE, 2, m->key, 0, 0, 0); m->state = state; }
static void undress(Kisi *m) { ((void (*)(void *))(m->base + KI_LOOKEND))(&m->look); m->look.lo = 0; m->look.hi = 0; }
static uint32_t ask(Kisi *m, uint64_t me, uint64_t *p) {
    uint64_t g = m->base, c[2]; float w[3]; const float *f = (const float *)(me + 0x50); float d;
    if (m->mode != KI_BESIDE) { if (scene(g)) return KI_INSCENE; call(g + AR_INCAR, 3, p[0], p[1], 0, c); if (thing(g, c)) return KI_INCAR; }
    place(me, w);
    if (m->mode == KI_SELF) {
        uint64_t was[2]; if (!thing(g, m->lead) || same(m->lead, p)) return KI_NOLEAD;
        call(g + AR_HURTLESS, 3, m->lead[0], m->lead[1], 0, 0); if (!change(g, m->lead)) { call(g + AR_HURTLESS, 3, m->lead[0], m->lead[1], 1, 0); return KI_FAILED; }
        put(g, m->lead, w, 0); was[0] = m->mine[0]; was[1] = m->mine[1]; if (same(was, p)) away(g, was);
        zero(m->mine, 16); zero(m->lead, 16); return KI_DONE;
    }
    if (!m->key || !(call(g + KI_KNOWN, 2, m->key, 0, 0, 0) & 1) || !(call(g + KI_ISPED, 2, m->key, 0, 0, 0) & 1)) return KI_NOMODEL;
    if (m->mode == KI_BESIDE) { d = root(f[0] * f[0] + f[1] * f[1]); if (d > 0.1f) { w[0] += f[0] / d * 3.f; w[1] += f[1] / d * 3.f; } else w[1] += 3.f; } else w[0] += 1.5f;
    m->at[0] = w[0]; m->at[1] = w[1]; m->at[2] = w[2]; m->tries = 0; call(g + AR_REQUEST, 2, m->key, 0, 0, 0); return KI_LOADS;
}
static uint32_t finish(Kisi *m, uint64_t ped, uint64_t *p, uint64_t me) {
    uint64_t g = m->base, h[2], old[2]; float w[3];
    zero(h, sizeof h); ((void (*)(uint64_t, uint64_t *, int))(g + AR_HANDLE))(ped, h, 2); if (m->mode == KI_BESIDE) return KI_DONE;
    if (!change(g, h)) { away(g, h); return KI_FAILED; }
    place(me, w); put(g, h, w, 0); old[0] = m->mine[0]; old[1] = m->mine[1];
    if (!same(old, p)) { /* he was himself: this is who is gone back to */
        if (!same(m->lead, p) && thing(g, m->lead)) call(g + AR_HURTLESS, 3, m->lead[0], m->lead[1], 0, 0);
        m->lead[0] = p[0]; m->lead[1] = p[1]; call(g + AR_HURTLESS, 3, p[0], p[1], 1, 0); put(g, p, w, 1.5f);
    }
    away(g, old); m->mine[0] = h[0]; m->mine[1] = h[1]; return KI_DONE;
}
static uint64_t copy_at(const Kisi *m) { return m->base + KI_COPIES + (uint64_t)(m->copy & 0xFFFF) * 0x80; }
static uint32_t drop(Kisi *m, uint32_t state) { call(m->base + KI_DROP, 1, m->copy, 0, 0, 0); return state; }
static int in_copy(uint64_t s, uint32_t part, uint32_t lib) { /* 1 it is in it, 2 with another library */
    uint64_t l = u64(s + 0x50); uint32_t n = u32(s + 0x4C), i; if (!l || n > 64) return 0;
    for (i = 0; i < n; i++) if (u32(l + 8ull * i) == part) return u32(l + 8ull * i + 4) == lib ? 1 : 2;
    return 0;
}
static int is_he(const Kisi *m, uint64_t ped) { return u64(u64(ped + 0x20) + 0x60) == m->key; }
static uint32_t clothes(Kisi *m, uint64_t ped, const uint64_t *p) { /* all of it or nothing: a part that is not taken leaves him as he is */
    uint64_t g = m->base, s; uint32_t i, k; int have; Blank none;
    if (!is_he(m, ped)) return KI_OTHER;
    if (scene(g)) return KI_INSCENE;
    m->copy = (uint32_t)call(g + KI_COPY, 0, 0, 0, 0, 0); if ((m->copy & 0xFFFF) == 0xFFFF) return KI_FAILED;
    s = copy_at(m); if (!(call(g + KI_COPYOF, 3, p[0], p[1], m->copy, 0) & 1) || !u64(s + 0x50) || !u32(s + 0x4C) || u32(s + 0x4C) > 64) return drop(m, KI_FAILED);
    for (i = 0; i < m->noff && i < KI_OFF; i++) {
        for (k = 0; k < m->n && m->set[k][0] != m->off[i]; k++) { }
        if (k == m->n && in_copy(s, m->off[i], 0)) call(g + KI_TAKE, 2, m->copy, m->off[i], 0, 0);
    }
    for (i = 0; i < m->n && i < KI_SET; i++) {
        have = in_copy(s, m->set[i][0], m->set[i][1]); if (have == 1) continue;
        if (have) call(g + KI_TAKE, 2, m->copy, m->set[i][0], 0, 0);
        if (!(call(g + KI_ADD, 2, m->copy, (uint64_t)m->set[i][1] << 32 | m->set[i][0], 0, 0) & 1)) return drop(m, KI_REFUSED);
    }
    for (i = 0; i < m->n && i < KI_SET; i++) if (in_copy(s, m->set[i][0], m->set[i][1]) != 1) return drop(m, KI_REFUSED); /* one can push another out */
    if (!(((int (*)(uint64_t))(g + KI_VALID))(s) & 0xFF)) return drop(m, KI_REFUSED);
    zero(&none, sizeof none); ((void (*)(uint64_t, int, void *, Blank))(g + KI_LOOKSTART))(s, 6, g_none, none);
    m->look.lo = u64(s); m->look.hi = u32(s + 8); return KI_PUTON;
}
static void put_on(Kisi *m, uint64_t ped, const uint64_t *p, uint32_t now) {
    uint64_t g = m->base, a[8], out[4]; Ctx c; uint32_t r = KI_FAILED;
    if (!(call(g + KI_LOOKOK, 2, m->look.lo, m->look.hi, 0, 0) & 1)) { if (now - m->t0 <= 10000) return; }
    else if (!is_he(m, ped)) r = KI_OTHER;
    else if (scene(g)) r = KI_INSCENE;
    else {
        zero(a, sizeof a); zero(out, sizeof out); zero(&c, sizeof c); a[0] = p[0]; a[1] = p[1]; a[2] = m->look.lo; a[3] = m->look.hi;
        c.args = a; c.result = out; c.n = 5; ((void (*)(Ctx *))(g + KI_WEARIT))(&c); if (out[0] & 1) r = KI_DONE;
    }
    ((void (*)(uint64_t))(g + KI_LOOKEND))(copy_at(m)); m->state = drop(m, r);
}
/* Kiyafetsiz (no clothing): Malice's noclothing.c, the same calls in the same order (VI-Patch "No clothing" v1.1 by ZiZc3). The
 * game builds an appearance request from what the ped wears (mode 2) and parks it in a request slot tagged 0x80|ped index at
 * +0x60; a body-only request (mode 0) is made and applied; off claims the parked one and applies it again. Mandy's model gets
 * her own outfit 0x8241E9C0 back instead, and her strip also sets the body item and the nine clothing slots to "base". */
_Static_assert(sizeof(NcClosure) == 32 && sizeof(NcAssetSlots) == 0x40, "sizes");
static const uint32_t NC_SLOT9[9] = {0x4F8B73EBu, 0xEC487E52u, 0x7733F39Eu, 0x8EE41E40u, 0x0A2D00A2u, 0x72C83830u, 0xF2399373u, 0x4EDE6DA6u, 0x5821A41Au};
static BIG void nc_lock(uint64_t g) { ((void (*)(uint64_t))(g + AR_LOCK))(g + NC_APPEARANCE_LOCK); }
static BIG void nc_unlock(uint64_t g) { ((void (*)(uint64_t))(g + AR_UNLOCK))(g + NC_APPEARANCE_LOCK); }
static BIG void nc_script_lock(uint64_t g) { ((void (*)(uint64_t))(g + AR_LOCK))(g + AR_LOCKED); }
static BIG void nc_script_unlock(uint64_t g) { ((void (*)(uint64_t))(g + AR_UNLOCK))(g + AR_LOCKED); }
static BIG int nc_set_item(uint64_t g, uint32_t item, uint32_t variant, uint32_t request) {
    uint32_t pair[2]; pair[0] = item; pair[1] = variant;
    return ((int (*)(uint32_t *, uint32_t, int, int))(g + NC_SET_ITEM))(pair, request, 0, 0) != 0;
}
static BIG uint32_t nc_alloc(uint64_t g, uint8_t *shared) {
    uint32_t handle = 0xFFFFu;
    ((void (*)(uint32_t *, uint8_t *, int))(g + NC_ALLOC))(&handle, shared, 2);
    return handle;
}
static BIG void nc_free(uint64_t g, uint32_t handle) { ((void (*)(uint32_t))(g + NC_FREE))(handle); }
static BIG void nc_mandy_stream(uint64_t g) {
    NcAssetSlots slots; zero(&slots, sizeof slots);
    if (!((uint64_t (*)(uint64_t, uint32_t *, uint32_t))(g + NC_ASSET_LOOKUP))(NC_MANDY_ID, &slots.streaming_id, 0)) return;
    nc_script_lock(g);
    ((void (*)(uint64_t *, uint32_t *, uint64_t *, uint32_t, uint32_t, uint32_t, uint32_t, uint64_t *))(g + NC_ASSET_REQUEST))(
        &slots.slot_a, &slots.streaming_id, &slots.slot_b, NC_MANDY_STREAM, 6, 1, 1, &slots.result);
    nc_script_unlock(g);
}
static BIG int nc_mandy_ready(uint64_t g) { /* 1 when cs_mandy's 0x8241E9C0 outfit is streamed and available */
    nc_mandy_stream(g);
    nc_lock(g);
    uint64_t table = u64(g + NC_MANDY_OUTFIT);
    uint8_t *entry = table ? ((uint8_t *(*)(uint64_t, uint32_t))(g + NC_HASH_LOOKUP))(table, NC_MANDY_OUTFIT_HASH) : 0;
    int ready = entry && u32((uint64_t)entry + 0x3C) != 0;
    nc_unlock(g);
    return ready;
}
static BIG int nc_slot_claim(uint64_t g, uint32_t handle) { /* claim a slot and mark it ready; fails on a stale or busy request */
    uint32_t index = (uint16_t)handle;
    int claimed = 0;
    nc_lock(g);
    if (index < u32(g + NC_COUNT)) {
        uint8_t *slot = (uint8_t *)(g + NC_SLOTS + (uint64_t)index * 0x80);
        if (*(uint16_t *)(slot + 0x78) == (uint16_t)(handle >> 16) && !slot[0x7C]) {
            int busy = u32((uint64_t)slot) &&
                ((int (*)(uint64_t, uint32_t))(g + NC_REQUEST_BUSY))(u64((uint64_t)slot), u32((uint64_t)slot + 8));
            if (!busy) { slot[0x7B] = 1; claimed = 1; }
        }
    }
    nc_unlock(g);
    return claimed;
}
static BIG void nc_apply(uint64_t g, uint32_t handle, uint32_t ped_handle) { /* the patch's callback template */
    uint32_t block[3]; NcClosure on_load, on_done;
    block[0] = ped_handle; block[1] = handle; block[2] = handle;
    on_load.context = block; on_load.invoke = g + NC_CB_PED; on_load.copy = g + NC_CB_COPY8; on_load.destroy = g + NC_CB_NOOP;
    on_done.context = &block[2]; on_done.invoke = g + NC_CB_COMMIT; on_done.copy = g + NC_CB_COPY4; on_done.destroy = g + NC_CB_NOOP;
    ((int (*)(uint32_t, int, NcClosure, NcClosure))(g + NC_APPLY))(handle, 1, on_load, on_done);
}
static BIG void nc_strip(uint64_t g, uint32_t request) { /* body item plus the nine clothing slots at the "base" variant */
    nc_set_item(g, NC_BODY_ITEM, 0, request);
    for (unsigned i = 0; i < 9; ++i) nc_set_item(g, NC_SLOT9[i], NC_BASE_VARIANT, request);
}
static BIG int nc_mandy_outfit(uint64_t g, uint64_t ped, uint32_t ped_handle) { /* a body-only request carrying her own outfit */
    uint8_t shared = 0;
    uint32_t request = nc_alloc(g, &shared);
    if ((uint16_t)request == 0xFFFFu) return 0;
    if (!nc_slot_claim(g, request) || !((int (*)(uint64_t, uint32_t, int))(g + NC_FILL))(ped, request, 0) ||
        !nc_set_item(g, NC_MANDY_OUTFIT_HASH, 0, request)) {
        if (!shared) nc_free(g, request);
        return 0;
    }
    nc_apply(g, request, ped_handle);
    return 1;
}
static BIG int nc_ped_handle(uint64_t g, uint64_t ped, uint32_t *handle, uint32_t *tag) { /* pool index and its handle */
    uint64_t pool = u64(g + NC_PED_POOL);
    if (!pool) return 0;
    uint32_t item_size = u32(pool + 8);
    if (!item_size) return 0;
    uint64_t index = (ped - u64(pool)) / item_size;
    index &= 0x1FFFFu;
    uint64_t refs = u64(pool + 0x20);
    if (!refs) return 0;
    *handle = (u32(refs + index * 4) & 0xFFFE0000u) | (uint32_t)index;
    *tag = ((uint32_t)index & 0x7Fu) | 0x80u;
    return 1;
}
static BIG uint32_t nc_slot_find(uint64_t g, uint8_t tag, uint8_t **found) { /* this ped's used, unapplied slot tagged 0x80|index */
    uint32_t handle = 0xFFFFFFFFu;
    nc_lock(g);
    uint32_t count = u32(g + NC_COUNT);
    for (uint32_t index = 0; index < count; ++index) {
        uint8_t *slot = (uint8_t *)(g + NC_SLOTS + (uint64_t)index * 0x80);
        if (slot[0x7A] == 1 && !slot[0x7D] && slot[0x60] == tag) { /* each character keeps its own backup */
            handle = ((uint32_t)*(uint16_t *)(slot + 0x78) << 16) | index;
            *found = slot;
            break;
        }
    }
    nc_unlock(g);
    return handle;
}
static BIG void nc_drop(uint64_t g, uint32_t handle, uint8_t shared) { /* a parked backup that is given up: no longer found by the tag */
    ((uint8_t *)(g + NC_SLOTS))[(uint64_t)(uint16_t)handle * 0x80 + 0x60] = 2;
    if (!shared) nc_free(g, handle);
}
static BIG uint32_t nc_toggle(uint64_t g, uint64_t ped, int want) {
    if (!ped) return KI_FAILED;
    uint64_t vt = u64(ped);
    if (!vt || !((int (*)(uint64_t, uint32_t))(u64(vt + 16)))(ped, NC_CPED_HASH)) return KI_FAILED;
    uint32_t handle, tag;
    if (!nc_ped_handle(g, ped, &handle, &tag)) return KI_FAILED;
    uint64_t archetype = u64(ped + 0x20);
    int mandy = archetype && u32(archetype + 0x21C) == NC_MANDY_MODEL;
    if (mandy && !nc_mandy_ready(g)) return KI_FAILED;
    uint8_t *slot = 0;
    uint32_t found = nc_slot_find(g, (uint8_t)tag, &slot);
    if (!want) { /* clothes back on */
        if (found == 0xFFFFFFFFu) return KI_DONE;
        slot[0x60] = 2;
        if (mandy) { int changed = nc_mandy_outfit(g, ped, handle); nc_free(g, found); return changed ? KI_DONE : KI_FAILED; }
        if (!nc_slot_claim(g, found)) return KI_FAILED;
        nc_apply(g, found, handle);
        return KI_DONE;
    }
    if (found != 0xFFFFFFFFu) return KI_DONE; /* already off: the saved request is waiting */
    uint8_t backup_shared = 0, strip_shared = 0;
    uint32_t backup = nc_alloc(g, &backup_shared);
    if ((uint16_t)backup == 0xFFFFu) return KI_FAILED;
    if (!nc_slot_claim(g, backup) || !((int (*)(uint64_t, uint32_t, int))(g + NC_FILL))(ped, backup, 2)) {
        if (!backup_shared) nc_free(g, backup);
        return KI_FAILED;
    }
    ((uint8_t *)(g + NC_SLOTS))[(uint64_t)(uint16_t)backup * 0x80 + 0x60] = (uint8_t)tag;
    uint32_t stripped = nc_alloc(g, &strip_shared);
    if ((uint16_t)stripped == 0xFFFFu || !nc_slot_claim(g, stripped) ||
        !((int (*)(uint64_t, uint32_t, int))(g + NC_FILL))(ped, stripped, 0)) {
        if ((uint16_t)stripped != 0xFFFFu && !strip_shared) nc_free(g, stripped);
        nc_drop(g, backup, backup_shared);
        return KI_FAILED;
    }
    if (mandy) nc_strip(g, stripped);
    nc_apply(g, stripped, handle);
    return KI_DONE;
}
static BIG uint32_t nc_naked(uint64_t g, uint64_t target, int want) { /* Malice's noclothing_toggle, under the scripts' lock as there */
    nc_script_lock(g);
    uint32_t r = nc_toggle(g, target ? target : u64(g + AR_PED), want);
    nc_script_unlock(g);
    return r;
}
__attribute__((visibility("hidden"), used)) void kisi_step(Kisi *m) {
    uint32_t now, n; uint64_t g = m->base, me, ped, p[2]; Look l; Blank none;
    if (!m->state || m->state >= KI_DONE || __atomic_exchange_n(&m->busy, 1, __ATOMIC_ACQUIRE)) return;
    now = u32(g + AR_CLOCK); if (now == m->last || !(me = u64(g + AR_PED))) goto out; /* once a frame */
    m->last = now; call(g + AR_WHO, 0, 0, 0, 0, p); if (!(ped = thing(g, p))) goto out;
    if (m->mode == KI_WEAR) { if (m->state == KI_ASKED) { m->t0 = now; m->state = clothes(m, ped, p); } else put_on(m, ped, p, now); goto out; }
    if (m->mode == KI_NAKED) { if (m->state == KI_ASKED) { m->t0 = now; m->state = nc_naked(g, m->target, m->key ? 1 : 0); } goto out; }
    if (m->state == KI_ASKED) { m->t0 = now; m->state = ask(m, me, p); goto out; }
    if (m->state == KI_LOADS) {
        if (!(call(g + KI_LOADED, 2, m->key, 0, 0, 0) & 1)) { if (now - m->t0 > 10000) unload(m, KI_NOMODEL); else if (++m->tries % 30 == 0) call(g + AR_REQUEST, 2, m->key, 0, 0, 0); goto out; }
        l = ((Look (*)(uint64_t, int))(g + KI_LOOK))(m->key, 0); if (!(uint32_t)l.lo) { unload(m, KI_FAILED); goto out; }
        m->look.lo = l.lo; m->look.hi = l.hi; zero(&none, sizeof none); ((void (*)(void *, int, void *, Blank))(g + KI_LOOKSTART))(&m->look, 0, g_none, none); m->t0 = now; m->state = KI_DRESSES; goto out;
    }
    if (m->state == KI_DRESSES) {
        if (call(g + KI_LOOKOK, 2, m->look.lo, m->look.hi, 0, 0) & 1) { m->tries = 0; m->state = KI_MAKES; } else if (now - m->t0 > 10000) { undress(m); unload(m, KI_FAILED); }
        goto out;
    }
    if (m->mode == KI_BE) { /* a scene may have begun, or he got into a car meanwhile */
        uint64_t c[2]; n = scene(g) ? KI_INSCENE : 0; call(g + AR_INCAR, 3, p[0], p[1], 0, c); if (!n && thing(g, c)) n = KI_INCAR; if (n) { undress(m); unload(m, n); goto out; }
    }
    n = number(g, m->key); ped = n ? make(m, me, n) : 0; if (!ped && ++m->tries < 10) goto out;
    undress(m); if (ped) n = finish(m, ped, p, me); else n = KI_FAILED;
    unload(m, n);
out:
    __atomic_store_n(&m->busy, 0, __ATOMIC_RELEASE);
}
