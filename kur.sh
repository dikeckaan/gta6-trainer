#!/bin/sh
# Installs gta6-trainer.elf on the PS5: upload, hand over, start, put the switches back as they were. PS5=<address> sh kur.sh
cd "$(dirname "$0")" || exit 1; P=http://${PS5:-192.168.2.62}; H='X-PLDMGR-Request: 1'
python3 -I fw.py gta6-trainer.elf | grep -q '14.42 \[.*0x1442' || { echo "ELF 14.40 icin derlenmemis, kurulmadi"; exit 1; }
ON=$(curl -s -m 6 $P:6171/api/state | python3 -I -c 'import json,sys
try: d=json.load(sys.stdin)
except ValueError: sys.exit()
print(" ".join(k for k in ("god","health","ammo","car","flip","focus","stamina","wanted","profile","freeze","money","season","vig","dof","flare","mandy","naked","nitro2","nitro5","nitro10") if d.get(k)==1))')
curl -s -f -m 40 -H "$H" -H 'Content-Type: application/octet-stream' --data-binary @gta6-trainer.elf "$P:8084/manage:upload?filename=gta6-trainer.elf&mode=replace" || { echo "yuklenemedi, Payload Manager acik mi?"; exit 1; }; echo
curl -s -m 6 -X POST -H 'X-Trainer: 1' $P:6171/api/swap >/dev/null; sleep 1
curl -s -m 20 -X POST -H "$H" "$P:8084/loadpayload:/data/pldmgr/payloads/local/gta6-trainer/gta6-trainer.elf"; echo
for i in 1 2 3 4 5 6 7 8; do curl -s -m 2 $P:6171/api/state >/dev/null && break; sleep 1; done
for u in $ON; do curl -s -m 8 -X POST -H 'X-Trainer: 1' $P:6171/api/$u/1 >/dev/null; done; echo "geri acilan: $ON"
curl -s -m 8 -X POST -H 'X-Trainer: 1' $P:6171/api/find >/dev/null
curl -s -m 6 $P:6171/api/state | python3 -I -c 'import json,sys; d=json.load(sys.stdin); print("trainer calisiyor, pid",d["pid"],"hata",d["fail"])'
