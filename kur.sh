#!/bin/sh
# GTA VI trainer'ı PS5'e kurar. Yalnız curl ister.   sh kur.sh 192.168.1.50   (192.168.1.50 yerine PS5'in adresi)
# İndirmeden: curl -fsSL https://raw.githubusercontent.com/dikeckaan/gta6-trainer/main/kur.sh | sh -s -- 192.168.1.50
U=https://github.com/dikeckaan/gta6-trainer/releases/latest/download/gta6-trainer.elf
S="god health ammo car flip focus stamina wanted profile freeze money season vig dof flare mandy valentina naked nitro2 nitro5 nitro10 relfix fuel track unlock"
dur() { echo "HATA: $*" >&2; exit 1; }
D=; [ -f "$0" ] && D=$(cd "$(dirname "$0")" && pwd)
IP=${1:-$PS5}; [ -z "$IP" ] && [ -n "$D" ] && [ -f "$D/.ps5" ] && IP=$(cat "$D/.ps5")
[ -z "$IP" ] && { printf "PS5'in IP adresi (Ayarlar > Ağ > Bağlantı durumunu görüntüle): "; read -r IP </dev/tty; }
case $IP in ''|*[!0-9.]*) dur "adres 192.168.1.50 gibi olmalı";; esac
P=http://$IP; PM=$P:${PM_PORT:-8084}
if [ -n "$D" ] && [ -f "$D/gta6-trainer.elf" ]; then F=$D/gta6-trainer.elf
else
    T=$(mktemp -d) || exit 1; trap 'rm -r "$T"' EXIT; F=$T/gta6-trainer.elf
    echo "Trainer indiriliyor"; curl -fsSL -m 60 -o "$F" "$U" || dur "indirilemedi, internet var mı?"
fi
[ "$(head -c 4 "$F" | tail -c 3)" = ELF ] || dur "dosya bozuk: $F"

durum() { curl -s -m 4 "$P:6171/api/state"; }
yaz() { curl -s -m 8 -X POST -H 'X-Trainer: 1' "$P:6171/api/$1" >/dev/null; }
ACIK=; J=$(durum | tr ',{' '\n\n'); for k in $S; do echo "$J" | grep -q "^\"$k\":1$" && ACIK="$ACIK $k"; done
for k in 1 2; do echo "$J" | grep -q "^\"power\":\[$k$" && ACIK="$ACIK power$k"; done

if curl -s -o /dev/null -m 5 "$PM/version"; then
    H='X-PLDMGR-Request: 1'; echo "Payload Manager'a yükleniyor"
    yukle() { curl -s -f -m 40 -o /dev/null -H "$H" -H 'Content-Type: application/octet-stream' --data-binary "@$F" "$PM/manage:upload?filename=gta6-trainer.elf&mode=replace"; }
    yukle || { sleep 2; yukle; } || dur "Payload Manager dosyayı almadı"
    [ -n "$J" ] && { yaz swap; sleep 1; }
    curl -s -f -m 20 -o /dev/null -X POST -H "$H" "$PM/loadpayload:/data/pldmgr/payloads/local/gta6-trainer/gta6-trainer.elf" || dur "Payload Manager trainer'ı başlatamadı"
elif command -v nc >/dev/null && nc -z -w 3 "$IP" 9021 2>/dev/null; then
    echo "Payload Manager yok, doğrudan başlatılıyor (PS5 kapanınca yeniden kurman gerekir)"
    [ -n "$J" ] && { yaz swap; sleep 1; }
    nc -w 5 "$IP" 9021 <"$F" >/dev/null || dur "PS5 dosyayı almadı"
else dur "PS5'e ulaşılamadı ($IP). Jailbreak yapılmış, Payload Manager açık ve bu cihaz aynı ağda mı?"; fi

for i in 1 2 3 4 5 6 7 8 9 10; do R=$(durum); [ -n "$R" ] && break; sleep 1; done
[ -n "$R" ] || dur "yüklendi ama sayfası açılmadı: $P:6171"
for k in $ACIK; do yaz "$k/1"; done; [ -n "$ACIK" ] && echo "Açık hileler geri açıldı:$ACIK"
yaz find; [ -n "$D" ] && [ -w "$D" ] && echo "$IP" >"$D/.ps5"
echo "Kuruldu. Telefondan ya da bilgisayardan aç: $P:6171"
