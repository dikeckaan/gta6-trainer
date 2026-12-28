/* A saved outfit put on at once, by the game itself (kisi.c, KI_WEAR), without going through a door. Here only the two lists are made: what
 * goes on, and which of the parts that are on now are clothes and come off. Nothing is written to the wardrobe: the game puts on its own
 * choice again the next time it dresses the character. Needs kombin.h and dolap.h. */
static uint32_t giy_kind(uint32_t code) { /* the kind of clothing by the list that comes with the trainer; 0 not in it */
    char k[12]; const char *s, *p, *end = strstr(GIYSI, "\"_J\":"); snprintf(k, sizeof k, "\"%08X\":", code); s = strstr(GIYSI, k); if (!s || (end && s > end)) return 0;
    for (p = s; p > GIYSI && *p != '{'; p--) { }
    while (p > GIYSI && *p != ':') p--;
    p--; while (p > GIYSI && p[-1] != '"') p--; /* the name before the brace, which may end in + */
    return (uint32_t)strtoul(p, NULL, 16);
}
static int giy_dress(uint32_t code) { char k[12]; const char *a = strstr(GIYSI, "\"7B3AF719+\":"), *b = a ? strchr(a, '}') : 0, *s; snprintf(k, sizeof k, "\"%08X\":", code); return a && b && (s = strstr(a, k)) && s < b; }
static int giy_covers(uint32_t code, uint32_t kind, uint32_t place) { /* 1 from the waist down, 2 above it */
    static const uint32_t A[] = {0x7B3AF719, 0x69705384, 0x75EB6957, 0x1023711E, 0x2D09B655}, B[] = {0x3EDC3C10, 0x025DD593, 0xF3C4B861, 0x106D71BA, 0x022BD537, 0x1023711E, 0x2D09B655}; int r = 0;
    for (unsigned i = 0; i < sizeof A / 4; i++) if (kind == A[i]) r |= 1;
    for (unsigned i = 0; i < sizeof B / 4; i++) if (kind == B[i]) r |= 2;
    if (place == 0xE067789F || giy_dress(code)) r |= 3;
    if (place == 0x768BC00A || place == 0x1D4C528A) r |= 1;
    if (place == 0xA997270C || place == 0xB7174333 || place == 0xB82D0DBA) r |= 2;
    return r;
}
static int giy_on(int w, uint32_t l[57][4], uint32_t *m) { /* everything that is on the character's body: part, library, -, place */
    const Char *q = g_p.ped && is_lucia(&g_p) == w ? &g_p : 0; uint64_t c, g[19], it; uint32_t n; *m = 0;
    if (!q || !(c = component(q->ped, q->id, 7, VT_WORN, 0x200)) || rd(c + 0x160, &n, 4) || n < 1 || n > 57 || rd(c + 0x168, g, 8 * ((n + 2) / 3))) return -1;
    for (uint32_t i = 0; i < n; i++) if (heap(g[i / 3], 0x80) && !rd(g[i / 3] + 8 + 40 * (i % 3), &it, 8) && heap(it, 0x20) && !rd(it, l[*m], 16)) ++*m;
    return *m ? 0 : -1;
}
static int giy_lists(int w, const uint32_t (*p)[3], uint32_t n) { /* g_komerr: 8 not him, 9 not enough on, 7 cannot be read */
    static uint32_t own[600][2]; uint32_t on[57][4], m, v[64][2], vn = 0, key; int at[NO], have = 0, full = 0, no;
    if (g_ki.now || !g_p.ped || is_lucia(&g_p) != w) { g_komerr = 8; return -1; }
    if (!kom_ok(p, n) || n > KI_SET) { g_komerr = 5; return -1; }
    no = dolap_own(w, own, 600); if (no < 0) no = 0;
    for (uint32_t i = 0; i < n; i++) { uint32_t k = giy_kind(p[i][0]); for (int j = 0; j < no && !k; j++) if (own[j][0] == p[i][0]) k = own[j][1]; have |= giy_covers(p[i][0], k, p[i][2]); v[i][0] = p[i][0]; v[i][1] = p[i][1]; }
    for (int k = 0; k < 19; k++) full |= OUT[k].who == w && out_in((const uint32_t (*)[2])v, n, k) == OUT[k].n; /* the whole outfits of outfits.h */
    if (!full && (w ? have != 3 : !(have & 1))) { g_komerr = 9; return -1; }
    if (out_look(at) || giy_on(w, on, &m)) { g_komerr = 7; return -1; }
    if (kom_worn(w, v, &vn, &key)) vn = 0;
    g_giy.n = n; for (uint32_t i = 0; i < n; i++) memcpy(g_giy.set[i], p[i], 8);
    g_giy.noff = 0;
    for (uint32_t i = 0; i < m; i++) { /* only what is known to be clothing */
        uint32_t c = on[i][0]; int is = giy_kind(c) != 0 || giy_covers(0, 0, on[i][3]); if (kom_body(c)) continue;
        for (uint32_t j = 0; j < vn; j++) is |= v[j][0] == c;
        for (int j = 0; j < no; j++) is |= own[j][0] == c;
        for (int k = 0; k < 19; k++) for (uint32_t j = 0; j < OUT[k].n; j++) is |= OUT[k].part[j][0] == c;
        if (is && g_giy.noff < KI_OFF) g_giy.off[g_giy.noff++] = c;
    }
    return 0;
}
static uint32_t giy_type(uint32_t code, const uint32_t (*own)[2], int no) { uint32_t k = giy_kind(code); for (int j = 0; j < no && !k; j++) if (own[j][0] == code) k = own[j][1]; return k; }
static int giy_whole(uint32_t code, uint32_t kind, uint32_t place) { return kind == 0x1023711E || place == 0xE067789F || giy_dress(code); } /* a dress or an overall */
static int giy_off(uint32_t a, uint32_t ka, uint32_t b, uint32_t kb, uint32_t place) { /* does a, put on, take the place of b, which is on? underwear and jackets only that of their own kind */
    int top = ka == 0x025DD593 || ka == 0xF3C4B861 || ka == 0x106D71BA, low = ka == 0x7B3AF719 || ka == 0x69705384, ot = kb == 0x025DD593 || kb == 0xF3C4B861 || kb == 0x106D71BA, ol = kb == 0x7B3AF719 || kb == 0x69705384;
    if (a == b || (ka && ka == kb)) return 1;
    if (giy_whole(a, ka, 0)) return ot || ol || kb == 0x2D09B655 || giy_whole(b, kb, place);
    if (ka == 0x2D09B655) return ot || giy_whole(b, kb, place);
    return (top || low) && giy_whole(b, kb, place);
}
static int giy_pick(int w, const char *h, uint32_t p[KPART][3], uint32_t *n) { /* single pieces, code and library each, over what is on now */
    static uint32_t own[600][2]; uint32_t on[57][4], m, k[KPART]; int no;
    if (!g_p.ped || is_lucia(&g_p) != w) { g_komerr = 8; return -1; }
    if ((no = dolap_own(w, own, 600)) < 0 || giy_on(w, on, &m)) { g_komerr = 7; return -1; }
    for (*n = 0; *h && *h != ' '; h += 16) {
        char b[9] = {0}; if (*n >= KPART || strspn(h, "0123456789ABCDEF") < 16) return -1;
        memcpy(b, h, 8); p[*n][0] = (uint32_t)strtoul(b, NULL, 16); memcpy(b, h + 8, 8); p[*n][1] = (uint32_t)strtoul(b, NULL, 16); p[*n][2] = 0;
        int have = 0; for (int j = 0; j < no; j++) have |= own[j][0] == p[*n][0];
        if (!have || !(k[*n] = giy_type(p[*n][0], own, no))) { g_komerr = 5; return -1; } /* only what is in the wardrobe */
        ++*n;
    }
    uint32_t np = *n; if (!np) return -1;
    for (uint32_t i = 0; i < m; i++) {
        uint32_t t = giy_type(on[i][0], own, no); int gone = kom_body(on[i][0]) || (!t && !giy_covers(0, 0, on[i][3])); /* the body stays by itself */
        for (uint32_t j = 0; j < np; j++) gone |= giy_off(p[j][0], k[j], on[i][0], t, on[i][3]);
        if (gone) continue;
        if (*n >= KPART) { g_komerr = 5; return -1; }
        p[*n][0] = on[i][0]; p[*n][1] = on[i][1]; p[(*n)++][2] = on[i][3];
    }
    return 0;
}
static int giy_cmd(const char *c) { /* p/who/pieces from the wardrobe, k/i a saved outfit, s/who/slot one of the ten in the wardrobe */
    uint32_t p[KPART][3], l[64][2], n = 0; int w, a, b, at[NO]; char e; g_komerr = 0;
    if (g_ki.st) { g_komerr = 10; return -1; }
    if (player()) { g_komerr = 7; return -1; }
    if (sscanf(c, "k/%d%c", &a, &e) == 2 && e == ' ') {
        kom_load(); if (a < 0 || a >= NKOM || !g_kom.k[a].used) return -1;
        w = (int)g_kom.k[a].who; n = g_kom.k[a].n; memcpy(p, g_kom.k[a].part, 12 * n);
    } else if (sscanf(c, "s/%d/%d%c", &w, &b, &e) == 3 && e == ' ') {
        if (w < 0 || w > 1 || b < 0 || b > 9) return -1;
        if (out_look(at) || out_list(g_or[w][b], l, &n)) { g_komerr = 7; return -1; }
        if (!n || n > KPART) { g_komerr = 4; return -1; }
        for (uint32_t i = 0; i < n; i++) { p[i][0] = l[i][0]; p[i][1] = l[i][1]; p[i][2] = 0; }
    } else if (!strncmp(c, "p/", 2) && (c[2] == '0' || c[2] == '1') && c[3] == '/') {
        w = c[2] - '0'; if (giy_pick(w, c + 4, p, &n)) return -1;
        if (giy_lists(w, (const uint32_t (*)[3])p, n)) { if (g_komerr == 9) g_komerr = 11; return -1; }
        return ki_ask(w ? KI_LUCIA : KI_JASON, KI_WEAR);
    } else return -1;
    return giy_lists(w, (const uint32_t (*)[3])p, n) ? -1 : ki_ask(w ? KI_LUCIA : KI_JASON, KI_WEAR);
}
