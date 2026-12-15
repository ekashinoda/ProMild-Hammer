#!/usr/bin/env python3
"""
Membuat file suara ProMild Hammer untuk microSD (folder 01/001.mp3 s.d. 006.mp3).

Semua suara dibuat dari nol dengan sintesis (gelombang sinus, kotak, segitiga
dan derau), jadi bebas dipakai tanpa urusan lisensi.

Pemakaian (butuh Python 3 + numpy, dan ffmpeg untuk membuat MP3):
    python3 buat_suara.py            -> menulis ke folder 01/ di sebelah file ini
    python3 buat_suara.py <folder>   -> menulis ke <folder>/01/

Ubah angka di bawah (tempo, nada, lama) lalu jalankan ulang untuk membuat
versi sendiri.
"""
import os
import subprocess
import sys
import tempfile
import wave

import numpy as np

SR = 44100                     # sample rate (DFPlayer mendukung 44,1 kHz)
BITRATE = "128k"
rng = np.random.default_rng(7)  # derau sama setiap kali dibuat


# ---------------------------------------------------------------------------
#  Bahan dasar
# ---------------------------------------------------------------------------
def t_(dur):
    return np.arange(int(dur * SR)) / SR


def frek(nada):
    """Nama nada -> Hz, misalnya 'A4' = 440, 'C#5', 'Bb3'."""
    nama = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}
    n = nama[nada[0]]
    i = 1
    if nada[i] == "#":
        n += 1; i += 1
    elif nada[i] == "b":
        n -= 1; i += 1
    okt = int(nada[i:])
    return 440.0 * 2 ** ((n + (okt - 4) * 12) / 12)


def osc(f, dur, bentuk="sinus"):
    """f boleh angka atau array (frekuensi berubah)."""
    n = int(dur * SR)
    f = np.broadcast_to(np.asarray(f, dtype=float), (n,))
    fase = 2 * np.pi * np.cumsum(f) / SR
    if bentuk == "sinus":
        return np.sin(fase)
    if bentuk == "kotak":
        return np.sign(np.sin(fase)) * 0.6
    if bentuk == "segitiga":
        return 2 / np.pi * np.arcsin(np.sin(fase))
    if bentuk == "gergaji":
        return 2 * ((fase / (2 * np.pi)) % 1.0) - 1
    raise ValueError(bentuk)


def selubung(n, a=0.005, d=0.08, s=0.6, r=0.05):
    """ADSR sederhana (detik), panjang n sampel."""
    a, d, r = int(a * SR), int(d * SR), int(r * SR)
    e = np.full(n, s)
    a = min(a, n); e[:a] = np.linspace(0, 1, a, endpoint=False)
    d2 = min(d, n - a)
    if d2 > 0:
        e[a:a + d2] = np.linspace(1, s, d2)
    r = min(r, n)
    if r > 0:
        e[n - r:] *= np.linspace(1, 0, r)
    return e


def not_(nada, dur, bentuk="kotak", vol=1.0, **adsr):
    if nada is None:
        return np.zeros(int(dur * SR))
    x = osc(frek(nada), dur, bentuk)
    return x * selubung(len(x), **adsr) * vol


def campur(panjang, *bagian):
    """bagian = (mulai_detik, sinyal)."""
    out = np.zeros(int(panjang * SR))
    for mulai, x in bagian:
        i = int(mulai * SR)
        j = min(len(out), i + len(x))
        out[i:j] += x[: j - i]
    return out


def urutan(nada_list, ketukan, bentuk="kotak", vol=1.0, **adsr):
    """nada_list = [(nada, jumlah_ketukan), ...] -> satu sinyal."""
    return np.concatenate([not_(n, k * ketukan, bentuk, vol, **adsr) for n, k in nada_list])


def derau(dur):
    return rng.uniform(-1, 1, int(dur * SR))


def lowpass(x, fc):
    """Filter satu kutub sederhana."""
    a = np.exp(-2 * np.pi * fc / SR)
    y = np.empty_like(x)
    acc = 0.0
    for i, v in enumerate(x):
        acc = (1 - a) * v + a * acc
        y[i] = acc
    return y


def gema(x, jeda=0.12, umpan=0.35, kali=4):
    out = np.concatenate([x, np.zeros(int(jeda * SR * kali))])
    for k in range(1, kali + 1):
        i = int(jeda * SR * k)
        out[i:i + len(x)] += x * umpan ** k
    return out


def rapikan(x, rms_db=-15.0, fade=0.01, puncak_db=-1.0):
    """Samakan kerasnya (RMS) semua file, puncak dibatasi, dan fade pendek
    di awal/akhir (tanpa bunyi klik)."""
    x = x - np.mean(x)
    f = int(fade * SR)
    x[:f] *= np.linspace(0, 1, f)
    x[-f:] *= np.linspace(1, 0, f)
    x = x * 10 ** (rms_db / 20) / (np.sqrt(np.mean(x ** 2)) + 1e-9)
    puncak = np.max(np.abs(x))
    batas = 10 ** (puncak_db / 20)
    return x * (batas / puncak) if puncak > batas else x


# ---------------------------------------------------------------------------
#  001 - Musik idle (diulang terus saat menunggu pukulan)
#  16 detik, 120 BPM, 8 birama. Ujungnya menyambung ke awal (loop mulus).
# ---------------------------------------------------------------------------
def musik_idle():
    bpm = 120
    k = 60 / bpm                      # satu ketukan = 0,5 dtk
    akor = [("C", "E", "G"), ("A", "C", "E"), ("F", "A", "C"), ("G", "B", "D")] * 2
    bass_akar = ["C3", "A2", "F2", "G2"] * 2
    panjang = 8 * 4 * k
    bag = []
    for b, (akr, akar) in enumerate(zip(akor, bass_akar)):
        t0 = b * 4 * k
        # bass: akar - kelima bergantian per setengah ketukan
        kelima = {"C3": "G2", "A2": "E2", "F2": "C3", "G2": "D3"}[akar]
        for i in range(8):
            n = akar if i % 2 == 0 else kelima
            bag.append((t0 + i * k / 2, not_(n, k / 2 * 0.9, "segitiga", 0.55, d=0.05, s=0.7)))
        # arpeggio cepat (seperdelapan belas)
        nada_arp = [akr[0] + "4", akr[1] + "4", akr[2] + "4", akr[0] + "5"]
        for i in range(16):
            n = nada_arp[[0, 1, 2, 3, 2, 1, 2, 3][i % 8]]
            bag.append((t0 + i * k / 4, not_(n, k / 4 * 0.8, "kotak", 0.12, d=0.03, s=0.3, r=0.02)))
        # ketukan: kick tiap ketukan, hi-hat di sela
        for i in range(4):
            tk = t_(0.12)
            kick = np.sin(2 * np.pi * np.cumsum(120 * np.exp(-tk * 30) + 45) / SR) * np.exp(-tk * 25)
            bag.append((t0 + i * k, kick * 0.6))
            hat = lowpass(derau(0.04), 9000) - lowpass(derau(0.04), 3000)
            bag.append((t0 + i * k + k / 2, hat * np.exp(-t_(0.04) * 80) * 0.25))
    # melodi (2 x 4 birama, frase kedua berakhir lain)
    m1 = [("E5", 1), ("G5", 1), ("C6", 1.5), ("G5", 0.5),
          ("A5", 1), ("E5", 1), ("C5", 2),
          ("F5", 1), ("A5", 1), ("C6", 1), ("A5", 1),
          ("G5", 1.5), ("F5", 0.5), ("D5", 2)]
    m2 = [("E5", 1), ("G5", 1), ("C6", 1.5), ("E6", 0.5),
          ("D6", 1), ("C6", 1), ("A5", 2),
          ("F5", 1), ("A5", 1), ("C6", 1), ("D6", 1),
          ("B5", 1), ("G5", 1), ("D5", 2)]
    mel = urutan(m1 + m2, k, "kotak", 0.22, a=0.01, d=0.1, s=0.5, r=0.06)
    bag.append((0, mel))
    x = campur(panjang, *bag)
    return rapikan(x, -18.0, fade=0.003)   # musik latar sedikit lebih pelan


# ---------------------------------------------------------------------------
#  002 - Bunyi pukulan: "DUG!" lalu nada naik selama meteran naik (± 3 dtk)
# ---------------------------------------------------------------------------
def bunyi_pukulan():
    dur = 3.0
    t = t_(0.6)
    # dentuman: nada turun cepat 160 -> 45 Hz + derau tumbukan
    f = 45 + 115 * np.exp(-t * 18)
    dug = osc(f, 0.6, "sinus") * np.exp(-t * 7)
    klak = lowpass(derau(0.6), 2500) * np.exp(-t * 40) * 1.5
    dentum = np.tanh((dug + klak) * 2.5)
    # nada naik: gergaji disaring, 150 -> 1100 Hz, dengan "tik" tiap 0,1 dtk
    tn = t_(2.6)
    fn = 150 * (1100 / 150) ** (tn / 2.6)
    naik = (osc(fn, 2.6, "kotak") * 0.5 + osc(fn * 2, 2.6, "segitiga") * 0.3)
    naik *= np.minimum(1, tn / 0.1) * np.linspace(0.5, 1.0, len(tn))
    tik = np.zeros(len(tn))
    for i in range(26):
        j = int(i * 0.1 * SR)
        n = min(len(tik) - j, int(0.015 * SR))
        tik[j:j + n] += np.sin(2 * np.pi * 2500 * t_(0.015)[:n]) * np.exp(-t_(0.015)[:n] * 300)
    x = campur(dur, (0, dentum * 1.0), (0.25, naik * 0.35 + tik * 0.3))
    return rapikan(x)


# ---------------------------------------------------------------------------
#  003 - Hasil rendah: tiga nada turun "wah-wah-wahhh" (± 2 dtk)
# ---------------------------------------------------------------------------
def hasil_rendah():
    k = 0.35
    bag = []
    for i, n in enumerate(["G4", "F#4", "F4"]):
        bag.append((i * k, not_(n, k * 0.95, "gergaji", 0.5, a=0.02, d=0.1, s=0.8, r=0.05)))
    # nada terakhir panjang dengan vibrato
    tl = t_(1.0)
    f = frek("E4") * (1 + 0.012 * np.sin(2 * np.pi * 6 * tl)) * (1 - 0.03 * tl)
    akhir = osc(f, 1.0, "gergaji") * selubung(len(tl), a=0.02, d=0.2, s=0.8, r=0.4) * 0.5
    bag.append((3 * k, akhir))
    x = lowpass(campur(2.1, *bag), 1800)
    return rapikan(x)


# ---------------------------------------------------------------------------
#  004 - Hasil sedang: "ting-ting" naik + arpeggio singkat (± 2 dtk)
# ---------------------------------------------------------------------------
def hasil_sedang():
    def lonceng(nada, dur, vol):
        t = t_(dur)
        f0 = frek(nada)
        x = (np.sin(2 * np.pi * f0 * t) + 0.4 * np.sin(2 * np.pi * f0 * 2.76 * t) * np.exp(-t * 6))
        return x * np.exp(-t * 3.5) * vol
    bag = [(0.0, lonceng("E5", 1.0, 0.6)), (0.18, lonceng("A5", 1.0, 0.6))]
    for i, n in enumerate(["A4", "C#5", "E5", "A5"]):
        bag.append((0.45 + i * 0.09, not_(n, 0.12, "kotak", 0.18, d=0.05, s=0.4, r=0.03)))
    bag.append((0.85, lonceng("C#6", 1.2, 0.45)))
    return rapikan(gema(campur(2.0, *bag), 0.15, 0.25, 3)[: int(2.2 * SR)])


# ---------------------------------------------------------------------------
#  005 - Hasil tinggi: fanfare pendek (± 2,5 dtk)
# ---------------------------------------------------------------------------
def hasil_tinggi():
    k = 0.13
    tiup = [("G4", 1), ("C5", 1), ("E5", 1), ("G5", 2), ("E5", 1), ("G5", 6)]
    lead = urutan(tiup, k, "kotak", 0.35, a=0.01, d=0.06, s=0.7, r=0.04)
    harmoni = urutan([("E4", 1), ("G4", 1), ("C5", 1), ("E5", 2), ("C5", 1), ("E5", 6)], k, "gergaji", 0.18,
                     a=0.01, d=0.06, s=0.7, r=0.04)
    bass = not_("C3", 12 * k + 0.6, "segitiga", 0.5, a=0.01, d=0.2, s=0.6, r=0.4)
    simbal = lowpass(derau(1.2), 12000) - lowpass(derau(1.2), 4000)
    simbal *= np.exp(-t_(1.2) * 3.5) * 0.35
    x = campur(2.5, (0, lead), (0, harmoni), (6 * k, bass), (6 * k, simbal))
    return rapikan(gema(x, 0.11, 0.25, 3)[: int(2.6 * SR)])


# ---------------------------------------------------------------------------
#  006 - Nilai penuh: fanfare kemenangan + lonceng + sorak (± 6 dtk)
# ---------------------------------------------------------------------------
def nilai_penuh():
    k = 0.14
    tema = [("C5", 1), ("C5", 1), ("C5", 1), ("C5", 3), ("Ab4", 3), ("Bb4", 3),
            ("C5", 2), ("Bb4", 1), ("C5", 9)]
    lead = urutan(tema, k, "kotak", 0.32, a=0.01, d=0.05, s=0.75, r=0.04)
    harm = urutan([("G4", 1), ("G4", 1), ("G4", 1), ("G4", 3), ("Eb4", 3), ("F4", 3),
                   ("G4", 2), ("F4", 1), ("G4", 9)], k, "gergaji", 0.16, a=0.01, d=0.05, s=0.75, r=0.04)
    bassn = urutan([("C3", 6), ("Ab2", 3), ("Bb2", 3), ("C3", 12)], k, "segitiga", 0.5,
                   a=0.01, d=0.1, s=0.8, r=0.1)
    total = 6.2
    bag = [(0, lead), (0, harm), (0, bassn)]
    # gemuruh drum di bagian akhir
    for i in range(12):
        tk = t_(0.1)
        bag.append((12 * k + i * 0.07, lowpass(derau(0.1), 800) * np.exp(-tk * 30) * (0.4 + i * 0.05)))
    # lonceng naik setelah tema
    mulai = 24 * k
    for i, n in enumerate(["C6", "E6", "G6", "C7", "G6", "C7", "E7"]):
        tl = t_(1.2)
        f0 = frek(n)
        bel = (np.sin(2 * np.pi * f0 * tl) + 0.3 * np.sin(2 * np.pi * f0 * 2.76 * tl)) * np.exp(-tl * 4)
        bag.append((mulai + i * 0.12, bel * 0.22))
    # sorak penonton: derau pita lebar yang naik lalu meredup
    ts = t_(total - 12 * k)
    sorak = lowpass(derau(len(ts) / SR), 3000) - lowpass(derau(len(ts) / SR), 400)
    env = np.minimum(1, ts / 0.6) * np.clip((len(ts) / SR - ts) / 1.8, 0, 1)
    getar = 1 + 0.3 * np.sin(2 * np.pi * 3.1 * ts) * np.sin(2 * np.pi * 0.7 * ts)
    bag.append((12 * k, sorak * env * getar * 0.5))
    x = campur(total, *bag)
    return rapikan(gema(x, 0.13, 0.22, 3)[: int(total * SR)])


# ---------------------------------------------------------------------------
#  Tulis MP3
# ---------------------------------------------------------------------------
def tulis_mp3(x, path):
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        wav = f.name
    try:
        with wave.open(wav, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(SR)
            w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())
        # tanpa tag/sampul (sebagian DFPlayer lambat membaca tag ID3 besar)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-map_metadata", "-1",
                        "-codec:a", "libmp3lame", "-b:a", BITRATE, "-ar", str(SR),
                        "-id3v2_version", "0", "-write_id3v1", "0", path], check=True)
    finally:
        os.remove(wav)


SUARA = [
    ("001.mp3", "Musik idle", musik_idle),
    ("002.mp3", "Bunyi pukulan", bunyi_pukulan),
    ("003.mp3", "Hasil rendah", hasil_rendah),
    ("004.mp3", "Hasil sedang", hasil_sedang),
    ("005.mp3", "Hasil tinggi", hasil_tinggi),
    ("006.mp3", "Nilai penuh", nilai_penuh),
]

if __name__ == "__main__":
    dasar = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    folder = os.path.join(dasar, "01")
    os.makedirs(folder, exist_ok=True)
    for nama, ket, fungsi in SUARA:
        x = fungsi()
        tulis_mp3(x, os.path.join(folder, nama))
        print(f"{nama}  {ket:14s} {len(x) / SR:5.1f} dtk")
    print("Selesai:", folder)
