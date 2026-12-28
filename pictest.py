"""The picture options of trainer.c against a made-up effect list, with refused writes: python3 -I pictest.py"""
import os,re,subprocess,tempfile
s=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'trainer.c'),encoding='utf-8').read()
a=s[s.index('enum { P_DOF = 2'):s.index('static int pic_set(int want)')]; a+=s[s.index('static int pic_set(int want)'):s.index('/* the trainer goes away: give the picture back')]
a+=re.search(r'static int pic_sw\(.*',s)[0]+'\n'; a=a.replace('/data/gta6-trainer-vig.bin','vig.bin').replace('usleep(','(void)(')
H=r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#define VA_TCNOW 0x10ull
#define VA_TCLIST 0x40ull
#define VA_TCVALS 0x80ull
#define HP 0x1000000000ull
static uint8_t G[0x4000], M[1<<20]; static uint64_t g_base = 0x5000000; static int g_pid = 7, refuse, seen; 
static uint8_t *at(uint64_t a, size_t n) { if (a >= g_base && a + n <= g_base + sizeof G) return G + (a - g_base); if (a >= HP && a + n <= HP + sizeof M) return M + (a - HP); return 0; }
static int rd(uint64_t a, void *o, size_t n) { uint8_t *p = at(a, n); if (!p) return -1; memcpy(o, p, n); return 0; }
static int wr(uint64_t a, const void *o, size_t n) { if (refuse && seen++ % refuse == 0) return -1; memcpy(at(a, n), o, n); return 0; }
static int wr_clock(uint64_t v, const void *o, size_t n) { return wr(g_base + v, o, n); }
static int heap(uint64_t a, size_t n) { return a >= HP && a + n <= HP + sizeof M; }
static int player(void) { return 0; } static int clock_ok(void) { return 1; }
'''
T=r'''
static int ok, bad;
#define T_(x) do { if (x) ok++; else { bad++; printf("FAIL %d %s\n", __LINE__, #x); } } while (0)
#define F(a) (*(float *)at(a, 4))
#define U(a) (*(uint32_t *)at(a, 4))
#define Q(a) (*(uint64_t *)at(a, 8))
int main(void) {
    uint64_t L = HP, E = HP + 0x2000, R = HP + 0x10000; unlink("vig.bin"); Q(g_base + VA_TCLIST) = L; *(uint16_t *)at(g_base + VA_TCLIST + 8, 2) = 200; U(g_base + VA_TCNOW) = -1u;
    for (int i = 0; i < 200; i++) { uint64_t e = E + i * 0x60, r = R + i * 72; Q(L + i * 8) = e; Q(e + 8) = r; U(e) = 2; U(e + 4) = 2; U(r) = i % 4 == 0 ? 746 : i % 4 == 1 ? 672 : i % 4 == 2 ? 833 : 747; F(r + 4) = i == 8 ? 3809.f : .5f; U(r + 12) = i % 4 == 1 ? 673 : 748; F(r + 16) = 36.f;
        if (i == 120) { U(e) = U(e + 4) = 6; U(e + 0x38) = PIC_NAME; for (int k = 0; k < 6; k++) { U(r + 12 * k) = PIC_OLD[k]; F(r + 12 * k + 4) = PIC_OLDV[k]; } } }
    static uint8_t M0[sizeof M]; memcpy(M0, M, sizeof M);
    for (refuse = 0; refuse < 5; refuse += 2) {
        T_(!vig_sw(1)); for (int i = 0; i < 20; i++) fx_set(fx_want(on_pic)); T_(F(R + 4) == 0 && F(R + 8 * 72 + 4) == 0 && F(R + 72 + 4) == .5f && F(R + 3 * 72 + 4) == .5f && F(R + 16) == 36);
        for (int i = 0; i < 20 && pic_sw(P_DOF, 1); i++); for (int i = 0; i < 20; i++) pic_set(on_pic), fx_set(fx_want(on_pic)); T_(on_pic == P_DOF && F(R + 72 + 4) == 1000 && F(R + 72 + 16) == 1 && F(R + 2 * 72 + 4) == .5f && U(g_base + VA_TCNOW) == 120);
        for (int i = 0; i < 20 && pic_sw(P_FLARE, 1); i++); for (int i = 0; i < 20; i++) pic_set(on_pic), fx_set(fx_want(on_pic)); T_(F(R + 2 * 72 + 4) == 0 && U(E + 120 * 0x60) == 3);
        g_fxon = 0; g_nfx = 0; fx_load(); T_(g_fxon == -1 && g_nfx > 190); /* another trainer takes over */
        T_(!vig_sw(0)); for (int i = 0; i < 20; i++) fx_set(fx_want(on_pic)); T_(F(R + 4) == .5f && F(R + 8 * 72 + 4) == 3809.f && F(R + 72 + 4) == 1000);
        for (int i = 0; i < 40 && pic_set(0); i++); on_pic = 0; for (int i = 0; i < 40 && fx_set(0); i++); U(g_base + VA_TCNOW) = -1u; T_(!memcmp(M, M0, sizeof M) && !g_fxon && access("vig.bin", F_OK)); }
    printf("pictest: %d ok, %d bad\n", ok, bad); return bad != 0; }
'''
with tempfile.TemporaryDirectory() as d:
    open(d+'/t.c','w').write(H+a+T); subprocess.run(['/usr/bin/cc','-std=gnu17','-fsanitize=undefined','-fno-sanitize=alignment','-Wall','-Wno-unused','-Wno-empty-body','-g','-o',d+'/t',d+'/t.c'],check=True); raise SystemExit(subprocess.run([d+'/t'],cwd=d).returncode)
