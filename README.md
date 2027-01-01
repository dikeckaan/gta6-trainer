# gta6-trainer

GTA VI (PPSA01547, 01.003.001) için yalnız veri değiştiren PS5 trainer'ı. Oyunun koduna dokunmaz.
Başka bir oyun sürümünde kendini durdurur: adresler sürüme özeldir.

## Kurulum

Tek dosya var: [gta6-trainer.elf](https://github.com/dikeckaan/gta6-trainer/releases/latest/download/gta6-trainer.elf). PS5'te çalışır, bu yüzden Windows, Mac, Linux ya da telefondan aynı şekilde kurulur.

Gerekenler: jailbreak yapılmış PS5, açık [Payload Manager](https://github.com/itsPLK/ps5-payload-manager), GTA VI PPSA01547 01.003.001. Yalnız FW 14.40'ta (PS5 Pro) denendi.

1. `gta6-trainer.elf` dosyasını indir.
2. PS5 ile aynı ağdayken tarayıcıda `http://PS5-IP:8084` aç (PS5-IP: PS5'in ağ ayarlarında yazan adres).
3. **Get Payloads** sayfasında sağ üstteki yukarı ok simgesine bas, dosyayı seç.
4. **Dashboard** sayfasında **gta6 trainer**'a bas.
5. Oyunu aç, `http://PS5-IP:6171` adresinden hileleri aç kapat.

Sayfa telefonda ve bilgisayarda çalışır, hileler yedi bölümde durur: **Açık** (o an açık olan hileler, tek tuşla kapanır), **Karakter**, **Araba**, **Polis**, **Para**, **Dünya**, **Hikâye**. Telefonda bölümler altta, bilgisayarda soldadır. Bölümün yanındaki sayı, o bölümde kaç hilenin açık olduğunu gösterir. Üstte oyundaki saat, yıldızlar, can, para ve depo görünür.

**Arama** hileleri, çağrılabilecek arabaları ve şarkıları birlikte arar; Türkçe harf şart değildir ("isinlan" da olur). Bulunan arabayı **Çağır**, şarkıyı **Çal** tuşu doğrudan başlatır. Bilgisayarda `/` tuşu aramaya geçer, `Esc` temizler.

PS5 yeniden başlayınca yalnız 4. adımı tekrarla ya da Payload Manager'ın **Autoload** listesine ekle.

Mac ve Linux'ta tek komut (indirir, yükler, başlatır, açık hileleri geri açar):

```sh
curl -fsSL https://raw.githubusercontent.com/dikeckaan/gta6-trainer/main/kur.sh | sh -s -- PS5-IP
```

English: download the ELF, open `http://PS5-IP:8084` (Payload Manager), upload it under Get Payloads, start it from the Dashboard, then use `http://PS5-IP:6171`. Only tested on firmware 14.40 with GTA VI PPSA01547 01.003.001. The page is in Turkish.

## Geliştirme

- Sayfa yalnız PS5'in kendi ağından (aynı /24) açılır.
- `page.html` tek dosyadır, dışarıdan bir şey yüklemez. Yeni bir satır eklerken onu bir bölümün (`section.view`) içine koy: "Açık" listesi ve sayılar `.sw` anahtarlarından kendiliğinden çıkar. Satırın `data-ara` özelliğine, aranınca onu bulduracak öbür adları yaz.
- `sh kur.sh PS5-IP` yanındaki derlemeyi kurar, adresi `.ps5` dosyasında hatırlar. Payload Manager yoksa dosyayı 9021'e yollar.
- Derleme: `build.sh`, `../ps5-payload-sdk` yolunda ps5-payload-sdk ister. FW 14.40 için v0.50'den yeni crt gerekir
  (denenen commit: dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0).
- `probe.c`, `cl.py`, `comps.py`: adres bulmak için yalnız okuyan araç.

Ölümsüzlük nasıl çalışıyor (2026-12-25'te oyunda denendi):
- Bayraklar (1049, 540) tek başına hasarı kesmiyor. Asıl koruma can havuzu: normali 130, trainer 900.000 yapıyor (25 ms'de bir doldurur), kapatınca geri yazıyor.
- Can ve kondisyon aynı yapıda. Görünen toplamlar her darbede şifreli kayıtlardan yeniden hesaplanır, bu yüzden kayıtların kendisi değiştirilir.
- İki ana karakter var (karakter bayrakları 120 ve 121). Oyunun oyuncu adresi yalnız birini gösterir, trainer ikisini de korur.
- Araba kazasında bir karakter 152 hasar aldı ve ölmedi.
- 50.000'lik havuzla benzinlik patlaması öldürdü: bir karakterden ~10.000, diğerinden hepsi gitti. 900.000'lik havuz patlamada henüz denenmedi.
- /api/state içindeki "log": son 12 can düşüşü [ms, karakter, önce, sonra].
Dead Eye: 0x41 türü bileşen (vt 0xA0AA3B0), +0x70 ve +0x78'deki iki nesne; ilk nesnenin +0x08'i can gibi şifreli sayaç (azami 10, sonra 15).
Sayacı boşaltan bizdik (2026-12-25 23:0x, kontrollü ölçüm): karakter bayrağı (GOD_A/GOD_B) açıkken oyun Dead Eye'ı saniyede 2,5 boşaltıyor ve başlatmıyor. Hasar bayrağı (vt 0x9F3B810, +0x10 bit 0x10) ve 900.000'lik can havuzu boşaltmıyor. Ölümsüzlük artık yalnız bu ikisi. +0xBC bit 0x20 açıkken de başlatılamıyordu, kapalı tutuluyor.
2026-12-25 22:47: karakter kaydı değişince (ya da geç oluşunca) trainer 0x41 ve 0x44 adreslerini kaybediyordu; "fo" ve "st" 0/0 görünüyor, düğme boşa çalışıyordu. refresh() kaybolan kaydı yarım saniyede bir yeniden arıyor.
Daha önce doldurulan 0x34 türü (35/35/100) Dead Eye değildi, başka kişilerde de var.
Araba ölümsüz: hasar kaydı B tablosunun 24. tür havuzunda (satır 0x8B0, vt 0x9F3B780, +0x08 sahibi) ve ancak ilk darbede oluşuyor.
+0x68, +0x6C, +0x70 hasar oranları (0 sağlam, 1 hurda). Trainer 25 ms'de bir 0'a çekiyor; hafif çarpmada 0,17'den 0'a indi ve öyle kaldı.
Sert çarpışmada %41'e çıkan hasar her seferinde 0'a çekildi. Patlamada henüz denenmedi. /api/state: "peak" en yüksek hasar, "fixes" düzeltme sayısı.
Araç bileşen tablosu: 700 araç x 51 tür, satırlar 0xDBF7FD0, havuzlar 0xDBF7FE0 (bkz. vcomp.py).
GronedWaffel/Caminos-GTA-6-Mod-Menu (GPL-3.0-or-later) kodundan alınan, yalnız veri değiştiren üç yöntem (yerleri 01.003.001'de doğrulandı):
- Gerçek ölümsüzlük: varlık grubu tablosu (kişiler 0xE68C4DC, araçlar 0xE68C2A4; +0x3B hasar türü) → 0x28 baytlık kayıt, vt 0x9F3B810, +0x10 bit 0x10.
  Park hâlindeki arabalarda kayıt var (değer 4), oyuncu binince siliniyor. Trainer 25 m içindeki arabalara biti binmeden önce koyuyor.
- Sınırsız mermi: 0x26 türü bileşen +0x18 → envanter (vt 0xA07D4D0) +0x44E bit 0; 0x0F türü bileşen +0x15D4 bit 0x800.
- Taşıma sınırı (envanter +0x3C4, +0x3C8) işe yaramadı: menü ayrıca oyunun kodunu 5 yerde değiştiriyor. Düğme sayfadan kaldırıldı.
Sınırsız mermi oyunda çalışıyor (kullanıcı denedi). Ölümsüzlük bayrağı açıkken 9 dakikada hiç can düşmedi.
Menünün kendisi yalnız PPSA38500 01.002.001 için; silah verme oyunun kod adreslerini çağırdığı için taşınamadı.
Kondisyon artırma ve aranma sıfırlama oyunda henüz denenmedi.

`ptwalk.c` ps5debug-NG / ViceTuner'dan alınmıştır (GPL-3.0), bu yüzden bütün program GPL-3.0'dır.

Araba hasarı (2026-12-25): R +0x68/+0x6C/+0x70 oranları yalnız gösterge. Sıfırlanınca oyun gizli toplamı geri yazıyor, 20 saniyede %35'ten %48'e çıktı. Orta oran lastikle ilgili görünüyor. Gizli toplam henüz bulunamadı.
0x9 türündeki +0xD4 ve +0xE8 de yalnız kopya. R +0x1C8 = 128, +0x1CC/+0x1D0 darbe sayacı, +0x1D8 sıra numaraları, +0x1E0 son 128 darbenin göstergeleri. Sıradaki ipucu bu liste.
Trafikten alınan arabalarda ölümsüzlük bayrağı görülmedi. Çalınan bir tankta bayrak binince de kaldı: 6,5 dakika polis ateşi altında hasar 0.
Aranma: 0x4A +0x5EF8 puan, +0x5EFC yıldız, iki ana karakterde ayrı ayrı; ikisi de sıfırlanmalı. +0x5F04 (6) sınır gibi ama oyun her suçta geri yazıyor.
Yeni sürüme geçerken /api/swap kullan: quit'ten farklı olarak hiçbir korumayı geri almaz.
Trafik arabası (2026-12-25, oyunda henüz denenmedi): kayıt yalnız araç tablosundaki u16 (satır = araç sırası * 63 + 0x1c, boşsa 0xFFFF) ve kaydın +0x08 sahibiyle bağlı; 32 kayıtlı arabanın 32'sinde uyuyor.
Trainer, 60 m'den uzaktaki ve değeri 0 ya da 4 olan bir kaydı binilen arabaya devrediyor (lend). Durumda lent = devredilen, lentbad = başarısız, donors = hazır kayıt.

2026-12-25 akşam sürümü (önceki sürüm: gta6-trainer.v14.elf, trainer.v14.c):
- Trafikten alınan arabalarda ölümsüzlük oyunda doğrulandı (kullanıcı denedi).
- Polis: peşe takılan şey yıldız değil, olay kaydı. Havuz 0xCC90020 (42 kayıt, 0xB2B0 bayt, vt 0xA2D2A90), +0x2A78 şüphelinin numarası.
  0x1FFFF yazılınca oyun olayı hemen kapatıyor. Aranma düğmesi açıkken bu da çalışır. 21 saniyelik ölçümde hiç olay açılmadı; polislerin
  gerçekten uzaklaştığı oyuncu tarafından doğrulanmadı.
- Takla düzeltme: aracın esas duruşu gövde +0x40 -> e, +0x50 sağ, +0x60 ön, +0x70 yukarı, +0x80 yer. Öbür kopyalar buradan yazılıyor.
  Boş bir araçta yere yazmanın işe yaradığı ölçüldü; döndürme hesabı tiptest.c ile sınandı (yaklaşık 200 bin duruş, 0 hata).
  Bu haliyle oyunda bir arabayı düzelttiği HENÜZ görülmedi.
- Göçükler ve sola çekme çözülmedi (denenenler en alttaki "Araba tamiri" bölümünde). Tür 0x9 +0x18 bit 0x200 "kırık parça var" demek, yazınca görüntü değişmiyor; tür 0x0 +0x338..+0x350 çarpmada ve tamirde değişmedi.
- /api/roll, /api/rollo, /api/look yalnız deneme içindir.

Bitmeyen cooldown (2026-12-25, ilk düğme sürümünde yine takıldı, son sürümde şikâyet yok): yıldızı sıfırlayınca oyun 0x4A bileşeninde yaklaşık 35 dakikalık bir arama başlatıyor.
- Oyun saati (ms) +0x56B0. Üç alan +0x56C0'dan, 0x1E0 arayla: +0x1B0 durum, +0x1CC bitiş, +0x118/+0x11C araç, +0x168 kıyafet.
- Suç kayıtları +0x5F90'dan, 0x170 arayla, 24 tane: +0x38 ve +0x64 etkin işaretleri, +0xB8 suç, +0xC0 bitiş, +0x140 işaretçi (dokunma).
- Blok başlığı +0x5F80: alt bayt kayıt sayısı (24), üstündeki bayt oyunun kendi sayacı (0x118, 0xB18 görüldü). Yalnız alt bayta bak.
- Bitiş saatini öne çekmek yetmiyor. Alanı temiz bir alanın değerlerine döndürmek ve etkin işaretlerini silmek de tek başına yetmedi (cool/15).
- +0x5680/+0x5684 iki takılmada da donmuş duruyordu (11,5/0,7 ve 101,3/2,6), normal kovalamacada -1/-1. Artık -1 yapılıyor (cool/16, düğmede search_off); kullanıcı 26.12'de "çok iyi çalışıyor" dedi (düğme açıktı).

Criminal Profile (2026-12-26, oyunda yazıldı ve ayrı araçla okunarak doğrulandı; önceki sürüm: gta6-trainer.v15.elf, trainer.v15.c):
- Oyundaki adı "temperament". Yönetici 0xC282B30 (vt 0xA270FC8): +0x140 sınırlar (+0x20 = -100, +10), +0x148 grup sayısı, +0x150 gruplar.
  Grup = 16 denetim baytı + 16 yuva, yuva 0x170 bayt: +0 anahtar (Jason 0x257E5BAC, Lucia 0x2FE5AF54), +0x14 karakter, +0x14C puan, +0x150 durum (3 = Irredeemable).
  -11 üstü Professional, -41 üstü Hardened, -71 üstü Violent, altı Psycho. Düzen: ACDevkit/Kerosene research/temperament (MIT, lixiangwuxian ve Gamen0ut).
- Düğme açıkken yarım saniyede bir puanı +10, durumu 0 yapıyor. Kapatınca puan olduğu gibi kalır, oyun yeniden düşürebilir.
- Değiştirmeden önceki puanlar: Jason -94,625, Lucia -92,625, ikisinin durumu 0.

Konum biçimi: 32 m'lik kareler (64 değil: genel bellekteki gerçek yerlerle karşılaştırıldı, 2026-12-26). Kişi/araç +0x70 x,y,z, +0x7C iki s16 kare numarası; gerçek yer = kare * 32 + x.
  x, y karenin dışına birkaç metre taşabilir, oyun kareyi hemen değiştirmiyor.
dist2() kareleri hesaba katmıyor, uzaklıklar yanlış çıkabiliyor (henüz düzeltilmedi).

"Aranma yok" (2026-12-26): kullanıcı yine takılan arama bildirdi, düğme kapalı bırakıldı. Takılıyken bilinen bütün 0x4A alanları temizdi.
Olası kaynak "heat" kayıtları (Kerosene research/heat): seviye karması + 0x6B1418B5 yan yana; PC'de seviye 0 yapılınca "Heat cleared". PS5'te o sırada
bulunan iki kayıt sahipsizdi (boşaltılmış bellek), canlı kayıt henüz görülmedi.

`probe.c` V komutu: bir kutunun içindeki konumları arar (düz ya da kareli; kareli hali 64 ile çarpıyor, yanlış, 32 olmalı). `cl.py` box().

CheatRunner listesindeki 33 hile (2026-12-26, TeeKay87/HEN-Cheats-Collection, PPSA01547_01.003.001_41f5ceab.json; önceki sürüm gta6-trainer.v16.elf, trainer.v16.c, page.v16.html):
- Hepsi oyunun koduna yazıyor ya da Master Code'a (kod) bağlı; dosyaları olduğu gibi kullanılmadı. Aynı işi veriyle yapanlar bu trainer'a yazıldı.
- Saat: 0xDC08A20 = haftanın günü, gün, ay (0'dan), yıl, saat, dakika, saniye, ms (8 x s32). 0xAF0C4C0 = oyun dakikası başına ms (5000), hemen öncesi hız çarpanı (1.0f).
  "Saati durdur" bu 5000'i 2000000000 yapar, kapatınca 5000'e döner. Yığın dışında yazılan yalnız bu iki yer (wr_clock bunları sınırlar).
- Yıldız ekle/azalt: 0x4A +0x5EF8 puan ve yıldız birlikte (1, 400, 1000, 5000, 9500).
- 6 yıldız ("ölene kadar"): puan ve yıldız silinince oyun 2 saniyede 20000 / 6'yı geri koyuyor. 6. yıldızla dolan alanlar: +0x5F54 = 3, +0x5F00 = 6 (ve 5),
  +0xC7D0 = 3, +0xC7D4 = 6, +0xC7D8 = 6, +0xC7DC 0x400 -> 0xC08. "6 yıldızı sil" bunları eski değerine çeviriyor.
- Para: envanter kaydı 0x48 bayt, vt 0xA2EF990: +0x08 içindekiler, +0x10 u16 kaç tane, +0x18 s64 miktar, +0x20 = 1<<63, +0x28 kendi kimliği, +0x30 üstündeki kayıt, +0x40 türü.
  Her karakterin cebi ayrı: karakter (tür = envanter +0x0C) > 0xC83AE766 > 0x58DD14DA > para. Eskiden belleği tarayıp ilk bulduğu cebi dolduruyordu ve o Jason'ındı, Lucia'da 0 görünüyordu; artık
  oynanan karakterinkini doğrudan buluyor. Cep boşken kayıt hiç yok: düğmeye basılınca bekler, oyun ilk parayı koyunca 20000 yapar (oyunda oldu). Sınır 20000, üstü alışverişi bozuyor (Kerosene research/cash).
- Banka parası da aynı türden bir kayıt: kök (0xA1212100) > 0xC83AE766 > 0x58DD14DA > 0x9E5F7B71, iki karakterin ortak parası. Kökteki başka bir çantada 5000, 95000 ve 400000'lik kayıtlar var (0x937A1270, 0x788D0627, 0xA4373F43); toplamları oyunun banka sınırı. Kariyerde ilerleyince oyun bir kayıt daha ekliyor (0x8D339A67, 100000; sınır 500000 iken 600000 oldu). Sınırdan fazlası istenince trainer önce son kaydı, sonra parayı yükseltir; en çok 2.000.000 $ (1.099.144 $ olan bir bankanın sınırı 2.000.000 idi). "Bankayı doldur" (`/api/bank/max`) parayı o anki sınırın 1 $ altına getirir, sınıra dokunmaz.
- Takılan polis = "heat" kayıtları (0x4A dışında, yığında): +0 sayı ve 1, +0xC0 iki sayı (eşit olmayabilir), +0xD0 seviye karması, +0xD4 = 0x6B1418B5. 6 yıldızdan sonra seviye 6 (0x9326A70C) kalıyor.
  "Polisi tamamen sil" = yıldız + 0x4A alanları + bu seviyelerin 0 yapılması. 4 kayıt silindi, okunarak doğrulandı (Kerosene research/heat, MIT).
- Lucia yerine Mandy: aşağıdaki "Mandy" başlığına bak.
- Dalış oksijeni, vinyet, alan derinliği, mercek parlaması, 40/60 FPS, 1080p, hava düzeltme, birinci şahıs, kıyafetsiz: listede yalnız kod yaması var, retail kopyada uygulanamaz. Veriyle yapılıp yapılamayacağı araştırılmadı.

## Işınlanma (2026-12-26)

- Arabada: örneğin (gövde +0x40, vt 0xA311010) +0x80 yerine 16 bayt yazmak yetiyor, oyun yeni yeri kabul ediyor. +0x70'e de yazınca araba 30 m sıçradı, ona yazılmıyor.
- `go_to()`: hedefin 0,7 m üstünde 2,5 sn hızsız tutar (zemin yüklensin), bırakır, 5 sn izler. 8 m'den fazla düşerse geri koyup 4 sn tutar, üç denemeden sonra eski yere döner.
- Oyunda denendi: 419 m, ilk denemede yola indi, sürüş devam etti. Kayıtlı yere ve geri dönüş düğmesi var (yer trainer kapanınca unutulur).
- Yayada olmuyor: bileşen 0x38 +0x28 aynı tür örnek, ama yazılan yer geri alınıyor. 0x22 +0x68 (+0x190, +0x210), 0x32 (+0x70, +0xE0, +0x510) de yetmedi. `/api/cp/ms/dx/dy/dz/ilk/son` bütün kopyaları birlikte dener, yayada henüz denenmedi. Yayada kapalı.
- Harita işareti: 0xDBF5D60 u32 simge numarası (0 = işaret yok), +0x10 x, y, z dünya metresi; x, y'nin ikinci kopyası 0xAEEC344. "İşarete git" (`/api/mark`) oyunda denendi: 7,8 km, ilk denemede indi.
  Haritası açıkken alınan genel veri kopyaları karşılaştırılarak bulundu. 0xB376AB0'dan başlayan liste rota değil, çarpışma noktaları.

## Polis, son durum

- "Bir suç daha işlersen 6 yıldız": seviyesi 6 (0x9326A70C) olan bir heat kaydı duruyordu, +0xC0'daki iki sayısı 10 ve 1'di. Koşul eşitlik istediği için atlanıyordu. Eşitlik koşulu kalktı:
  üç kayıt (6, 3, 1) kapandı, tüm yığın yeniden tarandı, seviye taşıyan kayıt kalmadı, 0x4A +0xC7DC'deki "burada aranıyor" bitleri de sıfırlandı. Silindikten sonra oyunda 1 yıldız görüldü, 6'ya fırlamadı.
- Oyun takibi yeniden kurabildiği için 20 sn arayla iki kez daha bakılıyor.

## Mandy (2026-12-26)

- Bir karakterin yüzü, saçı ve kıyafeti bir parça listesi: {parça, kütüphane}. Kayıtlar 0xE47C240'taki depoda (yer sayısı, dolu sayısı, kayıtlar 0x50 bayt; +0 ad, +0x38 yer, +0x3C sayı, +0x40 liste).
- 0x2ECA5F61, 0xA9B35519, 0x3D00FBCE Lucia'nın yuvaları değil, oyunun sırayla kullandığı geçici adlar. Oraya yazılan liste kıyafet değişince siliniyor (denendi, Lucia olarak kaldı).
- Kıyafet "takım"larda kuruluyor (0xB061E1C: 192, sonra 0x80 baytlık kayıtlar: +0x10 ad, +0x48 yer, +0x4C sayı, +0x50 liste, +0x7A kullanımda). Gardıropta izlendi: önce 35 parçalık temel liste
  (ad 0x8B4B1299: yüz, saç, vücut) kopyalanıyor, sonra kıyafet parçaları ekleniyor. Yanındakiler: 0xBA85F10E (31), 0xC6B50F1C ve 0x97D7B162 (giyilen, 39).
- Mandy'nin 39 parçası (`mandy-parts.json`): kapalı duran yaya türlerinin görünüş anahtarı (+0x68, +0x21C) kısa süre Mandy'ninki yapıldı, oyun gerçek bir Mandy yayası giydirdi, liste onun üstünden okundu.
  Kıyafet dosyaları ("pkit", 0xE47CD68: anahtar -> dosya no, Mandy 2264) yalnızca bir an yükleniyor. Anahtarlar geri alındı. `/api/key` ve `/api/kit` bu denemenin kalıntısı.
- Anahtar temel listeye (0x8B4B1299) Mandy'nin 37 parçasını yazar; 0xD7C6BADD ve 0x768BC00A yerindeki iki parça Lucia'da kıyafet olduğu için bırakıldı.
- 2026-12-26 13:43'te açıldı, 13:50 civarı oyuncu oyunu kendisi kapattı (çökme değil). Yeniden açılınca trainer hiçbir şey
  yazmadığı halde temel liste 24 Lucia + 16 Mandy parçasıydı, 11 Lucia parçası yoktu: oyun listeyi KAYDA yazıyor. İkinci yeniden açılışta da aynıydı.
  Kayıttan gelenler 0xDE172CC1 (3) ve 0xD915AECE (12) gruplarının tamamı + 0x7733F39E; yüz ve gövde yüklemede 0xBA85F10E'den (31 parça, Lucia) yeniden kuruluyor. Tam Mandy bu yüzden ancak oyun açıkken
  kıyafet değişince geliyor: oyunda denendi, üstteki 34 parçanın 31'i Mandy, kalan 3'ü seçilen kıyafet, Lucia'ya özgü parça 0 (10 sn sabit). Oyuncu: vücut Mandy, yüz bozuk.
- Bozuk yüzün nedeni: kafanın iki parçası (0xDA41B1AE yer 0x378AD10C, 0x9342C964 yer 0xEA24B45E, grup 0x918BB8A2) parça kataloğunda (0x102F3.....-0x102F9..... arası, {parça, tür, ...}) yüklü değildi;
  oyun katalogda olmayan parçayı listeden atıyor. Yakında Mandy görünümlü bir yaya olunca (`/api/key`) oyun kafayı kataloğa yüklüyor, anahtarlar geri alındıktan 18 sn sonra hâlâ duruyordu.
  Bu sırada kıyafet değişince kafa da geldi: 38 parçanın 35'i Mandy, iki kafa parçası üstünde; yaya türleri (109) geri alındı. Oyuncu: "yüz geldi".
- Trainer'da (`mandy_step`): Mandy açık, Lucia oynanıyor ve kafa üstünde değilse 2600-2899 arasındaki yüklü olmayan kadın yaya türlerine (120 kadar) Mandy'nin anahtarı verilir. Yakında bir kadın kafayı giyince
  sayfada "Hazır" yazar; türler Lucia kafayı 5 saniye taşıyana kadar Mandy kalır (süre sınırı yok), sonra hepsi geri alınır. Yüz yüklenirken sokakta Mandy'ler görünür, bu bilerek böyle:
  26 Aralık gecesi türler ilk Mandy görünür görünmez geri alınıyordu (0c5f7a4), oyuncu "kafası gelmiyor" dedi ve eski hali istendi. O sürümde de "Hazır" yazdıktan sonra kıyafet değişince kafa bir kez geldi (23:4x),
  hemen değiştirince gelmiyordu.
- Türlerin kendi anahtarı oyunda başka yerde yok (394 anahtara bakıldı, kural bulunamadı), yalnız oyun yeniden açılınca gelir. Bu yüzden değiştirmeden önce `/data/gta6-trainer-walk.bin` dosyasına yazılır; aniden kapanan
  trainer'ın bıraktığını sonraki geri alır. 26 Aralık 22:50'de trainer sınama için öldürüldü, 82 tür Mandy kaldı ("her yerde mandy oluyor"); onlara diğer 52 türün anahtarları bu dosyayla dağıtıldı, 0 kaldı.
  Kayıt yüklenip liste Lucia'ya dönerse açık anahtar listeyi yeniden yazar. Kafanın trainer'la kendiliğinden gelmesi oyunda henüz görülmedi. `/api/key` ve `/api/kit` kaldırıldı.
- `mix` = listedeki yalnızca Mandy'ye ait parça sayısı. "Lucia'yı getir" düğmesi (`/api/mandy/0`) `mix` varken temel listeyi Lucia'nınkine çevirir, kıyafet değişince geçerli olur; oyunda denenmedi, mantığı Mac'te sınandı.
  Karışık liste yedeğin üstüne yazılmaz. Yedek: konsolda `/data/gta6-trainer-lucia-base.bin`, burada `lucia-base.json`, ayrıca trainer'ın içinde (`LUCIA`).
- 2026-12-27: "Yapılamadı" ve hiçbir şey değişmiyordu. Temel listenin yeri her yüklemede aynı değil: bu sefer 35'ti, Mandy 37 parça yazıyordu, trainer sığmayınca vazgeçiyordu. Arkadaki bellek 36 parçalık olduğu için
  listeyi büyütmek yok. Yüz geldiğinde bile hiç takılmamış iki parça (0xF7B47268, 0x00F906AE) artık yazılmıyor, 35 parça sığıyor (`NW`). 35'ten az yer varsa sayfa bunu yazar (`room`). Mac'te 11 durumda sınandı,
  oyunda liste kabul edildi (35 parça, 32'si yalnız Mandy).
- Eski yol (model numarasını değiştirmek) kaldırıldı: model değişiyordu, görünüş Lucia kalıyordu.

### Valentina (2026-12-28)

- Mandy ile aynı yol (`WHOSE`, `on_mandy` 2). Listesi yanındaki gerçek Valentina'nın üstünden okundu: 34 parça (`valentina-parts.json`), iskelet Lucia'nınki, görünüş anahtarı 0xC53A43F1 (dosya 2075).
  25'i yazılır (kafa 0xCC0BA891, 0x58BE41AE); takı, saat ve giysi yerlerindeki 9'u bırakıldı. Kıyafetsiz, Valentina açıkken çalışmaz.
- `/api/valentina/1` ve `/0`. Konsolda açma ve geri alma denendi, liste Lucia'ya döndü; oyunda görünüşü henüz görülmedi. Mac sınaması: `valtest.py`.

## İlişki seviyesi ve Criminal Profile seçimi (2026-12-27)

- İlişki, Criminal Profile ile aynı yöneticide (0xC282B30, vt 0xA270FC8): +0x17C puan (0-100), +0x188 hikâyenin izin verdiği üst sınır, +0x18C alt sınır, +0x191 kilit (BREAKDOWN), +0x194 seviye 0-3.
  Seviye: 21'den az Running on Empty (1/4), 61'den az Partners in Crime, 86'dan az Crazy in Love, üstü Hot Together. Alanlar: oakboat/gta6master ve Kerosene `research/relationship` (ikisi de MIT); 01.003.001'de aynı yerdeler.
- `/api/rel/1..4`: 10, 45, 75, 100 puan yazar (hikâyenin sınırı o seviyeye değiyorsa sınırın içinde kalır). Kilitliyse yazmaz. Oyunda denendi: 65 -> 100 altı saniye durdu, sonra 75.
- `/api/prof/kim/hangisi`: kim 1 Jason, 2 Lucia; 1 Professional (10), 2 Hardened (-25), 3 Violent (-55), 4 Psycho (-85), 5 Irredeemable (durum 3). "Criminal Profile sabit kalsın" seçilenleri korur, hiç seçilmediyse Professional'dır.
  Seçimler ayar dosyasında (`prof`), çökmede sıfırlanır. Oyunda Jason Hardened yapılıp geri alındı; Irredeemable bizde denenmedi (PC'de iki yönde de çalışmış).

## İlişki sabit kalsın, benzin bitmesin (2026-12-27)

- `/api/relfix/1|0`: açıldığı andaki ya da listeden seçilen seviyeyi korur (`relw`, ayar dosyasındaki `prof`un üçüncü dört biti). Saniyede bir bakar, seviye değişmişse `rel_set` ile geri yazar. Hikâye kilitlemişse ya da o seviyeye izin
  vermiyorsa yazmaz, bekler. Geri getirmesi Mac'te sınandı, oyunda seviye kendiliğinden değişirken görülmedi.
- `/api/fuel/1|0`: arabanın 0x12 parçası (vt 0xA1DED60) +0xC4 depo sayısı, +0xC8 deponun adresi (parçanın içinde, +0xD0), depo başına 0x14 bayt: kapasite, seviye, en az seviye. Düzen letilav0/VISE `docs/re-deep`
  belgesinden (MIT); çevredeki 199 arabanın 198'inde tek depo, kapasite 10-450. Yarım saniyede bir seviye kapasiteye çıkarılır, başka bir şey değişmez, kapatınca benzin normal azalır.
- `/api/drain`: depoyu sıfıra indirir ve `fuel`i kapatır, göstergeyi denemek için (ilk hâli %5 bırakıyordu; %4'te oyun "benzin az" dedi). Oyunda görüldü: %100 -> %99,6 olunca yeniden %100; boşaltınca %5'te kaldı ve sürerken 9 saniyede %4,6'ya indi.

## Otomatik sürüm

`main`'e her push GitHub'da yeni bir sürüm çıkarır (`.github/workflows/surum.yml`): numara bir artar, `gta6-trainer.elf` ve son sürümden beri kayıt başlıkları eklenir. ELF orada derlenmez, depodaki yayımlanır; kaynak ELF'ten yeniyse iş hata verir. Atlamak için kayıt iletisine `[skip ci]` yazılır. Yerelde görmek için: `DENE=1 sh .github/surum.sh`.

## Nitro takma (2026-12-27)

- `/api/nitfit`: oyuncunun arabasında 0x12 parçasının +0xA8'i (kapasite) 0 ise +0xA4 ve +0xA8'e birlikte 1,0 yazar (oyunun kendi işlevleri de bunları yazıyor: letilav0/VISE, MIT). Yalnız bununla depo %100 göründü ama oyunda tuşa basınca ateşlenmedi.
  Bu yüzden arabanın parça listesine (0x1E) dükkânın taktığı parça da konur: NITROUS_BOOST_BASIC 587B20F4 (Kerosene, MIT). Yeri, tanımı boş olan bir parçanınki: Security 7 (232BE68A), yoksa Security 5 (B2BFA7A8), yoksa Factory Wheel Layout 15 (785D7AF9). Sona eklenmez, +0x280 dizisinde yer yok. **Oyuncu denedi: bu ikisi yetmiyor, tuşa basınca ateşlenmedi.**
- Üçüncü yer, 0x1E parçasındaki +0x260: 160 bitlik işaretler. Her zaman listedeki parçaların +0x58'deki kendi bitlerinin toplamı (90 arabanın 90'ında, listesine buradan dokunulan araba dışında). Nitro 18 ve 54. bit, takip cihazı 114. bit. Liste değişince `traits()` bunu yeniden yazar; takip cihazı sökülünce de. `nitfit` ancak liste ve bitler birlikte tamamsa 1 olur.
- `wr()` bir seferde en çok 8 bayt yazar, daha uzunu sessizce -1 döner: bitler dörder bayt yazılır.
- Üçü birlikteyken de ateşlenmedi. Eksik olan, dükkân bir arabaya nitro takarken öncesi ve sonrası kaydedilerek bulundu: motor ayarı (0x12 parçası +0x108'in gösterdiği kayıt, vt 0xA20E630). +0x58 depo 0 → 1, +0x5C yanma süresi 0 → 3 saniye, +0x60 dolma süresi 0 → 30 saniye. Süre 0 iken oyun hızı 1/0 hesaplıyor (0x0C +0xA0'daki 06FEB9D9 kaydı, +0x0C sonsuz) ve tuş bir şey yapmıyor.
- Bu kayıt aynı motoru kullanan arabalarda ortak. Dükkân arabaya özel bir kopya çıkarıyor, `nitro_tune()` ise ortak kaydın üstüne yazıyor: oyun kapanana kadar aynı motorlu başka arabalar da nitrolu gelebilir.
- Dükkân ayrıca 587B20F4'ü 0x1E +0x368'deki ad listesine ekliyor (sayı +0x35C). `nitro_layer()` aynısını yapar; ateşleme için gerekli olduğu gösterilmedi.
- **2026-12-27'de oyunda görüldü:** tuşla takılan nitro ateşlendi, itiş 0,50, 10 kat depoyla yaklaşık 30 saniye yandı.
- `wr()` 64 baytlık satırı aşan yazmayı ikiye böler. Önceden böyle bir yazma reddediliyordu ve bazı arabalarda takma yarıda kalıyordu.
- **Sökme:** `/api/nitfit/0` (`/api/nitfit/1` ve `/api/nitfit` takar). Parçanın yerine takarken çıkan boş parça geri konur, dükkânın taktığı en sondaki nitroda liste bir kısaltılır. İşaretler, ad ve depo da geri alınır. Nitro yanarken sökmez. Depo 0 olunca oyun 06FEB9D9 kaydını kendisi kaldırıyor, takınca geri koyuyor.
- Ortak motor ayarı ancak o motoru kullanan başka bir arabada nitronun adı yoksa sıfırlanır (`tune_used()`). Yalnız deposu dolu olanlar sayılmaz: ayar açıkken yeni çıkan arabalar parçasız ama dolu depoyla geliyor (2026-12-27'de 196 arabanın 14'ü).
- Tak, sök, yeniden tak oyunda iki arabada kayıtlardan doğrulandı. Ayarın sıfırlandığı durum yalnız testte görüldü.
  JSON `nitfit`: 1 değerler, parça, işaretler ve motor ayarı tamam, 0 eksik, -1 arabada değil ya da takılamaz.
- Parça tanımları adından bulunur: 0xCB80940'taki katalog (vt 0xA078970), +0x14 sayı (52.783), +0x18 tanımların 32 bitlik adresleri, ada göre sıralı.
- Sayfa: isteklerin süre sınırı var (bakış 5 s, düğme 15 s) ve "Trainer yanıt vermiyor" ancak art arda dört bakış boşa çıkınca yazılır. Yeni sürüm kurulurken geçen birkaç saniyede çıkıyordu.

## Takip cihazını sök (2026-12-27)

- Arabaya takılı parçaların listesi 0x1E parçasında (vt 0xA2E4398): +0x300 kapasite, +0x304 sayı, +0x308 parça tanımlarının adresleri (tanım vt 0xA071E60, +0x1C parçanın adının joaat'ı); +0x27C/+0x280 aynı sırada parça başına bir bayt, 0 ise görünen bir şeyi yok.
- Takip cihazları: basic 8BC8BE8D, integrated 3A402C7E, advanced BCD8A25F, military 6CFDDD3E, adı bilinmeyen 2147F71C. Oyun "tracker" yuvasındaki parçayı bu listeyi gezerek arıyor (letilav0/VISE `docs/re-deep`, MIT; adlar Kerosene'in araç notlarından, MIT).
  Çevredeki 291 arabanın 90'ında vardı, 21'i advanced. Kayıtta takipli arabaları ötekilerden ayıran başka bir bit yok.
- `/api/track/1|0`: oyuncunun bindiği arabada takip girdisinin yerine yanındaki, görünümü olmayan parçanın adresi yazılır. Liste uzunluğu ve sırası değişmez. Uygun komşu yoksa dokunmaz ("sökülemedi"). Kapatmak sökülen cihazı geri takmaz.
  Oyunda görüldü: gelişmiş takip cihazlı arabaya binince söküldü ve araç bilgisinde tracker "none" oldu. Polisin yeri bulup bulamadığı denenmedi.
  JSON: `trk` takılı olan (0 yok, 1-5, -1 arabada değil), `trkoff` bu arabadan sökülen.

## Son açılanları hatırla (2026-12-26)

- `/api/keep/1` ve `/0`. Ayar: konsolda `/data/gta6-trainer-ayar.bin` (açık anahtarlar bit bit, sıra `SW[]`; yenisi yalnız sona eklenir). Noclip ve Kıyafetsiz hatırlanmaz.
- Oyun hazır olduktan 10 sn sonra saniyede bir anahtar açılır; açılamayan (ör. Mandy için Lucia yok) 5 dakika denenir, sonra dosyada bekler.
- Oyun çökmesi: konsol her hatayı `/system_data/priv/error/history/XXXXXXXX.json` olarak yazar (numara artar). Çökme `CE-108255-1` + `PPSA01547`; oyuncu kapatınca kayıt düşmüyor (26 Aralık 13:50). Son görülen numaradan yenisi varsa
  hepsi kapanır, liste silinir, son açılan anahtar sayfada yazar. Seçenek kapalıyken de geçerli. Yeni oyuna bir şey yazılmadan önce bakılır.
- Konsol çökmesi: kayıt olmaz. Bir anahtar açıldıktan sonraki 3 dakika içinde konsol yeniden açılmışsa (açılış saati değişmişse) çökme sayılır; o arada konsolu kendin kapatırsan da sıfırlanır.
- Sınandı: Mac'te 17 senaryo parçası; konsolda hatırlama (24 sn) ve bugünkü gerçek üç çökme kaydıyla sıfırlama. Trainer açıkken canlı bir çökme henüz görülmedi.

## Noclip (2026-12-26)

- Yalnız arabada: `clip_step()` arabayı her birkaç ms'de düz ve hızsız olarak kendi tuttuğu yere yazar (örnek +0x50 sağ, +0x60 ileri, +0x70 yukarı, +0x80 yer), yer yalnız trainer'la değişir, duvarlar etkisiz.
- Gaz: araba bileşeni 0x10 (vt 0xA1DECE0) +0x68, 0..1. Ön teker açısı: 0x0C (vt 0xA1DEC20) +0x148, sol artı, en çok ~0,5 rad. 38 sn sürüş örneklenip hız ve dönüşle karşılaştırılarak bulundu.
- `/api/clip/1|0`, `/api/clip/key/<1 ileri, 2 geri, 4 sol, 8 sağ, 16 yukarı, 32 aşağı>` (0,45 sn geçerli). En çok 80 m/sn. Kapanınca 15 sn izlenir, zeminin altına düşen yukarı alınır, olmazsa başladığı yere döner.
- Hesap Mac'te sınandı (18), oyunda henüz denenmedi.

## CheatRunner listesinin kalanı (2026-12-26)

- 33 hilenin 8'i koda "Master" kurar, 17'si ona bağlı, kalanı da koda yazar. Trainer'da veriyle yapılanlar: saat, yıldız, aranma, can, araba, ölümsüzlük, kondisyon, para, mermi, saati durdur, Mandy, hava, vinyet, bulanıklık, ışık parlaması. 60/40 FPS ve 1080p ViceTuner'dan (6160, `POST /api/config`, tek ayar da gönderilebilir).
- "Hava değişsin" (`/api/season/1|0`): 0xD6B2B08 u32 mevsim 0-3, hikâye 1'de tutuyor; hile bunu (ay+1)%12/3 yapıyor. Konulup geri alındığı sınandı, havanın gerçekten değiştiği oyunda görülmedi.
- Görüntü ayarları (01.003.001): 1411 ayar. Bilgi tablosu 0x9DA7924 (24 bayt: ad özeti, varsayılan, ...), şimdiki değerler 0xD6B4FE0 (güncelleme) ve 0xD6B66E0 (çizim). 672/673 bulanıklık, 743-745 vinyet rengi, 746 vinyet şiddeti, 747/748 aydınlık alanın boyutu, 749/750 iç/dış yarıçap, 833 ışık parlaması.
- Efektler: 0xD6B2BC0 {ptr, u16 n}, 4592 kayıt; kayıt +0 u32 ayar sayısı, +4 yer, +8 ayarlar (12 bayt: u32 ayar, float değer, float), +0x38 ad özeti. Betik yuvası 0xD6B7E24 i32 sıra (-1 boş), +4 güç.
- Bulanıklık ve ışık parlaması: hiçbir yerde kullanılmayan 1927 numaralı efekt doldurulup yuvaya konuyor. Oyun yuvayı kendi kullanıyorsa dokunulmuyor. Efekt ad özetiyle (0x674E2848) bulunur, içeriğiyle değil: temizlenmeden kapanan bir trainer onu dolu bırakırsa sonraki tanır ve asıl değerlerini geri koyar. Vinyetin eski değerleri de `/data/gta6-trainer-vig.bin` içinde durur.
- Vinyet yuvadan yapılamaz: arabadaki kararma 3550 (0xF2B6FE6C) ve 3551 (0x929AF883) efektlerinden, yuvadan sonra geliyor. Bu yüzden 746'sı 0'dan büyük bütün efektlerde (340 kadar) o değer kaynağında 0 yapılıyor, kapatınca ya da trainer kapanınca geri konuyor.
- DİKKAT: 747/748'e dokunma. 0,001 yapılınca yavaş giderken ekranda yalnız ortada küçük bir oval kaldı (oyuncu fotoğrafla bildirdi, 26 Aralık).
- Tüp oksijeni ve birinci şahıs: veri yolu bulunmadı. Oksijen için oyuncu tüple dalarken bakmak gerek. "No clothing" yapılmayacak.
- Bütün belleği taramak oyunu yavaşlatıyor (34 -> 23,6 FPS ölçüldü, sonra toparladı): oyun oynanırken büyük tarama yapma.
- "Eve girince Mandy'nin yüzü silindi": o anda worn 0, head 0, walk 0 okundu. `mandy_step()` yalnız `worn > 0` iken yüzü geri getiriyordu; artık Lucia giyinikse (üstünde ne olursa olsun) deniyor. Evde sınanmadı.

## Nitro deposu 2, 5, 10 kat ve hızlı dolum (2026-12-26)

- Yer: arabanın 0x12 parçası (vt 0xA1DED60). +0xA4 doluluk (0 ile 1 arası), +0xA8 nitro takılıysa 1,0 değilse 0, +0xAC'nin ilk baytı nitro yanarken 1. +0xA0 nitroyu göstermez, nitrosuz arabada da 1 olabiliyor.
- Oyunun kendi hızları: 30 saniyede dolar (saniyede 0,0334), 3 saniyede boşalır (saniyede 0,328).
- `nitro_step()` yanarken her düşüşün yalnız 1/2, 1/5 ya da 1/10'unu bırakır, dolarken her artışın üstüne 3 katını ekler (en çok 1,0).
- Oyunda ölçüldü: 2 katta boşalma saniyede 0,165, 10 katta 0,033 (11,2 saniye aralıksız basışta depo %81'den %45'e indi), dolma 0,131 (boş depo 7,6 saniye). 5 kat yalnız açılıp kapatıldı, süresi ölçülmedi.
- API: `nitro2`, `nitro5`, `nitro10` /1 ve /0, aynı anda biri açık olur. `nitro/1` son seçilen boyla açar.
- Karıştırma: 0x18 parçasındaki +0x14 nitro değil, araba dururken de artıyor. 0x12 +0xD4 benzin (aşağıda).

## Araba tamiri: tamirhaneye ışınlanma (2026-12-26)

Üç kayıtla araştırıldı: boyahanede iki tamir ve arada bilerek çarpma. İki tamirde ortak değişenler tamirdir; renk ve plaka (0x1E +0x508) ayrı işler.

- `shop`: bilinen iki boyahaneden yakın olanın önüne ışınlar (154,1 298,5 2,5 ve 1819,2 919,1 3,3). Oyunda henüz denenmedi. Göçükleri düzelten tek yol boyahane.
- Ezik oranı: hasar kaydı (vt 0x9F3B780) +0x2A4, darbeden sonra 30 saniyede bir ölçülür. Yalnız gösterge: 0 yazılınca sonraki darbede aynen 0,4885'e döndü, göçükler ekranda kaldı.
- Göçüğün şekli arabanın parçalarında ve onların gösterdiği kayıtlarda (üç adım, ilk 1 KB) bulunamadı. Büyük ihtimalle yalnız ekran kartına açık bellekte (0xFB…, 3,9 GB, korumasında okuma yok).
- Yazınca görüntüyü DEĞİŞTİRMEYEN kırık listesi: arabanın 0x9 parçası (vt 0xA26C658), +0x30..+0x3D 14 parçanın hasarı (bayt), +0x44 sağlam olanların maskesi (hepsi 0x3FFF), +0x40 olan ve sağlam olanlar, +0x18 bit 0x200 kırık var. 200 arabada tuttu, belki camlar. Dakikalarca 5 saniyede bir onarılıp kırıldı, değerler tuttu ama oyuncu ekranda hiçbir değişiklik görmedi; düğmeleri kaldırıldı.
- Karıştırma: 0x11 parçasının yeniden oluşması ve 0x28 listesindeki bayt tamirle ilgili değil, ikinci tamirde değişmediler.
- 2026-12-27, göçüğü önlemek için denenenler. Hepsinde deneme açıkken oyuncu arabanın ezildiğini gördü, hepsi geri alındı:
  - 0x9 +0x18 bit 4, 6, 17, 38, 40 kapalı: göçük oluyor, yalnız ezik oranı 0'da kalıyor (biri ölçümü durduruyor).
  - Araba +0x20 = model kaydı (vt 0xA3145F8, aynı modeldeki arabalarda ortak). Çarpanları +0x218, +0x21C, +0x220, +0x22C, +0x230, +0x234 0,01 yapıldı: etkisi yok.
  - Hasar bayrağı kaydı (0x1C +0x10) 0x10FB yapıldı (oyun eşyalarda 0x52 ve 0x1010 kullanıyor): etkisi yok.
- Aynı gün okunabilir belleğin tamamı (6,5 GB) temiz, ezik ve tamirden sonra kopyalanıp karşılaştırıldı. Arabanın 66 parçasında temizde aynı, ezikte farklı kalan yalnız ezik oranı ile 0x9'daki kırık listesi. Tam tamir anında boşalan büyük bir kayıt da yok.
  Göçük şekli bu yüzden büyük ihtimalle ekran kartının okunamayan belleğinde. Tek tuşla tamir veriyle yapılamadı.
- Karıştırma: 0x10D5040000'daki 16 MB'lık doku (nötr 808000FF) göçük değil: temiz arabada da desenli, araba giderken parça parça siliniyor. 0x1A +0x1CC darbe sayacı değil, 44'te takılı kaldı.

## Kilitli arabalar (2026-12-27)

"Kilitli arabaları aç" açıkken 15 metre içindeki kilitli arabaların hepsi açılır; dükkânlardaki sergi arabaları da.

- Kilit, arabanın 7. tür kaydında: +0xF4C (1 açık, 2 ve üstü kilitli, 3 satıcının). Sergi arabalarına binmeyi asıl engelleyen +0x10'daki 27. bit: sekiz sergi arabasının hepsinde vardı, diğer 38 arabanın hiçbirinde yoktu.
- Galeri arabası açılınca motoru çalışıyor ama gitmiyordu: arabanın kendisinde +0x33 bit 1 (yerine sabitli) ve +0x36 bit 1 (fizik gövdesi kapalı) var. Oyuncu binince ikisi de bir kez kaldırılır, araba o anda yürür (oyunda iki arabada görüldü). Tamirhane oyuncunun arabasını kendisi sabitlediği için sonradan gelen sabitlemeye karışılmaz.
- Oyunda görüldü: Randy'nin dükkânındaki Piccia Furia ve Grotti '95 Cheetah'a binildi.

## Araba getir (2026-12-27)

Çevrede yüklü duran bir arabayı modeline göre seçip önüne getirir (arabadayken 9, yayayken 6 metre). Çevrede olmayan araba için aşağıdaki "Araba çağır" var.

- İçinde sürücü olan araba listeye girmez, getirilmez, çağırırken de sayılmaz: 0x11 bileşeni olan arabayı biri sürüyordur (duran 604 boş arabanın hiçbirinde yok, sürücülü yedi arabanın hepsinde var; oyuncunun bırakıp indiği arabada da yok).
- "Arabamla değiştir": sürülen araba yerinde başka modele çevrilemez, her parçası modeline göre kurulu. Onun yerine istenen modelden boş bir araba bulunur ya da çağrılır, oyuncu inince ikisi yer değiştirir. Eski arabada biri oturuyorsa ya da oyuncu yeni arabanın geleceği yerdeyse bekler. Eski araba 30 metreden uzaktaysa yenisi öne gelir.
- Oyuncunun arabası 2 m/s'den hızlı gidiyorsa getirmez. Liste `GET /api/cars`, getirme `POST /api/bring/<model>`.
- Oyunda görüldü: 23, 29 ve 134 metredeki arabalar geldi ve yere oturdu. Model adları `cars.h` içinde (letilav0/VISE ve ACDevkit/Kerosene listelerinden, ikisi de MIT).

## Sonraki şarkı ve Şarkı çal (2026-12-27)

- **Sonraki şarkı:** istasyonun saati sıradaki şarkının 2 saniye öncesine alınır, çalan şarkı +0x63 ile bitirilir. Sıradaki haber ya da reklamsa onu da geçer (bu kısmı oyunda henüz görülmedi).
- **Şarkı çal:** 783 şarkıdan biri adıyla seçilir ve o an açık olan müzik istasyonunda çalar. İstasyonun şarkı listelerinin her yerine birkaç saniyeliğine istenen şarkı yazılır, oyun sıradakini oradan seçer, listeler hemen eski haline döner.
- `radio.h` listelerin yerini ve asıl içeriğini tutar. Listelerin tamamı bilinen haliyle uyuşmazsa hiçbir şey yazılmaz. Trainer yarıda kapanırsa bir sonraki açılışta listeleri düzeltir.
- Şarkı numarası: kaydın dalga özeti `RTT_%08X` biçiminde yazılıp joaat alınırsa, {ms, numara} tutan kaydın özeti çıkar. Numara N ise adı oyunun `NS`, sanatçısı `NA` metnidir.
- Konuşma istasyonlarında (The Wipe, WKTT) çalışmaz. Birden çok şarkının tek kayıtta olduğu karışımlar listede yok.
- Oyunda görüldü: Dirty South Classics açıkken Flash FM'in "Blood In Your Eyes"ı bir saniyeden kısa sürede başladı.

## Araba çağır (2026-12-28)

Seçilen modelin oyunda gerçekten park ettiği en yakın yeri bulur, mesafesini yazar. "Yanına git" arabanı o yerin yakınındaki başka bir park yerine ışınlar; model çıkınca, sen durunca önüne gelir. Listede 148 dört tekerlekli araba var.

- Park yerleri bütün harita için bellekte listeler halinde durur (başı vt +0xA11EBE0, +8 satır sayısı, satırlar +0x30'dan sonra 0x60 arayla: +0 model joaat, +8 adın 64 bit özeti, +0x20 yer). Satırların en az yarısı istenen model olan yerler alınır. Bir ölçümde 148 modelin 134'ünün böyle bir yeri vardı, en yakını ortanca 1,5 km ötede; Windsor Drop 3,7 km.
- Oyuncunun 120-300 metre çevresinde tek model yazan 11 yerin 9'unda o araba duruyordu, 120 metreden yakındaki 13 yerin hiçbirinde yoktu. Yerin tam üstüne değil 110 metre kadar yanına inilmesi bu yüzden.
- **Eski yöntem çalışmıyordu:** listelere başka model yazmak işe yaramıyor (2026-12-28'de yaklaşık 1700 yer yazılıyken 1846 metre sürüldü, Windsor hiç çıkmadı). Artık oyuna hiçbir şey yazılmaz.
- Yerin 200 metre yakınında 25 saniyede çıkmazsa orası boş sayılır, sıradakine geçilir. On beş dakikada gelmezse vazgeçer.
- `keys.h`: modellerin 64 bit özetleri. Komutlar `POST /api/call/<joaat>`, `call/0` vazgeçer, `callgo/1` yanına ışınlar; liste `GET /api/models`. Durumdaki `call`: aşama, sonuç, model, geldi mi, yer sayısı, en yakınına metre. Test: `python3 -I calltest.py`.

## Silah ver (2026-12-28)

Türüne göre, türün en iyi ikisi ya da tek tek. Liste ve türler `guns.h` içinde. "En iyi", silah kartındaki dört puanın (hasar, isabet, kontrol, menzil) toplamıdır; puanlar playday.one ve allthings.how listelerinden. Komutlar: `guns` hepsi, `guns/c/<tür>`, `guns/b`, `guns/b/<tür>`, `guns/w/<joaat>`; liste `GET /api/guns`. Yeni düğmeler oyunda henüz denenmedi.

## Araba gücü (2027-01-01)

"Modifiyeli" motoru 1,5, "Hepsi 10" 5 kat güçlendirir, son hızı %15 ve %40 artırır. İkisini de oyunun kendi işlevleri yapar (`araba.c`, `fast`): hangi arabaya binilirse ona uygulanır, inince geri alınır. Fren, yol tutuş ve ekrandaki puanlar eskisi gibi veri olarak yazılır. **Bu yeni yol Mac'te sınandı, oyunda henüz denenmedi.**

Oyun içi parça konulamazsa (Malice açıksa) aşağıdaki eski yol kullanılır:

- 0x17 bileşeni arabanın ayar kayıtlarını listeler (+0x28 liste, +0x24 sayı; +0x58 modelin kendi kartı). Bir Itali RSX tamirhaneden önce ve sonra karşılaştırıldı; değişen sayılar `POW[]` içinde.
- Hesap hep modelin fabrika kaydından yapılır, üst üste binmez. Yalnız sürülen arabada çalışır, inince geri alınır.
- Tamirhaneye girmemiş arabada motor ve vites kaydı o modelin bütün arabalarında ortaktır. Oraya yazılmaz: arabanın iki işaretçisi (0x12 +0x108, 0x10 +0x18) ortalıkta olmayan bir modelin (Wheelchair, yoksa MTL CR5013 ya da Boomazoom) kaydına çevrilir, o kayda arabanın kendi ayarlarının güçlendirilmiş kopyası yazılır. İnince ikisi de eski haline döner.
- Fren kaydının işaretçisi yalnız 0x17 listesinde. Listeye dokunulmadığı için modifiyesiz arabada fren, sürüş boyunca o kaydı kullanan öbür arabalarda da güçlenir.
- Motorun hesaplanmış gücü (0x12 +0x170, +0x174; 0x10 +0x78) araba yaratılırken bir kez bulunur, o da aynı oranda yükseltilir.
- Ölçülen motor gücü: Itali RSX 645 → 1000, Tempesta 470 → 728. Patlak lastik (hasar kaydının ikinci sayısı) bunu yola aktarmaz; sayfa uyarır.
- Puanlar: tablo işaretçisi +0xCB72050, satır 0x70, anahtar 64 bit ad, +0x40'tan on sayı, 100'ü 1 puan.
- Kapatınca, inince, araba değişince ve trainer kapanınca eski değerler geri yazılır. Görünen parçalar değişmez.

## Uyku modu ve tek kopya (2026-12-27)

Konsol uykuya geçince trainer'ın 6171 sayfası ölüyor, program ise hileler açık olarak çalışmaya devam ediyordu. Sonra kurulan yeni kopyada kapatılan hileleri arkadaki eskisi geri açıyordu. Artık sayfa beş saniyede bir içeriden yoklanır ve ölmüşse yeniden açılır; `/data/gta6-trainer.pid` dosyasında başka numara gören kopya kendini kapatır. Uykudan sonra kendini açması Mac'te sınandı, konsolda henüz görülmedi.

## Bornozun yerine giy (2026-12-27)

- Gardıropta bornozu seçince Jason'a oyunun başka bir hazır kıyafetini giydirir. Oyunda denendi. Özel kıyafet 4-6 (2026-12-27) `kiyafetler.md`'deki hazır takımlardan eklendi, henüz oyunda denenmedi.
- Nasıl çalıştığı ve nasıl bulunduğu: [docs/gardirop-degistirme.md](docs/gardirop-degistirme.md). Okuma aracı `gardirop.py`, testi `robetest.py`.

## Kıyafetsiz (2026-12-28)

- Artık Malice'ın "No clothing" mantığıyla çalışır (`ps5-malice/MaliceMenu/src/noclothing.c`, VI-Patch "No clothing" v1.1 by ZiZc3, aynı sürüm PPSA01547 01.003.001). İşi oyunun kendisi yapar; ped'in giyilen parça listesine bu yüzden hiç yazılmaz. `kisi.c` içindeki `KI_NAKED` modu oyunun görünüş isteği API'sini çağırır:
  üstündekiler bir istek yuvasına yedeklenir (`FILL` mod 2; yuva `+0x60` = `0x80|ped indeksi`), yalnız beden isteği (`FILL` mod 0) hazırlanıp uygulanır; kapatınca yedek yeniden uygulanır. `cs_mandy` modelinde kapatınca kendi kıyafeti `0x8241E9C0` uygulanır ve soyunurken beden parçası `0xDE172CC1` + dokuz giysi yuvası `0x44E21C90` (base) yazılır. Yerler Malice'taki gibi: `ALLOC 0x277D8F0`, `FILL 0x32E0600`, `SET_ITEM 0x5B2C930`, `APPLY 0x5B3F720`, `FREE 0x32DFEE0`, yuvalar `0xB061E20` (192), görünüş kilidi `0xB054400`, ped havuzu `0xDC092B0`.
- Sayfada artık aç/kapa anahtarı değil, iki ayrı düğme var: **Jason'ı soy** ve **Lucia'yı soy**. Basınca o karakterin kıyafetleri çıkar, düğme **Jason'ı giydir** / **Lucia'yı giydir** olur; tekrar basınca o karakterin kıyafetleri geri gelir. İki karakter ayrı ayrı soyulabilir (her ped'in kendi yedek isteği, `+0x60` = `0x80|havuz indeksi`). Diğer karakterin ped'i önce `other()` ile (ana karakter bayrakları varsa), yoksa envanter kökü anahtarından (Lucia `0xDEA71BFA`, Jason `0xD07C7F8D`, ped havuzu taranır) bulunur. API: `POST /api/naked/<kim>/<1|0>` (kim 0 Jason, 1 Lucia; 1 soy, 0 giydir); eski `/api/naked/1` ve `/api/naked/0` o an oynanan karaktere çalışır. Durumdaki `naked` artık bit maskesi: 1 Jason, 2 Lucia.
- Eski yöntem her `/api/state` isteğinde `robe(-1)` çağırdığı için onu hemen geri kapatıyordu; `robe(-1)` artık yalnızca bakar, kıyafeti geri giydirmez. `quit`/`swap` iki karakteri de giydirir.
- Mac'te sahte bellekle sınandı: `python3 -I nclothestest.py` (39 deneme: iki karakter ayrı soyunup giyinme, ikinci kez açma, başka yedeğe dokunmama, hata yolları, Mandy). Oyunda henüz denenmedi.
- Valentina açıkken yine çalışmaz; Bornozun yerine giy'deki 7 seçeneği o an oynanan karakteri soyar.

## Silah kodları (2026-12-27, yalnız okundu)

- Eldeki silah: envanter (0x26 bileşeni +0x18) +0x400 = silah kaydının kimliği. 0x19 bileşeni +0x1C8 aynı kimlik, +0x1B8 silahın kodu. Silah değişince ikisi birlikte değişti.
- Silah kaydı (vt 0xA2EFB10, 0xB0 bayt) para kaydıyla aynı düzende: +0x28 kimlik, +0x30 üstündeki, +0x38 tanım, +0x40 yuva. Tanımda +0x08 = kod (GTA'nın joaat adı), +0x10 = tür (bütün silahlarda 0xE68A4A98).
  Silahlar karakter > 0x5FF915FB altında. Yuvalar: 0x7A78C04D, 0xB0D77466, 0x1D2757A5. Parçaları vt 0xA2EFBD0.
- Mermi kaydı (vt 0xA2EF750, 0x48 bayt, yuva 0xB0117842) karakterin altında, +0x18 = kaç tane. Tutan adlar: AMMO_PISTOL, AMMO_SMG, AMMO_REVOLVER, AMMO_MG.
- Bomba atar: silah 0x7115D13A, mermisi 0x57BD498F (o an 12 tane), gövde parçası 0x8A61AC9B (yuva 0xDB6F4FA0) ve altında 0x60ABD50D, 0xE03724F3, 0x904AE632, 0x18F93DFD
  (yuvalar 0x742614EC, 0x20D21CDC, 0xCDD44C6D, 0xB489B2C3). Yuvası 0x1D2757A5. Oyuna eklemek henüz denenmedi.

## Yeni kıyafetler (2026-12-27)

Karakter > Yeni kıyafetler, gardıroptaki kayıtlı kıyafet yuvalarına hazır takım ekler; bornoza ve öteki takımlara dokunmaz. Jason'a 10, Lucia'ya 10 takım var, her karakterin 10 yuvası olur.

- **Nasıl:** her karakterin oyunun bellek havuzunda 31 yuvalık bir gardırop listesi var: yuva anahtarı, takım tablosundaki satır (u16) ile o satırın yaşı (u16), ad kodu, 0. Oyun bir yuvaya başka satır verebildiği için satır hep bu listeden okunur; yaşı tutmayan satıra yazılmaz. Oyuncunun kayıtlı kıyafetleri 8, 12, 15, 17, 19, 22, 23, 25, 29, 30 numaralı yuvalardır; 20 numarayı oyun göstermez. Boş yuvaya, kullanılmayan bir satırın boş duran listesi taşınır, parçalar yazılır. Kod: `outfits.h`, deneme: `python3 outtest.py`.
- **Liste nasıl bulunur:** sabit veride ona giden bir yol yok. Havuzda `{liste, 31, 31}` kaydı aranır, 31 anahtarın hepsi tutmalıdır. Bulununca saklanır, 5 saniyede bir denetlenir.
- **Adlar:** oyunun kendi yazılarından bir kod (Soldier, SWAT, Mascot gibi), serbest metin yazılamaz. Trainer yalnız kendi eklediği ve adı boş olan takıma ad verir; oyunda seçtiğin ad kalır.
- **Kapıdan çıkınca:** bornozla evden çıkınca oyunun giydireceği takım seçilir. Gardırop kaydının `+0x14` alanına o takımın yuva kodu yazılır (normalde günlük kıyafet, `9D26590D`). Yalnız eklenmiş bir takım seçilebilir; takım çıkarılır ya da yuvası boşalırsa günlük kıyafete döner. Deneme: kapıda gerçekten giydirdiği henüz görülmedi. Ayrıntı: `docs/bornoz-kapi-raporu.md`.
- **Çıplak (bodygenitals):** Jason'ın 10. yuvası (sayfada "Çıplak (bodygenitals)", eski Atlet ve şort) tek parça taşır: `7D49E472` / `339EBDBA` = bodygenitals, yuva `2A7A13A4` (kiyafetler.md). Kıyafet parçası yoktur; giyilince temel beden kalır, bodygenitals açık olur. Kapıdan çıkınca bu seçilirse dışarıda çıplak kalması beklenir; oyunda henüz denenmedi. Adı oyunda hâlâ oyunun kendi pijama yazısı olarak görünür (`OLAB[19]`).
- **Çıkarmak:** aynı yerden "Çıkar". Takım üstündeyken çıkarmaz.
- **Kaynak:** parça kodları ve yuva bilgisi [Save Garage](https://github.com/NotHGM/save-garage) (NotHGM, GPL v3), eşya adları [gta6-runtime-hashes](https://github.com/shyncf-source/gta6-runtime-hashes).

### Lucia'nın kıyafetini düzenleme

- `GET /api/dolap/1`: üstündeki (gardırop tutucusu +0x10) ve kapıdan çıkınca giyilecek (+0x14) kıyafetin parçaları, bir de sahip olunan giysiler {kod, tür}. Gardırop = 0x3DABBFA7 türü eşya; her giysinin tanımı +0x38'de, tanımın +8'i parça kodu. Tanımlar 0x80000000000 üstünde, çekirdeğin bölge listesinde görünmez ama okunur.
- `POST /api/kom/door/KİM/YER`: kapıda o yerdeki kıyafet giyilir, 10 = günlük kıyafet.
- `giysiler.json`: tür, kod ve oyundaki ad (Save Garage kataloğundan, GPL v3). `_J` yalnız Jason'a göre olanlar.
- Sayfa üstü ya da altı açıkta kalan kıyafeti kaydetmez; etek ve elbise altına külot, tayt ya da mayo ister.
