#!/usr/bin/env python3
# The trainer's side of araba.c (sp_* in trainer.c) with a made-up ps5debug and game: python3 -I roomtest.py
import os, subprocess, tempfile
D = os.path.dirname(os.path.abspath(__file__)); s = open(D + '/trainer.c', encoding='utf8').read()
part = s[s.index('static struct { int st, exact, pid; unsigned t0, t; float to[3], face; } g_te;'):s.index('static float g_spot[3]')] + s[s.index('#include "araba.h"'):s.index('static void call_stop(int res) {')].replace('sp_port(744)', 'sp_port(PORT)').replace('sp_port(8084)', 'sp_port(PORT + 1)')
for h in ('araba.h', 'araba_bin.h', 'kisi.h', 'kisi_bin.h', 'keys2.h', 'guns.h'): part = part.replace('#include "%s"' % h, '#include "%s/%s"' % (D, h))
C = r'''
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/mman.h>
#include <time.h>
static uint8_t *G; static uint64_t g_base = 0x4000000; static int g_pid = 77, on_wanted, on_car, on_god, on_power, g_goback, GUARDS, NOPL, LOSE, FROZEN, DBG = 1; static uint32_t STARS = 3;
static int rd(uint64_t a, void *p, size_t n) { if (a < g_base || a + n > g_base + 0xE800000) return -1; memcpy(p, G + (a - g_base), n); return 0; }
static int PORT = 47441; static int attach(void) { return 0; } static int LEAD = 1, SLOWK;
static int player(void) { return NOPL ? -1 : 0; } static struct { int phase, noz, quiet; uint64_t ent; float dst[3]; unsigned t0; } g_go; static struct { uint64_t ped; } g_p = {5};
#define CAR_PTR 0xDC08030ull
static void te_new(void); static void guard(int w) { GUARDS++; } static void guard_sweep(void) { }
static uint64_t key_of(uint32_t h) { (void)h; return 0; }
static unsigned now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned)(t.tv_sec * 1000 + t.tv_nsec / 1000000) + 100000; }
''' + part + r'''
static int bad, all, prot; static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %s\n", n); } }
static void *dbg(void *x) { (void)x; int l = socket(AF_INET, SOCK_STREAM, 0), one = 1; struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, 4); if (bind(l, (void *)&a, sizeof a) || listen(l, 8)) { puts("kapi"); _exit(2); }
    for (;;) { int s = accept(l, 0, 0); uint8_t h[32], d[8192]; if (!DBG) { close(s); continue; }
        while (recv(s, h, 12, MSG_WAITALL) == 12) { uint32_t cmd, len, good = 0x80000000u, n; uint64_t at; memcpy(&cmd, h + 4, 4); memcpy(&len, h + 8, 4); if (recv(s, h + 12, len, MSG_WAITALL) != (ssize_t)len) break; memcpy(&at, h + 16, 8); memcpy(&n, h + 24, 4); at -= g_base;
            if (cmd == 0xBDAA0008u) { if (at == 0xE6E0000 && n == 0x4000) prot++; } send(s, &good, 4, 0);
            if (cmd == 0xBDAA0003u) { if (recv(s, d, n, MSG_WAITALL) != (ssize_t)n) break; static int k; if (!(LOSE && ++k % 3 == 0)) memcpy(G + at, d, n); send(s, &good, 4, 0); } }
        close(s); } return 0; }
static void *game(void *x) { (void)x; for (;;) { usleep(8000); uint64_t v; memcpy(&v, G + AR_SLOT, 8); if (FROZEN || v != g_base + AR_ROOM) continue; volatile Mail *m = (Mail *)(G + AR_ROOM + AR_MAIL); /* what araba_step does, in short */
        if (!memcmp(G + AR_ROOM + AR_MAIL + AR_BOX, KISI + AR_MAIL + AR_BOX, 64)) { volatile Kisi *k = (Kisi *)(G + AR_ROOM + AR_MAIL); if (SLOWK || !k->state || k->state >= KI_DONE) continue; if (k->mode == KI_SELF) { k->lead[0] = k->lead[1] = k->mine[0] = k->mine[1] = 0; k->state = LEAD ? KI_DONE : KI_NOLEAD; } else { if (k->mode == KI_BE) { if (!k->lead[0]) k->lead[0] = 8; k->mine[0] = k->key; } k->state = k->key == 13 ? KI_NOMODEL : KI_DONE; } continue; }
        if (memcmp(G + AR_ROOM + AR_MAIL + AR_BOX, ARABA + AR_MAIL + AR_BOX, 64)) { puts("KALDI: yarim parca calisti"); bad++; continue; } if (m->state == AR_ASKED) m->state = AR_LOADS; else if (m->state == AR_LOADS) { m->got[0] = m->key; m->got[1] = 5; m->state = AR_DONE; }
        m->con = (m->want & 2) != 0; m->safe = (m->want & 4) != 0; m->fast = m->want & 24; if (m->ride == 1) m->ride = m->passenger ? 11 : 10; m->repaired = m->repair; if (m->guns == 1) { m->given = 7; m->guns = 10; } if (m->go && m->go < 10) m->go = m->to[0] == 1 ? TP_BACK : m->go == TP_ASKED ? TP_GROUND : TP_THERE;
        if (m->clear != m->cleared) { STARS = 0; m->cleared = m->clear; } if (m->want & 1) { m->on = 1; STARS = 0; } else if (m->on) m->on = 0; } return 0; }
static int clean(void) { uint64_t v; memcpy(&v, G + AR_SLOT, 8); for (unsigned i = 0; i < AR_SIZE; i++) if (G[AR_ROOM + i]) return 0; return v == g_base + AR_ORIG; }
static void run(int ms, int until) { unsigned t = now_ms(); while ((int)(now_ms() - t) < ms) { sp_step(); usleep(4000); if (until == 1 && g_mk.st == 4) return; if (until == 2 && !g_rm.st) return; if (until == 3 && pol_live()) return; } }
int main(int argc, char **argv) { (void)argv; pthread_t p; if (argc > 1) PORT += 10; signal(SIGPIPE, SIG_IGN); G = mmap(0, 0xE800000, 3, MAP_ANON | MAP_PRIVATE, -1, 0); uint64_t o = g_base + AR_ORIG, other = g_base + 0x123456; memcpy(G + AR_SLOT, &o, 8); pthread_create(&p, 0, dbg, 0); pthread_create(&p, 0, game, 0); usleep(100000); { uint64_t e = 0x777; memcpy(G + AR_PED, &e, 8); }
    #define GO(x) (g_go.phase = 3, g_go.ent = 9, g_te.to[0] = x, g_te.exact = 1, g_te.t0 = g_te.t = now_ms(), g_te.st = 1, te_new())
    if (argc > 1) goto second;
    run(50, 0); ok(clean() && !prot, "istenmeden bir sey yapilmaz");
    sp_begin(42, 6); run(5000, 1); ok(g_mk.st == 4 && !g_mk.why && g_mk.old[0] == 42 && prot == 1, "araba"); g_mk.st = 0; run(3000, 2); ok(clean(), "araba sonrasi temiz");
    LOSE = 1; sp_begin(43, 6); run(9000, 1); ok(!g_mk.why && g_mk.old[0] == 43, "kaybolan yazmalarla"); g_mk.st = 0; run(5000, 2); ok(clean(), "yine temiz"); LOSE = 0;
    STARS = 4; on_wanted = 1; run(4000, 3); usleep(50000); ok(pol_live() && !STARS, "aranma yok"); sp_begin(44, 6); run(4000, 1); ok(!g_mk.why && g_mk.old[0] == 44 && pol_live(), "ikisi birlikte"); g_mk.st = 0;
    STARS = 2; ok(!pol_clear() && !STARS, "silme"); on_wanted = 0; run(4000, 2); ok(clean() && !g_po.on, "kapaninca temiz");
    on_wanted = 1; run(4000, 3); memset(&g_rm, 0, sizeof g_rm); memset(&g_po, 0, sizeof g_po); g_rm.pid = g_pid; on_wanted = 0; usleep(5100000); run(4000, 0); ok(clean(), "yarida kalan trainer'in parcasi toplanir");
    on_wanted = 1; run(4000, 3); sp_end(); ok(clean(), "cikista temiz"); on_wanted = 0;
    memcpy(G + AR_SLOT, &other, 8); sp_begin(45, 6); run(3000, 1); { uint64_t v; memcpy(&v, G + AR_SLOT, 8); ok(g_mk.why == SP_OTHER && v == other && !G[AR_ROOM], "baskasinin isine dokunulmaz"); } memcpy(G + AR_SLOT, &o, 8); g_mk.st = 0;
    G[AR_ROOM + 9] = 1; sp_begin(45, 6); run(3000, 1); ok(g_mk.why == SP_ROOM && G[AR_ROOM + 9] == 1, "dolu yer"); G[AR_ROOM + 9] = 0; g_mk.st = 0;
    FROZEN = 1; sp_begin(46, 6); run(9000, 1); ok(g_mk.why == SP_PAUSED, "duraklatilmis"); g_mk.st = 0; run(3000, 2); FROZEN = 0; ok(clean(), "duraklatilmis, sonra temiz");
    sp_begin(47, 6); run(1200, 0); g_pid = 78; memset(G + AR_ROOM, 0, AR_SIZE); memcpy(G + AR_SLOT, &o, 8); g_mk.st = 0; run(200, 0); ok(!g_rm.st && clean(), "oyun yeniden acilinca");
    GO(2); run(20, 0); ok(g_go.phase == 3, "baslamadan bitmez"); run(2500, 0); ok(!g_go.phase && !g_te.st && !g_goback, "isinlanma"); GO(1); run(2500, 0); ok(!g_go.phase && g_goback == 1, "geri donus sayilir"); run(2500, 0); ok(clean(), "isinlanma sonrasi temiz");
    memcpy(G + AR_SLOT, &other, 8); GO(2); run(1500, 0); ok(g_go.phase == 1, "olmazsa eski yol"); memcpy(G + AR_SLOT, &o, 8); g_go.phase = 0;
    ok(guns_ask("/x ") && guns_ask("/w/12345678 ") && guns_ask("/c/11 ") && guns_ask("/c ") && guns_ask("/w ") && guns_ask("/b/9 ") && guns_ask("/c/3x ") && guns_ask("/") && !g_wp.guns, "bozuk silah istegi"); { int n = 0; ok(!guns_ask("/w/5875B5DC "), "tek silah"); for (int i = 0; i < 64; i++) n += g_wp.pick[i >> 5] >> (i & 31) & 1; ok(n == 1, "bir tane"); g_wp.guns = 0; ok(!guns_ask("/b "), "en iyiler"); for (int i = n = 0; i < 64; i++) n += g_wp.pick[i >> 5] >> (i & 31) & 1; ok(n == 18, "her turden iki"); g_wp.guns = 0; for (int k = 0; k < 9; k++) { char b[8]; snprintf(b, 8, "/b/%d ", k); ok(!guns_ask(b), "turun en iyileri"); for (int i = n = 0; i < 64; i++) n += g_wp.pick[i >> 5] >> (i & 31) & 1; ok(n == 2, "iki tane"); g_wp.guns = 0; } ok(!guns_ask("/c/9 ") && g_wp.pick[0] == 15 && !g_wp.pick[1], "patlayicilar"); g_wp.guns = 0; } ok(!guns_ask(" "), "silah"); run(2500, 0); ok(g_wp.done == 1 && g_wp.n == 7, "silahlar geldi"); on_car = 1; g_rm.why = 0; run(1500, 0); ok(care_live() && !pol_live() && GUARDS == 1, "araba korumasi"); { uint64_t c = 9; memcpy(G + CAR_PTR, &c, 8); } ok(!fix_ask(), "onar"); run(200, 0); ok(!g_fixask && g_po.repair == 1, "onarildi"); on_car = 0; run(2500, 0); ok(clean() && !g_po.on, "hepsi kapaninca temiz");
    on_power = 2; run(1500, 0); { uint32_t f = 0; ok(fast_live() && !rd(SP_AT(fast), &f, 4) && f == 24, "araba gucu"); } on_power = 1; run(200, 0); ok(g_po.want == AR_FAST, "guc seviyesi"); on_power = 0; run(2500, 0); ok(clean() && !fast_live(), "guc kapaninca temiz");
    on_god = 1; run(1500, 0); ok(god_live() && !care_live(), "karakter korumasi"); ok(!ride_ask(0), "bin"); run(400, 0); ok(!g_ri.st && g_ri.res == 1, "bindi"); ride_ask(1); run(400, 0); ok(g_ri.res == -1, "yolcu yeri yok"); on_god = 0; run(2500, 0); ok(clean() && !g_po.on, "kapaninca yine temiz"); on_god = 1; run(1500, 0); sp_end(); ok(clean(), "korurken cikis"); on_god = 0;
    goto end; second:;
    #define KI(ms) { unsigned t = now_ms(); while (g_ki.st && now_ms() - t < ms) { sp_step(); usleep(3000); } }
    ok(ki_ask(0, KI_SELF) == -1, "donecek kimse yok"); ok(!ki_ask(42, KI_BE), "gecis"); KI(5000); ok(g_ki.res == KI_DONE && g_ki.now == 42 && g_ki.lead[0] == 8 && g_ki.mine[0] == 42, "gecti"); run(2500, 0); ok(clean(), "gecis sonrasi temiz");
    on_god = on_car = 1; run(1800, 0); ok(god_live() && care_live(), "korumalar acik"); ki_ask(43, KI_BE); KI(8000); ok(g_ki.res == KI_DONE && g_ki.now == 43 && g_ki.lead[0] == 8, "korumalar acikken gecis"); run(3500, 0); ok(god_live() && care_live() && !g_rm.blob, "korumalar geri geldi");
    ki_ask(13, KI_BE); KI(8000); ok(g_ki.res == KI_NOMODEL && g_ki.now == 43, "olmayan karakter"); run(3000, 0); ki_ask(7, KI_BESIDE); KI(8000); ok(g_ki.res == KI_DONE && g_ki.now == 43, "yanina getirme"); NOPL = 1; ki_ask(0, KI_SELF); KI(8000); NOPL = 0; ok(g_ki.res == KI_DONE && !g_ki.now && !g_ki.lead[0], "kendine donus"); run(3500, 0); ok(god_live(), "sonra koruma"); on_god = on_car = 0; run(2500, 0); ok(clean(), "temiz");
    GO(2); run(30, 0); ki_ask(44, KI_BE); KI(9000); ok(g_ki.res == KI_DONE && !g_go.phase, "isinlanirken gecis"); run(2500, 0); LEAD = 0; ki_ask(0, KI_SELF); KI(8000); ok(g_ki.res == KI_NOLEAD && !g_ki.lead[0] && !g_ki.now, "karakter kaybolmus"); LEAD = 1; run(2500, 0);
    ki_ask(45, KI_BE); run(1500, 0); ki_ask(46, KI_BE); SLOWK = 1; run(300, 0); g_pid = 79; memset(G + AR_ROOM, 0, AR_SIZE); memcpy(G + AR_SLOT, &o, 8); run(200, 0); ok(!g_ki.st && !g_ki.lead[0] && clean(), "oyun kapaninca unutulur"); SLOWK = 0; ki_ask(47, KI_BE); run(900, 0); sp_end(); ok(clean(), "gecerken cikis");
    end: printf("%d deneme, %d hata\n", all, bad); return !!bad; }
'''
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-O1', '-w', '-fsanitize=address,undefined', '-o', t + '/t', t + '/t.c'], check=True); p = [subprocess.Popen([t + '/t'] + a) for a in ([], ['2'])]; raise SystemExit(max(abs(x.wait()) for x in p))
