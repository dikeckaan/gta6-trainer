#include <stdint.h>
#include <stdio.h>
#include "naked.h"

static int fail;
static void check(const char *name, int got, int want) {
    if (got != want) { printf("FAIL %s: got %d, want %d\n", name, got, want); fail++; }
}
int main(void) {
    uint32_t b[NAKED_MAX][2], w[NAKED_MAX][2], k = 99;
    for (uint32_t i = 0; i < NAKED_MAX; i++) { b[i][0] = 0x1000 + i; b[i][1] = 0x44E21C90; w[i][0] = 0; w[i][1] = 0; }
    /* 33 base + 4 clothes -> 33 */
    for (uint32_t i = 0; i < 33; i++) w[i][0] = 0x1000 + i, w[i][1] = 0x44E21C90;
    for (uint32_t i = 33; i < 37; i++) w[i][0] = 0x2000 + i, w[i][1] = 0x44E21C90;
    check("37=33+4", naked_cut(37, w, b, 64, &k), 0); check("37 k", (int)k, 33);
    /* all base -> n */
    k = 99; check("all base", naked_cut(33, w, b, 64, &k), 0); check("all base k", (int)k, 33);
    /* base, cloth, base -> refuse */
    w[34][0] = 0x1001; k = 99; check("cloth then base", naked_cut(37, w, b, 64, &k), -1);
    w[34][0] = 0x2000 + 34;
    /* fewer than 16 base -> refuse */
    k = 99; check("15+2", naked_cut(17, w + 18, b, 64, &k), -1);
    /* clothes first -> refuse */
    check("cloth first", naked_cut(37, w + 33, b, 64, &k), -1);
    /* exactly 16 base, 17=16+1 ok; 16 alone ok */
    k = 99; check("16+1", naked_cut(17, w + 17, b, 64, &k), 0); check("16+1 k", (int)k, 16);
    k = 99; check("16", naked_cut(16, w + 17, b, 64, &k), 0); check("16 k", (int)k, 16);
    /* same part, other library counts as clothes */
    w[17][1] = 0x0CA9532A; k = 99; check("other lib", naked_cut(17, w + 17, b, 64, &k), -1);
    w[17][1] = 0x44E21C90;
    /* bounds */
    check("n=0", naked_cut(0, w, b, 64, &k), -1);
    check("n=65", naked_cut(NAKED_MAX + 1, w, b, 64, &k), -1);
    check("nb=0", naked_cut(33, w, b, 0, &k), -1);
    check("nb>max", naked_cut(33, w, b, NAKED_MAX + 1, &k), -1);
    printf("nakedtest: %s\n", fail ? "FAILED" : "ok");
    return fail != 0;
}
