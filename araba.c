/* Runs inside the game for the few seconds a car is being called: asks the game's own function for one in front of the player.
 * trainer.c (sp_*) puts it into the unused end of the game's data, turns the pointer the scripts are run through to it, and takes both
 * away again when it is done. No code of the game is changed. Copied as it is: nothing here may depend on where it stands. */
#include "araba.h"
_Static_assert(sizeof(Mail) <= AR_BOX && sizeof(Ctx) == 0x48, "sizes");
#ifndef TEST
/* Called in the place of the function that runs one script (thread, flag): ours first, then the game's, with both arguments as they were. */
__asm__(".section .head,\"awx\"\n.globl araba_in\naraba_in:\n push %rdi\n push %rsi\n sub $8, %rsp\n lea araba_mail(%rip), %rdi\n call araba_step\n"
        " add $8, %rsp\n pop %rsi\n pop %rdi\n jmp *araba_mail(%rip)\n .balign 64\n.globl araba_mail\n.hidden araba_mail\naraba_mail: .fill 512, 1, 0\n.text\n");
static float turn(float y, float x) { float r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static float root(float v) { __asm__("sqrtss %0, %0" : "+x"(v)); return v; }
#endif
#define BIG __attribute__((noinline)) /* one frame for all of them makes every step of the code longer */
static __attribute__((noinline)) void zero(void *p, unsigned n) { volatile unsigned char *b = p; while (n--) *b++ = 0; }
/* Mail seen from its middle: what is far from its start takes three bytes more each time */
#define NEAR(m, f) uint8_t *mid = (uint8_t *)(m) + __builtin_offsetof(Mail, f); __asm__("" : "+r"(mid))
#define MID(f) ((Mail *)(void *)(mid - __builtin_offsetof(Mail, f)))
static uint64_t u64(uint64_t a) { return *(volatile uint64_t *)a; }
static uint32_t u32(uint64_t a) { return *(volatile uint32_t *)a; }
static void place(uint64_t e, float *w) { /* 32 m squares, and the rest */
    const float *p = (const float *)(e + 0x70); const int16_t *s = (const int16_t *)(e + 0x7C); w[0] = p[0] + 32.f * (float)s[0]; w[1] = p[1] + 32.f * (float)s[1]; w[2] = p[2];
}
static __attribute__((noinline)) uint64_t run(uint64_t fn, int n, const uint64_t *args, uint64_t *two) {
    uint64_t out[4]; Ctx c; zero(out, sizeof out); zero(&c, sizeof c);
    c.args = args; c.result = out; c.n = n; ((void (*)(Ctx *))fn)(&c); if (two) { two[0] = out[0]; two[1] = out[1]; } return out[0];
}
static BIG uint64_t get(uint64_t fn, int n, const uint64_t *args) { return run(fn, n, args, 0); }
static uint64_t bits(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float real(uint64_t v) { float f; uint32_t u = (uint32_t)v; __builtin_memcpy(&f, &u, 4); return f; }
static __attribute__((noinline)) uint64_t call(uint64_t fn, int n, uint64_t a, uint64_t b, uint64_t v, uint64_t *two) {
    uint64_t args[8]; zero(args, sizeof args); args[0] = a; args[1] = b; args[2] = v; return run(fn, n, args, two);
}
static __attribute__((noinline)) uint64_t to(uint64_t g, uint32_t fn, const uint64_t *who, uint64_t v) { return call(g + fn, 3, who[0], who[1], v, 0); } /* the most of them: something about somebody */
static void native(uint64_t fn, uint64_t a, uint64_t b) { call(fn, 2, a, b, 0, 0); }
static void done(Mail *m, uint32_t state) { native(m->base + AR_RELEASE, m->key, 0); m->state = state; }
static void setmax(uint64_t g, uint32_t n) { call(g + AR_SETMAX, 1, n, 0, 0, 0); if (n >= 6) call(g + AR_CAP, 1, 20000, 0, 0, 0); }
static void let_go(uint64_t g, uint64_t *p) { /* the marks are the character's own: taken off the one that has them */
    if ((p[0] | p[1]) && ((uint64_t (*)(uint64_t *))(g + AR_ENTITY))(p)) { to(g, AR_IGNORE, p, 0); to(g, AR_NEVER, p, 0); }
    p[0] = p[1] = 0;
}
static uint64_t thing(uint64_t g, uint64_t *h) { return h[0] | h[1] ? ((uint64_t (*)(uint64_t *))(g + AR_ENTITY))(h) : 0; }
static uint64_t who(uint64_t g, uint64_t *p) { call(g + AR_WHO, 0, 0, 0, 0, p); return thing(g, p); }
static uint64_t incar(uint64_t g, const uint64_t *p, uint64_t *c) { call(g + AR_INCAR, 3, p[0], p[1], 0, c); return thing(g, c); }
static BIG void police(Mail *m, uint32_t now) {
    uint64_t g = m->base, p[2]; uint32_t n;
    NEAR(m, ped); Mail *const t = MID(ped);
    if (!(t->want & AR_POLICE) && !t->on && t->clear == t->cleared) return;
    if (!who(g, p)) return;
    if (t->clear != t->cleared) {
        call(g + AR_FORGET, 5, p[0], p[1], 0x11CA4541, 0); to(g, AR_RESETB, p, 0); to(g, AR_CLEAR, p, 0);
        to(g, AR_RESETA, p, 0); to(g, AR_SETSTARS, p, 0); t->cleared = t->clear;
    }
    if (t->want & AR_POLICE) {
        n = (uint32_t)call(g + AR_MAX, 0, 0, 0, 0, 0); if (!t->on) { t->max = n; t->on = 1; t->polt = now - 1000; } if (n) setmax(g, 0);
        n = (uint32_t)to(g, AR_STARS, p, 0); t->stars = n; if ((int32_t)n > 0) to(g, AR_SETSTARS, p, 0);
        if (t->ped[0] != p[0] || t->ped[1] != p[1]) { let_go(g, t->ped); t->ped[0] = p[0]; t->ped[1] = p[1]; t->polt = now - 1000; } /* Jason and Lucia changed places */
        if (now - t->polt >= 500) { t->polt = now; to(g, AR_IGNORE, p, 1); to(g, AR_NEVER, p, 1); to(g, AR_RESETA, p, 0); }
    } else if (t->on == 1) { setmax(g, t->max && t->max <= 6 ? t->max : 5); t->on = 2; t->polt = now; } /* an "off" can be lost: said for half a second */
    else if (t->on == 2) {
        uint64_t q[2]; q[0] = t->ped[0]; q[1] = t->ped[1]; let_go(g, q); if (q[0] != p[0] || q[1] != p[1]) let_go(g, p);
        if (now - t->polt >= 500) { t->ped[0] = t->ped[1] = 0; t->on = 0; }
    }
}
static void care_put(uint64_t g, uint64_t *c, int on) {
    if (!thing(g, c)) return;
    to(g, AR_HURTLESS, c, (uint64_t)on); to(g, AR_TYRES, c, !on); to(g, AR_SHOW, c, !on); to(g, AR_BREAK, c, !on);
}
static int hurt(uint64_t g, const uint64_t *c) {
    uint64_t fn[3], a[4]; float v; int i; fn[0] = AR_ENGINE; fn[1] = AR_SHELL; fn[2] = AR_TANK;
    for (i = 0; i < 3; i++) { v = real(call(g + fn[i], 2, c[0], c[1], 0, 0)); if (v > 1.5f) v *= 0.001f; if (v < 0.985f) return 1; }
    a[0] = c[0]; a[1] = c[1]; a[3] = 0; for (i = 0; i < 8; i++) { a[2] = (uint64_t)i; if (get(g + AR_BURST, 4, a) & 1) return 1; }
    return 0;
}
static BIG void care(Mail *m, uint32_t now) {
    uint64_t g = m->base, p[2], c[2]; int on = (m->want & AR_CARE) != 0;
    NEAR(m, mine); Mail *const t = MID(mine);
    if (!on && !t->con && t->repair == t->repaired) return;
    if (!who(g, p) || !incar(g, p, c)) c[0] = c[1] = 0;
    if (t->repair != t->repaired) { if (c[0] | c[1]) to(g, AR_REPAIR, c, 0); t->repaired = t->repair; }
    if (t->con && (!on || c[0] != t->mine[0] || c[1] != t->mine[1])) { /* out of it: that car is a car again, and it may be blown up */
        if (!on || (c[0] | c[1])) { care_put(g, t->mine, 0); t->mine[0] = t->mine[1] = 0; t->con = 0; }
    }
    if (!on || !(c[0] | c[1]) || (t->con && now - t->cart < 150)) return;
    t->con = 1; t->mine[0] = c[0]; t->mine[1] = c[1]; t->cart = now; care_put(g, c, 1);
    if ((int32_t)(now - t->crest) < 0) return;
    if (!hurt(g, c)) { t->cfail = 0; return; }
    to(g, AR_REPAIR, c, 0); if (++t->cfail > 3) { t->cfail = 0; t->crest = now + 10000; } /* something a repair does not cure */
}
static BIG void fast(Mail *m) { /* a stronger engine for the car he sits in, whichever it is; the one he leaves is as it was */
    uint64_t g = m->base, p[2], c[2]; uint32_t lv = m->want & (AR_FAST | AR_FASTER);
    NEAR(m, pcar); Mail *const t = MID(pcar);
    if (!lv && !t->fast) return;
    if (!who(g, p) || !incar(g, p, c)) c[0] = c[1] = 0;
    if (t->fast && (!lv || c[0] != t->pcar[0] || c[1] != t->pcar[1])) { if (thing(g, t->pcar)) { to(g, AR_POWER, t->pcar, 0); to(g, AR_TOP, t->pcar, 0); } t->fast = 0; }
    if (!lv || !(c[0] | c[1])) return;
    to(g, AR_POWER, c, lv & AR_FASTER ? 0x40800000u : 0x3F000000u); /* 4, 0.5 */
    if (t->fast != lv) { to(g, AR_TOP, c, lv & AR_FASTER ? 0x42200000u : 0x41700000u); t->fast = lv; t->pcar[0] = c[0]; t->pcar[1] = c[1]; } /* 40, 15 */
}
static void safe_put(uint64_t g, uint64_t *p, int on, uint32_t proofs) { /* not the "invincible" one: with that the game drains Dead Eye */
    if (!thing(g, p)) return;
    to(g, AR_KNOCKED, p, (uint64_t)on); call(g + AR_SETPROOFS, 4, p[0], p[1], proofs, 0); to(g, AR_HURTABLE, p, !on);
}
static BIG void safe(Mail *m, uint32_t now) {
    uint64_t g = m->base, p[2]; int on = (m->want & AR_GOD) != 0;
    NEAR(m, sped); Mail *const t = MID(sped);
    if (!on && !t->safe) return;
    if (on) {
        if (!who(g, p)) return;
        if (t->safe != 1 || t->sped[0] != p[0] || t->sped[1] != p[1]) {
            if (t->safe) safe_put(g, t->sped, 0, t->proofs);
            t->proofs = (uint32_t)to(g, AR_PROOFS, p, 0); if ((t->proofs & 0xFF) == 0xFF) t->proofs = 0;
            t->sped[0] = p[0]; t->sped[1] = p[1]; t->safe = 1; t->safet = now - 1000;
        }
        if (now - t->safet >= 400) { t->safet = now; safe_put(g, p, 1, 0xFF); }
        return;
    }
    if (t->safe == 1) { t->safe = 2; t->safet = now; } /* an "off" can be lost: said for half a second */
    safe_put(g, t->sped, 0, t->proofs); if (now - t->safet >= 500) t->safe = 0;
}
static const uint32_t GUN[] = {
#define G(h, kind, best, name) h,
#include "guns.h"
#undef G
};
#define GUNS (sizeof GUN / sizeof *GUN)
static BIG void gun_add(uint64_t g, uint64_t ped, uint32_t gun, uint32_t kind, int32_t max, int thrown) {
    uint8_t item[0x90] __attribute__((aligned(16))), more[0x80] __attribute__((aligned(16))), out[0x40] __attribute__((aligned(16))); int32_t n = 0, left;
    uint64_t d = ((uint64_t (*)(uint32_t))(g + AR_PEDDATA))(u32(ped + 0x9C)), bag = d ? u64(d + 0x18) : 0; if (!bag) return;
    bag += 0x190; zero(item, sizeof item); zero(more, sizeof more); zero(out, sizeof out);
    if (thrown) n = 5; else if (kind && max) { n = 250; if (max > 0) { left = max - ((int32_t (*)(uint64_t, uint32_t))(g + AR_BAGCOUNT))(bag, kind); if (left < n) n = left < 0 ? 0 : left; } }
    *(uint32_t *)(item + 0x64) = gun; *(uint32_t *)(item + 0x70) = 0xBC9403C8u; *(int32_t *)(item + 0x74) = n; *(uint32_t *)(item + 0x78) = 0xA1212100u;
    ((void (*)(uint64_t))(g + AR_LOCK))(g + AR_LOCKED); ((void (*)(void *, uint64_t, void *, void *))(g + AR_BAGADD))(out, bag, item, more); ((void (*)(uint64_t))(g + AR_UNLOCK))(g + AR_LOCKED);
}
static BIG void guns(Mail *m, uint32_t now) { /* one at a time: the game takes a moment over each */
    uint64_t g = m->base, p[2], a[5], ped; int32_t max[4]; uint32_t gun, kind; int has;
    NEAR(m, mine); Mail *const t = MID(mine);
    if (!t->guns || t->guns >= 10) return;
    if (t->guns == 1) { t->guns = 2; t->gun = t->given = 0; t->gunt = now - 1000; }
    if ((int32_t)(now - t->gunt) < 130 || !(ped = who(g, p))) return;
    t->gunt = now; a[0] = p[0]; a[1] = p[1]; a[3] = a[4] = 0;
    for (; t->gun < GUNS; t->gun++) {
        if (!(t->pick[t->gun >> 5] >> (t->gun & 31) & 1)) continue;
        gun = GUN[t->gun]; a[2] = gun; a[3] = 0; has = get(g + AR_HASGUN, 5, a) & 1; if (t->guns == 2 ? has : !has) continue;
        zero(max, sizeof max); kind = (uint32_t)to(g, AR_AMMOKIND, p, gun); a[2] = (uint64_t)max; a[3] = gun; get(g + AR_MAXAMMO, 4, a);
        if (t->guns == 2) { gun_add(g, ped, gun, kind, max[0], t->gun < 4); t->given++; } else if (kind && max[0] > 0) { a[2] = kind; a[3] = (uint32_t)max[0]; get(g + AR_SETAMMO, 5, a); }
        t->gun++; return;
    }
    if (t->guns == 2) { t->guns = 3; t->gun = 0; t->gunt = now + 870; } else t->guns = 10; /* the last ones are still on their way */
}
/* Going somewhere, the way a script does it: the game is told to load the ground there and asked how high it is; a car is set on the
 * nearest road when only the place on the map is known; then what is to be seen there is loaded, and only then the player is let go. */
static void at(uint64_t *a, float x, float y, float z) { a[0] = bits(x) | bits(y) << 32; a[1] = bits(z); }
static void put(Mail *m, const uint64_t *e, float x, float y, float z) { uint64_t a[8]; zero(a, sizeof a); a[0] = e[0]; a[1] = e[1]; at(a + 2, x, y, z); a[4] = bits(m->head); get(m->base + AR_PUT, 8, a); }
static void land(Mail *m, const uint64_t *e, int car, const float *w, float z, uint32_t how) {
    uint64_t a[5]; zero(a, sizeof a); put(m, e, w[0], w[1], z); a[0] = e[0]; a[1] = e[1]; if (car) get(m->base + AR_SETTLE, 5, a); call(m->base + AR_SCENEEND, 0, 0, 0, 0, 0); m->go = how;
}
static BIG int ahead(Mail *m, uint64_t ped, const uint64_t *e, const float *w, int car) { /* 25 m on, or in front of the wall that is nearer */
    const float *f = (const float *)(ped + 0x50); float d = root(f[0] * f[0] + f[1] * f[1]), x, y, far = 25.f; int hit = 0;
    float at_[24] __attribute__((aligned(16))); uint64_t a[8]; /* where, how it stands, whom: 32 bytes each */
    if (d < 0.01f) return 0;
    x = f[0] / d; y = f[1] / d; zero(a, sizeof a); zero(at_, sizeof at_); at(a, w[0], w[1], w[2] + 0.5f); at(a + 2, w[0] + x * far, w[1] + y * far, w[2] + 0.5f); a[4] = 19; a[5] = e[0]; a[6] = e[1];
    a[0] = get(m->base + AR_RAY, 8, a); a[1] = (uint64_t)&hit; a[2] = (uint64_t)at_; a[3] = (uint64_t)(at_ + 8); a[4] = (uint64_t)(at_ + 16); a[5] = 0;
    if ((uint32_t)get(m->base + AR_RAYRES, 6, a) == 2 && hit) { float p = at_[0] - w[0], q = at_[1] - w[1]; far = root(p * p + q * q) - (car ? 4.f : 1.f); if (far < 1.f) return 0; }
    m->to[0] = w[0] + x * far; m->to[1] = w[1] + y * far; m->to[2] = w[2]; return 1;
}
static uint32_t sits(uint64_t g, uint64_t car, int seat) { /* who, or 0x1FFFF nobody */
    uint64_t s = ((uint64_t (*)(uint32_t))(g + AR_SEATS))(u32(car + 0x9C)); return s ? u32(s + 0x88 + (uint64_t)(int64_t)(seat * 4)) & 0x1FFFF : 0x1FFFF;
}
static int seat_in(uint64_t g, uint64_t car, int passenger) { /* a free seat: -1 the driver's, 0 and on beside somebody who drives, -2 none */
    uint64_t l = ((uint64_t (*)(uint32_t))(g + AR_LAYOUT))(u32(car + 0x9C)), d; int n, i;
    if (!l || (!(d = u64(l + 0x670)) && !(d = u64(l + 0x668)))) return -2;
    n = *(uint8_t *)(d + 0x83D) - 1; if (n > 15) n = 15;
    if (n < 0 || (sits(g, car, -1) != 0x1FFFF) != passenger) return -2;
    for (i = -1; i < n; i++) if (sits(g, car, i) == 0x1FFFF) return i;
    return -2;
}
static BIG void ride(Mail *m, uint32_t now) { /* into the nearest vehicle with room */
    uint64_t g = m->base, p[2], a[5], ped, pool, c, best = 0; uint32_t n, i; float w[3], q[3], d, b = 0; int s;
    NEAR(m, rcar); Mail *const t = MID(rcar);
    if (!t->ride || t->ride >= 10) return;
    if (!(ped = who(g, p))) goto no;
    if (t->ride == 1) {
        pool = u64(g + AR_POOL); c = u64(pool); n = u32(pool + 12); place(ped, w);
        for (i = 0; i < n && n <= AR_CARS; i++, c += u32(pool + 8)) {
            if ((u32(u64(pool + 32) + 4ull * i) & 0x1FFFF) != 0x1FFFF || *(uint8_t *)(c + 0x30) != 2 || c == u64(g + AR_MYCAR)) continue;
            place(c, q); q[0] -= w[0]; q[1] -= w[1]; d = q[0] * q[0] + q[1] * q[1]; if ((best && d >= b) || (s = seat_in(g, c, (int)t->passenger)) == -2) continue;
            best = c; b = d; t->seat = s;
        }
        if (!best) goto no;
        ((void (*)(uint64_t, uint64_t *, int))(g + AR_HANDLE))(best, t->rcar, 2); t->ridet = now; t->ride = 2;
    }
    if (!(c = thing(g, t->rcar)) || now - t->ridet > 2000) goto no;
    n = sits(g, c, t->seat); if (n == (u32(ped + 0x9C) & 0x1FFFF)) { t->ride = 10; return; }
    if (n != 0x1FFFF) goto no; /* somebody was quicker */
    a[0] = p[0]; a[1] = p[1]; a[2] = t->rcar[0]; a[3] = t->rcar[1]; a[4] = (uint64_t)(int64_t)t->seat; get(g + AR_SEATED, 5, a); return;
no: t->ride = 11;
}
static BIG void travel(Mail *m) {
    uint64_t g = m->base, p[2], e[2], a[8], ped, c; float h[4] __attribute__((aligned(16))), n[4] __attribute__((aligned(16))), w[3]; int car, i, kind;
    NEAR(m, from); Mail *const t = MID(from);
    if (!t->go || t->go >= 10) return;
    if (!(ped = who(g, p))) { t->go = TP_NOBODY; return; }
    kind = (int)(t->exact & 7); zero(a, sizeof a); zero(h, sizeof h); zero(n, sizeof n); c = incar(g, p, e); car = c && !(t->exact & TP_ALONE); if (!car) { e[0] = p[0]; e[1] = p[1]; }
    if (t->go == TP_ASKED) {
        place(car ? c : ped, w); for (i = 0; i < 3; i++) t->from[i] = w[i];
        t->head = t->face;
        if (kind == TP_AHEAD && !ahead(m, ped, e, w, car)) { t->go = TP_BACK; return; }
        t->look = kind ? t->to[2] + 2.f : 1000.f; t->load = kind ? t->to[2] : 40.f; t->frames = t->ready = t->scene = t->road = 0;
        at(a, t->to[0], t->to[1], t->load); get(g + AR_COLL, 4, a); t->go = TP_GROUND; return;
    }
    if (t->go == TP_SEEN) {
        if (!call(g + AR_SCENEOK, 1, t->scene, 0, 0, 0) && ++t->frames < 151) { put(m, e, t->to[0], t->to[1], t->load); return; }
        land(m, e, car, t->to, t->ground + 1.f, TP_THERE); return;
    }
    at(a, t->to[0], t->to[1], t->look); a[2] = 1; a[3] = (uint64_t)h; i = (int)get(g + AR_GROUND, 4, a);
    if (i) {
        if (i == 1 && car && (!kind || kind == TP_PLACE) && !t->road && (uint8_t)(*(uint8_t *)(c + 0xFA) - 9) >= 2) {
            t->road = 1; zero(a, sizeof a); at(a, t->to[0], t->to[1], h[0]); a[2] = (uint64_t)n; a[3] = (uint64_t)w; a[4] = 1; a[5] = bits(3.f); w[0] = 0;
            if (get(g + AR_ROAD, 7, a)) { t->to[0] = n[0]; t->to[1] = n[1]; t->look = n[2] + 3.f; t->load = n[2] + 1.f; t->head = w[0] * 0.01745329f; return; }
        }
        t->ground = h[0]; zero(a, sizeof a); at(a, t->to[0], t->to[1], h[0] + 1.f); t->scene = (uint32_t)get(g + AR_SCENE, 2, a); t->frames = 0; t->load = h[0] + 1.f;
        if (t->scene) { call(g + AR_SCENELOAD, 1, t->scene, 0, 0, 0); t->go = TP_SEEN; } else land(m, e, car, t->to, h[0] + 1.f, TP_THERE);
        return;
    }
    if (++t->frames >= 901) { land(m, e, car, t->from, t->from[2], TP_BACK); return; }
    zero(a, sizeof a); at(a, t->to[0], t->to[1], t->load); if (get(g + AR_READY, 2, a)) t->ready++; else t->ready = 0;
    if (t->ready >= 16) {
        if (kind == TP_EXACT) { land(m, e, car, t->to, t->to[2], TP_THERE); return; } /* there is no ground right under it, but the height is known */
        if (t->look >= 999.f) { land(m, e, car, t->from, t->from[2], TP_BACK); return; }
        t->look = 1000.f; t->ready = 0;
    }
    get(g + AR_STREAM, 2, a); put(m, e, t->to[0], t->to[1], t->load);
}
__attribute__((visibility("hidden"), used)) void araba_step(Mail *m) {
    uint32_t now, n, i; uint64_t g = m->base, pool, flags, me;
    int car = m->state == AR_ASKED || m->state == AR_LOADS || m->state == AR_MADE;
    int more = m->want || m->on || m->con || m->fast || m->clear != m->cleared || m->repair != m->repaired || (m->guns && m->guns < 10) || (m->go && m->go < 10) || (m->ride && m->ride < 10) || m->safe;
    if ((!car && !more) || __atomic_exchange_n(&m->busy, 1, __ATOMIC_ACQUIRE)) return;
    now = u32(g + AR_CLOCK); pool = u64(g + AR_POOL); me = u64(g + AR_PED);
    if (now == m->last || !pool || !me) goto out; /* once a frame */
    m->last = now; if (more) { police(m, now); care(m, now); fast(m); safe(m, now); guns(m, now); travel(m); ride(m, now); } if (!car) goto out;
    n = u32(pool + 12); flags = u64(pool + 32); if (!n || n > AR_CARS || !flags) goto out;
    if (m->state == AR_ASKED) {
        if (m->old[0] | m->old[1]) { /* the one called before goes, unless the player sits in it */
            uint64_t e = ((uint64_t (*)(uint64_t *))(g + AR_ENTITY))(m->old);
            if (e && *(uint8_t *)(e + 0x30) == 2 && e != u64(g + AR_MYCAR)) ((void (*)(uint64_t))(g + AR_DELETE))(e);
        }
        native(g + AR_REQUEST, m->key, 0); m->t0 = now; m->state = AR_LOADS; goto out;
    }
    if (m->state == AR_LOADS) {
        uint8_t q[0xC0], r[0x60]; const float *f = (const float *)(me + 0x50); float w[3]; int status = 0, ret;
        zero(q, sizeof q); zero(r, sizeof r); place(me, w); m->at[0] = w[0] + f[0] * m->dist; m->at[1] = w[1] + f[1] * m->dist; m->at[2] = w[2] - 0.9f;
        *(uint64_t *)q = m->key; *(uint32_t *)(q + 0x1C) = 0xFFFFFFFFu; *(float *)(q + 0x20) = m->at[0]; *(float *)(q + 0x24) = m->at[1]; *(float *)(q + 0x28) = m->at[2];
        *(float *)(q + 0x30) = turn(-f[0], f[1]); q[0x3A] = 1; q[0x45] = 1; *(float *)(q + 0x54) = 3.f;
        for (i = 0; i < sizeof m->was; i++) m->was[i] = 0;
        for (i = 0; i < n; i++) if ((u32(flags + 4ull * i) & 0x1FFFF) == 0x1FFFF) m->was[i >> 3] |= (uint8_t)(1u << (i & 7));
        ret = ((int (*)(void *, void *, int *))(g + AR_CREATE))(q, r, &status); m->status = (uint32_t)status;
        if (status == 5 && ret != -1) { m->t0 = now; m->state = AR_MADE; }
        else if (status != 1 || now - m->t0 > 10000) done(m, AR_REFUSED);
        goto out;
    }
    {
        uint64_t car = u64(pool), best = 0; uint32_t step = u32(pool + 8); float d, b = 0;
        for (i = 0; i < n; i++, car += step) {
            uint8_t bit = (uint8_t)(1u << (i & 7)); uint64_t info; float w[3];
            if ((u32(flags + 4ull * i) & 0x1FFFF) != 0x1FFFF) { m->was[i >> 3] &= (uint8_t)~bit; continue; }
            if ((m->was[i >> 3] & bit) || !(info = u64(car + 0x20)) || u64(info + 0x60) != m->key) continue;
            place(car, w); w[0] -= m->at[0]; w[1] -= m->at[1]; d = w[0] * w[0] + w[1] * w[1]; if (!best || d < b) { best = car; b = d; }
        }
        if (best) { ((void (*)(uint64_t, uint64_t *, int))(g + AR_HANDLE))(best, m->got, 2); m->car = best; done(m, AR_DONE); }
        else if (now - m->t0 > 5000) done(m, AR_NOTSEEN);
    }
out:
    __atomic_store_n(&m->busy, 0, __ATOMIC_RELEASE);
}
