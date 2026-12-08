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

## Struktur repository

```
ProMild-Hammer/
├── firmware/ProMild_Hammer/ProMild_Hammer.ino   ← program utama (satu file)
├── docs/
│   ├── BOM_dan_Wiring.md     ← daftar komponen, tabel koneksi pin, diagram blok
│   └── CATATAN_TEKNIS.md     ← catatan hardware, audio, daftar perbaikan, struktur program
├── sd-card/01/README.md      ← daftar file MP3 untuk microSD
├── arsip/program_asli/       ← program awal sebelum diperbaiki (referensi)
└── .github/workflows/        ← compile otomatis di GitHub Actions
```

## Mulai cepat

1. **Rakit hardware** sesuai [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md).
   Wajib: resistor 10 kΩ dari D0 ke 3V3, kabel BUSY DFPlayer ke D7, dan daya 5 V masuk ke pin **VIN** (bukan VU).
2. **Siapkan Arduino IDE:**
   - Board manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
   - Board: **NodeMCU 1.0 (ESP-12E Module)**, Upload Speed 115200 (turunkan jika upload gagal)
   - Driver USB: **CH340** (NodeMCU V3 LoLin) — pasang dulu jika port COM tidak muncul
   - Library: **HX711** (bogde), **Adafruit NeoPixel**, **DFRobotDFPlayerMini**
3. **Upload** `firmware/ProMild_Hammer/ProMild_Hammer.ino`.
4. **Isi microSD** sesuai [`sd-card/01/README.md`](sd-card/01/README.md).
5. **Kalibrasi:** buka Serial Monitor 9600, ketik `+`/`a` atau `-`/`z` untuk mengubah `calibration_factor`, lalu salin nilainya ke Bagian 2 program.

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
