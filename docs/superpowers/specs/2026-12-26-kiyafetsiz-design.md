# Kıyafetsiz (no clothing) — kısa tasarım

Tarih: 2026-12-26

## Amaç
Orijinal CheatRunner listesindeki "No clothing" hilesinin sonucunu, oyunun koduna
yazmadan yalnız veri değiştirerek trainer'a eklemek. Mandy ile birlikte de çalışmalı.

## Öğrenilenler
- Orijinal hile oyunun takım (set) fonksiyonlarını çağırıyor (0x5b2c930, 0x5b2c820,
  0x32e0600, 0x32dfee0, 0x8ec9afc) ve 0xB061E1C set tablosunu kullanıyor; Mandy için
  ayrı bir yol var (kit 0x8241E9C0). Yayın kopyasında oyun fonksiyonu çağrılamaz.
- Temel liste 0x8B4B1299 (set 37) yüz/saç/gövde parçalarıdır (Mandy açıkken 33 parça).
- Giyilen liste (bileşen 7: +0x160 sayı, +0x168 blok işaretçileri; blok +8+40*j
  parça işaretçisi; parça 0x18 bayt {part, lib, lib2, place, set_adı, bayrak})
  aktif çalışma takımının listesiyle aynıdır. Kıyafetler listenin sonuna eklenir.
  Örnek (Mandy): 37 = temel 33 + 4 kıyafet (4C8626CC, 57091078, 62D2E13B, 00897030).
- Mandy açıkken temel liste Mandy'nin yüz/saç/gövdesidir; kıyafetleri kesmek
  Mandy'nin bedenini bırakır. Mandy'nin özel yoluna gerek yok.

## Yaklaşımlar
1. (Seçilen) Giyilen listeyi kes: bileşen 7 +0x160 sayısını temel listeye ait
   önek uzunluğuna düşür (37→33); aynı sayıyı giyilen parçaların `set_adı` alanının
   gösterdiği takımın +0x4C alanına yaz (oyun yeniden kursa bile kıyafetsiz kalsın).
   Kapatınca/quit/swap'ta eski sayıları geri koy. Temel listeye ve parça
   içeriklerine yazılmaz. Uygun önek yoksa (>=16 değilse ya da kıyafetler sonda
   değilse) hiçbir şey yazılmaz.
2. Takım listesini kalıcı küçültmek (temel listeyi değiştirmek): kayda işlenir,
   "sadece elbise" kırılganlığını geri getirir, gerek yok.
3. Yalnız takım sayısını değiştirip oyunun kıyafet değişimini beklemek: anında
   etki yok.

## Parçalar
- trainer.c: yeni `naked/1|0` API yolu, `/api/state` içinde `naked` alanı,
  `naked()` ve `naked_step()` (25-500 ms'de bir doğrula, oyun yeniden kurarsa
  yeniden uygula; karakter değişince eskisini geri koy, yenisine uygula),
  tick ve poll timeout'u, quit/swap'te geri alma. Görüntü alanı yazımı mevcut
  `set_count()` ile (0xB061E1C aralığı), heap yazımları `wr()` ile.
- page.html: "Kıyafetsiz" anahtarı ve durum yazısı.
- kur.sh: açık hile listesine `naked`.
- CheatRunner: bizimki JSON listesine `{"type":"checkbox","trainer":"naked"}`,
  cr_trainer.c izin listesine `naked`; program ve liste yeniden kurulur.
- README: bulgu ve hile notu (oyunda doğrulandıktan sonra).

## Sınama
1. Derle, `sh kur.sh` ile kur; `naked/1` aç: giyilen sayısı 37→33, takım sayısı
   37→33, parça listeleri aynı; `naked/0`: ikisi de eski değerine döner.
2. Oyunda görsel doğrulama (kullanıcı): kıyafetler gider, kapatınca geri gelir;
   aç-kapa-aç.
3. Mandy açıkken `naked/1`: Mandy bedeni kalır; `naked/0`: kıyafetler geri gelir.
4. Kıyafet değiştirince (cheat açık) yeniden uygulanır; "only clothes" olmaz.
5. CheatRunner panelinden aynı anahtar çalışır.
