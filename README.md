# ProMild Hammer

Alat uji kekuatan pukulan palu berbasis **NodeMCU V3 (ESP8266, LoLin / CH340G)**.
Load cell (HX711) membaca pukulan, dua strip LED WS2812B menampilkan hasilnya sebagai meteran, dan DFPlayer Mini memutar suara dari microSD.

[![Compile firmware](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml/badge.svg)](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml)

## Fitur

- **Satu nilai sensor** yang mudah dibaca: diam ≈ 0, ditekan/dipukul = besar. Tampil langsung di web dan Serial Monitor
- Pukulan terdeteksi jika nilai sensor **≥ batas bawah**, lalu **nilai puncak** diambil selama 250 ms
- Meteran LED naik sesuai kekuatan pukulan dibanding **batas atas**, lalu berkedip
- **Nilai penuh:** kedua strip berkedip lebih lama
- Animasi meteor saat menunggu pukulan
- **Suara:** musik idle, bunyi pukulan, suara hasil rendah/sedang/tinggi/penuh
- **Semua pengaturan lewat web (hotspot HP):** batas bawah, batas atas, kecerahan, volume, musik idle. Tanpa potensio dan tanpa tombol

## Struktur repository

```
ProMild-Hammer/
├── firmware/ProMild_Hammer/ProMild_Hammer.ino   ← program utama (satu file)
├── firmware/Test_HX711/Test_HX711.ino           ← sketch tes sensor HX711 + load cell
├── docs/
│   ├── BOM_dan_Wiring.md     ← daftar komponen, koneksi pin, cara pasang sensor, panjang kabel
│   └── CATATAN_TEKNIS.md     ← catatan hardware, audio, daftar perbaikan, struktur program
├── sd-card/01/README.md      ← daftar file MP3 untuk microSD
├── arsip/program_asli/       ← program awal sebelum diperbaiki (referensi)
└── .github/workflows/        ← compile otomatis di GitHub Actions
```

## Mulai cepat

1. **Rakit hardware** sesuai [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md).
   Cara pasang load cell + HX711, koneksi kabel, dan rekomendasi panjang kabel ada di bagian 6 dan 7.
   Wajib: kabel BUSY DFPlayer ke D7, dan daya 5 V masuk ke pin **VIN** (bukan VU). Tombol dan potensio **tidak dipakai lagi**.
2. **Siapkan Arduino IDE:**
   - Board manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   - Board: **NodeMCU 1.0 (ESP-12E Module)**, Upload Speed 115200 (turunkan jika upload gagal)
   - Driver USB: **CH340** (NodeMCU V3 LoLin) — pasang dulu jika port COM tidak muncul
   - Library: **HX711** (bogde), **Adafruit NeoPixel**, **DFRobotDFPlayerMini**
3. **Isi nama & password hotspot HP** di Bagian 2 program (`WIFI_SSID`, `WIFI_PASSWORD`), lalu **upload** `firmware/ProMild_Hammer/ProMild_Hammer.ino`.
4. **Isi microSD** sesuai [`sd-card/01/README.md`](sd-card/01/README.md).
5. **Buka web alat** di browser HP, lalu **atur batas bawah & batas atas** (lihat [Mengatur batas bawah & batas atas](#mengatur-batas-bawah--batas-atas)).

## Mengatur batas bawah & batas atas

Nilai sensor, batas bawah, dan batas atas memakai **angka yang sama**, jadi angka yang terlihat di web bisa langsung dipakai:

1. Buka web alat. Saat landasan **diam**, lihat **Nilai sensor** (contoh: naik-turun 0–15).
2. Isi **Batas bawah** sedikit di atas angka itu (contoh **30**).
   - Lampu tidak terpicu saat dipukul → **turunkan** batas bawah.
   - Lampu terpicu sendiri tanpa dipukul → **naikkan** batas bawah.
3. Pukul sekuat-kuatnya, lihat **Pukulan terakhir**. Isi **Batas atas** dengan angka itu, supaya pukulan terkuat menyalakan semua LED.
4. Tekan **Simpan**. Pengaturan tersimpan di flash dan tetap ada setelah alat dimatikan.

Nilai awal: batas bawah **30**, batas atas **300**. Jika nilai sensor saat diam tidak mendekati 0, tekan **Nol-kan sensor** (landasan harus diam).

### Cara alat mendeteksi pukulan

1. **Nilai sensor = |bacaan HX711 − titik nol| ÷ 10.** Titik nol diambil saat alat menyala (atau tombol *Nol-kan sensor*), lalu mengikuti drift pelan-pelan saat landasan diam. Nilai selalu positif, jadi arah kabel A+/A- tidak berpengaruh.
2. Nilai sensor **≥ batas bawah** → pukulan. Nilai tertinggi selama 250 ms diambil sebagai hasil.
3. Jumlah LED = hasil ÷ batas atas × 26. Hasil ≥ batas atas → nilai penuh.
4. Pukulan berikutnya bisa memicu setelah nilai sensor turun di bawah setengah batas bawah. Jika tidak turun dalam 3 detik (ada beban tertahan atau titik nol bergeser), titik nol diambil ulang otomatis. Saat beban itu diangkat, alat mengenalinya sebagai beban diangkat, bukan pukulan.
5. Bacaan rusak (kabel lepas) tidak pernah dihitung sebagai pukulan; yang muncul adalah `SENSOR ERROR` beserta penjelasannya.

Selama animasi hasil berjalan, pukulan baru belum dibaca (sama seperti program asli).

## Tes sensor HX711 + load cell

Sebelum memakai program utama, sensor bisa dites sendiri dengan [`firmware/Test_HX711/Test_HX711.ino`](firmware/Test_HX711/Test_HX711.ino) (hanya butuh library HX711, wiring sama: DT→D1, SCK→D2).

Buka Serial Monitor **9600** (line ending *Newline*). Setiap 0,2 detik:

```
Nilai: 9 | Puncak: 95 | Mentah: -6081 | Selisih: 92
```

**Nilai** sama persis dengan *Nilai sensor* di web program utama, jadi angka dari tes ini bisa langsung dipakai untuk batas bawah dan batas atas.

| Perintah | Fungsi |
|---|---|
| `t` | nol-kan ulang (landasan diam tanpa beban) |
| `p` | reset puncak |
| `j` | jeda / lanjutkan tampilan |

**Nilai tidak berubah saat ditekan?** Lihat kolom *Selisih*:
- Selisih berubah ratusan–ribuan → sensor sehat.
- Selisih hampir tidak berubah → load cell terpasang salah (lihat bagian 6 di [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md)).
- Muncul `SATURASI` / `MENTAH MEMBEKU` / `MENTAH MACET` → kabel load cell atau DT bermasalah.

Jika muncul **"HX711 TIDAK TERDETEKSI"**, cek kabel DT, SCK, VCC, dan GND, lalu ketik `t` untuk nol-kan ulang.

## Serial Monitor

Buka Serial Monitor **9600**. Setiap 0,5 detik tercetak satu baris:

```
[Sensor 12] [Batas bawah 30 | Batas atas 300] [siap] [Suara 1 Musik idle | bunyi]
```

| Bagian | Arti |
|---|---|
| Sensor | **Nilai sensor**: yang terbesar sejak baris sebelumnya, jadi pukulan singkat tetap terlihat |
| Batas bawah / Batas atas | Pengaturan dari web |
| Status | `siap`, `memukul` (animasi hasil), `tunggu tenang` (setelah pukulan), atau `SENSOR ERROR` diikuti penjelasannya |
| Suara | Nomor + nama file terakhir yang diputar, dan apakah masih berbunyi |

Saat ada pukulan tercetak, misalnya, `PUKULAN! nilai sensor 54 >= batas bawah 30` lalu `Hasil: 100 -> 8 LED (33% batas atas)`.

Perintah (ketik lalu Enter): `s` = monitor hidup/mati, `t` = nol-kan sensor.
Jeda baris diatur di `JEDA_MONITOR_MS` (Bagian 2).

## Web lewat hotspot HP

![Tampilan web](docs/tampilan_web.png)

1. Di **Bagian 2** program, isi nama dan password hotspot HP:
   ```cpp
   const char* WIFI_SSID     = "HotspotHP";
   const char* WIFI_PASSWORD = "12345678";
   ```
2. Upload program, lalu nyalakan hotspot HP. **Pakai band 2,4 GHz** (ESP8266 tidak bisa 5 GHz).
3. Saat tersambung, **strip kedua berkedip hijau 3 kali**.
4. Cari IP alat:
   - di setelan hotspot HP → *perangkat tersambung* (nama `promild`), atau
   - di Serial Monitor 9600: `WiFi tersambung. Buka di browser HP: http://192.168.x.x`
5. Buka alamat itu di browser HP (HP yang sama yang menyalakan hotspot).
   `http://promild.local` juga bisa dicoba, tetapi tidak semua HP Android mendukungnya.

Isi halaman (diperbarui otomatis setiap 0,7 detik):
- **Pukulan terakhir:** nilai pukulan dan bar persen terhadap batas atas.
- **Nilai sensor:** satu angka langsung (merah jika ≥ batas bawah, artinya memicu pukulan) dan **grafik** ± 40 detik terakhir dengan garis batas bawah (biru) dan batas atas (merah). Jika sensor bermasalah, muncul `SENSOR ERROR` beserta penjelasannya.
- **Rekor, jumlah pukulan, status, suara yang diputar**, dan 10 pukulan terakhir.
- **Pengaturan:** batas bawah, batas atas, kecerahan LED, volume, musik idle. Tekan **Simpan**; nilai tersimpan di flash dan tetap ada setelah alat dimatikan.
- Tombol **Nol-kan sensor**, **Hapus rekor**, dan **Default** (kembali ke nilai awal Bagian 2).

Alat tetap jalan normal walau hotspot mati atau belum tersambung. Tanpa WiFi sama sekali: ubah `PAKAI_WIFI` menjadi `0`; pengaturan lalu hanya bisa diubah lewat nilai awal di Bagian 2 (ganti juga `KODE_PENGATURAN` agar nilai lama di flash diabaikan).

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

Pengaturan sehari-hari (batas bawah, batas atas, kecerahan, volume, musik idle) diubah **lewat web**. Angka lain ada di **Bagian 2** program, di antaranya:
- `WIFI_SSID`, `WIFI_PASSWORD`, `PAKAI_WIFI` (`0` = tanpa web),
- nilai awal pengaturan web (dipakai saat pertama kali menyala atau setelah *Default*),
- `PEMBAGI_SENSOR`: satuan nilai sensor (bawaan 10, artinya perubahan bacaan 900 → nilai 90),
- jumlah dan tipe LED, kecepatan animasi, jumlah kedip,
- nomor file suara, batas persen hasil, `PAKAI_AUDIO` (`0` = tanpa DFPlayer).
