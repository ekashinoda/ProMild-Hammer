# File laser cutting landasan bulat (akrilik 5 mm + besi 1 mm)

Desain landasan untuk **sensor datar** (load cell pelat persegi tipis, celah U, 4 lubang sudut), sama seperti di [docs/Pasang_Sensor_Datar.md](../../docs/Pasang_Sensor_Datar.md).

| File | Bahan | Isi | Ukuran lembar |
|---|---|---|---|
| [`akrilik_5mm.dxf`](akrilik_5mm.dxf) / [`.svg`](akrilik_5mm.svg) | Akrilik 5 mm (laser CO2) | dasar bulat Ø120, landasan bulat Ø100, 2 spacer tengah Ø9, 5 spacer sudut Ø7 | ± 235 × 120 mm |
| [`besi_1mm.dxf`](besi_1mm.dxf) / [`.svg`](besi_1mm.svg) | Pelat besi 1 mm | pelat atas bulat Ø100, penguat bulat Ø22 | ± 128 × 100 mm |

Ukuran terbesar **Ø120 mm (12 cm)**: dasar. Landasan Ø100 supaya stopper dan kaki muat di bawah/di luar landasan. Diameter bisa diubah di `buat_laser.py` (`DASAR`, `LANDASAN`); skrip menolak dasar di atas 12 cm dan memeriksa semua lubang tetap muat.

- Satuan **mm**, skala 1:1.
- Layer **POTONG** (merah) = garis potong. Layer **GRAVIR** (biru) = garis bantu posisi sensor dan tulisan; boleh dimatikan.
- Laser CO2 **tidak bisa memotong besi**. Pelat besi dipotong di jasa laser fiber, atau dipotong manual (gunting plat / gerinda) lalu dibor mengikuti gambar.

> ## ⚠ Ukur sensor dulu sebelum memotong
> Ukuran sensor di file ini adalah **perkiraan dari foto** (sisi 34 mm, jarak lubang sudut 28 mm, baut M3, lubang tengah di pusat sensor).
> Ukur sensormu dengan jangka sorong, ubah bagian **UKURAN SENSOR** di [`buat_laser.py`](buat_laser.py), lalu jalankan `python3 buat_laser.py` (Python 3 saja, tanpa library tambahan) untuk membuat ulang semua file.
>
> | Parameter | Yang diukur |
> |---|---|
> | `SENSOR_LEBAR` | Sisi pelat sensor |
> | `JARAK_LUBANG_SUDUT` | Jarak pusat ke pusat dua lubang sudut yang bersebelahan |
> | `D_LUBANG_SUDUT` | 3.4 untuk baut M3, 4.4 untuk M4 (sesuai lubang sensor) |
> | `GESER_LUBANG_TENGAH` | Jarak pusat lubang tengah dari pusat sensor (0 jika tepat di tengah) |
> | `D_BAUT_TENGAH` | Sesuai baut yang muat di lubang tengah sensor |
> | `D_SPACER_TENGAH` | Lebih kecil dari lebar lidah di sekitar lubang tengah, supaya spacer tidak menyentuh celah U |
>
> Paling aman: cetak `akrilik_5mm.svg` di kertas skala 100%, lalu tempel sensor di kotak biru dan cek apakah 4 lubangnya pas.

## Gambar kerja pemasangan

[`gambar_kerja.pdf`](gambar_kerja.pdf): 2 lembar A3, cetak ukuran asli (100%).

| Lembar | Isi |
|---|---|
| [1](gambar_kerja_1.png) | Potongan A-A skala 2:1 (semua lapisan, baut, stopper, celah 0,75 mm, tinggi total), tampak atas dasar skala 1:1 dengan ukuran lubang, keterangan nomor |
| [2](gambar_kerja_2.png) | Daftar bagian (13 item: bahan, ukuran, jumlah) dan langkah pemasangan |

![Gambar kerja lembar 1](gambar_kerja_1.png)

Dibuat oleh `gambar_kerja.py` dari ukuran di `buat_laser.py`. Setelah ukuran sensor diubah, jalankan `python3 buat_laser.py` lalu `python3 gambar_kerja.py` supaya gambar ikut berubah (PDF/PNG dibuat ulang dari SVG-nya, misalnya dengan mencetak SVG ke PDF di browser).

## Susunan (dari atas ke bawah)

```
  ▼ palu
  ═══════════════════  karet / foam 5–10 mm, Ø100 (tidak dipotong laser)
  ───────────────────  pelat besi atas Ø100, 1 mm   ┐ disatukan 4 baut M3
  ███████████████████  landasan akrilik Ø100, 5 mm  ┘ + double tape busa
         ▄▄▄           penguat besi Ø22 (1 mm)
         ▐█▌           spacer tengah akrilik Ø9 (5 mm)
   ── sensor ──        lidah tengah dibaut ke atas, bingkai luar ke bawah
   ▐▌         ▐▌       spacer sudut akrilik Ø7 (5 mm) × 4
  ███████████████████  dasar akrilik Ø120, 5 mm (lubang Ø14 di bawah lubang tengah)
   ▌  stopper M4  ▐    4 baut M4 dari bawah (lingkaran dalam), celah 0,5–1 mm ke landasan
   ▀ kaki ≥10 mm  ▀    4 kaki (lingkaran luar)
```

## Baut & bahan lain

| Barang | Jumlah | Untuk |
|---|---|---|
| Baut M3 × 16 + mur | 4 | Sensor (bingkai luar) → spacer sudut → dasar |
| Baut M3 × 20 + mur + ring | 1 | Pelat besi → landasan → penguat → spacer tengah → lidah sensor |
| Baut M3 × 10 + mur | 4 | Penyatu pelat besi dan landasan akrilik |
| Baut M4 × 25 + 2 mur | 4 | Stopper yang bisa disetel tingginya |
| Kaki karet berbaut M4 / spacer M4 ≥ 10 mm | 4 | Kaki dasar (ruang untuk mur baut tengah) |
| Karet / foam 5–10 mm, Ø100 | 1 | Lapisan atas yang dipukul |
| Karet tipis kecil | 4 | Ditempel di ujung atas stopper |
| Double tape busa tipis | secukupnya | Menempel pelat besi ke akrilik |

Ukuran panjang baut adalah perkiraan; sesuaikan dengan tebal sensormu.

## Langkah merakit

1. **Sensor ke dasar.** Letakkan spacer sudut di atas lubang sudut dasar, sensor di atasnya (sisi kabel ke arah tulisan "kabel"), lalu baut M3 × 16 dari atas, mur di bawah dasar. Lidah tengah harus menggantung bebas.
2. **Kabel sensor** diikat ke dua lubang cable ties di dasar, supaya tidak menarik sensor.
3. **Landasan.** Tempel pelat besi ke akrilik landasan dengan double tape, lalu kunci dengan 4 baut M3 × 10.
4. **Baut tengah.** Masukkan baut M3 × 20 dari atas: pelat besi → akrilik → penguat besi Ø22 → spacer tengah Ø9 → lidah sensor → mur di bawah lidah (mur masuk ke lubang Ø14 di dasar). Kencangkan secukupnya; terlalu kencang bisa meretakkan akrilik.
5. **Cek:** landasan hanya menempel pada spacer tengah. Tepinya tidak boleh menyentuh bingkai luar sensor maupun kepala baut sudut.
6. **Stopper.** Di 4 lubang lingkaran dalam dasar (yang tertutup landasan): baut M4 dari bawah dasar, mur di atas dasar sebagai pengunci. Putar sampai ujung atasnya (diberi karet tipis) berjarak **0,5–1 mm** di bawah landasan, lalu kunci murnya.
7. **Kaki** di 4 lubang lingkaran luar dasar, supaya mur baut tengah tidak menyentuh meja.
8. Tempel **karet/foam** di atas pelat besi.
9. Tes dengan `Test_HX711`: tekan landasan dengan tangan, nilai harus naik **ratusan atau lebih**. Lalu upload program utama, di web **Nol-kan sensor** → **Kalibrasi otomatis**.

## Catatan akrilik

- Akrilik getas: jangan memukul akrilik langsung tanpa besi dan karet.
- Saat mengencangkan baut, pakai ring di sisi akrilik.
- Mau lebih kuat: potong landasan akrilik **2 lembar** (10 mm) dan tumpuk, atau ganti dengan polikarbonat 5 mm (gambar sama).
