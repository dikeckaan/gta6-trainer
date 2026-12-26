/* gta6-probe: READ-ONLY memory viewer for the running GTA VI process.
 * There is no write path in this program. It only reads mappings that are
 * readable and not executable, and only answers the listed addresses. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include <ps5/mdbg.h>

#define PORT 6170
#define IDLE_MS (20 * 60 * 1000)
#define CHUNK (1u << 20)
#define MAXPAT 8
#define MAXHITS 4096

typedef struct { char u[45]; char message[3075]; } notify_t;
int sceKernelSendNotificationRequest(int, notify_t *, size_t, int);
int sceKernelGetAppInfo(pid_t, void *);

struct region { uint64_t s, e; int prot, type; };
static struct region *g_r; static unsigned g_nr;
static pid_t g_pid; static uint64_t g_base; static char g_title[16];
static uint8_t g_buf[CHUNK + 16];
static uint64_t g_set[2048]; static unsigned g_ns; static uint8_t g_bloom[1 << 16];
static inline unsigned bh(uint64_t x) { return (unsigned)((x * 0x9E3779B97F4A7C15ull) >> 45); }

static void say(const char *m) {
    notify_t n; memset(&n, 0, sizeof n);
    snprintf(n.message, sizeof n.message, "%s", m);
    sceKernelSendNotificationRequest(0, &n, sizeof n, 0);
}
static int sendall(int fd, const void *b, size_t n) {
    const uint8_t *p = b;
    while (n) { ssize_t k = send(fd, p, n, 0); if (k <= 0) return -1; p += k; n -= (size_t)k; }
    return 0;
}
static int find_game(void) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t sz = 0; uint8_t *b, *p; g_pid = 0;
    if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return -1;
    sz += sz / 4; if (!(b = malloc(sz))) return -1;
    if (sysctl(mib, 4, b, &sz, NULL, 0)) { free(b); return -1; }
    for (p = b; p < b + sz;) {
        struct kinfo_proc *k = (struct kinfo_proc *)p;
        if (k->ki_structsize <= 0) break;
        p += k->ki_structsize;
        if (strncmp(k->ki_comm, "eboot.bin", 9) || k->ki_pid <= 0) continue;
        uint8_t info[0x100]; memset(info, 0, sizeof info);
        if (sceKernelGetAppInfo(k->ki_pid, info)) continue;
        for (size_t i = 0; i + 9 <= sizeof info; i++)
            if (!memcmp(info + i, "PPSA01547", 9)) { g_pid = k->ki_pid; memcpy(g_title, info + i, 9); g_title[9] = 0; }
    }
    free(b);
    if (!g_pid) return -1;
    uint32_t h; intptr_t a;
    if (kernel_dynlib_handle(g_pid, "eboot.bin", &h)) return -1;
    a = kernel_dynlib_mapbase_addr(g_pid, h);
    if (a <= 0) return -1;
    g_base = (uint64_t)a; return 0;
}
static int load_maps(void) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, (int)g_pid};
    size_t sz = 0; uint8_t *b, *p; unsigned cap = 0;
    free(g_r); g_r = NULL; g_nr = 0;
    if (sysctl(mib, 4, NULL, &sz, NULL, 0) || !sz) return -1;
    sz += sz / 4 + 4096; if (!(b = malloc(sz))) return -1;
    if (sysctl(mib, 4, b, &sz, NULL, 0)) { free(b); return -1; }
    for (p = b; p + offsetof(struct kinfo_vmentry, kve_path) <= b + sz;) {
        struct kinfo_vmentry *k = (struct kinfo_vmentry *)p;
        if (k->kve_structsize <= 0 || p + k->kve_structsize > b + sz) break;
        p += k->kve_structsize;
        if (g_nr == cap) { cap = cap ? cap * 2 : 512; struct region *n = realloc(g_r, cap * sizeof *n); if (!n) break; g_r = n; }
        g_r[g_nr++] = (struct region){k->kve_start, k->kve_end, k->kve_protection, k->kve_type};
    }
    free(b); return g_nr ? 0 : -1;
}
static int readable(uint64_t a, uint64_t n) {
    uint64_t end = a + n; if (end < a) return 0;
    while (a < end) {
        unsigned i; int ok = 0;
        for (i = 0; i < g_nr; i++)
            if (a >= g_r[i].s && a < g_r[i].e) {
                ok = (g_r[i].prot & KVME_PROT_READ) && !(g_r[i].prot & KVME_PROT_EXEC) &&
                     (g_r[i].type != KVME_TYPE_DEVICE || (g_r[i].prot == 3 && g_r[i].e - g_r[i].s >= (16u << 20)));
                if (ok) a = g_r[i].e;
                break;
            }
        if (!ok) return 0;
    }
    return 1;
}
static int rd(uint64_t a, void *o, size_t n) { return mdbg_copyout(g_pid, (intptr_t)a, o, n); }

static int serve(int fd) {
    char line[1024]; size_t n = 0; char out[256];
    for (;;) {
        struct pollfd pf = {fd, POLLIN, 0};
        if (poll(&pf, 1, IDLE_MS) <= 0) return 1;
        n = 0;
        for (;;) { char c; if (recv(fd, &c, 1, 0) != 1) return 0; if (c == '\n') break; if (n < sizeof line - 1) line[n++] = c; }
        line[n] = 0;
        if (line[0] == 'I') {
            int r = find_game(); if (!r) r = load_maps();
            int l = snprintf(out, sizeof out, "%s pid=%d title=%s base=%llx regions=%u fw=%08x\n", r ? "ERR" : "OK", (int)g_pid, g_title, (unsigned long long)g_base, g_nr, kernel_get_fw_version());
            if (sendall(fd, out, (size_t)l)) return 0;
        } else if (line[0] == 'M') {
            for (unsigned i = 0; i < g_nr; i++) {
                int l = snprintf(out, sizeof out, "%llx %llx %x %d\n", (unsigned long long)g_r[i].s, (unsigned long long)g_r[i].e, g_r[i].prot, g_r[i].type);
                if (sendall(fd, out, (size_t)l)) return 0;
            }
            if (sendall(fd, ".\n", 2)) return 0;
        } else if (line[0] == 'R') {
            unsigned long long a = 0; unsigned len = 0; uint32_t rc = 1;
            if (sscanf(line + 1, "%llx %x", &a, &len) == 2 && len && len <= CHUNK && readable(a, len)) {
                memset(g_buf, 0, len); rc = rd(a, g_buf, len) ? 2 : 0;
            }
            uint32_t hdr[2] = {rc, rc ? 0 : len};
            if (sendall(fd, hdr, 8) || (!rc && sendall(fd, g_buf, len))) return 0;
        } else if (line[0] == 'S' || line[0] == 'T') { /* S/T start end align v1 ... : 8-byte / 4-byte values */
            const uint64_t mask = line[0] == 'T' ? 0xffffffffull : ~0ull; const size_t w = line[0] == 'T' ? 4 : 8;
            unsigned long long s = 0, e = 0, v[MAXPAT]; unsigned al = 8, nv = 0, hits = 0; char *t = strtok(line + 1, " ");
            if (t) { s = strtoull(t, NULL, 16); t = strtok(NULL, " "); }
            if (t) { e = strtoull(t, NULL, 16); t = strtok(NULL, " "); }
            if (t) { al = (unsigned)strtoul(t, NULL, 16); t = strtok(NULL, " "); }
            while (t && nv < MAXPAT) { v[nv++] = strtoull(t, NULL, 16); t = strtok(NULL, " "); }
            unsigned long long bad = 0;
            if (nv && (al == 4 || al == 8) && e > s && readable(s, e - s))
                for (uint64_t a = s; a < e && hits < MAXHITS; a += CHUNK) {
                    size_t want = e - a < CHUNK ? (size_t)(e - a) : CHUNK;
                    if (rd(a, g_buf, want)) { bad++; continue; }
                    for (size_t i = 0; i + w <= want && hits < MAXHITS; i += al) {
                        uint64_t x; memcpy(&x, g_buf + i, 8); x &= mask;
                        for (unsigned j = 0; j < nv; j++) if (x == v[j]) {
                            int l = snprintf(out, sizeof out, "%llx %u\n", (unsigned long long)(a + i), j); hits++;
                            if (sendall(fd, out, (size_t)l)) return 0;
                        }
                    }
                }
            int l = snprintf(out, sizeof out, ". hits=%u bad=%llu\n", hits, bad);
            if (sendall(fd, out, (size_t)l)) return 0;
        } else if (line[0] == 'C') { g_ns = 0; memset(g_bloom, 0, sizeof g_bloom); if (sendall(fd, "OK\n", 3)) return 0;
        } else if (line[0] == 'L') {
            for (char *t = strtok(line + 1, " "); t && g_ns < 2048; t = strtok(NULL, " ")) {
                uint64_t v = strtoull(t, NULL, 16); g_set[g_ns++] = v; g_bloom[bh(v) >> 3] |= (uint8_t)(1u << (bh(v) & 7)); }
            if (sendall(fd, "OK\n", 3)) return 0;
        } else if (line[0] == 'X') { /* X start end : 8-aligned qwords that are in the set */
            unsigned long long s = 0, e = 0; unsigned hits = 0, bad = 0;
            if (sscanf(line + 1, "%llx %llx", &s, &e) == 2 && e > s && readable(s, e - s))
                for (uint64_t a = s; a < e && hits < MAXHITS; a += CHUNK) {
                    size_t want = e - a < CHUNK ? (size_t)(e - a) : CHUNK;
                    if (rd(a, g_buf, want)) { bad++; continue; }
                    for (size_t i = 0; i + 8 <= want && hits < MAXHITS; i += 8) {
                        uint64_t x; memcpy(&x, g_buf + i, 8); unsigned h = bh(x);
                        if (!(g_bloom[h >> 3] & (1u << (h & 7)))) continue;
                        for (unsigned j = 0; j < g_ns; j++) if (g_set[j] == x) {
                            int l = snprintf(out, sizeof out, "%llx %llx\n", (unsigned long long)(a + i), (unsigned long long)x); hits++;
                            if (sendall(fd, out, (size_t)l)) return 0;
                            break;
                        }
                    }
                }
            int l = snprintf(out, sizeof out, ". hits=%u bad=%u\n", hits, bad);
            if (sendall(fd, out, (size_t)l)) return 0;
        } else if (line[0] == 'V') { /* V start end x0 x1 y0 y1: places inside the box, plain (0) or in 64 m squares (1) */
            unsigned long long s = 0, e = 0; unsigned hits = 0, bad = 0; float x0, x1, y0, y1;
            if (sscanf(line + 1, "%llx %llx %f %f %f %f", &s, &e, &x0, &x1, &y0, &y1) == 6 && e > s && readable(s, e - s))
                for (uint64_t a = s; a < e && hits < 60000; a += CHUNK) {
                    size_t want = e - a < CHUNK ? (size_t)(e - a) : CHUNK;
                    if (rd(a, g_buf, want)) { bad++; continue; }
                    memset(g_buf + want, 0, 16);
                    for (size_t i = 0; i + 16 <= want && hits < 60000; i += 4) {
                        float f[3]; int16_t q[2]; int k = -1; memcpy(f, g_buf + i, 12); memcpy(q, g_buf + i + 12, 4);
                        if (f[0] >= x0 && f[0] <= x1 && f[1] >= y0 && f[1] <= y1) k = 0;
                        else if (f[0] >= -33.f && f[0] <= 33.f && f[1] >= -33.f && f[1] <= 33.f && (q[0] || q[1])) {
                            float x = f[0] + 64.f * q[0], y = f[1] + 64.f * q[1];
                            if (x >= x0 && x <= x1 && y >= y0 && y <= y1 && f[2] > -200.f && f[2] < 1500.f && (f[0] != 0.f || f[1] != 0.f)) k = 1;
                        }
                        if (k < 0) continue;
                        int l = snprintf(out, sizeof out, "%llx %d %.3f %.3f %.3f\n", (unsigned long long)(a + i), k, (double)(k ? f[0] + 64.f * q[0] : f[0]), (double)(k ? f[1] + 64.f * q[1] : f[1]), (double)f[2]); hits++;
                        if (sendall(fd, out, (size_t)l)) return 0;
                    }
                }
            int l = snprintf(out, sizeof out, ". hits=%u bad=%u\n", hits, bad);
            if (sendall(fd, out, (size_t)l)) return 0;
        } else if (line[0] == 'Q') { sendall(fd, "BYE\n", 4); return 1; }
        else if (sendall(fd, "?\n", 2)) return 0;
    }
}
int main(void) {
    signal(SIGPIPE, SIG_IGN);
    int s = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = htonl(INADDR_ANY);
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 1)) { say("GTA6 okuma testi: port acilamadi"); return 1; }
    say("GTA6 okuma testi hazir (yalniz okur, hicbir sey degistirmez)");
    for (;;) {
        struct pollfd pf = {s, POLLIN, 0};
        if (poll(&pf, 1, IDLE_MS) <= 0) break;
        struct sockaddr_in c; socklen_t cl = sizeof c;
        int fd = accept(s, (struct sockaddr *)&c, &cl);
        if (fd < 0) continue;
        if (c.sin_addr.s_addr != inet_addr(ALLOW1) && c.sin_addr.s_addr != inet_addr(ALLOW2)) { close(fd); continue; }
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
        int q = serve(fd); close(fd);
        if (q) break;
    }
    close(s); say("GTA6 okuma testi kapandi"); return 0;
}
