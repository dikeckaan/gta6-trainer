# Bornozla dışarı çıkınca kıyafeti ne değiştiriyor?

27 Aralık 2026, GTA VI 01.003.001. Jason evde bornozluydu ve kapıdan çıktı. Bellek yalnızca okundu, hiçbir şey yazılmadı.

## Sonuç

Oyun her karakter için küçük bir gardırop nesnesi tutuyor. İçinde yan yana iki kod var:

| Alan | Çıkmadan önce | Çıktıktan sonra | Anlamı |
|---|---|---|---|
| `+0x10` | `E2C176D8` (bornoz yuvası) | `9D26590D` (günlük yuva) | üstündeki kıyafetin yuvası |
| `+0x14` | `9D26590D` | `9D26590D` | büyük olasılıkla dönülecek günlük kıyafet |

Kapıda oyun `+0x14`'teki kodu `+0x10`'a geçirdi ve o yuvadaki kıyafeti giydirdi. İzlenen yerlerde yuva kodu değişen tek adres `+0x10`'du.

## Bornozun durumu

Bornoz kendi hâlinde: 26 numaralı yuva, takım tablosunda 26. satır, 2 parça (`4F177835`, `833EC767`). Kapıdan çıkınca içeriği değişmedi.

Günlük yuva (18 numara) o anda 117. satırdaydı, 5 parça: Hawaiian Shirt, Fitted Tank, Loose Linen Pants, Eris Rise Low, Takio Digital Sports Watch.

## Saniye saniye

Süreler izlemenin başından itibaren.

| Süre | Ne oldu |
|---|---|
| 80,98 | 21. satırda 39 parçalık yeni bir liste hazırlandı: 34 vücut parçası + 5 günlük kıyafet |
| 81,13 | 31. satır (önceki kıyafet) 39 parçadan 36'ya indi: artık bornozlu hâl |
| 81,16 | 32. satır (üstündeki kıyafet) 36 parçadan 39'a çıktı: artık günlük kıyafet |
| 81,16 | Gardırop nesnesinde `+0x10` bornozdan günlük yuvaya döndü |

Hazırlıktan bitişe 0,2 saniyeden az sürdü.

## Adresler

- Takım tablosu: taban + `0xB061E1C`. Önce u32 192, sonra 0x80 baytlık satırlar; `+0x4C` parça sayısı, `+0x50` parça listesi.
- Jason'ın gardırop nesnesi bu oturumda `0x103035FFF0`, Lucia'nınki `0x1030360938`. Oyun yeniden açılınca değişebilir.
- Nesnenin düzeni: `+0x00` 31 yuvalık liste, `+0x08` u16 31 / u16 31, `+0x10` ve `+0x14` yukarıdaki iki kod.
- Nesneyi bulmak: havuzda `{işaretçi, 0x001F001F}` aranır, 31 yuva anahtarı denetlenir (`outfits.h`, `ward_list`).

## Bunun anlamı

Bornozun yerine başka bir takım konduğunda da `+0x10` bornoz kodunu gösterir, yani oyun onu yine bornoz sayar ve kapıda çıkarır. Dışarıda da kalması istenen takım bornoza değil, kayıtlı kıyafet yuvalarına konmalı (Karakter > Yeni kıyafetler). O yuvaların kodu farklı olduğu için kapıda değişmemesi beklenir. Bu henüz denenmedi.

## Bilinmeyenler

- `+0x14`'ün "dönülecek kıyafet" olduğu tek bir çıkıştan çıkarıldı, kesin değil. Lucia'da da aynı kod duruyor.
- Kapıdan çıkıldığına karar veren yer bulunmadı. O karar oyunun kodunda veriliyor olmalı; bu çalışmada koda bakılmadı.
- `+0x14`'e başka bir yuvanın kodu yazıldı (Kapıdan çıkınca seçeneği, "Atlet ve şort"). Kapıda işe yarayıp yaramadığı henüz görülmedi.
- İzlenen yerler: takım tablosu, gardırop nesneleri, ilk 12 MB havuz ve 58 MB sabit veri. Belleğin geri kalanı karşılaştırılmadı.
