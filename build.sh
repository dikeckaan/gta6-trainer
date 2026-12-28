#!/bin/sh
set -e; cd "$(dirname "$0")"; K=../ps5-payload-sdk
export LLVM_CONFIG=/opt/homebrew/opt/llvm/bin/llvm-config PATH=/opt/homebrew/opt/llvm/bin:/opt/homebrew/opt/lld/bin:$PATH
python3 -I -c "
for n,f in ('PAGE','page.html'),('SONGS','songs.json'),('GIYSI','giysiler.json'):
    print('static const char '+n+'[] ='); [print('\"'+l.replace(chr(92),chr(92)*2).replace('\"',chr(92)+'\"')+chr(92)+'n\"') for l in open(f,encoding='utf-8').read().splitlines()]; print(';')" > page.h
for p in araba kisi; do
clang -target x86_64-unknown-none-elf -Wall -Wextra -Werror -Oz -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fvisibility=hidden -fPIC -mno-red-zone -fno-vectorize -fno-slp-vectorize -c $p.c -o $p.o
ld.lld -static --no-relax -T araba.ld -e ${p}_in -o $p.elf $p.o; llvm-readelf -r $p.elf | grep -q 'no relocations' ; llvm-objcopy --set-section-flags .all=alloc,load,contents -O binary $p.elf $p.bin
python3 -I -c "
import sys; p=sys.argv[1]; d=open(p+'.bin','rb').read(); assert 300<len(d)<=0x2240,len(d); print('static const unsigned char '+p.upper()+'[] = {'); [print(','.join(map(str,d[i:i+32]))+',') for i in range(0,len(d),32)]; print('};')" $p > ${p}_bin.h; rm -f $p.o $p.elf $p.bin
done
$K/bin/prospero-clang -Wall -Wextra -Werror -O2 -o gta6-trainer.elf trainer.c ptwalk.c && ls -la gta6-trainer.elf
python3 -I fw.py gta6-trainer.elf | grep -q '14.42 \[.*0x1442' || { echo "ELF 14.40 icin derlenmemis"; exit 1; }
