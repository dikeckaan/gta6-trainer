/* gta6-trainer: data-only trainer for GTA VI PPSA01547 01.003.001.
 * It never reads or writes the game's code. Every write goes to one small field of
 * an object that was reached through the game's own tables and checked just before. */
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/user.h>
#include <time.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include <ps5/mdbg.h>
#include "page.h"
#include "ptwalk_checked.h"
#include "cars.h"
#include "radio.h"
#include "keys.h"

#define PORT 6171
#define TICK_MS 25

/* image offsets, 01.003.001 */
#define A_FP1 0xA2A8638ull
#define V_FP1 0x61F9980ull
#define A_FP2 0xA2A8598ull
#define V_FP2 0x61F5780ull
#define A_PED 0xDBF8000ull
#define A_KINDS 0xDC0927Cull
#define A_TABLE 0xDC09288ull
#define A_COMPS 0xDC09298ull
#define A_POOL 0xDC092B0ull
#define KINDS 77u
#define PEDS 600u
#define PED_SIZE 0x100u
#define K_FLAGS 0x40u
#define VT_FLAGS 0xA0AA370ull
#define K_STAMINA 0x44u
#define VT_STAMINA 0xA0AA4E0ull
/* The car: its damage record appears in the pool of kind 24 at the first hit.
 * +0x68, +0x6C, +0x70 are damage from 0 (none) to 1 (wrecked). */
#define CAR_PTR 0xDC08030ull
#define CAR_POOLS 0xE68C4F8ull
#define CAR_VT 0x9F3B780ull
#define CAR_ROW 0x8B0u
#define CAR_DMG 0x68u
/* Damage flags: a 0x28 byte component, bit 0x10 at +0x10 is what SET_ENTITY_INVINCIBLE sets.
 * Unlimited ammo: one bit in the inventory object and one in the ped component.
 * All three from GronedWaffel/Caminos-GTA-6-Mod-Menu (GPL-3.0-or-later), places checked on 01.003.001. */
#define GROUP_PED 0xE68C4DCull
#define VT_DFLAG 0x9F3B810ull
#define DFLAG_BIT 0x10u
#define K_INV 0x26u
#define VT_INVC 0xA0A72F0ull
#define VT_INV 0xA07D4D0ull
#define INV_AMMO 0x44Eu
#define INV_CAP 0x3C4u
#define K_PEDC 0x0Fu
#define VT_PEDC 0xA0A6770ull
#define PEDC_AMMO 0x15D5u
/* Dead Eye: component 0x41, two objects at +0x70 and +0x78; bit 0x20 at +0xBC is "unlimited",
 * the first one holds the meter, an attribute like health, at +0x08 */
#define K_FOCUS 0x41u
#define VT_FOCUS 0xA0AA3B0ull
#define VT_FOC0 0xA2C4CA0ull
#define VT_FOC1 0xA2C5420ull
#define FOC_BIT 0x20u
#define K_WANTED 0x4Au
#define VT_WANTED 0xA0AA680ull
#define WANTED 0x5EF8u /* u32 points, u32 stars */
/* second table of the same 600 peds: health */
#define B_CAP 0xE68C4D8ull
#define B_TABLE 0xE68C4E8ull
#define B_COMPS 0xE68C4F8ull
#define B_KINDS 61u
#define K_HEALTH 24u
#define VT_HOLDER 0x9F3B780ull
#define VT_HEALTH 0xA263AA0ull
/* Health and stamina are the same kind of object, an attribute:
 *   +0x00 u32 capacity, u32 count; +0x08 pointer to records of 0x44 bytes;
 *   +0x44 floats: sum of the bases, maximum, sum of the caps, current.
 * Those four are only totals: the game works them out again from the records at every hit.
 * A record holds current/base/cap/scale, each scrambled with the key word after it
 * (scheme from firmanjml/gta6-web-menu, src/stamina.c). */
#define AT_TOTAL 0x44u
#define REC 0x44u
#define R_CUR 0x04u
#define R_BASE 0x0Cu
#define R_CAP 0x14u
#define R_SCALE 0x1Cu
#define HP_BIG 900000.f
#define ST_BIG 5000.f

/* flags 120 and 121 mark the two main characters; ordinary people have neither */
#define HERO_WORD 0x1Cu /* word 3 */
#define HERO_BITS 0x03000000u
/* ped flags 1049 and 540 in the bit array at +0x10 */
#define GOD_A 0x93u /* byte 3 of word 32 */
#define GOD_A_BIT 0x02u
#define GOD_B 0x53u /* byte 3 of word 16 */
#define GOD_B_BIT 0x10u

typedef struct { char u[45]; char message[3075]; } notify_t;
int sceKernelSendNotificationRequest(int, notify_t *, size_t, int);
int sceKernelGetAppInfo(pid_t, void *);

struct region { uint64_t s, e; int prot, type; };
static struct region *g_r; static unsigned g_nr;
static pid_t g_pid; static uint64_t g_base;
static char g_msg[160] = "Hazır";
typedef struct { uint64_t ped; uint32_t id; uint64_t flags, stamina, wanted, health, focus, dflag; } Char;
static Char g_p, g_q; /* the game's player pointer; the other main character */
static float g_low[2] = {-1.f, -1.f}; static unsigned g_hits[2]; /* lowest health seen, falls seen */
static int on_power, on_flip, on_ammo, on_carry, on_car, on_focus, on_god, on_stamina, on_health, on_wanted;

static unsigned g_writes, g_fail;

static void say(const char *m) {
    notify_t n; memset(&n, 0, sizeof n);
    snprintf(n.message, sizeof n.message, "%s", m);
    sceKernelSendNotificationRequest(0, &n, sizeof n, 0);
}
static int find_game(void) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t sz = 0; uint8_t *b, *p; g_pid = 0; g_base = 0;
    if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return -1;
    sz += sz / 4; if (!(b = malloc(sz))) return -1;
    if (sysctl(mib, 4, b, &sz, NULL, 0)) { free(b); return -1; }
    for (p = b; p < b + sz;) {
        struct kinfo_proc *k = (struct kinfo_proc *)p;
        if (k->ki_structsize <= 0) break;
        p += k->ki_structsize;
        if (strncmp(k->ki_comm, "eboot.bin", 9) || k->ki_pid <= 0) continue;
        uint8_t info[0x100]; memset(info, 0, sizeof info);
        if (sceKernelGetAppInfo(k->ki_pid, info)) continue;
        for (size_t i = 0; i + 9 <= sizeof info; i++) if (!memcmp(info + i, "PPSA01547", 9)) g_pid = k->ki_pid;
    }
    free(b);
    if (!g_pid) return -1;
    uint32_t h; intptr_t a;
    if (kernel_dynlib_handle(g_pid, "eboot.bin", &h)) { g_pid = 0; return -1; }
    a = kernel_dynlib_mapbase_addr(g_pid, h);
    if (a <= 0) { g_pid = 0; return -1; }
    g_base = (uint64_t)a; return 0;
}
static unsigned g_cost[2][3]; /* 0 the list of regions, 1 the look for the other character: how often, ms in all, longest */
static void cost(int k, unsigned from);
static int maps_read(void);
static unsigned now_ms(void);
static int load_maps(void) { unsigned t = now_ms(); int r = maps_read(); cost(0, t); return r; }
static int maps_read(void) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, (int)g_pid};
    size_t sz = 0; uint8_t *b, *p; unsigned cap = 0;
    free(g_r); g_r = NULL; g_nr = 0;
    if (sysctl(mib, 4, NULL, &sz, NULL, 0) || !sz) return -1;
    sz += sz / 4 + 4096; if (!(b = malloc(sz))) return -1;
    if (sysctl(mib, 4, b, &sz, NULL, 0)) { free(b); return -1; }
    for (p = b; p + offsetof(struct kinfo_vmentry, kve_path) <= b + sz;) {
        struct kinfo_vmentry *k = (struct kinfo_vmentry *)p;
        if (k->kve_structsize <= 0 || p + k->kve_structsize > b + sz) break;
        p += k->kve_structsize;
        if (g_nr == cap) { cap = cap ? cap * 2 : 512; struct region *n = realloc(g_r, cap * sizeof *n); if (!n) break; g_r = n; }
        g_r[g_nr++] = (struct region){k->kve_start, k->kve_end, k->kve_protection, k->kve_type};
    }
    free(b); return g_nr ? 0 : -1;
}
static const struct region *region(uint64_t a, uint64_t n) {
    for (unsigned i = 0; i < g_nr; i++) if (a >= g_r[i].s && a + n <= g_r[i].e && a + n > a) return &g_r[i];
    return NULL;
}
/* Code is never read. Data that can also run is: ps5debug opens the whole of the game's data for the piece in it (sp_in), and it stays so until the game is closed. */
static int rd(uint64_t a, void *o, size_t n) {
    const struct region *r = region(a, n);
    if (!r || !(r->prot & 1) || (r->prot & 6) == 4 || (r->type == KVME_TYPE_DEVICE && (r->prot != 3 || r->e - r->s < (16u << 20)))) return -1;
    return mdbg_copyout(g_pid, (intptr_t)a, o, n);
}
/* heap only: read/write, never executable, one of the game's large pools */
static int heap(uint64_t a, size_t n) {
    const struct region *r = region(a, n);
    return r && r->prot == 3 && r->type == KVME_TYPE_DEVICE && r->e - r->s >= (16u << 20) && a >= 0x1000000000ull && a < 0x1200000000ull;
}
static struct timespec g_t0;
static unsigned now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned)((t.tv_sec - g_t0.tv_sec) * 1000 + (t.tv_nsec - g_t0.tv_nsec) / 1000000); }
static void cost(int k, unsigned from) { unsigned d = now_ms() - from; g_cost[k][0]++; g_cost[k][1] += d; if (d > g_cost[k][2]) g_cost[k][2] = d; }
static int same_player(void) {
    uint64_t p; uint32_t id;
    return g_p.ped && !rd(g_base + A_PED, &p, 8) && p == g_p.ped && !rd(p + 0x9C, &id, 4) && id == g_p.id;
}
static int g_rc; /* why the last write was refused */
/* the second character: still the same entity in the same slot of the pool */
static int same_other(void) { uint32_t id; return g_q.ped && !rd(g_q.ped + 0x9C, &id, 4) && id == g_q.id; }
static int wr(uint64_t a, const void *v, size_t n) {
    uint8_t back[8], line[64]; size_t in = 64 - (a & 63); /* what is left of the line: a checked write stays in one */
    if (n > sizeof back || !heap(a & ~63ull, 64) || (n > in && !heap((a & ~63ull) + 64, 64)) || !same_player()) { g_rc = 100; g_fail++; return -1; }
    if (n > in) { int x = wr(a, v, in), y = x < 0 ? -1 : wr(a + in, (const uint8_t *)v + in, n - in); return y < 0 ? -1 : x | y; }
    for (int i = 0; i < 4; i++) { /* the line can change between the two reads: try again */
        if (rd(a & ~63ull, line, 64)) { g_rc = 101; break; }
        g_rc = ptwalk_write_checked((uint32_t)g_pid, a, v, n, line);
        if (g_rc != 9) break;
    }
    if (g_rc) { g_fail++; return -1; }
    g_writes++;
    return rd(a, back, n) || memcmp(back, v, n) ? 1 : 0;
}
static uint64_t component(uint64_t ped, uint32_t id, uint32_t kind, uint64_t vt, uint32_t min) {
    uint64_t tab, comps, h[2], c[2]; uint16_t i; uint32_t slot = id & 0x1FFFF;
    if (rd(g_base + A_TABLE, &tab, 8) || rd(g_base + A_COMPS, &comps, 8)) return 0;
    if (rd(tab + (uint64_t)(slot * KINDS + kind) * 2, &i, 2) || i == 0xFFFF) return 0;
    if (rd(comps + 16ull * kind, h, 16)) return 0;
    uint32_t st = (uint32_t)h[1]; if (st < min || st > 0x20000) return 0;
    uint64_t a = h[0] + (uint64_t)i * st;
    if (!heap(a, min) || rd(a, c, 16) || c[0] != g_base + vt || (c[1] & ~15ull) != ped) return 0;
    return a;
}
static uint64_t health(uint64_t ped, uint32_t id) {
    uint32_t n[2]; uint64_t tab, comps, h[2], c[2], y, x, v; uint16_t i;
    if (rd(g_base + B_CAP, n, 8) || n[0] != PEDS || n[1] != B_KINDS || rd(g_base + B_TABLE, &tab, 8) || rd(g_base + B_COMPS, &comps, 8)) return 0;
    if (rd(tab + (uint64_t)((id & 0x1FFFF) * B_KINDS + K_HEALTH) * 2, &i, 2) || i == 0xFFFF || rd(comps + 16ull * K_HEALTH, h, 16)) return 0;
    uint32_t st = (uint32_t)h[1]; if (st < 0x28 || st > 0x20000) return 0;
    uint64_t a = h[0] + (uint64_t)i * st;
    if (!heap(a, 0x28) || rd(a, c, 16) || c[0] != g_base + VT_HOLDER || c[1] != ped) return 0;
    if (rd(a + 0x20, &y, 8) || !heap(y, 0x70) || rd(y, &v, 8) || v != g_base + VT_HEALTH) return 0;
    if (rd(y + 0x68, &x, 8) || !heap(x, 0x60) || rd(x + 0x10, &v, 8) || v != y) return 0;
    return x;
}
static int attach(void) {
    uint64_t a, b;
    if (g_pid && !kill(g_pid, 0) && g_nr) return 0;
    memset(&g_p, 0, sizeof g_p); memset(&g_q, 0, sizeof g_q);
    if (find_game()) { snprintf(g_msg, sizeof g_msg, "Oyun açık değil"); return -1; }
    if (load_maps()) { g_pid = 0; snprintf(g_msg, sizeof g_msg, "Bellek haritası okunamadı"); return -1; }
    if (rd(g_base + A_FP1, &a, 8) || rd(g_base + A_FP2, &b, 8) || a != g_base + V_FP1 || b != g_base + V_FP2) {
        g_pid = 0; snprintf(g_msg, sizeof g_msg, "Oyun sürümü 01.003.001 değil ya da henüz yükleniyor"); return -1;
    }
    return 0;
}
static int comp_ok(uint64_t a, uint64_t vt) { uint64_t c[2]; return a && !rd(a, c, 16) && c[0] == g_base + vt && (c[1] & ~15ull) == g_p.ped; }
/* a character's records can appear after the character does, or move: look the lost ones up again, at most twice a second */
static void refresh(void) {
    static unsigned last; unsigned t = now_ms();
    if (last && t - last < 500) return;
    last = t ? t : 1;
    if (!comp_ok(g_p.stamina ? g_p.stamina - 0x18 : 0, VT_STAMINA)) { g_p.stamina = component(g_p.ped, g_p.id, K_STAMINA, VT_STAMINA, 0x70); if (g_p.stamina) g_p.stamina += 0x18; }
    if (!comp_ok(g_p.focus, VT_FOCUS)) g_p.focus = component(g_p.ped, g_p.id, K_FOCUS, VT_FOCUS, 0x80);
    if (!comp_ok(g_p.wanted, VT_WANTED)) g_p.wanted = component(g_p.ped, g_p.id, K_WANTED, VT_WANTED, WANTED + 8);
    if (!g_p.health) g_p.health = health(g_p.ped, g_p.id);
}
static int player_look(void);
static int player(void) { /* no character (the game loads): one look in 300 ms, not one for every caller */
    static unsigned miss; unsigned t = now_ms(); if (miss && t - miss < 300) return -1;
    int r = player_look(); miss = r ? t ? t : 1 : 0; return r;
}
static int player_look(void) {
    uint64_t pool, obj, ped; uint32_t n[2], id, kinds;
    if (attach()) return -1;
    if (same_player() && g_p.flags) { refresh(); return 0; }
    memset(&g_p, 0, sizeof g_p); memset(&g_q, 0, sizeof g_q);
    snprintf(g_msg, sizeof g_msg, "Karakter bekleniyor");
    if (load_maps()) return -1;
    if (rd(g_base + A_PED, &ped, 8) || !ped || !heap(ped, PED_SIZE) || rd(ped + 0x9C, &id, 4)) return -1;
    if ((id & 0x3E0000) != 0x60000 || (id & 0x1FFFF) >= PEDS) return -1;
    if (rd(g_base + A_KINDS, &kinds, 4) || kinds != KINDS || rd(g_base + A_POOL, &pool, 8) || rd(pool, &obj, 8) || rd(pool + 8, n, 8)) return -1;
    if (n[0] != PED_SIZE || n[1] != PEDS || obj + (uint64_t)(id & 0x1FFFF) * PED_SIZE != ped) return -1;
    g_p.ped = ped; g_p.id = id;
    g_p.flags = component(ped, id, K_FLAGS, VT_FLAGS, 0x128);
    g_p.stamina = component(ped, id, K_STAMINA, VT_STAMINA, 0x70); if (g_p.stamina) g_p.stamina += 0x18;
    g_p.focus = component(ped, id, K_FOCUS, VT_FOCUS, 0x80);
    g_p.wanted = component(ped, id, K_WANTED, VT_WANTED, WANTED + 8);
    g_p.health = health(ped, id);
    if (!g_p.flags) { memset(&g_p, 0, sizeof g_p); memset(&g_q, 0, sizeof g_q); snprintf(g_msg, sizeof g_msg, "Karakter kaydı doğrulanamadı"); return -1; }
    snprintf(g_msg, sizeof g_msg, "Oyuna bağlı");
    return 0;
}
/* looks for the other main character through the ped table; called about once a second */
static void other_look(void);
static void other(void) { /* not near: looked for once in 2 s, because it was asked 30 times a second and took half of the time */
    static unsigned miss; unsigned t = now_ms(); if (!g_p.flags || (same_other() && g_q.health) || (miss && t - miss < 2000)) return;
    other_look(); cost(1, t); miss = g_q.ped ? 0 : t ? t : 1;
}
static void other_look(void) {
    static uint16_t t[PEDS * KINDS]; uint64_t tab, comps, pool, obj, h[2], own; uint32_t w, id;
    if (!g_p.flags || (same_other() && g_q.health)) return;
    memset(&g_q, 0, sizeof g_q);
    if (rd(g_base + A_TABLE, &tab, 8) || rd(tab, t, sizeof t) || rd(g_base + A_COMPS, &comps, 8) || rd(comps + 16ull * K_FLAGS, h, 16)) return;
    if (rd(g_base + A_POOL, &pool, 8) || rd(pool, &obj, 8)) return;
    for (unsigned i = 0; i < PEDS; i++) {
        uint16_t x = t[i * KINDS + K_FLAGS]; if (x == 0xFFFF) continue;
        uint64_t c = h[0] + (uint64_t)x * (uint32_t)h[1], ped = obj + (uint64_t)i * PED_SIZE;
        if (ped == g_p.ped || !heap(c, 0x20) || rd(c + 8, &own, 8) || (own & ~15ull) != ped || rd(c + HERO_WORD, &w, 4) || !(w & HERO_BITS)) continue;
        if (!heap(ped, PED_SIZE) || rd(ped + 0x9C, &id, 4) || (id & 0x3E0000) != 0x60000 || (id & 0x1FFFF) != i) continue;
        Char q = {ped, id, component(ped, id, K_FLAGS, VT_FLAGS, 0x128), 0, 0, health(ped, id), 0, 0};
        if (q.flags && q.health) { g_q = q; return; }
    }
}
static int god_one(uint64_t flags, int want) {
    uint8_t a, b, na, nb; int r = 0;
    if (!flags || rd(flags + GOD_A, &a, 1) || rd(flags + GOD_B, &b, 1)) return -1;
    /* both bits are clear unless a trainer set them */
    if (want) { na = a | GOD_A_BIT; nb = b | GOD_B_BIT; }
    else { na = (uint8_t)(a & ~GOD_A_BIT); nb = (uint8_t)(b & ~GOD_B_BIT); }
    if (na != a) r |= wr(flags + GOD_A, &na, 1);
    if (nb != b) r |= wr(flags + GOD_B, &nb, 1);
    return r;
}
/* the damage flags of a character; found again when the record moved */
static uint64_t dflag(Char *c) {
    uint8_t g[0x40]; uint32_t kinds; uint64_t q[2], tab, pools, h[2]; uint16_t i; uint8_t t;
    if (c->dflag && !rd(c->dflag, q, 16) && q[0] == g_base + VT_DFLAG && (q[1] & ~15ull) == c->ped) return c->dflag;
    c->dflag = 0;
    if (!c->ped || rd(g_base + GROUP_PED, g, sizeof g)) return 0;
    memcpy(&kinds, g, 4); memcpy(&tab, g + 0x0C, 8); memcpy(&pools, g + 0x1C, 8); t = g[0x3B];
    if (kinds != B_KINDS || t >= B_KINDS || rd(tab + (uint64_t)((c->id & 0x1FFFF) * kinds + t) * 2, &i, 2) || i == 0xFFFF || rd(pools + 16ull * t, h, 16) || (uint32_t)h[1] != 0x28) return 0;
    uint64_t a = h[0] + (uint64_t)i * 0x28;
    if (!heap(a, 0x28) || rd(a, q, 16) || q[0] != g_base + VT_DFLAG || (q[1] & ~15ull) != c->ped) return 0;
    return c->dflag = a;
}
static int dflag_set(Char *c, int want) {
    uint64_t a = dflag(c); uint8_t v, n;
    if (!a || rd(a + 0x10, &v, 1)) return -1;
    n = want ? v | DFLAG_BIT : (uint8_t)(v & ~DFLAG_BIT);
    return n == v ? 0 : wr(a + 0x10, &n, 1);
}
static int dflag_on(Char *c) { uint64_t a = dflag(c); uint8_t v; return a && !rd(a + 0x10, &v, 1) && (v & DFLAG_BIT); }
static int god(int want) {
    if (player()) return -1;
    /* the character mark (GOD_A/GOD_B) makes the game drain Dead Eye 2.5 a second and refuse to start it: it stays
     * clear. The damage mark stops the damage and leaves Dead Eye alone (measured 2026-12-25, with controls). */
    other(); if (same_other()) { god_one(g_q.flags, 0); dflag_set(&g_q, want); }
    return god_one(g_p.flags, 0) | dflag_set(&g_p, want);
}
/* the two characters' inventories, with what they held before */
static struct { uint64_t ped, inv, pedc; uint8_t a0, p0; int32_t cap0[2]; int have_a, have_c; } g_inv[2];
static int inv_find(void) {
    uint64_t c, pc, inv, v; int k;
    if (player() || !(c = component(g_p.ped, g_p.id, K_INV, VT_INVC, 0x20)) || !(pc = component(g_p.ped, g_p.id, K_PEDC, VT_PEDC, 0x15D8))) return -1;
    if (rd(c + 0x18, &inv, 8) || !heap(inv, 0x450) || rd(inv, &v, 8) || v != g_base + VT_INV) return -1;
    for (k = 0; k < 2 && g_inv[k].ped != g_p.ped; k++) {}
    if (k == 2) for (k = 0; k < 2 && g_inv[k].ped; k++) {}
    if (k == 2) k = 0;
    if (g_inv[k].ped != g_p.ped || g_inv[k].inv != inv || g_inv[k].pedc != pc) { memset(&g_inv[k], 0, sizeof g_inv[k]); g_inv[k].ped = g_p.ped; g_inv[k].inv = inv; g_inv[k].pedc = pc; }
    return k;
}
static int inv_ok(int k) {
    uint64_t v, q[2];
    return g_inv[k].ped && !rd(g_inv[k].inv, &v, 8) && v == g_base + VT_INV && !rd(g_inv[k].pedc, q, 16) && q[0] == g_base + VT_PEDC && (q[1] & ~15ull) == g_inv[k].ped;
}
static int bit(uint64_t a, uint8_t m, int want) {
    uint8_t v, n; if (rd(a, &v, 1)) return -1;
    n = want ? v | m : (uint8_t)(v & ~m); return n == v ? 0 : wr(a, &n, 1);
}
static int ammo(int want) {
    int r = 0, k;
    if (!want) {
        if (inv_find() < 0) r = -1; /* cleared, not put back: what was there when it was switched on can be the mark a trainer before this one left */
        for (k = 0; k < 2; k++) if (inv_ok(k)) r |= bit(g_inv[k].inv + INV_AMMO, 1, 0) | bit(g_inv[k].pedc + PEDC_AMMO, 8, 0);
        return r;
    }
    if ((k = inv_find()) < 0) return -1;
    return bit(g_inv[k].inv + INV_AMMO, 1, 1) | bit(g_inv[k].pedc + PEDC_AMMO, 8, 1);
}
static int carry(int want) {
    int r = 0, k; int32_t c[2], big = 64;
    if (!want) {
        for (k = 0; k < 2; k++) if (g_inv[k].have_c) { if (inv_ok(k)) r |= wr(g_inv[k].inv + INV_CAP, &g_inv[k].cap0[0], 4) | wr(g_inv[k].inv + INV_CAP + 4, &g_inv[k].cap0[1], 4); g_inv[k].have_c = 0; }
        return r;
    }
    if ((k = inv_find()) < 0 || rd(g_inv[k].inv + INV_CAP, c, 8)) return -1;
    if (c[0] == big && c[1] == big) return 0;
    if (c[0] < 0 || c[0] > big || c[1] < 0 || c[1] > big) return -1;
    if (!g_inv[k].have_c) { g_inv[k].cap0[0] = c[0] == big ? 2 : c[0]; g_inv[k].cap0[1] = c[1] == big ? 2 : c[1]; g_inv[k].have_c = 1; }
    if (c[0] != big) r |= wr(g_inv[k].inv + INV_CAP, &big, 4);
    if (c[1] != big) r |= wr(g_inv[k].inv + INV_CAP + 4, &big, 4);
    return r;
}
static uint32_t rol(uint32_t x, unsigned c) { c &= 31; return c ? (x << c) | (x >> (32 - c)) : x; }
static uint32_t ror(uint32_t x, unsigned c) { return rol(x, 32 - (c & 31)); }
static uint32_t word(const uint8_t *r, unsigned o) { uint32_t v; memcpy(&v, r + o, 4); return v; }
static float fl(uint32_t b) { float f; memcpy(&f, &b, 4); return f; }
static uint32_t bits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
static float dec_cur(const uint8_t *r) { uint32_t k = ror(word(r, 0x08), 18); return fl(~rol(ror(word(r, R_CUR) ^ k, 16), (k & 15) + 2)); }
static float dec_base(const uint8_t *r) { uint32_t k = ror(word(r, 0x10), 18); return fl(~ror(rol(word(r, R_BASE) ^ k, (k & 15) + 3), 16)); }
static float dec_cap(const uint8_t *r) { uint32_t k = ror(word(r, 0x18), 17); return fl(~rol(ror(word(r, R_CAP) ^ k, 16), (k & 15) + 4)); }
static float dec_scale(const uint8_t *r) { uint32_t k = ror(word(r, 0x20), 17); return fl(~ror(rol(word(r, R_SCALE) ^ k, (k & 15) + 5), 16)); }
static uint32_t enc_cur(const uint8_t *r, float v) { uint32_t k = ror(word(r, 0x08), 18); return rol(ror(~bits(v), (k & 15) + 2), 16) ^ k; }
static uint32_t enc_base(const uint8_t *r, float v) { uint32_t k = ror(word(r, 0x10), 18); return ror(rol(~bits(v), 16), (k & 15) + 3) ^ k; }
static uint32_t enc_cap(const uint8_t *r, float v) { uint32_t k = ror(word(r, 0x18), 17); return rol(ror(~bits(v), (k & 15) + 4), 16) ^ k; }
static float full(const uint8_t *r) { float v = dec_base(r) * dec_scale(r), c = dec_cap(r); return v > c ? c : v; }

typedef struct { uint64_t at, arr; unsigned n, best; uint8_t r[8][REC]; float t[4], cur, max; } Attr;
/* reads an attribute and checks that every record decodes to sane numbers */
static int attr_read(uint64_t at, Attr *a) {
    uint32_t n[2]; float top = -1.f;
    memset(a, 0, sizeof *a); a->at = at;
    if (!at || rd(at, n, 8) || n[1] < 1 || n[1] > 8 || n[0] < n[1] || n[0] > 64 || rd(at + 8, &a->arr, 8) || !heap(a->arr, n[1] * REC)) return -1;
    a->n = n[1];
    if (rd(a->arr, a->r, a->n * REC) || rd(at + AT_TOTAL, a->t, 16)) return -1;
    for (unsigned i = 0; i < a->n; i++) {
        float c = dec_cur(a->r[i]), b = dec_base(a->r[i]), k = dec_cap(a->r[i]), s = dec_scale(a->r[i]);
        if (!(c >= 0.f && c < 1e7f) || !(b >= 0.f && b < 1e6f) || !(k >= 0.f && k < 1e6f) || !(s >= 0.f && s <= 10.f)) return -1;
        a->cur += c; a->max += full(a->r[i]); if (k > top) { top = k; a->best = i; }
    }
    return 0;
}
static int put(uint64_t a, uint32_t now, uint32_t v) { return now == v ? 0 : wr(a, &v, 4); }
/* every record's current part back to its full value; never on a dead character */
static int attr_fill(Attr *a, int from_zero) {
    int r = 0; if (a->cur <= 0.f && !from_zero) return -1;
    for (unsigned i = 0; i < a->n; i++) if (dec_cur(a->r[i]) < full(a->r[i]) * 0.99f) r |= put(a->arr + i * REC + R_CUR, word(a->r[i], R_CUR), enc_cur(a->r[i], full(a->r[i])));
    if (a->t[3] < a->max * 0.99f || a->t[3] > a->max * 1.01f) r |= wr(a->at + AT_TOTAL + 12, &a->max, 4);
    return r;
}
typedef struct { float big, base0, cap0; } Boost; /* base0/cap0: the character's own record */
static Boost g_hp = {HP_BIG, 50.5f, 150.5f}, g_hq = {HP_BIG, 50.5f, 150.5f}, g_st = {ST_BIG, 26.f, 52.f};
static int attr_boost(uint64_t at, Boost *o, int want) {
    Attr a; if (attr_read(at, &a) || a.cur <= 0.f) return -1;
    uint8_t *r = a.r[a.best]; uint64_t ra = a.arr + a.best * REC; float b = dec_base(r), c = dec_cap(r), nb = want ? o->big : o->base0, nc = want ? o->big : o->cap0; int res = 0;
    if (want && b < 1000.f) {
        float sum = 0; for (unsigned i = 0; i < a.n; i++) sum += dec_base(a.r[i]);
        /* the records must add up to the game's own total, or to the one it had worked out while this was on */
        float ours = sum - b + o->big;
        if ((sum < a.t[0] - 1.f || sum > a.t[0] + 1.f) && (ours < a.t[0] - 1.f || ours > a.t[0] + 1.f)) return -1;
        o->base0 = b; o->cap0 = c;
    }
    if (!want && b < 1000.f) return 0;
    res |= put(ra + R_CAP, word(r, R_CAP), enc_cap(r, nc)) | put(ra + R_BASE, word(r, R_BASE), enc_base(r, nb));
    if (res < 0 || attr_read(at, &a)) return -1;
    float t[2] = {a.max, a.max}, cur = full(a.r[a.best]); r = a.r[a.best];
    if (!want) {
        float sum = 0; t[1] = 0;
        for (unsigned i = 0; i < a.n; i++) { t[1] += dec_cap(a.r[i]); sum += dec_base(a.r[i]); }
        if (a.t[0] < sum - 0.5f || a.t[0] > sum + 0.5f) res |= wr(at + AT_TOTAL, &sum, 4);
    }
    if (dec_cur(r) < cur * 0.9f || dec_cur(r) > cur * 1.01f) res |= put(ra + R_CUR, word(r, R_CUR), enc_cur(r, cur));
    if (a.t[1] < t[0] * 0.99f || a.t[1] > t[0] * 1.01f || a.t[2] < t[1] * 0.99f || a.t[2] > t[1] * 1.01f)
        res |= wr(at + AT_TOTAL + 4, &t[0], 4) | wr(at + AT_TOTAL + 8, &t[1], 4);
    if (a.t[3] < t[0] * 0.9f || a.t[3] > t[0] * 1.01f) res |= wr(at + AT_TOTAL + 12, &t[0], 4);
    return res;
}
/* the last falls in health: milliseconds since the trainer started, character, before, after */
static struct { unsigned ms, who; float a, b; } g_log[12]; static unsigned g_nlog;
static void note(int i, uint64_t at) {
    static float last[2] = {-1.f, -1.f}; Attr a;
    if (attr_read(at, &a)) return;
    if (last[i] >= 0.f && a.cur < last[i] - 0.5f && a.max > 0.f) { g_hits[i]++; g_log[g_nlog % 12].ms = now_ms(); g_log[g_nlog % 12].who = (unsigned)i; g_log[g_nlog % 12].a = last[i]; g_log[g_nlog++ % 12].b = a.cur; if (g_low[i] < 0.f || a.cur < g_low[i]) g_low[i] = a.cur; }
    last[i] = a.cur;
}
static int tank(int want) {
    if (player()) return -1;
    other(); if (same_other()) attr_boost(g_q.health, &g_hq, want);
    return attr_boost(g_p.health, &g_hp, want);
}
static int stamina(int want) { return player() ? -1 : attr_boost(g_p.stamina, &g_st, want); }
static int focus_objs(uint64_t *f) {
    uint64_t v;
    if (!g_p.focus || rd(g_p.focus + 0x70, f, 16)) return -1;
    if (!heap(f[0], 0xC0) || !heap(f[1], 0xC0) || rd(f[0], &v, 8) || v != g_base + VT_FOC0 || rd(f[1], &v, 8) || v != g_base + VT_FOC1) return -1;
    return 0;
}
static int focus(int want) {
    uint64_t f[2]; Attr a; int r;
    if (player() || focus_objs(f)) return -1;
    /* the "unlimited" bit kept Dead Eye from starting on 01.003.001: it stays clear, the meter is refilled */
    r = bit(f[0] + 0xBC, FOC_BIT, 0) | bit(f[1] + 0xBC, FOC_BIT, 0);
    if (want && !attr_read(f[0] + 8, &a) && a.max > 0.f && a.cur < a.max - 0.04f) r |= attr_fill(&a, 1); /* the game takes about 2.5 a second, all the time */
    return r;
}
static uint64_t g_car, g_row; static float g_dmg[3], g_peak[3]; static unsigned g_fix;
/* the damage record of the car the player sits in; 0 when on foot or not hit yet */
/* cars nearby get the invincibility bit before the player gets in: the record the bit lives in
 * exists on every parked car and is dropped, once it holds nothing, when the player takes the car */
#define GUARD 48
static struct { uint64_t rec, own; } g_guard[GUARD]; static int g_carflag; static unsigned g_lost, g_kept;
static int rec_ok(uint64_t rec, uint64_t own) { uint64_t q[2]; return !rd(rec, q, 16) && q[0] == g_base + VT_DFLAG && (q[1] & ~15ull) == own; }
static float dist2(uint64_t a, uint64_t b) {
    float p[4], q[4], d[3]; int16_t s[2], t[2]; if (rd(a + 0x70, p, 16) || rd(b + 0x70, q, 16)) return 1e12f;
    memcpy(s, p + 3, 4); memcpy(t, q + 3, 4); /* a place is x, y inside a 32 m square, z, and the square's two numbers */
    d[0] = (float)(s[0] - t[0]) * 32.f + p[0] - q[0]; d[1] = (float)(s[1] - t[1]) * 32.f + p[1] - q[1]; d[2] = p[2] - q[2];
    return d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
}
/* a car taken from traffic has no record. One is not made up: the record of a parked car that is far away and
 * holds nothing, or only its own bit (4), is handed over, table entry and owner together, so the pool's own
 * bookkeeping stays right and the game frees the slot with whichever car holds it. */
#define V_KINDS 63u
#define VEHS 700u
static unsigned g_lent, g_lentbad, g_donors;
static int veh_index(uint64_t v, uint32_t *n) {
    uint32_t id; if (!heap(v, 0x100) || rd(v + 0x9C, &id, 4) || (id & 0x3E0000) != 0x40000 || (id & 0x1FFFF) >= VEHS) return -1;
    *n = id & 0x1FFFF; return 0;
}
static int lend(uint64_t car, uint64_t donor, uint64_t rec, uint32_t slot, const uint8_t *g) {
    uint32_t kinds, ci, di, v, on = DFLAG_BIT; uint64_t tab, q[2]; uint16_t a, d, none = 0xFFFF, s16 = (uint16_t)slot;
    memcpy(&kinds, g, 4); memcpy(&tab, g + 0x0C, 8);
    if (kinds != V_KINDS || g[0x3B] >= V_KINDS || slot >= 0xFFFF || car == donor || veh_index(car, &ci) || veh_index(donor, &di)) return -1;
    if (car - ci * 0x100ull != donor - di * 0x100ull) return -1;
    uint64_t ta = tab + ((uint64_t)ci * kinds + g[0x3B]) * 2, td = tab + ((uint64_t)di * kinds + g[0x3B]) * 2;
    if (!heap(ta, 2) || !heap(td, 2) || rd(ta, &a, 2) || rd(td, &d, 2) || a != none || d != s16) return -1;
    if (rd(rec, q, 16) || q[0] != g_base + VT_DFLAG || q[1] != donor || rd(rec + 0x10, &v, 4) || (v & ~4u)) return -1;
    if (wr(td, &none, 2)) return -1;
    if (wr(rec + 8, &car, 8)) { wr(td, &s16, 2); return -1; }
    if (wr(rec + 0x10, &on, 4) || wr(ta, &s16, 2)) { wr(rec + 8, &donor, 8); wr(rec + 0x10, &v, 4); wr(td, &s16, 2); return -1; }
    return 0;
}
static void guard(int want) {
    static unsigned last; static uint8_t buf[0x28 * 100]; uint8_t g[0x40], v; uint64_t pools, h[2], car = 0, drec = 0, down = 0; uint32_t dslot = 0; float best = 60.f * 60.f; unsigned donors = 0;
    if (player()) return;
    if (want && last && now_ms() - last < 250) return;
    last = now_ms() | 1; rd(g_base + CAR_PTR, &car, 8);
    for (int k = 0; k < GUARD; k++) if (g_guard[k].rec) {
        if (!rec_ok(g_guard[k].rec, g_guard[k].own)) { if (g_guard[k].own == car) g_lost++; g_guard[k].rec = 0; continue; }
        if (!want || (g_guard[k].own != car && dist2(g_guard[k].own, g_p.ped) > 80.f * 80.f)) { bit(g_guard[k].rec + 0x10, DFLAG_BIT, 0); g_guard[k].rec = 0; }
    }
    g_carflag = 0;
    if (!want || rd(g_base + GROUP_PED - 0x238, g, sizeof g)) return;
    memcpy(&pools, g + 0x1C, 8); if (g[0x3B] > 100 || rd(pools + 16ull * g[0x3B], h, 16) || (uint32_t)h[1] != 0x28) return;
    for (unsigned i = 0; i < 12; i++) {
        uint64_t at = h[0] + (uint64_t)i * sizeof buf;
        if (!heap(at, sizeof buf) || rd(at, buf, sizeof buf)) goto scanned;
        for (unsigned j = 0; j < 100; j++) {
            uint64_t q[2], own, rec = at + j * 0x28u; uint32_t id; memcpy(q, buf + j * 0x28u, 16); v = buf[j * 0x28u + 0x10];
            if (q[0] != g_base + VT_DFLAG) { if (q[0]) goto scanned; continue; }
            own = q[1] & ~15ull; if (!own || !heap(own, 0x100) || rd(own + 0x9C, &id, 4) || (id & 0x3E0000) != 0x40000) continue;
            if (own == car && (v & DFLAG_BIT)) { g_carflag = 1; g_kept++; }
            uint32_t all; memcpy(&all, buf + j * 0x28u + 0x10, 4);
            if (!(all & ~4u) && own != car && q[1] == own) { float x = dist2(own, g_p.ped); if (x > 60.f * 60.f && x < 1e11f) { donors++; if (x > best) { best = x; drec = rec; down = own; dslot = i * 100 + j; } } }
            if ((v & DFLAG_BIT) || (own != car && dist2(own, g_p.ped) > 25.f * 25.f)) continue;
            for (int k = 0; k < GUARD; k++) if (!g_guard[k].rec) { if (rec_ok(rec, own) && !bit(rec + 0x10, DFLAG_BIT, 1)) { g_guard[k].rec = rec; g_guard[k].own = own; if (own == car) g_carflag = 1; } break; }
        }
    }
scanned:
    g_donors = donors;
    static uint64_t tried; static unsigned tries; uint32_t ci;
    if (car != tried) { tried = car; tries = 0; }
    if (!g_carflag && car && drec && tries < 4 && !veh_index(car, &ci) && dist2(car, g_p.ped) < 12.f * 12.f) {
        tries++;
        if (!lend(car, down, drec, dslot, g)) { g_carflag = 1; g_lent++; for (int k = 0; k < GUARD; k++) if (!g_guard[k].rec) { g_guard[k].rec = drec; g_guard[k].own = car; break; } } else g_lentbad++;
    }
}
static uint64_t car_row(void) {
    static unsigned last; uint64_t v = 0, q[2], h[2], pools; uint32_t id;
    if (player() || rd(g_base + CAR_PTR, &v, 8) || !v || !heap(v, 0x100)) { g_car = g_row = 0; return 0; }
    if (v != g_car) { g_car = v; g_row = 0; last = 0; memset(g_peak, 0, sizeof g_peak); }
    if (g_row && !rd(g_row, q, 16) && q[0] == g_base + CAR_VT && q[1] == v) return g_row;
    g_row = 0;
    if (last && now_ms() - last < 300) return 0;
    last = now_ms() | 1;
    if (rd(v + 0x9C, &id, 4) || (id & 0x3E0000) != 0x40000 || rd(g_base + CAR_POOLS, &pools, 8) || rd(pools + 16 * 24, h, 16) || (uint32_t)h[1] != CAR_ROW) return 0;
    for (unsigned i = 0; i < 600; i++) {
        uint64_t a = h[0] + (uint64_t)i * CAR_ROW;
        if (!heap(a, CAR_ROW) || rd(a, q, 16)) break;
        if (q[0] == g_base + CAR_VT && q[1] == v) return g_row = a;
    }
    return 0;
}
static void guard_sweep(void) { /* cars that a trainer before this one marked: those with that mark and nothing else */
    static uint8_t buf[0x28 * 100]; uint8_t g[0x40]; uint64_t pools, h[2]; if (player() || rd(g_base + GROUP_PED - 0x238, g, sizeof g)) return;
    memcpy(&pools, g + 0x1C, 8); if (g[0x3B] > 100 || rd(pools + 16ull * g[0x3B], h, 16) || (uint32_t)h[1] != 0x28) return;
    for (unsigned i = 0; i < 12; i++) {
        uint64_t at = h[0] + (uint64_t)i * sizeof buf; if (!heap(at, sizeof buf) || rd(at, buf, sizeof buf)) return;
        for (unsigned j = 0; j < 100; j++) {
            uint64_t q[2], own; uint32_t all, id; memcpy(q, buf + j * 0x28u, 16); memcpy(&all, buf + j * 0x28u + 0x10, 4); own = q[1] & ~15ull;
            if (q[0] == g_base + VT_DFLAG && (all & ~4u) == DFLAG_BIT && own && heap(own, 0x100) && !rd(own + 0x9C, &id, 4) && (id & 0x3E0000) == 0x40000) bit(at + j * 0x28u + 0x10, DFLAG_BIT, 0);
        }
    }
}
static int car(int want) {
    uint64_t r = car_row(); int res = 0; memset(g_dmg, 0, sizeof g_dmg);
    if (!r || rd(r + CAR_DMG, g_dmg, 12)) return 0;
    for (int i = 0; i < 3; i++) {
        float f = g_dmg[i], z = 0.f;
        if (!(f >= 0.f && f <= 1.f)) return -1;
        if (f > g_peak[i]) g_peak[i] = f;
        if (want && i != 1 && f > 0.f && f < 1.f) { /* the middle one is the share of burst tyres, worked out by the game */ res |= wr(r + CAR_DMG + 4u * (unsigned)i, &z, 4); g_fix++; }
    }
    return res;
}
static int heal(void) {
    Attr a; if (player()) return -1;
    other(); if (same_other() && !attr_read(g_q.health, &a)) attr_fill(&a, 0);
    return attr_read(g_p.health, &a) ? -1 : attr_fill(&a, 0);
}
/* both characters: the one not played kept its own stars. The u32 at +0x5F04 (6) looks like the highest level,
 * but the game writes it back with every new crime, so setting it to 0 does not help. */
static int wanted_one(uint64_t rec) {
    uint32_t w[2], z[2] = {0, 0};
    if (!rec || rd(rec + WANTED, w, 8) || w[1] > 6) return -1;
    return w[0] | w[1] ? wr(rec + WANTED, z, 8) : 0;
}
static int no_wanted(void) {
    int r; if (player()) return -1;
    r = wanted_one(g_p.wanted); other();
    if (same_other()) { if (!g_q.wanted) g_q.wanted = component(g_q.ped, g_q.id, K_WANTED, VT_WANTED, WANTED + 8); wanted_one(g_q.wanted); }
    return r;
}
/* The search that stays after the stars are gone: component 0x4A keeps the game clock (ms) at +0x56B0, three areas of 0x1E0 bytes from
 * +0x56C0 (end of the search at +0x1CC) and three blocks of 24 records of 0x170 bytes from +0x5F80 (end at +0x10+0xC0). Only the end
 * times are brought forward to a second from now; the game closes the search itself. */
/* An area that still holds the description of the player (+0x1B0 state, +0x118.. car, +0x168 clothes, times) gets the values of an
 * untouched area of the same component; only with no stars and no points. A record of an old crime loses its two "active" marks. */
static const uint16_t AREA_F[] = {0x1B0, 0x1CC, 0x118, 0x11C, 0x168, 0x78, 0xD8, 0x104, 0x10C, 0x1B4, 0x1B8, 0x1C4, 0x1C8};
static int area_reset(uint64_t rec) {
    static uint8_t a[3][0x1E0]; uint32_t v, w[2]; int c = -1, r = 0;
    if (rd(rec + WANTED, w, 8) || w[0] || w[1]) return -2;
    for (int i = 0; i < 3; i++) if (rd(rec + 0x56C0 + 0x1E0ull * (unsigned)i, a[i], 0x1E0)) return -1;
#define AF(i, o) (memcpy(&v, a[i] + (o), 4), v)
    for (int i = 2; i >= 0 && c < 0; i--) {
        uint32_t t0 = AF(i, 0x78);
        if (t0 && !AF(i, 0x1B0) && !AF(i, 0x1CC) && !AF(i, 0x118) && !AF(i, 0x11C) && !AF(i, 0x168) && AF(i, 0xD8) == t0 && AF(i, 0x104) == t0 && AF(i, 0x10C) == t0
            && AF(i, 0x1B4) == t0 && AF(i, 0x1B8) == t0 && AF(i, 0x1C4) == t0 && AF(i, 0x1C8) == t0) c = i;
    }
    if (c < 0) return -3;
    for (int i = 0; i < 3; i++) for (unsigned k = 0; k < sizeof AREA_F / sizeof *AREA_F; k++) {
        uint32_t n = AF(c, AREA_F[k]);
        if (AF(i, AREA_F[k]) != n) r |= wr(rec + 0x56C0 + 0x1E0ull * (unsigned)i + AREA_F[k], &n, 4);
    }
#undef AF
    return r;
}
static int marks_off(uint64_t rec) {
    uint32_t n, m, z = 0; int r = 0;
    for (int k = 0; k < 3; k++) {
        uint64_t b = rec + 0x5F80 + 0x2290ull * (unsigned)k;
        if (rd(b, &n, 4)) return -1;
        if ((n & 0xFF) != 24) continue; /* the next byte is a counter of the game, not part of the size */
        for (int i = 0; i < 24; i++) {
            uint64_t e = b + 0x10 + 0x170ull * (unsigned)i;
            if (rd(e + 0x64, &m, 4)) return -1;
            if (m && !(m & ~0x10001u)) r |= wr(e + 0x64, &z, 4) | wr(e + 0x38, &z, 4);
        }
    }
    return r;
}
/* +0x5680/+0x5684: -1 while the police see the player, two times (?) once the stars start to cool down; they stay as they were when the
 * stars are taken away in the middle of it. Back to the game's own -1, only with no stars and no points. */
static int timer_off(uint64_t rec) {
    float f[2]; uint32_t w[2]; static const float none[2] = {-1.f, -1.f};
    if (rd(rec + WANTED, w, 8) || rd(rec + 0x5680, f, 8)) return -1;
    if (w[0] || w[1] || (f[0] == -1.f && f[1] == -1.f)) return 0;
    if (!(f[0] >= -1.f && f[0] < 100000.f && f[1] >= -1.f && f[1] < 100000.f)) return -4;
    return wr(rec + 0x5680, none, 8);
}
static int cool_one(uint64_t rec, int what) {
    uint32_t now, t, n; int r = 0;
    if (!rec || rd(rec + 0x56B0, &now, 4) || !now || now > 0x7F000000u) return -1;
    if (what & 1) for (int i = 0; i < 3; i++) {
        uint64_t a = rec + 0x56C0 + 0x1E0ull * (unsigned)i + 0x1CC;
        if (rd(a, &t, 4)) return -1;
        if (t > now + 1000 && t < now + 7200000u) { t = now + 1000; r |= wr(a, &t, 4); }
    }
    if (what & 2) for (int k = 0; k < 3; k++) {
        uint64_t b = rec + 0x5F80 + 0x2290ull * (unsigned)k;
        if (rd(b, &n, 4)) return -1;
        if ((n & 0xFF) != 24) continue; /* the next byte is a counter of the game, not part of the size */
        for (int i = 0; i < 24; i++) {
            uint64_t a = b + 0x10 + 0x170ull * (unsigned)i + 0xC0;
            if (rd(a, &t, 4)) return -1;
            if (t > now + 1000 && t < now + 7200000u) { t = now + 1000; r |= wr(a, &t, 4); }
        }
    }
    if (what & 4) r |= area_reset(rec);
    if (what & 8) r |= marks_off(rec);
    if (what & 16) r |= timer_off(rec);
    return r;
}
static int cool(int what) {
    int r; if (player()) return -1;
    r = cool_one(g_p.wanted, what); other(); if (same_other() && g_q.wanted) cool_one(g_q.wanted, what);
    return r;
}
/* Taking the stars away makes the game start a search of about 35 minutes in area 0 (measured 2026-12-25), the cooldown that never
 * ended: while the stars are kept at zero it is taken back at once, the records of the crimes once a second. */
static void search_off(void) {
    static uint32_t last; uint32_t v = 0, w = 0;
    for (int i = 0; i < 3 && g_p.wanted; i++) if (!rd(g_p.wanted + 0x56C0 + 0x1E0ull * (unsigned)i + 0x1B0, &w, 4)) v |= w;
    if (!v && (uint32_t)now_ms() - last < 1000) return;
    last = (uint32_t)now_ms(); cool(31);
}
/* a car on its roof or side is hopped up and turned in the air: only the speed and spin of its physics body
 * are written, the game does the moving. Body: component 0x32 +0xC0; +0x88 mass, +0xB0 inertia along the
 * car's axes, +0x130 momentum, +0x140 angular momentum, +0x180 speed, +0x190 spin, +0x1A0 right/front/up. */
#define VA_COUNT 0xDBF7FB0ull
#define VA_CAP 0xDBF7FC0ull
#define VA_ROWS 0xDBF7FD0ull
#define VA_POOLS 0xDBF7FE0ull
#define VA_KINDS 51u
#define VT_K32 0xA1DF660ull
#define VT_BODY 0xA1E0140ull
static unsigned g_flips, g_flipok; static float g_upz = 2.f;
static uint64_t body(uint64_t car) {
    uint32_t n, k, cap; uint64_t rows, pools, h[2], q[3], c, b; uint16_t x;
    if (veh_index(car, &n) || rd(g_base + VA_COUNT, &k, 4) || rd(g_base + VA_CAP, &cap, 4) || k != VA_KINDS || cap != VEHS) return 0;
    if (rd(g_base + VA_ROWS, &rows, 8) || rd(g_base + VA_POOLS, &pools, 8) || rd(rows + ((uint64_t)n * k + 0x32) * 2, &x, 2) || x == 0xFFFF || rd(pools + 16 * 0x32, h, 16)) return 0;
    c = h[0] + (uint64_t)x * (uint32_t)h[1];
    if ((uint32_t)h[1] < 0xC8 || !heap(c, 0xC8) || rd(c, q, 16) || q[0] != g_base + VT_K32 || (q[1] & ~15ull) != car || rd(c + 0xC0, &b, 8)) return 0;
    if (!heap(b, 0x220) || (b & 15) || rd(b, q, 24) || q[0] != g_base + VT_BODY || q[2] != car) return 0;
    return b;
}
static float root(float x) { return __builtin_sqrtf(x); }
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static int put3(uint64_t a, const float *v) { return wr(a, v, 8) | wr(a + 8, v + 2, 4); }
/* The speed the solver really works with: body +0x40 -> instance (vt, +0x40 = car) +0x20 -> solver body (vt, +8 = instance, +0x28 mass);
 * +0xD0/+0xE0 speed and turning, +0x150/+0x160 and +0x170/+0x180 the same before and after a step. The collider only copies it. */
#define VT_INST 0xA311010ull
#define VT_SOLV 0xA302858ull
#define VT_SOLV2 0xA3029B8ull
static uint64_t solver(uint64_t car, uint64_t b, float m) {
    uint64_t e, g, q[2], c; float gm;
    if (rd(b + 0x40, &e, 8) || !heap(e, 0x60) || (e & 15) || rd(e, q, 8) || q[0] != g_base + VT_INST || rd(e + 0x40 + 8, &c, 8) || c != car) return 0;
    if (rd(e + 0x20, &g, 8) || !heap(g, 0x260) || (g & 15) || rd(g, q, 16) || (q[0] != g_base + VT_SOLV && q[0] != g_base + VT_SOLV2) || q[1] != e || rd(g + 0x28, &gm, 4)) return 0;
    return gm > m * 0.9f && gm < m * 1.1f ? g : 0;
}
static uint64_t g_solv; static int g_solvok;
/* +0x10 counts how long the body has been at rest; once it is full (1000) the solver throws away any speed it is given. */
static int drive(int at, const float *v) { int r = 0; uint32_t o = 0; if (!g_solv) return 0; if (!rd(g_solv + 0x10, &o, 4) && o && o <= 1000) { o = 0; r = wr(g_solv + 0x10, &o, 4); } for (int i = 0; i < 3; i++) r |= put3(g_solv + (uint64_t)(i ? 0x130 + 0x20 * i : 0xD0) + (uint64_t)at, v); return r; }
/* Police: what follows the player is not the stars but a law incident (pool at VA_LAW: base, u32 size, u32 count, +0x20 generations,
 * +0x28 mask; a live slot has generation & mask == mask). +0x2A78 is the suspect's entity number, and the incident copies his place
 * many times a second. A suspect who is gone is an everyday case for the game, so the number is replaced by "nobody" (0x1FFFF). */
#define VA_LAW 0xCC90020ull
#define VT_LAW 0xA2D2A90ull
#define LAW_SIZE 0xB2B0u
#define LAW_MAX 42u
static int on_law, g_laws, g_lawlive = -1;
static void law(void) {
    uint64_t pool, base, gens, vt; uint32_t h[2], mask, g[LAW_MAX], who, a = 0, c = 0; int live = 0;
    if (player() || rd(g_p.ped + 0x9C, &a, 4) || (same_other() && rd(g_q.ped + 0x9C, &c, 4))) return;
    if (rd(g_base + VA_LAW, &pool, 8) || !heap(pool, 0x40) || rd(pool, &base, 8) || rd(pool + 8, h, 8) || h[0] != LAW_SIZE || h[1] != LAW_MAX || !heap(base, (uint64_t)LAW_SIZE * LAW_MAX)
        || rd(pool + 0x20, &gens, 8) || !heap(gens, sizeof g) || rd(pool + 0x28, &mask, 4) || !mask || rd(gens, g, sizeof g)) { g_lawlive = -1; return; }
    for (uint32_t i = 0; i < LAW_MAX; i++) {
        uint64_t e = base + (uint64_t)i * LAW_SIZE; if (~g[i] & mask) continue;
        live++; if (rd(e, &vt, 8) || vt != g_base + VT_LAW || rd(e + 0x2A78, &who, 4) || (who & 0x3E0000u) != 0x60000u || (who != a && who != c)) continue;
        who = 0x1FFFFu; if (!wr(e + 0x2A78, &who, 4)) g_laws++;
    }
    g_lawlive = live;
}
static int g_roll, g_rolls, g_fast; /* g_roll: /api/roll tips the standing car over once, to see the correction work; g_fast: a turn is under way */
#include "tip.h"
/* The pose the physics goes by is the instance's own (+0x50 right, +0x60 forward, +0x70 up, +0x80 place, 16 bytes each); all
 * other copies are written over from it. A car that has come to rest on its side or roof is raised and turned there in small
 * steps, speed held at zero, then let go. Every step starts from the pose just read, so a lost write only costs a step. */
typedef struct { uint64_t car; unsigned since, start, last, rest, wait_ms; float z0, upz; int over; } turn_t;
static turn_t g_mine, g_test; static uint64_t g_testcar; static int g_testroll;
static int flip_one(turn_t *T, uint64_t car, int *roll, float far) {
    uint64_t b, e; float d[0x170 / 4], M[16]; unsigned t = now_ms() | 1; const float zero[3] = {0, 0, 0};
    if (T->car != car) { memset(T, 0, sizeof *T); T->car = car; }
    T->upz = 2.f; g_solv = 0;
    if (!car || !(b = body(car)) || dist2(car, g_p.ped) > far * far || rd(b + 0x80, d, sizeof d) || !(g_solv = solver(car, b, d[2])) || rd(b + 0x40, &e, 8) || rd(e + 0x50, M, sizeof M)) { T->since = T->start = 0; return 0; }
    const float *v = d + 0x100 / 4, *w = d + 0x110 / 4, *up = M + 8; float high = d[2] > 4000.f ? 1.6f : 1.f;
    if (!upright(M) || !(d[2] > 50.f && d[2] < 200000.f) || !(dot(v, v) < 40000.f) || !(dot(w, w) < 10000.f)) { T->since = T->start = 0; return 0; }
    T->upz = up[2];
    if (T->start) {
        int done = (T->over ? up[2] < -0.96f : up[2] > 0.985f) && M[14] - T->z0 > high * 0.7f;
        if (done || t - T->start > 2000) {
            drive(0, zero); drive(0x10, zero); if (!T->over) g_flipok += done;
            T->rest = t; T->wait_ms = done ? 1500 : 500; T->start = T->since = 0; return 1;
        }
        if (t - T->last < 8) return 1;
        T->last = t; tip(M, 0.045f, T->over); if (M[14] < T->z0 + high) M[14] += 0.05f;
        drive(0, zero); drive(0x10, zero); for (int i = 0; i < 4; i++) put3(e + 0x50 + 16u * (unsigned)i, M + 4 * i);
        return 1;
    }
    int slow = dot(v, v) < 25.f && dot(w, w) < 4.f;
    if (*roll && slow && up[2] > 0.9f) { *roll = 0; g_rolls++; T->over = 1; T->start = t; T->z0 = M[14]; return 1; }
    if (up[2] < 0.35f && slow && (!T->rest || t - T->rest > T->wait_ms)) { if (!T->since) T->since = t; else if (t - T->since > 700) { T->over = 0; T->start = t; T->z0 = M[14]; g_flips++; return 1; } }
    else T->since = 0;
    return 0;
}
static void flip(void) {
    uint64_t car = 0; g_fast = 0; g_upz = 2.f; if (player()) return;
    if (g_testcar) { g_fast |= flip_one(&g_test, g_testcar, &g_testroll, 1500.f); if (g_test.upz > 1.5f) g_testcar = 0; }
    if (!rd(g_base + CAR_PTR, &car, 8) && car) g_fast |= flip_one(&g_mine, car, &g_roll, 80.f);
    g_solvok = g_solv != 0; g_upz = car ? g_mine.upz : 2.f;
}
/* Moving the player: on foot component 0x38 +0x28 is the same kind of instance as a car's (+0x80 place, +0x40 = character). */
#define VT_K38 0xA0AA1A0ull
static struct { int on, how; uint64_t ent, inst, prox, move; float p[4], w[4]; unsigned until; } g_tp;
static void square(float *p, const float *w) { /* world metres -> place */
    int16_t s[2]; for (int i = 0; i < 2; i++) { s[i] = (int16_t)__builtin_floorf(w[i] / 32.f + 0.5f); p[i] = w[i] - 32.f * (float)s[i]; } p[2] = w[2]; memcpy(p + 3, s, 4);
}
static int world(uint64_t at, float *w) { float p[4]; int16_t s[2]; if (rd(at, p, 16)) return -1; memcpy(s, p + 3, 4); w[0] = p[0] + 32.f * (float)s[0]; w[1] = p[1] + 32.f * (float)s[1]; w[2] = p[2]; return 0; }
static uint64_t inst_of(uint64_t *ent) { /* of the car when in one, else of the character */
    uint64_t c = 0, b, e, q[2]; if (player()) return 0;
    if (!rd(g_base + CAR_PTR, &c, 8) && c) { if (!(b = body(c)) || rd(b + 0x40, &e, 8)) return 0; }
    else { c = g_p.ped; if (!(b = component(g_p.ped, g_p.id, 0x38, VT_K38, 0x30)) || rd(b + 0x28, &e, 8)) return 0; }
    if (!heap(e, 0x100) || (e & 15) || rd(e, q, 8) || q[0] != g_base + VT_INST || rd(e + 0x48, q, 8) || q[0] != c) return 0;
    *ent = c; return e;
}
static int put_place(uint64_t at, const float *p) { return wr(at, p, 8) | wr(at + 8, p + 2, 8); }
static void tp_step(void) {
    if (!g_tp.on) return; if ((int)(now_ms() - g_tp.until) > 0) { g_tp.on = 0; return; }
    if (g_tp.how & 1) put_place(g_tp.inst + 0x80, g_tp.p); if (g_tp.how & 2) put_place(g_tp.ent + 0x70, g_tp.p);
    if (g_tp.prox && (g_tp.how & 4)) put_place(g_tp.prox + 0x190, g_tp.p); if (g_tp.prox && (g_tp.how & 8)) put_place(g_tp.prox + 0x210, g_tp.p);
    if (g_tp.move && (g_tp.how & 16)) put_place(g_tp.move + 0x70, g_tp.w); if (g_tp.move && (g_tp.how & 32)) { wr(g_tp.move + 0xE0, g_tp.w, 8); wr(g_tp.move + 0xE8, g_tp.w + 2, 4); } if (g_tp.move && (g_tp.how & 64)) put_place(g_tp.move + 0x510, g_tp.w);
}
static int tp_test(const char *c) { /* how/ms/dx/dy/dz, whole metres, at most 20 */
    int v[5]; float w[3]; if (sscanf(c, "%d/%d/%d/%d/%d", v, v + 1, v + 2, v + 3, v + 4) != 5 || v[1] < 1 || v[1] > 3000) return -1;
    for (int i = 2; i < 5; i++) if (v[i] < -20 || v[i] > 20) return -1;
    if (!(g_tp.inst = inst_of(&g_tp.ent)) || world(g_tp.inst + 0x80, w)) return -1;
    for (int i = 0; i < 3; i++) w[i] += (float)v[i + 2]; square(g_tp.p, w); memcpy(g_tp.w, w, 12); g_tp.w[3] = g_tp.p[3]; g_tp.how = v[0]; g_tp.prox = g_tp.move = 0;
    if (g_tp.ent == g_p.ped) {
        uint64_t k, o, vt; if ((k = component(g_p.ped, g_p.id, 0x22, 0xA0A7150ull, 0x70)) && !rd(k + 0x68, &o, 8) && heap(o, 0x220) && !rd(o, &vt, 8) && vt == g_base + 0xA2A92E0ull) g_tp.prox = o;
        g_tp.move = component(g_p.ped, g_p.id, 0x32, 0xA2E6538ull, 0x640);
    } g_tp.until = now_ms() + (unsigned)v[1]; g_tp.on = 1; tp_step(); return 0;
}
/* Test: every copy of the character's place in its components and what they point to, shifted together or in part. */
#define COPIES 90
static struct { uint64_t at; uint16_t k, a, b; uint8_t loc; } g_cp[COPIES]; static int g_ncp, g_lo, g_hi; static unsigned g_cpend;
static void copies_in(const uint8_t *d, uint32_t n, uint64_t at, uint32_t k, uint32_t a, const float *w, const float *p) {
    for (uint32_t o = 0; o + 16 <= n && g_ncp < COPIES; o += 16) {
        float v[4]; memcpy(v, d + o, 16); int loc = v[0] - p[0] < 0.6f && p[0] - v[0] < 0.6f && v[1] - p[1] < 0.6f && p[1] - v[1] < 0.6f;
        if (!loc && !(v[0] - w[0] < 0.6f && w[0] - v[0] < 0.6f && v[1] - w[1] < 0.6f && w[1] - v[1] < 0.6f)) continue;
        if (!(v[2] - w[2] < 0.6f && w[2] - v[2] < 0.6f)) continue; int have = 0; for (int i = 0; i < g_ncp; i++) have |= g_cp[i].at == at + o; if (have) continue;
        g_cp[g_ncp].at = at + o; g_cp[g_ncp].k = (uint16_t)k; g_cp[g_ncp].a = (uint16_t)a; g_cp[g_ncp].b = (uint16_t)o; g_cp[g_ncp++].loc = (uint8_t)loc;
    }
}
static int copies(void) {
    static uint8_t d[0x3000], e[0x300]; uint64_t tab, comps, h[2], c[2], x; float w[3], p[4]; uint16_t i; uint32_t slot = g_p.id & 0x1FFFF;
    g_ncp = 0; if (player() || world(g_p.ped + 0x70, w) || rd(g_p.ped + 0x70, p, 16) || rd(g_base + A_TABLE, &tab, 8) || rd(g_base + A_COMPS, &comps, 8)) return -1;
    for (uint32_t k = 0; k < KINDS; k++) {
        if (rd(tab + (uint64_t)(slot * KINDS + k) * 2, &i, 2) || i == 0xFFFF || rd(comps + 16ull * k, h, 16)) continue;
        uint32_t st = (uint32_t)h[1], n = st < sizeof d ? st : (uint32_t)sizeof d; uint64_t a = h[0] + (uint64_t)i * st; if (st < 0x20 || st > 0x20000 || !heap(a, n) || rd(a, d, n)) continue;
        memcpy(c, d, 16); if ((c[1] & ~15ull) != g_p.ped) continue; copies_in(d, n, a, k, 0xFFFF, w, p);
        for (uint32_t o = 16; o + 8 <= n && o < 0x800; o += 8) { memcpy(&x, d + o, 8); if ((x & 15) || !heap(x, sizeof e) || rd(x, e, sizeof e)) continue; copies_in(e, sizeof e, x, k, o, w, p); }
    }
    return 0;
}
static float g_cpw[3];
static void cp_step(void) {
    if (!g_cpend) return; if ((int)(now_ms() - g_cpend) > 0) { g_cpend = 0; return; } float p[4], q[4]; square(p, g_cpw); memcpy(q, g_cpw, 12); q[3] = p[3];
    for (int i = g_lo; i < g_hi && i < g_ncp; i++) put_place(g_cp[i].at, g_cp[i].loc ? p : q);
}
static int cp_test(const char *c) { /* ms/dx/dy/dz/lo/hi */
    int v[6]; if (sscanf(c, "%d/%d/%d/%d/%d/%d", v, v + 1, v + 2, v + 3, v + 4, v + 5) != 6 || v[0] < 1 || v[0] > 2000 || copies() || world(g_p.ped + 0x70, g_cpw)) return -1;
    for (int i = 0; i < 3; i++) { if (v[i + 1] < -20 || v[i + 1] > 20) return -1; g_cpw[i] += (float)v[i + 1]; } g_lo = v[4]; g_hi = v[5]; g_cpend = (now_ms() + (unsigned)v[0]) | 1; cp_step(); return 0;
}
/* Teleport: held just above the target with no speed while the game loads the ground there, then let go and watched. Whoever sinks is
 * put back and held longer, three times at most, then taken back to where it started. In a car the instance's place is what counts. */
static struct { int phase, tries, home, noz, quiet; uint64_t ent; float dst[3], from[3]; unsigned t0, hold; } g_go;
/* Noclip, in a car: the car stands level and without speed at a place that only the trainer moves, so walls do not matter. Forward with
 * the gas or a key of the page, turning with the wheel, up, down and back with the keys, which count for a moment only (g_clip.key_t). */
#define VT_GAS 0xA1DECE0ull /* component 0x10 of a car: +0x68 the gas, 0 to 1 */
#define VT_WHEEL 0xA1DEC20ull /* component 0x0C: +0x148 angle of the front wheels, left is positive, about half a radian at most */
static struct { int on; unsigned keys, t, key_t; uint64_t ent; float w[3], home[3], f[2], v; } g_clip;
static struct { int st, exact, pid; unsigned t0, t; float to[3], face; } g_te; /* going there by the game itself (sp_* below): st 1 asked, 2 on the way */
static int on_alone; /* the car stays where it is */
static float g_spot[3], g_last[3]; static int g_spotok, g_lastok, g_goes, g_goback;
static int here(float *w) { uint64_t e, i = inst_of(&e); return i ? world(i + 0x80, w) : -1; }
static void te_new(void);
static int go_way(const float *w, int exact, float face) { /* exact: TP_*; face 1e9 leaves him as he stands */
    if (g_go.phase & 1 || g_clip.on || !(w[0] > -12000.f && w[0] < 12000.f && w[1] > -12000.f && w[1] < 12000.f && w[2] > -100.f && w[2] < 1500.f)) return -1;
    memset(&g_go, 0, sizeof g_go); if (!inst_of(&g_go.ent) || here(g_go.from)) return -1;
    memcpy(g_go.dst, w, 12); memcpy(g_last, g_go.from, 12); g_lastok = 1; g_go.t0 = now_ms(); g_go.phase = 3; g_goes++;
    memcpy(g_te.to, w, 12); g_te.exact = exact; g_te.face = face; g_go.noz = !(exact & 7); g_te.pid = g_pid; g_te.t0 = g_te.t = g_go.t0; g_te.st = 1; te_new();
    float d = (w[0] - g_last[0]) * (w[0] - g_last[0]) + (w[1] - g_last[1]) * (w[1] - g_last[1]); g_go.hold = d > 1.5e6f ? 7000 : d > 2.5e5f ? 4000 : 2500; return 0;
}
static int go_to(const float *w) { return go_way(w, 1, 1e9f); }
static int go_me(const float *w, int exact, float face) { return go_way(w, exact | (on_alone ? 8 : 0), face); }
/* The street in front of the two body shops seen so far, where the game takes the dents out: the nearer one. */
static int go_shop(void) {
    static const float SHOP[][3] = {{154.1f, 298.5f, 2.5f}, {1819.2f, 919.1f, 3.3f}}; float w[3], b = 0.f; int k = -1;
    if (player() || here(w)) return -1;
    for (int i = 0; i < 2; i++) { float x = SHOP[i][0] - w[0], y = SHOP[i][1] - w[1], d = x * x + y * y; if (k < 0 || d < b) { b = d; k = i; } }
    return go_to(SHOP[k]);
}
/* The player's own marker on the map: VA_MARK u32 icon number (0 none), +0x10 x, y, z in world metres; a second copy of x, y at VA_MARK2. */
#define VA_MARK 0xDBF5D60ull
#define VA_MARK2 0xAEEC344ull
static int marker(float *w) {
    uint32_t id; float q[2]; if (rd(g_base + VA_MARK, &id, 4) || !id || rd(g_base + VA_MARK + 0x10, w, 12) || rd(g_base + VA_MARK2, q, 8) || q[0] != w[0] || q[1] != w[1]) return -1;
    return w[0] > -9000.f && w[0] < 9000.f && w[1] > -9000.f && w[1] < 9000.f && (w[0] != 0.f || w[1] != 0.f) ? 0 : -1;
}
static int go_mark(void) { /* with no height of its own: from above, higher each time the ground was not there */
    float w[3]; if (player() || marker(w)) return -1; w[2] = 40.f; return go_me(w, 0, 1e9f); /* the height it has is not the ground's */
}
static int go_ahead(void) { float w[3]; return player() || here(w) ? -1 : go_me(w, 2, 1e9f); }
/* What the mission wants reached: its sign on the map. The signs: +0x88 the kind, +0xD0 where, +0x100 its picture, +0x114 bit 3 on the way
 * there is a line, +0x140 its number, +0x14A put away. */
#define VA_SIGNS 0xE685B98ull
#define VA_GOAL 0xAEECAD0ull
#define VA_MARKSIGN 0xAEEC338ull
static int goal(float *w) {
    static uint8_t b[0x150 * 200]; uint64_t p, base, mark; uint32_t n[2], num, v; int best = -1; float q[2];
    if (!g_base || rd(g_base + VA_SIGNS, &p, 8) || !p || rd(p, &base, 8) || rd(p + 8, n, 8) || n[0] != 0x150 || n[1] > 20000 || rd(g_base + VA_GOAL, &num, 4) || rd(g_base + VA_MARKSIGN, &mark, 8)) return -1;
    for (uint32_t i = 0; i < n[1] && best < 1; i += 200) {
        uint32_t k = n[1] - i < 200 ? n[1] - i : 200; if (rd(base + (uint64_t)i * 0x150, b, k * 0x150)) return -1;
        for (uint32_t j = 0; j < k && best < 1; j++) {
            const uint8_t *e = b + j * 0x150; memcpy(&v, e + 0x100, 4); if (e[0x14A] || !v || base + (uint64_t)(i + j) * 0x150 == mark) continue;
            memcpy(q, e + 0xD0, 8); if (!(q[0] > -12000.f && q[0] < 12000.f && q[1] > -12000.f && q[1] < 12000.f)) continue;
            memcpy(&v, e + 0x140, 4); int now = num && v == num; memcpy(&v, e + 0x88, 4);
            if (now || (best < 0 && (v == 0x1857A152u || e[0x114] & 8))) { best = now; w[0] = q[0]; w[1] = q[1]; w[2] = 40.f; }
        }
    }
    return best < 0 ? -1 : 0;
}
static int go_goal(void) { float w[3]; return player() || goal(w) ? -1 : go_me(w, 0, 1e9f); }
static int goal_there(void) { static unsigned t; static int is; unsigned n = now_ms(); float w[3]; if (!t || n - t > 3000) { t = n ? n : 1; is = !goal(w); } return is; }
static int go_place(const char *c) { /* x/y/z in tenths of a metre, the heading in hundredths; z -999999 is not known, heading 999999 neither */
    int v[4]; float w[3], f; if (sscanf(c, "%d/%d/%d/%d", v, v + 1, v + 2, v + 3) != 4 || player()) return -1;
    for (int i = 0; i < 3; i++) w[i] = (float)v[i] * 0.1f; f = v[3] == 999999 ? 1e9f : (float)v[3] * 0.01f; if (v[2] == -999999) { w[2] = 40.f; return go_me(w, 0, f); }
    w[2] += 0.5f; return go_me(w, 3, f);
}
static void go_step(void) {
    uint64_t e, i, b; float w[3], m; const float zero[3] = {0, 0, 0}; unsigned t = now_ms();
    if (!g_go.phase || g_go.phase == 3) return; if (!(i = inst_of(&e)) || e != g_go.ent) { if (t - g_go.t0 > 15000) g_go.phase = 0; return; }
    if (g_go.phase == 1) {
        if (t - g_go.t0 > g_go.hold) { g_go.phase = 2; g_go.t0 = t; return; }
        memcpy(w, g_go.dst, 12); w[2] += e == g_p.ped ? 0.3f : 0.7f; square(g_tp.p, w); memcpy(g_tp.w, w, 12); g_tp.w[3] = g_tp.p[3];
        if (e != g_p.ped && (b = body(e)) && !rd(b + 0x88, &m, 4) && (g_solv = solver(e, b, m))) { drive(0, zero); drive(0x10, zero); }
        put_place(i + 0x80, g_tp.p); return;
    }
    if (world(i + 0x80, w)) return;
    if (w[2] < (g_go.noz && !g_go.home ? -25.f : g_go.dst[2] - 8.f)) {
        if (g_go.home) { g_go.phase = 0; return; }
        if (++g_go.tries > 3) { memcpy(g_go.dst, g_go.from, 12); g_go.home = 1; g_goback++; } else if (g_go.noz) g_go.dst[2] += 90.f;
        g_go.phase = 1; g_go.t0 = t; g_go.hold = 4000; return;
    }
    if (t - g_go.t0 > (g_go.quiet ? 15000u : 5000u)) g_go.phase = 0;
}
static uint64_t vcomp(uint64_t car, uint32_t kind, uint64_t vt, uint32_t min);
static int clip_on(void) {
    uint64_t i, e; float f[3], r; if (g_clip.on) return 0; if (g_go.phase & 1 || !(i = inst_of(&e)) || e == g_p.ped || rd(i + 0x60, f, 12)) return -1;
    memset(&g_clip, 0, sizeof g_clip); if (world(i + 0x80, g_clip.w) || !((r = root(f[0] * f[0] + f[1] * f[1])) > 0.1f && r < 1.1f)) return -1;
    memcpy(g_clip.home, g_clip.w, 12); g_clip.f[0] = f[0] / r; g_clip.f[1] = f[1] / r; g_clip.ent = e; g_clip.t = now_ms(); g_go.phase = 0; g_clip.w[2] += 0.5f; g_clip.on = 1; return 0;
}
static int clip_off(void) { /* let go, and watched for a while: whoever falls through the ground is brought back, as after a teleport */
    if (!g_clip.on) return 0; g_clip.on = 0; memset(&g_go, 0, sizeof g_go); g_go.ent = g_clip.ent; memcpy(g_go.dst, g_clip.w, 12); memcpy(g_go.from, g_clip.home, 12);
    memcpy(g_last, g_clip.home, 12); g_lastok = 1; g_go.noz = g_go.quiet = 1; g_go.phase = 2; g_go.t0 = now_ms(); return 0;
}
static void clip_move(float dt, unsigned k, float gas, float wheel) { /* the place and direction after dt seconds */
    float go = (k & 1 || gas > 0.15f ? 1.f : 0.f) - (k & 2 ? 1.f : 0.f), turn = (k & 4 ? 1.f : 0.f) - (k & 8 ? 1.f : 0.f), r, *f = g_clip.f, *w = g_clip.w;
    if (wheel > 0.05f || wheel < -0.05f) turn += wheel * 2.f; if (turn > 1.f) turn = 1.f; if (turn < -1.f) turn = -1.f;
    turn *= 1.5f * dt; float a = f[0] - turn * f[1], b = f[1] + turn * f[0]; r = root(a * a + b * b); f[0] = a / r; f[1] = b / r;
    g_clip.v = go == 0.f ? 0.f : g_clip.v < 10.f ? 10.f : g_clip.v + 30.f * dt; if (g_clip.v > 80.f) g_clip.v = 80.f;
    w[0] += f[0] * go * g_clip.v * dt; w[1] += f[1] * go * g_clip.v * dt; w[2] += ((k & 16 ? 15.f : 0.f) - (k & 32 ? 15.f : 0.f)) * dt;
    for (int i = 0; i < 2; i++) { if (w[i] > 8900.f) w[i] = 8900.f; if (w[i] < -8900.f) w[i] = -8900.f; } if (w[2] > 1400.f) w[2] = 1400.f; if (w[2] < -30.f) w[2] = -30.f;
}
static void clip_step(void) {
    uint64_t i, e, b, c; float m, gas = 0.f, wheel = 0.f, p[4]; const float zero[3] = {0, 0, 0}, up[3] = {0, 0, 1}; unsigned t = now_ms(), d = t - g_clip.t;
    if (!g_clip.on || d < 4) return; if (!(i = inst_of(&e))) return; if (e != g_clip.ent) { g_clip.on = 0; return; } /* got out, or into another car */
    if ((c = vcomp(e, 0x10, VT_GAS, 0x6C)) && !rd(c + 0x68, &m, 4) && m >= 0.f && m <= 1.f) gas = m;
    if ((c = vcomp(e, 0x0C, VT_WHEEL, 0x14C)) && !rd(c + 0x148, &m, 4) && m > -1.f && m < 1.f) wheel = m;
    g_clip.t = t; clip_move((float)(d > 100 ? 100 : d) / 1000.f, t - g_clip.key_t < 450 ? g_clip.keys : 0, gas, wheel);
    const float right[3] = {g_clip.f[1], -g_clip.f[0], 0}, fwd[3] = {g_clip.f[0], g_clip.f[1], 0};
    if ((b = body(e)) && !rd(b + 0x88, &m, 4) && (g_solv = solver(e, b, m))) { drive(0, zero); drive(0x10, zero); }
    put3(i + 0x50, right); put3(i + 0x60, fwd); put3(i + 0x70, up); square(p, g_clip.w); put_place(i + 0x80, p);
}
static uint64_t still_car(void) { /* a car nobody sits in the driver's way of: live body, standing, rest counter full, 8 to 90 m away */
    uint64_t rows, pools, h[2], q[2], mine = 0, best = 0; float bd = 900.f * 900.f; uint16_t x;
    if (player() || rd(g_base + VA_ROWS, &rows, 8) || rd(g_base + VA_POOLS, &pools, 8) || rd(pools + 16 * 0x32, h, 16)) return 0;
    rd(g_base + CAR_PTR, &mine, 8);
    for (uint32_t i = 0; i < VEHS; i++) {
        uint64_t b, g, car; float d[0x170 / 4], r; uint32_t c;
        if (rd(rows + ((uint64_t)i * VA_KINDS + 0x32) * 2, &x, 2) || x == 0xFFFF || rd(h[0] + (uint64_t)x * (uint32_t)h[1], q, 16)) continue;
        car = q[1] & ~15ull; if (car == mine || !(b = body(car)) || rd(b + 0x80, d, sizeof d) || dot(d + 0x40, d + 0x40) > 0.01f || !(g = solver(car, b, d[2])) || rd(g + 0x10, &c, 4) || c < 900) continue;
        r = dist2(car, g_p.ped); if (r > 64.f && r < bd) { bd = r; best = car; }
    }
    return best;
}
static uint64_t vcomp(uint64_t car, uint32_t kind, uint64_t vt, uint32_t min);
/* TRIAL: which of the five flags that every car has in its look record (component 0x09, +0x18, 64 bits) lets
 * the body be dented? One is cleared at a time on the car being driven and put back by look/0, by quit and when the car changes. */
#define VT_LOOK 0xA26C658ull
static const uint8_t LOOK[6] = {0, 40, 38, 17, 6, 4};
static uint64_t g_lookrec, g_lookcar; static int g_look;
static uint64_t vcomp(uint64_t car, uint32_t kind, uint64_t vt, uint32_t min) {
    uint32_t n, k, cap; uint64_t rows, pools, h[2], q[2], c; uint16_t x;
    if (veh_index(car, &n) || rd(g_base + VA_COUNT, &k, 4) || rd(g_base + VA_CAP, &cap, 4) || k != VA_KINDS || cap != VEHS) return 0;
    if (rd(g_base + VA_ROWS, &rows, 8) || rd(g_base + VA_POOLS, &pools, 8) || rd(rows + ((uint64_t)n * k + kind) * 2, &x, 2) || x == 0xFFFF || rd(pools + 16 * kind, h, 16)) return 0;
    c = h[0] + (uint64_t)x * (uint32_t)h[1];
    return (uint32_t)h[1] < min || !heap(c, min) || rd(c, q, 16) || q[0] != g_base + vt || (q[1] & ~15ull) != car ? 0 : c;
}
/* Nitro: component 0x12 of a car, +0xA4 how full (0 to 1: full again in 30 s, empty in 3), +0xA8 1.0
 * when it is fitted and 0 when not, +0xAC its low byte is 1 while it burns. A tank g_nitx times as big: that much less of every fall
 * is let through while it burns. Four times the filling: every rise is written three times more on top, up to full. */
#define VT_ENGINE 0xA1DED60ull
static int on_nitro, g_nitx = 2; static uint64_t g_nitcar; static float g_nit = -1.f, g_nitback;
static uint64_t nitro_at(uint64_t *car, float *v, int *burns) {
    uint64_t c; uint32_t q[4]; *car = 0; *v = -1.f; *burns = 0;
    if (player() || rd(g_base + CAR_PTR, car, 8) || !*car || !(c = vcomp(*car, 0x12, VT_ENGINE, 0xB0)) || rd(c + 0xA0, q, 16) || !(fl(q[2]) > 0.f)) return 0;
    float f = fl(q[1]); if (!(f >= 0.f && f <= 1.f)) return 0;
    *v = f; *burns = (q[3] & 0xFF) == 1; return c + 0xA4;
}
static void nitro_step(void) {
    uint64_t car, a; float v; int burns;
    if (!(a = nitro_at(&car, &v, &burns))) { g_nit = -1.f; return; }
    if (burns && car == g_nitcar && v > 0.f && g_nit > v && g_nit - v < 0.25f) { float n = v + (g_nit - v) * (1.f - 1.f / (float)g_nitx); if (wr(a, &n, 4) >= 0) { g_nitback += n - v; v = n; } }
    else if (!burns && car == g_nitcar && g_nit >= 0.f && v > g_nit && v < 1.f && v - g_nit < 0.1f) { float n = v + (v - g_nit) * 3.f; if (n > 1.f) n = 1.f; if (wr(a, &n, 4) >= 0 && rd(a, &v, 4)) v = -1.f; }
    g_nitcar = car; g_nit = v;
}
/* Fuel, in the same component: +0xC4 how many tanks, +0xC8 where they are (inside, at +0xD0), 0x14 bytes each: what it holds, what is
 * in it, a least level. Read from letilav0/VISE docs/re-deep (MIT); 198 of 199 cars around had one tank, of 10 to 450. */
static int on_fuel; static float g_tank = -1.f; static unsigned g_fills;
static void fuel(int fill) { /* the car the player is in: 0 look, 1 fill, 2 empty it, to see the gauge move */
    uint64_t car, c, at; uint32_t n; float v[2], all = 0, in = 0; g_tank = -1.f;
    if (player() || rd(g_base + CAR_PTR, &car, 8) || !car || !(c = vcomp(car, 0x12, VT_ENGINE, 0xD0 + 0x14)) || rd(c + 0xC4, &n, 4) || rd(c + 0xC8, &at, 8) || !n || n > 4 || !heap(at, 0x14 * n)) return;
    for (uint32_t i = 0; i < n; i++) {
        if (rd(at + 0x14 * i, v, 8) || !(v[0] > 0.f && v[0] <= 5000.f) || !(v[1] >= 0.f && v[1] <= v[0] * 1.01f)) return;
        if (fill == 2 && v[1] > 0.f) { float low = 0.f; if (wr(at + 0x14 * i + 4, &low, 4) >= 0) v[1] = low; }
        if (fill == 1 && v[1] < v[0] * 0.995f && wr(at + 0x14 * i + 4, &v[0], 4) >= 0) { v[1] = v[0]; g_fills++; }
        all += v[0]; in += v[1];
    }
    g_tank = in / all;
}
/* Locked cars. Component 0x07 of the group's records: +0xF4C is the lock, 0 to 20: 1 open, 2 and up locked (names from letilav0/VISE
 * docs/re-deep, MIT). Around a car dealer: parked cars in the street 7 (the window is broken), open ones 1, the dealer's own, "cannot be
 * stolen", 3. The engine's +0x10 bits 12 and 13 keep it from starting without the key; the byte they are in is written alone, as the
 * game changes the others all the time. The car the player is in is left alone, but for the engine. Three show cars at another dealer were
 * open and still could not be got into: only they had +0xF74 bit 1 ("undriveable" there), 1 and not 11 at +0xF7C, and 1 at +0xF81.
 * All eight cars on show there, and none of the 38 others near, had +0x10 bit 27.
 * Once inside, the engine of one ran but it would not move: the car itself, +0x33 bit 1, is held where it stands (12 of 692 cars, none of
 * the 166 on the move). Without that it still had no live body, as long as +0x36 bit 1 was on (53 standing cars, none driven): with both
 * off it drove at once, and the one next to it as well. They are taken off once, when the player gets into a car that had them while he
 * was near: a garage may hold the player's car for its own reasons. The second only on cars of a dealer (+0xF78 bit 5). */
#define VT_LOCK 0x9F409A0ull
#define K_LOCK 7u
#define LOCK_AT 0xF4Cu
#define LOCK_FAR 15.f
#define LOCK_SHOW 0xF74u
#define LOCK_HELD 0x13u /* the byte of bit 27 */
static int on_unlock, g_lockn; static unsigned g_opened;
#define CAR_HELD 0x33u
#define CAR_STILL 0x36u
#define NHELD 16
static struct { uint64_t car, model; } g_held[NHELD]; static unsigned g_heldn;
static uint64_t lock_rec(uint64_t car, uint32_t n) {
    uint8_t g[0x40]; uint64_t tab, pools, h[2], q[2], c; uint32_t k; uint16_t x;
    if (rd(g_base + GROUP_PED - 0x238, g, sizeof g)) return 0;
    memcpy(&k, g, 4); memcpy(&tab, g + 0x0C, 8); memcpy(&pools, g + 0x1C, 8);
    if (k != V_KINDS || rd(tab + ((uint64_t)n * k + K_LOCK) * 2, &x, 2) || x == 0xFFFF || rd(pools + 16 * K_LOCK, h, 16) || (uint32_t)h[1] < LOCK_SHOW + 16) return 0;
    c = h[0] + (uint64_t)x * (uint32_t)h[1];
    return !heap(c, LOCK_SHOW + 16) || rd(c, q, 16) || q[0] != g_base + VT_LOCK || (q[1] & ~15ull) != car ? 0 : c;
}
static uint64_t car_pool(void) { /* the cars lie one after the other: where number 0 is, worked out from any car there is */
    static uint64_t at; static int pid; uint64_t rows, pools, h[2], q[2]; uint16_t x; uint32_t n;
    if (at && pid == g_pid) return at;
    at = 0; if (rd(g_base + VA_ROWS, &rows, 8) || rd(g_base + VA_POOLS, &pools, 8) || rd(pools + 16 * 0x32, h, 16)) return 0;
    for (uint32_t i = 0; i < VEHS && !at; i++) {
        if (rd(rows + ((uint64_t)i * VA_KINDS + 0x32) * 2, &x, 2) || x == 0xFFFF || rd(h[0] + (uint64_t)x * (uint32_t)h[1], q, 16) || q[0] != g_base + VT_K32 || veh_index(q[1] & ~15ull, &n) || n != i) continue;
        at = (q[1] & ~15ull) - i * 0x100ull;
    }
    if (at && !heap(at, VEHS * 0x100)) at = 0;
    pid = g_pid; return at;
}
static float far2(const uint8_t *o, const uint8_t *me) { /* two places, as they were read */
    float p[4], q[4], d[3]; int16_t s[2], t[2]; memcpy(p, o + 0x70, 16); memcpy(q, me, 16); memcpy(s, p + 3, 4); memcpy(t, q + 3, 4);
    d[0] = (float)(s[0] - t[0]) * 32.f + p[0] - q[0]; d[1] = (float)(s[1] - t[1]) * 32.f + p[1] - q[1]; d[2] = p[2] - q[2]; return d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
}
static void unlock(int open) { /* g_lockn: how many near are locked, -1 not known; open 2: switched on just now, lets go of the car the player sits in as well */
    static uint8_t v[VEHS * 0x100]; uint64_t at, car = 0; uint8_t me[16]; int left = 0; g_lockn = -1;
    if (player() || !(at = car_pool()) || rd(at, v, sizeof v)) return;
    if (rd(g_p.ped + 0x70, me, 16)) return; rd(g_base + CAR_PTR, &car, 8);
    for (uint32_t i = 0; i < VEHS; i++) {
        uint64_t o = at + i * 0x100ull, r, e; uint32_t id, lock, one = 1; uint8_t f;
        memcpy(&id, v + i * 0x100 + 0x9C, 4);
        if (id != (0x40000u | i) && ((id & 0x3E0000) != 0x40000 || (id & 0x1FFFF) != i)) continue;
        if (!(far2(v + i * 0x100, me) < LOCK_FAR * LOCK_FAR) || !(r = lock_rec(o, i)) || rd(r + LOCK_AT, &lock, 4) || lock > 20) continue;
        uint8_t shop = 0; rd(r + LOCK_SHOW + 4, &shop, 1);
        if (open && ((v[i * 0x100 + CAR_HELD] & 2) || ((shop & 0x20) && (v[i * 0x100 + CAR_STILL] & 2)))) {
            unsigned k = 0; uint64_t m; memcpy(&m, v + i * 0x100 + 0x20, 8); while (k < NHELD && (g_held[k].car != o || g_held[k].model != m)) k++;
            if (o != car) { if (k == NHELD) { k = g_heldn++ % NHELD; g_held[k].car = o; g_held[k].model = m; } }
            else if (k < NHELD || open == 2) { if (bit(o + CAR_HELD, 2, 0) >= 0 && bit(o + CAR_STILL, 2, 0) >= 0) g_opened++; if (k < NHELD) g_held[k].car = 0; }
        }
        if (o != car && lock > 1) { if (open && !wr(r + LOCK_AT, &one, 4)) { g_opened++; lock = 1; } else left++; }
        uint32_t w[4], all = 11; uint8_t none = 0;
        if (o != car && !rd(r + LOCK_SHOW, w, 16) && (w[0] & 2) && w[2] == 1 && w[3] == 0x101) {
            if (!open || wr(r + LOCK_SHOW + 8, &all, 4) < 0 || wr(r + LOCK_SHOW + 13, &none, 1) < 0 || bit(r + LOCK_SHOW, 2, 0) < 0) left++; else g_opened++;
        }
        if (o != car && !rd(r + LOCK_HELD, &f, 1) && (f & 8)) { if (open && bit(r + LOCK_HELD, 8, 0) >= 0) g_opened++; else left++; }
        if (open && lock <= 1 && (e = vcomp(o, 0x12, VT_ENGINE, 0x14)) && !rd(e + 0x11, &f, 1) && (f & 0x30)) bit(e + 0x11, 0x30, 0);
    }
    g_lockn = left;
}
/* Bringing a car: one of the up to 700 the game has around at the moment, the nearest standing one of the model asked for. It is held in
 * front of the player for a second, level, as in noclip, then let go. A parked one has no body to follow the instance, so its own matrix
 * (+0x40, place +0x70) and the instance's middle in world metres (+0x90) are written too. A car's +0x20 is its model, whose +0x68 is the joaat of its name. */
#define BR_MS 1200u
#define BR_FAR 500.f
typedef struct { uint64_t car; float w[3], f[2], c[3]; unsigned t0; } Br; static Br g_br;
static uint64_t inst_car(uint64_t car) { /* +0x38 of the car itself: there for parked ones as well, which have no live body */
    uint64_t e, q[10]; if (rd(car + 0x38, &e, 8) || !heap(e, 0x100) || (e & 15) || rd(e, q, sizeof q) || q[0] != g_base + VT_INST || q[9] != car) return 0;
    return e;
}
static uint32_t car_model(const uint8_t *o) { /* a few dozen models for hundreds of cars: each is read once in a while only */
    static struct { uint64_t m; uint32_t h; unsigned t; } k[256]; uint64_t m; uint32_t h; memcpy(&m, o + 0x20, 8); unsigned i = (unsigned)(m >> 4) * 2654435761u >> 24, t = now_ms() | 1;
    if (k[i].m == m && k[i].t && t - k[i].t < 10000) return k[i].h;
    if (!heap(m, 0x70) || rd(m + 0x68, &h, 4)) return 0;
    k[i].m = m; k[i].h = h; k[i].t = t; return h;
}
static int cars_in(uint8_t *v, uint64_t *at, uint64_t *car) { *car = 0; if (player() || !(*at = car_pool()) || rd(*at, v, VEHS * 0x100)) return -1; rd(g_base + CAR_PTR, car, 8); return 0; }
static int car_id(const uint8_t *o, uint32_t i) { uint32_t id; memcpy(&id, o + 0x9C, 4); return (id & 0x3E0000) == 0x40000 && (id & 0x1FFFF) == i; }
/* Somebody else at the wheel: component 0x11, what drives the car. All 7 standing cars with a person in them had it, none of 604 empty ones,
 * nor the player's own car left in the street. That one still has part 0x1D of the group's records, like some far off that do drive: used last. */
static int driven(uint32_t i) {
    uint32_t k, cap; uint64_t rows; uint16_t x; if (rd(g_base + VA_COUNT, &k, 4) || rd(g_base + VA_CAP, &cap, 4) || k != VA_KINDS || cap != VEHS || rd(g_base + VA_ROWS, &rows, 8) || rd(rows + ((uint64_t)i * k + 0x11) * 2, &x, 2)) return 0;
    return x != 0xFFFF;
}
static int was_driven(uint32_t i) {
    uint8_t g[0x40]; uint64_t tab; uint32_t k; uint16_t x; if (rd(g_base + GROUP_PED - 0x238, g, sizeof g)) return 0;
    memcpy(&k, g, 4); memcpy(&tab, g + 0x0C, 8); return k == V_KINDS && !rd(tab + ((uint64_t)i * k + 0x1D) * 2, &x, 2) && x != 0xFFFF;
}
static int cars_json(char *o, size_t cap) { /* [[model, name, how many, metres to the nearest], ...], nearest first */
    static uint8_t v[VEHS * 0x100]; struct { uint32_t h, n; float d; } t[160]; int k = 0; uint64_t at, car; uint8_t me[16]; size_t l = 1; if (cap < 200) return 0;
    if (!cars_in(v, &at, &car) && !rd(g_p.ped + 0x70, me, 16)) for (uint32_t i = 0; i < VEHS; i++) {
        uint64_t c = at + i * 0x100ull; uint32_t h; float d; int j; if (!car_id(v + i * 0x100, i) || c == car || !((d = far2(v + i * 0x100, me)) < BR_FAR * BR_FAR) || !(h = car_model(v + i * 0x100)) || driven(i) || !inst_car(c)) continue;
        for (j = 0; j < k && t[j].h != h;) j++;
        if (j == k) { if (k == 160) continue; k++; t[j].h = h; t[j].n = 0; t[j].d = d; } t[j].n++; if (d < t[j].d) t[j].d = d;
    }
    o[0] = '[';
    for (int a = 0; a < k; a++) {
        int b = a; const char *n = 0; for (int j = a + 1; j < k; j++) if (t[j].d < t[b].d) b = j;
        uint32_t h = t[b].h, c = t[b].n; float d = root(t[b].d); t[b] = t[a];
        for (unsigned j = 0; j < sizeof CARS / sizeof *CARS && !n; j++) if (CARS[j].h == h) n = CARS[j].n;
        if (!n) continue; int w = snprintf(o + l, cap - l, "%s[%u,\"%s\",%u,%d]", l > 1 ? "," : "", h, n, c, (int)d); if (w < 0 || (size_t)w + 2 >= cap - l) break; l += (size_t)w;
    }
    o[l] = ']'; return (int)l + 1;
}
static int br_put(const Br *s) { /* holds the car at its place; -1 it is gone */
    uint64_t i, b; float m, p[4]; const float zero[3] = {0, 0, 0}, up[3] = {0, 0, 1}, r[3] = {s->f[1], -s->f[0], 0}, f[3] = {s->f[0], s->f[1], 0};
    if (!(i = inst_car(s->car))) return -1;
    if (!(b = body(s->car))) { put3(s->car + 0x40, r); put3(s->car + 0x50, f); put3(s->car + 0x60, up); square(p, s->w); put_place(s->car + 0x70, p); put3(i + 0x90, s->c); }
    else if (!rd(b + 0x88, &m, 4) && (g_solv = solver(s->car, b, m))) { drive(0, zero); drive(0x10, zero); }
    put3(i + 0x50, r); put3(i + 0x60, f); put3(i + 0x70, up); square(p, s->w); put_place(i + 0x80, p); return 0;
}
static void bring_step(void) { if (g_br.car && (now_ms() - g_br.t0 > BR_MS || br_put(&g_br))) g_br.car = 0; }
static uint64_t pick(const uint8_t *v, uint64_t at, uint64_t skip, uint32_t model) { /* the nearest one that nobody drives */
    uint64_t best = 0, b; float bd = 1e9f;
    for (uint32_t k = 0; k < VEHS; k++) {
        uint64_t c = at + k * 0x100ull; float d, s[3] = {0, 0, 0}; if (!car_id(v + k * 0x100, k) || c == skip || car_model(v + k * 0x100) != model || driven(k) || !inst_car(c)) continue;
        d = dist2(c, g_p.ped); if (was_driven(k)) d += 1e7f; if ((b = body(c)) && !rd(b + 0x180, s, 12) && dot(s, s) > 0.25f) d += 1e8f; /* one that drives only when none stands */
        if (d < bd) { bd = d; best = c; }
    }
    return best;
}
static struct { Br a, b; unsigned t0; } g_sw; /* two cars trading places */
static int bring(uint32_t model) {
    static uint8_t v[VEHS * 0x100]; uint64_t at, car, i, e, best; float f[3], r, w[3];
    if (g_br.car || g_sw.t0 || g_clip.on || g_go.phase & 1 || !model || cars_in(v, &at, &car) || !(i = car ? inst_car(car) : inst_of(&e)) || world(i + 0x80, w) || rd(i + 0x60, f, 12) || !((r = root(f[0] * f[0] + f[1] * f[1])) > 0.1f && r < 1.1f)) return -1;
    if (car && (at = body(car)) && !rd(at + 0x180, w, 12) && dot(w, w) > 4.f) return -1; /* not in front of a car on the move */
    if (!(at = car_pool()) || world(i + 0x80, w)) return -1;
    best = pick(v, at, car, model);
    if (!best) return -1;
    memset(&g_br, 0, sizeof g_br); g_br.f[0] = f[0] / r; g_br.f[1] = f[1] / r; r = car ? 9.f : 6.f; g_br.w[0] = w[0] + g_br.f[0] * r; g_br.w[1] = w[1] + g_br.f[1] * r; g_br.w[2] = w[2] + 0.7f;
    if (!(i = inst_car(best)) || world(i + 0x80, w) || rd(i + 0x90, f, 12)) return -1;
    memcpy(g_br.c, g_br.w, 12); if (f[2] - w[2] > -3.f && f[2] - w[2] < 3.f) g_br.c[2] += f[2] - w[2];
    g_br.t0 = now_ms(); g_br.car = best; bring_step(); return 0;
}
/* Calling a car that is nowhere around. The game parks cars at places that come with the map: each has a list (class VT_PARK, its rows
 * right behind it) of the models it may draw, all over the map at once. Writing another model into the rows does nothing (some 1700 places
 * passed that way never gave the wanted car, 2026-12-28), so they are only read: where the wanted model really stands. From there it is
 * brought as soon as the game has drawn it. A row, 0x60: joaat, 0, 64-bit name, variant, place in metres, turn, four wheels. */
#define VT_PARK 0xA11EBE0ull
#define PK_FROM 0x1000000000ull
#define PK_TO 0x1050000000ull
#define PK_LIST 64u
#define PK_BEST 16u
#define PK_ALL 16384u
#define PK_CHUNK 0x100000u
#define PK_SEEN 200.f /* this near to a place its car would be there */
#define PK_WAIT 25000u
#define CALL_MS 900000u
static float g_pk[PK_BEST][3], g_all[PK_ALL][3]; /* the wanted model's places; those of any car, to land at */
static struct { int phase, res, pid, seen; uint32_t want, n, all; uint64_t key, pos; unsigned t0, t, near; float me[3], d; } g_ca; /* phase: 1 looking for places, 3 waiting for the car */
static uint64_t key_of(uint32_t h) { for (unsigned i = 0; i < sizeof KEYS / sizeof *KEYS; i++) if (KEYS[i].h == h) return KEYS[i].k; return 0; }
static float flat2(const float *a, const float *b) { float x = a[0] - b[0], y = a[1] - b[1]; return x * x + y * y; }
static uint32_t park(uint64_t a, uint8_t *b) { /* the rows of a list: how many, 0 when it is not one */
    uint64_t q[3]; uint32_t n;
    if ((a & 15) || !heap(a, 0x30) || rd(a, q, sizeof q) || q[0] != g_base + VT_PARK || q[2] != a + 0x30) return 0;
    n = (uint32_t)q[1]; return !n || n > PK_LIST || q[1] >> 32 < n || !heap(a + 0x30, n * 0x60) || rd(a + 0x30, b, n * 0x60) ? 0 : n;
}
static void park_add(const float *w) { /* the nearest ones are kept */
    uint32_t k = g_ca.n, i; for (i = 0; i < g_ca.n; i++) if (flat2(g_pk[i], w) < 1.f) return;
    if (k == PK_BEST) { for (k = 0, i = 1; i < PK_BEST; i++) if (flat2(g_pk[i], g_ca.me) > flat2(g_pk[k], g_ca.me)) k = i; if (flat2(g_pk[k], g_ca.me) <= flat2(w, g_ca.me)) return; }
    else g_ca.n++;
    memcpy(g_pk[k], w, 12);
}
static void park_list(const uint8_t *r, uint32_t n) { /* a place where at least every other draw gives the wanted model */
    uint32_t t[24], c = 0; uint64_t k; float w[3], at[3]; int car = 0;
    for (uint32_t i = 0; i < n; i++) {
        memcpy(t, r + i * 0x60, 0x60); memcpy(&k, t + 2, 8); memcpy(w, t + 8, 12); if (t[1] || t[16] != 4 || t[17] != 4 || !(w[0] > -9000.f && w[0] < 9000.f && w[1] > -9000.f && w[1] < 9000.f && w[2] > -50.f && w[2] < 1500.f)) continue;
        if (!car && k && key_of(t[0]) == k) { car = 1; if (g_ca.all < PK_ALL) memcpy(g_all[g_ca.all++], w, 12); }
        if (t[0] == g_ca.want && k == g_ca.key) { if (!c++) memcpy(at, w, 12); }
    }
    if (c && c * 2 >= n) park_add(at);
}
static void park_find(void) { /* one piece of the pool the map lies in */
    static uint8_t b[PK_CHUNK], r[PK_LIST * 0x60]; uint64_t s = PK_TO, e = 0, vt = g_base + VT_PARK, v; uint32_t len, n;
    for (unsigned i = 0; i < g_nr; i++) {
        uint64_t x = g_r[i].s < g_ca.pos ? g_ca.pos : g_r[i].s;
        if (x < s && x < g_r[i].e && heap(x, 1)) { s = x; e = g_r[i].e; }
    }
    if (!e) { g_ca.phase = 3; return; }
    if (e > PK_TO) e = PK_TO;
    len = e - s < PK_CHUNK ? (uint32_t)(e - s) : PK_CHUNK; g_ca.pos = s + len;
    if (len < 16 || rd(s, b, len)) return;
    for (uint32_t o = 0; o + 8 <= len; o += 16) { memcpy(&v, b + o, 8); if (v == vt && (n = park(s + o, r))) park_list(r, n); }
}
static int park_next(const float *w) { /* the nearest place left, -1 none */
    int k = -1; for (uint32_t i = 0; i < g_ca.n; i++) if (k < 0 || flat2(g_pk[i], w) < flat2(g_pk[k], w)) k = (int)i; return k;
}
static int park_go(void) { /* to another parking place near it, so that the game has room to draw the car */
    float w[3], d, b = 0; int k, l = -1; if (g_ca.phase != 3 || g_ca.seen || player() || world(g_p.ped + 0x70, w) || (k = park_next(w)) < 0) return -1;
    for (uint32_t i = 0; i < g_ca.all; i++) { float z = g_all[i][2] - g_pk[k][2]; d = root(flat2(g_all[i], g_pk[k])); if (d < 30.f || d > PK_SEEN - 20.f || z > 6.f || z < -6.f) continue; d = d > 110.f ? d - 110.f : 110.f - d; if (l < 0 || d < b) { b = d; l = (int)i; } }
    if (l >= 0) memcpy(w, g_all[l], 12); else { memcpy(w, g_pk[k], 12); w[2] += 1.5f; }
    if (go_to(w)) return -1;
    g_ca.t0 = now_ms(); g_ca.near = 0; return 0;
}
static void park_miss(const float *w) { /* long enough beside a place and no car: that one is empty, and its neighbours */
    int k = park_next(w); unsigned t = now_ms(); float p[3]; g_ca.d = k < 0 ? -1.f : root(flat2(g_pk[k], w));
    if (k < 0 || g_ca.d > PK_SEEN || g_go.phase & 1) { g_ca.near = 0; return; }
    if (!g_ca.near) g_ca.near = t | 1; if (t - g_ca.near < PK_WAIT || t - g_ca.near > 0x80000000u) return;
    memcpy(p, g_pk[k], 12); g_ca.near = 0; for (uint32_t i = g_ca.n; i-- > 0;) if (flat2(g_pk[i], p) < 60.f * 60.f) { g_ca.n--; memmove(g_pk[i], g_pk[g_ca.n], 12); }
    say(g_ca.n ? "Bu yer boşmuş. Bir daha bas, sıradakine gidelim" : "Yerleri boş çıktı. Biraz sonra bir daha çağır");
}
static int car_near(uint32_t model) { /* 1 there is one that nobody drives */
    static uint8_t v[VEHS * 0x100]; uint64_t at, car; if (cars_in(v, &at, &car)) return 0;
    for (uint32_t i = 0; i < VEHS; i++) if (car_id(v + i * 0x100, i) && at + i * 0x100ull != car && car_model(v + i * 0x100) == model && !driven(i) && inst_car(at + i * 0x100ull)) return 1;
    return 0;
}
/* A car from nothing, in front of the player, as a menu inside the game does it: a small piece of code (araba.c) runs in the game for a few
 * seconds and asks the game's own function for it. It needs ps5debug for one thing, opening the unused last page of the game's data for
 * code; it is started when it is not there. The pointer the scripts are run through is turned to the piece only while it is needed, and
 * only when nobody else has turned it. When this cannot be done, the car is looked for on the map as before. */
#include "araba.h"
#include "araba_bin.h"
#include "kisi.h"
#include "kisi_bin.h"
#include "keys2.h"
_Static_assert(sizeof ARABA >= AR_MAIL + sizeof(Mail) && sizeof ARABA <= AR_SIZE && sizeof KISI >= AR_MAIL + AR_BOX && sizeof KISI <= AR_SIZE, "araba");
#define SP_DBG "/data/pldmgr/payloads/local/ps5debug-ng/ps5debug-NG_v1.3.5.elf"
enum { SP_NODBG = 1, SP_OTHER, SP_ROOM, SP_PAUSED, SP_NO }; /* why it could not be done */
static struct { int st, pid, why, asked, blob; unsigned t0, t, bad; } g_rm; /* the piece: st 0 not there, 1 on its way in, 2 at work, 3 on its way out */
static struct { int st, why; unsigned t0, t; uint64_t old[2]; int oldpid; float dist; uint64_t key; } g_mk; /* the car: st 1 asked for, 2 the game is at it, 4 over */
static struct { uint32_t want, clear, repair; int on; } g_po; /* the police: what the piece was told, and whether it still holds something */
static struct { int st, pid, mode, res; unsigned t; uint64_t key, now, lead[2], mine[2], target; } g_ki; static struct { uint32_t n, noff, set[KI_SET][2], off[KI_OFF]; int res; } g_giy; /* becoming somebody else: st 1 asked for, 2 the game is at it; res one of KI_, now who he is; blob above: 1 when kisi.c is in, not araba.c */
static uint64_t allkey(uint32_t h) { for (unsigned i = 0; i < sizeof ALLK / sizeof *ALLK; i++) if (ALLK[i].h == h) return ALLK[i].k; return key_of(h); }
static int sp_port(int port) {
    struct sockaddr_in a; struct timeval tv = {2, 0}; int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -1;
    memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); return -1; } return s;
}
static int sp_ok(int s) { uint32_t v = 0; return recv(s, &v, 4, MSG_WAITALL) == 4 && v == 0x80000000u ? 0 : -1; }
static int sp_ask(int s, uint32_t cmd, uint64_t at, uint32_t n, int prot) {
    uint8_t b[32]; uint32_t h[4] = {0xFFAABBCCu, cmd, prot ? 20 : 16, (uint32_t)g_pid}; memcpy(b, h, 16); memcpy(b + 16, &at, 8); memcpy(b + 24, &n, 4); memcpy(b + 28, &prot, 4);
    size_t z = prot ? 32 : 28; return send(s, b, z, 0) == (ssize_t)z ? sp_ok(s) : -1;
}
static int sp_wr(int s, uint64_t at, const void *p, uint32_t n) { /* a write can be lost without a word: believe only what is read back */
    uint8_t back[256]; const uint8_t *q = p;
    for (uint32_t i = 0; i < n;) {
        uint32_t z = n - i < 256 ? n - i : 256; int k = 0;
        for (; k < 5; k++) { if (k) usleep(10000); if (!sp_ask(s, 0xBDAA0003u, at + i, z, 0) && send(s, q + i, z, 0) == (ssize_t)z && !sp_ok(s) && !rd(at + i, back, z) && !memcmp(back, q + i, z)) break; }
        if (k == 5) return -1;
        i += z;
    }
    return 0;
}
static void sp_start_dbg(void) {
    static const char r[] = "POST /loadpayload:" SP_DBG " HTTP/1.1\r\nHost: 127.0.0.1\r\nX-PLDMGR-Request: 1\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"; char b[300]; int s = sp_port(8084); if (s < 0) return;
    if (send(s, r, sizeof r - 1, 0) > 0) while (recv(s, b, sizeof b, 0) > 0) { } close(s);
}
static int sp_off(void) { /* the pointer back to the game's; 0 it is, or somebody else has it by now */
    uint64_t v, orig = g_base + AR_ORIG; if (rd(g_base + AR_SLOT, &v, 8)) return -1; if (v != g_base + AR_ROOM) return 0;
    int s = sp_port(744), r; if (s < 0) return -1; r = sp_wr(s, g_base + AR_SLOT, &orig, 8); close(s); return r;
}
static void sp_clean(void) { /* the room empty again: another menu looks for its place there */
    static const uint8_t none[AR_SIZE]; uint64_t v; int s; if (rd(g_base + AR_SLOT, &v, 8) || v != g_base + AR_ORIG || (s = sp_port(744)) < 0) return; sp_wr(s, g_base + AR_ROOM, none, sizeof none); close(s);
}
#define SP_AT(f) (g_base + AR_ROOM + AR_MAIL + offsetof(Mail, f))
static int sp_put(uint64_t at, const void *p, uint32_t n) { int s = sp_port(744), r; if (s < 0) return -1; r = sp_wr(s, at, p, n); close(s); return r; }
static int sp_in(void) { /* 0 it runs in the game, -1 not yet, or why not */
    static uint8_t code[AR_SIZE], now[AR_SIZE]; uint64_t v, room = g_base + AR_ROOM; Mail m; int s, r; uint32_t i; const unsigned char *piece = g_rm.blob ? KISI : ARABA; const uint32_t size = g_rm.blob ? sizeof KISI : sizeof ARABA;
    if (rd(g_base + AR_SLOT, &v, 8)) return -1;
    if (v != room && v != g_base + AR_ORIG) return SP_OTHER;
    if ((s = sp_port(744)) < 0) { if (!g_rm.asked) { g_rm.asked = 1; sp_start_dbg(); } return now_ms() - g_rm.t0 > 12000 ? SP_NODBG : -1; }
    if (rd(room, now, sizeof now)) { close(s); return SP_ROOM; }
    if (v == room) { /* left there by a trainer that was stopped: the same piece goes on, another one leaves */
        memcpy(&m, now + AR_MAIL, sizeof m); close(s);
        if (!g_rm.blob && !memcmp(now, ARABA, AR_MAIL) && !memcmp(now + AR_MAIL + AR_BOX, ARABA + AR_MAIL + AR_BOX, sizeof ARABA - AR_MAIL - AR_BOX) && m.base == g_base) { g_po.want = m.want; g_po.clear = m.clear; g_po.on = m.on || m.con || m.safe; g_po.repair = m.repair; return 0; }
        sp_off(); usleep(300000); sp_clean(); return -1;
    }
    for (i = 0; i < sizeof now && !now[i]; i++) { }
    if (i < sizeof now) { close(s); if (memcmp(now, ARABA, 32) && memcmp(now, KISI, 32)) return SP_ROOM; sp_clean(); return -1; }
    memset(&m, 0, sizeof m); m.go_on = g_base + AR_ORIG; m.base = g_base; g_po.want = g_po.clear = g_po.repair = 0; g_po.on = 0;
    memcpy(code, piece, size); memset(code + AR_MAIL, 0, AR_BOX); memcpy(code + AR_MAIL, &m, 16); /* go_on and base, the same in both */
    if (sp_ask(s, 0xBDAA0008u, room & ~0x3FFFull, 0x4000, 7) || sp_wr(s, room, code, size)) r = SP_ROOM;
    else if (rd(g_base + AR_SLOT, &v, 8) || v != g_base + AR_ORIG) r = SP_OTHER; else r = sp_wr(s, g_base + AR_SLOT, &room, 8) ? SP_NO : 0;
    close(s); return r;
}
static void sp_begin(uint64_t key, float dist) { g_mk.st = 1; g_mk.why = 0; g_mk.t0 = g_mk.t = now_ms(); g_mk.key = key; g_mk.dist = dist; g_rm.why = 0; g_rm.asked = 0; }
static void sp_car(void) { /* the piece is there: the car */
    unsigned t = now_ms(); Mail m; uint32_t st = AR_ASKED;
    if (g_mk.st == 1) {
        memset(&m, 0, sizeof m); m.key = g_mk.key; if (g_mk.oldpid == g_pid) memcpy(m.old, g_mk.old, 16);
        if (sp_put(SP_AT(key), &m.key, offsetof(Mail, state) - offsetof(Mail, key)) || sp_put(SP_AT(dist), &g_mk.dist, 4) || sp_put(SP_AT(state), &st, 4)) { if (t - g_mk.t0 > 15000) { g_mk.st = 4; g_mk.why = SP_NO; } return; }
        g_mk.st = 2; g_mk.t0 = g_mk.t = now_ms(); return;
    }
    if (t - g_mk.t < 50) return;
    g_mk.t = t; if (rd(g_base + AR_ROOM + AR_MAIL, &m, sizeof m)) return;
    if (m.state < AR_DONE && t - g_mk.t0 < (m.state == AR_ASKED ? 6000u : 18000u)) return;
    g_mk.why = m.state == AR_DONE ? 0 : m.state == AR_ASKED ? SP_PAUSED : SP_NO; g_mk.st = 4; st = 0;
    if (m.state == AR_DONE) { memcpy(g_mk.old, m.got, 16); g_mk.oldpid = g_pid; }
    if (m.state < AR_DONE) sp_put(SP_AT(state), &st, 4); /* not later, when nobody waits for it any more */
}
static int sp_idle(void) { uint32_t on, con, safe, fast; return !rd(SP_AT(on), &on, 4) && !rd(SP_AT(con), &con, 4) && !rd(SP_AT(safe), &safe, 4) && !rd(SP_AT(fast), &fast, 4) && !on && !con && !safe && !fast; } /* it holds nothing any more */
static void sp_pol(void) {
    static unsigned last; unsigned t = now_ms(); uint32_t w = (on_wanted ? AR_POLICE : 0) | (on_car ? AR_CARE : 0) | (on_god ? AR_GOD : 0) | (on_power ? AR_FAST : 0) | (on_power == 2 ? AR_FASTER : 0); if (g_ki.st) w = 0; /* it has to make room */
    if (g_po.want != w && !sp_put(SP_AT(want), &w, 4)) { if (!(g_po.want & AR_CARE) && w & AR_CARE) { guard(0); guard_sweep(); } g_po.want = w; g_po.on = 1; } /* our own marks go first, the game sets its own */
    if (t - last < 200) return;
    last = t; if (!g_po.want && g_po.on && sp_idle()) g_po.on = 0;
}
static int pol_live(void) { return g_rm.st == 2 && g_rm.pid == g_pid && (g_po.want & AR_POLICE) != 0; } /* the game itself keeps the police away: our own writes are not needed then */
static int care_live(void) { return g_rm.st == 2 && g_rm.pid == g_pid && (g_po.want & AR_CARE) != 0; }
static int god_live(void) { return g_rm.st == 2 && g_rm.pid == g_pid && (g_po.want & AR_GOD) != 0; }
static int fast_live(void) { return g_rm.st == 2 && !g_rm.blob && g_rm.pid == g_pid && (g_po.want & AR_FAST) != 0; }
static struct { int guns, ask, done; unsigned t; uint32_t n, pick[2]; } g_wp; /* the weapons: guns 1 asked for, 2 the game is at it */
static const char *const GUNK[] = {"Tabancalar", "Altıpatlarlar", "Hafif makineliler", "Pompalı tüfekler", "Piyade tüfekleri", "Taktik tüfekler", "Keskin nişancı tüfekleri", "Makineli tüfekler", "Roketatar ve bombaatarlar", "Patlayıcılar", "Özel"};
#define G(h, kind, best, name) {h, kind, best, name},
static const struct { uint32_t h; uint8_t kind, best; const char *name; } GUNL[] = {
#include "guns.h"
};
#undef G
#define GUNN (int)(sizeof GUNL / sizeof *GUNL)
_Static_assert(sizeof GUNL / sizeof *GUNL <= 64, "Mail.pick");
static int g_fixask; static unsigned g_fixask_t;
static void te_new(void) { g_rm.why = 0; g_rm.asked = 0; }
static void te_end(int why) { /* 0 there, 1 back where he was, 2 it could not be done this way: the old one, in a car */
    g_te.st = 0; if (g_go.phase != 3) return;
    if (why == 2 && g_go.ent != g_p.ped) { if (g_go.noz) g_go.dst[2] = 40.f; g_go.phase = 1; g_go.t0 = now_ms(); return; }
    if (why) g_goback++; else g_goback = 0;
    g_go.phase = 0;
}
static void sp_go(void) {
    unsigned t = now_ms(); uint32_t v; uint32_t one = TP_ASKED, z = 0, ex = (uint32_t)g_te.exact;
    if (g_te.st == 1) {
        if (sp_put(SP_AT(to), g_te.to, 12) || sp_put(SP_AT(exact), &ex, 4) || sp_put(SP_AT(face), &g_te.face, 4) || sp_put(SP_AT(go), &one, 4)) { if (t - g_te.t0 > 15000) te_end(2); return; }
        g_te.st = 2; g_te.t0 = g_te.t = now_ms(); return;
    }
    if (t - g_te.t < 50) return;
    g_te.t = t; if (rd(SP_AT(go), &v, 4)) return;
    if (v < 10 && t - g_te.t0 < (v == TP_ASKED ? 6000u : 60000u)) return;
    if (v < 10) { sp_put(SP_AT(go), &z, 4); te_end(v == TP_ASKED ? 1 : 2); } else te_end(v == TP_THERE ? 0 : 1);
}
static void sp_guns(void) {
    unsigned t = now_ms(); uint32_t v[4], one = 1, z = 0;
    if (g_wp.guns == 1) { if (!sp_put(SP_AT(pick), g_wp.pick, 8) && !sp_put(SP_AT(guns), &one, 4)) { g_wp.guns = 2; g_wp.t = t; } else if (t - g_wp.t > 15000) { g_wp.guns = 0; g_wp.done = -1; } return; }
    if (t - g_wp.t < 300 || rd(SP_AT(guns), v, 12)) return;
    if (v[0] >= 10) { g_wp.n = v[2]; g_wp.guns = 0; g_wp.done = 1; } else if (t - g_wp.t > 60000) { sp_put(SP_AT(guns), &z, 4); g_wp.guns = 0; g_wp.done = -1; }
}
static int guns_ask(const char *c) { /* " " all, "/c/3 " a kind, "/b " the best of every kind, "/b/3 " of one, "/w/82ACE2D4 " a single one */
    uint32_t p[2] = {0, 0}; int how = *c == ' ' ? 'a' : c[0] == '/' && c[1] ? c[1] : 0, any = 1; unsigned long v = 0; char *e;
    if (how != 'a') { c += how ? 2 : 0; any = *c == ' '; if (!any) { if (*c != '/' || !strchr("0123456789ABCDEF", c[1]) || !c[1]) return -1; v = strtoul(c + 1, &e, how == 'w' ? 16 : 10); if (*e != ' ') return -1; } if (how != 'b' && (any || (how != 'c' && how != 'w'))) return -1; }
    for (int i = 0; i < GUNN; i++) if (how == 'a' || (how == 'w' ? GUNL[i].h == v : (any || GUNL[i].kind == v) && (how == 'c' || GUNL[i].best))) p[i >> 5] |= 1u << (i & 31);
    if (!(p[0] | p[1])) return -1;
    if (g_wp.guns || player()) return -1;
    memcpy(g_wp.pick, p, 8); g_wp.guns = 1; g_wp.done = 0; g_wp.t = now_ms(); te_new(); return 0; }
static int fix_ask(void) { uint64_t c = 0; if (player() || rd(g_base + CAR_PTR, &c, 8) || !c) return -1; g_fixask = 1; g_fixask_t = now_ms(); te_new(); return 0; }
static void sp_fix(void) { uint32_t c = g_po.repair + 1; if (!sp_put(SP_AT(repair), &c, 4)) { g_po.repair = c; g_fixask = 0; } }
static struct { int st, pass, res; unsigned t; } g_ri; /* into the nearest vehicle: st 1 asked for, 2 the game is at it; res 1 in it, -1 no */
static int ride_ask(int pass) { if (g_ri.st) return 0; if (player()) return -1; g_ri.st = 1; g_ri.pass = pass; g_ri.res = 0; g_ri.t = now_ms(); te_new(); return 0; }
static void sp_ride(void) {
    unsigned t = now_ms(); uint32_t v, one = 1, z = 0, pass = (uint32_t)g_ri.pass;
    if (g_ri.st == 1) { if (!sp_put(SP_AT(passenger), &pass, 4) && !sp_put(SP_AT(ride), &one, 4)) { g_ri.st = 2; g_ri.t = t; } else if (t - g_ri.t > 15000) { g_ri.st = 0; g_ri.res = -1; } return; }
    if (t - g_ri.t < 100 || rd(SP_AT(ride), &v, 4)) return;
    if (v >= 10) { g_ri.res = v == 10 ? 1 : -1; g_ri.st = 0; } else if (t - g_ri.t > 8000) { sp_put(SP_AT(ride), &z, 4); g_ri.res = -1; g_ri.st = 0; }
}
#define KI_AT(f) (g_base + AR_ROOM + AR_MAIL + offsetof(Kisi, f))
static int ki_ask(uint64_t key, int mode) {
    uint64_t p; if (g_ki.st) return 0; if (attach() || rd(g_base + AR_PED, &p, 8) || !p || (mode == KI_SELF ? !g_ki.lead[0] && !g_ki.lead[1] : mode == KI_NAKED ? 0 : !key)) return -1;
    g_ki.st = 1; g_ki.pid = g_pid; g_ki.mode = mode; g_ki.key = key; if (mode == KI_WEAR) g_giy.res = 0; else g_ki.res = 0; g_ki.t = now_ms(); te_new(); return 0;
}
static void ki_fail(void) { g_ki.st = 0; if (g_ki.mode == KI_WEAR) g_giy.res = KI_FAILED; else g_ki.res = KI_FAILED; }
static void sp_kisi(void) {
    unsigned t = now_ms(); Kisi k; uint32_t st = KI_ASKED;
    if (g_ki.st == 1) {
        memset(&k, 0, sizeof k); k.mode = (uint32_t)g_ki.mode; k.key = g_ki.key; memcpy(k.lead, g_ki.lead, 16); memcpy(k.mine, g_ki.mine, 16);
        k.n = g_giy.n; k.noff = g_giy.noff; memcpy(k.set, g_giy.set, sizeof k.set); memcpy(k.off, g_giy.off, sizeof k.off);
        if (g_ki.mode == KI_WEAR && sp_put(KI_AT(n), &k.n, sizeof k - offsetof(Kisi, n))) { if (t - g_ki.t > 30000) { g_ki.st = 0; g_giy.res = KI_FAILED; } return; }
        if (!sp_put(KI_AT(key), &k.key, 8) && !sp_put(KI_AT(mode), &k.mode, 4) && !sp_put(KI_AT(lead), k.lead, 32) &&
            (g_ki.mode != KI_NAKED || !sp_put(KI_AT(target), &g_ki.target, 8)) && !sp_put(KI_AT(state), &st, 4)) { g_ki.st = 2; g_ki.t = now_ms(); }
        else if (t - g_ki.t > 30000) ki_fail();
        return;
    }
    if (t - g_ki.t < 100 || rd(g_base + AR_ROOM + AR_MAIL, &k, sizeof k)) return;
    if (k.state < KI_DONE && t - g_ki.t < (k.state == KI_ASKED ? 6000u : 30000u)) return;
    if (k.state < KI_DONE) { st = 0; sp_put(KI_AT(state), &st, 4); }
    if (g_ki.mode == KI_WEAR) { g_giy.res = k.state < KI_DONE ? KI_FAILED : (int)k.state; g_ki.st = 0; return; }
    if (g_ki.mode == KI_NAKED) { g_ki.res = k.state < KI_DONE ? KI_FAILED : (int)k.state; g_ki.st = 0; return; }
    g_ki.res = k.state < KI_DONE ? KI_FAILED : (int)k.state; g_ki.st = 0; memcpy(g_ki.lead, k.lead, 16); memcpy(g_ki.mine, k.mine, 16);
    if (k.state == KI_DONE && g_ki.mode != KI_BESIDE) g_ki.now = g_ki.mode == KI_SELF ? 0 : g_ki.key;
    if (k.state == KI_NOLEAD) { memset(g_ki.lead, 0, 16); memset(g_ki.mine, 0, 16); g_ki.now = 0; }
}
static int pol_clear(void) { /* as a script does it; 0 done */
    uint32_t c, d = 0; if (g_rm.st != 2 || g_rm.pid != g_pid || g_rm.blob) return -1;
    c = g_po.clear + 1; if (sp_put(SP_AT(clear), &c, 4)) return -1;
    g_po.clear = c; for (int i = 0; i < 20; i++) { usleep(30000); if (!rd(SP_AT(cleared), &d, 4) && d == c) return 0; }
    return -1;
}
static int g_polask; static unsigned g_polask_t; /* the button was pressed before the piece was there */
static void sp_cannot(void) { /* the piece is not there and will not be for a while */
    if (g_mk.st == 1 || g_mk.st == 2) { g_mk.st = 4; g_mk.why = g_rm.why; }
    if (g_te.st) te_end(2);
    if (g_wp.guns) { g_wp.guns = 0; g_wp.done = -1; }
    if (g_ri.st) { g_ri.st = 0; g_ri.res = -1; }
    if (g_ki.st) ki_fail();
    g_fixask = 0;
}
static void sp_step(void) {
    unsigned t = now_ms(); int r, need; uint64_t v;
    if (g_rm.pid != g_pid) { int car = g_mk.st == 1; memset(&g_rm, 0, sizeof g_rm); g_rm.pid = g_pid; g_po.want = 0; g_po.on = 0; if (!car) g_mk.st = 0; if (g_ki.pid != g_pid) memset(&g_ki, 0, sizeof g_ki); g_te.st = g_wp.guns = g_fixask = g_ri.st = 0; if (g_go.phase == 3) g_go.phase = 0; if (!g_pid) return; }
    if (!g_pid || !g_base) return;
    if (g_polask && t - g_polask_t > 20000) g_polask = 0;
    if (g_fixask && t - g_fixask_t > 20000) g_fixask = 0;
    need = g_mk.st == 1 || g_mk.st == 2 || g_te.st || g_wp.guns || g_fixask || g_ri.st || on_wanted || on_car || on_god || on_power || g_po.on || g_polask || g_ki.st;
    if (g_rm.st == 2 && !g_rm.blob && g_ki.st) need = g_mk.st == 2 || g_te.st == 2 || g_wp.guns == 2 || g_ri.st == 2 || g_po.on || g_po.want; /* what is under way is finished first */
    if (g_rm.st == 2 && g_rm.blob) need = g_ki.st;
    if (g_rm.st == 0) {
        if (!need) { static unsigned look; if (t - look < 5000) return; look = t; if (rd(g_base + AR_SLOT, &v, 8) || v != g_base + AR_ROOM) return; g_rm.why = 0; }
        if (g_rm.why && t - g_rm.bad < 30000) { sp_cannot(); return; }
        if (!g_ki.st && player()) { if (g_mk.st == 1 && t - g_mk.t0 > 15000) { g_mk.st = 4; g_mk.why = SP_PAUSED; } if (g_te.st && t - g_te.t0 > 15000) te_end(1); return; }
        g_rm.st = 1; g_rm.t0 = t; g_rm.t = t - 1000; g_rm.why = g_rm.asked = 0; g_rm.blob = g_ki.st != 0;
    }
    if (g_rm.st == 1) {
        if (t - g_rm.t < 700) return;
        g_rm.t = t; if ((r = sp_in()) < 0) { if (t - g_rm.t0 < 15000) return; r = SP_NO; }
        if (r) { if (r == SP_NO) sp_off(); g_rm.why = r; g_rm.bad = now_ms(); g_rm.st = 0; g_polask = 0; sp_cannot(); return; }
        g_rm.st = 2; g_rm.t = now_ms(); return;
    }
    if (g_rm.st == 2) {
        if (t - g_rm.t >= 1000) { g_rm.t = t; if (!rd(g_base + AR_SLOT, &v, 8) && v != g_base + AR_ROOM) { g_rm.st = 0; g_rm.why = SP_OTHER; g_rm.bad = t; g_po.want = 0; g_po.on = 0; sp_cannot(); return; } }
        if (g_rm.blob) { if (g_ki.st) sp_kisi(); if (!need) { sp_off(); g_rm.st = 3; g_rm.t = g_rm.t0 = now_ms(); } return; }
        if (g_mk.st == 2 || (g_mk.st == 1 && !g_ki.st)) sp_car();
        if (g_te.st == 2 || (g_te.st && !g_ki.st)) sp_go();
        if (g_wp.guns == 2 || (g_wp.guns && !g_ki.st)) sp_guns();
        if (g_ri.st == 2 || (g_ri.st && !g_ki.st)) sp_ride();
        if (g_fixask && !g_ki.st) sp_fix();
        sp_pol(); if (g_polask && !g_ki.st) { g_polask = 0; pol_clear(); }
        if (!need) { sp_off(); g_rm.st = 3; g_rm.t = g_rm.t0 = now_ms(); }
        return;
    }
    if (t - g_rm.t < 400) return;
    g_rm.t = t; if (sp_off() && t - g_rm.t0 < 30000) return; /* a thread may still have been on its way through */
    sp_clean(); g_rm.st = 0;
}
static void sp_end(void) { /* at once: the trainer goes away */
    uint32_t z = 0, go;
    if (g_rm.pid == g_pid && g_rm.st >= 2) {
        if (g_rm.blob) { if (g_ki.st == 2) for (int i = 0; i < 100 && !rd(KI_AT(state), &go, 4) && go && go < KI_DONE; i++) usleep(50000); }
        else if (g_rm.st == 2 && (g_po.want || g_po.on) && !sp_put(SP_AT(want), &z, 4)) for (int i = 0; i < 60; i++) { usleep(30000); if (sp_idle()) break; }
        if (!g_rm.blob && g_rm.st == 2 && g_te.st == 2) for (int i = 0; i < 100 && !rd(SP_AT(go), &go, 4) && go && go < 10; i++) usleep(30000); /* not while he hangs in the air */
        for (int i = 0; i < 5 && sp_off(); i++) usleep(50000);
        usleep(400000); sp_clean();
    }
    g_rm.st = 0; g_mk.st = 0; g_po.want = 0; g_po.on = 0; g_te.st = g_wp.guns = g_fixask = g_ri.st = g_ki.st = 0; if (g_go.phase == 3) g_go.phase = 0;
}
static void call_stop(int res) { if (g_ca.phase) { g_ca.phase = 0; g_ca.res = res; g_ca.want = 0; } }
static void call_end(void) { sp_end(); call_stop(0); } /* quit and swap */
static int call_car(uint32_t model) {
    uint64_t k = key_of(model), all = allkey(model), c = 0;
    if (!model) { if (g_mk.st) g_mk.st = 0; call_stop(0); return 0; }
    if (g_ca.phase || !all || player() || world(g_p.ped + 0x70, g_ca.me)) return -1;
    float me[3]; memcpy(me, g_ca.me, 12); memset(&g_ca, 0, sizeof g_ca); memcpy(g_ca.me, me, 12); g_ca.d = -1.f;
    g_ca.pid = g_pid; g_ca.want = model; g_ca.key = k; g_ca.pos = PK_FROM; g_ca.t0 = now_ms(); g_ca.phase = 2;
    rd(g_base + CAR_PTR, &c, 8); sp_begin(all, !k ? 14.f : c ? 10.f : 6.f); return 0; /* the big ones, the boats and what flies need more room */
}
static int models_json(char *o, size_t cap) { /* {"k":[the kinds],"m":[[model, name, kind], ...]}: what can be called */
    size_t l = (size_t)snprintf(o, cap, "{\"k\":["); int w;
    for (unsigned i = 0; i < sizeof KINDS_TR / sizeof *KINDS_TR; i++) l += (size_t)snprintf(o + l, cap - l, "%s\"%s\"", i ? "," : "", KINDS_TR[i]);
    l += (size_t)snprintf(o + l, cap - l, "],\"m\":["); size_t first = l;
    for (unsigned i = 0; i < sizeof ALLK / sizeof *ALLK; i++) for (unsigned j = 0; j < sizeof CARS / sizeof *CARS; j++) if (CARS[j].h == ALLK[i].h) {
        w = snprintf(o + l, cap - l, "%s[%u,\"%s\",%d]", l > first ? "," : "", ALLK[i].h, CARS[j].n, ALLK[i].c); if (w > 0 && (size_t)w + 3 < cap - l) l += (size_t)w; break;
    }
    o[l] = ']'; o[l + 1] = '}'; return (int)l + 2;
}
static int undriven(uint32_t h) { for (unsigned i = 0; i < sizeof ALLK / sizeof *ALLK; i++) if (ALLK[i].h == h) return ALLK[i].c >= KIND_TRAILER; return 0; } /* a trailer or a train */
/* Changing the car: a car is a hundred parts made for its model, so the one being driven cannot become another. Instead one of the wanted
 * model is found or called, and as soon as the player is out the two trade places. The old one waits a little above the other's place
 * until that is free. Not while somebody else sits in it, nor while the player stands where the new one goes. */
#define CH_OUT 2500u
static struct { uint64_t car; uint32_t model; int pid; unsigned t; } g_drv; /* the car driven last, and when that was seen */
static struct { int on, last, why; } g_chg; /* why it waits: 1 the player is in the car, 2 somebody is, 3 the player is in the way */
static void drv_see(void) {
    static unsigned last; unsigned t = now_ms(); uint64_t c = 0; uint8_t o[0x100]; if (t - last < 300) return; last = t;
    if (g_drv.pid != g_pid) memset(&g_drv, 0, sizeof g_drv);
    if (player() || rd(g_base + CAR_PTR, &c, 8) || !c || rd(c, o, sizeof o)) return;
    g_drv.car = c; g_drv.model = car_model(o); g_drv.pid = g_pid; g_drv.t = t;
}
static int pose(uint64_t car, Br *s) {
    uint64_t i = inst_car(car); float f[3], c[3], r; if (!i || world(i + 0x80, s->w) || rd(i + 0x60, f, 12) || rd(i + 0x90, c, 12) || !((r = root(f[0] * f[0] + f[1] * f[1])) > 0.1f && r < 1.1f)) return -1;
    s->car = car; s->f[0] = f[0] / r; s->f[1] = f[1] / r; r = c[2] - s->w[2]; s->c[2] = r > -3.f && r < 3.f ? r : 0; return 0; /* c[2]: how much higher its middle is */
}
static int riding(uint64_t car) { /* is somebody other than the player in it? */
    static uint8_t p[PEDS * PED_SIZE]; uint64_t pool, obj; uint8_t c[16]; uint32_t id; if (rd(g_base + A_POOL, &pool, 8) || rd(pool, &obj, 8) || rd(obj, p, sizeof p) || rd(car + 0x70, c, 16)) return 1;
    for (uint32_t i = 0; i < PEDS; i++) { memcpy(&id, p + i * PED_SIZE + 0x9C, 4); if ((id & 0x3E0000) == 0x60000 && (id & 0x1FFFF) == i && obj + i * PED_SIZE != g_p.ped && far2(p + i * PED_SIZE, c) < 1.15f * 1.15f) return 1; }
    return 0;
}
static int change_try(void) { /* 0 the two are on their way */
    static uint8_t v[VEHS * 0x100]; uint64_t at, car, b, best, old = g_drv.car; float w[3], s[3] = {0, 0, 0}, lon, lat; Br o, n; uint32_t k;
    if (g_drv.model == g_ca.want) return 0; /* in one already */
    if (g_br.car || g_sw.t0 || g_clip.on || g_go.phase & 1 || cars_in(v, &at, &car)) return -1;
    if (car || now_ms() - g_drv.t < CH_OUT) { g_chg.why = 1; return -1; }
    k = old < at ? VEHS : (uint32_t)((old - at) / 0x100);
    if (g_drv.pid != g_pid || k >= VEHS || !car_id(v + k * 0x100, k) || car_model(v + k * 0x100) != g_drv.model || dist2(old, g_p.ped) > 900.f || pose(old, &o)) return bring(g_ca.want); /* the old one is not here any more */
    if ((b = body(old)) && !rd(b + 0x180, s, 12) && dot(s, s) > 0.25f) return -1;
    if (riding(old)) { g_chg.why = 2; return -1; }
    if (!(best = pick(v, at, old, g_ca.want)) || pose(best, &n) || world(g_p.ped + 0x70, w)) { g_chg.why = 0; return -1; }
    w[0] -= o.w[0]; w[1] -= o.w[1]; lon = w[0] * o.f[0] + w[1] * o.f[1]; lat = w[0] * o.f[1] - w[1] * o.f[0];
    if (lon > -3.2f && lon < 3.2f && lat > -1.7f && lat < 1.7f) { /* beside it: a little further from the player, who has 1.7 m from the middle then */
        float d = lat < 0 ? 1.7f + lat : lat - 1.7f; if (lat > -0.9f && lat < 0.9f) { g_chg.why = 3; return -1; }
        o.w[0] += o.f[1] * d; o.w[1] -= o.f[0] * d;
    }
    g_sw.a = n; g_sw.b = o; memcpy(g_sw.a.w, o.w, 12); memcpy(g_sw.a.f, o.f, 8); memcpy(g_sw.b.w, n.w, 12); memcpy(g_sw.b.f, n.f, 8); /* a: the new car at the old one's place, b: the old one at the new one's */
    g_sw.t0 = now_ms() | 1; g_chg.why = 0; return 0;
}
static void sw_put(Br s, float up) { float z = s.c[2]; s.w[2] += up; memcpy(s.c, s.w, 12); s.c[2] += z; br_put(&s); }
static void sw_step(void) {
    unsigned t = now_ms() - g_sw.t0; if (t > 2000 && t < 0x80000000u) { g_sw.t0 = 0; return; }
    sw_put(g_sw.b, t < 700 ? 1.9f : 0.35f); if (t >= 350 && t < 0x80000000u) sw_put(g_sw.a, 0.35f);
}
static int change(uint32_t model) {
    if (g_drv.pid != g_pid || !g_drv.car || !model || model == g_drv.model || undriven(model)) return -1;
    if (!(g_ca.phase && g_ca.want == model) && call_car(model)) return -1;
    g_chg.on = g_chg.last = 1; g_chg.why = 0; return 0;
}
static void call_step(void) {
    unsigned t = now_ms(), s = t;
    if (!g_ca.phase) { g_chg.on = 0; return; }
    if (g_ca.pid != g_pid) { memset(&g_ca, 0, sizeof g_ca); g_ca.res = -1; g_mk.st = 0; return; } /* the game was closed: its lists went with it */
    if (g_ca.phase == 2) {
        if (g_mk.st != 4) return;
        g_mk.st = 0; g_ca.t0 = now_ms();
        if (!g_mk.why) { if (g_chg.on) g_ca.phase = 3; else call_stop(1); return; }
        if (!g_ca.key || g_mk.why == SP_PAUSED) { call_stop(-1); return; }
        g_ca.phase = car_near(g_ca.want) ? 3 : 1; return; /* the old way */
    }
    if (player()) return;
    if (g_ca.phase == 1) { while (g_ca.phase == 1 && now_ms() - s < 40) park_find(); return; }
    if (t - g_ca.t < 300) return;
    g_ca.t = t;
    if (!(g_chg.on ? change_try() : bring(g_ca.want))) { call_stop(1); return; }
    int near = car_near(g_ca.want); if (!near) g_ca.seen = 0; /* the player drove away from it: look for another */
    if (near && !g_ca.seen) { g_ca.seen = 1; say(g_chg.on ? "Yeni araban hazır. Dur ve in, yerine gelecek" : "Araban geldi, durunca önüne çıkacak"); }
    if (t - g_ca.t0 > CALL_MS) call_stop(-1); else if (!g_ca.seen && !g_ca.all) { g_ca.pos = PK_FROM; g_ca.all = 1; g_ca.phase = 1; } /* there was one near, so nobody has looked yet */
    else if (!g_ca.seen) { float w[3]; if (!world(g_p.ped + 0x70, w)) park_miss(w); }
}
/* Car power. Component 0x17 holds the car's card: a list of settings records (+0x28, +0x24 how many), the model's own ones (+0x58, its list
 * at +0x18) or, for what a shop has changed, copies made for the car. Compared on an Itali RSX before and after the shop, all that it
 * changes in numbers is here, with level 1 as the shop does it: engine, turbo, gearbox, brakes, grip. Level 2 is more of the same, and
 * the ratings that the game shows (a table by 64-bit name, 100 to a point) are set to 10. Everything is counted from the model's own
 * record, and put back when switched off, when the player gets out, on swap and on quit.
 * A car that no shop has touched uses the model's own engine and gearbox records, and so do all others of its model: writing there made
 * them fast too. Only two places in the car's own parts point there, so such a car gets the records of a model that is not around,
 * filled with a copy of its own ones, and those are made stronger. The list in 0x17 is left alone: it says what is freed with the car. */
#define VT_TUNE 0xA20E630ull
#define VT_CARDS 0xA1DEEA0ull
#define VT_CARD 0xA20F160ull
#define VA_RATE 0xCB72050ull
#define VT_GEAR 0xA20E670ull
#define VT_BRAKE 0xA20E570ull
#define VT_GRIP 0xA20E5B0ull
static const struct { uint64_t vt; uint32_t off; float by[2], to[2]; } POW[] = { /* by: times the model's own; 0: to */
    {VT_TUNE, 0x20, {1.2093f, 1.55f}, {0, 0}}, {VT_TUNE, 0x2C, {1.2f, 1.55f}, {0, 0}}, {VT_TUNE, 0x34, {1.2f, 1.55f}, {0, 0}},
    {VT_TUNE, 0x4C, {0, 0}, {5.f, 5.f}}, {VT_TUNE, 0x50, {0, 0}, {.2f, .2f}}, {VT_TUNE, 0x54, {0, 0}, {-.3f, -.3f}}, {VT_TUNE, 0x64, {0, 0}, {.35f, .35f}},
    {VT_GEAR, 0x84, {0, 0}, {.025f, .02f}}, {VT_GEAR, 0x88, {0, 0}, {.022f, .02f}}, {VT_GEAR, 0x9C, {1.08f, 1.3f}, {0, 0}},
    {VT_BRAKE, 0x18, {1.6f, 2.5f}, {0, 0}}, {VT_GRIP, 0xB4, {1.04f, 1.3f}, {0, 0}}};
#define NPOW (sizeof POW / sizeof *POW)
static struct { uint64_t at, obj, is; float old, now; } g_pw[NPOW + 13]; static unsigned g_npw; static uint64_t g_pwcar; static int g_pwok, g_pwlive; static pid_t g_pwpid;
#define LENDN 2
static const struct { uint32_t kind; uint64_t part; uint32_t at; uint64_t vt; uint32_t len; } LEND[LENDN] = {{0x12, 0xA1DED60ull, 0x108, VT_TUNE, 0x160}, {0x10, 0xA1DECE0ull, 0x18, VT_GEAR, 0xF8}};
static struct { uint64_t rec, part, ptr, orig; uint8_t old[0x160], now[0x160]; } g_ln[LENDN]; /* rec: the record lent, part+at: the pointer that was turned to it, orig: where it pointed */
static uint64_t g_pwptr[LENDN], g_pwrec[LENDN]; /* the two pointers of the car, and where they should point while this is on */
static int rec_put(uint64_t rec, const uint8_t *to, uint8_t *is, uint32_t len) { /* not the first 8: what kind of record it is */
    for (uint32_t o = 8; o < len; o += 8) if (memcmp(to + o, is + o, 8)) { if (wr(rec + o, to + o, 8) < 0) return -1; memcpy(is + o, to + o, 8); }
    return 0;
}
static int power_held(void) { return g_npw || g_ln[0].rec || g_ln[1].rec; }
static void power_drop(void) { g_npw = 0; g_ln[0].rec = g_ln[1].rec = 0; g_pwcar = 0; } /* the game they were in is gone */
static void lend_back(int j) {
    uint64_t v, p; if (!g_ln[j].rec) return;
    if (!rd(g_ln[j].part, &v, 8) && v == g_base + LEND[j].part && !rd(g_ln[j].ptr, &p, 8) && p == g_ln[j].rec && wr(g_ln[j].ptr, &g_ln[j].orig, 8) < 0) return;
    if (!rd(g_ln[j].rec, &v, 8) && v == g_base + LEND[j].vt && (rd(g_ln[j].rec, g_ln[j].now, LEND[j].len) || rec_put(g_ln[j].rec, g_ln[j].old, g_ln[j].now, LEND[j].len))) return;
    g_ln[j].rec = 0;
}
static void power_off(void) { /* only where the record is still that record and the number still ours */
    unsigned left = 0;
    for (unsigned i = 0; i < g_npw; i++) {
        uint64_t v; float f; if (rd(g_pw[i].obj, &v, 8) || v != g_pw[i].is || rd(g_pw[i].at, &f, 4) || bits(f) != bits(g_pw[i].now)) continue;
        if (wr(g_pw[i].at, &g_pw[i].old, 4) < 0) g_pw[left++] = g_pw[i];
    }
    g_npw = left; g_pwcar = 0; g_pwok = 0; if (!left) for (int j = 0; j < LENDN; j++) lend_back(j);
}
static int power_put(uint64_t obj, uint64_t is, uint32_t off, float v) {
    float f; if (g_npw >= sizeof g_pw / sizeof *g_pw || rd(obj + off, &f, 4)) return -1;
    if (bits(f) == bits(v)) return 0;
    g_pw[g_npw].at = obj + off; g_pw[g_npw].obj = obj; g_pw[g_npw].is = is; g_pw[g_npw].old = f; g_pw[g_npw++].now = v; /* noted first: a write can fail after it was made */
    return wr(obj + off, &v, 4) < 0 ? -1 : 0;
}
static uint64_t power_rec(const uint64_t *l, uint32_t n, uint64_t vt) {
    for (uint32_t i = 0; i < n; i++) { uint64_t v; if (heap(l[i], 0x18) && !rd(l[i], &v, 8) && v == g_base + vt) return l[i]; }
    return 0;
}
static int model_in(uint32_t model) { /* is one of them loaded? */
    static uint8_t v[VEHS * 0x100]; uint64_t at, car; if (cars_in(v, &at, &car)) return 1;
    for (uint32_t i = 0; i < VEHS; i++) if (car_id(v + i * 0x100, i) && car_model(v + i * 0x100) == model) return 1;
    return 0;
}
static const uint32_t LENDER[] = {0xB9C8D333u, 0x5E2E6CB6u, 0xA9CD7AA5u}; /* Wheelchair, MTL CR5013, Boomazoom: engine and gearbox records of their own, no other model uses them */
static uint64_t g_sp[3][LENDN]; static pid_t g_sppid;
static void spares(uint64_t row) { /* the models' cards lie one after the other, 0x48 each, `row` is one of them */
    static uint8_t b[0x48 * 64]; if (g_sppid == g_pid) return;
    memset(g_sp, 0, sizeof g_sp); g_sppid = g_pid;
    for (int up = 0; up < 2; up++) for (int64_t c = 0, on = 1; on && c < 40; c++) {
        uint64_t at = up ? row + (uint64_t)c * sizeof b : row - (uint64_t)(c + 1) * sizeof b; if (!heap(at, sizeof b) || rd(at, b, sizeof b)) break;
        for (int i = 0; i < 64; i++) {
            uint64_t q[4], l[64]; memcpy(q, b + 0x48 * (up ? i : 63 - i), sizeof q); uint32_t n = (uint32_t)(q[2] >> 32);
            if (q[0] != g_base + VT_CARD) { on = 0; break; }
            for (int w = 0; w < 3; w++) if ((uint32_t)q[1] == LENDER[w] && n && n <= 64 && heap(q[3], 8 * n) && !rd(q[3], l, 8 * n)) for (int j = 0; j < LENDN; j++) g_sp[w][j] = power_rec(l, n, LEND[j].vt);
        }
    }
}
static uint64_t lend_rec(int j, uint64_t car, uint64_t model, uint64_t row) { /* the engine (0) or gearbox (1) record to write in, 0 none */
    g_pwptr[j] = g_pwrec[j] = 0;
    uint64_t c = vcomp(car, LEND[j].kind, LEND[j].part, LEND[j].at + 8), p, v, s = 0; if (!c || rd(c + LEND[j].at, &p, 8) || !heap(p, LEND[j].len) || rd(p, &v, 8) || v != g_base + LEND[j].vt) return 0;
    spares(row); for (int w = 0; w < 3; w++) if (p == g_sp[w][j] && model && p != model) { if (wr(c + LEND[j].at, &model, 8) < 0) return 0; p = model; } /* left by a trainer that was killed */
    if (p != model) { g_pwptr[j] = c + LEND[j].at; return g_pwrec[j] = p; } /* the car's own copy, made by a shop */
    for (int w = 0; w < 3 && !s; w++) if (g_sp[w][j] && g_sp[w][j] != model && !model_in(LENDER[w])) s = g_sp[w][j];
    uint8_t m[0x160]; if (!s || rd(s, g_ln[j].old, LEND[j].len) || rd(model, m, LEND[j].len)) return 0;
    memcpy(g_ln[j].now, g_ln[j].old, sizeof m); g_ln[j].part = c; g_ln[j].ptr = c + LEND[j].at; g_ln[j].orig = p; g_ln[j].rec = s;
    if (rec_put(s, m, g_ln[j].now, LEND[j].len) || wr(g_ln[j].ptr, &s, 8) < 0) { lend_back(j); return 0; }
    g_pwptr[j] = g_ln[j].ptr; return g_pwrec[j] = s;
}
static uint64_t rate_row(uint64_t key) { /* 0x70 a row, in the order of the names */
    uint64_t q[2], v; uint32_t lo = 0, hi; if (rd(g_base + VA_RATE, q, 16)) return 0;
    hi = (uint32_t)q[1] & 0xFFFF; if (!hi || hi > 1000 || !heap(q[0], hi * 0x70)) return 0;
    while (lo < hi) { uint32_t m = (lo + hi) / 2; if (rd(q[0] + m * 0x70, &v, 8)) return 0; if (v == key) return q[0] + m * 0x70; if (v < key) lo = m + 1; else hi = m; }
    return 0;
}
static int power_on(uint64_t car, int level, int live) { /* live: the engine is the game's own doing (araba.c, fast), here only brakes, grip and the ratings */
    uint64_t c, h[10], own[64], mine[64], m, key, row; uint32_t n, k; float f[10]; int done = 0;
    if (power_held() || level < 1 || level > 2 || !(c = vcomp(car, 0x17, VT_CARDS, 0x60)) || rd(c + 0x10, h, sizeof h) || h[0] != g_base + VT_CARD) return -1;
    n = (uint32_t)(h[2] >> 32); if (!n || n > 64 || !heap(h[3], 8 * n) || rd(h[3], mine, 8 * n) || !heap(h[9], 0x48)) return -1; /* h[9]: +0x58 */
    uint64_t s[4]; if (rd(h[9], s, sizeof s) || s[0] != g_base + VT_CARD || (uint32_t)s[1] != (uint32_t)h[1]) return -1;
    k = (uint32_t)(s[2] >> 32); if (!k || k > 64 || !heap(s[3], 8 * k) || rd(s[3], own, 8 * k)) return -1;
    if (!live) { uint64_t e = power_rec(own, k, VT_TUNE); float b[2]; if (e && !rd(e + 0x50, b, 8) && (bits(b[0]) || bits(b[1]))) { g_pwok = -1; return -1; } } /* no model has these: a trainer that was killed left its own numbers, and more on top of them would pile up */
    float want[NPOW]; uint64_t at[NPOW], rec[LENDN]; for (int j = 0; j < LENDN; j++) if (live) rec[j] = g_pwptr[j] = g_pwrec[j] = 0; else rec[j] = lend_rec(j, car, power_rec(own, k, LEND[j].vt), h[9]);
    for (unsigned i = 0; i < NPOW; i++) { /* all of it worked out before anything is written: the two records can be one */
        uint64_t a = POW[i].vt == VT_TUNE ? rec[0] : POW[i].vt == VT_GEAR ? rec[1] : power_rec(mine, n, POW[i].vt), b = power_rec(own, k, POW[i].vt); float now, base; at[i] = 0;
        if (!a || rd(a + POW[i].off, &now, 4) || !(now > -1e6f && now < 1e6f)) continue;
        if (!b || rd(b + POW[i].off, &base, 4)) base = now;
        if (POW[i].by[level - 1] > 0) { if (!(base > 1e-4f && base < 1e6f)) continue; want[i] = base * POW[i].by[level - 1]; if (now > want[i]) continue; } else want[i] = POW[i].to[level - 1];
        at[i] = a;
    }
    float was = 0; if (at[0] && (rd(at[0] + POW[0].off, &was, 4) || !(was > 1.f))) at[0] = 0;
    for (unsigned i = 0; i < NPOW; i++) if (at[i] && !power_put(at[i], g_base + POW[i].vt, POW[i].off, want[i])) done++;
    if (level == 2 && !rd(car + 0x20, &m, 8) && heap(m, 0x70) && !rd(m + 0x60, &key, 8) && (row = rate_row(key)) && !rd(row + 0x40, f, sizeof f)) {
        int ok = 1; for (int i = 0; i < 10; i++) if (!(f[i] >= 0.f && f[i] < 5000.f)) ok = 0;
        for (int i = 0; ok && i < 10; i++) if (f[i] < 1000.f) power_put(row, key, 0x40 + 4 * (uint32_t)i, 1000.f);
    }
    if (at[0]) { /* the strongest it gets, worked out when the car was made and not again: with the engine's own number it goes up the same */
        static const struct { uint32_t kind; uint64_t vt; uint32_t off; } OUT[] = {{0x12, 0xA1DED60ull, 0x170}, {0x12, 0xA1DED60ull, 0x174}, {0x10, 0xA1DECE0ull, 0x78}};
        for (int i = 0; i < 3; i++) { uint64_t o = vcomp(car, OUT[i].kind, OUT[i].vt, OUT[i].off + 4); float v; if (o && !rd(o + OUT[i].off, &v, 4) && v > was * .5f && v < was * 1.1f) power_put(o, g_base + OUT[i].vt, OUT[i].off, v * want[0] / was); }
    }
    if (!done && !live) { power_off(); return -1; }
    g_pwcar = car; g_pwlive = live; g_pwok = done; return 0;
}
static int power_lost(void) { /* the game gave the car other records: it has been to a shop */
    for (int j = 0; j < LENDN; j++) { uint64_t p; if (g_pwptr[j] && (rd(g_pwptr[j], &p, 8) || p != g_pwrec[j])) return 1; }
    return 0;
}
static void power_step(void) {
    uint64_t car = 0; int live = fast_live(); if (!on_power && !power_held()) return;
    if (power_held() && g_pwpid != g_pid) power_drop();
    if (player() || rd(g_base + CAR_PTR, &car, 8)) return;
    if (on_power && !live && !g_rm.why) { if (g_pwcar && !g_pwlive && car == g_pwcar && !power_lost()) return; if (power_held() || g_pwcar) power_off(); return; } /* the piece in the game is on its way */
    if (on_power && car && car == g_pwcar && live == g_pwlive && !power_lost()) return;
    if (power_held() || g_pwcar) power_off();
    if (on_power && car && !power_held()) { g_pwpid = g_pid; power_on(car, on_power, live); }
}
static int power_ok(void) { uint32_t f; return !fast_live() ? g_pwok : !rd(SP_AT(fast), &f, 4) && f ? 10 : 0; } /* is it on a car now */
static int power(int level) { if (level < 0 || level > 2 || player()) return -1; if (g_pwpid != g_pid) power_drop(); power_off(); on_power = level; g_rm.why = 0; power_step(); return power_held() && !level ? -1 : 0; }
/* Radio (places from ZackBeal/radio305-ps5's notes and drkm9743/kyty-spotify-fm, checked on 01.003.001). The manager: +0x40 stations (+0x840
 * how many, +0x964 on the wheel), +0xF68 the one listened to, +0x1008 is 1 while the radio is on. A station: +0x08 its number, +0x14
 * and +0x18 what it plays and will play. Each of those: +0x54 state (5 on, 4 getting ready, 1 waiting), +0x90 kind (1 is a song, the
 * others are talk and jingles), +0x80 the second it starts at, on the station's own clock: a double in the sound engine that runs on
 * with the radio off too. The game starts a song when that clock gets to it, and makes it ready 4.6 s before; the next song is always there.
 * The one being heard would play on to its end under the new one: with +0x63 set the game ends it within half a second and frees it.
 * News and adverts are kind 1 too, but have no song number among their markers (+0xBC how many, +0xC0 {ms, number}). The number N is
 * also the song's name: the game's texts "NS" and "NA" are the title and the artist. */
#define A_RADIO 0xDC08A10ull
#define A_SOUND 0xE6D7F80ull
#define SONG_KIND 0x1Fu
#define SONG_STOP 0x63u
static int g_radio; /* 1 there is a next song to go to */
static uint64_t g_songst; static uint32_t g_sid; static double g_sat; /* the next song's number (0 none) and start */
static unsigned g_nextt; static int g_nextn; /* passing news to the next song: how many tries are left */
static int song(int which, double lead, int go) { /* which: number on the wheel, -1 the one listened to. The clock goes to lead seconds before the next song; 2 if what comes is no song */
    uint64_t m, e, st = 0, at, l[12], c; uint32_t n[2], w, k; uint16_t id; uint8_t on, live; double now, t, next = 1e12; uint64_t old[12]; unsigned no = 0; int real = 0;
    if (player() || rd(g_base + A_RADIO, &m, 8) || !heap(m, 0x1010) || rd(g_base + A_SOUND, &e, 8) || rd(m + 0x840, &n[0], 4) || rd(m + 0x964, &w, 4) || n[0] > 255 || w > n[0]) return -1;
    if (which < 0 ? rd(m + 0x1008, &on, 1) || on != 1 || rd(m + 0xF68, &st, 8) : (uint32_t)which >= w || rd(m + 0x40 + 8 * (uint64_t)which, &st, 8)) return -1;
    if (!st || !heap(st, 0x400) || rd(st + 8, &id, 2) || id > 0xCC || rd(st + 0x14, &k, 4) || rd(st + 0x18, &at, 8) || !k || k > 12 || !heap(at, 8 * k) || rd(at, l, 8 * k)) return -1;
    c = e + id * 0x468ull + 0x45A8;
    if (!heap(c, 0x468) || rd(e + id * 0x468ull + 0x4A08, &live, 1) || live != 1 || rd(c, &now, 8) || !(now > 0 && now < 1e8)) return -1;
    for (uint32_t i = 0; i < k; i++) {
        uint32_t kind, state; uint64_t own;
        if (heap(l[i], 0x380) && !rd(l[i] + 0x78, &own, 8) && own == st && !rd(l[i] + 0x54, &state, 4) && state > 1 && state < 6 && !rd(l[i] + 0x80, &t, 8) && t <= now) old[no++] = l[i];
        if (!heap(l[i], 0x380) || rd(l[i] + 0x78, &own, 8) || own != st || rd(l[i] + 0x90, &kind, 4) || (kind & SONG_KIND) != 1 || rd(l[i] + 0x54, &state, 4) || rd(l[i] + 0x80, &t, 8)) continue;
        if ((state == 1 || state == 4) && t > now && t < next) {
            uint32_t marks, m1[2]; uint64_t at1; next = t; real = !rd(l[i] + 0xBC, &marks, 4) && marks && marks < 100;
            g_sat = t; g_sid = real && !rd(l[i] + 0xC0, &at1, 8) && !rd(at1, m1, 8) ? m1[1] : 0;
        }
    }
    if (next - now > 3600) return -1;
    if (!go) return 0;
    g_songst = st; t = next - lead; if (t <= now) return real ? 1 : 2; /* it is about to start anyway */
    if (wr(c, &t, 8) < 0) return -1;
    for (unsigned i = 0; i < no; i++) { uint8_t one = 1; wr(old[i] + SONG_STOP, &one, 1); }
    return real ? 0 : 2;
}
static int station(void) { /* its number on the wheel, -1 when the radio is off */
    uint64_t m, st, l[24]; uint8_t on; if (rd(g_base + A_RADIO, &m, 8) || !heap(m, 0x1010) || rd(m + 0x1008, &on, 1) || on != 1 || rd(m + 0xF68, &st, 8) || !st || rd(m + 0x40, l, sizeof l)) return -1;
    for (int i = 0; i < 24; i++) if (l[i] == st) return i;
    return -1;
}
/* A song by its number, on whatever station is being heard. The station's own record (+0x368 of the station) names lists of songs, and
 * the game draws the next song from them. For the few seconds until the game has drawn, every place in those lists holds the wanted
 * song; then they are put back as they were. radio.h knows where the lists are and what belongs in them, and nothing is written unless
 * all of them are as known: that is also how lists left changed by a trainer that died are put right. */
static uint32_t song_ref(uint32_t id) { for (unsigned i = 0; i < sizeof SREF / sizeof *SREF; i++) if (SREF[i].id == id) return SREF[i].ref; return 0; }
static int is_ref(uint32_t r) { for (unsigned i = 0; i < sizeof SREF / sizeof *SREF; i++) if (SREF[i].ref == r) return 1; return 0; }
static int lists(int w, uint32_t ref) { /* ref 0: back as they were; -1 not the lists we know, or a write failed */
    uint64_t m, st, a; uint32_t h, v[128]; int some = 0, bad = 0;
    if (w < 0 || w >= 22 || rd(g_base + A_RADIO, &m, 8) || !heap(m, 0x1010) || rd(m + 0x40 + 8 * (uint64_t)w, &st, 8) || !heap(st, 0x400) || rd(st + 0x368, &a, 8) || !heap(a, 0x40) || rd(a + 8, &h, 4) || h != STN[w].hash) return -1;
    a -= STN[w].off;
    for (int go = 0; go < 2; go++) for (unsigned i = 0; i < sizeof LST / sizeof *LST; i++) {
        uint32_t n = LST[i].n; uint64_t e = a + LST[i].off; if (LST[i].st != w) continue;
        if (n >= 128 || !heap(e - 4, 4 * n + 4) || rd(e - 4, v, 4 * n + 4) || v[0] != n) return -1;
        for (uint32_t j = 0; j < n; j++) {
            uint32_t own = LREF[LST[i].at + j], want = ref ? ref : own; some = 1;
            if (!go && v[j + 1] != own && !is_ref(v[j + 1])) return -1;
            if (go && v[j + 1] != want && wr(e + 4 * j, &want, 4) < 0) bad = 1;
        }
    }
    return some && !bad ? 0 : -1;
}
static uint32_t g_want; static int g_wtry, g_wres, g_lst = -1; static uint64_t g_wst; static unsigned g_wt0, g_wt, g_lt; static double g_wat;
static int want_song(uint32_t id) {
    uint64_t m; uint32_t ref = song_ref(id); int w = station();
    g_want = 0; g_wres = 0; if (g_lst >= 0 && !lists(g_lst, 0)) g_lst = -1;
    if (!id || !ref || g_lst >= 0 || w < 0 || song(-1, 0, 0) < 0 || rd(g_base + A_RADIO, &m, 8) || rd(m + 0xF68, &g_wst, 8)) return -1;
    if (lists(w, ref)) { lists(w, 0); return -1; }
    g_lst = w; g_nextn = 0; g_wtry = 0; g_wat = 0; g_wt0 = g_wt = now_ms(); g_want = id; return 0;
}
static void want_step(void) {
    uint64_t m, st; unsigned t = now_ms(); int r;
    if (!g_want) { if (g_lst >= 0 && t - g_lt > 500) { g_lt = t; if (!lists(g_lst, 0)) g_lst = -1; } return; }
    if (t - g_wt0 > 30000 || g_wtry > 30 || rd(g_base + A_RADIO, &m, 8) || !heap(m, 0x1010) || rd(m + 0xF68, &st, 8) || st != g_wst) { g_want = 0; g_wres = -1; return; }
    if (song(-1, 0, 0) || (g_sat == g_wat && t - g_wt < 3000)) return;
    if (g_sid == g_want) { if (g_lst >= 0 && !lists(g_lst, 0)) g_lst = -1; r = song(-1, 2., 1); if (r == 0 || r == 1) { g_want = 0; g_wres = 1; } return; }
    g_wat = g_sat; g_wt = t; if (song(-1, .02, 1) >= 0) g_wtry++;
}
static void lists_once(void) { /* right after the start: lists left changed by a trainer that died */
    static uint64_t done; if (done == g_base || g_want || g_lst >= 0) return;
    done = g_base; for (int w = 0; w < 22; w++) lists(w, 0);
}
static int next_song(void) { g_want = 0; int r = song(-1, 2., 1); g_nextn = r == 2 ? 30 : 0; g_nextt = now_ms(); return r < 0 ? -1 : 0; }
static void next_step(void) { /* news has started by now: on to what comes after it, on the same station only */
    uint64_t m, st; uint32_t wait = g_nextn == 30 ? 2500 : 500;
    if (!g_nextn || now_ms() - g_nextt < wait) return;
    g_nextt = now_ms(); g_nextn--;
    if (rd(g_base + A_RADIO, &m, 8) || !heap(m, 0x1010) || rd(m + 0xF68, &st, 8) || st != g_songst) { g_nextn = 0; return; }
    int r = song(-1, 2., 1); if (r == 0 || r == 1) g_nextn = 0; else if (r == 2) g_nextt += 2000;
}
/* Trackers. A car's fitted items are component 0x1E: +0x300 room, +0x304 how many, +0x308 pointers to definitions that all cars share
 * (+0x1C the item's name), and one byte for each at +0x280 (count +0x27C), 0 for an item with nothing to draw. The game looks for the
 * item in the "tracker" slot by going through this list (letilav0/VISE docs/re-deep, MIT). 90 of 291 cars around had one, 21 of them
 * the advanced kind; nothing else in the record told those cars from the others. The entry is given the item next to it, which the car
 * has already, so the list keeps its length and order. */
#define VT_MODS 0xA2E4398ull
#define VT_MODITEM 0xA071E60ull
#define MODS_MAX 512
static const uint32_t TRK[5] = {0x8BC8BE8Du, 0x3A402C7Eu, 0xBCD8A25Fu, 0x2147F71Cu, 0x6CFDDD3Eu}; /* basic, integrated, advanced, no name known, military */
static int on_track, g_trk = -1, g_trkoff; static uint64_t g_trkcar, g_trkat; static unsigned g_trkt;
static int trk_kind(uint64_t it) { /* 1 to 5, 0 another item, -1 not an item */
    uint32_t h[8]; uint64_t v;
    if (!heap(it, 0x20) || rd(it, h, 0x20)) return -1;
    memcpy(&v, h, 8); if (v != g_base + VT_MODITEM) return -1;
    for (int i = 0; i < 5; i++) if (h[7] == TRK[i]) return i + 1;
    return 0;
}
/* What a car can do by its items: 160 bits at +0x260, always all the items' own bits (+0x58 of the definition) together: so in 90 of 90
 * cars, but for one whose list had been changed here. Nitro is bits 18 and 54, a tracker 114. Written again after the list changes. */
static int traits(uint64_t c, const uint64_t *l, uint32_t n) {
    uint32_t all[5] = {0}, one[5], now[5];
    for (uint32_t i = 0; i < n; i++) { if (trk_kind(l[i]) < 0 || !heap(l[i], 0x70) || rd(l[i] + 0x58, one, 20)) return -1; for (int j = 0; j < 5; j++) all[j] |= one[j]; }
    if (rd(c + 0x260, now, 20)) return -1;
    for (int j = 0; j < 5; j++) if (now[j] != all[j] && wr(c + 0x260 + 4 * (uint64_t)j, &all[j], 4) < 0) return -1; /* wr() takes 8 bytes at most */
    return 0;
}
static void track(int take) { /* the car the player is in: g_trk its tracker (0 none, -1 no car), g_trkoff the one taken off it */
    static uint64_t l[MODS_MAX]; static uint8_t b[MODS_MAX];
    uint64_t car = 0, c, at, draw; uint32_t k[2], m; int done = 0;
    if (player() || rd(g_base + CAR_PTR, &car, 8) || !car || !(c = vcomp(car, 0x1E, VT_MODS, 0x310)) || rd(c + 0x300, k, 8) || rd(c + 0x308, &at, 8)
        || !k[1] || k[1] > k[0] || k[1] > MODS_MAX || !heap(at, 8 * k[1])) { g_trk = -1; g_trkcar = 0; g_trkoff = 0; return; }
    if (car != g_trkcar) g_trkoff = 0;
    if (car == g_trkcar && at == g_trkat && now_ms() - g_trkt < 2000 && !(take && g_trk > 0)) return;
    g_trkcar = car; g_trkat = at; g_trkt = now_ms(); g_trk = 0;
    if (rd(at, l, 8 * k[1])) { g_trk = -1; return; }
    for (uint32_t i = 0; i < k[1]; i++) {
        int kind = trk_kind(l[i]); if (kind <= 0) continue;
        g_trk = kind;
        if (!take || rd(c + 0x27C, &m, 4) || m != k[1] || rd(c + 0x280, &draw, 8) || !heap(draw, m) || rd(draw, b, m) || b[i]) continue;
        uint64_t in = i + 1 < k[1] && !b[i + 1] && !trk_kind(l[i + 1]) ? l[i + 1] : i && !b[i - 1] && !trk_kind(l[i - 1]) ? l[i - 1] : 0, now;
        if (!in || rd(at + 8 * i, &now, 8) || now != l[i] || wr(at + 8 * i, &in, 8) < 0 || rd(at + 8 * i, &now, 8) || now != in) continue;
        l[i] = in; g_trkoff = kind; g_trk = 0; done = 1;
    }
    if (done) traits(c, l, k[1]);
}
/* Fitting nitro. The game's own "override capacity" and "set level" write 1.0 to +0xA8 and +0xA4 of the engine (letilav0/VISE
 * docs/re-deep, MIT); with only those, or with the item but not its bits (traits()), the bar was full but the button did nothing. The shop fits an item, NITROUS_BOOST_BASIC (Kerosene,
 * MIT), so the car's list gets that one too, in the place of an item whose definition is empty: Security 7, Security 5 or Factory
 * Wheel Layout 15 (names from Kerosene's data). The list is not made longer, as the bytes that go with it have no room.
 * Definitions are found by name through the game's catalogue: +0x14 how many, +0x18 their low addresses, in the order of the names. */
#define VA_PARTS 0xCB80940ull
#define VT_PARTS 0xA078970ull
#define NITRO_ITEM 0x587B20F4u
static uint64_t part_def(uint32_t name) {
    uint64_t c, v, at, d; uint32_t n, lo = 0, hi, p, h;
    if (rd(g_base + VA_PARTS, &c, 8) || !heap(c, 0x20) || rd(c, &v, 8) || v != g_base + VT_PARTS || rd(c + 0x14, &n, 4) || rd(c + 0x18, &at, 8) || !n || n > 200000 || !heap(at, 4ull * n)) return 0;
    for (hi = n; lo < hi;) {
        uint32_t m = (lo + hi) / 2;
        if (rd(at + 4ull * m, &p, 4) || rd((at & ~0xFFFFFFFFull) + p + 0x1C, &h, 4)) return 0;
        if (h < name) lo = m + 1; else hi = m;
    }
    if (lo >= n || rd(at + 4ull * lo, &p, 4)) return 0;
    d = (at & ~0xFFFFFFFFull) + p;
    return !heap(d, 0x20) || rd(d, &v, 8) || v != g_base + VT_MODITEM || rd(d + 0x1C, &h, 4) || h != name ? 0 : d;
}
static const uint32_t SPARE[3] = {0x232BE68Au, 0xB2BFA7A8u, 0x785D7AF9u};
static uint64_t g_fitcar, g_fitpart; /* the part the nitro took the place of, and in which car */
static int nitro_item(uint64_t car, int put) { /* 1 it is in the car's list and counted, 0 not, -1 no list to read */
    static uint64_t l[MODS_MAX], def; static uint8_t b[MODS_MAX]; static int pid; uint64_t c, at, draw, now; uint32_t k[2], m;
    if (pid != g_pid || !def) { def = part_def(NITRO_ITEM); pid = g_pid; }
    if (!def || !(c = vcomp(car, 0x1E, VT_MODS, 0x310)) || rd(c + 0x300, k, 8) || rd(c + 0x308, &at, 8) || !k[1] || k[1] > k[0] || k[1] > MODS_MAX || !heap(at, 8 * k[1]) || rd(at, l, 8 * k[1])) return -1;
    for (uint32_t i = 0; i < k[1]; i++) if (l[i] == def) {
        uint32_t w[5], h[5]; if (rd(def + 0x58, w, 20) || rd(c + 0x260, h, 20)) return -1;
        for (int j = 0; j < 5; j++) if (w[j] & ~h[j]) return !put ? 0 : traits(c, l, k[1]) ? -1 : 1;
        return 1;
    }
    if (!put) return 0;
    if (rd(c + 0x27C, &m, 4) || m != k[1] || rd(c + 0x280, &draw, 8) || !heap(draw, m) || rd(draw, b, m)) return -1;
    for (int s = 0; s < 3; s++) {
        uint64_t old = part_def(SPARE[s]);
        for (uint32_t i = 0; old && i < k[1]; i++) if (l[i] == old && !b[i]) {
            if (rd(at + 8 * i, &now, 8) || now != old || wr(at + 8 * i, &def, 8) < 0 || rd(at + 8 * i, &now, 8) || now != def) return -1;
            g_fitcar = car; g_fitpart = old; l[i] = def; return traits(c, l, k[1]) ? -1 : 1;
        }
    }
    return -1;
}
/* Up to 16 names in the record itself at +0x368 (count +0x35C); the shop adds the nitro's. Not what makes it fire. */
static int nitro_layer(uint64_t car, int put) { /* 1 it is in the names, 0 not, -1 no such list */
    uint64_t c, at; uint32_t k[2], l[16], name = NITRO_ITEM, n;
    if (!(c = vcomp(car, 0x1E, VT_MODS, 0x3A8)) || rd(c + 0x358, k, 8) || rd(c + 0x360, &at, 8) || rd(c + 0x368, l, sizeof l) || k[0] != 16 || !k[1] || k[1] > 16 || at != c + 0x368) return -1;
    for (uint32_t i = 0; i < k[1]; i++) if (l[i] == name) return 1;
    if (k[1] == 16) return -1;
    if (!put) return 0;
    n = k[1] + 1;
    return wr(c + 0x368 + 4 * (uint64_t)k[1], &name, 4) < 0 || wr(c + 0x35C, &n, 4) < 0 ? -1 : 1;
}
/* The engine's settings (0x12 +0x108, shared by all cars with that engine): +0x58 tank, +0x5C seconds it burns, +0x60 seconds to fill. All
 * three are 0 without nitro, and the shop gives the car a copy of its own with 1, 3 and 30. With 0 seconds the button does nothing: the game
 * works out 1/0 for the burn (0x0C +0xA0, name 06FEB9D9, +0x0C). Written where they are; other cars with that engine can come with nitro. */
#define VT_MOTOR 0xA1DEC20ull
static int nitro_tune(uint64_t car, uint64_t eng, int put) { /* 1 it can burn, 0 it can not, -1 no settings to read */
    static const float WANT[3] = {1.f, 3.f, 30.f}; uint64_t at, v, m, q; float f[3], r; uint32_t n[2], name;
    if (rd(eng + 0x108, &at, 8) || !heap(at, 0x160) || rd(at, &v, 8) || v != g_base + VT_TUNE || rd(at + 0x58, f, sizeof f)) return -1;
    for (int i = 0; i < 3; i++) if (!(f[i] >= 0.f && f[i] <= 1000.f)) return -1;
    for (int i = 0; i < 3; i++) if (f[i] <= 0.f) {
        if (!put) return 0;
        if (wr(at + 0x58 + 4 * (uint64_t)i, &WANT[i], 4) < 0) return -1;
        f[i] = WANT[i];
    }
    if (!(m = vcomp(car, 0x0C, VT_MOTOR, 0xB0)) || rd(m + 0x98, n, 8) || rd(m + 0xA0, &q, 8)) return -1;
    if (!n[1] || n[1] > n[0] || !heap(q, 0x18) || rd(q, &name, 4) || name != 0x06FEB9D9u || rd(q + 0x0C, &r, 4) || r <= 100.f) return 1; /* not worked out yet, or right */
    if (!put) return 0;
    r = 1.f / f[1];
    return wr(q + 0x0C, &r, 4) < 0 ? -1 : 1;
}
static int nitro_fit(int put) { /* the car the player is in: 1 has nitro, 0 has not, -1 no car or not one that can */
    uint64_t car = 0, c; float v[2], one = 1.f; int it, ly, tn;
    if (player() || rd(g_base + CAR_PTR, &car, 8) || !car || !(c = vcomp(car, 0x12, VT_ENGINE, 0x110)) || rd(c + 0xA4, v, 8) || !(v[0] >= 0.f && v[0] <= 100.f && v[1] >= 0.f && v[1] <= 100.f)) return -1;
    if ((ly = nitro_layer(car, 0)) < 0 || (tn = nitro_tune(car, c, 0)) < 0 || (it = nitro_item(car, put)) < 0) return -1;
    if (put && !tn && (tn = nitro_tune(car, c, 1)) < 0) return -1; /* before the tank: the game works the burn out when it sees one */
    if (put && !(v[1] > 0.f) && (wr(c + 0xA8, &one, 4) < 0 || wr(c + 0xA4, &one, 4) < 0 || rd(c + 0xA4, v, 8))) return -1;
    if (put && !ly && (ly = nitro_layer(car, 1)) < 0) return -1;
    return it && ly && tn && v[1] > 0.f;
}
/* Taking it out again, ours or the shop's. The part's place goes to the one it took (or to an empty part the car has not got), and when there is
 * none and the nitro is the last of the list, as the shop leaves it, the list gets one shorter. */
static int nitro_item_out(uint64_t car) { /* 0 out of the list, -1 not touched */
    static uint64_t l[MODS_MAX]; uint64_t c, at, def = part_def(NITRO_ITEM), sp = 0, now; uint32_t k[2], m, i, j, n;
    if (!def || !(c = vcomp(car, 0x1E, VT_MODS, 0x310)) || rd(c + 0x300, k, 8) || rd(c + 0x308, &at, 8) || rd(c + 0x27C, &m, 4) || !k[1] || k[1] > k[0] || k[1] > MODS_MAX || m != k[1] || !heap(at, 8 * k[1]) || rd(at, l, 8 * k[1])) return -1;
    for (i = 0; i < k[1] && l[i] != def; i++) ;
    if (i == k[1]) return traits(c, l, k[1]);
    for (int s = -1; s < 3 && !sp; s++) {
        uint64_t d = s >= 0 ? part_def(SPARE[s]) : g_fitcar == car ? g_fitpart : 0;
        for (j = 0; d && j < k[1] && l[j] != d; j++) ;
        if (d && j == k[1]) sp = d;
    }
    if (!sp && i != k[1] - 1) return -1;
    if (rd(at + 8 * (uint64_t)i, &now, 8) || now != def) return -1;
    n = k[1];
    if (sp) { if (wr(at + 8 * (uint64_t)i, &sp, 8) < 0 || rd(at + 8 * (uint64_t)i, &now, 8) || now != sp) return -1; l[i] = sp; }
    else { n--; if (wr(c + 0x27C, &n, 4) < 0 || wr(c + 0x304, &n, 4) < 0) return -1; }
    if (g_fitcar == car) g_fitcar = 0;
    return traits(c, l, n);
}
static int nitro_layer_out(uint64_t car) {
    uint64_t c, at; uint32_t k[2], l[16], i, n, z = 0;
    if (!(c = vcomp(car, 0x1E, VT_MODS, 0x3A8)) || rd(c + 0x358, k, 8) || rd(c + 0x360, &at, 8) || rd(c + 0x368, l, sizeof l) || k[0] != 16 || !k[1] || k[1] > 16 || at != c + 0x368) return -1;
    for (i = 0; i < k[1] && l[i] != NITRO_ITEM; i++) ;
    if (i == k[1]) return 0;
    for (n = k[1] - 1; i < n; i++) if (wr(c + 0x368 + 4 * (uint64_t)i, &l[i + 1], 4) < 0) return -1;
    return wr(c + 0x35C, &n, 4) < 0 || wr(c + 0x368 + 4 * (uint64_t)n, &z, 4) < 0 ? -1 : 0;
}
static int tune_used(uint64_t at, uint64_t car) { /* a car nitro was fitted to runs on these settings (or that can not be told). A full tank alone does not count: cars made while the settings are on get one */
    uint64_t pools, h[2], q[2], t; float cap;
    if (rd(g_base + VA_POOLS, &pools, 8) || rd(pools + 16 * 0x12, h, 16) || (uint32_t)h[1] < 0x110) return 1;
    for (uint32_t i = 0; i < VEHS; i++) {
        uint64_t e = h[0] + (uint64_t)i * (uint32_t)h[1];
        if (rd(e, q, 16)) return 1;
        if (q[0] != g_base + VT_ENGINE || !(q[1] & ~15ull) || (q[1] & ~15ull) == car) continue;
        if (rd(e + 0x108, &t, 8) || rd(e + 0xA8, &cap, 4)) return 1;
        if (t == at && cap > 0.f && nitro_layer(q[1] & ~15ull, 0)) return 1;
    }
    return 0;
}
static int nitro_out(void) { /* 0 the player's car has no nitro any more, -1 no car, nothing to take out, or it is burning */
    uint64_t car = 0, c, at, v; float z = 0.f, cap; uint32_t b;
    if (player() || rd(g_base + CAR_PTR, &car, 8) || !car || !(c = vcomp(car, 0x12, VT_ENGINE, 0x110)) || rd(c + 0xA8, &cap, 4) || rd(c + 0xAC, &b, 4) || (b & 0xFF)) return -1;
    if (nitro_layer(car, 0) < 0 || nitro_tune(car, c, 0) < 0 || nitro_item_out(car) || nitro_layer_out(car)) return -1;
    if (wr(c + 0xA4, &z, 4) < 0 || wr(c + 0xA8, &z, 4) < 0) return -1;
    if (rd(c + 0x108, &at, 8) || !heap(at, 0x160) || rd(at, &v, 8) || v != g_base + VT_TUNE || tune_used(at, car)) return 0;
    for (int i = 0; i < 3; i++) if (wr(at + 0x58 + 4 * (uint64_t)i, &z, 4) < 0) return -1;
    return 0;
}
static int nitro_size(const char *c) { /* 2/1, 5/1, 10/1: that size and on; .../0: off when it is the size in use */
    int x = atoi(c); const char *q = strchr(c, '/');
    if (!q || (x != 2 && x != 5 && x != 10)) return -1;
    if (q[1] == '1') { g_nitx = x; on_nitro = 1; g_nit = -1.f; } else if (g_nitx == x) on_nitro = 0;
    return 0;
}
/* How dented the car is: +0x2A4 of the damage record, measured by the game every 30 s after a hit. Only a reading: written to 0 it
 * came back as it was, 0.4885, at the next hit, and the dents stayed on the picture. Where their shape is kept was not found. */
static float dent(void) { uint64_t r = car_row(); float v; return !r || rd(r + 0x2A4, &v, 4) || !(v >= 0.f && v <= 1.f) ? -1.f : v; }
static int look_bit(int n, int set) { uint8_t b = LOOK[n]; return bit(g_lookrec + 0x18 + b / 8, (uint8_t)(1u << (b % 8)), set); }
static void look_off(void) {
    if (g_look && g_lookrec && vcomp(g_lookcar, 9, VT_LOOK, 0x140) == g_lookrec) look_bit(g_look, 1);
    g_look = 0; g_lookrec = g_lookcar = 0;
}
static int look(int n) {
    uint64_t car = 0; look_off(); if (!n) return 0;
    if (n > 5 || player() || rd(g_base + CAR_PTR, &car, 8) || !(g_lookrec = vcomp(car, 9, VT_LOOK, 0x140))) return -1;
    g_lookcar = car; g_look = n; return look_bit(n, 0);
}
/* Criminal Profile ("temperament" inside the game): one score per character from -100 to +10 and a state, 3 = Irredeemable.
 * Manager at VA_TEMPER: +0x140 limits, +0x148 u32 groups, +0x150 the groups; a group is 16 control bytes and 16 slots of 0x170
 * (key, +0x14 character, +0x14C score, +0x150 state). Layout from ACDevkit/Kerosene research/temperament (MIT, lixiangwuxian and
 * Gamen0ut), found again on 01.003.001. Professional is above -11. */
#define VA_TEMPER 0xC282B30ull
#define VT_TEMPER 0xA270FC8ull
#define TP_SLOT 0x170u
static const uint32_t TP_KEY[2] = {0x257E5BACu, 0x2FE5AF54u}, TP_CHAR[2] = {0x072B3FF4u, 0xD058819Fu}; /* Jason, Lucia */
static int on_profile; static float g_score[2] = {999.f, 999.f}; static int32_t g_tstate[2] = {-1, -1}; static unsigned g_profiles;
static uint64_t temper_mgr(void) { uint64_t m, v; return rd(g_base + VA_TEMPER, &m, 8) || !heap(m, 0x198) || rd(m, &v, 8) || v != g_base + VT_TEMPER ? 0 : m; }
static uint64_t temper(int who) {
    uint64_t m, c, g; uint32_t n; float lim[2]; uint8_t h[16]; uint32_t k[6];
    if (!(m = temper_mgr())) return 0;
    if (rd(m + 0x140, &c, 8) || !heap(c, 0x28) || rd(c + 0x20, lim, 8) || lim[0] != -100.f || lim[1] != 10.f) return 0;
    if (rd(m + 0x148, &n, 4) || !n || n > 64 || rd(m + 0x150, &g, 8) || !heap(g, (uint64_t)n * (16 + 16 * TP_SLOT))) return 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t b = g + (uint64_t)i * (16 + 16 * TP_SLOT); if (rd(b, h, 16)) return 0;
        for (unsigned j = 0; j < 16; j++) {
            uint64_t s = b + 16 + (uint64_t)j * TP_SLOT;
            if ((h[j] & 0x80) || rd(s, k, sizeof k) || k[0] != TP_KEY[who] || k[5] != TP_CHAR[who]) continue;
            return s;
        }
    }
    return 0;
}
/* The five that can be chosen, for each of the two: Professional, Hardened, Violent, Psycho by the score, Irredeemable by state 3
 * (1 and 2 are a "cracked" Psycho). The switch keeps both where they were chosen; nothing chosen is Professional. */
static int g_pt[2];
static int pf_level(float v, int32_t st) { return st == 3 ? 4 : v > -11.f ? 0 : v > -41.f ? 1 : v > -71.f ? 2 : 3; }
static int profile(int want) { /* 0 only look, 1 both to what was chosen, 2 only Jason, 3 only Lucia */
    static const float BEST[5] = {10.f, -25.f, -55.f, -85.f, -85.f}; int r = 0, seen = 0;
    if (player()) return -1;
    for (int i = 0; i < 2; i++) {
        uint64_t s = temper(i); float v; int32_t st; g_score[i] = 999.f; g_tstate[i] = -1;
        if (!s || rd(s + 0x14C, &v, 4) || rd(s + 0x150, &st, 4) || !(v >= -100.f && v <= 10.f) || st < 0 || st > 3) { if (want == i + 2) r = -1; continue; }
        seen++;
        if (want == 1 || want == i + 2) {
            const int to = g_pt[i]; const int32_t state = to == 4 ? 3 : 0;
            if (st != state) { if (wr(s + 0x150, &state, 4)) r = -1; else { st = state; g_profiles++; } }
            if (to == 4 ? pf_level(v, 0) != 3 : to ? pf_level(v, 0) != to : v < BEST[0]) { if (wr(s + 0x14C, &BEST[to], 4)) r = -1; else { v = BEST[to]; g_profiles++; } }
        }
        g_score[i] = v; g_tstate[i] = st;
    }
    return seen ? r : -1;
}
/* Jason and Lucia's relationship: points from 0 to 100 and the grade they make, 0 to 3 (shown as 1/4 to 4/4), in the same manager.
 * The story sets the range that the points may have, and can lock them (BREAKDOWN). Fields from oakboat/gta6master and Kerosene
 * research/relationship (both MIT); on 01.003.001 they are at the same places, and the points are the word at +0x17C. */
#define RL_POINTS 0x17Cu
#define RL_HIGH 0x188u /* then the low end */
#define RL_LOCK 0x190u /* four bytes, the second one is the lock */
#define RL_GRADE 0x194u
static int rl_grade(int32_t p) { return p < 21 ? 0 : p < 61 ? 1 : p < 86 ? 2 : 3; }
typedef struct { int32_t points, grade, low, high, lock; } Rel;
static uint64_t rel_read(Rel *o) {
    uint64_t m = player() ? 0 : temper_mgr(); int32_t r[2]; uint8_t b[4]; const Rel none = {-1, -1, -1, -1, 0}; *o = none; if (!m) return 0;
    if (rd(m + RL_POINTS, &o->points, 4) || rd(m + RL_HIGH, r, 8) || rd(m + RL_LOCK, b, 4) || rd(m + RL_GRADE, &o->grade, 4)) { *o = none; return 0; }
    o->high = r[0]; o->low = r[1]; o->lock = b[1];
    if (o->points < 0 || o->points > 100 || o->grade < 0 || o->grade > 3 || o->low < 0 || o->high > 100 || o->low > o->high || b[1] > 1) { *o = none; return 0; }
    return m;
}
static int rel_set(int level) { /* 1 to 4; inside the story's range when that has points of this level */
    static const int32_t FROM[4] = {0, 21, 61, 86}, TO[4] = {20, 60, 85, 100}, BEST[4] = {10, 45, 75, 100};
    Rel r; uint64_t m = rel_read(&r); if (!m || level < 1 || level > 4 || r.lock) return -1;
    int32_t g = level - 1, p = BEST[g], lo = r.low > FROM[g] ? r.low : FROM[g], hi = r.high < TO[g] ? r.high : TO[g];
    if (lo <= hi) p = p < lo ? lo : p > hi ? hi : p;
    if (r.grade == g && rl_grade(r.points) == g) return 0;
    if (wr(m + RL_POINTS, &p, 4)) return -1;
    if (wr(m + RL_GRADE, &g, 4)) { wr(m + RL_POINTS, &r.points, 4); return -1; }
    return 0;
}
/* The level that is kept: 1 to 4, 0 the one the game has when this is switched on. A locked relationship is left alone, and so is a
 * level that the story does not allow now. */
static int on_relfix, g_relw;
static void rel_hold(void) {
    static const int32_t FROM[4] = {0, 21, 61, 86}, TO[4] = {20, 60, 85, 100}; Rel r;
    if (!rel_read(&r) || r.lock) return;
    if (g_relw < 1 || g_relw > 4) { g_relw = r.grade + 1; return; }
    if (r.grade != g_relw - 1 && r.low <= TO[g_relw - 1] && r.high >= FROM[g_relw - 1]) rel_set(g_relw);
}
/* Six stars ("until you die"): while they last the game sets points and stars back within two seconds. Fields of component 0x4A
 * that were 0 (flags 0x400) before the sixth star and held 3, 6, 6 and 0xC08 with it; they are put back to what they were. */
static int six(void) {
    static const struct { uint16_t off; uint32_t v[2]; } F[] = {{0xC7D0, {0, 0}}, {0xC7D8, {0, 0x400}}, {0x5F00, {0, 0}}, {WANTED, {0, 0}}};
    uint32_t w[2], q[2]; int r = 0; const uint32_t none = 0;
    if (player() || !g_p.wanted || rd(g_p.wanted + WANTED, w, 8) || w[1] > 6 || rd(g_p.wanted + 0xC7D0, q, 8) || q[1] > 6) return -1;
    if (!w[1] && !q[1]) return 0;
    if (wr(g_p.wanted + 0x5F54, &none, 4) < 0) r = -1;
    for (unsigned i = 0; i < sizeof F / sizeof *F; i++) if (wr(g_p.wanted + F[i].off, F[i].v, 8) < 0) r = -1;
    return r;
}
/* One star more or less: points and stars together, the points being the least that star needs (Kerosene research/wanted). */
static int star(int d) {
    static const uint32_t PT[6] = {0, 1, 400, 1000, 5000, 9500}; uint32_t w[2];
    if (player() || !g_p.wanted || rd(g_p.wanted + WANTED, w, 8) || w[1] > 6) return -1;
    int n = (int)w[1] + d; if (n < 0 || n > 5) return -1;
    w[0] = PT[n]; w[1] = (uint32_t)n; return wr(g_p.wanted + WANTED, w, 8);
}
/* The game's clock: VA_CLOCK = week day, day, month (from 0), year, hour, minute, second, ms; VA_MSMIN = ms for a game minute,
 * 5000 as shipped, with the speed factor (1.0f) right before it. These two are the only places outside the heap that are written. */
#define VA_CLOCK 0xDC08A20ull
#define VA_MSMIN 0xAF0C4C0ull
#define STOPPED 2000000000u
static int on_freeze; static int32_t g_clock[8];
#define VA_TCNOW 0xD6B7E24ull /* the picture effect a script has put on: its number in the list, -1 for none; +4 its strength */
#define VA_TCLIST 0xD6B2BC0ull /* the picture effects: pointers, how many */
#define VA_TCVALS 0xD6B4FE0ull /* the 1411 picture settings as they are now */
#define VA_SEASON 0xD6B2B08ull /* season the weather is chosen by, 0 to 3; the story keeps it at one. -8: how many seasons there are (4) */
static int clock_ok(void) {
    int32_t c[8]; if (!g_base || rd(g_base + VA_CLOCK, c, sizeof c)) return 0;
    if (c[0] < 0 || c[0] > 6 || c[1] < 1 || c[1] > 31 || c[2] < 0 || c[2] > 11 || c[3] < 1970 || c[3] > 2499 || c[4] < 0 || c[4] > 23 || c[5] < 0 || c[5] > 59 || c[6] < 0 || c[6] > 59 || c[7] < 0 || c[7] > 999) return 0;
    memcpy(g_clock, c, sizeof c); return 1;
}
static int wr_clock(uint64_t va, const void *v, size_t n) {
    uint8_t line[64], back[8]; uint64_t a = g_base + va;
    if (n > 8 || !((va >= VA_CLOCK + 16 && va + n <= VA_CLOCK + 32) || ((va == VA_MSMIN || va == VA_SEASON || va == VA_TCNOW || va == VA_TCNOW + 4) && n == 4)) || player() || !same_player() || !clock_ok()) return -1;
    for (int i = 0; i < 4; i++) {
        if (rd(a & ~63ull, line, 64)) { g_rc = 101; break; }
        if ((g_rc = ptwalk_write_checked((uint32_t)g_pid, a, v, n, line)) != 9) break;
    }
    if (g_rc) { g_fail++; return -1; }
    g_writes++; return rd(a, back, n) || memcmp(back, v, n) ? 1 : 0;
}
static int set_hour(int h) {
    const int32_t hm[2] = {h, 0}, sm[2] = {0, 0}; if (h < 0 || h > 23) return -1;
    int r = wr_clock(VA_CLOCK + 16, hm, 8); return r < 0 || wr_clock(VA_CLOCK + 24, sm, 8) < 0 ? -1 : 0;
}
static int freeze(int on) {
    uint32_t v, sp, want = on ? STOPPED : 5000u;
    if (!g_base || rd(g_base + VA_MSMIN, &v, 4) || rd(g_base + VA_MSMIN - 4, &sp, 4) || sp != 0x3F800000u || !(v == STOPPED || (v >= 100 && v <= 3600000))) return -1;
    if (on ? v == want : v != STOPPED) return 0;
    return wr_clock(VA_MSMIN, &want, 4);
}
/* Weather that changes: the season follows the month of the game's calendar. What the story had there is kept for switching off. */
static int on_season, g_season = -1, g_season0 = -1, g_season1 = -1; /* now, the story's, the one written here */
static int season(int on) {
    uint32_t v; uint16_t n; int want; if (!g_base || !clock_ok() || rd(g_base + VA_SEASON, &v, 4) || rd(g_base + VA_SEASON - 8, &n, 2) || n != 4 || v > 3) return -1;
    g_season = (int)v; want = on ? (g_clock[2] + 1) % 12 / 3 : g_season1 == (int)v ? g_season0 : -1;
    if (want < 0 || want == (int)v) return 0; if (on && (int)v != g_season1) g_season0 = (int)v;
    uint32_t w = (uint32_t)want; int r = wr_clock(VA_SEASON, &w, 4); if (!r) g_season = g_season1 = want; return r;
}
/* Picture: no dark corners, no blur of the distance, no lens flares. The game can lay one of its 4592 effects over the picture (a list of
 * setting number, value, 0); one that nothing uses is refilled with the settings wanted here and put on, as a script would do it. An effect
 * the game itself puts on is left alone. Effect: +0x00 how many settings, +0x04 room, +0x08 the settings, 12 bytes each. */
enum { P_DOF = 2, P_FLARE = 4 };
static const struct { int bit; uint32_t id; float v; } PIC[] = {{P_DOF, 672, 1000.f}, {P_DOF, 673, 1.f}, {P_FLARE, 833, 0.f}};
static const uint32_t PIC_OLD[6] = {653, 705, 706, 704, 746, 799}; /* the settings of the effect that is refilled */
static const float PIC_OLDV[6] = {0.15f, 1.f, 1.f, 1.f, 0.f, -0.5f}; /* and what the game has there */
#define PIC_NAME 0x674E2848u /* its name, at +0x38: the only sure sign when an earlier trainer went away and left it filled */
#define PIC_LEFT 0x100 /* g_pic: filled, by somebody else */
static int on_pic, g_pic, g_picn = -1; static uint64_t g_pico, g_picl; static uint8_t g_pic0[72];
static float pic_now(uint32_t id) { float v = -1.f; return g_base && !rd(g_base + VA_TCVALS + id * 4ull, &v, 4) ? v : -1.f; }
static int pic_find(void) {
    static uint64_t l[8192]; uint64_t a, o[2]; uint16_t n; uint32_t e[18], name; g_picn = -1;
    if (!g_base || rd(g_base + VA_TCLIST, &a, 8) || rd(g_base + VA_TCLIST + 8, &n, 2) || n < 100 || n > 8192 || !heap(a, n * 8ull) || rd(a, l, n * 8ull)) return -1;
    for (int i = 0; i < n; i++) {
        if (!heap(l[i], 0x60) || rd(l[i], o, 16) || (o[0] >> 32) != 6 || !heap(o[1], 72) || rd(l[i] + 0x38, &name, 4) || name != PIC_NAME || rd(o[1], e, 72)) continue;
        int k = 0; while (k < 6 && e[k * 3] == PIC_OLD[k]) k++;
        g_picn = i; g_pico = l[i]; g_picl = o[1]; g_pic = k == 6 && (uint32_t)o[0] == 6 ? 0 : PIC_LEFT;
        if (g_pic) { memset(e, 0, sizeof e); for (k = 0; k < 6; k++) { e[k * 3] = PIC_OLD[k]; memcpy(&e[k * 3 + 1], &PIC_OLDV[k], 4); } }
        memcpy(g_pic0, e, 72); return 0;
    }
    return -1;
}
/* The game writes next to the slot all the time, so one write can be refused: try for a while, and believe only what is read back. */
static int pic_slot(int32_t v) {
    const float one = 1.f; float f; int32_t b;
    for (int i = 0; i < 10; i++) {
        if (i) usleep(2000);
        if (v >= 0 && (rd(g_base + VA_TCNOW + 4, &f, 4) || memcmp(&f, &one, 4)) && wr_clock(VA_TCNOW + 4, &one, 4)) continue;
        if (!rd(g_base + VA_TCNOW, &b, 4) && b == v) return 0;
        wr_clock(VA_TCNOW, &v, 4); if (!rd(g_base + VA_TCNOW, &b, 4) && b == v) return 0;
    }
    return -1;
}
static int pic_set(int want) { /* which of them are wanted; 0 takes the effect off and gives it its own settings back */
    static uint64_t base; int32_t now; uint8_t w[72]; uint32_t n = 0; int r = 0;
    if (player() || !clock_ok()) return -1; if (base != g_base) { base = g_base; g_picn = -1; g_pic = 0; }
    if (g_picn < 0 && pic_find()) return want ? -1 : 0; if (!want && !g_pic) return 0;
    if (rd(g_base + VA_TCNOW, &now, 4) || now < -1 || now > 8192) return -1;
    if (want == g_pic) { if (now == -1 || now == g_picn) pic_slot(g_picn); return 0; } /* an effect of the game's own is left alone; asked again soon */
    if (now == g_picn) { if (pic_slot(-1)) return -1; usleep(60000); now = -1; }
    memcpy(w, g_pic0, 72); if (want) { memset(w, 0, 72); for (size_t i = 0; i < sizeof PIC / sizeof PIC[0]; i++) if (want & PIC[i].bit) { memcpy(w + n * 12, &PIC[i].id, 4); memcpy(w + n * 12 + 4, &PIC[i].v, 4); n++; } }
    else n = 6;
    g_pic = PIC_LEFT; /* until all of it is in; what is already right is not written again, so trying once more gets further each time */
    for (int i = 0; i <= 72; i += 8) {
        uint64_t a = i < 72 ? g_picl + (unsigned)i : g_pico; const void *p = i < 72 ? (const void *)(w + i) : (const void *)&n; size_t z = i < 72 ? 8 : 4; uint8_t b[8];
        if (!rd(a, b, z) && !memcmp(b, p, z)) continue; if (wr(a, p, z)) r = -1;
    }
    if (r) return -1;
    g_pic = want; if (want && now == -1) pic_slot(g_picn);
    return 0;
}
/* The game lays effects of its own over the one above, by place, speed and mission: some 170 of them darken the corners (setting 746),
 * 26 blur the distance and 109 bring the flares back. So the same settings are changed in all of them, where they are kept, and put back
 * when switched off. 747 and 748 are the size of the bright part: never touch them, with 0 only a small oval in the middle is left. */
enum { P_VIG = 1 };
static const struct { int bit; uint32_t id; float v; } FXT[] = {{P_VIG, 746, 0.f}, {P_DOF, 672, 1000.f}, {P_DOF, 673, 1.f}, {P_FLARE, 833, 0.f}};
typedef struct { uint64_t a; float v; uint32_t k; } FxRow; /* where, what the game has there, which of FXT */
static FxRow g_fxr[1024]; static int g_nfx, g_fxon, on_vig;
/* What was there is also kept in a file, for a trainer started later in the same run of the game: if this one could not clean up,
 * the next one finds only its own values. */
#define VIG_FILE "/data/gta6-trainer-vig.bin"
typedef struct { uint32_t magic, pid; uint64_t base, n; } VigHead;
static void fx_save(void) {
    VigHead h = {0x32474956, (uint32_t)g_pid, g_base, (uint64_t)g_nfx}; int fd = open(VIG_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) return;
    size_t z = (size_t)g_nfx * sizeof g_fxr[0]; int bad = write(fd, &h, sizeof h) != (ssize_t)sizeof h || write(fd, g_fxr, z) != (ssize_t)z; close(fd); if (bad) unlink(VIG_FILE);
}
static int fx_same(float a, float b) { return !memcmp(&a, &b, 4); }
static void fx_load(void) {
    VigHead h; int fd = open(VIG_FILE, O_RDONLY), n = 0; g_nfx = 0; g_fxon = 0; if (fd < 0) return;
    if (read(fd, &h, sizeof h) == (ssize_t)sizeof h && h.magic == 0x32474956 && h.pid == (uint32_t)g_pid && h.base == g_base && h.n <= 1024 && read(fd, g_fxr, h.n * sizeof g_fxr[0]) == (ssize_t)(h.n * sizeof g_fxr[0])) n = (int)h.n;
    close(fd);
    for (int i = 0; i < n; i++) { /* only the ones that still are that setting, with the game's value or ours */
        FxRow q = g_fxr[i]; uint32_t w[2]; float v; if (q.k > 3 || q.a < 4 || !heap(q.a - 4, 8) || rd(q.a - 4, w, 8) || w[0] != FXT[q.k].id || !(q.v > -1e6f && q.v < 1e6f)) continue;
        memcpy(&v, &w[1], 4); if (fx_same(v, q.v) || fx_same(v, FXT[q.k].v)) g_fxr[g_nfx++] = q;
    }
    if (g_nfx) g_fxon = -1; /* some of them may be in */
}
static int fx_find(void) {
    static uint64_t l[8192]; static uint32_t e[512 * 3]; uint64_t a, o[2]; uint16_t n; g_nfx = 0; if (g_picn < 0) pic_find(); /* the one that is refilled above is not touched here */
    if (rd(g_base + VA_TCLIST, &a, 8) || rd(g_base + VA_TCLIST + 8, &n, 2) || n < 100 || n > 8192 || !heap(a, n * 8ull) || rd(a, l, n * 8ull)) return -1;
    for (int i = 0; i < n; i++) {
        if (i == g_picn || !heap(l[i], 0x60) || rd(l[i], o, 16)) continue;
        uint32_t c = (uint32_t)o[0]; if (!c || c > 512 || !heap(o[1], c * 12) || rd(o[1], e, c * 12)) continue;
        for (uint32_t k = 0; k < c; k++) for (uint32_t t = 0; t < 4 && g_nfx < 1024; t++) {
            float v; memcpy(&v, &e[k * 3 + 1], 4); if (e[k * 3] != FXT[t].id || fx_same(v, FXT[t].v) || !(v > -1e6f && v < 1e6f)) continue;
            g_fxr[g_nfx++] = (FxRow){o[1] + k * 12 + 4, v, t};
        }
    }
    return g_nfx ? 0 : -1;
}
static int fx_set(int want) { /* the bits that are wanted; the others get the game's value back. -1 not possible now, 1 some were refused: call again */
    static uint64_t base; static int again; int r = 0;
    if (player()) return -1; if (base != g_base) { base = g_base; again = 0; fx_load(); }
    if (want == g_fxon && !again) return 0;
    if (want && g_fxon == 0) { if (fx_find()) return -1; fx_save(); }
    for (int i = 0; i < g_nfx; i++) {
        float v, ours = FXT[g_fxr[i].k].v, to = want & FXT[g_fxr[i].k].bit ? ours : g_fxr[i].v;
        if (rd(g_fxr[i].a, &v, 4)) { r = 1; continue; }
        if (fx_same(v, to) || (!fx_same(v, ours) && !fx_same(v, g_fxr[i].v))) continue;
        if (wr(g_fxr[i].a, &to, 4)) r = 1;
    }
    again = r != 0; g_fxon = want || r ? (want ? want : -1) : 0; if (!g_fxon) { g_nfx = 0; unlink(VIG_FILE); }
    return r;
}
static int fx_want(int pic) { return (on_vig ? P_VIG : 0) | pic; }
static int vig_sw(int on) { int was = on_vig; on_vig = on; if (fx_set(fx_want(on_pic)) >= 0) return 0; on_vig = was; return -1; } /* a row that is refused is tried again from the loop */
/* the trainer goes away: give the picture back, with more than one try */
static void pic_end(void) {
    for (int i = 0; i < 40 && pic_set(0); i++) usleep(5000);
    for (int i = 0; i < 40 && fx_set(0); i++) usleep(5000);
    on_pic = on_vig = 0;
}
static int pic_sw(int bit, int on) { int w = on ? on_pic | bit : on_pic & ~bit, r = pic_set(w); if (!r) { on_pic = w; fx_set(fx_want(w)); } return r; }
/* The pursuit that outlives the stars ("heat"): records in the heap, no fixed way to them, so the heap is read through once, a part
 * a tick. +0x00 a count and 1, +0xC0 two counts, +0xD0 the level (six known hashes, 0 = over), +0xD4 always HEAT_NEXT. Setting the
 * level to 0 ends it: ACDevkit/Kerosene research/heat (MIT). */
#define HEAT_NEXT 0x6B1418B5u
#define VT_ITEM 0xA2EF990ull
#define WAL_MAX 20000
/* The pocket money is an inventory item of 0x48 bytes: +0x08 the items in it, +0x10 u16 how many, +0x18 s64 amount, +0x20 1 << 63,
 * +0x28 its own id, +0x30 the item it is in, +0x40 its kind. Each character has their own: character (kind = the high half of
 * inventory +0x08) > BAG > BOX > money. With no money the item does not exist; the game makes it when some is earned. */
#define IT_BAG 0xC83AE766u
#define IT_BOX 0x58DD14DAu
#define PART (1u << 20)
static const uint32_t HEAT[6] = {0xDCE6E966u, 0xB846A9F9u, 0x79899614u, 0x622EEB4Eu, 0x5D81EFFBu, 0x9326A70Cu};
static const uint64_t SPAN[4][2] = {{0x1030000000ull, 0x1048000000ull}, {0x1170000000ull, 0x1190000000ull}, {0x1000000000ull, 0x1030000000ull}, {0x1048000000ull, 0x1170000000ull}};
static int g_scan = -1, g_scan_heat, g_heat, on_money, g_fill; static uint64_t g_scan_at, g_wal, g_walid; static int64_t g_keep = -1; static unsigned g_walfix;
static uint64_t g_box, g_walped; static int g_empty;
static int item(uint64_t a, uint64_t *q) { return !heap(a, 0x48) || rd(a, q, 0x48) || q[4] != 1ull << 63 ? -1 : 0; }
static uint64_t item_in(const uint64_t *q, uint32_t kind) { /* the item of that kind in q; kind 0: the first one */
    uint64_t c[64], x[9]; uint32_t n = (uint32_t)q[2] & 0xFFFF; if (!n || n > 64 || !heap(q[1], 8ull * n) || rd(q[1], c, 8ull * n)) return 0;
    for (uint32_t i = 0; i < n; i++) if (!item(c[i], x) && (!kind || (uint32_t)x[8] == kind)) return c[i];
    return 0;
}
static uint64_t box_of(void) { /* the money box of the character being played */
    uint64_t c, inv, v, s[16], q[9]; uint32_t key;
    if (!(c = component(g_p.ped, g_p.id, K_INV, VT_INVC, 0x20)) || rd(c + 0x18, &inv, 8) || !heap(inv, 0x450) || rd(inv, &v, 8) || v != g_base + VT_INV || rd(inv + 0xC, &key, 4) || !key || rd(inv + 0x80, s, sizeof s)) return 0;
    for (int i = 0; i < 16; i++) {
        uint64_t a = s[i]; if (!heap(a, 0x48)) continue;
        for (int k = 0; k < 6 && !item(a, q); k++, a = q[6]) if ((uint32_t)q[8] == key) {
            uint64_t b = item_in(q, IT_BAG), x; return b && !item(b, q) && (x = item_in(q, IT_BOX)) ? x : 0;
        }
    }
    return 0;
}
/* 0 and the amount, or -1; g_empty = the box is there with nothing in it */
static int wallet(int64_t *n) {
    static unsigned last; uint64_t q[9]; unsigned t = now_ms();
    if (g_walped != g_p.ped) { g_wal = 0; g_keep = -1; last = 0; g_empty = 0; g_walped = g_p.ped; }
    if (g_wal && (item(g_wal, q) || q[0] != g_base + VT_ITEM || q[6] != g_box || q[3] > 2000000000ull)) { g_wal = 0; last = 0; }
    if (!g_wal) {
        if (last && t - last < 500) return -1; last = t ? t : 1; g_empty = 0;
        if (!(g_box = box_of()) || item(g_box, q)) return -1;
        if (!((uint32_t)q[2] & 0xFFFF)) { g_empty = 1; return -1; }
        if (!(g_wal = item_in(q, 0)) || item(g_wal, q) || q[0] != g_base + VT_ITEM || q[6] != g_box || q[3] > 2000000000ull) { g_wal = 0; return -1; }
    }
    if (q[5] != g_walid) { g_walid = q[5]; g_keep = -1; }
    *n = (int64_t)q[3]; return 0;
}
static void heat_one(uint64_t r) {
    uint32_t c[2], t[8]; const uint32_t none = 0; /* +0xE4 a small number, +0xE8 when it ends (game clock, ms); the two counts need not be the same (10/1 in a level 6 one) */
    if (rd(r + 0xC0, c, 8) || rd(r + 0xD0, t, sizeof t) || c[0] > 255 || c[1] > 255 || t[1] != HEAT_NEXT || t[5] < 1 || t[5] > 6 || t[6] < 1000 || t[6] > 0x7F000000u) return;
    for (int i = 0; i < 6; i++) if (t[0] == HEAT[i]) { if (wr(r + 0xD0, &none, 4) >= 0) g_heat++; return; }
}
static void scan_start(int heat) { g_scan = 0; g_scan_at = SPAN[0][0]; g_scan_heat = heat; if (heat) g_heat = 0; }
static void scan_step(void) {
    static uint64_t buf[PART / 8]; unsigned t0 = now_ms();
    if (g_scan < 0 || player()) return;
    while (g_scan < 4 && now_ms() - t0 < 60) {
        uint64_t a = g_scan_at; g_scan_at += PART; if (g_scan_at >= SPAN[g_scan][1] && ++g_scan < 4) g_scan_at = SPAN[g_scan][0];
        if (!heap(a, PART) || rd(a, buf, PART)) continue;
        for (unsigned i = 0; i < PART / 8; i++) {
            if (g_scan_heat && (uint32_t)(buf[i] >> 32) == HEAT_NEXT && (uint32_t)buf[i]) heat_one(a + 8ull * i - 0xD0);
        }
    }
    if (g_scan >= 4) g_scan = -1;
}
static void ward_tick(void); /* outfits.h */
static int g_watch; static unsigned g_watch_at; /* the game can set the pursuit up again after it is ended: two more passes, 20 s apart */
#define VA_MODELS 0xE674758ull /* +0 models, +8 u32 step, +0x20 bitmap of the numbers in use */
#define VT_MODEL 0xA314718ull
static uint64_t model_of(uint32_t num) {
    uint64_t v[5], o, vt; uint8_t bit; uint32_t i = num & 0x3FFFFF;
    if (i == 0x3FFFFF || rd(g_base + VA_MODELS, v, sizeof v) || (uint32_t)v[1] != 8 || rd(v[4] + i / 8, &bit, 1) || !(bit >> (i & 7) & 1)) return 0;
    return rd(v[0] + 8ull * i, &o, 8) || !heap(o, 0x70) || rd(o, &vt, 8) || vt != g_base + VT_MODEL ? 0 : o;
}
/* Mandy's looks on Lucia. What a character wears, face and hair included, is a list of parts {part, library}. The game builds every
 * outfit in a "set" (VA_SETS: u32 how many, then 0x80 bytes each: +0x10 name, +0x48 u32 room, +0x4C u32 how many parts, +0x50 the
 * list, +0x7A in use): first the parts of BASE, Lucia without clothes, then the clothes. So BASE is what is changed; the game takes it
 * the next time Lucia changes clothes. MANDY is what the game itself put on a Mandy, less the two parts whose places are clothes on
 * Lucia; both have the same skeleton. Lucia's own list is kept in a file, so that it can be put back. */
#define VA_SETS 0xB061E1Cull
#define BASE 0x8B4B1299u
#define VT_WORN 0xA0A61A0ull
#define ID_LUCIA 0xDEA71BFAu
#define ID_JASON 0xD07C7F8Du /* his inventory root key, read 2026-12-28; is_lucia only knows hers */
#define NM 37
#define NW 35 /* how many of MANDY are written: the last two are never put on (not even on 2026-12-26, when the face had come), and after some loads BASE has room for only 35 */
#define FIT_FILE "/data/gta6-trainer-lucia-base.bin"
static const uint32_t MANDY[NM][2] = {{0xDA41B1AE, 0x44E21C90}, {0x9342C964, 0x44E21C90}, {0xADB206B7, 0x44E21C90}, {0x9A20772D, 0x44E21C90}, {0x806B7D17, 0x44E21C90}, {0x2D338191, 0x44E21C90}, {0xBDEE046E, 0x44E21C90}, {0xA28DF068, 0x44E21C90}, {0x14E0819E, 0x44E21C90}, {0xE50B1137, 0x44E21C90}, {0xE2CF81E3, 0x44E21C90}, {0x78DBDD55, 0x44E21C90}, {0x1959E557, 0x44E21C90}, {0xA58D2940, 0x44E21C90}, {0xE98904DF, 0x44E21C90}, {0x75D96B01, 0x44E21C90}, {0xCA9A0CEF, 0x44E21C90}, {0xBA26C63B, 0x44E21C90}, {0xE180D739, 0x44E21C90}, {0x03FF7512, 0x44E21C90}, {0x53F9A174, 0x44E21C90}, {0xBCB9EEF9, 0x44E21C90}, {0x4C8626CC, 0x44E21C90}, {0x9A933FC0, 0x44E21C90}, {0x4F8B73EB, 0x44E21C90}, {0xEC487E52, 0x44E21C90}, {0x7733F39E, 0x44E21C90}, {0x8EE41E40, 0x44E21C90}, {0x0A2D00A2, 0x44E21C90}, {0x72C83830, 0x44E21C90}, {0xF2399373, 0x44E21C90}, {0x4EDE6DA6, 0x44E21C90}, {0x5821A41A, 0x44E21C90}, {0xB88E9961, 0x44E21C90}, {0x5D788B10, 0x44E21C90}, {0xF7B47268, 0x0CA9532A}, {0x00F906AE, 0x44E21C90}};
static const uint32_t LUCIA[35][2] = {{0xADB206B7, 0x44E21C90}, {0x9B098D4E, 0x44E21C90}, {0x144E6EE3, 0x44E21C90}, {0x9A20772D, 0x44E21C90}, {0x343C3D48, 0x44E21C90}, {0x07D27AF3, 0x44E21C90}, {0x492EEE75, 0x44E21C90}, {0x9DF06B83, 0x44E21C90}, {0xC4A50FF5, 0x44E21C90}, {0x1058A252, 0x44E21C90}, {0x5BA5864B, 0x44E21C90}, {0x49400CA6, 0x44E21C90}, {0x446B58A5, 0x44E21C90}, {0x70DAE552, 0x44E21C90}, {0x57A44E85, 0x44E21C90}, {0x6B138F66, 0x44E21C90}, {0x568C336A, 0x44E21C90}, {0x311DCEE0, 0x44E21C90}, {0x20B0FCC8, 0x44E21C90}, {0x117D2B10, 0x44E21C90}, {0x09EE558B, 0x44E21C90}, {0x3556A951, 0x44E21C90}, {0xC59B1098, 0x44E21C90}, {0x8FFBF352, 0x44E21C90}, {0x89A8D826, 0x44E21C90}, {0x0E566BDA, 0x44E21C90}, {0x2E50B2E8, 0x44E21C90}, {0x776B20B8, 0x44E21C90}, {0x5305781B, 0x44E21C90}, {0x72C83830, 0x44E21C90}, {0x9920AD2A, 0x44E21C90}, {0xF83FDFCF, 0x44E21C90}, {0xEF7BC63E, 0x44E21C90}, {0xDD88DE40, 0x44E21C90}, {0x9D40F390, 0x44E21C90}}; /* her own BASE of 2026-12-26, for when the file is not usable */
/* Valentina, read from herself on 2026-12-28 while she stood next to the player: same skeleton, same way. Left out are the parts whose
 * places are jewellery, a watch or clothes (valentina-parts.json has all 34). The first two of both lists are the head. */
#define NV 25
static const uint32_t VALENTINA[NV][2] = {{0xCC0BA891, 0x44E21C90}, {0x58BE41AE, 0x44E21C90}, {0x806B7D17, 0x44E21C90}, {0x2D338191, 0x44E21C90}, {0xADB206B7, 0x44E21C90}, {0x9A20772D, 0x44E21C90}, {0x8EE41E40, 0x44E21C90}, {0x32E6191C, 0x44E21C90}, {0x3ABDDADA, 0x44E21C90}, {0x8989F992, 0x44E21C90}, {0x917F47D3, 0x44E21C90}, {0x53F9A174, 0x44E21C90}, {0x1283A1AE, 0x44E21C90}, {0xE619434A, 0x44E21C90}, {0xE2CF81E3, 0x44E21C90}, {0x25931DF4, 0x44E21C90}, {0xC2E4D73B, 0x44E21C90}, {0x72C83830, 0x44E21C90}, {0x69967828, 0x44E21C90}, {0x96188B26, 0x44E21C90}, {0x3C8FC909, 0x44E21C90}, {0x09B38F1F, 0x44E21C90}, {0x999E33C4, 0x44E21C90}, {0x1A3985C4, 0x44E21C90}, {0xED6A773C, 0x44E21C90}};
static const struct { const uint32_t (*l)[2]; int n, put, sure; uint32_t key; } WHOSE[3] = {{0, 0, 0, 0, 0}, {MANDY, NM, NW, 28, 0xD7C0CDFFu}, {VALENTINA, NV, NV, 19, 0xC53A43F1u}}; /* put: how many are written; sure: with more of her own parts than this BASE is hers; key: her looks */
static int on_mandy; /* who Lucia is to be: 1 Mandy, 2 Valentina */
static int g_mandy = -1, g_room, g_mix; /* g_mandy: who BASE is now, as on_mandy. g_mix: parts in BASE that are only Mandy's or Valentina's. The game saves the list, so a loaded game can come with some of them. */
typedef struct { uint32_t magic, n, part[64][2]; } Fit;
static int is_lucia(const Char *w) {
    uint64_t c, inv; uint32_t k; return w->ped && (c = component(w->ped, w->id, K_INV, VT_INVC, 0x20)) && !rd(c + 0x18, &inv, 8) && heap(inv, 0x450) && !rd(inv + 0xC, &k, 4) && k == ID_LUCIA;
}
static int g_worn, g_head; /* how many of the parts on Lucia now are Mandy's (or Valentina's); how many of her two head parts */
static uint32_t g_parts; /* how many parts the last one looked at wears, of any kind */
static int dress(uint64_t ped, uint32_t id, int *head) {
    uint64_t c, g[19], it; uint32_t n, w[2]; int m[3] = {0, 0, 0}, hd[3] = {0, 0, 0}; *head = 0; g_parts = 0;
    if (!(c = component(ped, id, 7, VT_WORN, 0x200)) || rd(c + 0x160, &n, 4) || n < 1 || n > 57 || rd(c + 0x168, g, 8 * ((n + 2) / 3))) return 0;
    g_parts = n;
    for (uint32_t i = 0; i < n; i++) {
        if (!heap(g[i / 3], 0x80) || rd(g[i / 3] + 8 + 40 * (i % 3), &it, 8) || !heap(it, 0x20) || rd(it, w, 8)) continue;
        for (int a = 1; a < 3; a++) for (int k = 0; k < WHOSE[a].n; k++) if (!memcmp(w, WHOSE[a].l[k], 8)) { m[a]++; hd[a] += k < 2; break; }
    }
    int a = on_mandy ? on_mandy : g_mandy > 0 ? g_mandy : m[2] > m[1] ? 2 : 1; *head = hd[a]; return m[a];
}
static int g_seen; /* Lucia is there and dressed, as whoever */
static void worn(void) {
    const Char *l = is_lucia(&g_p) ? &g_p : 0; g_worn = g_head = 0; g_seen = 0;
    if (!l) { other(); if (same_other() && is_lucia(&g_q)) l = &g_q; }
    if (l) { g_worn = dress(l->ped, l->id, &g_head); g_seen = (int)g_parts; }
}
static int set_count(uint64_t a, uint32_t v) { /* how many parts a set has; the sets are not in the heap, so wr() does not write there */
    uint8_t line[64]; uint32_t back; uint64_t o = a - g_base - (VA_SETS + 4); if (o >= 0x80 * 192 || o % 0x80 != 0x4C || v > 64 || player() || !same_player()) return -1;
    for (int i = 0; i < 4; i++) {
        if (rd(a & ~63ull, line, 64)) { g_rc = 101; break; }
        if ((g_rc = ptwalk_write_checked((uint32_t)g_pid, a, &v, 4, line)) != 9) break;
    }
    if (g_rc) { g_fail++; return -1; }
    g_writes++; return rd(a, &back, 4) || back != v ? -1 : 0;
}
static int only_of(const uint32_t (*l)[2], uint32_t n, int who) { /* parts that are hers and not Lucia's; 0: anybody's */
    int m = 0; for (uint32_t i = 0; i < n; i++) { int a = 0, b = 0; for (int w = 1; w < 3; w++) if (!who || w == who) for (int k = 0; k < WHOSE[w].n; k++) a |= !memcmp(l[i], WHOSE[w].l[k], 8); for (int k = 0; k < 35; k++) b |= !memcmp(l[i], LUCIA[k], 8); m += a && !b; }
    return m;
}
static int fit_read(Fit *o) { /* Lucia's own list from the file; a list with somebody else in it does not count */
    int fd = open(FIT_FILE, O_RDONLY); if (fd < 0) return -1; ssize_t z = read(fd, o, sizeof *o); close(fd);
    return z != sizeof *o || o->magic != 0x5449464Cu || o->n < 20 || o->n > 64 || only_of(o->part, o->n, 0) ? -1 : 0;
}
static int mandy(int want) { /* 1 Mandy, 2 Valentina, 0 off (also takes out what a save brought back), -1 only look */
    static uint8_t t[4 + 0x80 * 192]; uint64_t r = 0, list = 0; uint32_t c[2] = {0, 0}, n; Fit f, o; int on, fd; g_mandy = -1; g_mix = g_room = 0;
    if (player() || rd(g_base + VA_SETS, t, sizeof t)) return -1;
    worn(); memcpy(&n, t, 4); if (n != 192) return -1;
    for (uint32_t i = 0; i < n; i++) { const uint8_t *q = t + 4 + 0x80 * i; uint32_t h; memcpy(&h, q + 0x10, 4); if (h == BASE && q[0x7A] == 1) { if (r) return -1; r = g_base + VA_SETS + 4 + 0x80ull * i; memcpy(c, q + 0x48, 8); memcpy(&list, q + 0x50, 8); } }
    g_room = (int)c[0]; if (!r || (want > 0 && c[0] < (uint32_t)WHOSE[want].put) || c[0] > 64 || c[1] < 20 || c[1] > c[0] || !heap(list, 8ull * c[0]) || rd(list, f.part, 8 * c[0])) return -1;
    g_mix = only_of(f.part, c[1], 0); on = only_of(f.part, c[1], 1) > WHOSE[1].sure ? 1 : only_of(f.part, c[1], 2) > WHOSE[2].sure ? 2 : 0; g_mandy = on; if (want < 0 || (want ? on == want : !g_mix)) return 0;
    memset(&o, 0, sizeof o);
    if (want) {
        if (!g_mix) { /* only a clean list may replace the file */
            f.magic = 0x5449464Cu; f.n = c[1]; for (uint32_t i = c[0]; i < 64; i++) f.part[i][0] = f.part[i][1] = 0;
            if ((fd = open(FIT_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) return -1; ssize_t z = write(fd, &f, sizeof f); close(fd);
            if (z != sizeof f || fit_read(&o) || memcmp(&f, &o, sizeof f)) return -1;
        }
        memcpy(o.part, WHOSE[want].l, 8 * (size_t)WHOSE[want].put); o.n = (uint32_t)WHOSE[want].put;
    } else if (fit_read(&o) || o.n > c[0]) { memcpy(o.part, LUCIA, sizeof LUCIA); o.n = 35; }
    int bad = 0; for (uint32_t i = 0; i < o.n && !bad; i++) bad = wr(list + 8ull * i, o.part[i], 8) < 0;
    if (!bad && o.n != c[1]) bad = set_count(r + 0x4C, o.n);
    if (bad) { for (uint32_t i = 0; i < c[1]; i++) wr(list + 8ull * i, f.part[i], 8); set_count(r + 0x4C, c[1]); return -1; }
    g_mandy = want; g_mix = only_of(o.part, o.n, 0); return 0;
}
/* Another outfit in place of the bathrobe. The outfits in the wardrobe are sets too, with a fixed name and 1 at +0x60, that hold only
 * the clothes; when one is chosen the game puts its parts on top of the body (watched on 2026-12-27). So the bathrobe's record and that
 * of another whole outfit of Jason's change places: room, count and list (+0x48, 16 bytes). Every list keeps one owner, and no
 * list but these is ever written, with nothing but the parts below. Outfits 4-6 come from kiyafetler.md (their owner is only a
 * guess from the table's order); 4 shares a part with the bathrobe. 7 is not a row: it is the naked mode (Kıyafetsiz), and it is
 * reported as 7 while on_naked is set. Writing the watch into the bathrobe's own list froze the game; an empty outfit did
 * nothing; 16BA2BBD turned out to be a row the game reuses. */
#define NR 7
static const struct { uint32_t name, n, part[6][2]; } ROBE[NR] = {{0x05680749, 2, {{0x4F177835, 0x44E21C90}, {0x833EC767, 0x44E21C90}}}, {0x5BE7B61B, 4, {{0xD7C83D79, 0x44E21C90}, {0x8BCE12E0, 0x44E21C90}, {0xD4D246B1, 0x1E2F0834}, {0xB984D559, 0x44E21C90}}}, {0x27BED816, 6, {{0x04FE4273, 0x44E21C90}, {0x3CA5F7B6, 0x44E21C90}, {0x84CDE3A0, 0x44E21C90}, {0xAD72FB7E, 0x44E21C90}, {0xD28A15AB, 0x44E21C90}, {0xF8B8A182, 0x44E21C90}}}, {0x757D6946, 5, {{0x04FE4273, 0x44E21C90}, {0x3CA5F7B6, 0x44E21C90}, {0x84CDE3A0, 0x44E21C90}, {0xAD72FB7E, 0x44E21C90}, {0xD28A15AB, 0x44E21C90}}}, {0x873B0CC1, 2, {{0x4A19048D, 0x44E21C90}, {0x4F177835, 0x44E21C90}}}, {0x3E9BF9B4, 2, {{0x31747345, 0x44E21C90}, {0x4FD679C7, 0x44E21C90}}}, {0x7BCA8030, 1, {{0xD62D0676, 0x44E21C90}}}};
static int g_robe = -1; /* whose clothes the bathrobe has: 0 its own, 1.. another's, -1 not found. 7 (reported) is the naked mode */
static int on_naked[2]; /* 0 Jason, 1 Lucia: the character the clothes are off */
static int naked(int want);
static int set_put(uint64_t a, uint64_t v) { /* room and count (+0x48) or the list (+0x50) of a set */
    uint8_t line[64]; uint64_t back, o = a - g_base - (VA_SETS + 4); if (o >= 0x80 * 192 || (o % 0x80 != 0x48 && o % 0x80 != 0x50) || player() || !same_player()) return -1;
    for (int i = 0; i < 4; i++) {
        if (rd(a & ~63ull, line, 64)) { g_rc = 101; break; }
        if ((g_rc = ptwalk_write_checked((uint32_t)g_pid, a, &v, 8, line)) != 9) break;
    }
    if (g_rc) { g_fail++; return -1; }
    g_writes++; return rd(a, &back, 8) || back != v ? -1 : 0;
}
static int set_move(uint64_t r, const uint64_t from[2], const uint64_t to[2]) { /* the count is never more than the list it stands next to has */
    int up = to[0] >> 32 > from[0] >> 32;
    return set_put(r + (up ? 0x50 : 0x48), to[up]) || set_put(r + (up ? 0x48 : 0x50), to[!up]) ? -1 : 0;
}
static int robe_like(const uint32_t (*l)[2], uint32_t n, int j) { /* how many of outfit j's parts are in a list */
    int m = 0; for (uint32_t i = 0; i < n; i++) for (uint32_t k = 0; k < ROBE[j].n; k++) m += !memcmp(l[i], ROBE[j].part[k], 8);
    return m;
}
static int robe(int want) { /* 0 its own clothes, 1.. another outfit's, 7 the naked mode (Kıyafetsiz), -1 only look.
    The game changes the list of the outfit that is worn (on 2026-12-27 it took one part out), so an outfit is known by most of its
    parts, and is made whole again when it goes back. Writing the watch into the bathrobe's own list froze the game (2026-12-27);
    the empty outfit did nothing, so 7 goes through the naked mode instead. */
    static uint8_t t[4 + 0x80 * 192]; uint64_t r[NR] = {0}, v[NR][2]; uint32_t n, l[NR][64][2], c[NR], room[NR]; int on = 0; g_robe = -1;
    if (want > 7 || player() || rd(g_base + VA_SETS, t, sizeof t)) return -1;
    if (want == 7) return naked(1) < 0 ? -1 : 0;
    if (want >= 0 && (on_naked[0] || on_naked[1]) && naked(0) < 0) return -1; /* only look must not turn the clothes back on: the page asks on every state */
    memcpy(&n, t, 4); if (n != 192) return -1;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *q = t + 4 + 0x80 * i; uint32_t h, kind; memcpy(&h, q + 0x10, 4); memcpy(&kind, q + 0x60, 4); if (q[0x7A] != 1 || kind != 1) continue;
        for (int k = 0; k < NR; k++) if (h == ROBE[k].name) { if (r[k]) return -1; r[k] = g_base + VA_SETS + 4 + 0x80ull * i; memcpy(v[k], q + 0x48, 16); }
    }
    for (int k = 0; k < NR; k++) {
        room[k] = (uint32_t)v[k][0]; c[k] = (uint32_t)(v[k][0] >> 32);
        if (!r[k] || room[k] < c[k] || room[k] > 64 || (room[k] && !heap(v[k][1], 8ull * room[k])) || (c[k] && rd(v[k][1], l[k], 8 * c[k]))) return -1; /* empty is read too: the game may take the only part of a one-part outfit */
    }
    for (int k = 1; k < NR; k++) if (robe_like(l[k], c[k], 0) > robe_like(l[k], c[k], k)) { if (on) return -1; on = k; }
    g_robe = on; if (want < 0 || want == on) return 0;
    for (int go = 0; go < 2; go++) { /* first the one that is on goes back, then the wanted one comes */
        int k = go ? want : on, at = go ? k : 0; if (!k) continue; /* at: the record that has outfit k's list */
        if ((go && !c[at] && ROBE[k].n) || robe_like(l[at], c[at], k) != (int)c[at] || room[at] < ROBE[k].n) return -1; /* not that outfit any more: the game only ever leaves a few of its parts; an emptied one cannot be put on */
        uint64_t o[2] = {v[0][0], v[0][1]}, p[2] = {v[k][0], v[k][1]};
        if (set_move(r[0], o, p) || set_move(r[k], p, o)) {
            uint64_t x[2]; if (!rd(r[0] + 0x48, x, 16) && memcmp(x, o, 16)) set_move(r[0], x, o);
            if (!rd(r[k] + 0x48, x, 16) && memcmp(x, p, 16)) set_move(r[k], x, p);
            return -1;
        }
        memcpy(v[0], p, 16); memcpy(v[k], o, 16);
        for (uint32_t i = 0; i < 64; i++) { uint32_t s[2]; memcpy(s, l[0][i], 8); memcpy(l[0][i], l[k][i], 8); memcpy(l[k][i], s, 8); }
        uint32_t s = c[0]; c[0] = c[k]; c[k] = s; s = room[0]; room[0] = room[k]; room[k] = s; g_robe = go ? k : 0; at = go ? 0 : k;
        uint32_t m = c[at] < ROBE[k].n ? c[at] : ROBE[k].n;
        if (c[at] != ROBE[k].n || memcmp(l[at], ROBE[k].part, 8 * m)) { /* whole again */
            int bad = 0; for (uint32_t i = 0; i < ROBE[k].n && !bad; i++) bad = wr(v[at][1] + 8ull * i, ROBE[k].part[i], 8) < 0;
            if (bad || (c[at] != ROBE[k].n && set_count(r[at] + 0x4C, ROBE[k].n))) return -1;
            c[at] = ROBE[k].n; v[at][0] = (uint64_t)c[at] << 32 | room[at]; memcpy(l[at], ROBE[k].part, 8 * ROBE[k].n);
        }
    }
    return 0;
}
/* Mandy's face. The game leaves out a part that is not in its catalogue of parts, and Mandy's two head parts are only there while
 * somebody near is dressed as her. So while Lucia has Mandy's body without the head, the kinds of women walking about that the game has
 * not loaded yet get Mandy's looks key (model +0x68 and +0x21C, the file it means is in VA_KIT: entries of 12 bytes {key, file, next}).
 * They stay Mandys until Lucia herself has worn the head for 5 s: the next change of clothes takes it, but only while it is loaded, and
 * giving the keys back as soon as one woman near wore it lost the head before the player got to the wardrobe. The keys cannot be found
 * again in the game, so they are in a file before any is changed: a trainer that was killed left 82 kinds as Mandy. */
#define WALK_FILE "/data/gta6-trainer-walk.bin"
#define VA_KIT 0xE47CD68ull /* +0 the entries; how many: -0x28 */
#define WALK0 2600u
#define WALK1 2900u
typedef struct { uint32_t num, key; } Walker;
static Walker g_walk[200]; static int g_nwalk, g_walkpid, g_call, g_ready; static uint32_t g_walknum = WALK0, g_walkkey; /* g_walkkey: whose looks they got; 0 from the file, then either */
typedef struct { uint32_t magic, pid; uint64_t base, n; Walker w[200]; } WalkFile;
static int walk_save(void) {
    static WalkFile f; f.magic = 0x314B4C57u; f.pid = (uint32_t)g_pid; f.base = g_base; f.n = (uint64_t)g_nwalk; memcpy(f.w, g_walk, sizeof f.w);
    int fd = open(WALK_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) return -1; ssize_t z = write(fd, &f, sizeof f); return close(fd) || z != (ssize_t)sizeof f ? -1 : 0;
}
static void walk_load(void) { /* kinds that an earlier trainer left as Mandy in this same run of the game: walk_step() gives them their keys */
    static WalkFile f; int fd = open(WALK_FILE, O_RDONLY); if (fd < 0) return; ssize_t z = read(fd, &f, sizeof f); close(fd);
    if (z != (ssize_t)sizeof f || f.magic != 0x314B4C57u || f.pid != (uint32_t)g_pid || f.base != g_base || f.n > 200) { unlink(WALK_FILE); return; }
    memcpy(g_walk, f.w, sizeof g_walk); g_nwalk = (int)f.n; g_walkpid = g_pid; g_walkkey = 0;
}
static int look_key(uint32_t num, uint32_t was, uint32_t to) { /* 0 done, 1 this model does not hold the old key (any more), -1 try again */
    uint64_t m; uint32_t a, b; if (player()) return -1;
    if (!was || !to || !(m = model_of(num)) || rd(m + 0x68, &a, 4) || rd(m + 0x21C, &b, 4) || (a != was && b != was) || (a != was && a != to) || (b != was && b != to)) return 1;
    if (b != to && wr(m + 0x21C, &to, 4) < 0) return -1;
    if (a != to && wr(m + 0x68, &to, 4) < 0) { wr(m + 0x21C, &was, 4); return -1; }
    return 0;
}
static int has_kit(uint32_t key) { /* the key means a file of looks */
    static uint8_t t[12 * 4000]; static uint32_t n; static int pid; static uint64_t from; uint64_t a; uint32_t k;
    if (pid != g_pid || !n || rd(g_base + VA_KIT, &a, 8) || a != from) { n = 0; pid = g_pid; if (rd(g_base + VA_KIT, &from, 8) || rd(g_base + VA_KIT - 0x28, &k, 4) || k < 100 || k > 4000 || !heap(from, 12ull * k) || rd(from, t, 12ull * k)) return 0; n = k; }
    for (uint32_t i = 0; i < n; i++) if (!memcmp(t + 12 * i, &key, 4)) return 1;
    return 0;
}
static void walk_step(int max) { /* a few models at a time, so that nothing else has to wait */
    if (g_nwalk && g_walkpid != g_pid) { g_nwalk = 0; g_walknum = WALK0; } /* the game was started again: they all have their own key */
    if (player()) return;
    uint32_t to = WHOSE[on_mandy].key;
    if (!g_call || (g_nwalk && g_walkkey != to)) { /* also when it is to be the other one now */
        for (g_walknum = WALK0; g_nwalk && max--; ) { for (int a = 1; a < 3; a++) if (look_key(g_walk[g_nwalk - 1].num, WHOSE[a].key, g_walk[g_nwalk - 1].key) < 0) return; if (!--g_nwalk) unlink(WALK_FILE); }
        return;
    }
    g_walkkey = to;
    for (g_walkpid = g_pid; g_walknum < WALK1 && g_nwalk < 200 && max--; g_walknum++) {
        uint64_t m = model_of(g_walknum); uint8_t r[0x220]; uint32_t rig, kind, idle, k, k2; if (!m || !heap(m, sizeof r) || rd(m, r, sizeof r)) continue;
        memcpy(&rig, r + 0x58, 4); memcpy(&kind, r + 0x110, 4); memcpy(&idle, r + 0x84, 4); memcpy(&k, r + 0x21C, 4); memcpy(&k2, r + 0x68, 4);
        if (rig != 0x1403C8Fu || kind != 0x88065327u || idle != 1 || k != k2 || k == WHOSE[1].key || k == WHOSE[2].key || !has_kit(k)) continue;
        g_walk[g_nwalk].num = g_walknum; g_walk[g_nwalk++].key = k; if (walk_save() || look_key(g_walknum, k, to) > 0) g_nwalk--; /* half done stays in the list */
    }
}
static int walk_ready(void) { /* somebody near wears the head that is wanted */
    static uint8_t q[PED_SIZE * PEDS]; uint64_t pool, obj, m; uint32_t id; int h;
    if (rd(g_base + A_POOL, &pool, 8) || rd(pool, &obj, 8) || rd(obj, q, sizeof q)) return 0;
    for (uint32_t i = 0; i < PEDS; i++) {
        memcpy(&m, q + PED_SIZE * i + 0x20, 8); memcpy(&id, q + PED_SIZE * i + 0x9C, 4); if (!m || (id & 0x1FFFF) != i || obj + PED_SIZE * i == g_p.ped) continue;
        dress(obj + PED_SIZE * i, id, &h); if (h == 2) return 1;
    }
    return 0;
}
static void mandy_step(void) {
    static unsigned last, retry, whole; static int from; unsigned t = now_ms();
    if (from != g_pid && !player()) { from = g_pid; if (!g_nwalk) walk_load(); }
    if (!on_mandy && !g_nwalk) { g_call = g_ready = 0; return; }
    if (t - last >= 1000 && !player()) {
        last = t; mandy(-1);
        if (on_mandy && g_mandy >= 0 && g_mandy != on_mandy && g_seen && t - retry >= 5000) { retry = t; mandy(on_mandy); } /* a save was loaded: Lucia's own list is back */
        int me = on_mandy && g_mandy == on_mandy && g_seen && is_lucia(&g_p);
        if (!me) whole = 0; else if (g_head < 2) whole = t ? t : 1;
        g_call = me && whole && t - whole < 5000; g_ready = g_call && g_nwalk && g_head < 2 && walk_ready();
    }
    walk_step(8);
}
static void walk_end(void) { g_call = on_mandy = 0; for (int i = 0; i < 400 && g_nwalk; i++) { walk_step(200); if (g_nwalk) usleep(5000); } }
/* Kiyafetsiz (no clothing): the way Malice does it (noclothing.c, VI-Patch "No clothing" v1.1 by ZiZc3). kisi.c (KI_NAKED) runs the
 * game's own appearance request on the chosen ped: what is on is saved in a request slot tagged 0x80|ped index (FILL mode 2), a
 * body-only request (FILL mode 0) is made and the game applies it; off applies the saved one again (Mandy's own outfit, if that is her
 * model). Jason and Lucia each keep their own parked request, so they are undressed and dressed one by one. The ped's worn list is not
 * written here any more. The request runs in the game while this waits for it, like the garment editor does. */
static int naked_cur(void) { return g_p.ped && is_lucia(&g_p) ? 1 : 0; } /* the character being played now */
static uint64_t naked_find(uint32_t key) { /* the main character whose inventory root has this key; 0 not in the world */
    static uint16_t t[PEDS * KINDS]; uint64_t tab, comps, pool, obj, h[2], c, inv, q[2]; uint32_t w, st;
    if (rd(g_base + A_TABLE, &tab, 8) || rd(tab, t, sizeof t) || rd(g_base + A_COMPS, &comps, 8) || rd(comps + 16ull * K_INV, h, 16)) return 0;
    if (rd(g_base + A_POOL, &pool, 8) || rd(pool, &obj, 8)) return 0;
    st = (uint32_t)h[1]; if (st < 0x20 || st > 0x20000) return 0;
    for (unsigned i = 0; i < PEDS; i++) {
        uint16_t x = t[i * KINDS + K_INV]; if (x == 0xFFFF) continue;
        c = h[0] + (uint64_t)x * st; uint64_t ped = obj + (uint64_t)i * PED_SIZE;
        if (ped == g_p.ped || !heap(c, 0x20) || rd(c, q, 16) || q[0] != g_base + VT_INVC || (q[1] & ~15ull) != ped) continue;
        if (rd(c + 0x18, &inv, 8) || !heap(inv, 0x450) || rd(inv + 0xC, &w, 4) || w != key) continue;
        return ped;
    }
    return 0;
}
static uint64_t naked_ped(int who) { /* 0 Jason, 1 Lucia: his ped pointer, 0 when he is not there */
    if (g_p.ped && is_lucia(&g_p) == who) return g_p.ped;
    other();
    if (same_other() && is_lucia(&g_q) == who) return g_q.ped;
    return naked_find(who ? ID_LUCIA : ID_JASON); /* the hero flags the trainer looks for are not set in every game state */
}
static int naked_who(int who, int want) { /* 0 Jason, 1 Lucia; 1 takes the clothes off, 0 puts them back: 0 done, -1 not */
    unsigned t0; uint64_t ped;
    if (who < 0 || who > 1) return -1;
    if (!want) { if (!on_naked[who]) return 0; }
    else {
        if (player() || on_mandy == 2 || g_mandy == 2) return -1; /* not with Valentina */
        if (on_naked[who]) return 0;
    }
    if (player()) return -1;
    ped = naked_ped(who); if (!ped) return -1;
    if (g_ki.st) return -1; /* one request in the game at a time */
    g_ki.target = ped;
    if (ki_ask((uint64_t)(want ? 1 : 0), KI_NAKED)) return -1;
    t0 = now_ms();
    while (g_ki.st && now_ms() - t0 < 12000) { sp_step(); usleep(20000); }
    if (g_ki.st) { ki_fail(); return -1; }
    if (g_ki.res != KI_DONE) return -1;
    on_naked[who] = want; return 0;
}
static int naked(int want) { return naked_who(naked_cur(), want); } /* the character being played now */
static int naked_off(void) { int r = 0; for (int w = 0; w < 2; w++) if (on_naked[w] && naked_who(w, 0) < 0) r = -1; return r; }
static int police(void) {
    if (!pol_clear()) return 0;
    g_polask = 1; g_polask_t = now_ms(); g_rm.why = 0; /* the old way at once, the game's own as soon as the piece is there */
    int r = six(); r |= cool(31); scan_start(1); g_watch = 2; g_watch_at = now_ms(); return r < 0 ? -1 : 0; }
static void police_again(void) { uint32_t w[2]; if (g_scan >= 0 || now_ms() - g_watch_at < 20000) return; g_watch_at = now_ms(); g_watch--; if (!player() && g_p.wanted && !rd(g_p.wanted + WANTED, w, 8) && !w[1]) { int k = g_heat; scan_start(1); g_heat = k; } }
static int cash(int64_t to) {
    int64_t n; if (player() || to < 1 || to > WAL_MAX) return -1;
    if (wallet(&n)) { if (!g_empty) return -1; g_fill = 1; return 0; } /* empty pocket: filled as soon as the game puts some money in */
    g_fill = 0;
    g_keep = to; return n == to ? 0 : wr(g_wal + 0x18, &to, 8);
}
/* The money in the bank: an item like the pocket's, in root > BAG > BOX, the root being what holds both characters; it is theirs together.
 * Another bag of the root has the amounts 5000, 95000, 400000, 100000 ..., one more with each step of the career: added up they are
 * the most the bank takes. To put more in than that, the last of them is raised first, so that the game itself takes the new amount. */
#define BANK_TOP 2000000 /* the most the career brings, says the owner: a bank with 1099144 in it had this limit */
#define IT_ROOT 0xA1212100u
#define IT_BANK 0x9E5F7B71u
static uint64_t g_lim; static int64_t g_limv; /* the last of those amounts */
static uint64_t bank_at(int64_t *n, int64_t *max) {
    static const uint32_t LIM[3] = {0x937A1270u, 0x788D0627u, 0xA4373F43u}; uint64_t a = box_of(), at = 0, q[9], b[9], m[9], bags[64], boxes[64]; *n = *max = 0; g_lim = 0;
    for (int i = 0; i < 6 && a && !item(a, q) && (uint32_t)q[8] != IT_ROOT; i++) a = q[6];
    uint32_t nb, nx; if (!a || item(a, q) || (uint32_t)q[8] != IT_ROOT || !(nb = (uint32_t)q[2] & 0xFFFF) || nb > 64 || !heap(q[1], 8ull * nb) || rd(q[1], bags, 8ull * nb)) return 0;
    for (uint32_t i = 0; i < nb; i++) {
        if (item(bags[i], b) || (uint32_t)b[8] != IT_BAG || b[6] != a || !(nx = (uint32_t)b[2] & 0xFFFF) || nx > 64 || !heap(b[1], 8ull * nx) || rd(b[1], boxes, 8ull * nx)) continue;
        int64_t sum = 0, v = 0; uint64_t end = 0; int lim = 0;
        for (uint32_t j = 0; j < nx; j++) {
            uint64_t x, w; if (item(boxes[j], m) || (uint32_t)m[8] != IT_BOX || !(x = item_in(m, 0)) || item(x, m) || m[0] != g_base + VT_ITEM || m[6] != boxes[j] || (w = m[3]) > 2000000000ull) continue;
            if ((uint32_t)m[8] == IT_BANK) { at = x; *n = (int64_t)w; }
            for (int k = 0; k < 3; k++) lim |= (uint32_t)m[8] == LIM[k];
            sum += v = (int64_t)w; end = x;
        }
        if (lim) { *max += sum; g_lim = end; g_limv = v; }
    }
    return at;
}
static int bank(int64_t to) {
    int64_t n, max; uint64_t a; if (player() || !(a = bank_at(&n, &max)) || to < 1 || (to > max && to > BANK_TOP)) return -1;
    if (to > max) { int64_t v = g_limv + to - max; if (!g_lim || !max || wr(g_lim + 0x18, &v, 8) < 0 || !(a = bank_at(&n, &max)) || max != to) return -1; }
    return n == to ? 0 : wr(a + 0x18, &to, 8);
}
/* One dollar under what the game takes now, however far the career has brought that. */
static int bank_full(void) { int64_t n, max; return player() || !bank_at(&n, &max) || max < 2 ? -1 : bank(max - 1); }
static int64_t g_bank = -1, g_bankmax;
static void bank_see(void) { static unsigned last; unsigned t = now_ms(); if (last && t - last < 1000) return; last = t | 1; if (player() || !bank_at(&g_bank, &g_bankmax)) g_bank = -1; }
/* While on, the amount in the pocket never goes down; what is earned is kept as the new amount. */
static void money(void) {
    static unsigned last; int64_t n; unsigned t = now_ms();
    if (t - last < 250) return; last = t;
    if (player()) return;
    if (wallet(&n)) return;
    if (g_keep < 0 || n > g_keep) g_keep = n;
    else if (n < g_keep && wr(g_wal + 0x18, &g_keep, 8) >= 0) g_walfix++;
}
/* What was on is put back when the trainer or the game is started again, if the player wants that ("keep"). If the game crashed since,
 * everything is off instead. The console writes every error into a numbered file; a crash of the game is CE-108255-1 with its title id,
 * closing it writes nothing. When the whole console goes down there is no such file: then it is taken for our fault if a switch was put
 * on less than RISK_MS before ("armed", and the console has been started again since). */
#define PREF_FILE "/data/gta6-trainer-ayar.bin"
#define PLACE_FILE "/data/gta6-trainer-yerler.json"
#define PEOPLE_FILE "/data/gta6-trainer-kisiler.json"
#define ERR_DIR "/system_data/priv/error/history"
#define RISK_MS 180000u
#define GAME_ID "PPSA01547"
typedef struct { uint32_t magic, keep, mask, armed, crash, hist; int32_t last, prof; int64_t boot; } Pref; /* prof: the two chosen profiles and the kept relationship, four bits each */
static Pref g_pr = {.magic = 0x31524150u, .last = -1}, g_prsaved; static uint32_t g_pend; static int g_play; static unsigned g_armt;
static const struct { const char *name; int *v, bit, x; } SW[] = { /* the order is the file's: only add at the end. Not here: noclip, Kiyafetsiz */
    {"god", &on_god, 0, 0}, {"health", &on_health, 0, 0}, {"ammo", &on_ammo, 0, 0}, {"car", &on_car, 0, 0}, {"flip", &on_flip, 0, 0}, {"focus", &on_focus, 0, 0},
    {"stamina", &on_stamina, 0, 0}, {"wanted", &on_wanted, 0, 0}, {"profile", &on_profile, 0, 0}, {"freeze", &on_freeze, 0, 0}, {"money", &on_money, 0, 0}, {"season", &on_season, 0, 0},
    {"vig", &on_vig, 0, 0}, {"dof", &on_pic, P_DOF, 0}, {"flare", &on_pic, P_FLARE, 0}, {"mandy", &on_mandy, 0, 1}, {"nitro2", &on_nitro, 0, 2}, {"nitro5", &on_nitro, 0, 5}, {"nitro10", &on_nitro, 0, 10},
    {"relfix", &on_relfix, 0, 0}, {"fuel", &on_fuel, 0, 0}, {"track", &on_track, 0, 0}, {"unlock", &on_unlock, 0, 0},
    {"power1", &on_power, 0, 1}, {"power2", &on_power, 0, 2}, {"valentina", &on_mandy, 0, 2}, {"alone", &on_alone, 0, 0}};
#define NSW ((int)(sizeof SW / sizeof SW[0]))
static int cmd(int fd, const char *c, int *pres, int *pquit);
static int sw_on(int i) { return SW[i].x ? *SW[i].v && (SW[i].v == &on_nitro ? g_nitx : *SW[i].v) == SW[i].x : SW[i].bit ? !!(*SW[i].v & SW[i].bit) : !!*SW[i].v; }
static uint32_t sw_mask(void) { uint32_t m = 0; for (int i = 0; i < NSW; i++) if (sw_on(i)) m |= 1u << i; return m; }
static int64_t boot_time(void) { int mib[2] = {CTL_KERN, KERN_BOOTTIME}; struct timeval b = {0, 0}; size_t z = sizeof b; return sysctl(mib, 2, &b, &z, 0, 0) ? 0 : (int64_t)b.tv_sec; }
static void pref_save(void) {
    if (!memcmp(&g_pr, &g_prsaved, sizeof g_pr)) return;
    int fd = open(PREF_FILE ".yeni", O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) return;
    int bad = write(fd, &g_pr, sizeof g_pr) != (ssize_t)sizeof g_pr || fsync(fd); bad |= close(fd); /* it has to be there even if the console goes down now */
    if (bad || rename(PREF_FILE ".yeni", PREF_FILE)) unlink(PREF_FILE ".yeni"); else g_prsaved = g_pr;
}
/* the newest error; *crash: one newer than `since` says that the game crashed */
static uint32_t errors(uint32_t since, int *crash) {
    DIR *d = opendir(ERR_DIR); struct dirent *e; uint32_t top = 0; *crash = 0; if (!d) return since;
    while ((e = readdir(d))) {
        char *end, p[96], b[700]; if (strlen(e->d_name) != 13 || strcmp(e->d_name + 8, ".json")) continue;
        uint32_t n = (uint32_t)strtoul(e->d_name, &end, 16); if (end != e->d_name + 8) continue; if (n > top) top = n;
        if (n <= since || *crash) continue;
        snprintf(p, sizeof p, ERR_DIR "/%s", e->d_name); int fd = open(p, O_RDONLY); if (fd < 0) continue; ssize_t k = read(fd, b, sizeof b - 1); close(fd);
        b[k > 0 ? k : 0] = 0; *crash = strstr(b, "\"" GAME_ID "\"") && strstr(b, "\"CE-10825");
    }
    closedir(d); return top;
}
static void prof_save(void) { g_pr.prof = g_pt[0] | g_pt[1] << 4 | g_relw << 8; pref_save(); }
static int crashed(void) { int c; uint32_t n = errors(g_pr.hist, &c); if (c || n < g_pr.hist) g_pr.hist = n; return c; }
static void forget(uint32_t why) { /* 1 the game crashed, 2 the console went down. Called while no game has anything of ours */
    int had = g_pr.armed || g_pend || sw_mask() || (g_pr.keep && g_pr.mask); g_pr.armed = g_pr.mask = 0; g_pend = 0; g_pt[0] = g_pt[1] = g_relw = g_pr.prof = 0;
    for (int i = 0; i < NSW; i++) *SW[i].v = 0;
    on_law = on_carry = 0; on_naked[0] = on_naked[1] = 0; if (had) { g_pr.crash = why; say(why == 1 ? "GTA VI çöktü. Trainer'daki hileler sıfırlandı." : "Konsol çökmüş olabilir. Trainer'daki hileler sıfırlandı."); }
    pref_save();
}
static void armed(int i) { g_pr.last = i; g_pr.armed = 1; g_armt = now_ms(); g_pr.boot = boot_time(); }
static void pref_load(void) { /* once, and before the first request is answered: one that came earlier wrote an empty file over it (seen on 2026-12-28) */
    unsigned t = now_ms();
    {
        Pref f; int c, fd = open(PREF_FILE, O_RDONLY); ssize_t z = fd < 0 ? 0 : read(fd, &f, sizeof f); if (fd >= 0) close(fd);
        if (z == (ssize_t)sizeof f && f.magic == g_pr.magic) { g_pr = g_prsaved = f; for (int i = 0; i < 2; i++) { g_pt[i] = f.prof >> 4 * i & 15; if (g_pt[i] > 4) g_pt[i] = 0; } g_relw = f.prof >> 8 & 15; if (g_relw > 4) g_relw = 0; int64_t b = boot_time() - f.boot; if (f.armed && (b > 60 || b < -60)) forget(2); g_armt = t; }
        else { g_pr.hist = errors(UINT32_MAX, &c); if (g_pr.hist == UINT32_MAX) g_pr.hist = 0; } /* what is there already is not ours */
    }
}
static uint32_t waits(void) { return g_pid && g_pid == g_play ? g_pend : g_pr.keep ? g_pr.mask : 0; } /* what is still to come back: before the game was looked at, all that is in the file */
static void remember_cmd(const char *c, int quit) { /* the player pressed something */
    if (quit) { g_pr.armed = 0; pref_save(); return; }
    int hit = -1; uint32_t mine_ = 0; size_t n = strcspn(c, "/"); if (c[n] != '/') return;
    for (int i = 0; i < NSW; i++) {
        if (SW[i].x ? strncmp(c, SW[i].name, 5) : strlen(SW[i].name) != n || strncmp(c, SW[i].name, n)) continue;
        g_pend &= ~(1u << i); mine_ |= 1u << i; if (!SW[i].x || sw_on(i)) hit = i;
        if (hit < 0) hit = NSW;
    }
    if (hit < 0) return;
    g_pr.mask = sw_mask() | (waits() & ~mine_); if (hit < NSW && sw_on(hit)) { g_pr.crash = 0; armed(hit); }
    pref_save();
}
static void keep(int on) { uint32_t w = waits(); g_pr.keep = (uint32_t)on; g_pr.mask = sw_mask() | (on ? w : 0); if (!on) g_pend = 0; pref_save(); }
static void remember_step(void) {
    static unsigned last, gone, from, step; static int at; unsigned t = now_ms();
    int here = g_play && !kill(g_play, 0); if (here && last && t - last < 1000) return;
    if (g_play && !here) { /* closed or crashed; the file comes a moment later */
        if (!gone) gone = t ? t : 1;
        if (!last || t - last >= 1000) { last = t ? t : 1; if (crashed()) { forget(1); g_play = 0; gone = 0; } else if (t - gone >= 30000) { g_pr.armed = 0; g_play = 0; gone = 0; pref_save(); } }
    } else last = t ? t : 1;
    if (player()) return;
    if (g_pid != g_play) { /* a game that was not seen before: nothing is put into it before the look at the errors */
        int c; if (crashed()) forget(1);
        g_play = g_pid; gone = 0; from = step = t; g_pr.hist = errors(g_pr.hist, &c); g_pend = g_pr.keep ? g_pr.mask & ~sw_mask() : 0; if (sw_mask()) armed(g_pr.last); pref_save();
    }
    if (g_pr.armed && t - g_armt >= RISK_MS) { g_pr.armed = 0; pref_save(); }
    if (!g_pend || t - from < 10000 || t - step < 1000) return;
    if (t - from >= 300000) { g_pend = 0; return; } /* one that cannot be put on now stays in the file */
    for (int k = 0; k < NSW; k++) {
        int i = (at + k) % NSW, r, q; char c[24]; if (!(g_pend >> i & 1)) continue;
        step = t; at = i + 1; snprintf(c, sizeof c, "%s/1 ", SW[i].name); armed(i); pref_save(); cmd(-1, c, &r, &q); if (sw_on(i)) g_pend &= ~(1u << i); return;
    }
}
/* what held the page up: the parts of a tick (by line), 100 a request, that took 0.7 s or more; GET /api/slow */
static struct { unsigned at, ms; int what; char q[24]; } g_slow[16]; static unsigned g_nslow;
static void slow(int what, unsigned from, const char *q) {
    unsigned t = now_ms(); if (t - from < 700) return;
    unsigned i = g_nslow++ % 16; g_slow[i].at = from; g_slow[i].ms = t - from; g_slow[i].what = what; snprintf(g_slow[i].q, sizeof g_slow[i].q, "%.20s", q);
}
#define SLOW(n) do { slow(n, s0, ""); s0 = now_ms(); } while (0)
static void tick(void) { unsigned s0 = now_ms();
    remember_step(); SLOW(0);
    if ((on_god || on_health) && !player()) { note(0, g_p.health); if (same_other()) note(1, g_q.health); } SLOW(1);
    if (on_god) { god(1); tank(1); } SLOW(2);
    if (on_health) heal(); SLOW(3);
    if (on_stamina) stamina(1); SLOW(4);
    if (on_focus) focus(1); SLOW(5);
    if (on_car && !care_live()) { guard(1); if (!g_carflag) car(1); } SLOW(6);
    if (on_ammo) ammo(1); SLOW(7);
    if (on_carry) carry(1); SLOW(8);
    sp_step(); if (on_law || (on_wanted && !pol_live())) law();
    SLOW(9);
    if (on_flip) flip(); SLOW(10);
    if (on_nitro) nitro_step(); SLOW(11);
    if (on_fuel) { static unsigned last; unsigned t = now_ms(); if (t - last >= 500) { last = t; fuel(1); } } SLOW(12);
    if (on_track) { static unsigned last; unsigned t = now_ms(); if (t - last >= 250) { last = t; track(1); } } SLOW(13);
    if (on_unlock) { static unsigned last; unsigned t = now_ms(); if (t - last >= 300) { last = t; unlock(1); } } SLOW(14);
    if (on_power || power_held()) { static unsigned last; unsigned t = now_ms(); if (t - last >= 300) { last = t; power_step(); } } SLOW(15);
    if (g_nextn) next_step(); SLOW(16);
    lists_once(); if (g_want || g_lst >= 0) want_step(); SLOW(17);
    drv_see(); if (g_br.car) bring_step(); SLOW(18);
    if (g_sw.t0) sw_step(); SLOW(19);
    if (g_ca.phase) call_step(); SLOW(20);
    if (on_relfix) { static unsigned last; unsigned t = now_ms(); if (t - last >= 1000) { last = t; rel_hold(); } } SLOW(21);
    if (g_look) { uint64_t car = 0; if (rd(g_base + CAR_PTR, &car, 8) || car != g_lookcar) look_off(); } SLOW(22);
    if (on_wanted && !pol_live()) { no_wanted(); search_off(); } SLOW(23);
    if (on_profile) { static unsigned last; unsigned t = now_ms(); if (t - last >= 500) { last = t; profile(1); } } SLOW(24);
    if (on_freeze) freeze(1); SLOW(25);
    if (on_season) season(1); SLOW(26);
    if (on_pic) { static unsigned last; unsigned t = now_ms(); if (t - last >= 30) { last = t; pic_set(on_pic); } } SLOW(27);
    if (on_vig || on_pic || g_fxon) { static unsigned last; unsigned t = now_ms(); if (t - last >= 1000) { last = t; fx_set(fx_want(on_pic)); } } SLOW(28); /* only does something after the game was started again */
    if (on_money) money(); SLOW(29);
    mandy_step(); SLOW(30);
    SLOW(31);
    scan_step(); ward_tick(); SLOW(32);
    if (g_watch > 0) police_again(); SLOW(33);
    if (g_fill && !player()) { int64_t n; if (!wallet(&n)) cash(WAL_MAX); } SLOW(34);
}
/* writes a byte back unchanged: proves the write path without changing anything */
static int selftest(void) {
    uint8_t a; if (player() || rd(g_p.flags + GOD_A, &a, 1)) return -1;
    return wr(g_p.flags + GOD_A, &a, 1);
}
static void reply(int fd, const char *type, const char *b, size_t n) {
    char h[256]; int l = snprintf(h, sizeof h, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", type, n);
    if (send(fd, h, (size_t)l, 0) != l) return;
    unsigned from = now_ms(); while (n && now_ms() - from < 10000) { ssize_t k = send(fd, b, n, 0); if (k <= 0) return; b += k; n -= (size_t)k; }
}
#include "outfits.h"
static uint32_t kom_place(int w, const uint32_t part[2]) { /* where on the body a part that is on now sits; 0 when it cannot be read */
    other(); const Char *q = 0; uint64_t c, g[19], it; uint32_t n, v[4];
    if (g_p.ped && is_lucia(&g_p) == w) q = &g_p; else if (same_other() && is_lucia(&g_q) == w) q = &g_q;
    if (!q || !(c = component(q->ped, q->id, 7, VT_WORN, 0x200)) || rd(c + 0x160, &n, 4) || n < 1 || n > 57 || rd(c + 0x168, g, 8 * ((n + 2) / 3))) return 0;
    for (uint32_t i = 0; i < n; i++) if (heap(g[i / 3], 0x80) && !rd(g[i / 3] + 8 + 40 * (i % 3), &it, 8) && heap(it, 0x20) && !rd(it, v, 16) && v[0] == part[0] && v[1] == part[1]) return v[3];
    return 0;
}
#include "kombin.h"
#include "dolap.h"
#include "giy.h"
static int cmd(int fd, const char *c, int *pres, int *pquit) { /* 0 done, 1 answered already, -1 no such command */
    int res = 0, quit = 0;
    if (!strncmp(c, "god/1 ", 6)) { res = god(1); on_god = res >= 0; if (on_god) res |= tank(1); }
    else if (!strncmp(c, "god/0 ", 6)) { on_god = 0; res = god(0) | tank(0); }
    else if (!strncmp(c, "ammo/1 ", 7)) { res = ammo(1); on_ammo = res >= 0; }
    else if (!strncmp(c, "ammo/0 ", 7)) { on_ammo = 0; res = ammo(0); }
    else if (!strncmp(c, "carry/1 ", 8)) { res = carry(1); on_carry = res >= 0; }
    else if (!strncmp(c, "carry/0 ", 8)) { on_carry = 0; res = carry(0); }
    else if (!strncmp(c, "look/", 5) && c[5] >= '0' && c[5] <= '5' && c[6] == ' ') res = look(c[5] - '0');
    else if (!strncmp(c, "law/2 ", 6)) law();
    else if (!strncmp(c, "law/1 ", 6)) on_law = 1;
    else if (!strncmp(c, "law/0 ", 6)) on_law = 0;
    else if (!strncmp(c, "tp/", 3)) res = tp_test(c + 3);
    else if (!strncmp(c, "spot ", 5)) { res = here(g_spot); g_spotok = !res; }
    else if (!strncmp(c, "spotgo ", 7)) res = g_spotok ? go_me(g_spot, 1, 1e9f) : -1;
    else if (!strncmp(c, "mark ", 5)) res = go_mark();
    else if (!strncmp(c, "alone/", 6)) on_alone = c[6] == '1';
    else if (!strncmp(c, "goal ", 5)) res = go_goal();
    else if (!strncmp(c, "ahead ", 6)) res = go_ahead();
    else if (!strncmp(c, "ride/", 5)) res = ride_ask(c[5] == '1');
    else if (!strncmp(c, "place/", 6)) res = go_place(c + 6);
    else if (!strncmp(c, "be/", 3)) res = ki_ask(strtoull(c + 3, NULL, 16), KI_BE);
    else if (!strncmp(c, "beside/", 7)) res = ki_ask(strtoull(c + 7, NULL, 16), KI_BESIDE);
    else if (!strncmp(c, "self ", 5)) res = ki_ask(0, KI_SELF);
    else if (!strncmp(c, "guns ", 5) || !strncmp(c, "guns/", 5)) res = guns_ask(c + 4);
    else if (!strncmp(c, "repair ", 7)) res = fix_ask();
    else if (!strncmp(c, "clip/key/", 9)) { g_clip.keys = (unsigned)atoi(c + 9) & 63; g_clip.key_t = now_ms(); reply(fd, "application/json", "{}", 2); return 1; }
    else if (!strncmp(c, "clip/1 ", 7)) res = clip_on();
    else if (!strncmp(c, "clip/0 ", 7)) res = clip_off();
    else if (!strncmp(c, "back ", 5)) { float w[3]; memcpy(w, g_last, 12); res = g_lastok ? go_to(w) : -1; }
    else if (!strncmp(c, "go/", 3)) { int v[3]; float w[3]; if (sscanf(c + 3, "%d/%d/%d", v, v + 1, v + 2) == 3) { for (int i = 0; i < 3; i++) w[i] = (float)v[i]; res = go_to(w); } else res = -1; }
    else if (!strncmp(c, "cp/", 3)) res = cp_test(c + 3);
    else if (!strncmp(c, "roll ", 5)) g_roll = on_flip;
    else if (!strncmp(c, "rollo ", 6)) { if (on_flip && !g_testcar && (g_testcar = still_car())) g_testroll = 1; } /* the same on an empty vehicle */
    else if (!strncmp(c, "flip/1 ", 7)) on_flip = 1;
    else if (!strncmp(c, "flip/0 ", 7)) on_flip = 0;
    else if (!strncmp(c, "car/1 ", 6)) { on_car = 1; g_rm.why = 0; guard(1); res = car(1); }
    else if (!strncmp(c, "car/0 ", 6)) { on_car = 0; guard(0); guard_sweep(); }
    else if (!strncmp(c, "focus/1 ", 8)) { on_focus = 1; res = focus(1); }
    else if (!strncmp(c, "focus/0 ", 8)) { on_focus = 0; res = focus(0); }
    else if (!strncmp(c, "stamina/1 ", 10)) { on_stamina = 1; res = stamina(1); }
    else if (!strncmp(c, "stamina/0 ", 10)) { on_stamina = 0; res = stamina(0); }
    else if (!strncmp(c, "health/1 ", 9)) { on_health = 1; res = heal(); }
    else if (!strncmp(c, "health/0 ", 9)) on_health = 0;
    else if (!strncmp(c, "cool/1 ", 7)) res = cool(1);
    else if (!strncmp(c, "cool/2 ", 7)) res = cool(2);
    else if (!strncmp(c, "cool/3 ", 7)) res = cool(3);
    else if (!strncmp(c, "cool/4 ", 7)) res = cool(4);
    else if (!strncmp(c, "cool/8 ", 7)) res = cool(8);
    else if (!strncmp(c, "cool/16 ", 8)) res = cool(16);
    else if (!strncmp(c, "cool/31 ", 8)) res = cool(31);
    else if (!strncmp(c, "wanted/1 ", 9)) { on_wanted = 1; g_rm.why = 0; res = no_wanted(); }
    else if (!strncmp(c, "wanted/0 ", 9)) on_wanted = 0;
    else if (!strncmp(c, "profile/1 ", 10)) { res = profile(1); on_profile = res >= 0; }
    else if (!strncmp(c, "profile/0 ", 10)) on_profile = 0;
    else if (!strncmp(c, "prof/", 5) && (c[5] == '1' || c[5] == '2') && c[6] == '/' && c[7] >= '1' && c[7] <= '5' && c[8] == ' ') { /* who, then which */
        int w = c[5] - '1', was = g_pt[w]; g_pt[w] = c[7] - '1'; res = profile(w + 2); if (res < 0) g_pt[w] = was; prof_save();
    }
    else if (!strncmp(c, "police ", 7)) res = police();
    else if (!strncmp(c, "mandy/1 ", 8)) { res = mandy(1); if (!res) on_mandy = 1; else if (on_mandy == 1) on_mandy = 0; }
    else if (!strncmp(c, "mandy/0 ", 8) || !strncmp(c, "valentina/0 ", 12)) { on_mandy = 0; res = mandy(0); }
    else if (!strncmp(c, "valentina/1 ", 12)) { res = on_naked[1] && naked_who(1, 0) < 0 ? -1 : mandy(2); if (!res) on_mandy = 2; else if (on_mandy == 2) on_mandy = 0; }
    else if (!strncmp(c, "naked/", 6) && (c[6] == '0' || c[6] == '1') && c[7] == '/' && (c[8] == '0' || c[8] == '1') && c[9] == ' ') res = naked_who(c[6] - '0', c[8] - '0');
    else if (!strncmp(c, "naked/1 ", 8)) res = naked(1);
    else if (!strncmp(c, "naked/0 ", 8)) res = naked(0);
    else if (!strncmp(c, "robe/", 5) && c[5] >= '0' && c[5] <= '7' && c[6] == ' ') res = robe(c[5] - '0');
    else if (!strncmp(c, "out/", 4)) { /* which (90 all of Jason's, 91 all of Lucia's), then 1 or 0 */
        char *e; unsigned long k = strtoul(c + 4, &e, 10); res = -1; g_oerr = 0;
        if (e != c + 4 && *e == '/' && (e[1] == '0' || e[1] == '1') && e[2] == ' ') res = k == 90 || k == 91 ? out_all((int)k - 90, e[1] - '0') : k < NO ? outfit((int)k, e[1] - '0') : -1;
    }
    else if (!strncmp(c, "kom/wear/", 9)) res = giy_cmd(c + 9);
    else if (!strncmp(c, "kom/", 4)) res = kom_cmd(c + 4);
    else if (!strncmp(c, "door/", 5)) { /* what the character leaves home in: one of the outfits, 90 Jason's everyday clothes, 91 Lucia's */
        char *e; unsigned long k = strtoul(c + 5, &e, 10); res = e == c + 5 || *e != ' ' ? -1 : k == 90 || k == 91 ? door(-1, (int)k - 90) : k < NO ? door((int)k, 0) : -1;
    }
    else if (!strncmp(c, "find ", 5)) { g_wal = 0; }
    else if (!strncmp(c, "cash ", 5)) res = cash(WAL_MAX);
    else if (!strncmp(c, "bank/max ", 9)) res = bank_full();
    else if (!strncmp(c, "bank/", 5)) res = bank((int64_t)strtoul(c + 5, NULL, 10));
    else if (!strncmp(c, "rel/", 4) && c[4] >= '1' && c[4] <= '4' && c[5] == ' ') { res = rel_set(c[4] - '0'); if (res >= 0) { g_relw = c[4] - '0'; prof_save(); } }
    else if (!strncmp(c, "relfix/1 ", 9)) { Rel r; if (fd >= 0) g_relw = rel_read(&r) ? r.grade + 1 : 0; on_relfix = 1; prof_save(); }
    else if (!strncmp(c, "relfix/0 ", 9)) on_relfix = 0;
    else if (!strncmp(c, "fuel/1 ", 7)) { on_fuel = 1; fuel(1); }
    else if (!strncmp(c, "fuel/0 ", 7)) on_fuel = 0;
    else if (!strncmp(c, "drain ", 6)) { on_fuel = 0; fuel(2); res = g_tank >= 0.f && g_tank < 0.01f ? 0 : -1; }
    else if (!strncmp(c, "nitfit ", 7) || !strncmp(c, "nitfit/1 ", 9)) { power_off(); res = nitro_fit(1) == 1 ? 0 : -1; }
    else if (!strncmp(c, "nitfit/0 ", 9)) { power_off(); res = nitro_out(); }
    else if (!strncmp(c, "track/1 ", 8)) { on_track = 1; track(1); }
    else if (!strncmp(c, "track/0 ", 8)) on_track = 0;
    else if (!strncmp(c, "unlock/1 ", 9)) { on_unlock = 1; unlock(2); }
    else if (!strncmp(c, "unlock/0 ", 9)) on_unlock = 0;
    else if (!strncmp(c, "bring/", 6)) res = bring((uint32_t)strtoul(c + 6, NULL, 10));
    else if (!strncmp(c, "callgo/1 ", 9)) res = park_go();
    else if (!strncmp(c, "call/", 5)) { uint32_t m = (uint32_t)strtoul(c + 5, NULL, 10); res = call_car(m); if (!res && m) g_chg.on = g_chg.last = 0; }
    else if (!strncmp(c, "change/", 7)) res = change((uint32_t)strtoul(c + 7, NULL, 10));
    else if (!strncmp(c, "play/", 5)) res = want_song((uint32_t)strtoul(c + 5, NULL, 10));
    else if (!strncmp(c, "next ", 5)) res = next_song();
    else if (!strncmp(c, "song/", 5)) { char *q; int w = (int)strtol(c + 5, &q, 10); double lead = *q == '/' ? (double)strtol(q + 1, &q, 10) / 10. : 5.; res = song(w, lead, 1); }
    else if (!strncmp(c, "money/1 ", 8)) { on_money = 1; g_keep = -1; }
    else if (!strncmp(c, "money/0 ", 8)) on_money = 0;
    else if (!strncmp(c, "star/up ", 8)) res = star(1);
    else if (!strncmp(c, "star/down ", 10)) res = star(-1);
    else if (!strncmp(c, "freeze/1 ", 9)) { res = freeze(1); on_freeze = res >= 0; }
    else if (!strncmp(c, "freeze/0 ", 9)) { on_freeze = 0; res = freeze(0); }
    else if (!strncmp(c, "power1/1 ", 9)) res = power(1);
    else if (!strncmp(c, "power2/1 ", 9)) res = power(2);
    else if (!strncmp(c, "power1/0 ", 9) || !strncmp(c, "power2/0 ", 9)) res = power(0);
    else if (!strncmp(c, "nitro/1 ", 8)) { on_nitro = 1; g_nit = -1.f; }
    else if (!strncmp(c, "nitro/0 ", 8)) on_nitro = 0;
    else if (!strncmp(c, "nitro", 5)) res = nitro_size(c + 5);
    else if (!strncmp(c, "shop ", 5)) res = go_shop();
    else if (!strncmp(c, "vig/1 ", 6)) res = vig_sw(1);
    else if (!strncmp(c, "vig/0 ", 6)) res = vig_sw(0);
    else if (!strncmp(c, "dof/1 ", 6)) res = pic_sw(P_DOF, 1);
    else if (!strncmp(c, "dof/0 ", 6)) res = pic_sw(P_DOF, 0);
    else if (!strncmp(c, "flare/1 ", 8)) res = pic_sw(P_FLARE, 1);
    else if (!strncmp(c, "flare/0 ", 8)) res = pic_sw(P_FLARE, 0);
    else if (!strncmp(c, "season/1 ", 9)) { res = season(1); on_season = res >= 0; }
    else if (!strncmp(c, "season/0 ", 9)) { on_season = 0; res = season(0); }
    else if (!strncmp(c, "time/", 5) && c[5] >= '0' && c[5] <= '2' && c[6] >= '0' && c[6] <= '9' && c[7] == ' ') res = set_hour((c[5] - '0') * 10 + c[6] - '0');
    else if (!strncmp(c, "heal ", 5)) res = heal();
    else if (!strncmp(c, "selftest ", 9)) res = selftest();
    else if (!strncmp(c, "swap ", 5)) { guard(0); ammo(0); carry(0); call_end(); on_power = 0; power_off(); g_want = 0; if (g_lst >= 0 && !lists(g_lst, 0)) g_lst = -1; clip_off(); walk_end(); look_off(); robe(0); naked_off(); on_nitro = on_flip = on_ammo = on_carry = on_god = on_health = on_stamina = on_wanted = on_focus = on_car = on_profile = on_relfix = on_fuel = on_track = on_unlock = on_freeze = on_money = 0; if (on_season) season(0); on_season = 0; pic_end(); quit = 1; } /* a new version takes over: leave everything as it is */
    else if (!strncmp(c, "quit ", 5)) { call_end(); on_power = 0; power_off(); g_want = 0; if (g_lst >= 0 && !lists(g_lst, 0)) g_lst = -1; clip_off(); walk_end(); look_off(); robe(0); naked_off(); if (on_freeze) freeze(0); if (on_god) { god(0); tank(0); } if (on_stamina) stamina(0); if (on_focus) focus(0); guard(0); ammo(0); carry(0); on_nitro = on_flip = on_ammo = on_carry = 0; on_god = on_health = on_stamina = on_wanted = on_focus = on_car = on_profile = on_relfix = on_fuel = on_track = on_unlock = on_freeze = on_money = 0; if (on_season) season(0); on_season = 0; pic_end(); quit = 1; }
    else if (!strncmp(c, "keep/", 5) && (c[5] == '0' || c[5] == '1') && c[6] == ' ') keep(c[5] == '1');
    else return -1;
    *pres = res; *pquit = quit; return 0;
}
static const char *head(const char *q, const char *name) { /* the value of a header, looked for in the headers alone: what comes after them can be written by any web page */
    const char *end = strstr(q, "\r\n\r\n"), *p = q; size_t n = strlen(name); if (!end) return 0;
    while ((p = strstr(p, "\r\n")) && p < end) { p += 2; if (!strncasecmp(p, name, n) && p[n] == ':') { p += n + 1; while (*p == ' ') p++; return p; } }
    return 0;
}
static int ours(const char *q) { /* a request that changes something: with our header, which a page of another site cannot send, and to an address, not to a name that a site could point here */
    const char *t = head(q, "X-Trainer"), *h = head(q, "Host"); if (!t || strncmp(t, "1\r\n", 3)) return 0;
    if (!h || !strncmp(h, "localhost\r", 10) || !strncmp(h, "localhost:", 10)) return 1;
    size_t n = strspn(h, "0123456789."); return n >= 7 && (h[n] == '\r' || (h[n] == ':' && h[n + 1 + strspn(h + n + 1, "0123456789")] == '\r'));
}
static int list_in(int fd, const char *q, size_t n, const char *file) { /* POST /api/places, /api/people: a list, kept on the console; 0 kept */
    char tmp[80]; const char *b = strstr(q, "\r\n\r\n"), *z = head(q, "Content-Length"); unsigned from = now_ms(); size_t want, have; int d, bad; static char l[400000];
    if (!b || !z || !ours(q) || (want = strtoul(z, NULL, 10)) < 2 || want >= sizeof l) return -1;
    b += 4; have = n - (size_t)(b - q); if (have > want) return -1; memcpy(l, b, have);
    while (have < want) { ssize_t k = now_ms() - from > 5000 ? -1 : recv(fd, l + have, want - have, 0); if (k <= 0) return -1; have += (size_t)k; }
    if (l[0] != '[' || l[want - 1] != ']' || snprintf(tmp, sizeof tmp, "%s.yeni", file) >= (int)sizeof tmp || (d = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) return -1;
    bad = write(d, l, want) != (ssize_t)want; bad |= close(d); if (bad || rename(tmp, file)) { unlink(tmp); return -1; } return 0;
}
static char g_req[24];
static int serve(int fd) {
    char q[2048], out[4096], lg[700]; size_t n = 0; int quit = 0, res = 0;
    struct timeval tv = {1, 0}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    unsigned from = now_ms(); while (n < sizeof q - 1 && now_ms() - from < 2000) { ssize_t k = recv(fd, q + n, sizeof q - 1 - n, 0); if (k <= 0) break; n += (size_t)k; q[n] = 0; if (strstr(q, "\r\n\r\n")) break; }
    q[n] = 0; snprintf(g_req, sizeof g_req, "%.20s", q);
    if (!strncmp(q, "GET /api/slow ", 14)) { int m = snprintf(out, sizeof out, "now %u maps %u %u %u other %u %u %u\n", now_ms(), g_cost[0][0], g_cost[0][1], g_cost[0][2], g_cost[1][0], g_cost[1][1], g_cost[1][2]); for (unsigned i = g_nslow > 16 ? g_nslow - 16 : 0; i < g_nslow; i++) { char *c = g_slow[i % 16].q; for (; *c; c++) if (*c < 32) *c = 32; m += snprintf(out + m, sizeof out - (size_t)m, "%u %u ms %d %s\n", g_slow[i % 16].at, g_slow[i % 16].ms, g_slow[i % 16].what, g_slow[i % 16].q); } reply(fd, "text/plain", out, (size_t)m); return 0; }
    if (!strncmp(q, "GET / ", 6)) { reply(fd, "text/html; charset=utf-8", PAGE, sizeof PAGE - 1); return 0; }
    if (!strncmp(q, "GET /api/songs ", 15)) { reply(fd, "application/json; charset=utf-8", SONGS, sizeof SONGS - 1); return 0; }
    if (!strncmp(q, "GET /api/cars ", 14)) { static char l[12000]; reply(fd, "application/json; charset=utf-8", l, (size_t)cars_json(l, sizeof l)); return 0; }
    if (!strncmp(q, "GET /api/guns ", 14)) {
        static char l[6000]; int m = snprintf(l, sizeof l, "{\"k\":["); for (size_t i = 0; i < sizeof GUNK / sizeof *GUNK; i++) m += snprintf(l + m, sizeof l - (size_t)m, "%s\"%s\"", i ? "," : "", GUNK[i]);
        m += snprintf(l + m, sizeof l - (size_t)m, "],\"g\":["); for (int i = 0; i < GUNN; i++) m += snprintf(l + m, sizeof l - (size_t)m, "%s[\"%08X\",\"%s\",%d,%d]", i ? "," : "", GUNL[i].h, GUNL[i].name, GUNL[i].kind, GUNL[i].best);
        m += snprintf(l + m, sizeof l - (size_t)m, "]}"); reply(fd, "application/json; charset=utf-8", l, (size_t)m); return 0;
    }
    if (!strncmp(q, "GET /api/kombin ", 16)) { static char l[24000]; player(); reply(fd, "application/json; charset=utf-8", l, (size_t)kom_json(l, sizeof l)); return 0; }
    if (!strncmp(q, "GET /api/giysiler ", 18)) { reply(fd, "application/json; charset=utf-8", GIYSI, sizeof GIYSI - 1); return 0; }
    if (!strncmp(q, "GET /api/dolap/", 15) && (q[15] == '0' || q[15] == '1') && q[16] == ' ') { static char l[24000]; reply(fd, "application/json; charset=utf-8", l, (size_t)dolap_json(q[15] - '0', l, sizeof l)); return 0; }
    if (!strncmp(q, "POST /api/places ", 17) || !strncmp(q, "POST /api/people ", 17)) { int r = list_in(fd, q, n, q[11] == 'l' ? PLACE_FILE : PEOPLE_FILE); reply(fd, "application/json; charset=utf-8", r ? "{\"res\":-1}" : "{\"res\":0}", r ? 10 : 9); return 0; }
    if (!strncmp(q, "GET /api/places ", 16) || !strncmp(q, "GET /api/people ", 16)) { /* the list is not part of the trainer: it is there or not */
        static char l[400000]; int d = open(q[10] == 'l' ? PLACE_FILE : PEOPLE_FILE, O_RDONLY); ssize_t n = d < 0 ? 0 : read(d, l, sizeof l); if (d >= 0) close(d);
        if (n < 2 || n == (ssize_t)sizeof l) { memcpy(l, "[]", 2); n = 2; } reply(fd, "application/json; charset=utf-8", l, (size_t)n); return 0;
    }
    if (!strncmp(q, "GET /api/models ", 16)) { static char l[24000]; reply(fd, "application/json; charset=utf-8", l, (size_t)models_json(l, sizeof l)); return 0; }
    if (!strncmp(q, "GET /api/copies ", 16)) { int m = 0; for (int i = 0; i < g_ncp && m < 3300; i++) m += snprintf(out + m, sizeof out - (size_t)m, "%d %x+%x+%x %d %llx\n", i, g_cp[i].k, g_cp[i].a, g_cp[i].b, g_cp[i].loc, (unsigned long long)g_cp[i].at); reply(fd, "text/plain", out, (size_t)m); return 0; }
    if (!strncmp(q, "POST /api/", 10)) {
        if (!ours(q)) return 0;
        int r = cmd(fd, q + 10, &res, &quit); if (r) return 0; remember_cmd(q + 10, quit);
    } else if (strncmp(q, "GET /api/state ", 15)) return 0;
    player(); Attr h, h2, t; other(); uint32_t w[2] = {0, 0};
    if (attr_read(g_p.health, &h)) h.cur = h.max = 0;
    if (!same_other() || attr_read(g_q.health, &h2)) h2.cur = h2.max = 0;
    if (attr_read(g_p.stamina, &t)) t.cur = t.max = 0;
    float fo[4] = {0, 0, 0, 0}; uint64_t fob[2]; Attr fa; if (!focus_objs(fob) && !attr_read(fob[0] + 8, &fa)) { fo[0] = fa.max; fo[3] = fa.cur; }
    if (g_p.wanted) rd(g_p.wanted + WANTED, w, 8);
    if (!on_car || g_carflag) car(0);
    if (!on_profile) profile(0);
    int64_t wn = -1; mandy(-1); robe(-1); int oat[NO]; out_look(oat); Rel rel; rel_read(&rel); if (!on_fuel) fuel(0); track(on_track); if (!on_unlock) unlock(0); g_radio = !song(-1, 0, 0);
    int ng = 0; for (int k = 0; k < GUARD; k++) ng += g_guard[k].rec != 0;
    int32_t cp[2] = {0, 0}; int ik = inv_find(); uint8_t av = 0, pv = 0;
    if (ik >= 0) { rd(g_inv[ik].inv + INV_CAP, cp, 8); rd(g_inv[ik].inv + INV_AMMO, &av, 1); rd(g_inv[ik].pedc + PEDC_AMMO, &pv, 1); }
    int ll = 0; lg[0] = 0;
    for (unsigned i = g_nlog > 12 ? g_nlog - 12 : 0; i < g_nlog && ll < (int)sizeof lg - 60; i++)
        ll += snprintf(lg + ll, sizeof lg - (size_t)ll, "%s[%u,%u,%.1f,%.1f]", ll ? "," : "", g_log[i % 12].ms, g_log[i % 12].who, (double)g_log[i % 12].a, (double)g_log[i % 12].b);
    uint64_t nc; float nit; int nb; nitro_at(&nc, &nit, &nb);
    bank_see();
    int l = snprintf(out, sizeof out, "{\"msg\":\"%s\",\"pid\":%d,\"ready\":%d,\"res\":%d,\"god\":%d,\"god_live\":%d,\"health\":%d,\"hp\":%.1f,\"hp_max\":%.1f,\"hp2\":%.1f,\"hp2_max\":%.1f,\"hits\":[%u,%u],\"low\":[%.1f,%.1f],\"inv\":[%d,%d],\"ammo\":%d,\"ammo_live\":%d,\"carry\":%d,\"cap\":%d,\"guard\":%d,\"lost\":%u,\"kept\":%u,\"lent\":%u,\"lentbad\":%u,\"donors\":%u,\"law\":%d,\"laws\":%d,\"lawlive\":%d,\"rolls\":%d,\"testup\":%.2f,\"solv\":%d,\"look\":%d,\"flip\":%d,\"flips\":%u,\"flipok\":%u,\"upz\":%.2f,\"car_flag\":%d,\"car\":%d,\"in_car\":%d,\"car_rec\":%d,\"dmg\":[%.4f,%.4f,%.4f],\"peak\":[%.4f,%.4f,%.4f],\"fixes\":%u,\"focus\":%d,\"fo\":%.1f,\"fo_max\":%.1f,\"stamina\":%d,\"st\":%.1f,\"st_max\":%.1f,\"wanted\":%d,\"stars\":%u,\"points\":%u,\"writes\":%u,\"fail\":%u,\"rc\":%d,\"profile\":%d,\"score\":[%.2f,%.2f],\"tstate\":[%d,%d],\"profiles\":%u,\"pt\":[%d,%d],\"rel\":[%d,%d,%d,%d,%d],\"relfix\":%d,\"relw\":%d,\"fuel\":%d,\"tank\":%.3f,\"fills\":%u,\"track\":%d,\"trk\":%d,\"trkoff\":%d,\"unlock\":%d,\"locked\":%d,\"opened\":%u,\"call\":[%d,%d,%u,%d,%u,%d],\"made\":[%d,%d],\"guns\":[%d,%d,%u],\"power\":[%d,%d],\"radio\":%d,\"next\":%d,\"want\":%d,\"wtry\":%d,\"wres\":%d,\"station\":%d,\"lst\":%d,\"nitfit\":%d,\"freeze\":%d,\"clock\":[%d,%d],\"scan\":%d,\"heat\":%d,\"cash\":%lld,\"bank\":[%lld,%lld],\"chg\":[%d,%d,%d,%d],\"money\":%d,\"walfix\":%u,\"go\":[%d,%d,%d,%d],\"goal\":%d,\"alone\":%d,\"ride\":[%d,%d],\"wear\":[%d,%d],\"who\":[%d,%d,%d,\"%016llx\"],\"spot\":%d,\"back\":%d,\"mark\":%d,\"empty\":%d,\"fill\":%d,\"robe\":%d,\"out\":[%d,%d,%d,%d],\"door\":[%d,%d],\"worn\":%d,\"clip\":%d,\"season\":%d,\"season_now\":%d,\"vig\":%d,\"dof\":%d,\"flare\":%d,\"pic_now\":[%.2f,%.1f,%.2f],\"mix\":%d,\"room\":%d,\"head\":%d,\"near\":%d,\"walk\":%d,\"mandy\":%d,\"valentina\":%d,\"naked\":%d,\"nitro\":%d,\"nitro2\":%d,\"nitro5\":%d,\"nitro10\":%d,\"nitro_x\":%d,\"nitro_now\":%.3f,\"nitro_back\":%.3f,\"dent\":%.4f,\"keep\":%u,\"pend\":%d,\"crash\":%u,\"last\":\"%s\",\"armed\":%u,\"hist\":%u,\"now\":%u,\"log\":[%s]}",
                     g_msg, (int)g_pid, g_p.flags != 0, res, on_god, dflag_on(&g_p), on_health, (double)h.cur, (double)h.max, (double)h2.cur, (double)h2.max, g_hits[0], g_hits[1], (double)g_low[0], (double)g_low[1], dflag_on(&g_p), same_other() && dflag_on(&g_q), on_ammo, (av & 1) && (pv & 8), on_carry, (int)cp[0], ng, g_lost, g_kept, g_lent, g_lentbad, g_donors, on_law, g_laws, g_lawlive, g_rolls, g_testcar ? (double)g_test.upz : 2.0, g_solvok, g_look, on_flip, g_flips, g_flipok, (double)g_upz, g_carflag, on_car, g_car != 0, g_row != 0, (double)g_dmg[0], (double)g_dmg[1], (double)g_dmg[2], (double)g_peak[0], (double)g_peak[1], (double)g_peak[2], g_fix, on_focus, (double)fo[3], (double)fo[0], on_stamina, (double)t.cur, (double)t.max, on_wanted, w[1], w[0], g_writes, g_fail, g_rc, on_profile, (double)g_score[0], (double)g_score[1], (int)g_tstate[0], (int)g_tstate[1], g_profiles, g_pt[0], g_pt[1], rel.points, rel.grade, rel.low, rel.high, rel.lock, on_relfix, g_relw, on_fuel, (double)g_tank, g_fills, on_track, g_trk, g_trkoff, on_unlock, g_lockn, g_opened, g_ca.phase, g_ca.res, g_ca.want, g_ca.seen, g_ca.n, (int)g_ca.d, g_mk.why, pol_live() | care_live() << 1 | god_live() << 2, g_wp.guns, g_wp.done, g_wp.n, on_power, power_ok(), g_radio, g_nextn > 0, (int)g_want, g_wtry, g_wres, station(), g_lst, nitro_fit(0), on_freeze, clock_ok() ? (int)g_clock[4] : -1, (int)g_clock[5], g_scan, g_heat, (long long)(wallet(&wn) ? -1 : wn), (long long)g_bank, (long long)g_bankmax, g_chg.on, g_chg.last, g_chg.why, g_drv.pid == g_pid && g_drv.car != 0, on_money, g_walfix, g_go.quiet ? 0 : g_go.phase, g_go.tries, g_goes, g_goback, goal_there(), on_alone, g_ri.st, g_ri.res, g_ki.mode == KI_WEAR ? g_ki.st : 0, g_giy.res, g_ki.mode == KI_WEAR ? 0 : g_ki.st, g_ki.res, g_ki.pid == g_pid && (g_ki.lead[0] || g_ki.lead[1]), (unsigned long long)g_ki.now, g_spotok, g_lastok, !marker((float[3]){0}), g_empty, g_fill, on_naked[naked_cur()] ? 7 : g_robe, g_out, g_ofree[0], g_ofree[1], g_out < 0 && g_wardat ? 4 : g_oerr, g_out < 0 ? -2 : g_door[0], g_out < 0 ? -2 : g_door[1], g_worn, g_clip.on, on_season, g_season, on_vig, !!(on_pic & P_DOF), !!(on_pic & P_FLARE), (double)pic_now(746), (double)pic_now(672), (double)pic_now(833), g_mix, g_room, g_head, g_ready, g_nwalk, g_mandy == 1, g_mandy == 2, on_naked[0] | on_naked[1] << 1, on_nitro, on_nitro && g_nitx == 2, on_nitro && g_nitx == 5, on_nitro && g_nitx == 10, g_nitx, (double)nit, (double)g_nitback, (double)dent(), g_pr.keep, __builtin_popcount(g_pend), g_pr.crash, g_pr.last >= 0 && g_pr.last < NSW ? SW[g_pr.last].name : "", g_pr.armed, g_pr.hist, now_ms(), lg);
    if (l > (int)sizeof out - 1) l = (int)sizeof out - 1;
    reply(fd, "application/json", out, (size_t)l);
    return quit;
}
static int allowed(int fd, uint32_t ip) { /* only the console itself and the /24 it was reached on: the home network, whatever its numbers are */
    struct sockaddr_in me; socklen_t l = sizeof me; ip = ntohl(ip);
    if (getsockname(fd, (struct sockaddr *)&me, &l) || me.sin_family != AF_INET) return 0;
    return ip == INADDR_LOOPBACK || !((ip ^ ntohl(me.sin_addr.s_addr)) & 0xFFFFFF00u);
}
static void stop_old(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0); struct sockaddr_in a; char b[1024];
    memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s < 0) return;
    if (!connect(s, (struct sockaddr *)&a, sizeof a)) {
        static const char r[] = "POST /api/quit HTTP/1.1\r\nX-Trainer: 1\r\n\r\n";
        if (send(s, r, sizeof r - 1, 0) > 0) while (recv(s, b, sizeof b, 0) > 0) { }
        close(s); usleep(500000); return;
    }
    close(s);
}
/* Rest mode takes the page's socket away and lets the program run on: it was then out of reach with everything still on, and the next
 * trainer found nobody to stop, so what was switched off there was switched on again here. So the page is looked at from inside and
 * opened again, and the number of the trainer started last lies in a file: one that finds another number there goes. */
/* page: from here */
#define MINE_FILE "/data/gta6-trainer.pid"
static int page_open(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0), one = 1; struct sockaddr_in a; if (s < 0) return -1;
    memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_ANY);
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 8)) { close(s); return -1; }
    return s;
}
static int page_dead(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0), bad; struct sockaddr_in a; if (s < 0) return 0;
    memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    fcntl(s, F_SETFL, O_NONBLOCK); bad = connect(s, (struct sockaddr *)&a, sizeof a) && errno != EINPROGRESS;
    if (!bad) { struct pollfd p = {s, POLLOUT, 0}; int e = 0; socklen_t l = sizeof e; if (poll(&p, 1, 200) > 0 && !getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &l) && e) bad = 1; }
    close(s); return bad;
}
static void mine(void) { char b[16]; int l = snprintf(b, sizeof b, "%d", (int)getpid()), fd = open(MINE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) return; if (write(fd, b, (size_t)l) != l) unlink(MINE_FILE); close(fd); }
static int newer(void) { char b[16] = ""; int fd = open(MINE_FILE, O_RDONLY); if (fd < 0) return 0; ssize_t k = read(fd, b, sizeof b - 1); close(fd); return k > 0 && atoi(b) > 0 && atoi(b) != (int)getpid(); }
/* page: to here */
int main(void) {
    clock_gettime(CLOCK_MONOTONIC, &g_t0);
    signal(SIGPIPE, SIG_IGN); stop_old();
    int s = page_open(); if (s < 0) { say("GTA6 Trainer: 6171 portu açılamadı"); return 1; }
    mine();
    pref_load(); say("GTA6 Trainer hazır\nTelefondan: http://PS5-IP:6171");
    for (int quit = 0; !quit;) {
        static unsigned seen, tried; unsigned now = now_ms(); int res;
        if (now - seen >= 1000) { seen = now; if (newer()) { cmd(-1, "swap ", &res, &quit); break; } }
        if (now - tried >= 5000) { tried = now; if (page_dead()) { if (s >= 0) close(s); s = page_open(); } }
        struct pollfd p = {s, POLLIN, 0};
        if (poll(&p, 1, g_ca.phase == 1 ? 0 : g_ca.phase == 2 || g_clip.on || g_br.car || g_sw.t0 ? 3 : on_god || on_stamina || on_health || on_wanted || on_focus || on_car || on_ammo || on_carry || on_flip || on_law || on_profile || on_freeze || on_season || on_pic || g_rm.st || g_polask || g_te.st || g_wp.guns || g_ri.st || g_ki.st || g_fixask || on_money || on_mandy || on_nitro || on_fuel || on_relfix || on_track || on_unlock || on_power || power_held() || g_nextn || g_want || g_ca.phase || g_nwalk || g_scan >= 0 || g_watch > 0 || g_tp.on || g_go.phase || g_cpend ? TICK_MS : 2000) > 0) {
            struct sockaddr_in c; socklen_t cl = sizeof c; int fd = accept(s, (struct sockaddr *)&c, &cl);
            if (fd >= 0) { if (allowed(fd, c.sin_addr.s_addr)) { unsigned s0 = now_ms(); quit = serve(fd); slow(100, s0, g_req); } close(fd); }
        }
        tick();
        for (int i = 0; i < 7 && ((g_fast && on_flip) || g_tp.on || g_go.phase || g_cpend || g_clip.on); i++) { usleep(3000); clip_step(); if (g_fast && on_flip) flip(); tp_step(); go_step(); cp_step(); }
    }
    close(s); return 0;
}
