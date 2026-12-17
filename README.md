# ProMild Hammer

Alat uji kekuatan pukulan palu berbasis **NodeMCU V3 (ESP8266, LoLin / CH340G)**.
Load cell (HX711) membaca pukulan, dua strip LED WS2812B menampilkan hasilnya sebagai meteran, dan DFPlayer Mini memutar suara dari microSD.

> **Tim operasional:** baca [Manual Operasional (PDF, 4 halaman)](docs/manual/Manual_Operasional_ProMild_Hammer.pdf).

[![Compile firmware](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml/badge.svg)](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml)

## Fitur

- **Satu nilai sensor** yang mudah dibaca: diam = 0, ditekan/dipukul = besar. Tampil langsung di web dan Serial Monitor
- **Kalibrasi nilai sensor** di web: *potong derau*, *pengali*, dan *penghalus*. Ada tombol **Kalibrasi otomatis**, jadi sensor yang sinyalnya kecil (misalnya diam 10–20, ditekan hanya 32) tetap bisa memicu lampu dan mencapai batas atas
- Pukulan terdeteksi jika nilai sensor **≥ batas bawah**, lalu **nilai puncak** diambil selama 250 ms
- Meteran LED naik sesuai kekuatan pukulan dibanding **batas atas**, lalu berkedip
- **Nilai penuh:** kedua strip berkedip lebih lama
- Animasi meteor saat menunggu pukulan
- **Kecepatan animasi** meteor dan animasi pukulan diatur di web (25–400%, 100% = normal)
- **Suara:** musik idle, bunyi pukulan, suara hasil rendah/sedang/tinggi/penuh
- **Mode Aman:** jika sensor terpicu terus, HX711 error, atau listrik dicabut-colok 3× cepat, pukulan & musik dimatikan dan web selalu bisa dibuka untuk memperbaiki pengaturan
- **Semua pengaturan lewat web (hotspot HP):** batas bawah, batas atas, kalibrasi, kecerahan, kecepatan animasi, volume, musik idle, pilihan file MP3 tiap suara, dan nama/password hotspot. Semua tersimpan di EEPROM. Tanpa potensio dan tanpa tombol

## Struktur repository

```
ProMild-Hammer/
├── firmware/ProMild_Hammer/ProMild_Hammer.ino   ← program utama (satu file)
├── firmware/Test_HX711/Test_HX711.ino           ← sketch tes sensor HX711 + load cell
├── firmware/Test_DFPlayer/Test_DFPlayer.ino     ← sketch tes DFPlayer + file suara di microSD
├── docs/
│   ├── BOM_dan_Wiring.md     ← daftar komponen, koneksi pin, cara pasang sensor, panjang kabel
│   ├── CATATAN_TEKNIS.md     ← catatan hardware, audio, daftar perbaikan, struktur program
│   ├── Pasang_Sensor_Datar.md ← wiring & cara pasang load cell pelat persegi tipis (bergambar)
│   └── manual/               ← Manual Operasional untuk tim operasional (PDF + sumber HTML)
├── hardware/laser/          ← file laser cutting landasan akrilik 5 mm + besi 1 mm (DXF/SVG, bisa dibuat ulang)
├── sd-card/01/               ← file MP3 siap salin ke microSD (001.mp3 s.d. 006.mp3)
├── sd-card/buat_suara.py     ← pembuat file suara (bisa diubah & dijalankan ulang)
├── arsip/program_asli/       ← program awal sebelum diperbaiki (referensi)
└── .github/workflows/        ← compile otomatis di GitHub Actions
```

## Mulai cepat

1. **Rakit hardware** sesuai [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md). Pakai load cell pelat persegi tipis (celah U, 4 lubang sudut)? Ikuti [`docs/Pasang_Sensor_Datar.md`](docs/Pasang_Sensor_Datar.md).
   Cara pasang load cell + HX711, koneksi kabel, dan rekomendasi panjang kabel ada di bagian 6 dan 7.
   Wajib: kabel BUSY DFPlayer ke D7, dan daya 5 V masuk ke pin **VIN** (bukan VU). Tombol dan potensio **tidak dipakai lagi**.
2. **Siapkan Arduino IDE:**
   - Board manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   - Board: **NodeMCU 1.0 (ESP-12E Module)**, Upload Speed 115200 (turunkan jika upload gagal)
   - Driver USB: **CH340** (NodeMCU V3 LoLin) — pasang dulu jika port COM tidak muncul
   - Library: **HX711** (bogde), **Adafruit NeoPixel**, **DFRobotDFPlayerMini**
3. **Isi nama & password hotspot HP** di Bagian 2 program (`WIFI_SSID`, `WIFI_PASSWORD`; nanti bisa diganti lewat web), lalu **upload** `firmware/ProMild_Hammer/ProMild_Hammer.ino`.
4. **Isi microSD:** format FAT32, lalu salin folder [`sd-card/01`](sd-card/01) (berisi `001.mp3` s.d. `006.mp3`) ke root microSD. Penjelasan tiap suara ada di [`sd-card/01/README.md`](sd-card/01/README.md).
5. **Buka web alat** di browser HP, lalu tekan **Kalibrasi otomatis** (lihat [Kalibrasi nilai sensor](#kalibrasi-nilai-sensor)). Jika perlu, atur lagi batas bawah & batas atas (lihat [Mengatur batas bawah & batas atas](#mengatur-batas-bawah--batas-atas)).

## Kalibrasi nilai sensor

Jika sinyal load cell kecil, lampu sulit terpicu. Contoh: saat diam nilai 10–20, ditekan paling tinggi hanya 32, sehingga batas bawah 30 sulit dicapai dan batas atas 300 tidak pernah tercapai.
Kalibrasi mengubah **nilai asli** dari load cell menjadi **nilai sensor** yang dipakai alat:

```
nilai asli   = |bacaan HX711 − titik nol| ÷ 10          ← angka sebelum kalibrasi
nilai sensor = (nilai asli − potong derau) × pengali     ← minimal 0
```

| Pengaturan | Fungsi | Awal |
|---|---|---|
| **Potong derau** | Nilai asli sampai angka ini dianggap 0, jadi saat diam nilai sensor = 0 dan lampu tidak terpicu sendiri | 0 |
| **Pengali** | Memperbesar nilai sensor, sehingga tekanan kecil pun bisa mencapai batas bawah dan batas atas | 1 |
| **Penghalus** | Rata-rata beberapa bacaan terakhir (1 = mati). Nilai saat diam jadi lebih tenang, tetapi pukulan yang sangat singkat terbaca sedikit lebih kecil | 1 |

Web menampilkan keduanya: **Nilai sensor** (angka besar) dan **nilai asli** (di bawahnya). Dengan nilai awal (potong derau 0, pengali 1), nilai sensor = nilai asli, sama seperti sebelum ada kalibrasi.
Pengaturan yang sudah tersimpan tetap dipakai setelah upload versi baru. Pengaturan yang belum ada di versi sebelumnya (kalibrasi, kecepatan animasi) diisi nilai awal.

### Kalibrasi otomatis (disarankan)

1. Buka web alat, tekan **Kalibrasi otomatis** (atau ketik `k` di Serial Monitor).
2. **Strip merah menyala tetap (3 detik): jangan sentuh landasan.** Alat mengambil titik nol baru dan mengukur derau saat diam.
3. **Strip merah berkedip (5 detik): tekan / pukul sekuat-kuatnya**, dengan cara yang sama seperti saat alat dipakai (jika alat untuk palu, pukul dengan palu).
   Strip makin pendek = sisa waktu. Web juga menampilkan tahap dan hitungan mundurnya.
4. Hasil langsung **tersimpan** dan tampil di web:
   - **Strip putih kedip lambat 2× = berhasil.** Potong derau, pengali, penghalus, dan batas bawah (10% batas atas) sudah terisi. Pukulan sekuat saat kalibrasi = semua LED menyala.
   - **Kedip sangat cepat 8× = gagal**: tekanan tidak lebih besar dari derau. Pengaturan lama tidak berubah. Ulangi dan tekan lebih kuat; jika tetap gagal, cek pemasangan load cell (lihat di bawah).
   - Ada tulisan **SINYAL LEMAH**: berhasil, tetapi tekanan hanya sedikit di atas derau. Lampu bisa sulit terpicu atau terpicu sendiri, jadi sebaiknya cek pemasangan load cell.

Lampu masih terpicu sendiri setelah kalibrasi → naikkan **Batas bawah** sedikit. Pukulan biasa terasa terlalu kecil → turunkan **Batas atas** atau naikkan **Pengali**.

### Atur sendiri (manual)

1. Lihat **nilai asli** saat landasan diam. Contoh: naik-turun **10–20**.
2. Isi **Potong derau** sedikit di atas angka tertinggi itu, contoh **22**. Nilai sensor saat diam menjadi 0.
3. Tekan / pukul sekuat-kuatnya dan catat nilai asli tertinggi. Contoh: **32**.
4. **Pengali = batas atas ÷ (nilai asli tertinggi − potong derau)**. Contoh: 300 ÷ (32 − 22) = **30**.
5. **Batas bawah** misalnya 10% batas atas: **30**. Artinya nilai asli 23 (sedikit di atas derau) sudah memicu lampu.
6. Tekan **Simpan**, lalu coba pukul. Lampu terpicu sendiri → naikkan potong derau atau batas bawah. Sulit terpicu → turunkan batas bawah atau naikkan pengali.

Jika nilai saat diam tetap melompat-lompat, isi **Penghalus** 2–4 lalu ulangi langkah di atas (atau pakai kalibrasi otomatis, yang memilih penghalus sendiri).

### Sinyal terlalu kecil? Cek pemasangan load cell

Kalibrasi hanya memperbesar angka. **Derau ikut membesar**, jadi sinyal yang terlalu kecil tetap sulit dibedakan dari derau. Load cell yang terpasang benar biasanya memberi **nilai asli ratusan atau lebih** saat landasan ditekan tangan. Jika nilai asli hanya naik sedikit (misalnya dari 10–20 menjadi 32):
- Pastikan satu ujung load cell dibaut ke rangka, ujung lain ke landasan, dan **tengah batang bebas melentur** (tidak menempel ke apa pun).
- Pastikan **gaya pukulan lewat load cell**: landasan tidak boleh ditopang benda lain.
- Pastikan panah di badan load cell **searah gaya pukulan**.
- Tes cepat: pegang load cell, lalu tekan ujung bebasnya dengan tangan. Nilai asli harus melonjak ratusan atau lebih. Jika tetap kecil, cek kabel E+/E-/A+/A- atau load cell rusak.

Detail pemasangan ada di bagian 6 [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md); untuk load cell pelat persegi tipis lihat [`docs/Pasang_Sensor_Datar.md`](docs/Pasang_Sensor_Datar.md).

## Mengatur batas bawah & batas atas

Nilai sensor, batas bawah, dan batas atas memakai **angka yang sama**, jadi angka yang terlihat di web bisa langsung dipakai:

1. Buka web alat. Saat landasan **diam**, lihat **Nilai sensor**. Setelah kalibrasi angkanya 0; tanpa kalibrasi misalnya naik-turun 0–15.
2. Isi **Batas bawah** sedikit di atas angka itu (contoh **30**).
   - Lampu tidak terpicu saat dipukul → **turunkan** batas bawah.
   - Lampu terpicu sendiri tanpa dipukul → **naikkan** batas bawah.
3. Pukul sekuat-kuatnya, lihat **Pukulan terakhir**. Isi **Batas atas** dengan angka itu, supaya pukulan terkuat menyalakan semua LED.
4. Tekan **Simpan**. Pengaturan tersimpan di flash dan tetap ada setelah alat dimatikan.

Nilai awal: batas bawah **30**, batas atas **300**. Jika nilai asli saat diam terus naik, tekan **Nol-kan sensor** (landasan harus diam).
Kalibrasi otomatis mengisi batas bawah sendiri (10% batas atas). Batas atas tidak diubah; yang disesuaikan adalah pengali.

### Cara alat mendeteksi pukulan

1. **Nilai asli = |bacaan HX711 − titik nol| ÷ 10**, lalu **nilai sensor = (nilai asli − potong derau) × pengali** (lihat [Kalibrasi nilai sensor](#kalibrasi-nilai-sensor)). Titik nol diambil saat alat menyala (atau tombol *Nol-kan sensor*), lalu mengikuti drift pelan-pelan saat landasan diam. Nilai selalu positif, jadi arah kabel A+/A- tidak berpengaruh.
2. Nilai sensor **≥ batas bawah** → pukulan. Nilai tertinggi selama 250 ms diambil sebagai hasil (ditambah 100 ms untuk setiap angka penghalus di atas 1, karena nilai yang dirata-rata naik lebih lambat).
3. Jumlah LED = hasil ÷ batas atas × 26. Hasil ≥ batas atas → nilai penuh.
4. Pukulan berikutnya bisa memicu setelah nilai sensor turun di bawah setengah batas bawah. Jika tidak turun dalam 3 detik (ada beban tertahan atau titik nol bergeser), titik nol diambil ulang otomatis. Saat beban itu diangkat, alat mengenalinya sebagai beban diangkat, bukan pukulan.
5. Bacaan rusak (kabel lepas) tidak pernah dihitung sebagai pukulan; yang muncul adalah `SENSOR ERROR` beserta penjelasannya.

Selama animasi hasil berjalan, pukulan baru belum dibaca (sama seperti program asli).

## Kecepatan animasi LED

Di web, bagian **Lampu**, ada dua slider. Rentangnya 25–400%; 100% = kecepatan bawaan, 200% = dua kali lebih cepat, 50% = dua kali lebih lambat. Tekan **Simpan**, dan perubahan langsung terlihat.

| Slider | Yang diatur |
|---|---|
| **Kecepatan animasi LED (menunggu)** | Animasi meteor saat menunggu pukulan. Pada 100% meteor maju 1 LED setiap 30 ms (satu putaran ± 0,8 detik) |
| **Kecepatan animasi pukulan** | Kilatan putih, meteran naik, dan kedip hasil. Jumlah kedip tetap; yang berubah hanya jedanya |

Lama animasi pukulan sampai alat siap dipukul lagi:

| Kecepatan | Hasil setengah batas atas | Nilai penuh |
|---|---|---|
| 25% | ± 11 detik | ± 47 detik |
| 50% | ± 5,5 detik | ± 23 detik |
| **100% (bawaan)** | **± 2,7 detik** | **± 12 detik** |
| 200% | ± 1,4 detik | ± 6 detik |
| 400% | ± 0,7 detik | ± 3 detik |

Selama animasi pukulan, pukulan baru belum dibaca. Jadi makin cepat animasinya, makin cepat pula alat siap untuk pukulan berikutnya.
File suara tidak ikut dipercepat atau diperlambat. Suara hasil tetap diputar saat meteran sampai di puncak. Pada kecepatan tinggi, bunyi pukulan bisa terpotong lebih awal. Pada kecepatan rendah, bisa ada jeda sunyi sebelum suara hasil.

## Suara: volume & file MP3

Di web ada kartu **Suara**:

| Bagian | Fungsi |
|---|---|
| **Sedang diputar** | File yang sedang berbunyi, mis. `01/001.mp3 (Musik idle)` |
| **Volume** (0–30) | Langsung terdengar dan **langsung tersimpan** begitu slider dilepas, tanpa tombol Simpan |
| **Musik idle** | Hidup/mati musik saat menunggu pukulan (tersimpan otomatis) |
| **File MP3 untuk tiap kejadian** | Nomor file di folder `01` untuk musik idle, bunyi pukulan, hasil rendah/sedang/tinggi, dan nilai penuh. Tombol ▶ di tiap baris memutar file itu. Tekan **Simpan** untuk memakainya |
| **Tes file lain** | Putar nomor file mana saja (1–255) tanpa mengubah pengaturan |
| **■ Stop** | Hentikan suara. Musik idle ikut diam sampai ada pukulan atau tes berikutnya |

Menambah lagu sendiri:
1. Matikan alat, cabut microSD, lalu colok ke komputer.
2. Salin MP3 ke folder `01`, beri nama 3 angka yang belum dipakai, mis. `007.mp3`, `008.mp3`. Nama boleh lebih panjang asalkan diawali 3 angka, mis. `007 lagu baru.mp3`.
3. Pasang lagi microSD, nyalakan alat, buka web.
4. Tekan ▶ di **Tes file lain** dengan nomor 7 untuk mendengarnya. Kalau cocok, isi `7` di baris kejadian yang diinginkan, lalu **Simpan**.

File MP3 **tidak bisa dikirim lewat web**: microSD terpasang di DFPlayer, dan NodeMCU tidak punya jalur untuk menulis ke kartu itu. Jadi file tetap disalin lewat komputer.

Tes putar ditolak (`Alat sedang sibuk`) selama animasi pukulan atau kalibrasi. Tombol **Default** mengembalikan nomor file ke `001`–`006`. Pengaturan lama (batas, kalibrasi, kecepatan, volume) tetap terpakai setelah upload versi ini.

## Tes sensor HX711 + load cell

Sebelum memakai program utama, sensor bisa dites sendiri dengan [`firmware/Test_HX711/Test_HX711.ino`](firmware/Test_HX711/Test_HX711.ino) (hanya butuh library HX711, wiring sama: DT→D1, SCK→D2).

Buka Serial Monitor **9600** (line ending *Newline*). Setiap 0,2 detik:

```
Nilai: 9 | Puncak: 95 | Mentah: -6081 | Selisih: 92
```

**Nilai** sama persis dengan *nilai asli* di web program utama (penghalus 1). Tanpa kalibrasi (potong derau 0, pengali 1) angkanya juga sama dengan *Nilai sensor*, jadi angka dari tes ini bisa langsung dipakai untuk kalibrasi manual atau untuk batas bawah dan batas atas.

| Perintah | Fungsi |
|---|---|
| `t` | nol-kan ulang (landasan diam tanpa beban) |
| `p` | reset puncak |
| `j` | jeda / lanjutkan tampilan |

**Nilai kecil atau tidak berubah saat ditekan?** Lihat kolom *Selisih*:
- Selisih berubah ribuan atau lebih (Nilai ratusan atau lebih) → sensor sehat.
- Selisih hanya berubah sedikit (Nilai hanya puluhan) atau hampir tidak berubah → load cell terpasang salah atau gaya tekan tidak lewat load cell (lihat bagian 6 di [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md)). Kalibrasi bisa memperbesar angkanya, tetapi derau ikut membesar.
- Muncul `SATURASI` / `MENTAH MEMBEKU` / `MENTAH MACET` → kabel load cell atau DT bermasalah.

Jika muncul **"HX711 TIDAK TERDETEKSI"**, cek kabel DT, SCK, VCC, dan GND, lalu ketik `t` untuk nol-kan ulang.

## Tes DFPlayer + microSD

Untuk mengecek suara tanpa program utama, pakai [`firmware/Test_DFPlayer/Test_DFPlayer.ino`](firmware/Test_DFPlayer/Test_DFPlayer.ino). Sketch ini **tidak butuh library apa pun**: perintah dikirim langsung ke DFPlayer. Wiring-nya sama dengan program utama (D5 → RX, D6 ← TX, D7 ← BUSY).

Upload, lalu buka Serial Monitor **9600** (line ending *Newline*). Sketch langsung menjalankan 5 langkah tes, masing-masing ditandai `[ OK  ]` atau `[GAGAL]`:

| Langkah | Yang dicek |
|---|---|
| 1 | Kabel BUSY (D7) normal saat diam |
| 2 | DFPlayer membalas, dan microSD terdeteksi saat menyala |
| 3 | Sumber suara microSD dipilih, volume diatur |
| 4 | Jumlah file di microSD dan di folder `01` (harus 6) |
| 5 | `01/001.mp3` diputar 4 detik dan benar berbunyi. Kalau gagal, file pertama di kartu dicoba tanpa folder |

Setelah itu muncul **RINGKASAN**. Kalau semuanya lolos tertulis `SEMUA OK`. Kalau ada yang gagal, muncul bagian `YANG HARUS DICEK` berisi langkah perbaikan sesuai masalahnya, contohnya:

```
 RINGKASAN
  Kabel BUSY normal      : ya
  DFPlayer membalas      : ya
  microSD terbaca        : ya
  File di folder 01      : 6
  01/001.mp3 berbunyi    : ya

  SEMUA OK. Pakai menu 'a' untuk mendengar 001-006.
```

Pesan dari DFPlayer selalu diterjemahkan, misalnya `DFPlayer ERROR 6: FILE TIDAK DITEMUKAN (cek nama folder 01 / file 00x.mp3)`.

| Perintah | Fungsi |
|---|---|
| `1`–`6` | Putar `01/001.mp3` – `01/006.mp3` |
| `a` | Putar 001 s.d. 006 berurutan dan ukur lama bunyinya (ketik apa saja untuk melewati satu file) |
| `n` | Putar file pertama di kartu, tanpa folder (untuk cek kartu kalau folder `01` bermasalah) |
| `+` / `-` | Volume naik / turun |
| `s` | Stop |
| `t` | Ulangi tes 5 langkah |
| `d` | Tampilkan/sembunyikan byte data yang dikirim dan diterima |

Arti hasil yang paling sering muncul:
- **Tidak ada balasan dari DFPlayer:** kabel D5/D6 tertukar atau lepas, atau DFPlayer belum dapat daya 5 V. Ada modul tiruan yang memang tidak membalas: kalau langkah 5 tetap berbunyi, program utama tetap bisa dipakai.
- **microSD tidak terbaca:** format FAT32, pakai kartu maksimal 32 GB dengan satu partisi, dan pastikan kartu masuk sampai berbunyi klik.
- **File tidak ditemukan / folder 01 berisi 0 file:** kartu terbaca, tapi folder `01` tidak ada di root kartu atau nama file salah. Salin ulang folder `sd-card/01`.
- **Kartu terbaca tapi tidak berbunyi:** kalau speaker sebenarnya bunyi, kabel BUSY (D7) bermasalah. Kalau speaker diam, cek sambungan SPK_1 dan SPK_2.
- **Urutan suara salah:** salin file ke microSD satu per satu, mulai dari `001.mp3`.

## Serial Monitor

Buka Serial Monitor **9600**. Setiap 0,5 detik tercetak satu baris:

```
[Sensor 0 | asli 14] [Batas bawah 30 | Batas atas 300] [siap] [Suara 1 Musik idle | bunyi]
```

| Bagian | Arti |
|---|---|
| Sensor | **Nilai sensor** (sesudah kalibrasi): yang terbesar sejak baris sebelumnya, jadi pukulan singkat tetap terlihat |
| asli | **Nilai asli** (sebelum kalibrasi): yang terbesar sejak baris sebelumnya |
| Batas bawah / Batas atas | Pengaturan dari web |
| Status | `siap`, `memukul` (animasi hasil), `tunggu tenang` (setelah pukulan), `kalibrasi: jangan sentuh` / `kalibrasi: TEKAN`, `MODE AMAN`, atau `SENSOR ERROR` diikuti penjelasannya |
| Suara | Nomor + nama file terakhir yang diputar, dan apakah masih berbunyi |

Saat ada pukulan tercetak, misalnya, `PUKULAN! nilai sensor 54 >= batas bawah 30` lalu `Hasil: 100 -> 8 LED (33% batas atas)`.

Perintah (ketik lalu Enter): `s` = monitor hidup/mati, `t` = nol-kan sensor, `k` = kalibrasi otomatis, `a` = masuk/keluar Mode Aman.
Saat alat menyala dan setiap kali pengaturan disimpan, isi pengaturan dicetak, misalnya:
`Pengaturan disimpan: batas bawah 30 | batas atas 300 | potong derau 12.00 | pengali 17.647 | penghalus 2`.
Jeda baris diatur di `JEDA_MONITOR_MS` (Bagian 2).

## Web lewat hotspot HP

![Tampilan web](docs/tampilan_web.png)

1. Di **Bagian 2** program, isi nama dan password hotspot HP (nilai awal; nanti bisa diganti lewat web, lihat [Ganti hotspot lewat web](#ganti-hotspot-lewat-web)):
   ```cpp
   const char* WIFI_SSID     = "HotspotHP";
   const char* WIFI_PASSWORD = "12345678";
   ```
2. Upload program, lalu nyalakan hotspot HP. **Pakai band 2,4 GHz** (ESP8266 tidak bisa 5 GHz).
3. Saat tersambung, **strip putih berkedip cepat 3 kali**.
4. Cari IP alat:
   - di setelan hotspot HP → *perangkat tersambung* (nama `promild`), atau
   - di Serial Monitor 9600: `WiFi tersambung. Buka di browser HP: http://192.168.x.x`
5. Buka alamat itu di browser HP (HP yang sama yang menyalakan hotspot).
   `http://promild.local` juga bisa dicoba, tetapi tidak semua HP Android mendukungnya.

Isi halaman (diperbarui otomatis setiap 0,7 detik):
- **Pukulan terakhir:** nilai pukulan dan bar persen terhadap batas atas.
- **Nilai sensor:** satu angka langsung (merah jika ≥ batas bawah, artinya memicu pukulan), **nilai asli** (sebelum kalibrasi), dan **grafik** ± 40 detik terakhir dengan garis batas bawah (biru) dan batas atas (merah). Jika sensor bermasalah, muncul `SENSOR ERROR` beserta penjelasannya.
- **Rekor, jumlah pukulan, status, suara yang diputar**, dan 10 pukulan terakhir.
- **Pengaturan:** batas bawah, batas atas, **kalibrasi** (tombol *Kalibrasi otomatis*, potong derau, pengali, penghalus), kecerahan LED, **kecepatan animasi** (menunggu dan pukulan, lihat [Kecepatan animasi LED](#kecepatan-animasi-led)). Perubahan **tersimpan otomatis** di flash dan tetap ada setelah alat dimatikan (lihat di bawah).
- **Suara:** volume, musik idle, nomor file MP3 untuk tiap kejadian dengan tombol ▶ untuk mendengar, tes file lain, dan Stop. Lihat [Suara: volume & file MP3](#suara-volume--file-mp3).
- **WiFi:** status sambungan, nama & password hotspot HP. Lihat [Ganti hotspot lewat web](#ganti-hotspot-lewat-web).
- Tombol **Nol-kan sensor**, **Hapus rekor**, dan **Default** (kembali ke nilai awal Bagian 2, kecuali WiFi).

#### Apa saja yang tersimpan di EEPROM
Semua pengaturan dari web disimpan di EEPROM (flash) dan dimuat lagi setiap alat menyala.
**Simpan otomatis:** setiap pengaturan yang diubah langsung disimpan ±1 detik setelah berhenti mengubah, tanpa perlu menekan **Simpan**. Di bawah tombol Simpan tertulis **● Ada perubahan, menyimpan…** lalu **✓ Semua pengaturan tersimpan di EEPROM**. Tunggu tanda ✓ sebelum mencabut listrik. Selama ada perubahan yang belum tersimpan, form tidak ditimpa nilai dari alat. Tombol **Simpan** tetap ada untuk menyimpan seketika.

| Tersimpan | Kapan disimpan |
|---|---|
| Batas bawah, batas atas, kecerahan LED, kecepatan animasi (menunggu & pukulan) | otomatis saat diubah (atau tombol **Simpan**) |
| Kalibrasi: potong derau, pengali, penghalus | otomatis saat diubah, atau saat **Kalibrasi otomatis** berhasil |
| Volume | langsung saat slider dilepas |
| Musik idle hidup/mati, nomor file MP3 tiap kejadian | otomatis saat diubah (atau tombol **Simpan**) |
| Nama & password hotspot HP | tombol **Simpan WiFi** (kartu WiFi) |
| Semua di atas **kecuali WiFi** kembali ke nilai awal | tombol **Default** |

- Setelah menyimpan, data **dibaca ulang langsung dari flash** dan dibandingkan. Kalau flash gagal ditulis, muncul pesan merah *✗ … GAGAL disimpan ke EEPROM*: pengaturan tetap dipakai, tapi hilang saat alat dimatikan. Kalau alat terputus dari HP, muncul *✗ Gagal menyimpan (alat tidak terhubung)*; tekan **Simpan** lagi setelah tersambung.
- **Pengaturan hilang setiap upload program?** Di Arduino IDE, menu **Tools → Erase Flash** harus **Only Sketch**. Pilihan *All Flash Contents* menghapus EEPROM setiap upload.
- Data diberi **checksum**. Kalau isinya rusak (misalnya listrik putus tepat saat menyimpan), alat memakai nilai awal dan menulis Serial Monitor `Pengaturan RUSAK (checksum salah)`.
- Saat menyala, Serial Monitor menulis `Pengaturan dimuat dari EEPROM (checksum OK)` lalu daftar nilainya.
- **Tidak** disimpan, dan memang sengaja: titik nol sensor (diambil ulang tiap menyala karena berubah dengan suhu dan beban), serta rekor dan riwayat pukulan.

### Ganti hotspot lewat web

![Kartu WiFi](docs/kartu_wifi.png)

Nama & password di Bagian 2 (`WIFI_SSID`, `WIFI_PASSWORD`) hanya nilai **awal**. Setelah diganti lewat web, yang dipakai adalah yang tersimpan di EEPROM.

1. Buka web alat, gulir ke kartu **WiFi**.
2. Isi **Nama hotspot HP** (huruf besar/kecil harus sama) dan **Password**.
   - Password dikosongkan = password lama tetap dipakai.
   - Centang **Hotspot tanpa password** untuk hotspot terbuka.
3. Tekan **Simpan WiFi**, lalu **OK**. Alat langsung menyambung ke hotspot baru, jadi halaman bisa terputus.
4. Sambungkan HP ke hotspot baru, lalu buka lagi web alat (IP di daftar *perangkat tersambung* atau Serial Monitor). Strip putih berkedip **cepat 3×** saat tersambung.

**Kalau nama/password salah atau hotspot mati** lebih dari 30 detik, alat menyalakan **hotspot cadangan** sendiri dan strip putih **menyala panjang 1×**:

| | |
|---|---|
| Nama hotspot | `ProMild-Hammer` |
| Password | `promild123` |
| Alamat web | `http://192.168.4.1` |

Sambungkan HP ke hotspot itu, buka `http://192.168.4.1`, lalu perbaiki nama/password di kartu WiFi. Selama ada HP yang tersambung ke hotspot cadangan, hotspot itu tetap menyala. Tanpa HP tersambung, setiap 2 menit alat mencoba lagi hotspot HP. Nama/password hotspot cadangan dan lamanya menunggu bisa diubah di Bagian 2 (`AP_NAMA`, `AP_PASSWORD`, `WIFI_TUNGGU_MS`, `AP_COBA_LAGI_MS`).

Alat tetap jalan normal walau hotspot mati atau belum tersambung. Tanpa WiFi sama sekali: ubah `PAKAI_WIFI` menjadi `0`; pengaturan lalu hanya bisa diubah lewat nilai awal di Bagian 2 (ganti juga `KODE_PENGATURAN` agar nilai lama di flash diabaikan). Kalibrasi otomatis tetap bisa lewat `k` di Serial Monitor.

## Mode Aman (darurat)

Kalau alat kacau saat dinyalakan, misalnya lampu terpicu terus padahal tidak dipukul, alat masuk **Mode Aman** supaya tetap bisa diatur lewat web.

![Banner Mode Aman di web](docs/mode_aman.png)

**Kapan masuk Mode Aman**

| Penyebab | Kapan |
|---|---|
| **Cabut-colok listrik 3× cepat** (cara manual) | Nyalakan alat, matikan sebelum 10 detik, ulangi sampai nyala ke-3. Tombol RST di NodeMCU juga bisa dipakai. Cara ini selalu bisa dipakai, walaupun sensor atau WiFi kacau |
| **Sensor terpicu terus** | 3× berturut-turut sensor tidak kembali tenang setelah "pukulan", atau 6× berturut-turut "pukulan" muncul kurang dari 0,8 detik setelah sensor siap (terlalu cepat untuk palu sungguhan) |
| **HX711 error** | Sensor error lebih dari 10 detik (±12 detik setelah kabel lepas). Keluar sendiri setelah sensor normal 5 detik |
| **Manual** | Ketik `a` di Serial Monitor |

**Saat Mode Aman**
- **Pukulan dan musik dimatikan.** Nilai sensor tetap tampil di web.
- **Strip merah** menampilkan nilai sensor, dengan 1 LED berkedip di posisi batas bawah. **Strip putih** berkedip pelan (1 detik nyala, 1 detik mati).
- **Hotspot cadangan** `ProMild-Hammer` (password `promild123`) langsung menyala kalau alat belum tersambung ke hotspot HP, dan tetap menyala selama Mode Aman. Buka **http://192.168.4.1**.
- **Derau diukur 3 detik** (kecuali karena HX711 error). Kalau derau lebih besar dari *potong derau*, potong derau dinaikkan **sementara** (1,5× derau) supaya lampu berhenti terpicu sendiri. Angka ini **belum disimpan**: tekan **Simpan** kalau mau dipakai terus, atau jalankan **Kalibrasi otomatis**.
- Web menampilkan banner merah **MODE AMAN** beserta alasannya, dengan tombol *Kalibrasi otomatis*, *Nol-kan sensor*, *Default*, dan *Keluar mode aman*.

**Cara keluar**
- Tekan **Keluar mode aman** di web, atau ketik `a` di Serial Monitor.
- **Kalibrasi otomatis yang berhasil** juga mengakhiri Mode Aman.
- Mode Aman karena HX711 error berakhir sendiri setelah sensor normal kembali.
- Mode Aman tidak tersimpan: nyalakan ulang alat secara normal (lebih dari 10 detik), alat kembali normal.

Angka-angkanya (`NYALA_CEPAT_AMAN`, `AMAN_TIDAK_TENANG`, `AMAN_PICU_CEPAT`, `PICU_CEPAT_MS`, `AMAN_SENSOR_ERROR_MS`) ada di Bagian 2 program.

## Pemakaian pin

| Pin | Fungsi | | Pin | Fungsi |
|---|---|---|---|---|
| D0 | (kosong) | | D5 | DFPlayer RX |
| D1 | HX711 DOUT | | D6 | DFPlayer TX |
| D2 | HX711 SCK | | D7 | DFPlayer BUSY |
| D3 | Data strip LED kedua | | D8 | Data strip LED utama |
| A0 | (kosong) | | D4 | (kosong, LED bawaan) |
| VIN | Input 5 V dari PSU | | G | GND bersama |

## Pengaturan

Pengaturan sehari-hari (batas bawah, batas atas, kalibrasi, kecerahan, kecepatan animasi, volume, musik idle, file MP3 tiap suara) diubah **lewat web**. Angka lain ada di **Bagian 2** program, di antaranya:
- `WIFI_SSID`, `WIFI_PASSWORD`, `PAKAI_WIFI` (`0` = tanpa web),
- nilai awal pengaturan web (dipakai saat pertama kali menyala atau setelah *Default*),
- `PEMBAGI_SENSOR`: satuan nilai asli (bawaan 10, artinya perubahan bacaan 900 → nilai 90),
- lama tahap kalibrasi otomatis (`KALIBRASI_DIAM_MS`, `KALIBRASI_TEKAN_MS`) dan penghalus terbesar (`MAKS_PENGHALUS`, `MAKS_PENGHALUS_OTOMATIS`),
- jumlah dan tipe LED, jeda dasar animasi pada kecepatan 100% (`KECEPATAN_METEOR_MS`, `KECEPATAN_WIPE_MS`, `JEDA_KEDIP_MS`), batas slider kecepatan (`KECEPATAN_MIN`, `KECEPATAN_MAKS`), jumlah kedip,
- nomor file suara, batas persen hasil, `PAKAI_AUDIO` (`0` = tanpa DFPlayer).
