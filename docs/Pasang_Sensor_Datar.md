# Pasang sensor datar (load cell pelat persegi 4 kabel)

Panduan untuk load cell **pelat persegi tipis** dengan celah berbentuk U dan 4 lubang di sudut (4 kabel: merah, hitam, putih, hijau). Program **tidak perlu diubah**: sensor tetap dibaca lewat HX711, dan nilainya disesuaikan lewat **Kalibrasi otomatis** di web.

## 1. Wiring

![Wiring sensor datar ke HX711 dan NodeMCU](sensor_datar_kabel.png)

| Kabel sensor | HX711 | | HX711 | NodeMCU V3 |
|---|---|---|---|---|
| Merah | E+ | | VCC | **3V** (bukan 5 V) |
| Hitam | E− | | GND | G |
| Putih | A− | | DT | D1 |
| Hijau | A+ | | SCK | D2 |
| — | B− / B+ dibiarkan kosong | | | |

- Pasang kapasitor **100 nF** antara VCC dan GND, sedekat mungkin dengan HX711.
- **Solder** kabel sensor langsung ke HX711. Jangan pakai jumper Dupont, karena kontak yang goyang membuat nilai melompat-lompat.
- Kabel sensor ↔ HX711 dibuat **sependek mungkin**; kabel HX711 ↔ NodeMCU boleh lebih panjang.
- Kalau nilai **turun** saat ditekan, tukar kabel **putih ↔ hijau**. Langkah ini tidak wajib, karena program memakai nilai mutlak.
- Warna kabel bisa berbeda antar pabrik. Kalau ragu, ukur hambatan semua pasangan kabel dengan multimeter: pasangan dengan hambatan **terbesar** adalah E+ / E− (cara lengkap di [BOM_dan_Wiring.md](BOM_dan_Wiring.md#62-koneksi-kabel-load-cell--hx711)).

### Dua sensor sekaligus (opsional)

Gabungkan kabel yang warnanya sama: merah + merah ke E+, hitam + hitam ke E−, putih + putih ke A−, hijau + hijau ke A+. Keduanya tetap masuk **kanal A**. Hasilnya rata-rata kedua sensor, cocok untuk landasan yang ditopang di dua titik. Mulai dengan **satu sensor** dulu sampai berhasil.

## 2. Cara pasang

![Cara pasang sensor datar](sensor_datar_pasang.png)

Sensor ini membaca **lenturan lidah tengah** (bagian U bagian dalam, yang berlubang) terhadap **bingkai luarnya**. Jadi:

1. **Bingkai luar ke dasar alat.** Baut lewat 4 lubang sudut, dengan **ring/spacer ± 3 mm di bawah** tiap sudut, supaya lidah tengah menggantung bebas di atas dasar.
2. **Lubang tengah ke landasan.** Pasang baut di lubang tengah dengan **ring ± 3 mm di atas** sensor dan mur di bawahnya. Buat **ceruk/lubang** di dasar alat tepat di bawah lubang tengah, supaya mur dan ujung baut tidak menyentuh dasar.
3. **Landasan hanya menyentuh ring tengah.** Pelat landasan (besi/aluminium 3–5 mm) dibaut ke baut tengah. Tepinya tidak boleh menyentuh bingkai luar sensor maupun kepala baut sudut.
4. **Penahan beban berlebih (stopper).** Pasang balok/baut penahan di tepi landasan dengan **celah 0,5–1 mm** ke landasan. Pukulan keras ditahan penahan, sehingga sensor tidak bengkok permanen.
5. **Karet/foam 3–5 mm di atas landasan.** Jangan memukul sensor langsung dengan palu.
6. **Jaga celah U tetap kosong**: jangan terisi lem, kabel, atau kotoran. Jangan menekan, menggores, atau menyolder di dekat lapisan putih (strain gauge). Kabel diikat ke dasar alat supaya tidak menarik sensor.

> **Sensor tanpa lem pelindung.** Kalau lapisan lem putih di atas strain gauge tidak ada (strain gauge terlihat seperti lembaran putih bergaris), sensor itu mudah rusak. Pakai sensor yang masih berlem sebagai sensor utama.

> **Kapasitas.** Sensor tipis seperti ini biasanya hanya untuk beberapa kg sampai puluhan kg. Cek kapasitasnya di toko. Penahan pada langkah 4 wajib untuk alat pukul palu.

### File laser cutting

Desain siap potong (dasar & landasan akrilik 5 mm + pelat besi 1 mm, DXF/SVG) ada di [`hardware/laser`](../hardware/laser/README.md). **Ukur sensor dulu** dan sesuaikan ukurannya di sana sebelum memotong.

## 3. Cek setelah dipasang

1. Upload [`firmware/Test_HX711`](../firmware/Test_HX711/Test_HX711.ino), buka Serial Monitor.
2. Diam: catat nilai saat landasan tidak disentuh.
3. Tekan landasan dengan tangan: nilai harus **naik ratusan atau lebih**.

| Yang terlihat | Penyebab | Perbaikan |
|---|---|---|
| Naik cuma belasan | Gaya lewat bingkai luar, atau lidah tengah tertahan | Cek ring di bawah sudut dan di atas lubang tengah, cek ceruk di bawah mur |
| Turun saat ditekan | A+ / A− tertukar | Tukar putih ↔ hijau (tidak wajib) |
| Nilai bergeser terus saat diam | Baut kendor atau kabel tertarik | Kencangkan baut, ikat kabel |
| `SATURASI` / nilai mentok | Kabel sensor lepas atau salah pasang | Cek solderan E+/E−/A+/A− |
| `0` atau `-1` terus | DT/SCK lepas, atau HX711 tidak dapat daya | Cek VCC 3V, GND, D1, D2 |

4. Kalau sudah naik ratusan, upload program utama `ProMild_Hammer`.
5. Di web: **Nol-kan sensor**, lalu **Kalibrasi otomatis** (3 detik diam, lalu 5 detik pukul/tekan sekuat-kuatnya).
