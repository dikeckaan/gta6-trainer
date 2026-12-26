/* Pure sum, tested on the Mac by nakedtest.c. A character's worn parts are a list of {part, library} pairs: the game
 * copies the base list (face, hair, body, no clothes) first and adds the clothes at the end. Returns how many leading
 * worn parts are base (the cut point), or -1 if the list is not a clean base-then-clothes layout. */
#ifndef NAKED_H
#define NAKED_H
#include <stdint.h>
#define NAKED_MIN 16u
#define NAKED_MAX 64u
static int naked_cut(uint32_t n, const uint32_t (*w)[2], const uint32_t (*b)[2], uint32_t nb, uint32_t *k) {
    uint32_t i, c = 0; int tail = 0;
    if (!n || n > NAKED_MAX || !nb || nb > NAKED_MAX || !k) return -1;
    for (i = 0; i < n; i++) {
        int inb = 0;
        for (uint32_t j = 0; j < nb; j++) if (w[i][0] == b[j][0] && w[i][1] == b[j][1]) { inb = 1; break; }
        if (inb) { if (tail) return -1; c++; }
        else tail = 1;
    }
    if (c < NAKED_MIN) return -1;
    *k = c; return 0;
}
#endif
