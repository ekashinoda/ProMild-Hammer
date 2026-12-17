# ProMild Hammer — BOM & Tabel Koneksi

Sesuai program `ProMild_Hammer.ino` (versi dengan audio DFPlayer Mini; semua pengaturan lewat web, **tanpa tombol dan potensio**).

---

## 1. Bill of Materials (BOM)

### A. Komponen utama

| No | Komponen | Spesifikasi | Qty | Fungsi |
|---|---|---|---|---|
| 1 | NodeMCU V3 | ESP8266 ESP-12E, versi LoLin (USB CH340G) | 1 | Mikrokontroler |
| 2 | Modul HX711 | 24-bit ADC load cell (sebaiknya versi yang pin RATE-nya bisa diatur) | 1 | Penguat & pembaca load cell |
| 3 | Load cell | Tipe bar 50–100 kg atau S-type 100–200 kg (disesuaikan dengan mekanik landasan pukul) | 1 | Sensor gaya pukulan |
| 4 | Strip LED addressable 5 V (WS2812B / sejenis) | 26 LED per strip (60 LED/m ≈ 43 cm, 30 LED/m ≈ 87 cm). Terpasang: **2 strip merah** + **1 strip putih** | 3 | 2 merah = meteran utama (paralel di D8), 1 putih = strip kedua (D3) |
| 5 | DFPlayer Mini | MP3-TF-16P, dengan slot microSD | 1 | Pemutar suara |
| 6 | microSD | 1–8 GB (maks. 32 GB), FAT32 | 1 | Penyimpan file MP3 |
| 7 | Speaker | 4–8 Ω, 3 W | 1 | Keluaran suara |
| 8 | Power supply | 5 V DC, **minimal 4 A** (disarankan 5 A) | 1 | Daya seluruh sistem |

### B. Komponen pasif

| No | Komponen | Nilai | Qty | Dipasang di |
|---|---|---|---|---|
| 9 | Resistor | 330 Ω ¼ W | 3 | Seri jalur data LED (D8 → 2 strip merah, masing-masing 1; D3 → strip putih) |
| 10 | Resistor | 1 kΩ ¼ W | 2 | Seri jalur Serial DFPlayer (D5 dan D6) |
| 11 | Kapasitor elco | 1000 µF / 16 V | 3 | Input 5 V masing-masing strip LED |
| 12 | Kapasitor elco | 470–1000 µF / 16 V | 1 | VCC DFPlayer |
| 13 | Kapasitor keramik | 100 nF | 2 | VCC DFPlayer & VCC HX711 (anti-noise) |
| 14 | Dioda Schottky | 1N5819 (1 A) | 1 | Rel +5 V → VIN NodeMCU (anoda di rel, katoda/garis ke VIN) |

### C. Konektor & perakitan

| No | Komponen | Spesifikasi | Qty | Keterangan |
|---|---|---|---|---|
| 15 | DC jack female | 5,5 × 2,1 mm | 1 | Input power supply |
| 16 | Sekring + holder | 5 A | 1 | Pengaman jalur 5 V (disarankan) |
| 17 | PCB lubang / perfboard | ± 9 × 12 cm | 1 | Papan rakitan (NodeMCU V3 lebar ± 31 mm) |
| 18 | Header female | 1×15 pin | 2 | Soket NodeMCU V3 |
| 19 | Header female | 1×8 pin | 2 | Soket DFPlayer Mini |
| 20 | Terminal block (screw) | 2 pin, 5 mm | 3 | Input daya, LED strip 1, LED strip 2 |
| 21 | Konektor JST SM 3 pin | Pasangan jantan-betina | 2 | Sambungan ke strip LED (bisa dilepas) |
| 22 | Kabel daya | AWG 18–20 (merah/hitam) | ± 2 m | Jalur 5 V dan GND ke strip LED |
| 23 | Kabel sinyal | AWG 24–26 | ± 3 m | Data LED, HX711, DFPlayer |
| 24 | Box / casing | Sesuai ukuran | 1 | Wadah elektronik |

### D. Opsional

| No | Komponen | Spesifikasi | Qty | Kapan diperlukan |
|---|---|---|---|---|
| 25 | Level shifter | 74AHCT125 (DIP-14) | 1 | Jika LED berkedip acak (data 3,3 V kurang kuat untuk strip 5 V) |
| 26 | Amplifier | PAM8610 (2×10 W) atau TPA3116 | 1 | Untuk tempat ramai / suara lebih keras (dari pin DAC DFPlayer) |
| 27 | Speaker besar | 4–8 Ω, 10 W+ | 1–2 | Dipakai bersama amplifier |
| 28 | Power supply amplifier | 12 V, 2 A | 1 | Jika memakai PAM8610 / TPA3116 |

---

## 2. Ringkasan pemakaian pin NodeMCU V3

| Pin NodeMCU | GPIO | Dipakai untuk | Arah | Catatan |
|---|---|---|---|---|
| D0 | GPIO16 | — (kosong) | — | Dulu tombol setting, sekarang tidak dipakai |
| D1 | GPIO5 | HX711 DOUT | Input | |
| D2 | GPIO4 | HX711 SCK | Output | |
| D3 | GPIO0 | Data strip LED kedua | Output | Pin boot + tombol FLASH bawaan; aman untuk data LED, jangan diberi pull-down dan jangan tekan FLASH saat jalan |
| D4 | GPIO2 | — (kosong) | — | Pin boot + LED biru bawaan, sebaiknya tidak dipakai |
| D5 | GPIO14 | DFPlayer RX (perintah) | Output | |
| D6 | GPIO12 | DFPlayer TX | Input | |
| D7 | GPIO13 | DFPlayer BUSY | Input | LOW = sedang memutar |
| D8 | GPIO15 | Data strip LED utama | Output | Pin boot, aman untuk data LED; jangan diberi pull-up |
| A0 | ADC | — (kosong) | — | Dulu potensiometer, sekarang tidak dipakai |
| RX / TX | GPIO3 / 1 | — (USB Serial Monitor) | — | Dipakai untuk upload & Serial Monitor |
| VIN | — | Input daya 5 V | — | Dari rel +5 V lewat dioda 1N5819 |
| VU | — | **Jangan dipakai** | — | Keluaran 5 V dari USB (khusus LoLin V3) |
| SD2, SD3, CMD, CLK, SD0, SD1 | GPIO9–11, 6–8 | **Jangan dipakai** | — | Terhubung ke chip flash |
| RST / EN | — | — | — | Biarkan kosong |
| 3V3 | — | Daya HX711 | — | Regulator AMS1117 bawaan, maks. ± 500 mA untuk beban luar |
| G | — | GND bersama | — | |

### Denah pin fisik NodeMCU V3 (LoLin)

Board dilihat dari atas, antena WiFi di atas, port USB di bawah:

```
                    ┌─────────────┐
        (kosong)    │ A0       D0 │     (kosong)
                    │ G        D1 │ ◄── HX711 DOUT
  ✗ jangan dipakai  │ VU       D2 │ ──► HX711 SCK
  ✗ (flash)         │ S3       D3 │ ──► DIN strip putih (330Ω)  [tombol FLASH]
  ✗ (flash)         │ S2       D4 │     kosong                  [LED biru]
  ✗ (flash)         │ S1       3V │ ──► HX711 VCC
  ✗ (flash)         │ SC        G │ ──► GND bersama
  ✗ (flash)         │ S0       D5 │ ──► DFPlayer RX (1kΩ)
  ✗ (flash)         │ SK       D6 │ ◄── DFPlayer TX (1kΩ)
                    │ G        D7 │ ◄── DFPlayer BUSY
                    │ 3V       D8 │ ──► DIN 2 strip merah (paralel, 330Ω tiap cabang)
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
| Rel +5 V | 2 strip LED merah (utama) **+5V**, kabel sendiri-sendiri | AWG 18–20 | Kapasitor 1000 µF di ujung tiap strip (+ ke 5V, – ke GND) |
| Rel +5 V | Strip LED putih (kedua) **+5V** | AWG 18–20 | Kapasitor 1000 µF di ujung strip |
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

> Warna kabel bisa berbeda antar pabrikan, jadi cek datasheet load cell. Program memakai nilai mutlak, jadi jika A+ dan A– tertukar, pukulan tetap terbaca.

### 3.4 NodeMCU V3 ↔ 2 strip LED merah (meteran utama)

Kedua strip merah memakai **satu jalur data (paralel)**, jadi selalu menampilkan hal yang sama.

| NodeMCU V3 | Komponen | Strip LED merah | Catatan |
|---|---|---|---|
| D8 (GPIO15) | Kabel data dicabang dua, **tiap cabang** resistor 330 Ω (seri) | DIN strip merah 1 dan DIN strip merah 2 | Resistor dekat strip, kabel data sependek mungkin |
| — | — | +5V (tiap strip) | Dari rel +5 V, kabel sendiri-sendiri (lihat 3.1) |
| G | — | GND (tiap strip) | GND data dan GND daya digabung |

> Jika hanya satu strip merah yang menyala, cek cabang data, resistor, dan kabel daya strip itu.

### 3.5 NodeMCU V3 ↔ Strip LED putih (kedua)

| NodeMCU V3 | Komponen | Strip LED putih | Catatan |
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

> Tombol setting dan potensiometer **tidak dipakai lagi**. Batas bawah, batas atas, kalibrasi, kecerahan, kecepatan animasi, volume, dan musik idle diatur dari halaman web. Jika masih terpasang dari rakitan lama (termasuk resistor 10 kΩ di D0), boleh dilepas.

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
 2x Strip   Strip LED  NodeMCU V3      DFPlayer Mini   (GND bersama
 LED merah  putih      (VIN, 1N5819)   (VCC)            semua modul)
   ▲          ▲          │  │     │       ▲  ▲  │
   │ DIN      │ DIN      │  │     │    RX │  │  │ BUSY
   │ 330Ω     │ 330Ω     │  │     │   1kΩ │  │  │
   └── D8     └── D3 ────┘  │     └── D5 ─┘  │  └──── D7
                            │     └── D6 ────┘ TX (1kΩ)
                            │
           HX711 ◄── D1/D2 ─┘
             │
          Load cell
                                   DFPlayer SPK_1/SPK_2 ─► Speaker
```

---

## 5. Daftar periksa sebelum menyalakan

- [ ] Daya 5 V masuk ke pin **VIN** lewat dioda 1N5819 (bukan ke VU), garis dioda menghadap VIN
- [ ] Tidak ada kabel di pin SD2/SD3/CMD/CLK/SD0/SD1
- [ ] Driver CH340 terpasang di komputer, board terdeteksi sebagai port COM
- [ ] Semua GND tersambung ke satu titik bersama
- [ ] Kabel 5V DFPlayer ditarik langsung dari rel 5 V, bukan dari strip LED
- [ ] Kapasitor elco terpasang dengan polaritas benar (kaki pendek/garis putih = –)
- [ ] Speaker tidak tersambung ke GND
- [ ] D3 dan D8 tidak diberi resistor pull-up/pull-down tambahan
- [ ] microSD format FAT32, berisi folder `01` dengan `001.mp3` s.d. `006.mp3`
- [ ] Load cell tidak menerima beban saat alat dinyalakan (titik nol diambil otomatis)
- [ ] Upload program saat strip LED belum diberi daya penuh (opsional, menghindari kedip acak)

---

## 6. Cara pasang sensor (load cell + HX711) langkah demi langkah

### 6.1 Pemasangan mekanik load cell

> **Pakai load cell pelat persegi tipis (celah U, 4 lubang sudut)?** Lihat panduan bergambar [Pasang_Sensor_Datar.md](Pasang_Sensor_Datar.md). Langkah di bawah ini untuk load cell batang.

**Load cell tipe bar (batang aluminium):**

```
          beban / landasan pukul
                  │
                  ▼
     ┌────────────────────────────┐
     │  ●  ●   [ lubang ]   ●  ●  │  ← batang load cell (panah di badan
     └────────────────────────────┘     menunjuk ARAH GAYA, ke bawah)
      ▲▲▲▲▲▲▲▲▲                ▲
      sisi DIKUNCI               sisi BEBAS (menerima beban)
      ke rangka/dasar            dipasang ke landasan pukul
     ═════════════         (beri celah ± 2 mm di bawahnya)
```

1. **Satu ujung dibaut mati ke rangka**, ujung lain dibaut ke landasan pukul. Tengah batang (bagian berlubang / strain gauge) harus **bebas melentur**, tidak boleh menempel ke apa pun.
2. **Panah di badan load cell menunjuk searah gaya pukulan** (ke bawah).
3. Pakai **spacer/ring** di bawah baut kedua ujung, sehingga hanya bidang baut yang menempel dan tengah batang punya celah.
4. Beri **pembatas (stopper)** di bawah landasan ± 2 mm. Pukulan keras tidak boleh melenturkan load cell melebihi kapasitasnya, karena load cell bisa rusak permanen.
5. Pasang **karet/peredam tipis** di atas landasan pukul agar puncak pukulan tidak terlalu tajam dan lebih mudah terbaca.

**Load cell tipe S:** baut atas ke landasan pukul, baut bawah ke dasar. Gaya harus lurus segaris dengan sumbu S (tekan/tarik), tidak menyamping.

### 6.2 Koneksi kabel load cell ↔ HX711

```
  LOAD CELL (4 kabel)              MODUL HX711
  ┌──────────────┐               ┌───────────────┐
  │  Merah   ────┼───────────────┤ E+            │
  │  Hitam   ────┼───────────────┤ E-            │
  │  Putih   ────┼───────────────┤ A-            │
  │  Hijau   ────┼───────────────┤ A+            │
  │  (Shield)────┼──────┐        │ B- (kosong)   │
  └──────────────┘      │        │ B+ (kosong)   │
                        └────────┤ GND           │
                                 └───────────────┘
```

- Warna di atas adalah yang paling umum. **Cek label atau datasheet load cell**, karena beberapa pabrikan memakai warna lain.
- Kalau ragu, ukur dengan multimeter (load cell tidak tersambung ke apa pun):
  - Ukur hambatan semua pasangan kabel (6 pasangan).
  - Pasangan dengan hambatan **paling besar** adalah **E+ / E-** (eksitasi), misalnya ± 400 Ω atau ± 1100 Ω.
  - Pasangan berikutnya yang hambatannya sedikit lebih kecil (misalnya ± 350 Ω atau ± 1000 Ω) adalah **A+ / A-** (sinyal).
  - Pasangan campuran (E ke A) biasanya sekitar ¾ dari nilai itu.
- Kalau nilai terbaca negatif saat ditekan, **tukar A+ dan A-**. Program utama sudah memakai nilai mutlak, jadi ini tidak wajib.
- Kabel load cell sebaiknya **disolder langsung** ke HX711 atau lewat terminal sekrup, bukan kabel jumper Dupont.

### 6.3 Koneksi kabel HX711 ↔ NodeMCU V3

```
  MODUL HX711                       NODEMCU V3
  ┌───────────┐                    ┌──────────────┐
  │ VCC   ────┼────────────────────┤ 3V            │
  │ GND   ────┼────────────────────┤ G             │
  │ DT    ────┼────────────────────┤ D1 (GPIO5)    │
  │ SCK   ────┼────────────────────┤ D2 (GPIO4)    │
  └───────────┘                    └──────────────┘
     100 nF dari VCC ke GND, sedekat mungkin dengan HX711
```

| HX711 | NodeMCU V3 | Catatan |
|---|---|---|
| VCC | 3V | **Bukan 5 V.** Logika ESP8266 3,3 V |
| VDD (jika ada pin ini) | 3V | Beberapa modul punya VCC dan VDD terpisah, keduanya ke 3V |
| GND | G | |
| DT / DOUT | D1 | |
| SCK / CLK / PD_SCK | D2 | |

### 6.4 (Disarankan) Ubah HX711 ke 80 sampel/detik

Pukulan palu hanya berlangsung beberapa milidetik. Pada 10 sampel/detik (bawaan modul hijau), puncak pukulan sering tidak tertangkap.

- **Modul dengan pin RATE:** sambungkan RATE ke VCC.
- **Modul hijau biasa:** pin 15 (RATE) chip HX711 tersambung ke GND lewat jalur di PCB. Putus jalur itu dengan cutter, lalu sambungkan pin 15 ke VCC (pin 16) dengan kabel kecil.

### 6.5 Urutan tes setelah dipasang

1. Upload `firmware/Test_HX711/Test_HX711.ino`, buka Serial Monitor **9600**.
2. Pastikan muncul `HX711 terdeteksi.`
3. Tanpa beban: **Nilai** kecil (misalnya 0–15), **Selisih** naik-turun puluhan–ratusan di sekitar 0.
4. Tekan landasan dengan tangan: **Selisih** harus berubah **ribuan atau lebih**, dan **Nilai** ratusan atau lebih. Jika Nilai hanya naik sedikit di atas nilai diam (misalnya dari 10–20 menjadi 32), cek lagi pemasangan (6.1) dan kabel (6.2) sebelum lanjut.
5. Pukul landasan: **Puncak** harus naik jelas.
6. Catat **Nilai** saat diam dan **Puncak** pukulan terkuat. Angka ini sama dengan *nilai asli* di web program utama, jadi bisa dipakai untuk kalibrasi manual: **potong derau** sedikit di atas nilai diam, **pengali** = batas atas ÷ (puncak − potong derau). Lihat *Kalibrasi nilai sensor* di README.
7. Baru setelah itu upload program utama `ProMild_Hammer.ino`, lalu tekan **Kalibrasi otomatis** di web.

---

## 7. Rekomendasi panjang dan jenis kabel

| Jalur | Disarankan | Maksimal (perkiraan) | Jenis kabel |
|---|---|---|---|
| Load cell → HX711 | Kabel bawaan load cell, **tanpa sambungan** | ± 3 m | 4 inti berpelindung (shielded) |
| HX711 → NodeMCU (DT, SCK, VCC, GND) | **≤ 30 cm** | ± 1 m | Kabel sinyal AWG 24–26, DT dan SCK masing-masing dipilin dengan GND |
| NodeMCU → DIN strip LED | ≤ 50 cm | ± 1 m (lebih dari itu pakai 74AHCT125) | AWG 24, resistor 330 Ω di dekat strip |
| Daya 5 V strip LED | Sependek mungkin | — | AWG 18. Lebih dari 1 m: beri daya dari kedua ujung strip |
| NodeMCU → DFPlayer | ≤ 30 cm (satu papan) | ± 1 m | AWG 24–26 |
| DFPlayer → speaker | Bebas | ± 3 m | AWG 20–22 |

**Letak HX711:** taruh HX711 **dekat load cell**, atau di dalam box elektronik **dengan kabel load cell asli yang tidak disambung**. Bagian paling sensitif adalah jalur load cell → HX711 (sinyal hanya beberapa milivolt).

**Aturan penempatan kabel:**
- Pisahkan kabel sensor dari kabel **daya LED** dan kabel **speaker**. Kalau harus bersilangan, buat tegak lurus.
- Pelindung (shield) kabel load cell disambung ke **GND di sisi HX711 saja**.
- Semua sambungan **disolder + heatshrink**, jangan hanya dililit.
- Semua GND bertemu di **satu titik** (lihat 3.1).

**Tanda kabel bermasalah** (terlihat di `Test_HX711` atau Serial Monitor program utama):

| Gejala | Kemungkinan penyebab |
|---|---|
| `HX711 TIDAK TERDETEKSI` / `TIDAK MENGIRIM DATA` | VCC/GND/DT/SCK lepas, atau kabel HX711 → NodeMCU terlalu panjang |
| `MENTAH 0/-1` | Kabel DT lepas |
| `SATURASI` | Kabel load cell (E+/E-/A+/A-) lepas atau salah pasang |
| `MENTAH MEMBEKU` | Sinyal load cell tidak masuk (A+/A- lepas atau load cell rusak) |
| Nilai / Selisih melompat-lompat walau diam | Kabel load cell tanpa pelindung, dekat kabel daya LED, atau GND kurang baik |
| Nilai / Selisih hampir tidak berubah saat ditekan | Load cell terpasang salah (tengah batang menempel, arah panah terbalik) |
| Nilai asli hanya naik sedikit saat ditekan (misalnya diam 10–20, ditekan 32), kalibrasi otomatis memberi *SINYAL LEMAH* atau *GAGAL* | Gaya tekan tidak lewat load cell (landasan ditopang benda lain, tengah batang tidak bebas melentur) atau kabel load cell bermasalah. Normalnya nilai asli naik ratusan atau lebih saat ditekan tangan. Kalibrasi hanya memperbesar angka, derau ikut membesar |
