# Gardıropta bir kıyafetin yerine başkasını giydirmek

GTA VI 01.003.001, PS5. 27 Aralık 2026'da oyunda denendi: Jason gardıropta bornozu seçti, üstüne oyunun başka bir hazır kıyafeti geldi.

Oyunun koduna dokunulmuyor. Yalnızca bellekteki kıyafet tablosunda iki satır yer değiştiriyor.

## Kısa yol: hazır düğmeyi kullan

1. Oyunu ayrı bir yuvaya kaydet.
2. Trainer'da **Karakter > Görünüm > Bornozun yerine giy** satırından bir özel kıyafet seç.
3. Jason'la gardıroba gir, bornozu seç. Menü zaten açıksa önce çık, tekrar gir.
4. İşin bitince aynı satırdan **Bornozun kendisi**'ni seç.

Komutla da olur (`192.168.1.50` yerine PS5'in adresi, sondaki sayı 1, 2 ya da 3, geri almak için 0):

```bash
curl -X POST -H 'X-Trainer: 1' http://192.168.1.50:6171/api/robe/1
```

## Mantığı

Oyun bir kıyafeti şu sırayla kuruyor:

1. Karakterin temel listesi: yüz, saç, vücut.
2. Gardıropta seçilen hazır kıyafetin parçaları bunun üstüne ekleniyor.
3. Çıkan son liste karaktere giydiriliyor.

Hazır kıyafetler bir tabloda duruyor ve gardırop onları **adıyla** buluyor. Bornozun satırı başka bir kıyafetin parça listesini gösterirse, oyun bornoz yerine onu giydiriyor. Parçaları yükleme ve giydirme işini yine oyun yapıyor, bu yüzden dışarıdan karaktere parça takmaya gerek kalmıyor.

## Tablo

Yeri: oyunun taban adresi + `0xB061E1C`. İlk 4 bayt satır sayısı (192), sonra her satır `0x80` bayt.

| Satırdaki yer | Ne |
|---|---|
| +0x10 | kıyafetin adı (4 bayt) |
| +0x48 | listede kaç parçalık yer var (4 bayt) |
| +0x4C | listede kaç parça var (4 bayt) |
| +0x50 | parça listesinin adresi (8 bayt) |
| +0x60 | tür. Hazır kıyafetlerde 1 |
| +0x7A | satır kullanılıyorsa 1 |

Listedeki her parça 8 bayt: parça kodu ve kütüphane kodu.

Değiştirilen satırlar:

| Ad | Ne | Parça |
|---|---|---|
| `05680749` | bornoz | 2 |
| `5BE7B61B` | Özel kıyafet 1 | 4 |
| `27BED816` | Özel kıyafet 2 | 6 |
| `757D6946` | Özel kıyafet 3 | 5 |
| `873B0CC1` | Özel kıyafet 4 | 2 |
| `3E9BF9B4` | Özel kıyafet 5 | 2 |
| `7BCA8030` | Özel kıyafet 6 | 1 |

4-6 `kiyafetler.md` tablosundan eklendi (Jason oldukları tablodaki sıradan tahmin). 6 oyunda denendi: iç çamaşırı geldi (`D62D0676`). 4, bornozla bir parçayı (`4F177835`) paylaşıyor. 6 tek parçalık; oyun o parçayı da listeden çıkarabilir, boş görünen kayıt yine tanınıyor ama boş kıyafet giydirilmiyor.

7 artık tabloya hiç dokunmuyor: **Kıyafetsiz** moduyla birleşti. Kıyafetsiz, giyilen listeden giysileri çıkarır (temel beden kalır); saat parçasını (`8459F6C8`, yuva `7FE84E9E` = "watches") korur. 7 seçilince Kıyafetsiz açılır, başka seçenek seçilince kapanır; Kıyafetsiz açıkken sayfa 7'yi gösterir. Denemeler: boş kıyafet (`39E87C69`) hiçbir şey yapmadı; `16BA2BBD` satırını oyun başka iş için kullanıyor (tür 29); bornozun kendi listesine saati yazmak oyunu dondurdu (2026-12-27).
