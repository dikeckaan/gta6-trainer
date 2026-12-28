/* For the page's outfit editor: what a character has on, what is put on at the door, and which clothes they own. Only reads.
 * The wardrobe is an inventory item (kind 0x3DABBFA7) of the character's root item; each item in it has the kind of clothing at +0x40
 * and its definition at +0x38, whose +8 is the part code that is worn (read on 2026-12-27). */
#define IT_WARD 0x3DABBFA7u
static int rd_def(uint64_t a, void *o, size_t n) { /* the definitions sit in a range the kernel's list of regions leaves out; a bad address there only gives an error */
    return a < 0x80000000000ull || a + n > 0x81000000000ull ? rd(a, o, n) : mdbg_copyout(g_pid, (intptr_t)a, o, n);
}
static int dolap_own(int w, uint32_t (*o)[2], int max) { /* {code, kind}; -1 not found */
    static uint64_t l[600]; other(); const Char *p = 0; uint64_t c, inv, v, s[16], q[9]; uint32_t key; int m = 0;
    if (g_p.ped && is_lucia(&g_p) == w) p = &g_p; else if (same_other() && is_lucia(&g_q) == w) p = &g_q;
    if (!p || !(c = component(p->ped, p->id, K_INV, VT_INVC, 0x20)) || rd(c + 0x18, &inv, 8) || !heap(inv, 0x450) || rd(inv, &v, 8) || v != g_base + VT_INV || rd(inv + 0xC, &key, 4) || !key || rd(inv + 0x80, s, sizeof s)) return -1;
    for (int i = 0; i < 16; i++) {
        uint64_t a = s[i]; if (!heap(a, 0x48)) continue;
        for (int k = 0; k < 6 && !item(a, q); k++, a = q[6]) if ((uint32_t)q[8] == key) {
            uint64_t b = item_in(q, IT_WARD); uint32_t n; if (!b || item(b, q) || !(n = (uint32_t)q[2] & 0xFFFF) || n > 600 || !heap(q[1], 8ull * n) || rd(q[1], l, 8ull * n)) return -1;
            for (uint32_t j = 0; j < n && m < max; j++) { uint32_t kod; if (item(l[j], q) || rd_def(q[7] + 8, &kod, 4) || !kod || kom_body(kod)) continue; o[m][0] = kod; o[m++][1] = (uint32_t)q[8]; }
            return m;
        }
    }
    return -1;
}
static int dolap_json(int w, char *o, size_t z) {
    static uint32_t own[600][2]; int at[NO], l = 0, ok = !player() && !out_look(at), n = dolap_own(w, own, 600);
#define DP(...) do { if (l < (int)z) l += snprintf(o + l, z - (size_t)l, __VA_ARGS__); } while (0)
    DP("{\"ok\":%d,\"who\":%d,\"oyna\":%d", ok, w, ok && g_p.ped && is_lucia(&g_p) == w);
    for (int d = 0; d < 2; d++) {
        uint32_t v[64][2], m = 0, key = 0; int s = -2, f = 0; if (ok && kom_at(w, d ? 0x14 : 0x10, v, &m, &key)) m = 0;
        if (key == ODAILY) s = -1; else for (int i = 0; i < 10; i++) if (key == OKEY[OSLOT[i]]) s = i;
        DP(",\"%s\":[", d ? "kapi" : "giy"); for (uint32_t i = 0; i < m; i++) if (!kom_body(v[i][0])) DP("%s\"%08X%08X%08X\"", f++ ? "," : "", v[i][0], v[i][1], d ? 0 : kom_place(w, v[i])); DP("],\"%s\":%d", d ? "kapiyer" : "giyyer", s);
    }
    DP(",\"var\":["); for (int i = 0; i < n; i++) DP("%s\"%08X%08X\"", i ? "," : "", own[i][0], own[i][1]); DP("],\"dolap\":%d}", n);
#undef DP
    return l < (int)z ? l : (int)z - 1;
}
