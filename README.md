# ProMild Hammer

Alat uji kekuatan pukulan palu berbasis **NodeMCU V3 (ESP8266, LoLin / CH340G)**.
Load cell (HX711) membaca pukulan, dua strip LED WS2812B menampilkan hasilnya sebagai meteran, dan DFPlayer Mini memutar suara dari microSD.

[![Compile firmware](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml/badge.svg)](https://github.com/ekashinoda/promild-hammer/actions/workflows/compile.yml)

## Fitur

- Deteksi pukulan dengan pengambilan **nilai puncak** (250 ms setelah pukulan terdeteksi)
- Meteran LED naik sesuai kekuatan pukulan, lalu berkedip
- **Nilai penuh:** kedua strip berkedip lebih lama
- Animasi meteor saat menunggu pukulan
- **Mode setting:** tekan tombol, lalu putar potensio untuk mengatur skala penuh (posisinya terlihat di LED)
- **Suara:** musik idle, bunyi pukulan, suara hasil rendah/sedang/tinggi/penuh, dan bip setting
- Kalibrasi load cell lewat Serial Monitor
- **Web lewat hotspot HP:** lihat hasil pukulan secara langsung dan atur sensitivitas, skala, kalibrasi, kecerahan, volume, dan musik idle dari browser HP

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
   Wajib: resistor 10 kΩ dari D0 ke 3V3, kabel BUSY DFPlayer ke D7, dan daya 5 V masuk ke pin **VIN** (bukan VU).
2. **Siapkan Arduino IDE:**
   - Board manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   - Board: **NodeMCU 1.0 (ESP-12E Module)**, Upload Speed 115200 (turunkan jika upload gagal)
   - Driver USB: **CH340** (NodeMCU V3 LoLin) — pasang dulu jika port COM tidak muncul
   - Library: **HX711** (bogde), **Adafruit NeoPixel**, **DFRobotDFPlayerMini**
3. **Upload** `firmware/ProMild_Hammer/ProMild_Hammer.ino`.
4. **Isi microSD** sesuai [`sd-card/01/README.md`](sd-card/01/README.md).
5. **Kalibrasi:** ubah *Faktor kalibrasi* di halaman web lalu Simpan. Bisa juga lewat Serial Monitor 9600 (`+`/`a` atau `-`/`z`), lalu simpan nilainya lewat web.

## Tes sensor HX711 + load cell

Sebelum memakai program utama, sensor bisa dites sendiri dengan [`firmware/Test_HX711/Test_HX711.ino`](firmware/Test_HX711/Test_HX711.ino) (hanya butuh library HX711, wiring sama: DT→D1, SCK→D2).

Buka Serial Monitor **9600** (line ending *Newline*). Setiap 0,2 detik:

```
Mentah: 8423190 | Nilai: 12.4 | Puncak: 250.1 | Faktor: -7050.0
```

| Perintah | Fungsi |
|---|---|
| `t` | tare (nol-kan) ulang |
| `p` | reset puncak |
| `+` / `-` | faktor kalibrasi ±10 (`++` / `--` = ±100) |
| `k 500` | kalibrasi otomatis dengan beban 500 (gram/satuan apa saja) yang diletakkan di load cell |
| `j` | jeda / lanjutkan tampilan |

**Nilai selalu 0?** Lihat kolom *Selisih* saat load cell ditekan:
- Selisih berubah ribuan → sensor sehat, faktor kalibrasi terlalu besar. Kalibrasi dengan beban (`k <berat>` atau tombol *Kalibrasi* di web).
- Muncul `SATURASI` / `MENTAH MEMBEKU` / `MENTAH MACET` → kabel load cell atau DT bermasalah.

Jika muncul **"HX711 TIDAK TERDETEKSI"**, cek kabel DT, SCK, VCC, dan GND. Faktor hasil tes bisa dimasukkan ke program utama lewat web (*Faktor kalibrasi → Simpan*).

## Serial Monitor

Buka Serial Monitor **9600**. Saat menunggu pukulan, setiap 0,5 detik tercetak satu baris:

```
[Suara 1 Musik idle | bunyi] [Potensio 612 -> skala 319] [Batas atas 400] [Mentah -6081 | selisih 97] [Sensor 9.7 | ambang 30.0 | puncak 12.0]
```

| Bagian | Arti |
|---|---|
| Suara | Nomor + nama file terakhir yang diputar, dan apakah masih berbunyi |
| Potensio | Nilai mentah 0–1023 → skala yang dipakai jika mode setting dijalankan |
| Batas atas | Skala penuh yang sedang dipakai |
| Mentah | Angka asli HX711 dan **selisih** terhadap tare. Selisih harus berubah ribuan saat load cell ditekan. Jika ada masalah, di akhir baris tertulis `SENSOR ERROR: ...` |
| Sensor | Perubahan dari titik nol (selisih ÷ faktor kalibrasi), **ambang** pemicu yang sedang dipakai, dan nilai tertinggi sejak baris sebelumnya. Lampu menyala jika Sensor > ambang |

Perintah (ketik lalu Enter): `s` = monitor hidup/mati, `+`/`a` = kalibrasi naik, `-`/`z` = kalibrasi turun.
Jeda baris diatur di `JEDA_MONITOR_MS` (Bagian 2).

### Cara alat mendeteksi pukulan

1. **Nilai sensor = |mentah − garis dasar| ÷ faktor kalibrasi.** Garis dasar adalah angka mentah saat landasan diam, dan mengikuti drift pelan-pelan.
2. Pukulan terdeteksi jika nilai **melebihi ambang**. Ambang = yang terbesar dari *Sensitivitas* (pengaturan) dan 4 × goyangan normal saat diam.
3. Setelah terdeteksi, nilai tertinggi selama 250 ms diambil sebagai hasil pukulan.
4. Pukulan berikutnya baru bisa memicu setelah sensor tenang lagi.

Nilai awal: faktor kalibrasi **10** (perubahan mentah 900 → nilai 90), sensitivitas **30**, skala penuh **300**. Lampu kurang peka → turunkan *Sensitivitas* atau *Faktor kalibrasi*. Meteran cepat penuh → naikkan *Skala penuh*.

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

Isi halaman:
- **Hasil:** pukulan terakhir, persen terhadap skala penuh, bacaan sensor saat ini, rekor, jumlah pukulan, 10 pukulan terakhir. Diperbarui otomatis setiap 0,7 detik.
- **Monitor:** suara yang sedang/terakhir diputar (nomor + nama, bunyi/diam), nilai potensio (0–1023 dan skala yang akan dipakai saat mode setting), batas atas sensor (skala penuh), nilai sensor saat ini, dan **grafik nilai sensor** ± 40 detik terakhir dengan garis batas atas dan ambang.
- **Pengaturan:** sensitivitas (ambang pukulan), skala penuh, faktor kalibrasi, kecerahan LED, volume, musik idle. Tekan **Simpan**; nilai tersimpan di flash dan tetap ada setelah alat dimatikan.
- **Kalibrasi dengan beban:** Tare, letakkan beban yang beratnya diketahui, isi beratnya, tekan *Kalibrasi*. Faktor kalibrasi dihitung dan disimpan otomatis.
- Tombol **Tare** (nol-kan load cell), **Hapus rekor**, dan **Default** (kembali ke nilai awal Bagian 2).

Tanpa WiFi: ubah `PAKAI_WIFI` menjadi `0`. Alat tetap jalan normal walau hotspot mati atau belum tersambung.

## Pemakaian pin

| Pin | Fungsi | | Pin | Fungsi |
|---|---|---|---|---|
| D0 | Tombol setting | | D5 | DFPlayer RX |
| D1 | HX711 DOUT | | D6 | DFPlayer TX |
| D2 | HX711 SCK | | D7 | DFPlayer BUSY |
| D3 | Data strip LED kedua | | D8 | Data strip LED utama |
| A0 | Potensio skala | | D4 | (kosong, LED bawaan) |
| VIN | Input 5 V dari PSU | | G | GND bersama |

## Pengaturan

Semua angka yang biasa diubah ada di **Bagian 2** program, di antaranya:
- jumlah dan tipe LED, brightness,
- ambang pukulan, rentang skala,
- kecepatan animasi, jumlah kedip,
- volume, nomor file suara, batas persen hasil, musik idle aktif/mati,
- `PAKAI_AUDIO` (`0` = tanpa DFPlayer).
- `WIFI_SSID`, `WIFI_PASSWORD`, `PAKAI_WIFI` (`0` = tanpa web).

Nilai kalibrasi, ambang, skala, brightness, volume, dan musik idle di Bagian 2 hanya **nilai awal**. Setelah diubah lewat web, nilai yang tersimpan di flash yang dipakai.
