/* New outfits in the wardrobe's own "Saved Outfits" page. Each character has a list of 31 slots {slot key, record u16 and its age u16,
 * name, 0} in the heap (found on 2026-12-27, when the player gave an outfit a name): the record is a row of the set table, and the game
 * gives a slot another row when it likes, so the row is always read from there. Ten of the slots are the outfits the player saves. An empty one gets the list of a set nobody uses: such a record keeps its list with a count of 0, so every list still has
 * one owner and it is the game's own memory. The part codes and which slots are listed come from Save Garage (github.com/NotHGM/save-garage,
 * GPL v3); hair and settings without a shape are left out. */
#define NO 20
static const struct { uint8_t who, n; uint32_t part[18][2]; } OUT[NO] = {
    {0, 4, {{0xFE635241, 0x44E21C90}, {0x1AD5FDEA, 0x44E21C90}, {0x44DEC54B, 0x44E21C90}, {0xF9EA65E1, 0x44E21C90}}}, /* 0 J Hazmat tulumu */
    {0, 11, {{0xDD10F442, 0xCF0F312F}, {0x3D087751, 0x44E21C90}, {0xCBAB7572, 0xEBFD59B5}, {0xE3570F00, 0x44E21C90}, {0x8459F6C8, 0x44E21C90}, {0x8F35D980, 0x44E21C90}, {0x659CEB3E, 0x44E21C90}, {0x82C4094B, 0x44E21C90}, {0xB03C9257, 0x44E21C90}, {0x12D3539A, 0x44E21C90}, {0x3023C5CD, 0xC8619955}}}, /* 1 J Kartel soygunu */
    {0, 18, {{0x984FA1BA, 0x44E21C90}, {0x09561C2F, 0x44E21C90}, {0x5EEAFD66, 0xE5B8A1A9}, {0x0516A00E, 0xDD6CF7CC}, {0xC59565E5, 0x07B2E66B}, {0xFBE54587, 0x44E21C90}, {0x12CA5D27, 0x44E21C90}, {0x01258DAB, 0x44E21C90}, {0x4117ED34, 0x44E21C90}, {0xE3305E00, 0x4C281F72}, {0x098E4F2D, 0x79928467}, {0xB83B6662, 0xB84FC004}, {0x01A3201B, 0x44E21C90}, {0xB03C9257, 0x44E21C90}, {0x9405DB29, 0x44E21C90}, {0x3D44B98B, 0x44E21C90}, {0xD1DDD802, 0x44E21C90}, {0xCC274B6C, 0x44E21C90}}}, /* 2 J Asker */
    {0, 6, {{0x5599FB5B, 0x44E21C90}, {0xF6343F87, 0x44E21C90}, {0x7824CA27, 0x44E21C90}, {0x4EFA7DCE, 0x44E21C90}, {0xFFFC9516, 0x3B218482}, {0xC3CFB786, 0xEB7FF01D}}}, /* 3 J SWAT */
    {0, 6, {{0xC8D69F59, 0x44E21C90}, {0x03B49E0F, 0xF4FA40F6}, {0xCF058940, 0x1E2F0834}, {0xE928138C, 0x44E21C90}, {0x24323A74, 0x44E21C90}, {0x7714CE5E, 0x44E21C90}}}, /* 4 J Polis */
    {0, 8, {{0x62C270C5, 0x44E21C90}, {0x9845448E, 0x44E21C90}, {0x8C81E84D, 0x44E21C90}, {0x7A223A03, 0x44E21C90}, {0xEC51037D, 0x7374B376}, {0x53A416EA, 0x30F6AE8B}, {0x49CB59BE, 0x44E21C90}, {0x870B4320, 0x44E21C90}}}, /* 5 J Motokros */
    {0, 6, {{0x1193FB76, 0x44E21C90}, {0xFAFBE696, 0x44E21C90}, {0x2219DCC4, 0xC6AAD2B1}, {0xB7C5501D, 0xE4C4982D}, {0x20F4D4A8, 0x44E21C90}, {0x6FA0A94B, 0x44E21C90}}}, /* 6 J Reflektörlü işçi */
    {0, 6, {{0xC392ADD1, 0x44E21C90}, {0x844E9513, 0x44E21C90}, {0x8B7B1911, 0x44E21C90}, {0x37936B80, 0x44E21C90}, {0x0308EDF7, 0x44E21C90}, {0xB5AB595B, 0x1E2F0834}}}, /* 7 J Futbolcu */
    {0, 5, {{0xB6F2DA7A, 0x44E21C90}, {0xECD49679, 0x44E21C90}, {0x6DF7E091, 0x44E21C90}, {0x37D14207, 0x1E2F0834}, {0x918A3C27, 0x44E21C90}}}, /* 8 J Maskot */
    {1, 4, {{0xDB6FFE03, 0x44E21C90}, {0xE2473AE8, 0x44E21C90}, {0xE91B96F1, 0x44E21C90}, {0x013863AC, 0x44E21C90}}}, /* 9 L Hazmat tulumu */
    {1, 8, {{0xC92EE3D2, 0x44E21C90}, {0x17A43EEA, 0x44E21C90}, {0x8D50E3B0, 0x44E21C90}, {0x796BAB68, 0x44E21C90}, {0xAA9DECEF, 0x44E21C90}, {0x4C8626CC, 0x44E21C90}, {0xE3F0B72F, 0x44E21C90}, {0x46C38801, 0xC8619955}}}, /* 10 L Kartel soygunu */
    {1, 4, {{0x4F4A1246, 0x44E21C90}, {0xDC09F658, 0x1E2F0834}, {0x77DA5FFB, 0x44E21C90}, {0xCFEC6B4A, 0x4C281F72}}}, /* 11 L Mall Rats tulumu */
    {1, 7, {{0x72E81543, 0x44E21C90}, {0xA1F3E038, 0x44E21C90}, {0x24FA27F3, 0x44E21C90}, {0xBC6FEC64, 0x44E21C90}, {0x013863AC, 0x44E21C90}, {0xBC3515B9, 0x44E21C90}, {0xCCFFCEEF, 0x44E21C90}}}, /* 12 L Polis */
    {1, 8, {{0x6539DB49, 0x44E21C90}, {0x05040263, 0x788C69C1}, {0x431EBB22, 0x44E21C90}, {0xEE156D7E, 0x4C281F72}, {0xBC6FEC64, 0x44E21C90}, {0x6DEB7B70, 0x1E2F0834}, {0x18CD978D, 0x44E21C90}, {0xC3A087DC, 0x69B66474}}}, /* 13 L Motorcu */
    {1, 8, {{0xEE156D7E, 0x44E21C90}, {0xAA9DECEF, 0x44E21C90}, {0xBAD36614, 0x44E21C90}, {0x86094201, 0xF8A80346}, {0x572496A3, 0x44E21C90}, {0x46C38801, 0xC8619955}, {0x196F5A4F, 0x44E21C90}, {0x3DE761DB, 0x44E21C90}}}, /* 14 L Özel tim */
    {1, 4, {{0x71F2AFC0, 0x44E21C90}, {0xF6B9AB99, 0x44E21C90}, {0xF4F941C2, 0x1E2F0834}, {0xEE156D7E, 0x4C281F72}}}, /* 15 L Yarış tulumu */
    {1, 5, {{0xEABA8BC0, 0x9ED83011}, {0x1E295C7A, 0x44E21C90}, {0x82677FE6, 0x1E2F0834}, {0x2A47DE63, 0x44E21C90}, {0x6F49EE5A, 0x44E21C90}}}, /* 16 L Kapüşonlu */
    {1, 9, {{0xEBDC77DE, 0x44E21C90}, {0x3573D0FE, 0x44E21C90}, {0x3C50C558, 0xACF61FA2}, {0x5BA8E45E, 0x44E21C90}, {0x7027E3E8, 0x44E21C90}, {0x5D171207, 0x44E21C90}, {0xCD4EC2E1, 0x44E21C90}, {0x09B38F1F, 0x44E21C90}, {0xAF0A0CF2, 0x88B2D58C}}}, /* 17 L Takım elbise */
    {1, 5, {{0xEE156D7E, 0x44E21C90}, {0x5AACBC83, 0x44E21C90}, {0x62AA5568, 0x44E21C90}, {0x0DB6F9ED, 0x12340F82}, {0xAF0A0CF2, 0x09DC8F4E}}}, /* 18 L Reflektörlü işçi */
    {0, 1, {{0x7D49E472, 0x339EBDBA}}}, /* 19 J Çıplak: bodygenitals (slot 2A7A13A4) on; giysi yok, karakter temel bedende kalır */
};
static const uint32_t OLAB[NO] = {0x30005F6D, 0xE9816D77, 0x0CE5D246, 0xD54C587F, 0x6D7920F8, 0xC0D82033, 0x37108FFC, 0xA6DAD161, 0x3CB9FD4B, /* the game's own texts: Jumpsuit, */
    0x30005F6D, 0xE9816D77, 0x845AD609, 0x6D7920F8, 0xC0D82033, 0x050F6E37, 0x45A85DEA, 0x62131F35, 0x37108FFC, 0x37108FFC, 0x65750FB3}; /* the last one: pyjamas; The Cartel Heist, Soldier, SWAT, Police, Dirt Bike, VCIA Takedown, Sports Kit, Mascot, Mall Rats, Operation Savage Glory, The AudaCity, Prologue */
static const uint32_t OKEY[31] = {0x1116FCCB, 0x13CBED55, 0x1D58649E, 0x2750D0B2, 0x3DB5F65A, 0x41E5E6B6, 0x44A72B72, 0x548503AA, 0x563E915A, 0x5CED8CF1, 0x5F255430, 0x687CB981, 0x6D89BEDC, 0x765D2DBE, 0x85CFE63F, 0x880274E1,
    0x89DB5AEC, 0x9C0B9D3B, 0x9D26590D, 0x9DC7A0B3, 0xA1205245, 0xA714BF1A, 0xB8A05664, 0xCA6379EA, 0xD7DCBFC1, 0xE251A9C6, 0xE2C176D8, 0xEBB951C3, 0xFAD4D047, 0xFD375F91, 0xFEFD631D};
static const uint8_t OSLOT[10] = {8, 12, 15, 17, 19, 22, 23, 25, 29, 30}; /* the 11th, 20, is not listed by the game */
static const uint32_t OWORN[2] = {0xF3CB6398, 0x97D7B162}; /* what each has on: rows 32 and 65 */
static uint8_t g_ot[4 + 0x80 * 192]; static int g_out = -1, g_ofree[2], g_oerr; /* outfits that are in a slot, empty slots, why not: 1 no slot, 2 worn, 3 no list */
#define OREC(i) (g_ot + 4 + 0x80 * (i))
#define OADR(i) (g_base + VA_SETS + 4 + 0x80ull * (uint32_t)(i))
#ifndef WPART
#define WPART PART
#define WFROM 0x1030000000ull
#define WTO 0x1048000000ull
#endif
static uint64_t g_ward[2], g_wardat; static int g_wardn; /* where each character's {list, 31, 31} is; where the search is; how many searches */
static int g_or[2][10]; static uint32_t g_ol[2][10]; /* the row and the name of each of the ten */
static int ward_list(uint64_t at, uint64_t *l, uint32_t m[31][4]) { /* whose list it is, -1 if it is not one */
    uint64_t v[2]; int c[2] = {0, 0}; if (!at || !heap(at, 16) || rd(at, v, 16) || (uint32_t)v[1] != 0x001F001F || !heap(v[0], 31 * 16) || rd(v[0], m, 31 * 16)) return -1;
    for (int i = 0; i < 31; i++) { uint32_t r = m[i][1] & 0xFFFF; if (m[i][0] != OKEY[i] || r >= 192 || m[i][3]) return -1; c[0] += r == (uint32_t)i; c[1] += r == (uint32_t)i + 33; }
    *l = v[0]; return c[0] > 15 ? 0 : c[1] > 15 ? 1 : -1; /* most slots still have their first row: 0-30 Jason, 33-63 Lucia. A few can have one of the other: Jason had 36 on 2026-12-28 */
}
static int ward_ok(void) { uint64_t l; uint32_t m[31][4]; return ward_list(g_ward[0], &l, m) == 0 && ward_list(g_ward[1], &l, m) == 1; }
static void ward_step(void) { /* a part of the search */
    static uint64_t b[WPART / 8]; unsigned t0 = now_ms(); uint64_t l; uint32_t m[31][4]; if (!g_wardat || player()) return;
    while (g_wardat && now_ms() - t0 < 40) {
        uint64_t a = g_wardat; g_wardat += WPART; if (g_wardat >= WTO) g_wardat = 0;
        if (!heap(a, WPART) || rd(a, b, WPART)) continue;
        for (unsigned i = 0; i < WPART / 8; i++) if (b[i] >> 33 == 8 && !(b[i] & 15) && (i + 1 == WPART / 8 || (uint32_t)b[i + 1] == 0x001F001F)) { int w = ward_list(a + 8ull * i, &l, m); if (w >= 0) g_ward[w] = a + 8ull * i; }
        if (g_ward[0] && g_ward[1] && ward_ok()) { g_wardat = 0; g_wardn = 0; }
    }
}
static int out_in(const uint32_t (*l)[2], uint32_t n, int k) { /* how many of outfit k's parts are in a list */
    int m = 0; for (uint32_t i = 0; i < n; i++) for (uint32_t j = 0; j < OUT[k].n; j++) m += !memcmp(l[i], OUT[k].part[j], 8);
    return m;
}
static int out_list(int i, uint32_t l[64][2], uint32_t *n) { /* the list of a record */
    uint32_t c[2]; uint64_t p; memcpy(c, OREC(i) + 0x48, 8); memcpy(&p, OREC(i) + 0x50, 8); *n = c[1];
    return c[0] > 64 || c[1] > c[0] || (c[0] && !heap(p, 8ull * c[0])) || (c[1] && rd(p, l, 8ull * c[1])) ? -1 : 0;
}
static int out_look(int at[NO]) { /* which outfit is in which record */
    uint32_t n, l[64][2]; g_out = -1; g_ofree[0] = g_ofree[1] = 0; for (int k = 0; k < NO; k++) at[k] = -1;
    if (player() || rd(g_base + VA_SETS, g_ot, sizeof g_ot)) return -1;
    memcpy(&n, g_ot, 4); if (n != 192) return -1;
    int has = 0;
    for (int w = 0; w < 2; w++) {
        uint64_t at_; uint32_t m[31][4]; if (ward_list(g_ward[w], &at_, m) != w) return -1;
        for (int s = 0; s < 10; s++) {
            int i = (int)(m[OSLOT[s]][1] & 0xFFFF), best = -1, bm = 0; uint16_t age; memcpy(&age, OREC(i) + 0x78, 2);
            if (age != m[OSLOT[s]][1] >> 16 || OREC(i)[0x7A] != 1 || out_list(i, l, &n)) return -1;
            g_or[w][s] = i; g_ol[w][s] = m[OSLOT[s]][2];
            if (!n) { g_ofree[w]++; continue; }
            for (int k = 0; k < NO; k++) if (OUT[k].who == w && at[k] < 0) { int q = out_in((const uint32_t (*)[2])l, n, k); if (q == (int)n && 2 * q + (OUT[k].n == 2) > OUT[k].n && (q > bm || (q == bm && OUT[k].n < OUT[best].n))) { best = k; bm = q; } }
            if (best >= 0) { at[best] = i; has |= 1 << best; }
        }
    }
    g_out = has; return 0;
}
static int out_name(int w, int row, uint32_t from, uint32_t to) { /* the name of the slot that has this row, if it is still what it was */
    uint64_t l; uint32_t m[31][4]; if (ward_list(g_ward[w], &l, m) != w) return -1;
    for (int s = 0; s < 10; s++) { const uint32_t *e = m[OSLOT[s]]; if ((int)(e[1] & 0xFFFF) != row) continue; return e[2] == to ? 0 : e[2] != from ? -1 : wr(l + 16ull * OSLOT[s] + 8, &to, 4) ? -1 : 0; }
    return -1;
}
static uint32_t out_label(int w, int row) { for (int s = 0; s < 10; s++) if (g_or[w][s] == row) return g_ol[w][s]; return 0; }
/* What is put on when the character leaves home in the bathrobe: the holder of the list has +0x10 the slot worn now and +0x14 the slot of
 * the everyday clothes (watched on 2026-12-27: at the door the game set the first to the second). So +0x14 can name another slot, but
 * only one of the ten that has something in it. */
#define ODAILY 0x9D26590Du
static int g_door[2] = {-1, -1}; /* the outfit for the door, -1 the everyday clothes, -2 not known, -3 an outfit of the player's in one of the ten */
static uint32_t door_key(int w, int row) { for (int s = 0; s < 10; s++) if (row >= 0 && g_or[w][s] == row) return OKEY[OSLOT[s]]; return 0; }
static int door_set(int w, uint32_t to) {
    uint64_t l; uint32_t m[31][4], c[2]; int known = 0; if (ward_list(g_ward[w], &l, m) != w || rd(g_ward[w] + 0x10, c, 8)) return -1;
    for (int i = 0; i < 31; i++) known |= c[1] == OKEY[i];
    return !known ? -1 : c[1] == to ? 0 : wr(g_ward[w] + 0x14, &to, 4) ? -1 : 0;
}
static void door_look(const int at[NO]) { /* after out_look: what the door is set to; an empty slot of the ten is taken back */
    for (int w = 0; w < 2; w++) {
        uint32_t c[2], n = 0; int ten = 0; g_door[w] = -2; if (rd(g_ward[w] + 0x10, c, 8)) continue;
        if (c[1] == ODAILY) { g_door[w] = -1; continue; }
        for (int k = 0; k < NO; k++) if (OUT[k].who == w && at[k] >= 0 && door_key(w, at[k]) == c[1]) g_door[w] = k;
        for (int s = 0; s < 10; s++) if (c[1] == OKEY[OSLOT[s]]) { ten = 1; memcpy(&n, OREC(g_or[w][s]) + 0x4C, 4); }
        if (g_door[w] < 0 && ten) { if (n) g_door[w] = -3; else if (!door_set(w, ODAILY)) g_door[w] = -1; }
    }
}
static int door(int k, int w) { /* outfit k for the door; -1 the everyday clothes of w */
    int at[NO]; if (out_look(at)) return -1;
    if (k >= 0) w = OUT[k].who;
    uint32_t to = k < 0 ? ODAILY : door_key(w, at[k]); if (!to) return -1; /* it has to be in a slot */
    int r = door_set(w, to); door_look(at); return r || g_door[w] != k ? -1 : 0;
}
static void out_names(void) { /* one of these outfits without a name gets its own; a name the player chose stays */
    int at[NO]; if (out_look(at)) return;
    door_look(at);
    for (int k = 0; k < NO; k++) if (at[k] >= 0 && !out_label(OUT[k].who, at[k])) out_name(OUT[k].who, at[k], 0, OLAB[k]);
}
static void ward_tick(void) { /* every 5 s: is the list still there, does an outfit have no name; 3 searches 20 s apart, then one every 5 minutes, because reading all of it holds the page up. While a save loads there is no list; then the old place is looked at first */
    static unsigned last, went; static uint64_t old[2]; unsigned t = now_ms(); if (g_wardat) { ward_step(); return; }
    if (player() || (last && t - last < 5000)) return;
    last = t ? t : 1; if (!ward_ok() && old[0]) memcpy(g_ward, old, sizeof old);
    if (ward_ok()) { memcpy(old, g_ward, sizeof old); g_wardn = 0; out_names(); return; }
    if (!went || t - went > (g_wardn < 3 ? 20000u : 300000u)) { went = t ? t : 1; if (g_wardn < 3) g_wardn++; g_ward[0] = g_ward[1] = 0; g_wardat = WFROM; }
}
static int out_free(uint32_t need) { /* a record nobody uses that still has a list, the least used first */
    for (int i = 191; i > 65; i--) {
        uint32_t c[2], l[4][2]; uint64_t p; memcpy(c, OREC(i) + 0x48, 8); memcpy(&p, OREC(i) + 0x50, 8);
        if (OREC(i)[0x7A] || c[1] || c[0] < need || c[0] > 64 || c[0] < 4 || !heap(p, 8ull * c[0]) || rd(p, l, sizeof l)) continue;
        if (l[0][1] == 0x44E21C90 && l[1][1] == 0x44E21C90) return i; /* old parts: it really is such a list */
    }
    return -1;
}
static int outfit(int k, int on) {
    int at[NO], to = -1; g_oerr = 0; if (k < 0 || k >= NO) return -1;
    if (out_look(at)) { g_wardn = 0; return -1; } /* looked for again */
    int w = OUT[k].who; uint32_t l[64][2], n;
    if (!on) {
        int i = at[k]; if (i < 0) return 0;
        if (out_list(i, l, &n)) return -1;
        for (int j = 0; j < 192; j++) { /* not while it is worn: the character would have nothing to go back to */
            uint32_t h, m, v[64][2], got = 0; memcpy(&h, OREC(j) + 0x10, 4); if (h != OWORN[w] || OREC(j)[0x7A] != 1) continue;
            if (out_list(j, v, &m)) return -1;
            for (uint32_t a = 0; a < n; a++) for (uint32_t b = 0; b < m; b++) got += l[a][0] == v[b][0];
            if (2 * got > n) { g_oerr = 2; return -1; }
        }
        door_look(at); if (g_door[w] == k && door_set(w, ODAILY)) return -1; /* the door must not lead to an empty slot */
        uint32_t nm = out_label(w, i); if (set_count(OADR(i) + 0x4C, 0)) return -1;
        out_name(w, i, nm, 0); out_look(at); return 0;
    }
    if (at[k] >= 0 && !out_list(at[k], l, &n) && n == OUT[k].n) { out_names(); return 0; }
    if (at[k] >= 0) to = at[k]; /* a part is missing: whole again */
    for (int s = 0; s < 10 && to < 0; s++) { uint32_t c; memcpy(&c, OREC(g_or[w][s]) + 0x4C, 4); if (!c) to = g_or[w][s]; }
    if (to < 0) { g_oerr = 1; return -1; }
    uint32_t c[2]; uint64_t o[2], p[2]; memcpy(o, OREC(to) + 0x48, 16); memcpy(c, o, 8); int from = to;
    if (c[0] < OUT[k].n) { from = out_free(OUT[k].n); if (from < 0) { g_oerr = 3; return -1; } }
    memcpy(p, OREC(from) + 0x48, 16);
    uint32_t nm = out_label(w, to); if (at[k] < 0 && out_name(w, to, nm, OLAB[k])) return -1; /* the slot still has that row, too; an empty slot's name is nobody's */
    for (uint32_t i = 0; i < OUT[k].n; i++) if (wr(p[1] + 8ull * i, OUT[k].part[i], 8) < 0) return -1;
    if (from == to) { if (set_count(OADR(to) + 0x4C, OUT[k].n)) return -1; out_look(at); return at[k] == to ? 0 : -1; }
    uint8_t now[0x80]; if (rd(OADR(from), now, sizeof now) || memcmp(now + 0x48, p, 16) || now[0x7A]) return -1; /* the game took it meanwhile */
    uint64_t f[2] = {(uint32_t)o[0], o[1]}, t[2] = {(uint64_t)OUT[k].n << 32 | (uint32_t)p[0], p[1]};
    if (set_move(OADR(from), p, f)) { set_move(OADR(from), f, p); return -1; }
    if (set_move(OADR(to), o, t)) { if (!set_move(OADR(to), t, o)) set_move(OADR(from), f, p); return -1; }
    out_look(at); return at[k] == to ? 0 : -1;
}
static int out_all(int w, int on) { int bad = 0, e = 0; for (int k = 0; k < NO; k++) if (OUT[k].who == w && outfit(k, on)) { bad = -1; e = g_oerr; } g_oerr = e; return bad; }
