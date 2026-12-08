# ProMild Hammer — versi diperbaiki

Alat uji kekuatan pukulan palu: load cell (HX711) membaca pukulan, lalu strip LED naik sesuai kekuatannya, disertai suara dari DFPlayer Mini (microSD).
**Pin, komponen, dan alur kerja lama tetap sama.** Audio memakai pin yang sebelumnya kosong (D5, D6, D7).

## Wiring (NodeMCU V3 / ESP8266)

> Daftar komponen lengkap (BOM), koneksi per modul, jalur daya, dan daftar periksa ada di **`BOM_dan_Wiring.md`**.

| Komponen | Pin NodeMCU | Catatan |
|---|---|---|
| HX711 DOUT | D1 (GPIO5) | |
| HX711 SCK | D2 (GPIO4) | |
| HX711 VCC / GND | 3V3 / GND | Jika ada, sambungkan pin RATE HX711 ke VCC (80 sampel/detik) agar pukulan lebih akurat terbaca |
| Strip LED utama (DIN) | D8 (GPIO15) | Pasang resistor 330 Ω seri di jalur data |
| Strip LED kedua (DIN) | D3 (GPIO0) | Pasang resistor 330 Ω seri di jalur data |
| Tombol | D0 (GPIO16) ke GND | **Wajib pasang resistor 10 kΩ dari D0 ke 3V3** (lihat di bawah) |
| Potensio (wiper) | A0 | Kedua kaki lainnya ke 3V3 dan GND |
| DFPlayer RX | D5 (GPIO14) | Lewat resistor **1 kΩ** seri |
| DFPlayer TX | D6 (GPIO12) | Lewat resistor 1 kΩ seri |
| DFPlayer BUSY | D7 (GPIO13) | **Wajib** jika musik idle aktif (lihat catatan audio) |
| DFPlayer VCC / GND | Rel 5 V PSU / GND | Kapasitor 470–1000 µF di dekat VCC DFPlayer |
| DFPlayer SPK_1 / SPK_2 | Speaker 4–8 Ω, maks. 3 W | **Jangan** sambungkan speaker ke GND. Untuk suara lebih keras: DAC_L/DAC_R → amplifier PAM8610 / TPA3116 |

### Catatan penting hardware
1. **D0 (GPIO16) tidak punya pull-up internal.** Di ESP8266, `INPUT_PULLUP` tidak berfungsi pada D0. Tanpa resistor 10 kΩ ke 3V3, pin ini mengambang dan "tombol" bisa terbaca ditekan sendiri, sehingga alat masuk mode setting (10 detik) secara acak.
2. **Daya LED.** 52 LED putih penuh bisa menarik ±3 A pada 5 V. Pakai adaptor 5 V minimal 3–4 A, GND adaptor disatukan dengan GND NodeMCU, dan pasang kapasitor 1000 µF di input 5 V strip. Jika daya kurang, turunkan `BRIGHTNESS` di Bagian 2 (misalnya 150).
3. **Level data 3,3 V ke strip 5 V.** Biasanya tetap jalan, tetapi bila LED berkedip acak, pakai level shifter (74AHCT125) atau beri strip daya sekitar 4,5–4,7 V.
4. **D3 dan D8 adalah pin boot.** Kedua pin ini aman dipakai untuk data LED. Jangan beri pull-up/pull-down tambahan di D3 atau D8.
5. Jika warna LED tertukar (merah jadi hijau), ganti `TIPE_LED` dari `NEO_RGB` menjadi `NEO_GRB` (Bagian 2).
6. **Daya NodeMCU V3 lewat pin VIN.** Sambungkan rel 5 V ke **VIN** (lewat dioda 1N5819, anoda di rel 5 V), bukan ke pin **VU**. Pin VU pada NodeMCU LoLin adalah keluaran 5 V dari USB. Dioda mencegah USB laptop ikut menyuplai strip LED dan DFPlayer saat upload/kalibrasi, sehingga USB dan PSU boleh tersambung bersamaan.
7. **Tombol FLASH bawaan board tersambung ke D3** (strip LED kedua). Jangan ditekan saat alat berjalan atau saat dinyalakan (board akan masuk mode upload).
8. **LED biru bawaan** ada di D4 (GPIO2). Pin ini sengaja tidak dipakai. Jangan pakai pin SD2/SD3/CMD/CLK/SD0/SD1 — semuanya terhubung ke chip flash.
9. NodeMCU V3 (LoLin) memakai chip USB **CH340G**. Pasang driver CH340 jika port COM tidak muncul.

### Catatan audio (DFPlayer Mini)
1. **Kabel BUSY (D7) wajib dipasang** jika `MUSIK_IDLE_AKTIF = true`. Tanpa kabel ini, program mengira tidak ada lagu yang diputar dan akan memulai ulang musik idle setiap detik.
2. ESP hanya *mengirim* perintah ke DFPlayer. Status "sedang memutar" dibaca dari pin BUSY, bukan lewat Serial, karena update strip LED bisa merusak data Serial yang diterima.
3. **Mencegah dengung:** tarik kabel 5V DFPlayer langsung dari power supply (jangan dari ujung strip LED), satukan semua GND di satu titik, dan pasang kapasitor di VCC DFPlayer.
4. DFPlayer butuh sekitar 1,5 detik untuk siap setelah menyala, jadi startup alat sedikit lebih lama.
5. Program tidak menunggu balasan DFPlayer (`isACK = false`), jadi modul tiruan yang tidak membalas tetap bisa dipakai.
6. Tanpa DFPlayer: ubah `PAKAI_AUDIO` menjadi `0` di Bagian 2. Program berjalan seperti versi tanpa suara.

### Isi SD card
microSD maksimal 32 GB, format **FAT32**. Buat folder `01` dan isi dengan file bernama nomor:

| File | Kapan diputar |
|---|---|
| `01/001.mp3` | Musik idle (diulang selama menunggu pukulan) |
| `01/002.mp3` | Bunyi pukulan, mulai saat pukulan terdeteksi dan selama meteran naik |
| `01/003.mp3` | Hasil **rendah** (< 40% skala) |
| `01/004.mp3` | Hasil **sedang** (40–79%) |
| `01/005.mp3` | Hasil **tinggi** (80–99%) |
| `01/006.mp3` | **Nilai penuh**, saat kedua strip berkedip |
| `01/007.mp3` | Bip saat masuk mode setting |

- Suara baru selalu memotong suara yang sedang diputar.
- Setelah suara hasil selesai, musik idle diputar lagi otomatis.
- Pukulan berikutnya memotong musik idle.
- Nomor file, folder, volume, batas persen, dan musik idle aktif/mati bisa diatur di Bagian 2.

### Catatan WiFi & web
1. ESP tersambung ke hotspot HP sebagai *station* (mode STA). Nama dan password hotspot diisi di Bagian 2 (`WIFI_SSID`, `WIFI_PASSWORD`). Hotspot harus **2,4 GHz**.
2. Program **tidak menunggu** WiFi. Alat langsung bisa dipakai, dan WiFi tersambung sendiri di latar belakang (juga tersambung ulang otomatis jika terputus).
3. Saat tersambung pertama kali, strip kedua berkedip hijau 3 kali dan IP dicetak di Serial Monitor.
4. Selama animasi hasil dan mode setting, web tetap dilayani (memakai `tunggu()` sebagai pengganti `delay()`).
5. Pengaturan web disimpan di flash (EEPROM emulasi). Jika isi `struct Pengaturan` diubah, ganti juga `KODE_PENGATURAN` agar data lama diabaikan.
6. **Perubahan perilaku potensio:** skala penuh sekarang tersimpan di pengaturan. Potensio hanya dibaca saat **mode setting** (tekan tombol); hasilnya disimpan dan juga terlihat di web. Memutar potensio tanpa menekan tombol tidak mengubah skala.
7. **Grafik sensor:** setiap kali web membaca `/data` (0,7 detik), ESP mengirim bacaan **terbesar** sejak pembacaan sebelumnya (`puncak`), jadi pukulan singkat tetap terlihat di grafik. Halaman menyimpan 60 titik terakhir.
8. Halaman web tidak memakai password. Siapa pun yang tersambung ke hotspot yang sama bisa membukanya.

## Cara pakai (sama seperti asli)
- Nyalakan alat tanpa beban di load cell; alat melakukan tare otomatis.
- Saat menunggu, strip menampilkan animasi meteor.
- Pukul: strip menyala penuh sesaat, lalu meteran naik sesuai kekuatan pukulan dan berkedip. Jika mencapai skala penuh, kedua strip berkedip lebih lama.
- **Mode setting:** tekan tombol, putar potensio. Selama 10 detik, posisi skala ditampilkan sebagai 1 LED putih. Setelah itu nilainya disimpan.
- **Suara:** musik idle saat menunggu → bunyi pukulan saat meteran naik → suara hasil (rendah/sedang/tinggi/penuh) saat berkedip.
- **Kalibrasi:** lewat halaman web (Faktor kalibrasi → Simpan), atau Serial Monitor (9600) dengan `+`/`a` atau `-`/`z` lalu simpan lewat web.
- **Web:** buka IP alat di browser HP untuk melihat hasil dan mengubah pengaturan.

## Daftar perbaikan

| # | Masalah di program asli | Perbaikan |
|---|---|---|
| 1 | Tombol setting: LED penanda skala diisi tapi `strip.show()` tidak pernah dipanggil, sehingga tidak ada yang terlihat | Mode setting sekarang menampilkan posisi potensio secara langsung selama 10 detik |
| 2 | `setup()` dipanggil ulang setelah setiap pukulan dan setiap setting (Serial, strip, dan HX711 di-`begin` ulang) | Bagian yang perlu diulang dipisah ke `resetGame()`: baca potensio, tare ulang, reset variabel |
| 3 | `if (j >= PIXEL_COUNT) blinking11(...); blinking22(...);` tanpa kurung kurawal, sehingga `blinking22` selalu jalan dan kedipan normal jadi tidak rata | Diberi blok yang benar. Saat skala penuh, kedua strip berkedip bersamaan |
| 4 | Pembacaan pertama di atas 15 langsung dipakai, padahal pukulan hanya berlangsung sesaat dan bacaan pertama sering belum puncaknya (`Dold` selalu direset ke 0, jadi `max()` tidak berguna) | Setelah pukulan terdeteksi, nilai terbesar diambil selama 250 ms (`JENDELA_PUNCAK_MS`) |
| 5 | `scale.get_units()` menunggu data HX711 (hingga 100 ms) setiap loop, ditambah `delay(30)` dari meteor, sehingga tombol dan animasi lambat | Memakai `scale.is_ready()`, dan meteor tidak lagi memblok (berbasis `millis()`) |
| 6 | Rentang potensio berbeda: `setup` memakai 0–1024 → 50–500, tombol memakai 0–1028 → 0–500 (Setting bisa 0, berisiko pembagian nol di `map`) | Disatukan dalam `bacaSetting()`: 0–1023 → 50–500 dan dibatasi dengan `constrain` |
| 7 | `int Status = 1;` di `setup()` membuat variabel lokal baru, sehingga variabel global tidak berubah | Diperbaiki menjadi `Status = 1;` |
| 8 | `colorUP`: jika hasil tepat 10 LED, tidak ada jeda sama sekali (`i < 10` dan `i > 10` sama-sama salah) | Diubah menjadi `i <= 10`. Jeda lainnya tetap sama seperti asli |
| 9 | Meteor menulis ke indeks negatif atau melebihi jumlah LED, dan hanya kebetulan tidak error | Memakai `% PIXEL_COUNT` |
| 10 | `set_scale()` dipanggil di setiap loop. Kalibrasi lewat Serial tidak menampilkan nilai | `set_scale` dipanggil saat reset dan saat nilai diubah, dan nilai barunya dicetak |
| 11 | Variabel yang tidak dipakai (`containData[100]`, `mode`, `i`, `Dold`, `hi`, `ijo`, `cont`, `colors2`, `Status`, `Stop`) dan fungsi kembar (`blinking1/2/11/22`) | Dihapus atau digabung. Efek api dan pelangi tetap disimpan sebagai cadangan |
| 12 | Jika HX711 tidak menjawab (kabel lepas/salah), `scale.read_average()` di `setup()` dan `scale.tare()` menunggu **selamanya**: LED, tombol, dan web ikut mati, alat terlihat "hang" | `wait_ready_timeout()` dulu; jika gagal, tare dilewati dan muncul pesan `HX711 TIDAK TERDETEKSI` / status web `SENSOR ERROR`, alat tetap jalan |
| 13 | Pukulan hanya terdeteksi jika nilai **positif**. Jika kabel A+/A- terbalik atau tanda faktor kalibrasi salah, pukulan terbaca negatif, tidak pernah melewati ambang, dan alat terlihat tidak bereaksi | Nilai sensor memakai nilai mutlak (`bacaSensor()`), jadi arah kabel tidak berpengaruh |
| 14 | Kabel DT lepas membuat pin mengambang; bacaan rusak (0 / -1) bisa dianggap pukulan atau tidak terdeteksi sebagai error | Bacaan mentah 0 / -1 berturut-turut ditandai `SENSOR ERROR` dan tidak dianggap pukulan; angka mentah ditampilkan di Serial Monitor dan web |
| 15 | Nilai sensor **selalu tampil 0**: hasil dibulatkan ke bawah (`int`), sedangkan dengan faktor -7050 tekanan biasa sering < 1 | Nilai sensor memakai desimal; ada **kalibrasi dengan beban** di web (faktor dihitung otomatis), dan selisih mentah ditampilkan agar terlihat sensor bereaksi atau tidak |
| 16 | Load cell lepas membuat HX711 **saturasi** (mentah mentok 8388607/-8388608); tare menyamakannya sehingga nilai selalu 0 tanpa pesan apa pun | Saturasi dan bacaan membeku dideteksi → `SENSOR ERROR` dengan penjelasan di web dan Serial Monitor |
| 17 | **Lampu tidak pernah terpicu** walau sensor bereaksi: perubahan mentah ± 900 ÷ faktor -7050 = 0,1, jauh di bawah ambang 15 | Faktor awal 10 (900 → 90), ambang awal 30. Pengaturan tersimpan di-reset sekali ke nilai awal baru (`KODE_PENGATURAN` diganti) |
| 18 | Tare setelah setiap pukulan: jika landasan masih bergetar/ditekan, titik nol jadi salah | Tidak tare setelah pukulan. Deteksi berdasarkan **perubahan dari garis dasar** yang mengikuti drift saat diam; ambang otomatis minimal 4 × derau; satu pukulan baru bisa memicu lagi setelah sensor tenang |

## Library yang dibutuhkan (Arduino IDE)
- Board: **esp8266** → *NodeMCU 1.0 (ESP-12E Module)*
- **HX711** oleh Bogdan Necula (bogde)
- **Adafruit NeoPixel**
- **DFRobotDFPlayerMini** oleh DFRobot
- SoftwareSerial sudah termasuk di core ESP8266 (tidak perlu dipasang)

Program sekarang **satu file**: `ProMild_Hammer.ino` (simpan di folder bernama `ProMild_Hammer`).

## Struktur program (untuk programmer)
File dibagi menjadi 12 bagian berurutan. Setiap fungsi ditulis sebelum dipakai, jadi file bisa dibaca dari atas ke bawah:

| Bagian | Isi | Yang biasa diubah |
|---|---|---|
| 1 | Pin hardware | Jika wiring berubah |
| 2 | Pengaturan | **WiFi (SSID/password)**, nilai awal pengaturan, jumlah LED, tipe LED, brightness, ambang pukulan, rentang skala, kecepatan animasi, jumlah kedip, **volume, nomor file suara, batas persen, musik idle** |
| 3 | Objek & variabel global | – |
| 4 | Fungsi bantu LED (`isiStrip`, `matikanSemua`, `Wheel`) | – |
| 5 | Audio: `mulaiAudio()`, `putarSuara()`, `audioSedangMain()`, `jagaMusikIdle()`, `suaraHasil()` | Aturan pemilihan suara hasil |
| 6 | Animasi idle (`animasiMeteor`) dan efek cadangan (`efekPelangi`, `efekPelangiWipe`, `efekApi`) | Ganti animasi idle di `loop()` |
| 7 | Potensio, pengaturan tersimpan (`muatPengaturan`, `simpanPengaturan`, `terapkanPengaturan`), `resetGame()`, mode setting, tombol | – |
| 8 | Load cell: `adaPukulan()`, `ambilNilaiPuncak()` | – |
| 9 | Tampilan hasil: `kilatanPutih()`, `meteranNaik()`, `kedipHasil()`, `tampilkanHasil()` | Urutan tampilan dan suara hasil |
| 10 | Serial Monitor: `tampilMonitorSerial()` (baris data tiap 0,5 detik), perintah `s` / `+` / `-` | Format baris monitor |
| 11 | WiFi & halaman web: `mulaiWifi()`, `cekWifi()`, handler `/`, `/data`, `/set`, `/tare`, `/reset`, `/default` | Tampilan halaman (`HALAMAN_WEB`) |
| 12 | `setup()` dan `loop()` | – |

`loop()` hanya berisi alur utama: layani web → cek WiFi → cek tombol → jika ada pukulan, tampilkan hasil → jika tidak, animasi idle + jaga musik idle + cek kalibrasi.
