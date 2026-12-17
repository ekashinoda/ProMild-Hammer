# ProMild Hammer — versi diperbaiki

Alat uji kekuatan pukulan palu: load cell (HX711) membaca pukulan, lalu strip LED naik sesuai kekuatannya, disertai suara dari DFPlayer Mini (microSD).
**Pin lama tetap sama**, kecuali tombol (D0) dan potensio (A0) yang sudah dihapus: semua pengaturan sekarang lewat web. Audio memakai pin D5, D6, D7.

## Wiring (NodeMCU V3 / ESP8266)

> Daftar komponen lengkap (BOM), koneksi per modul, jalur daya, dan daftar periksa ada di **`BOM_dan_Wiring.md`**.

| Komponen | Pin NodeMCU | Catatan |
|---|---|---|
| HX711 DOUT | D1 (GPIO5) | |
| HX711 SCK | D2 (GPIO4) | |
| HX711 VCC / GND | 3V3 / GND | Jika ada, sambungkan pin RATE HX711 ke VCC (80 sampel/detik) agar pukulan lebih akurat terbaca |
| Strip LED utama (DIN) | D8 (GPIO15) | Pasang resistor 330 Ω seri di jalur data |
| Strip LED kedua (DIN) | D3 (GPIO0) | Pasang resistor 330 Ω seri di jalur data |
| — | D0, A0 | Tidak dipakai (dulu tombol & potensio) |
| DFPlayer RX | D5 (GPIO14) | Lewat resistor **1 kΩ** seri |
| DFPlayer TX | D6 (GPIO12) | Lewat resistor 1 kΩ seri |
| DFPlayer BUSY | D7 (GPIO13) | **Wajib** jika musik idle aktif (lihat catatan audio) |
| DFPlayer VCC / GND | Rel 5 V PSU / GND | Kapasitor 470–1000 µF di dekat VCC DFPlayer |
| DFPlayer SPK_1 / SPK_2 | Speaker 4–8 Ω, maks. 3 W | **Jangan** sambungkan speaker ke GND. Untuk suara lebih keras: DAC_L/DAC_R → amplifier PAM8610 / TPA3116 |

### Catatan penting hardware
1. **Tombol, potensio, dan resistor 10 kΩ di D0 tidak dipakai lagi.** Jika masih terpasang dari rakitan lama, boleh dilepas atau dibiarkan; program tidak membaca D0 dan A0.
2. **Daya LED.** 52 LED putih penuh bisa menarik ±3 A pada 5 V. Pakai adaptor 5 V minimal 3–4 A, GND adaptor disatukan dengan GND NodeMCU, dan pasang kapasitor 1000 µF di input 5 V strip. Jika daya kurang, turunkan `BRIGHTNESS` di Bagian 2 (misalnya 150).
3. **Level data 3,3 V ke strip 5 V.** Biasanya tetap jalan, tetapi bila LED berkedip acak, pakai level shifter (74AHCT125) atau beri strip daya sekitar 4,5–4,7 V.
4. **D3 dan D8 adalah pin boot.** Kedua pin ini aman dipakai untuk data LED. Jangan beri pull-up/pull-down tambahan di D3 atau D8.
5. LED yang terpasang **satu warna**: strip utama = 2 strip addressable **merah** (data diparalel di D8), strip kedua = 1 strip addressable **putih** (D3). Semua tampilan memakai warna PUTIH (ketiga kanal penuh) supaya LED satu warna pasti menyala, dan tanda status dibedakan lewat **pola kedip**: WiFi tersambung = kedip cepat 3×, hotspot cadangan = menyala panjang 1×, kalibrasi berhasil = kedip lambat 2×, gagal = kedip sangat cepat 8×, Mode Aman = kedip pelan terus. `TIPE_LED` tidak berpengaruh untuk LED satu warna.
6. **Daya NodeMCU V3 lewat pin VIN.** Sambungkan rel 5 V ke **VIN** (lewat dioda 1N5819, anoda di rel 5 V), bukan ke pin **VU**. Pin VU pada NodeMCU LoLin adalah keluaran 5 V dari USB. Dioda mencegah USB laptop ikut menyuplai strip LED dan DFPlayer saat upload / membuka Serial Monitor, sehingga USB dan PSU boleh tersambung bersamaan.
7. **Tombol FLASH bawaan board tersambung ke D3** (strip LED kedua). Jangan ditekan saat alat berjalan atau saat dinyalakan (board akan masuk mode upload).
8. **LED biru bawaan** ada di D4 (GPIO2). Pin ini sengaja tidak dipakai. Jangan pakai pin SD2/SD3/CMD/CLK/SD0/SD1 — semuanya terhubung ke chip flash.
9. NodeMCU V3 (LoLin) memakai chip USB **CH340G**. Pasang driver CH340 jika port COM tidak muncul.

### Catatan audio (DFPlayer Mini)
1. **Kabel BUSY (D7) wajib dipasang** jika `MUSIK_IDLE_AKTIF = true`. Tanpa kabel ini, program mengira tidak ada lagu yang diputar dan akan memulai ulang musik idle setiap detik.
2. ESP hanya *mengirim* perintah ke DFPlayer. Status "sedang memutar" dibaca dari pin BUSY, bukan lewat Serial, karena update strip LED bisa merusak data Serial yang diterima.
3. **Mencegah dengung:** tarik kabel 5V DFPlayer langsung dari power supply (jangan dari ujung strip LED), satukan semua GND di satu titik, dan pasang kapasitor di VCC DFPlayer.
4. DFPlayer butuh sekitar 1,5 detik untuk siap setelah menyala, jadi startup alat sedikit lebih lama.
5. Program tidak menunggu balasan DFPlayer (`isACK = false`), jadi modul tiruan yang tidak membalas tetap bisa dipakai.
   Akibatnya perintah yang dikirim saat DFPlayer belum siap **terbuang tanpa kabar**. Setelah reset, DFPlayer kembali ke **volume 30 (maksimal)** dan masih membaca microSD 1–3 detik, jadi perintah volume tunggal 0,2 detik setelah reset (versi lama) sering hilang dan musik berbunyi penuh. Sekarang `mulaiAudio()` menunggu 1 detik lalu mengirim volume 3×, dan `putarFile()` mengirim `volume(cfg.volume)` sebelum **setiap** `playFolder()`, jadi volume selalu mengikuti pengaturan.
6. Tanpa DFPlayer: ubah `PAKAI_AUDIO` menjadi `0` di Bagian 2. Program berjalan seperti versi tanpa suara.

### Isi SD card
microSD maksimal 32 GB, format **FAT32**. Salin folder `sd-card/01` dari repository (sudah berisi file MP3 buatan `sd-card/buat_suara.py`) ke root microSD:

| File | Kapan diputar |
|---|---|
| `01/001.mp3` | Musik idle (diulang selama menunggu pukulan) |
| `01/002.mp3` | Bunyi pukulan, mulai saat pukulan terdeteksi dan selama meteran naik |
| `01/003.mp3` | Hasil **rendah** (< 40% batas atas) |
| `01/004.mp3` | Hasil **sedang** (40–79%) |
| `01/005.mp3` | Hasil **tinggi** (80–99%) |
| `01/006.mp3` | **Nilai penuh**, saat kedua strip berkedip |

- Suara baru selalu memotong suara yang sedang diputar.
- Setelah suara hasil selesai, musik idle diputar lagi otomatis.
- Pukulan berikutnya memotong musik idle.
- Nomor file tiap kejadian, volume, dan musik idle aktif/mati diatur di web (kartu **Suara**); nilai awalnya `001`–`006` dan ada di Bagian 2 bersama folder dan batas persen.
- Tabel di atas adalah nomor file **bawaan**. Jika diganti di web, kejadiannya tetap sama, hanya file MP3 yang diputar berubah.

### Catatan WiFi & web
1. ESP tersambung ke hotspot HP sebagai *station* (mode STA). Nama dan password hotspot tersimpan di EEPROM (`cfg.wifiSsid`, `cfg.wifiPass`), diganti lewat `POST /wifi`; nilai awalnya `WIFI_SSID`, `WIFI_PASSWORD` di Bagian 2. Hotspot harus **2,4 GHz**. Gagal tersambung `WIFI_TUNGGU_MS` (30 dtk): mode AP `AP_NAMA` di 192.168.4.1. AP tanpa stasiun selama `AP_COBA_LAGI_MS` (2 mnt): kembali ke STA. AP dan STA tidak dinyalakan bersamaan karena STA yang terus mencari hotspot membuat kanal AP berpindah-pindah.
2. Program **tidak menunggu** WiFi. Alat langsung bisa dipakai, dan WiFi tersambung sendiri di latar belakang (juga tersambung ulang otomatis jika terputus).
3. Saat tersambung pertama kali, strip putih berkedip cepat 3 kali dan IP dicetak di Serial Monitor.
4. Selama animasi hasil, web tetap dilayani (memakai `tunggu()` sebagai pengganti `delay()`).
5. Pengaturan web disimpan di flash (EEPROM emulasi). Kolom terakhir `cekData` adalah CRC32 semua kolom sebelumnya; data dengan checksum salah diganti nilai awal. `simpanPengaturan()` memanggil `EEPROM.end()` lalu `EEPROM.begin()` supaya salinan RAM dibuang dan isi **flash** dibaca ulang, membandingkannya dengan `cfg`, dan mengembalikan `false` jika berbeda (web membalas 500). Halaman web menyimpan otomatis (`/set`, 1,2 dtk setelah perubahan terakhir) dan tidak mengisi ulang form selama ada perubahan yang belum tersimpan. Jika isi `struct Pengaturan` diubah, tambahkan kolom baru **sebelum** `cekData`, ganti `KODE_PENGATURAN`, dan tambahkan migrasi dari kode lama di `muatPengaturan()`.
   Versi kalibrasi menambah 3 kolom **di akhir** struct (`potongDerau`, `pengali`, `penghalus`) dan memakai kode `0x504D4804`. Data berkode lama `0x504D4803` tetap dibaca: batas bawah, batas atas, kecerahan, volume, dan musik idle dipertahankan, sedangkan kolom kalibrasi diisi nilai awal.
   Versi kecepatan animasi menambah 2 kolom lagi di akhir (`kecepatanIdle`, `kecepatanPukul`) dan memakai kode `0x504D4805`. Data berkode `0x504D4804` (kalibrasi tetap dipakai) dan `0x504D4803` tetap dibaca; kolom yang belum ada diisi nilai awal.
   Versi pilihan file suara menambah `fileSuara[6]` (nomor file 1–255 untuk tiap kejadian) di akhir dan memakai kode `0x504D4806`. Data berkode `0x504D4805`, `0x504D4804`, dan `0x504D4803` tetap dibaca; nomor file diisi `001`–`006`.
6. **Semua pengaturan di web.** Batas bawah (pemicu pukulan) dan batas atas (nilai penuh) memakai satuan yang sama dengan nilai sensor yang tampil, jadi angka di web bisa langsung dipakai. Tidak ada lagi potensio maupun tombol. **Kalibrasi** (potong derau, pengali, penghalus, dan tombol *Kalibrasi otomatis*) juga di web; cara memakainya ada di README (*Kalibrasi nilai sensor*). Begitu juga **kecepatan animasi** menunggu dan pukulan (README, *Kecepatan animasi LED*).
7. **Nilai sensor di web:** setiap kali web membaca `/data` (0,7 detik), ESP mengirim nilai sensor **terbesar** sejak pembacaan sebelumnya (`now`), jadi pukulan singkat tetap terlihat di angka dan grafik. Halaman menyimpan 60 titik terakhir. Nilai asli terbesar dikirim sebagai `asli`.
8. **Kalibrasi otomatis lewat web:** `POST /kalibrasi` hanya memulai (jawaban langsung). Tahap, sisa detik, dan hasilnya dibaca halaman dari `/data` (`kal`, `kalSisa`, `kalOk`, `kalPesan`). Selama animasi hasil atau saat kalibrasi sedang berjalan, jawabannya `409` (sibuk); jika HX711 tidak mengirim data, `500` beserta pesannya.
9. **Suara lewat web:** `POST /putar f=N` memutar `01/N.mp3` (1–255) untuk tes; ditolak `409` selama animasi hasil atau kalibrasi, `400` jika nomor di luar 1–255. `POST /stop` menghentikan suara dan menahan musik idle (`idleDijeda`) sampai suara berikutnya. `POST /volume v=N` langsung mengubah volume DFPlayer dan menyimpannya ke flash. `/data` mengirim `sndFile` (nomor file terakhir), `jeda`, dan `file` (6 nomor file); `/set` menerima `file0`–`file5`.
10. **Mode Aman** (Bagian 9B): `modeAman` berisi alasannya (`AMAN_NYALA_CEPAT`, `AMAN_TERPICU`, `AMAN_SENSOR`, `AMAN_MANUAL`); `loop()` memanggil `jalankanModeAman()` sebagai ganti deteksi pukulan dan musik idle. Hitungan nyala cepat disimpan di EEPROM **setelah** `struct Pengaturan` (`struct HitungNyala`, alamat `sizeof(Pengaturan)`), jadi checksum pengaturan tidak terpengaruh; `EEPROM.begin(UKURAN_EEPROM)` mencakup keduanya. Hitungan naik setiap menyala dan dinolkan setelah `NYALA_NORMAL_MS` (10 dtk). Potong derau yang dinaikkan Mode Aman hanya di RAM (`potongSementara`) sampai `simpanPengaturan()` dipanggil (tombol Simpan, volume, atau kalibrasi). Selama Mode Aman, hotspot cadangan tidak kembali ke STA. Web: `POST /aman aksi=keluar|masuk`; `/data` mengirim `aman`, `amanPesan`, `amanUkur`.
11. Halaman web tidak memakai password. Siapa pun yang tersambung ke hotspot yang sama bisa membukanya.

## Cara pakai (sama seperti asli)
- Nyalakan alat tanpa beban di load cell; titik nol sensor diambil otomatis.
- Saat menunggu, strip menampilkan animasi meteor (kecepatannya diatur di web).
- Pukul: strip menyala penuh sesaat, lalu meteran naik sesuai kekuatan pukulan dan berkedip. Jika mencapai batas atas, kedua strip berkedip lebih lama.
- **Suara:** musik idle saat menunggu → bunyi pukulan saat meteran naik → suara hasil (rendah/sedang/tinggi/penuh) saat berkedip.
- **Web:** buka IP alat di browser HP untuk melihat nilai sensor dan hasil pukulan, serta mengatur batas bawah, batas atas, kalibrasi, kecerahan, kecepatan animasi, volume, dan musik idle. Cara kalibrasi dan menentukan batas ada di README (*Kalibrasi nilai sensor*, *Mengatur batas bawah & batas atas*).
- **Kalibrasi otomatis** (tombol di web atau `k`): strip merah menyala tetap 3 detik = jangan sentuh landasan, lalu berkedip 5 detik = tekan / pukul sekuat-kuatnya. Strip putih kedip lambat 2× (berhasil, tersimpan) atau kedip sangat cepat 8× (gagal, pengaturan tidak berubah).
- **Serial Monitor (9600):** satu baris tiap 0,5 detik; `t` = nol-kan sensor, `s` = monitor hidup/mati, `k` = kalibrasi otomatis.

## Daftar perbaikan

| # | Masalah di program asli | Perbaikan |
|---|---|---|
| 1 | Tombol setting: LED penanda skala diisi tapi `strip.show()` tidak pernah dipanggil, sehingga tidak ada yang terlihat | Mode setting sekarang menampilkan posisi potensio secara langsung selama 10 detik *(tombol & potensio kemudian dihapus, lihat #19)* |
| 2 | `setup()` dipanggil ulang setelah setiap pukulan dan setiap setting (Serial, strip, dan HX711 di-`begin` ulang) | Bagian yang perlu diulang dipisah ke `resetGame()` (matikan LED, reset variabel) |
| 3 | `if (j >= PIXEL_COUNT) blinking11(...); blinking22(...);` tanpa kurung kurawal, sehingga `blinking22` selalu jalan dan kedipan normal jadi tidak rata | Diberi blok yang benar. Saat skala penuh, kedua strip berkedip bersamaan |
| 4 | Pembacaan pertama di atas 15 langsung dipakai, padahal pukulan hanya berlangsung sesaat dan bacaan pertama sering belum puncaknya (`Dold` selalu direset ke 0, jadi `max()` tidak berguna) | Setelah pukulan terdeteksi, nilai terbesar diambil selama 250 ms (`JENDELA_PUNCAK_MS`) |
| 5 | `scale.get_units()` menunggu data HX711 (hingga 100 ms) setiap loop, ditambah `delay(30)` dari meteor, sehingga tombol dan animasi lambat | Memakai `scale.is_ready()`, dan meteor tidak lagi memblok (berbasis `millis()`) |
| 6 | Rentang potensio berbeda: `setup` memakai 0–1024 → 50–500, tombol memakai 0–1028 → 0–500 (Setting bisa 0, berisiko pembagian nol di `map`) | Disatukan dalam `bacaSetting()`: 0–1023 → 50–500 dan dibatasi dengan `constrain` *(potensio kemudian dihapus, lihat #19)* |
| 7 | `int Status = 1;` di `setup()` membuat variabel lokal baru, sehingga variabel global tidak berubah | Diperbaiki menjadi `Status = 1;` |
| 8 | `colorUP`: jika hasil tepat 10 LED, tidak ada jeda sama sekali (`i < 10` dan `i > 10` sama-sama salah) | Diubah menjadi `i <= 10`. Jeda lainnya tetap sama seperti asli |
| 9 | Meteor menulis ke indeks negatif atau melebihi jumlah LED, dan hanya kebetulan tidak error | Memakai `% PIXEL_COUNT` |
| 10 | `set_scale()` dipanggil di setiap loop. Kalibrasi lewat Serial tidak menampilkan nilai | `set_scale` dipanggil saat reset dan saat nilai diubah, dan nilai barunya dicetak *(faktor kalibrasi kemudian dihapus, lihat #19)* |
| 11 | Variabel yang tidak dipakai (`containData[100]`, `mode`, `i`, `Dold`, `hi`, `ijo`, `cont`, `colors2`, `Status`, `Stop`) dan fungsi kembar (`blinking1/2/11/22`) | Dihapus atau digabung. Efek api dan pelangi tetap disimpan sebagai cadangan |
| 12 | Jika HX711 tidak menjawab (kabel lepas/salah), `scale.read_average()` di `setup()` dan `scale.tare()` menunggu **selamanya**: LED, tombol, dan web ikut mati, alat terlihat "hang" | `wait_ready_timeout()` dulu; jika gagal, tare dilewati dan muncul pesan `HX711 TIDAK TERDETEKSI` / status web `SENSOR ERROR`, alat tetap jalan |
| 13 | Pukulan hanya terdeteksi jika nilai **positif**. Jika kabel A+/A- terbalik atau tanda faktor kalibrasi salah, pukulan terbaca negatif, tidak pernah melewati ambang, dan alat terlihat tidak bereaksi | Nilai sensor memakai nilai mutlak (`bacaSensor()`), jadi arah kabel tidak berpengaruh |
| 14 | Kabel DT lepas membuat pin mengambang; bacaan rusak (0 / -1) bisa dianggap pukulan atau tidak terdeteksi sebagai error | Bacaan mentah 0 / -1 berturut-turut ditandai `SENSOR ERROR` dan tidak dianggap pukulan *(angka mentah sekarang dilihat dengan `Test_HX711`; web & Serial Monitor hanya menampilkan satu nilai sensor)* |
| 15 | Nilai sensor **selalu tampil 0**: hasil dibulatkan ke bawah (`int`), sedangkan dengan faktor -7050 tekanan biasa sering < 1 | Nilai sensor memakai desimal; ada **kalibrasi dengan beban** di web (faktor dihitung otomatis), dan selisih mentah ditampilkan agar terlihat sensor bereaksi atau tidak *(sekarang satu nilai sensor, lihat #19)* |
| 16 | Load cell lepas membuat HX711 **saturasi** (mentah mentok 8388607/-8388608); tare menyamakannya sehingga nilai selalu 0 tanpa pesan apa pun | Saturasi dan bacaan membeku dideteksi → `SENSOR ERROR` dengan penjelasan di web dan Serial Monitor |
| 17 | **Lampu tidak pernah terpicu** walau sensor bereaksi: perubahan mentah ± 900 ÷ faktor -7050 = 0,1, jauh di bawah ambang 15 | Faktor awal 10 (900 → 90), ambang awal 30. Pengaturan tersimpan di-reset sekali ke nilai awal baru (`KODE_PENGATURAN` diganti) *(sekarang `PEMBAGI_SENSOR` 10 dan batas bawah 30)* |
| 18 | Tare setelah setiap pukulan: jika landasan masih bergetar/ditekan, titik nol jadi salah | Tidak tare setelah pukulan. Deteksi berdasarkan **perubahan dari garis dasar** yang mengikuti drift saat diam; ambang otomatis minimal 4 × derau; satu pukulan baru bisa memicu lagi setelah sensor tenang *(ambang otomatis dihapus di #19)* |
| 19 | Terlalu banyak angka sensor (mentah, selisih, faktor kalibrasi, ambang efektif), dan ambang otomatis 4 × derau membuat pemicu sebenarnya bisa lebih tinggi dari angka di pengaturan, sehingga lampu sulit terpicu dan sulit diatur | **Satu nilai sensor** = \|bacaan − titik nol\| ÷ 10. Pukulan = nilai ≥ **batas bawah**, persis angka di web (tanpa ambang otomatis). Meteran dibanding **batas atas**. Potensio, tombol, mode setting, dan faktor kalibrasi dihapus; semua pengaturan di web. Pengaturan tersimpan di-reset sekali (`KODE_PENGATURAN` diganti) *(kalibrasi baru yang lebih sederhana ditambahkan di #24)* |
| 20 | Setelah pukulan, jika titik nol bergeser, alat "buta" sampai 10 detik. Beban yang ditahan lama lalu dilepas bisa terhitung pukulan | Titik nol diambil ulang jika sensor tidak tenang dalam 3 detik. Titik nol lama diingat, jadi saat beban diangkat alat mengenalinya (bukan pukulan) |
| 21 | Kabel DT lepas di tengah jalan: bacaan rusak pertama (0/-1) langsung terhitung pukulan bernilai sangat besar sebelum error terdeteksi | Bacaan 0/-1/saturasi tidak pernah dipakai untuk pukulan maupun titik nol. Saat sensor pulih, titik nol diambil ulang otomatis |
| 22 | Setelah setiap animasi hasil muncul pesan palsu `HX711 TIDAK MENGIRIM DATA` (selama animasi sensor memang tidak dibaca). Di `Test_HX711` pesan palsu yang sama muncul setelah nol-kan | Waktu data terakhir di-reset setelah animasi; batas "tidak ada data" 2 detik. `Test_HX711` memperbarui waktu data saat nol-kan dan menunggu bacaan baru sebelum menampilkan nilai |
| 23 | Musik idle yang diputar ulang mencetak `Suara: 1` setiap detik dan memenuhi Serial Monitor | Nama suara hanya dicetak jika berganti |
| 24 | **Sinyal load cell kecil** (diam 10–20, ditekan paling tinggi 32): batas bawah 30 sulit dicapai, batas atas 300 tidak pernah tercapai, dan skala nilai sensor hanya bisa diubah lewat program (`PEMBAGI_SENSOR`) | **Kalibrasi di web:** nilai sensor = (nilai asli − potong derau) × pengali, ditambah penghalus (rata-rata N bacaan terakhir). Tombol **Kalibrasi otomatis** (3 dtk diam + 5 dtk tekan, juga `k` di Serial): titik nol diambil ulang dari rata-rata saat diam; potong derau = maks(5 × simpangan baku, 1,5 × simpangan terbesar) saat diam; pengali = batas atas ÷ (tekanan terbesar − potong derau); batas bawah = 10% batas atas; penghalus = yang terkecil (1–5) dengan tekanan ≥ 1,5 × potong derau, jika tidak ada dipilih yang paling jelas dan muncul peringatan *SINYAL LEMAH*. Web & Serial menampilkan nilai asli. Selama kalibrasi pukulan tidak dideteksi. Pengaturan lama tetap dipakai (struct diperpanjang, kode lama tetap dibaca) |
| 25 | Kecepatan animasi meteor dan animasi pukulan hanya bisa diubah di program (Bagian 2), jadi harus upload ulang | **Dua slider di web** (25–400%, 100% = sama seperti sebelumnya): *Kecepatan animasi LED (menunggu)* untuk meteor, *Kecepatan animasi pukulan* untuk kilatan putih, meteran naik, dan kedip (jumlah kedip tetap). Jeda sebenarnya = jeda dasar × 100 ÷ kecepatan (`jedaAnimasi()`). Kilatan putih kini memakai `tunggu()`, jadi web tetap dilayani. Pengaturan lama tetap dipakai (struct diperpanjang, kode `0x504D4805`) |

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
| 2 | Pengaturan | **WiFi (SSID/password)**, nilai awal pengaturan web (batas bawah, batas atas, brightness, volume, musik idle, potong derau, pengali, penghalus, kecepatan animasi menunggu & pukulan), `PEMBAGI_SENSOR`, lama tahap kalibrasi otomatis, jumlah LED, tipe LED, jeda dasar animasi (pada kecepatan 100%), jumlah kedip, nomor file suara, batas persen |
| 3 | Objek & variabel global | – |
| 4 | Fungsi bantu LED (`isiStrip`, `matikanSemua`, `Wheel`), `tunggu()` (pengganti `delay()` yang tetap melayani web), `jedaAnimasi()` (jeda × 100 ÷ kecepatan) | – |
| 5 | Audio: `mulaiAudio()`, `namaSuara()`, `putarSuara()`, `audioSedangMain()`, `jagaMusikIdle()`, `suaraHasil()` | Aturan pemilihan suara hasil |
| 6 | Animasi idle (`animasiMeteor`) dan efek cadangan (`efekPelangi`, `efekPelangiWipe`, `efekApi`) | Ganti animasi idle di `loop()` |
| 7 | Pengaturan tersimpan (`muatPengaturan` termasuk membaca data versi lama, `rapikanPengaturan`, `simpanPengaturan`, `cetakPengaturan`, `terapkanPengaturan`), `resetGame()` | – |
| 8 | Sensor: `bacaSensor()` (nilai asli → `kalibrasi()` → nilai sensor, + cek kabel), penghalus (`simpanKePenghalus`, `rataTerakhir`), `nolkanSensor()`, `adaPukulan()`, `ambilNilaiPuncak()`, kalibrasi otomatis (`mulaiKalibrasi`, `jalankanKalibrasi`, `akhirTahapDiam`, `selesaiKalibrasi`) | `PEMBAGI_SENSOR` dan waktu di Bagian 2 |
| 9 | Tampilan hasil: `kilatanPutih()`, `meteranNaik()`, `kedipHasil()`, `tampilkanHasil()` | Urutan tampilan dan suara hasil |
| 10 | Serial Monitor: `tampilMonitorSerial()` (baris data tiap 0,5 detik), perintah `s` / `t` / `k` | Format baris monitor |
| 11 | WiFi & halaman web: `mulaiWifi()`, `cekWifi()`, handler `/`, `/data`, `/set`, `/tare`, `/kalibrasi`, `/reset`, `/default`, `/putar`, `/stop`, `/volume` | Tampilan halaman (`HALAMAN_WEB`) |
| 12 | `setup()` dan `loop()` | – |

`loop()` hanya berisi alur utama: layani web → cek WiFi → cek sensor → jika sedang kalibrasi, jalankan kalibrasi (pukulan tidak dideteksi); jika ada pukulan, tampilkan hasil; jika tidak, animasi idle → jaga musik idle + perintah Serial + baris monitor.
