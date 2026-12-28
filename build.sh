#!/bin/sh
set -e; cd "$(dirname "$0")"; K=../ps5-payload-sdk
export LLVM_CONFIG=/opt/homebrew/opt/llvm/bin/llvm-config PATH=/opt/homebrew/opt/llvm/bin:/opt/homebrew/opt/lld/bin:$PATH
python3 -I -c "
for n,f in ('PAGE','page.html'),('SONGS','songs.json'),('GIYSI','giysiler.json'):
    print('static const char '+n+'[] ='); [print('\"'+l.replace(chr(92),chr(92)*2).replace('\"',chr(92)+'\"')+chr(92)+'n\"') for l in open(f,encoding='utf-8').read().splitlines()]; print(';')" > page.h
$K/bin/prospero-clang -Wall -Wextra -Werror -O2 -o gta6-trainer.elf trainer.c ptwalk.c && ls -la gta6-trainer.elf
python3 -I fw.py gta6-trainer.elf | grep -q '14.42 \[.*0x1442' || { echo "ELF 14.40 icin derlenmemis"; exit 1; }
