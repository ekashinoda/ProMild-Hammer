# Isi folder `01` di microSD

Salin folder `01` ini ke **root** microSD (FAT32, maks. 32 GB), lalu isi dengan file MP3 berikut:

| File | Kapan diputar |
|---|---|
| `001.mp3` | Musik idle (diulang selama menunggu pukulan) |
| `002.mp3` | Bunyi pukulan, mulai saat pukulan terdeteksi dan selama meteran naik |
| `003.mp3` | Hasil rendah (< 40% batas atas) |
| `004.mp3` | Hasil sedang (40–79%) |
| `005.mp3` | Hasil tinggi (80–99%) |
| `006.mp3` | Nilai penuh (kedua strip berkedip) |

`007.mp3` (dulu bip mode setting) tidak dipakai lagi karena tombol dan potensio sudah dihapus; boleh dibiarkan di SD card.

File MP3 tidak disertakan di repository. Pakai file suara milik sendiri atau yang lisensinya mengizinkan.
File `README.md` ini boleh ikut tersalin ke SD card; DFPlayer akan mengabaikannya.
