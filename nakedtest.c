#include <stdint.h>
#include <stdio.h>
#include "naked.h"

static int fail;
static void check(const char *name, int got, int want) {
    if (got != want) { printf("FAIL %s: got %d, want %d\n", name, got, want); fail++; }
}
static void fill(uint32_t (*b)[2], uint32_t (*w)[2], uint32_t *wp, uint32_t nb) {
    for (uint32_t i = 0; i < NAKED_MAX; i++) { b[i][0] = 0x1000 + i; b[i][1] = 0x44E21C90; w[i][0] = 0; w[i][1] = 0; wp[i] = 0x9000 + i; }
    (void)nb;
}
static void base(uint32_t (*w)[2], uint32_t *wp, uint32_t from, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) { w[from + i][0] = 0x1000 + i; w[from + i][1] = 0x44E21C90; wp[from + i] = 0x9000 + i; }
}
static void cloth(uint32_t (*w)[2], uint32_t *wp, uint32_t at, uint32_t part, uint32_t place) {
    w[at][0] = part; w[at][1] = 0x44E21C90; wp[at] = place;
}
int main(void) {
    uint32_t b[NAKED_MAX][2], w[NAKED_MAX][2], wp[NAKED_MAX], k = 99; uint8_t keep[NAKED_MAX];
    fill(b, w, wp, 37);
    /* 41 = 1 cloth at front + 37 base + 3 clothes at end -> cut 37, cloth marked 0 */
    cloth(w, wp, 0, 0xA000, 0xA0000); base(w, wp, 1, 37);
    cloth(w, wp, 38, 0xA001, 0xA0001); cloth(w, wp, 39, 0xA002, 0xA0002); cloth(w, wp, 40, 0xA003, 0xA0003);
    check("41 plan", naked_plan(41, w, wp, b, 37, keep, &k), 0); check("41 k", (int)k, 37);
    check("41 keep0", keep[0], 0); check("41 keep1", keep[1], 1); check("41 keep37", keep[37], 1); check("41 keep40", keep[40], 0);
    /* all base -> 37, no hidden */
    k = 99; check("all base", naked_plan(37, w + 1, wp + 1, b, 37, keep, &k), 0); check("all base k", (int)k, 37);
    /* 16 base + 2 clothes (nb=16) -> ok */
    k = 99; check("16+2", naked_plan(18, w, wp, b, 16, keep, &k), 0); check("16+2 k", (int)k, 16);
    /* base mismatch: 3 base + 4 clothes, nb=35 -> refuse */
    fill(b, w, wp, 35); base(w, wp, 0, 3); cloth(w, wp, 3, 0xA000, 0xA0000); cloth(w, wp, 4, 0xA001, 0xA0001);
    check("mixed 3+4", naked_plan(7, w, wp, b, 35, keep, &k), -1);
    /* old mix: 32 base + 5 non-base body + 4 clothes, nb=37 -> 9 hidden > 8 refuse */
    fill(b, w, wp, 37); base(w, wp, 0, 32);
    for (uint32_t i = 0; i < 5; i++) cloth(w, wp, 32 + i, 0xB000 + i, 0xB0000 + i);
    for (uint32_t i = 0; i < 4; i++) cloth(w, wp, 37 + i, 0xA000 + i, 0xA0000 + i);
    check("mix 32+9", naked_plan(41, w, wp, b, 37, keep, &k), -1);
    /* place collision: a cloth claims the same place as a kept body part -> refuse */
    fill(b, w, wp, 37); base(w, wp, 0, 37); wp[36] = wp[0]; w[36][0] = 0xA000;
    check("place collision", naked_plan(37, w, wp, b, 37, keep, &k), -1);
    /* bounds */
    fill(b, w, wp, 37); base(w, wp, 0, 37);
    check("n=0", naked_plan(0, w, wp, b, 37, keep, &k), -1);
    check("n=65", naked_plan(NAKED_MAX + 1, w, wp, b, 37, keep, &k), -1);
    check("nb=0", naked_plan(37, w, wp, b, 0, keep, &k), -1);
    check("nb>max", naked_plan(37, w, wp, b, NAKED_MAX + 1, keep, &k), -1);
    /* same part, other library counts as clothes -> with 37 base + 1 such, hidden=1 ok, k=37 */
    fill(b, w, wp, 37); base(w, wp, 0, 37); w[37][0] = 0x1000; w[37][1] = 0x0CA9532A; wp[37] = 0x777;
    k = 99; check("other lib", naked_plan(38, w, wp, b, 37, keep, &k), 0); check("other lib k", (int)k, 37);
    printf("nakedtest: %s\n", fail ? "FAILED" : "ok");
    return fail != 0;
}
