#!/bin/sh
# Sıradaki sürümü çıkarır. DENE=1 ile yalnız ne yapacağını yazar.
set -eu
cd "$(git rev-parse --show-toplevel)"
ELF=gta6-trainer.elf
[ "$(head -c 4 $ELF | od -An -tx1 | tr -d ' \n')" = 7f454c46 ] || { echo "$ELF bir ELF değil"; exit 1; }
# Derleme burada yapılmıyor: ELF, kaynağın son değişikliğiyle birlikte ya da ondan sonra kaydedilmiş olmalı.
KAYNAK=$(git log -1 --format=%H -- '*.c' '*.h' build.sh); DERLEME=$(git log -1 --format=%H -- $ELF)
git merge-base --is-ancestor "$KAYNAK" "$DERLEME" || { echo "Kaynak $ELF dosyasından yeni: önce build.sh, sonra commit"; exit 1; }
if git tag --points-at HEAD | grep -q '^v1\.[0-9]*$'; then echo "Bu kayıt zaten yayımlandı"; exit 0; fi
SON=$(git tag -l 'v1.*' | sed -n 's/^v1\.\([0-9][0-9]*\)$/\1/p' | sort -n | tail -1)
YENI=v1.$((${SON:--1} + 1))
NOT=$(mktemp); trap 'rm -f "$NOT"' EXIT
{
    echo "**Bu sürümde değişenler**"
    git log --no-merges --format='- %s' ${SON:+v1.$SON..}HEAD
    echo
    cat .github/surum-notu.md
} > "$NOT"
if [ -n "${DENE:-}" ]; then echo "== $YENI ($(wc -c < $ELF) bayt)"; cat "$NOT"; exit 0; fi
gh release create "$YENI" "$ELF" --target "$(git rev-parse HEAD)" --title "GTA6 Trainer $YENI (PS5, GTA VI 01.003.001)" --notes-file "$NOT" --latest
