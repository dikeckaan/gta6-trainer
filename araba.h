/* What trainer.c and araba.c (the part that runs in the game) share. Places are those of 01.003.001. */
#pragma once
#include <stdint.h>
#define AR_SLOT 0xA30CB90ull    /* the pointer the scripts are run through, in the game's data */
#define AR_ORIG 0x6D0F2D0ull    /* and what it holds */
#define AR_ROOM 0xE6E1DC0ull    /* nobody's: the game's data ends at 0xE6E1DA8, its last page at 0xE6E4000 */
#define AR_SIZE 0x2240u
#define AR_BOX 512              /* bytes kept for Mail; the .fill of araba.c is the same */
#define AR_CLOCK 0xE6B5D30ull   /* ms */
#define AR_PED 0xDBF8000ull
#define AR_MYCAR 0xDC08030ull
#define AR_POOL 0xD742FC0ull
#define AR_CREATE 0x6CF8D50ull  /* (request, result, int *status): 1 its model is still loading, 5 made */
#define AR_REQUEST 0x6BECBA0ull /* load a model, and let go of it */
#define AR_RELEASE 0x6BF1680ull
#define AR_ENTITY 0x5C6CA0ull
#define AR_HANDLE 0x740400ull
#define AR_DELETE 0x2707B70ull
/* the scripts' own functions for the police: what a script calls when it wants none of them */
#define AR_WHO 0x6B98EB0ull     /* the player's handle, two numbers */
#define AR_FORGET 0x6AB5F80ull
#define AR_STARS 0x6ADB5F0ull
#define AR_SETSTARS 0x6ADBA10ull
#define AR_IGNORE 0x6ADC8C0ull  /* the police take no notice of him */
#define AR_CLEAR 0x6ADCC50ull
#define AR_MAX 0x6ADD9B0ull     /* the most stars there can be, and setting that */
#define AR_SETMAX 0x6ADDD30ull
#define AR_CAP 0x6ADDD90ull     /* the most points: the sixth star is out of reach without it */
#define AR_NEVER 0x6AE0F60ull
#define AR_RESETA 0x6AE1EC0ull
#define AR_RESETB 0x6AE3B90ull
/* the player's car */
#define AR_INCAR 0x6A10CC0ull   /* (ped, 0): the car he sits in */
#define AR_HURTLESS 0x6A85440ull /* (entity, yes) */
#define AR_TYRES 0x6CC6250ull    /* (car, can they burst) */
#define AR_SHOW 0x6CD6890ull    /* (car, does damage show) */
#define AR_BREAK 0x6CB64A0ull   /* (car, can parts come off) */
#define AR_REPAIR 0x6CB0E90ull
#define AR_BURST 0x6CB5B00ull   /* (car, tyre, 0) */
#define AR_ENGINE 0x6CC1250ull  /* health, 0 to 1 */
#define AR_SHELL 0x6CBB0F0ull
#define AR_TANK 0x6CCD830ull
#define AR_POWER 0x6CD4AF0ull   /* (car, how much is added to the 1 the engine is multiplied with): said again every frame */
#define AR_TOP 0x6CBF030ull     /* (car, percent on top of its top speed) */
/* going somewhere */
#define AR_COORDS 0x6A7EB20ull
#define AR_PUT 0x6A96A20ull     /* (entity, x y z, heading; 1e9 leaves that as it is) */
#define AR_COLL 0x6BEC880ull    /* load the ground there */
#define AR_STREAM 0x6BEBCE0ull
#define AR_READY 0x6A95520ull   /* is it there */
#define AR_GROUND 0x6C8F880ull  /* (x y z, 1, float *height) */
#define AR_ROAD 0x6BF7C70ull    /* the nearest road */
#define AR_SCENE 0x6AF7EA0ull   /* what is to be seen there: ask, load, is it there, let go */
#define AR_SCENELOAD 0x6AF8030ull
#define AR_SCENEOK 0x6AF7530ull
#define AR_SCENEEND 0x6BEB230ull
#define AR_SETTLE 0x6CCE300ull  /* a car onto its wheels */
#define AR_RAY 0x6BEADF0ull      /* (from, to, what to hit, whom not, 0): is there a wall on the way */
#define AR_RAYRES 0x6BE9460ull
#define AR_SEATED 0x6A0F2B0ull   /* (ped, car, seat): into it at once; -1 is the driver's */
#define AR_SEATS 0x1320ull       /* who sits where, by the car's number */
#define AR_LAYOUT 0x10570ull
/* nothing hurts the character */
#define AR_KNOCKED 0x6A171C0ull  /* (ped, yes): is not thrown off a bike */
#define AR_PROOFS 0x6A7F770ull   /* what he is proof against, and setting that */
#define AR_SETPROOFS 0x6A802D0ull
#define AR_HURTABLE 0x6A87420ull
/* weapons */
#define AR_HASGUN 0x6C94D60ull
#define AR_AMMOKIND 0x6CA19F0ull
#define AR_MAXAMMO 0x6C92D90ull
#define AR_SETAMMO 0x6C96340ull
#define AR_PEDDATA 0x1A43BC0ull
#define AR_BAGADD 0x3928D20ull
#define AR_BAGCOUNT 0x3B1860ull
#define AR_LOCK 0x1040ull
#define AR_UNLOCK 0xFF0ull
#define AR_LOCKED 0xE5D3610ull
#define AR_CARS 1024u
#define AR_MAIL 64              /* where Mail is in the piece */
enum { AR_POLICE = 1, AR_CARE = 2, AR_GOD = 4, AR_FAST = 8, AR_FASTER = 16 }; /* Mail.want */
enum { TP_STREET, TP_EXACT, TP_AHEAD, TP_PLACE }; /* exact: only the place on the map is known; right there; 25 m further on; the height is known, but a car goes on the road */
#define TP_ALONE 8 /* and with it: the car he sits in stays behind */
enum { TP_ASKED = 1, TP_GROUND, TP_SEEN, TP_THERE = 10, TP_BACK, TP_NOBODY };
enum { AR_ASKED = 1, AR_LOADS, AR_MADE, AR_DONE = 10, AR_REFUSED = 20, AR_NOTSEEN };
typedef struct { /* araba_in jumps through the first */
    uint64_t go_on, base, key, old[2], got[2], car; uint32_t state, status, t0, last, busy; float dist, at[3]; uint32_t none;
    uint32_t want, on, clear, cleared, max, polt, stars, none2; uint64_t ped[2];
    uint32_t con, repair, repaired, cart, crest, cfail; uint64_t mine[2]; /* the car that is looked after */
    uint32_t guns, gun, given, gunt, pick[2]; /* guns: 1 asked, 2 giving, 3 filling up, 10 done; pick: which ones, a bit each */
    uint32_t go, exact; float to[3], from[3], ground, look, load, head; uint32_t frames, ready, scene, road; /* go: one of TP_ */
    float face; uint32_t ride, passenger, ridet; int32_t seat; uint64_t rcar[2]; /* face: 1e9 as it is; ride: 1 asked, 2 on the way, 10 in it, 11 no */
    uint32_t safe, proofs, safet, none3; uint64_t sped[2]; /* the character nothing hurts */
    uint32_t fast, none4; uint64_t pcar[2]; /* the car whose engine is stronger; fast: AR_FAST and AR_FASTER as they were put on it */
    uint8_t was[AR_CARS / 8]; /* the police: want and clear are the trainer's, the rest is what was done */
} Mail;
typedef struct { const uint64_t *args; void *result; int32_t n, none; uint64_t rest[6]; } Ctx;
