#!/usr/bin/env python3
"""
Gambar kerja pemasangan landasan ProMild Hammer (kertas A3 mendatar, satuan mm).
Ukuran diambil dari buat_laser.py, jadi selalu sama dengan file laser.

    python3 gambar_kerja.py   ->  gambar_kerja_1.svg (tampak atas + potongan)
                                  gambar_kerja_2.svg (daftar bagian + langkah)
"""
import html
import math, os, datetime
import buat_laser as L

# ------------------------------------------------- tinggi susunan (mm)
TINGGI_KAKI   = 10.0   # kaki karet / spacer M4
TEBAL_AKRILIK = 5.0
TEBAL_SENSOR  = 2.0    # ukur sensormu
TEBAL_BESI    = 1.0
TEBAL_KARET   = 5.0
CELAH_STOPPER = 0.75   # 0,5-1 mm

z_dasar0  = TINGGI_KAKI
z_dasar1  = z_dasar0 + TEBAL_AKRILIK
z_sensor0 = z_dasar1 + TEBAL_AKRILIK          # di atas spacer sudut
z_sensor1 = z_sensor0 + TEBAL_SENSOR
z_peng0   = z_sensor1 + TEBAL_AKRILIK         # di atas spacer tengah
z_land0   = z_peng0 + TEBAL_BESI
z_besi0   = z_land0 + TEBAL_AKRILIK
z_karet0  = z_besi0 + TEBAL_BESI
z_atas    = z_karet0 + TEBAL_KARET

W, H = 420, 297
o = []
def add(s): o.append(s)
def f(v): return f"{v:.2f}"

TEBAL, TIPIS = 0.5, 0.25
def garis(x1, y1, x2, y2, w=TEBAL, warna="#000", dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    add(f'<line x1="{f(x1)}" y1="{f(y1)}" x2="{f(x2)}" y2="{f(y2)}" stroke="{warna}" stroke-width="{w}"{d}/>')
def ling(x, y, r, w=TEBAL, dash=None, isi="none", warna="#000"):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(r)}" fill="{isi}" stroke="{warna}" stroke-width="{w}"{d}/>')
def kotak(x, y, w_, h_, w=TEBAL, isi="none", dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    add(f'<rect x="{f(x)}" y="{f(y)}" width="{f(w_)}" height="{f(h_)}" fill="{isi}" stroke="#000" stroke-width="{w}"{d}/>')
def teks(x, y, t, s=3.0, anchor="start", tebal=False, warna="#000", rot=0):
    b = ' font-weight="bold"' if tebal else ""
    r = f' transform="rotate({rot} {f(x)} {f(y)})"' if rot else ""
    add(f'<text x="{f(x)}" y="{f(y)}" font-size="{s}" font-family="Arial, Helvetica, sans-serif" text-anchor="{anchor}" fill="{warna}"{b}{r}>{html.escape(str(t), quote=False)}</text>')
def panah(x, y, ang, p=2.2):
    a1, a2 = math.radians(ang + 160), math.radians(ang - 160)
    add(f'<path d="M{f(x)},{f(y)} L{f(x + p*math.cos(a1))},{f(y + p*math.sin(a1))} L{f(x + p*math.cos(a2))},{f(y + p*math.sin(a2))} Z" fill="#000"/>')
def ukuran_h(x1, x2, y, t, yref1, yref2=None, s=2.8):
    yref2 = yref1 if yref2 is None else yref2
    garis(x1, yref1, x1, y + (1.5 if y > yref1 else -1.5), TIPIS)
    garis(x2, yref2, x2, y + (1.5 if y > yref2 else -1.5), TIPIS)
    garis(x1, y, x2, y, TIPIS); panah(x1, y, 180); panah(x2, y, 0)
    teks((x1 + x2) / 2, y - 1, t, s, "middle")
def ukuran_v(y1, y2, x, t, xref, s=2.8):
    garis(xref, y1, x + 1.5, y1, TIPIS); garis(xref, y2, x + 1.5, y2, TIPIS)
    garis(x, y1, x, y2, TIPIS); panah(x, y1, -90); panah(x, y2, 90)
    teks(x - 1.2, (y1 + y2) / 2, t, s, "middle", rot=-90)
def label(x, y, tx, ty, t, s=2.8, anchor="start"):
    garis(x, y, tx, ty, TIPIS); ling(x, y, 0.5, isi="#000", w=0)
    teks(tx + (1 if anchor == "start" else -1), ty + 1, t, s, anchor)
def balon(x, y, bx, by, n):
    garis(x, y, bx, by, TIPIS); ling(x, y, 0.45, isi="#000", w=0)
    ling(bx, by, 3, w=0.35, isi="#fff"); teks(bx, by + 1.1, str(n), 3.2, "middle", True)
def arsir(x, y, w_, h_, jarak=1.6, sudut=45):
    cid = f"c{len(o)}"
    add(f'<clipPath id="{cid}"><rect x="{f(x)}" y="{f(y)}" width="{f(w_)}" height="{f(h_)}"/></clipPath>')
    add(f'<g clip-path="url(#{cid})">')
    n = int((w_ + h_) / jarak) + 2
    for i in range(n):
        x0 = x - h_ + i * jarak
        if sudut == 45: garis(x0, y + h_, x0 + h_, y, 0.15)
        else:           garis(x0, y, x0 + h_, y + h_, 0.15)
    add('</g>')
    kotak(x, y, w_, h_, TEBAL)

def mulai():
    o.clear()
    add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">')
    add(f'<rect width="{W}" height="{H}" fill="#fff"/>')
    kotak(8, 8, W - 16, H - 16, 0.7)

def kop(lembar, isi):
    kx, ky, kw, kh = 252, 244, 160, 45
    kotak(kx, ky, kw, kh, 0.6)
    garis(kx, ky + 13, kx + kw, ky + 13, 0.35); garis(kx, ky + 22, kx + kw, ky + 22, 0.35)
    garis(kx + 58, ky + 13, kx + 58, ky + 22, 0.35); garis(kx + 112, ky + 13, kx + 112, ky + 22, 0.35)
    teks(kx + 3, ky + 6, "ProMild Hammer", 4.2, tebal=True)
    teks(kx + 3, ky + 11, "Gambar kerja pemasangan landasan bulat + sensor datar", 3.0)
    teks(kx + 3, ky + 18.5, "Satuan: mm   Kertas: A3", 2.8)
    teks(kx + 61, ky + 18.5, f"Tgl: {datetime.date.today():%d-%m-%Y}", 2.8)
    teks(kx + 115, ky + 18.5, f"Lembar {lembar}/2", 2.8, tebal=True)
    for i, t in enumerate(isi): teks(kx + 3, ky + 27 + i * 3.9, t, 2.5)

def simpan(nama):
    add('</svg>')
    d = os.path.dirname(os.path.abspath(__file__))
    open(os.path.join(d, nama), "w").write("\n".join(o) + "\n")

def halaman1():
  mulai()

  # ================================================== 1. TAMPAK ATAS DASAR (1:1)
  cx, cy = 114, 222
  teks(14, 152, "TAMPAK ATAS DASAR  (skala 1:1)", 4, "start", True)
  teks(14, 157, "garis putus-putus = posisi sensor & landasan di atasnya", 2.6, "start", warna="#444")
  ling(cx, cy, L.DASAR / 2)
  ling(cx, cy, L.LANDASAN / 2, TIPIS, "4 2", warna="#666")
  garis(cx - L.DASAR / 2 - 4, cy, cx + L.DASAR / 2 + 4, cy, 0.18, "#000", "8 1.5 1.5 1.5")
  garis(cx, cy - L.DASAR / 2 - 4, cx, cy + L.DASAR / 2 + 4, 0.18, "#000", "8 1.5 1.5 1.5")
  ling(cx, cy, L.R_STOPPER, 0.18, "8 1.5 1.5 1.5"); ling(cx, cy, L.R_KAKI, 0.18, "8 1.5 1.5 1.5")
  ling(cx, cy, L.D_LUBANG_MUR / 2)
  hs = L.SENSOR_LEBAR / 2; scy = cy + L.GESER_LUBANG_TENGAH   # (y SVG ke bawah: +y laser = atas)
  kotak(cx - hs, scy - hs, L.SENSOR_LEBAR, L.SENSOR_LEBAR, TIPIS, dash="3 1.5")
  for x, y in L.sudut_sensor(): ling(cx + x, cy - y, L.D_LUBANG_SUDUT / 2)
  for x, y in L.diagonal(L.R_STOPPER): ling(cx + x, cy - y, L.D_STOPPER / 2)
  for x, y in L.diagonal(L.R_KAKI): ling(cx + x, cy - y, L.D_KAKI / 2)
  for x, y in L.sumbu(L.R_BAUT_PELAT): ling(cx + x, cy - y, L.D_BAUT_PELAT / 2, TIPIS, "1.5 1", warna="#666")
  yk = -L.GESER_LUBANG_TENGAH + hs + 12
  ling(cx - 5, cy - yk, L.D_LUBANG_TIES / 2); ling(cx + 5, cy - yk, L.D_LUBANG_TIES / 2)
  # ukuran
  ukuran_v(cy - L.DASAR / 2, cy + L.DASAR / 2, cx + 96, f"Ø{L.DASAR:g} dasar", cx)
  p = L.JARAK_LUBANG_SUDUT / 2
  ukuran_h(cx - p, cx + p, cy + p + 6, f"{L.JARAK_LUBANG_SUDUT:g}", cy + p, cy + p)
  ukuran_v(cy - p, cy + p, cx - p - 6, f"{L.JARAK_LUBANG_SUDUT:g}", cx - p)
  k = L.R_STOPPER / math.sqrt(2); kk = L.R_KAKI / math.sqrt(2)
  label(cx + k, cy - k, cx + 50, cy - 44, f"4× Ø{L.D_STOPPER:g} stopper M4, PCD Ø{2*L.R_STOPPER:g}")
  label(cx + kk, cy + kk, cx + 50, cy + 48, f"4× Ø{L.D_KAKI:g} kaki M4, PCD Ø{2*L.R_KAKI:g}")
  label(cx - p, cy - p, cx - 58, cy - 44, f"4× Ø{L.D_LUBANG_SUDUT:g} baut sensor M3", anchor="end")
  label(cx + L.D_LUBANG_MUR / 2 * 0.7, cy + L.D_LUBANG_MUR / 2 * 0.7, cx + 20, cy + 9, f"Ø{L.D_LUBANG_MUR:g} lubang mur")
  label(cx - 5, cy - yk, cx - 58, cy - yk - 4, f"2× Ø{L.D_LUBANG_TIES:g} cable ties, jarak 10", anchor="end")
  label(cx - L.LANDASAN / 2 * 0.71, cy + L.LANDASAN / 2 * 0.71, cx - 58, cy + 54, f"landasan Ø{L.LANDASAN:g} (di atas)", anchor="end")
  label(cx - L.R_BAUT_PELAT, cy, cx - 66, cy - 10, f"4× Ø{L.D_BAUT_PELAT:g} baut pelat", anchor="end")
  teks(cx - 66, cy - 6.5, "(di landasan, PCD Ø%g)" % (2 * L.R_BAUT_PELAT), 2.6, "end", warna="#444")
  label(cx - hs, scy + hs, cx - 62, cy + 26, f"sensor {L.SENSOR_LEBAR:g}×{L.SENSOR_LEBAR:g}", anchor="end")
  teks(cx + 3, cy - yk - 4.5, "kabel", 2.4, warna="#444")
  # garis potong A-A (diagonal kiri-bawah ke kanan-atas)
  r_ = L.DASAR / 2 + 6
  ax1, ay1 = cx - r_ / math.sqrt(2), cy + r_ / math.sqrt(2)
  ax2, ay2 = cx + r_ / math.sqrt(2), cy - r_ / math.sqrt(2)
  garis(ax1, ay1, ax2, ay2, 0.35, "#000", "10 2 2 2")
  for (x, y) in ((ax1, ay1), (ax2, ay2)):
      garis(x, y, x - 4 / math.sqrt(2), y - 4 / math.sqrt(2), 0.6); panah(x - 4 / math.sqrt(2), y - 4 / math.sqrt(2), -135, 2.4)
      teks(x - 8, y - 5, "A", 4.5, "middle", True)

  # ================================================== 2. POTONGAN A-A (2:1)
  S = 2.0
  px, pz = 200, 128           # titik (u=0, z=0)
  X = lambda u: px + u * S
  Z = lambda z: pz - z * S
  teks(px, 16, "POTONGAN A-A  (skala 2:1)", 4, "middle", True)
  teks(px, 21, "dipotong lewat diagonal: baut sensor, stopper, kaki", 2.6, "middle", warna="#444")
  garis(X(-66), Z(0), X(66), Z(0), 0.35); teks(X(-66), Z(0) + 4, "meja", 2.6)
  rd, rl = L.DASAR / 2, L.LANDASAN / 2
  rs = L.JARAK_LUBANG_SUDUT / math.sqrt(2)             # baut sensor di diagonal
  hsd = L.SENSOR_LEBAR / 2 * math.sqrt(2)               # setengah diagonal sensor
  def bagian(u0, u1, z0, z1, arah=45):
      arsir(X(u0), Z(z1), (u1 - u0) * S, (z1 - z0) * S, 1.6 if arah == 45 else 1.2, arah)
  # dasar (dengan lubang)
  lub = sorted([(-L.R_KAKI, L.D_KAKI), (-L.R_STOPPER, L.D_STOPPER), (-rs, L.D_LUBANG_SUDUT), (0, L.D_LUBANG_MUR),
                (rs, L.D_LUBANG_SUDUT), (L.R_STOPPER, L.D_STOPPER), (L.R_KAKI, L.D_KAKI)])
  u = -rd
  for c, d in lub:
      bagian(u, c - d / 2, z_dasar0, z_dasar1); u = c + d / 2
  bagian(u, rd, z_dasar0, z_dasar1)
  # kaki
  for c in (-L.R_KAKI, L.R_KAKI):
      kotak(X(c - 4), Z(z_dasar0), 8 * S, TINGGI_KAKI * S, TEBAL, "#555")
  # spacer sudut & sensor (bingkai | lidah | bingkai)
  for c in (-rs, rs):
      for a, b in ((c - L.D_SPACER_SUDUT / 2, c - L.D_LUBANG_SUDUT / 2), (c + L.D_LUBANG_SUDUT / 2, c + L.D_SPACER_SUDUT / 2)):
          bagian(a, b, z_dasar1, z_sensor0, -45)
  lidah = L.D_SPACER_TENGAH / 2 + 3
  for a, b in ((-hsd, -rs - L.D_LUBANG_SUDUT / 2), (-rs + L.D_LUBANG_SUDUT / 2, -lidah - 2),
               (lidah + 2, rs - L.D_LUBANG_SUDUT / 2), (rs + L.D_LUBANG_SUDUT / 2, hsd)):
      kotak(X(a), Z(z_sensor1), (b - a) * S, TEBAL_SENSOR * S, TEBAL, "#9aa3ad")
  for a, b in ((-lidah, -L.D_BAUT_TENGAH / 2), (L.D_BAUT_TENGAH / 2, lidah)):
      kotak(X(a), Z(z_sensor1), (b - a) * S, TEBAL_SENSOR * S, TEBAL, "#9aa3ad")
  # spacer tengah, penguat, landasan, besi, karet
  for a, b in ((-L.D_SPACER_TENGAH / 2, -L.D_BAUT_TENGAH / 2), (L.D_BAUT_TENGAH / 2, L.D_SPACER_TENGAH / 2)):
      bagian(a, b, z_sensor1, z_peng0, -45)
  for a, b in ((-L.D_PENGUAT / 2, -L.D_BAUT_TENGAH / 2), (L.D_BAUT_TENGAH / 2, L.D_PENGUAT / 2)):
      kotak(X(a), Z(z_land0), (b - a) * S, TEBAL_BESI * S, TEBAL, "#333")
  for a, b in ((-rl, -L.D_BAUT_TENGAH / 2), (L.D_BAUT_TENGAH / 2, rl)):
      bagian(a, b, z_land0, z_besi0)
      kotak(X(a), Z(z_karet0), (b - a) * S, TEBAL_BESI * S, TEBAL, "#333")
  kotak(X(-rl + 2), Z(z_atas), (2 * rl - 4) * S, TEBAL_KARET * S, TEBAL, "#222")
  # baut tengah M3x20 (kepala di atas pelat besi, mur di bawah lidah)
  kotak(X(-2.75), Z(z_karet0 + 2), 5.5 * S, 2 * S, 0.3, "#777")
  kotak(X(-1.5), Z(z_karet0), 3 * S, (z_karet0 - (z_karet0 - 20)) * S, 0.3, "#bbb")
  kotak(X(-2.75), Z(z_sensor0), 5.5 * S, 2.4 * S, 0.3, "#777")
  # baut sensor M3x16 (kepala di atas sensor, mur di bawah dasar)
  for c in (-rs, rs):
      kotak(X(c - 2.75), Z(z_sensor1 + 2), 5.5 * S, 2 * S, 0.3, "#777")
      kotak(X(c - 1.5), Z(z_sensor1), 3 * S, 16 * S, 0.3, "#bbb")
      kotak(X(c - 2.75), Z(z_dasar0), 5.5 * S, 2.4 * S, 0.3, "#777")
  # stopper M4 (kepala di bawah dasar, mur pengunci di atas dasar, karet di ujung)
  z_stop = z_land0 - CELAH_STOPPER
  for c in (-L.R_STOPPER, L.R_STOPPER):
      kotak(X(c - 2), Z(z_stop - 1), 4 * S, (z_stop - 1 - z_dasar0 + 2.8) * S, 0.3, "#bbb")
      kotak(X(c - 3.5), Z(z_dasar0), 7 * S, 2.8 * S, 0.3, "#777")
      kotak(X(c - 3.5), Z(z_dasar1 + 3.2), 7 * S, 3.2 * S, 0.3, "#777")
      kotak(X(c - 2.5), Z(z_stop), 5 * S, 1 * S, 0.3, "#222")
  garis(X(0), Z(-1), X(0), Z(z_atas + 6), 0.18, "#000", "8 1.5 1.5 1.5")
  teks(X(0), Z(z_atas + 6) - 1.5, "▼ titik pukul", 2.8, "middle", warna="#c00")
  # balon
  B = [  # (u, z, balon_x, balon_y, nomor)
      (-55, (z_dasar0 + z_dasar1) / 2, X(-64) - 2, Z(z_dasar0) + 12, 1),
      (-rs, (z_dasar1 + z_sensor0) / 2, X(-34), Z(0) + 12, 2),
      (-hsd + 2, (z_sensor0 + z_sensor1) / 2, X(-60), Z(z_sensor1) - 14, 3),
      (L.D_SPACER_TENGAH / 2 - 1, (z_sensor1 + z_peng0) / 2, X(14), Z(0) + 12, 4),
      (L.D_PENGUAT / 2 - 1, z_land0 - 0.5, X(26), Z(z_atas) - 10, 5),
      (35, (z_land0 + z_besi0) / 2, X(40), Z(z_atas) - 10, 6),
      (44, z_karet0 + 0.5, X(54), Z(z_atas) - 10, 7),
      (-30, z_atas - 1, X(-30), Z(z_atas) - 10, 8),
      (rs, z_sensor1 + 1, X(26), Z(0) + 12, 9),
      (0, z_peng0 + 2, X(-14), Z(z_atas) - 10, 10),
      (L.R_STOPPER, z_dasar1 + 6, X(52), Z(0) + 12, 11),
      (-L.R_KAKI, TINGGI_KAKI / 2, X(-58), Z(0) + 12, 12),
  ]
  for u_, z_, bx, by, n in B: balon(X(u_), Z(z_), bx, by, n)
  # ukuran tinggi
  xr = X(rd) + 8
  ukuran_v(Z(z_land0), Z(z_stop), xr + 20, f"celah {str(CELAH_STOPPER).replace(".", ",")}", X(L.R_STOPPER + 2.5))
  ukuran_v(Z(z_karet0), Z(0), xr, f"{z_karet0:g}", X(rl))
  ukuran_v(Z(z_dasar0), Z(0), xr - 8, f"{TINGGI_KAKI:g}", X(L.R_KAKI + 4))
  ukuran_h(X(-rl), X(rl), Z(z_atas) - 22, f"Ø{L.LANDASAN:g} landasan", Z(z_karet0), Z(z_karet0))

  # keterangan nomor (detail di lembar 2)
  lx, ly = 258, 152
  teks(lx, ly, "KETERANGAN NOMOR", 3.6, tebal=True)
  nama = ["Dasar akrilik 5", "Spacer sudut akrilik", "Sensor datar", "Spacer tengah akrilik",
          "Penguat besi 1", "Landasan akrilik 5", "Pelat atas besi 1", "Karet / foam",
          "Baut sensor M3×16", "Baut tengah M3×20", "Stopper M4×25", "Kaki", "Baut pelat M3×10 (tidak tampak)"]
  for i, t in enumerate(nama):
      col, row = divmod(i, 7)
      x_, y_ = lx + 2 + col * 78, ly + 7 + row * 5.6
      ling(x_ + 2, y_ - 1, 2.3, 0.3); teks(x_ + 2, y_, str(i + 1), 2.4, "middle", True)
      teks(x_ + 6, y_, t, 2.7)
  kop(1, catatan)
  simpan("gambar_kerja_1.svg")

def halaman2():
  mulai()
  # ================================================== 3. DAFTAR BAGIAN
  tx, ty = 14, 30
  teks(tx, ty - 3, "DAFTAR BAGIAN", 3.6, tebal=True)
  kol = [10, 52, 44, 12, 104]
  hdr = ["No", "Bagian", "Bahan / ukuran", "Jml", "Keterangan"]
  rows = [
      (1, "Dasar", f"Akrilik 5, Ø{L.DASAR:g}", 1, "file akrilik_5mm"),
      (2, "Spacer sudut", f"Akrilik 5, Ø{L.D_SPACER_SUDUT:g}", 4, "di bawah 4 sudut sensor"),
      (3, "Sensor datar (load cell)", f"{L.SENSOR_LEBAR:g}×{L.SENSOR_LEBAR:g}×{TEBAL_SENSOR:g}", 1, "bingkai luar ke dasar, lidah tengah ke landasan"),
      (4, "Spacer tengah", f"Akrilik 5, Ø{L.D_SPACER_TENGAH:g}", 1, "hanya menyentuh lidah tengah"),
      (5, "Penguat tengah", f"Besi 1, Ø{L.D_PENGUAT:g}", 1, "file besi_1mm"),
      (6, "Landasan", f"Akrilik 5, Ø{L.LANDASAN:g}", 1, "tepi tidak boleh menyentuh bingkai sensor"),
      (7, "Pelat atas", f"Besi 1, Ø{L.LANDASAN:g}", 1, "ditempel double tape + 4 baut M3×10 (13)"),
      (8, "Karet / foam", f"5–10, Ø{L.LANDASAN - 4:g}", 1, "permukaan yang dipukul"),
      (9, "Baut sensor", "M3×16 + mur", 4, "kepala di atas sensor, mur di bawah dasar"),
      (10, "Baut tengah", "M3×20 + mur + ring", 1, "mur di bawah lidah, masuk lubang Ø%g" % L.D_LUBANG_MUR),
      (11, "Stopper", "M4×25 + 2 mur + karet", 4, f"setel celah {str(CELAH_STOPPER).replace(".", ",")} mm (0,5–1) ke landasan"),
      (12, "Kaki", f"karet/spacer M4 ≥{TINGGI_KAKI:g}", 4, "ruang untuk mur baut tengah"),
      (13, "Baut pelat", "M3×10 + mur", 4, "penyatu (6)+(7), tidak tampak di potongan"),
  ]
  rh = 5.6
  x = tx
  for i, w in enumerate(kol):
      kotak(x, ty, w, rh, 0.35, "#e8e8e8"); teks(x + 1.5, ty + 3.9, hdr[i], 2.8, tebal=True); x += w
  for r, row in enumerate(rows):
      x = tx; yy = ty + rh * (r + 1)
      for i, w in enumerate(kol):
          kotak(x, yy, w, rh, 0.25); teks(x + 1.5, yy + 3.9, str(row[i]), 2.6); x += w

  # ================================================== 4. LANGKAH PASANG
  sx, sy = 14, 126
  teks(sx, sy, "LANGKAH PEMASANGAN", 3.6, tebal=True)
  langkah = [
      "1. (2) di atas 4 lubang sensor (1), lalu (3) di atasnya, sisi kabel ke",
      "    tulisan \"kabel\". Kunci dengan (9). Lidah tengah harus bebas.",
      "2. Satukan (7) + (6) dengan double tape, kunci dengan (13).",
      "3. (10) dari atas: (7) → (6) → (5) → (4) → lidah (3) → mur.",
      "    Kencangkan secukupnya (akrilik bisa retak).",
      "4. Cek: landasan hanya menyentuh (4), tidak menyentuh bingkai",
      "    sensor maupun kepala (9).",
      f"5. (11) dari bawah, setel celah {str(CELAH_STOPPER).replace(".", ",")} mm (0,5–1) ke landasan, kunci mur.",
      "6. Pasang (12), lalu tempel (8). Ikat kabel ke lubang cable ties.",
      "7. Test_HX711: tekan landasan, nilai harus naik ratusan atau lebih.",
      "    Di web: Nol-kan sensor → Kalibrasi otomatis.",
  ]
  for i, t in enumerate(langkah): teks(sx + (5 if t.startswith(" ") else 0), sy + 8 + i * 6, t.strip(), 3.4)

  kop(2, catatan)
  simpan("gambar_kerja_2.svg")

catatan = [
    "Skala: tampak atas 1:1, potongan 2:1 (cetak A3 ukuran asli / 100%).",
    "Ukuran sensor masih PERKIRAAN: ukur dulu, ubah buat_laser.py,",
    "lalu jalankan buat_laser.py dan gambar_kerja.py lagi.",
    "Tinggi susunan: kaki %g + dasar %g + spacer %g + sensor %g + spacer %g" % (TINGGI_KAKI, TEBAL_AKRILIK, TEBAL_AKRILIK, TEBAL_SENSOR, TEBAL_AKRILIK),
    "+ besi %g + akrilik %g + besi %g + karet %g = %g mm." % (TEBAL_BESI, TEBAL_AKRILIK, TEBAL_BESI, TEBAL_KARET, z_atas),
]

if __name__ == "__main__":
    halaman1(); halaman2()
    print("gambar_kerja_1.svg, gambar_kerja_2.svg: A3, tinggi susunan %g mm" % z_atas)
