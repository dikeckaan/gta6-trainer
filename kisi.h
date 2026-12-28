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
/* Kiyafetsiz (no clothing), the way Malice's noclothing.c does it (VI-Patch "No clothing" v1.1 by ZiZc3): the appearance
 * request slots (the same 192 rows as KI_COPIES, 0x80 bytes each) hold what was on (FILL mode 2) in one slot tagged
 * 0x80|ped index at +0x60, and a body-only request (FILL mode 0) is made and applied; off applies the saved one. */
#define NC_PED_POOL 0xDC092B0ull     /* (ped - storage) / item size at +8, handle words at +0x20 */
#define NC_SLOTS 0xB061E20ull        /* 0x80-byte appearance request slots, same table as KI_COPIES */
#define NC_COUNT 0xB061E1Cull        /* how many slots */
#define NC_APPEARANCE_LOCK 0xB054400ull
#define NC_ALLOC 0x277D8F0ull        /* (&handle, &shared, kind) */
#define NC_FILL 0x32E0600ull         /* (ped, handle, mode) 0 = body only, 2 = full outfit */
#define NC_SET_ITEM 0x5B2C930ull     /* (&{item, variant}, handle, 0, 0) */
#define NC_FREE 0x32DFEE0ull
#define NC_APPLY 0x5B3F720ull        /* (handle, 1, on_load closure, on_done closure) */
#define NC_REQUEST_BUSY 0x3764EF0ull /* (token, type) -> still loading */
#define NC_CB_PED 0x7C1B480ull
#define NC_CB_COPY8 0x44A22E0ull
#define NC_CB_NOOP 0x2A10ull
#define NC_CB_COMMIT 0x7C19CB0ull
#define NC_CB_COPY4 0x38AEF0ull
#define NC_HASH_LOOKUP 0x3659DA0ull  /* (table, hash) -> entry */
#define NC_ASSET_LOOKUP 0x3043950ull /* (64-bit asset name, &streaming id, any owner) -> handle */
#define NC_ASSET_REQUEST 0x1E9B2E0ull
#define NC_MANDY_OUTFIT 0xE47C230ull /* table of Mandy's own outfit 0x8241E9C0 */
#define NC_BASE_VARIANT 0x44E21C90u
#define NC_CPED_HASH 0x94821659u     /* joaat("CPed") */
#define NC_MANDY_MODEL 0xD7C0CDFFu   /* cs_mandy */
#define NC_MANDY_ID 0x95460BFDB3907738ull
#define NC_MANDY_STREAM 0xEFE7506Bu
#define NC_MANDY_OUTFIT_HASH 0x8241E9C0u
#define NC_BODY_ITEM 0xDE172CC1u
enum { KI_BE, KI_BESIDE, KI_SELF, KI_WEAR, KI_NAKED }; /* Kisi.mode: become him, put him in front of the player, back to Jason or Lucia; KI_NAKED: key 1 takes the clothes off, 0 puts them back */
enum { KI_ASKED = 1, KI_LOADS, KI_DRESSES, KI_MAKES, KI_PUTON, KI_DONE = 10, KI_INSCENE = 20, KI_INCAR, KI_NOMODEL, KI_FAILED, KI_NOLEAD, KI_REFUSED, KI_OTHER };
typedef struct { /* the first two as in Mail */
    uint64_t go_on, base, key; uint32_t state, mode, t0, last, busy, tries; float at[3]; uint32_t none;
    uint64_t lead[2], mine[2]; /* the real Jason or Lucia left standing; the one made for the player */
    struct { uint64_t lo; uint32_t hi, none; } look;
    uint32_t copy, n, noff, none2, set[KI_SET][2], off[KI_OFF]; /* KI_WEAR: what is put on (part, library), what comes off */
    uint64_t target; /* KI_NAKED: the ped to undress; 0 the player's own. Each ped has its own parked backup (tag = 0x80|pool index) */
} Kisi;
typedef struct { const void *context; uintptr_t invoke, copy, destroy; } NcClosure; /* 32 bytes, passed by value */
typedef struct { uint64_t slot_a, slot_b, reserved; uint32_t streaming_id, pad_1c; uint64_t result, tail[3]; } NcAssetSlots;
