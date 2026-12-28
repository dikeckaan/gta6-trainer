#!/usr/bin/env python3
# Which requests trainer.c takes, and that a slow sender does not hold it up: python3 -I nettest.py
import os, subprocess, tempfile
s = open(os.path.dirname(os.path.abspath(__file__)) + '/trainer.c', encoding='utf8').read()
C = r"""
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <time.h>
static unsigned skew; static unsigned now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned)(t.tv_sec * 1000 + t.tv_nsec / 1000000) + skew; }
static int slow_; static ssize_t recv_(int fd, void *o, size_t n, int f) { if (slow_) { skew += 900; n = 1; *(char *)o = 'x'; return 1; } return recv(fd, o, n, f); }
#define recv recv_
""" + s[s.index('static const char *head('):s.index('static char g_req[24];')] + r"""
static int bad, all; static void ok(int c, const char *n) { all++; if (!c) { bad++; printf("KALDI: %s\n", n); } }
int main(int c, char **v) { (void)c;
#define P "POST /api/god/1 HTTP/1.1\r\n"
    ok(ours(P "Host: 192.168.1.50:6171\r\nX-Trainer: 1\r\n\r\n"), "sayfa"); ok(ours(P "host: 10.0.0.7\r\nx-trainer: 1\r\n\r\n"), "kucuk harf"); ok(ours(P "X-Trainer: 1\r\n\r\n"), "Host yok"); ok(ours(P "Host: localhost:6171\r\nX-Trainer: 1\r\n\r\n"), "localhost");
    ok(!ours(P "Host: 10.0.0.7:6171\r\n\r\na=\r\nX-Trainer: 1\r\n\r\n"), "govdedeki isaret"); ok(!ours("POST /api/god/1?X-Trainer: 1 HTTP/1.1\r\nHost: 10.0.0.7\r\n\r\n"), "adresteki isaret"); ok(!ours(P "Referer: X-Trainer: 1\r\nHost: 10.0.0.7\r\n\r\n"), "baska basliktaki"); ok(!ours(P "X-Trainer: 12\r\n\r\n") && !ours(P "X-Trainer: 1\r\n"), "yanlis, yarim");
    ok(!ours(P "Host: kotu.example:6171\r\nX-Trainer: 1\r\n\r\n") && !ours(P "Host: 1.2.3.4.example\r\nX-Trainer: 1\r\n\r\n") && !ours(P "Host: localhost.example\r\nX-Trainer: 1\r\n\r\n") && !ours(P "Host: 10.0.0.7:6171x\r\nX-Trainer: 1\r\n\r\n"), "alan adi");
    int f[2]; socketpair(AF_UNIX, SOCK_STREAM, 0, f); const char *q = P "Content-Length: 6\r\nX-Trainer: 1\r\n\r\n[1"; write(f[1], ",22]", 4); ok(!list_in(f[0], q, strlen(q), v[1]), "liste"); char b[9] = {0}; int d = open(v[1], O_RDONLY); read(d, b, 8); close(d); ok(!strcmp(b, "[1,22]"), "listenin ici");
    q = P "Content-Length: 6\r\n\r\nX-Trainer: 1\r\n"; ok(list_in(f[0], q, strlen(q), v[1]) == -1, "listede govdedeki isaret"); q = P "Content-Length: 9000\r\nX-Trainer: 1\r\n\r\n["; slow_ = 1; unsigned t = now_ms(); ok(list_in(f[0], q, strlen(q), v[1]) == -1 && now_ms() - t < 7000, "damla damla");
    printf("%d deneme, %d hata\n", all, bad); return !!bad; }
"""
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-w', '-fsanitize=address,undefined', '-o', t + '/t', t + '/t.c'], check=True); raise SystemExit(subprocess.run([t + '/t', t + '/liste.json']).returncode)
