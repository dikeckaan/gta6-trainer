/* What trainer.c and kisi.c (runs in the game while the player becomes somebody else) share. Places are those of 01.003.001. */
#pragma once
#include "araba.h"
#define KI_REG 0xE47DF04ull      /* the models there are: how many buckets, then the buckets, 0x58 each */
#define KI_KNOWN 0x6BECA20ull    /* (model) is there one, is it somebody */
#define KI_ISPED 0x6BED140ull
#define KI_LOADED 0x6BEB4F0ull
#define KI_LOOK 0x3042620ull     /* what he looks like: ask, start, is it there, let go */
#define KI_LOOKSTART 0x1E9AC40ull
#define KI_LOOKOK 0x6ACFF50ull
#define KI_LOOKEND 0x2C3CBC0ull
#define KI_CREATE 0x5289FE0ull
#define KI_INIT 0x89E4F0ull
#define KI_RELEASE 0x1772D40ull
#define KI_CHANGE 0x6B99480ull   /* (0, ped, 0, 0, 0): the player is this one from now on */
#define KI_REMOVE 0x6B50990ull   /* (handle *) */
#define KI_SCENE 0x6A1AAC0ull    /* a cutscene, the game's own change of character, a black screen */
#define KI_SWITCH 0x6BF0810ull
#define KI_BLACK 0x6A3A9E0ull
/* changing clothes: a copy of what he wears is made, parts of the copy are changed, its files are loaded, and it is put on at once */
#define KI_COPY 0x6AD1110ull     /* a new empty one; then (ped, copy): what he wears */
#define KI_COPYOF 0x6AD49C0ull
#define KI_DROP 0x6AD1010ull
#define KI_ADD 0x6AD1340ull      /* (copy, part and library) */
#define KI_TAKE 0x6AD3970ull     /* (copy, part) */
#define KI_VALID 0x5B2EB20ull
#define KI_WEARIT 0x6ACEE10ull   /* (ped, look, 0) */
#define KI_COPIES 0xB061E20ull   /* 0x80 bytes each: +0x4C how many parts, +0x50 the parts */
#define KI_LUCIA 0x6B13B6B43F959856ull
#define KI_JASON 0xFBF1DAE41545B75Dull
#define KI_SET 24
#define KI_OFF 32
enum { KI_BE, KI_BESIDE, KI_SELF, KI_WEAR }; /* Kisi.mode: become him, put him in front of the player, back to Jason or Lucia */
enum { KI_ASKED = 1, KI_LOADS, KI_DRESSES, KI_MAKES, KI_PUTON, KI_DONE = 10, KI_INSCENE = 20, KI_INCAR, KI_NOMODEL, KI_FAILED, KI_NOLEAD, KI_REFUSED, KI_OTHER };
typedef struct { /* the first two as in Mail */
    uint64_t go_on, base, key; uint32_t state, mode, t0, last, busy, tries; float at[3]; uint32_t none;
    uint64_t lead[2], mine[2]; /* the real Jason or Lucia left standing; the one made for the player */
    struct { uint64_t lo; uint32_t hi, none; } look;
    uint32_t copy, n, noff, none2, set[KI_SET][2], off[KI_OFF]; /* KI_WEAR: what is put on (part, library), what comes off */
} Kisi;
