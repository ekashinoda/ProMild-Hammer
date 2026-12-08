# ProMild Hammer

Alat uji kekuatan pukulan palu berbasis **Wemos D1 mini (ESP8266)**.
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
├── platformio.ini            ← setup PlatformIO (board + library), tinggal Upload
└── .github/workflows/        ← compile otomatis + file .bin siap-flash
```

## Mulai cepat

1. **Rakit hardware** sesuai [`docs/BOM_dan_Wiring.md`](docs/BOM_dan_Wiring.md).
   Wajib: resistor 10 kΩ dari D0 ke 3V3, dan kabel BUSY DFPlayer ke D7.
2. **Upload firmware** — pilih salah satu cara di bawah.
3. **Isi microSD** sesuai [`sd-card/01/README.md`](sd-card/01/README.md).
4. **Kalibrasi:** buka Serial Monitor 9600, ketik `+`/`a` atau `-`/`z` untuk mengubah `calibration_factor`, lalu salin nilainya ke Bagian 2 program dan upload ulang.

## Cara upload

Kalau Wemos tidak terdeteksi di port mana pun, install driver USB **CH340** dulu.

### A. PlatformIO (paling gampang kalau mau ubah kode) — tinggal klik Upload

Board, library, dan baud Serial sudah diatur di [`platformio.ini`](platformio.ini).

1. Install **VS Code** + extension **PlatformIO IDE** (VS Code akan menyarankannya otomatis saat folder dibuka).
2. `File > Open Folder…` → pilih folder repo ini.
3. Colok Wemos D1 mini → klik **→ (Upload)** di status bar bawah. Build pertama mengunduh toolchain & library (sekali saja).
4. Klik ikon **🔌 (Serial Monitor)** untuk kalibrasi.

Lewat terminal: `pio run -t upload` lalu `pio device monitor`.

### B. File .bin siap-flash (tanpa compile)

Setiap push, GitHub Actions membuat `ProMild_Hammer_d1_mini.bin`:
- **Actions** → run terbaru "Compile firmware" → bagian *Artifacts* → `ProMild_Hammer_firmware`, atau
- **Releases** → setiap tag `v*` (misalnya `v1.0`) otomatis melampirkan file `.bin`.

Flash ke alamat `0x0`:
- **Browser (Chrome/Edge):** buka <https://espressif.github.io/esptool-js/> → *Connect* → pilih port → alamat `0x0` + file `.bin` → *Program*.
- **Terminal:** `esptool.py --chip esp8266 --baud 460800 write_flash 0x0 ProMild_Hammer_d1_mini.bin`

Catatan: file `.bin` memakai pengaturan default di Bagian 2 (termasuk `calibration_factor`). Untuk mengubah angka, pakai cara A atau C.

### C. Arduino IDE

- Board manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
- Board: **LOLIN(WEMOS) D1 R2 & mini**
- Library: **HX711** (bogde), **Adafruit NeoPixel**, **DFRobotDFPlayerMini**
- Buka `firmware/ProMild_Hammer/ProMild_Hammer.ino` → Upload.

## Pemakaian pin

| Pin | Fungsi | | Pin | Fungsi |
|---|---|---|---|---|
| D0 | Tombol setting | | D5 | DFPlayer RX |
| D1 | HX711 DOUT | | D6 | DFPlayer TX |
| D2 | HX711 SCK | | D7 | DFPlayer BUSY |
| D3 | Data strip LED kedua | | D8 | Data strip LED utama |
| A0 | Potensio skala | | D4 | (kosong) |

## Pengaturan

Semua angka yang biasa diubah ada di **Bagian 2** program, di antaranya:
- jumlah dan tipe LED, brightness,
- ambang pukulan, rentang skala,
- kecepatan animasi, jumlah kedip,
- volume, nomor file suara, batas persen hasil, musik idle aktif/mati,
- `PAKAI_AUDIO` (`0` = tanpa DFPlayer).
