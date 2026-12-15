# Isi folder `01` di microSD

Salin folder `01` ini ke **root** microSD (FAT32, maks. 32 GB). File MP3-nya sudah tersedia di folder ini:

| File | Kapan diputar | Isi suara | Lama |
|---|---|---|---|
| `001.mp3` | Musik idle (diulang selama menunggu pukulan) | Musik arcade 120 BPM, ujungnya menyambung ke awal | 16 dtk |
| `002.mp3` | Bunyi pukulan, mulai saat pukulan terdeteksi dan selama meteran naik | "DUG!" lalu nada naik dengan bunyi tik | 3 dtk |
| `003.mp3` | Hasil rendah (< 40% batas atas) | Tiga nada turun "wah-wah-wahhh" | 2,1 dtk |
| `004.mp3` | Hasil sedang (40–79%) | Lonceng "ting-ting" dan arpeggio singkat | 2,2 dtk |
| `005.mp3` | Hasil tinggi (80–99%) | Fanfare pendek dan simbal | 2,6 dtk |
| `006.mp3` | Nilai penuh (kedua strip berkedip) | Fanfare kemenangan, lonceng, dan sorak penonton | 6,2 dtk |

Format: MP3 128 kbps, 44,1 kHz, mono, tanpa tag ID3. Kerasnya sudah disamakan; musik idle dibuat sedikit lebih pelan sebagai latar.

Semua suara dibuat dari nol oleh [`../buat_suara.py`](../buat_suara.py) (sintesis gelombang, tanpa sampel dari luar), jadi bebas dipakai.
Untuk membuat ulang atau mengubah nada, tempo, atau lamanya: edit skrip itu lalu jalankan `python3 buat_suara.py` (butuh Python 3, numpy, dan ffmpeg).

Mau pakai suara sendiri? Ganti file-nya dengan nama yang sama (`001.mp3` s.d. `006.mp3`), atau tambahkan file baru (`007.mp3`, `008.mp3`, dan seterusnya, maksimal `255.mp3`) lalu pilih nomornya di web, kartu **Suara**. Tombol ▶ di web memutar file untuk dicoba.

Cara menyalin ke microSD:
1. Format microSD sebagai **FAT32**.
2. Salin **folder** `01` (bukan hanya isinya) ke root microSD, jadi jalurnya `01/001.mp3`, `01/002.mp3`, dan seterusnya.
3. Salin file satu per satu sesuai urutan nomor jika DFPlayer memutar file yang salah. Beberapa modul DFPlayer mengikuti urutan salin, bukan nama file.

`007.mp3` dari versi lama (bip mode setting) tidak dipakai bawaan. Nomornya boleh dipakai untuk lagu sendiri.
File `README.md` ini boleh ikut tersalin ke SD card; DFPlayer akan mengabaikannya.
