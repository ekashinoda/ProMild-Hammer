# ProMild Hammer — BOM & Tabel Koneksi

Sesuai program `ProMild_Hammer.ino` (versi dengan audio DFPlayer Mini).

---

## 1. Bill of Materials (BOM)

### A. Komponen utama

| No | Komponen | Spesifikasi | Qty | Fungsi |
|---|---|---|---|---|
| 1 | NodeMCU V3 | ESP8266 ESP-12E, versi LoLin (USB CH340G) | 1 | Mikrokontroler |
| 2 | Modul HX711 | 24-bit ADC load cell (sebaiknya versi yang pin RATE-nya bisa diatur) | 1 | Penguat & pembaca load cell |
| 3 | Load cell | Tipe bar 50–100 kg atau S-type 100–200 kg (disesuaikan dengan mekanik landasan pukul) | 1 | Sensor gaya pukulan |
| 4 | Strip LED WS2812B | 5 V, 26 LED per strip (60 LED/m ≈ 43 cm, 30 LED/m ≈ 87 cm) | 2 | Meteran utama + strip kedua |
| 5 | DFPlayer Mini | MP3-TF-16P, dengan slot microSD | 1 | Pemutar suara |
| 6 | microSD | 1–8 GB (maks. 32 GB), FAT32 | 1 | Penyimpan file MP3 |
| 7 | Speaker | 4–8 Ω, 3 W | 1 | Keluaran suara |
| 8 | Push button | Tactile 12 mm / tombol panel | 1 | Masuk mode setting |
| 9 | Potensiometer | 10 kΩ linear (B10K) + knop | 1 | Atur skala penuh |
| 10 | Power supply | 5 V DC, **minimal 4 A** (disarankan 5 A) | 1 | Daya seluruh sistem |

### B. Komponen pasif

| No | Komponen | Nilai | Qty | Dipasang di |
|---|---|---|---|---|
| 11 | Resistor | 10 kΩ ¼ W | 1 | Pull-up tombol (D0 → 3V3) — **wajib** |
| 12 | Resistor | 330 Ω ¼ W | 2 | Seri jalur data LED (D8 dan D3) |
| 13 | Resistor | 1 kΩ ¼ W | 2 | Seri jalur Serial DFPlayer (D5 dan D6) |
| 14 | Kapasitor elco | 1000 µF / 16 V | 2 | Input 5 V masing-masing strip LED |
| 15 | Kapasitor elco | 470–1000 µF / 16 V | 1 | VCC DFPlayer |
| 16 | Kapasitor keramik | 100 nF | 2 | VCC DFPlayer & VCC HX711 (anti-noise) |
| 17 | Dioda Schottky | 1N5819 (1 A) | 1 | Rel +5 V → VIN NodeMCU (anoda di rel, katoda/garis ke VIN) |

### C. Konektor & perakitan

| No | Komponen | Spesifikasi | Qty | Keterangan |
|---|---|---|---|---|
| 18 | DC jack female | 5,5 × 2,1 mm | 1 | Input power supply |
| 19 | Sekring + holder | 5 A | 1 | Pengaman jalur 5 V (disarankan) |
| 20 | PCB lubang / perfboard | ± 9 × 12 cm | 1 | Papan rakitan (NodeMCU V3 lebar ± 31 mm) |
| 21 | Header female | 1×15 pin | 2 | Soket NodeMCU V3 |
| 22 | Header female | 1×8 pin | 2 | Soket DFPlayer Mini |
| 23 | Terminal block (screw) | 2 pin, 5 mm | 3 | Input daya, LED strip 1, LED strip 2 |
| 24 | Konektor JST SM 3 pin | Pasangan jantan-betina | 2 | Sambungan ke strip LED (bisa dilepas) |
| 25 | Kabel daya | AWG 18–20 (merah/hitam) | ± 2 m | Jalur 5 V dan GND ke strip LED |
| 26 | Kabel sinyal | AWG 24–26 | ± 3 m | Data, tombol, potensio, load cell |
| 27 | Box / casing | Sesuai ukuran | 1 | Wadah elektronik |

### D. Opsional

| No | Komponen | Spesifikasi | Qty | Kapan diperlukan |
|---|---|---|---|---|
| 28 | Level shifter | 74AHCT125 (DIP-14) | 1 | Jika LED berkedip acak (data 3,3 V kurang kuat untuk strip 5 V) |
| 29 | Amplifier | PAM8610 (2×10 W) atau TPA3116 | 1 | Untuk tempat ramai / suara lebih keras (dari pin DAC DFPlayer) |
| 30 | Speaker besar | 4–8 Ω, 10 W+ | 1–2 | Dipakai bersama amplifier |
| 31 | Power supply amplifier | 12 V, 2 A | 1 | Jika memakai PAM8610 / TPA3116 |

---

## 2. Ringkasan pemakaian pin NodeMCU V3

| Pin NodeMCU | GPIO | Dipakai untuk | Arah | Catatan |
|---|---|---|---|---|
| D0 | GPIO16 | Tombol setting | Input | Tidak punya pull-up internal → resistor 10 kΩ ke 3V3 |
| D1 | GPIO5 | HX711 DOUT | Input | |
| D2 | GPIO4 | HX711 SCK | Output | |
| D3 | GPIO0 | Data strip LED kedua | Output | Pin boot + tombol FLASH bawaan; aman untuk data LED, jangan diberi pull-down dan jangan tekan FLASH saat jalan |
| D4 | GPIO2 | — (kosong) | — | Pin boot + LED biru bawaan, sebaiknya tidak dipakai |
| D5 | GPIO14 | DFPlayer RX (perintah) | Output | |
| D6 | GPIO12 | DFPlayer TX | Input | |
| D7 | GPIO13 | DFPlayer BUSY | Input | LOW = sedang memutar |
| D8 | GPIO15 | Data strip LED utama | Output | Pin boot, aman untuk data LED; jangan diberi pull-up |
| A0 | ADC | Potensiometer (wiper) | Input analog | Rentang 0–3,3 V |
| RX / TX | GPIO3 / 1 | — (USB Serial Monitor) | — | Dipakai untuk upload & kalibrasi |
| VIN | — | Input daya 5 V | — | Dari rel +5 V lewat dioda 1N5819 |
| VU | — | **Jangan dipakai** | — | Keluaran 5 V dari USB (khusus LoLin V3) |
| SD2, SD3, CMD, CLK, SD0, SD1 | GPIO9–11, 6–8 | **Jangan dipakai** | — | Terhubung ke chip flash |
| RST / EN | — | — | — | Biarkan kosong |
| 3V3 | — | Daya HX711, potensio, pull-up | — | Regulator AMS1117 bawaan, maks. ± 500 mA untuk beban luar |
| G | — | GND bersama | — | |

### Denah pin fisik NodeMCU V3 (LoLin)

Board dilihat dari atas, antena WiFi di atas, port USB di bawah:

```
                    ┌─────────────┐
     Potensio ────► │ A0       D0 │ ◄── Tombol (+10kΩ ke 3V3)
                    │ G        D1 │ ◄── HX711 DOUT
  ✗ jangan dipakai  │ VU       D2 │ ──► HX711 SCK
  ✗ (flash)         │ S3       D3 │ ──► DIN strip kedua (330Ω)  [tombol FLASH]
  ✗ (flash)         │ S2       D4 │     kosong                  [LED biru]
  ✗ (flash)         │ S1       3V │ ──► HX711 VCC, potensio, pull-up
  ✗ (flash)         │ SC        G │ ──► GND bersama
  ✗ (flash)         │ S0       D5 │ ──► DFPlayer RX (1kΩ)
  ✗ (flash)         │ SK       D6 │ ◄── DFPlayer TX (1kΩ)
                    │ G        D7 │ ◄── DFPlayer BUSY
                    │ 3V       D8 │ ──► DIN strip utama (330Ω)
                    │ EN       RX │     USB Serial
                    │ RST      TX │     USB Serial
   GND bersama ──── │ G         G │
  +5 V (1N5819) ──► │ VIN      3V │
                    └────[USB]────┘
```

> Tulisan pin bisa sedikit berbeda antar pabrikan clone. Selalu ikuti tulisan di board (D0…D8, VIN, G, 3V).

---

## 3. Tabel koneksi antar pin

### 3.1 Power supply 5 V

| Dari | Ke | Kabel | Catatan |
|---|---|---|---|
| PSU +5 V | Sekring 5 A → rel +5 V | AWG 18 | |
| Rel +5 V | Dioda 1N5819 → NodeMCU **VIN** | AWG 24 | Anoda di rel, katoda (garis) ke VIN. **Bukan** ke pin VU |
| Rel +5 V | Strip LED utama **+5V** | AWG 18–20 | Kapasitor 1000 µF di ujung strip (+ ke 5V, – ke GND) |
| Rel +5 V | Strip LED kedua **+5V** | AWG 18–20 | Kapasitor 1000 µF di ujung strip |
| Rel +5 V | DFPlayer **VCC** | AWG 22–24 | Kabel terpisah langsung dari rel, **bukan** dari strip LED. Kapasitor 470–1000 µF + 100 nF |
| PSU GND | Rel GND | AWG 18 | **Satu titik GND bersama** untuk semua modul |

### 3.2 NodeMCU V3 ↔ HX711

| NodeMCU V3 | HX711 | Catatan |
|---|---|---|
| 3V3 | VCC | Kapasitor 100 nF dekat HX711 |
| 3V3 | VDD (jika ada) | Level logika 3,3 V |
| G | GND | |
| D1 (GPIO5) | DT / DOUT | |
| D2 (GPIO4) | SCK / CLK | |
| — | RATE | Opsional: ke VCC = 80 sampel/detik (pada modul hijau, putus dulu jalur RATE ke GND) |

### 3.3 HX711 ↔ Load cell

| HX711 | Kabel load cell (warna umum) | Catatan |
|---|---|---|
| E+ | Merah | Eksitasi + |
| E– | Hitam | Eksitasi – |
| A– | Putih | Sinyal – |
| A+ | Hijau | Sinyal + |

> Warna kabel bisa berbeda antar pabrikan, jadi cek datasheet load cell. Jika nilai pukulan terbaca negatif, tukar A+ dan A–, atau ubah tanda `calibration_factor`.

### 3.4 NodeMCU V3 ↔ Strip LED utama (meteran)

| NodeMCU V3 | Komponen | Strip LED utama | Catatan |
|---|---|---|---|
| D8 (GPIO15) | Resistor 330 Ω (seri) | DIN | Resistor dekat strip, kabel data sependek mungkin |
| — | — | +5V | Dari rel +5 V (lihat 3.1) |
| G | — | GND | GND data dan GND daya digabung |

### 3.5 NodeMCU V3 ↔ Strip LED kedua

| NodeMCU V3 | Komponen | Strip LED kedua | Catatan |
|---|---|---|---|
| D3 (GPIO0) | Resistor 330 Ω (seri) | DIN | |
| — | — | +5V | Dari rel +5 V (lihat 3.1) |
| G | — | GND | |

### 3.6 NodeMCU V3 ↔ DFPlayer Mini

| NodeMCU V3 | Komponen | DFPlayer Mini | Catatan |
|---|---|---|---|
| D5 (GPIO14) | Resistor 1 kΩ (seri) | RX (pin 2) | ESP mengirim perintah |
| D6 (GPIO12) | Resistor 1 kΩ (seri) | TX (pin 3) | |
| D7 (GPIO13) | — | BUSY (pin 16) | **Wajib** jika musik idle aktif |
| — | — | VCC (pin 1) | Dari rel +5 V (lihat 3.1) |
| G | — | GND (pin 7 / pin 10) | |

### 3.7 DFPlayer Mini ↔ Speaker

| DFPlayer Mini | Speaker | Catatan |
|---|---|---|
| SPK_1 (pin 6) | Speaker + | Speaker 4–8 Ω, maks. 3 W |
| SPK_2 (pin 8) | Speaker – | **Jangan** sambungkan ke GND |

**Opsional, memakai amplifier (suara lebih keras):**

| DFPlayer Mini | Amplifier PAM8610 / TPA3116 | Catatan |
|---|---|---|
| DAC_R (pin 4) | Input R | SPK_1/SPK_2 tidak dipakai |
| DAC_L (pin 5) | Input L | |
| GND | Input GND | |

### 3.8 NodeMCU V3 ↔ Tombol

| NodeMCU V3 | Komponen | Catatan |
|---|---|---|
| D0 (GPIO16) | Kaki 1 tombol | |
| G | Kaki 2 tombol | Ditekan = LOW |
| D0 (GPIO16) | Resistor 10 kΩ → 3V3 | **Wajib.** Tanpa ini tombol "menekan sendiri" secara acak |

### 3.9 NodeMCU V3 ↔ Potensiometer

| NodeMCU V3 | Potensiometer 10 kΩ | Catatan |
|---|---|---|
| 3V3 | Kaki 1 (kiri) | |
| A0 | Kaki 2 (tengah / wiper) | |
| G | Kaki 3 (kanan) | Tukar kaki 1 dan 3 jika arah putar terbalik |

---

## 4. Diagram blok

```
                    PSU 5 V / 5 A
                         │
                    [Sekring 5 A]
                         │
   ┌──────────┬──────────┼──────────────┬──────────────┐
   │          │          │              │              │
   ▼          ▼          ▼              ▼              ▼
 Strip LED  Strip LED  NodeMCU V3      DFPlayer Mini   (GND bersama
 utama      kedua      (VIN, 1N5819)   (VCC)            semua modul)
   ▲          ▲          │  │  │  │       ▲  ▲  │
   │ DIN      │ DIN      │  │  │  │    RX │  │  │ BUSY
   │ 330Ω     │ 330Ω     │  │  │  │   1kΩ │  │  │
   └── D8     └── D3 ────┘  │  │  └── D5 ─┘  │  └──── D7
                            │  │  └── D6 ────┘ TX (1kΩ)
                            │  │
           HX711 ◄── D1/D2 ─┘  └─ D0 ◄─ Tombol (+10kΩ ke 3V3)
             │                    A0 ◄─ Potensio 10kΩ
          Load cell
                                   DFPlayer SPK_1/SPK_2 ─► Speaker
```

---

## 5. Daftar periksa sebelum menyalakan

- [ ] Resistor 10 kΩ dari D0 ke 3V3 sudah terpasang
- [ ] Daya 5 V masuk ke pin **VIN** lewat dioda 1N5819 (bukan ke VU), garis dioda menghadap VIN
- [ ] Tidak ada kabel di pin SD2/SD3/CMD/CLK/SD0/SD1
- [ ] Driver CH340 terpasang di komputer, board terdeteksi sebagai port COM
- [ ] Semua GND tersambung ke satu titik bersama
- [ ] Kabel 5V DFPlayer ditarik langsung dari rel 5 V, bukan dari strip LED
- [ ] Kapasitor elco terpasang dengan polaritas benar (kaki pendek/garis putih = –)
- [ ] Speaker tidak tersambung ke GND
- [ ] D3 dan D8 tidak diberi resistor pull-up/pull-down tambahan
- [ ] microSD format FAT32, berisi folder `01` dengan `001.mp3` s.d. `007.mp3`
- [ ] Load cell tidak menerima beban saat alat dinyalakan (tare otomatis)
- [ ] Upload program saat strip LED belum diberi daya penuh (opsional, menghindari kedip acak)
