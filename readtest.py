#!/usr/bin/env python3
# What trainer.c lets itself read and write, by the protection of the place: python3 -I readtest.py
import os, subprocess, tempfile
s = open(os.path.dirname(os.path.abspath(__file__)) + '/trainer.c', encoding='utf8').read()
C = '#include <stdio.h>\n#include <stdint.h>\n#define KVME_TYPE_DEVICE 3\nstatic int g_pid, N; static int mdbg_copyout(int p, intptr_t a, void *o, size_t n) { N++; return 0; }\nstruct region { uint64_t s, e; int prot, type; };\nstatic struct region R[] = {{0x400000, 0x8000000, 4, 1}, {0x8000000, 0x9000000, 5, 1}, {0x9000000, 0xA000000, 1, 1}, {0xA000000, 0xB000000, 3, 1}, {0xB000000, 0xC000000, 7, 1}, {0x1000000000, 0x1010000000, 3, 3}, {0x1010000000, 0x1020000000, 7, 3}}, *g_r = R; static unsigned g_nr = 7;\n' + s[s.index('static const struct region *region('):s.index('static struct timespec g_t0;')] + r"""
int main(void) { char b[8]; int bad = 0; static const int CAN[] = {0, 0, 1, 1, 1, 1, 0}; for (int i = 0; i < 7; i++) { int r = !rd(R[i].s + 16, b, 8); if (r != CAN[i]) { bad++; printf("KALDI: okuma %d\n", i); } if (heap(R[i].s + 16, 8) != (i == 5)) { bad++; printf("KALDI: yazma %d\n", i); } } printf("14 deneme, %d hata\n", bad); return !!bad; }
"""
with tempfile.TemporaryDirectory() as t:
    open(t + '/t.c', 'w').write(C); subprocess.run(['/usr/bin/cc', '-w', '-o', t + '/t', t + '/t.c'], check=True); raise SystemExit(subprocess.run([t + '/t']).returncode)
