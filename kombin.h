/* The player's own outfits: what is on now is kept in a file, and can take the place of an outfit in the wardrobe's "Saved Outfits".
 * What a character has on is a slot of the wardrobe too: the holder of the list has its key at +0x10 (seen on 2026-12-28: slot 27 for
 * both, and every part of its row was on the body), and its row holds only the clothes, never face or body. The list a slot had before
 * is kept in the same file, before anything is written, so that it can be put back. Needs outfits.h. */
#ifndef KOM_FILE
#define KOM_FILE "/data/gta6-trainer-kombin.bin"
#endif
#define NKOM 16
#define KPART 24
typedef struct { uint32_t used, who, n, part[KPART][3]; char name[40]; } Kom; /* part, library, place (0 not known) */
typedef struct { uint32_t used, n, label, part[64][2], m, now[KPART][2]; } Old; /* what the slot had; now: what was put in its place */
static struct { uint32_t magic, sum; Kom k[NKOM]; Old o[2][10]; } g_kom;
static int g_komread, g_komerr; /* why not: 1 full, 2 worn, 3 no list, 4 nothing to save, 5 wrong table, 6 file, 7 no wardrobe */
static const uint32_t KBODY[] = {0x025F155A, 0x0A10293E, 0x1AA4451F, 0x1FFA54DC, 0x25789079, 0x32FE9E34, 0x38C92BD2, 0x404369B4, 0x4763F298, 0x55A08B23, 0x5D08BCE5, 0x6F26D753, 0x76978833, 0x7D49E472, 0x879757F2, 0x90355D25, 0x97CEA2B6, 0x9B355F82, 0x9BB292B4, 0xAF03009B, 0xAF85056D, 0xB543C553, 0xB9BAB173, 0xBB795106, 0xBDBFEF4D, 0xBF43D9DD, 0xC8C73DA0, 0x9092F625, 0xDDAD5194, 0x4C4ECAE2, 0x6E624BB7, 0x046EB6DA, 0xB7B070C5, 0x3D95302F}; /* Jason without clothes; Lucia is LUCIA */
static uint32_t kom_sum(void) { const uint8_t *p = (const uint8_t *)g_kom.k; uint32_t h = 2166136261u; for (size_t i = 0; i < sizeof g_kom.k + sizeof g_kom.o; i++) h = (h ^ p[i]) * 16777619u; return h; }
static void kom_load(void) {
    if (g_komread) return;
    g_komread = 1; int fd = open(KOM_FILE, O_RDONLY); ssize_t z = 0; if (fd >= 0) { z = read(fd, &g_kom, sizeof g_kom); close(fd); }
    int bad = z != (ssize_t)sizeof g_kom || g_kom.magic != 0x314D4F4Bu || g_kom.sum != kom_sum();
    for (int i = 0; i < NKOM && !bad; i++) bad = g_kom.k[i].who > 1 || g_kom.k[i].n > KPART || g_kom.k[i].name[sizeof g_kom.k[i].name - 1];
    for (int i = 0; i < 20 && !bad; i++) bad = g_kom.o[i / 10][i % 10].n > 64 || g_kom.o[i / 10][i % 10].m > KPART;
    if (bad) { if (fd >= 0) rename(KOM_FILE, KOM_FILE ".bozuk"); memset(&g_kom, 0, sizeof g_kom); }
}
static int kom_store(void) { /* a new file first, so that a cut does not take the old one */
    g_kom.magic = 0x314D4F4Bu; g_kom.sum = kom_sum(); int fd = open(KOM_FILE ".yeni", O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) { g_komerr = 6; return -1; }
    ssize_t z = write(fd, &g_kom, sizeof g_kom); int e = close(fd); if (e || z != (ssize_t)sizeof g_kom || rename(KOM_FILE ".yeni", KOM_FILE)) { g_komerr = 6; return -1; }
    return 0;
}
static int kom_body(uint32_t p) { /* face, hair or body: not clothes */
    for (unsigned i = 0; i < sizeof KBODY / sizeof KBODY[0]; i++) if (KBODY[i] == p) return 1;
    for (unsigned i = 0; i < sizeof LUCIA / sizeof LUCIA[0]; i++) if (LUCIA[i][0] == p) return 1;
    for (unsigned i = 0; i < sizeof MANDY / sizeof MANDY[0]; i++) if (MANDY[i][0] == p) return 1;
    for (unsigned i = 0; i < sizeof VALENTINA / sizeof VALENTINA[0]; i++) if (VALENTINA[i][0] == p) return 1;
    return 0;
}
static int kom_ok(const uint32_t (*p)[3], uint32_t n) { /* a list of clothes: whole codes, none twice, no body part */
    if (!n || n > KPART) return 0;
    for (uint32_t i = 0; i < n; i++) { if (!p[i][0] || !p[i][1] || kom_body(p[i][0])) return 0; for (uint32_t j = 0; j < i; j++) if (p[i][0] == p[j][0]) return 0; }
    return 1;
}
static int kom_at(int w, int off, uint32_t l[64][2], uint32_t *n, uint32_t *key) { /* the clothes of the slot that is named there; needs out_look before */
    uint64_t at; uint32_t m[31][4]; if (ward_list(g_ward[w], &at, m) != w || rd(g_ward[w] + (uint32_t)off, key, 4)) return -1;
    for (int s = 0; s < 31; s++) if (OKEY[s] == *key) {
        int i = (int)(m[s][1] & 0xFFFF); uint16_t age; memcpy(&age, OREC(i) + 0x78, 2);
        return age != m[s][1] >> 16 || OREC(i)[0x7A] != 1 ? -1 : out_list(i, l, n);
    }
    return -1;
}
static int kom_worn(int w, uint32_t l[64][2], uint32_t *n, uint32_t *key) { return kom_at(w, 0x10, l, n, key); } /* what character w has on */
static int kom_new(int w, const char *name, const uint32_t (*p)[3], uint32_t n) {
    int i = 0; if (w < 0 || w > 1 || !kom_ok(p, n)) { g_komerr = 5; return -1; }
    kom_load(); while (i < NKOM && g_kom.k[i].used) i++;
    if (i == NKOM) { g_komerr = 1; return -1; }
    Kom *k = &g_kom.k[i]; memset(k, 0, sizeof *k); k->used = 1; k->who = (uint32_t)w; k->n = n; memcpy(k->part, p, 12 * n);
    snprintf(k->name, sizeof k->name, "%s", name); if (kom_store()) { memset(k, 0, sizeof *k); return -1; }
    return 0;
}
static int kom_save(int w, const char *name) {
    int at[NO]; uint32_t l[64][2], n, key, p[KPART][3]; if (out_look(at) || kom_worn(w, l, &n, &key)) { g_komerr = 7; return -1; }
    if (!n || n > KPART) { g_komerr = 4; return -1; }
    for (uint32_t i = 0; i < n; i++) { if (kom_body(l[i][0])) { g_komerr = 4; return -1; } p[i][0] = l[i][0]; p[i][1] = l[i][1]; p[i][2] = kom_place(w, l[i]); }
    return kom_new(w, name, (const uint32_t (*)[3])p, n);
}
static int kom_del(int i) { kom_load(); if (i < 0 || i >= NKOM || !g_kom.k[i].used) return -1; Kom k = g_kom.k[i]; memset(&g_kom.k[i], 0, sizeof k); if (kom_store()) { g_kom.k[i] = k; return -1; } return 0; }
static int kom_same(int w, int s) { /* is the outfit that was put in this slot still there? the game may take parts out, not add any */
    const Old *o = &g_kom.o[w][s]; uint32_t l[64][2], n; if (!o->used || out_list(g_or[w][s], l, &n) || !n || 2 * n < o->m) return 0;
    for (uint32_t i = 0; i < n; i++) { int in = 0; for (uint32_t j = 0; j < o->m; j++) in |= !memcmp(l[i], o->now[j], 8); if (!in) return 0; }
    return 1;
}
static int kom_write(int to, const uint32_t (*part)[2], uint32_t n) { /* a whole list into a record of the ten; on a failure the old one again */
    uint64_t o[2], p[2]; uint32_t was[64][2], c; memcpy(o, OREC(to) + 0x48, 16); uint32_t room = (uint32_t)o[0]; if (out_list(to, was, &c)) return -1;
    if (!n) return set_count(OADR(to) + 0x4C, 0);
    if (room >= n) {
        int bad = 0; uint32_t i = 0; for (; i < n && !bad; i++) bad = wr(o[1] + 8ull * i, part[i], 8) < 0;
        if (!bad && (c == n || !set_count(OADR(to) + 0x4C, n))) return 0;
        for (uint32_t j = 0; j < i && j < c; j++) wr(o[1] + 8ull * j, was[j], 8);
        set_count(OADR(to) + 0x4C, c); return -1;
    }
    int from = out_free(n); if (from < 0) { g_komerr = 3; return -1; }
    memcpy(p, OREC(from) + 0x48, 16); for (uint32_t i = 0; i < n; i++) if (wr(p[1] + 8ull * i, part[i], 8) < 0) return -1;
    uint8_t now[0x80]; if (rd(OADR(from), now, sizeof now) || memcmp(now + 0x48, p, 16) || now[0x7A]) return -1; /* the game took it meanwhile */
    uint64_t f[2] = {room, o[1]}, t[2] = {(uint64_t)n << 32 | (uint32_t)p[0], p[1]};
    if (set_move(OADR(from), p, f)) { set_move(OADR(from), f, p); return -1; }
    if (set_move(OADR(to), o, t)) { if (!set_move(OADR(to), t, o)) set_move(OADR(from), f, p); return -1; }
    return 0;
}
static int kom_slot(int w, int s) { /* may this slot be written? */
    int at[NO]; uint32_t key; if (w < 0 || w > 1 || s < 0 || s > 9) return -1;
    kom_load(); if (out_look(at) || rd(g_ward[w] + 0x10, &key, 4)) { g_komerr = 7; return -1; }
    if (key == OKEY[OSLOT[s]]) { g_komerr = 2; return -1; }
    return 0;
}
static int kom_put(int i, int s) { /* saved outfit i takes the place of what is in slot s of its character */
    if (i < 0 || i >= NKOM) return -1;
    kom_load(); const Kom *k = &g_kom.k[i]; int w = (int)k->who, at[NO]; if (!k->used || kom_slot(w, s)) return -1;
    uint32_t part[KPART][2]; for (uint32_t j = 0; j < k->n; j++) { part[j][0] = k->part[j][0]; part[j][1] = k->part[j][1]; }
    Old *o = &g_kom.o[w][s], keep_ = *o; int row = g_or[w][s]; uint32_t nm = g_ol[w][s];
    if (!kom_same(w, s)) { memset(o, 0, sizeof *o); if (out_list(row, o->part, &o->n)) { *o = keep_; return -1; } o->label = nm; }
    o->used = 1; o->m = k->n; memcpy(o->now, part, sizeof part); if (kom_store()) { *o = keep_; return -1; }
    if (kom_write(row, (const uint32_t (*)[2])part, k->n)) { int e = g_komerr; *o = keep_; kom_store(); g_komerr = e; return -1; }
    if (!nm) out_name(w, row, 0, 0x65750FB3u); /* an empty slot has no name, and the wardrobe wants one */
    return out_look(at) || !kom_same(w, s) ? -1 : 0;
}
static int kom_back(int w, int s) { /* what the slot had before */
    int at[NO]; if (kom_slot(w, s) || !kom_same(w, s)) return -1;
    Old *o = &g_kom.o[w][s], was = *o; int row = g_or[w][s];
    if (!o->n) { out_look(at); door_look(at); uint32_t d; if (rd(g_ward[w] + 0x14, &d, 4) || (d == OKEY[OSLOT[s]] && door_set(w, ODAILY))) return -1; } /* the door must not lead to an empty slot */
    if (kom_write(row, (const uint32_t (*)[2])o->part, o->n)) return -1;
    if (g_ol[w][s] != was.label) out_name(w, row, g_ol[w][s], was.label);
    memset(o, 0, sizeof *o); kom_store(); return out_look(at);
}
static int kom_door(int w, int s) { /* slot s for the door; 10: the everyday clothes */
    int at[NO]; uint32_t l[64][2], n; if (w < 0 || w > 1 || s < 0 || s > 10) return -1;
    if (out_look(at)) { g_komerr = 7; return -1; }
    if (s < 10) { if (out_list(g_or[w][s], l, &n)) return -1; if (!n) { g_komerr = 4; return -1; } for (uint32_t i = 0; i < n; i++) if (kom_body(l[i][0])) { g_komerr = 5; return -1; } }
    int r = door_set(w, s == 10 ? ODAILY : OKEY[OSLOT[s]]); door_look(at); return r;
}
static int hex(const char **q, int digits, uint32_t *v) {
    *v = 0; for (int i = 0; i < digits; i++) { char c = **q; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (d < 0) return -1; *v = *v << 4 | (uint32_t)d; ++*q; }
    return 0;
}
static int kom_name(const char **q, char o[40]) { /* the name as hex bytes; no control character, quote or backslash, it goes into JSON */
    int n = 0; uint32_t v; while (**q != ' ' && **q != '/') { if (n > 38 || hex(q, 2, &v) || v < 32 || v == 127 || v == '"' || v == 92) return -1; o[n++] = (char)v; }
    o[n] = 0; if (!n) return -1;
    for (int i = 0; i < n;) { uint8_t c = (uint8_t)o[i++]; int m = c < 0x80 ? 0 : c >> 5 == 6 && c > 0xC1 ? 1 : c >> 4 == 14 ? 2 : c >> 3 == 30 ? 3 : -1; if (m < 0) return -1; while (m--) if (((uint8_t)o[i++] & 0xC0) != 0x80) return -1; } /* whole UTF-8 */
    return 0;
}
static int kom_cmd(const char *c) { /* save/who/name  add/who/name/parts  del/i  put/i/slot  back/who/slot  door/who/slot */
    char nm[40]; const char *q; char *e; g_komerr = 0;
    if (!strncmp(c, "save/", 5) || !strncmp(c, "add/", 4)) {
        int add = *c == 'a'; q = c + (add ? 4 : 5); int w = *q++ - '0'; if (w < 0 || w > 1 || *q++ != '/' || kom_name(&q, nm)) { g_komerr = 5; return -1; }
        if (!add) return *q == ' ' ? kom_save(w, nm) : -1;
        uint32_t p[KPART][3], n = 0; if (*q++ != '/') { g_komerr = 5; return -1; }
        while (*q != ' ') { if (n == KPART || hex(&q, 8, &p[n][0]) || hex(&q, 8, &p[n][1]) || hex(&q, 8, &p[n][2])) { g_komerr = 5; return -1; } n++; }
        return kom_new(w, nm, (const uint32_t (*)[3])p, n);
    }
    int put = !strncmp(c, "put/", 4), dr = !strncmp(c, "door/", 5); if (!put && !dr && strncmp(c, "back/", 5) && strncmp(c, "del/", 4)) return -1;
    q = strchr(c, '/') + 1; if (*q < '0' || *q > '9') return -1;
    long a = strtol(q, &e, 10), b; if (*c == 'd' && !dr) return *e == ' ' ? kom_del((int)a) : -1;
    if (*e != '/' || e[1] < '0' || e[1] > '9') return -1;
    b = strtol(e + 1, &e, 10); if (*e != ' ' || a > 99 || b > 99) return -1;
    return dr ? kom_door((int)a, (int)b) : put ? kom_put((int)a, (int)b) : kom_back((int)a, (int)b);
}
static int kom_json(char *o, size_t z) {
    int at[NO], l = 0, ok = !out_look(at); kom_load();
#define KP(...) do { if (l < (int)z) l += snprintf(o + l, z - (size_t)l, __VA_ARGS__); } while (0)
    KP("{\"ok\":%d,\"err\":%d,\"kayit\":[", ok, g_komerr); int f = 0;
    for (int i = 0; i < NKOM; i++) if (g_kom.k[i].used) { const Kom *k = &g_kom.k[i]; KP("%s{\"i\":%d,\"who\":%u,\"ad\":\"%s\",\"p\":[", f++ ? "," : "", i, k->who, k->name); for (uint32_t j = 0; j < k->n; j++) KP("%s\"%08X%08X%08X\"", j ? "," : "", k->part[j][0], k->part[j][1], k->part[j][2]); KP("]}"); }
    KP("],\"yuva\":["); for (int w = 0; w < 2; w++) { KP("%s[", w ? "," : ""); uint32_t key = 0, v[64][2], n; if (ok) rd(g_ward[w] + 0x10, &key, 4);
        for (int s = 0; s < 10 && ok; s++) { if (out_list(g_or[w][s], v, &n)) n = 0; KP("%s{\"n\":%u,\"ad\":\"%08X\",\"deg\":%d,\"ust\":%d}", s ? "," : "", n, g_ol[w][s], kom_same(w, s), key == OKEY[OSLOT[s]]); } KP("]"); }
    KP("],\"ust\":["); for (int w = 0; w < 2; w++) { uint32_t v[64][2], n, key; int c = -1; if (ok && !kom_worn(w, v, &n, &key)) { c = (int)n; for (uint32_t i = 0; i < n; i++) if (kom_body(v[i][0])) c = 0; } KP("%s%d", w ? "," : "", c); }
    KP("]}"); return l < (int)z ? l : (int)z - 1;
#undef KP
}
