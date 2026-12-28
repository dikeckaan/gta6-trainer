/* Pure sum, tested on the Mac by nakedtest.c. A character's worn parts are a list of {part, library} pairs: the game
 * copies the base list (face, hair, body, no clothes) and adds the clothes somewhere in the list. keep[i] = 1 for a
 * base part (stays), 0 for a part that is not in the base list (clothes, hidden); *kn = how many stay. Refuses anything
 * that does not look like the same character's base list with a few clothes: a mixed Mandy/Lucia list, too few base
 * parts, too many non-base parts, or a "clothes" part claiming the place of a body part. */
#ifndef NAKED_H
#define NAKED_H
#include <stdint.h>
#define NAKED_MIN 16u
#define NAKED_MAX 64u
#define NAKED_HIDE_MAX 8u  /* most clothes an outfit adds; more means the base list does not match */
#define NAKED_GAP_MAX 8u   /* base parts the game may drop (not in its catalogue) */
static int naked_plan(uint32_t n, const uint32_t (*w)[2], const uint32_t *wp, const uint32_t (*b)[2], uint32_t nb, uint8_t *keep, uint32_t *kn) {
    uint32_t i, j, k = 0, hid = 0;
    if (!n || n > NAKED_MAX || !nb || nb > NAKED_MAX || !w || !wp || !b || !keep || !kn) return -1;
    uint32_t bk = 0; /* base parts that stay; the watch is kept too (8459F6C8, slot "watches") but is not one */
    for (i = 0; i < n; i++) {
        int inb = 0;
        for (j = 0; j < nb; j++) if (w[i][0] == b[j][0] && w[i][1] == b[j][1]) { inb = 1; break; }
        int wch = w[i][0] == 0x8459F6C8u && w[i][1] == 0x44E21C90u;
        keep[i] = (uint8_t)(inb || wch);
        if (inb) { k++; bk++; } else if (wch) k++; else hid++;
    }
    if (bk < NAKED_MIN || k > n || nb - bk > NAKED_GAP_MAX || hid > NAKED_HIDE_MAX) return -1;
    for (i = 0; i < n; i++) if (!keep[i])
        for (j = 0; j < n; j++) if (keep[j] && wp[i] == wp[j]) return -1;
    *kn = k; return 0;
}
#endif
