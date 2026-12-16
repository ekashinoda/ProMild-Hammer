#!/usr/bin/env python3
"""
Pembuat file laser cutting landasan BULAT ProMild Hammer (sensor datar /
load cell pelat persegi tipis). Dasar maksimal diameter 12 cm. Hanya butuh Python 3, tanpa library tambahan.

    python3 buat_laser.py

Hasil (di folder yang sama):
    akrilik_5mm.dxf / .svg   dasar, landasan, spacer      (laser CO2)
    besi_1mm.dxf / .svg      pelat atas & penguat tengah  (laser fiber / potong manual)

Layer:
    POTONG (merah)   garis potong
    GRAVIR (biru)    garis bantu posisi sensor + tulisan; matikan jika tidak perlu

Semua ukuran dalam mm. Titik (0, 0) = pusat LUBANG TENGAH sensor (lidah),
karena di situlah gaya pukulan masuk; landasan dipusatkan di titik ini.

>>> UKUR SENSORMU DULU dan sesuaikan bagian "UKURAN SENSOR" di bawah. <<<
"""
import math, os

# ---------------------------------------------------------------- UKURAN SENSOR
SENSOR_LEBAR        = 34.0  # sisi pelat sensor (persegi)
JARAK_LUBANG_SUDUT  = 28.0  # jarak pusat ke pusat 2 lubang sudut yang bersebelahan
D_LUBANG_SUDUT      = 3.4   # lubang sudut di dasar (3.4 = baut M3)
GESER_LUBANG_TENGAH = 0.0   # jarak pusat lubang tengah dari pusat sensor (+ = ke arah sisi kabel)
D_BAUT_TENGAH       = 3.4   # lubang baut tengah di landasan & pelat besi (3.4 = M3, 4.4 = M4)

# ---------------------------------------------------------------- UKURAN ALAT (bulat)
DASAR          = 120.0  # diameter dasar (maksimal 12 cm)
LANDASAN       = 100.0  # diameter landasan (akrilik & besi sama)
D_LUBANG_MUR   = 14.0   # lubang tembus di dasar, di bawah lubang tengah (ruang mur & ujung baut)
R_STOPPER      = 40.0   # 4 stopper pada jari-jari ini, arah diagonal (45, 135, 225, 315 derajat)
D_STOPPER      = 4.3    # baut M4 sebagai stopper yang bisa disetel
R_KAKI         = 52.0   # 4 kaki pada jari-jari ini, arah diagonal
D_KAKI         = 4.3    # baut M4 / kaki karet berbaut
R_BAUT_PELAT   = 43.0   # 4 baut penyatu besi + akrilik landasan, arah atas/bawah/kiri/kanan
D_BAUT_PELAT   = 3.4    # M3
D_SPACER_TENGAH = 9.0   # cincin akrilik di atas lidah tengah (harus muat di lidah, tidak menyentuh celah U)
D_SPACER_SUDUT  = 7.0   # cincin akrilik di bawah 4 sudut sensor
JUMLAH_CADANGAN = 1     # cadangan spacer tiap jenis
D_PENGUAT       = 22.0  # pelat besi bulat penguat di bawah akrilik, di lubang tengah
D_LUBANG_TIES   = 3.2   # 2 lubang cable ties di sisi kabel sensor
JARAK_KERTAS    = 6.0   # jarak antar bagian di lembar potong

# ============================================================= alat gambar 2D
class Gambar:
    def __init__(self):
        self.el = []   # (layer, jenis, data)
    def garis(self, x1, y1, x2, y2, layer="POTONG"):
        self.el.append((layer, "garis", (x1, y1, x2, y2)))
    def lingkaran(self, x, y, d, layer="POTONG"):
        self.el.append((layer, "lingkaran", (x, y, d / 2)))
    def busur(self, x, y, r, a1, a2, layer="POTONG"):   # derajat, berlawanan jarum jam
        self.el.append((layer, "busur", (x, y, r, a1, a2)))
    def teks(self, x, y, t, h=4, layer="GRAVIR"):
        self.el.append((layer, "teks", (x, y, t, h)))
    def kotak_bulat(self, cx, cy, w, h, r, layer="POTONG"):
        x0, y0, x1, y1 = cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2
        if r <= 0:
            for a, b in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
                self.garis(*a, *b, layer=layer)
            return
        self.garis(x0 + r, y0, x1 - r, y0, layer); self.garis(x1, y0 + r, x1, y1 - r, layer)
        self.garis(x1 - r, y1, x0 + r, y1, layer); self.garis(x0, y1 - r, x0, y0 + r, layer)
        self.busur(x1 - r, y0 + r, r, 270, 360, layer); self.busur(x1 - r, y1 - r, r, 0, 90, layer)
        self.busur(x0 + r, y1 - r, r, 90, 180, layer);  self.busur(x0 + r, y0 + r, r, 180, 270, layer)
    def batas(self):
        xs, ys = [], []
        for _, j, d in self.el:
            if j == "garis": xs += [d[0], d[2]]; ys += [d[1], d[3]]
            elif j in ("lingkaran", "busur"): xs += [d[0] - d[2], d[0] + d[2]]; ys += [d[1] - d[2], d[1] + d[2]]
        return min(xs), min(ys), max(xs), max(ys)

    def simpan_dxf(self, nama):
        # DXF R12 sederhana (LINE, CIRCLE, ARC, TEXT): terbaca hampir semua software laser.
        warna = {"POTONG": 1, "GRAVIR": 5}
        o = ["0", "SECTION", "2", "HEADER", "9", "$INSUNITS", "70", "4", "0", "ENDSEC",
             "0", "SECTION", "2", "TABLES", "0", "TABLE", "2", "LAYER", "70", str(len(warna))]
        for n, c in warna.items():
            o += ["0", "LAYER", "2", n, "70", "0", "62", str(c), "6", "CONTINUOUS"]
        o += ["0", "ENDTAB", "0", "ENDSEC", "0", "SECTION", "2", "ENTITIES"]
        f = lambda v: f"{v:.4f}"
        for ly, j, d in self.el:
            if j == "garis":
                o += ["0", "LINE", "8", ly, "10", f(d[0]), "20", f(d[1]), "30", "0", "11", f(d[2]), "21", f(d[3]), "31", "0"]
            elif j == "lingkaran":
                o += ["0", "CIRCLE", "8", ly, "10", f(d[0]), "20", f(d[1]), "30", "0", "40", f(d[2])]
            elif j == "busur":
                o += ["0", "ARC", "8", ly, "10", f(d[0]), "20", f(d[1]), "30", "0", "40", f(d[2]), "50", f(d[3]), "51", f(d[4])]
            elif j == "teks":
                o += ["0", "TEXT", "8", ly, "10", f(d[0]), "20", f(d[1]), "30", "0", "40", f(d[3]), "1", d[2]]
        o += ["0", "ENDSEC", "0", "EOF"]
        open(nama, "w").write("\n".join(o) + "\n")

    def simpan_svg(self, nama):
        x0, y0, x1, y1 = self.batas()
        m = 2
        W, H = x1 - x0 + 2 * m, y1 - y0 + 2 * m
        Y = lambda y: y1 + m - y          # SVG: sumbu y ke bawah
        X = lambda x: x - x0 + m
        warna = {"POTONG": "#FF0000", "GRAVIR": "#0000FF"}
        s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.3f}mm" height="{H:.3f}mm" viewBox="0 0 {W:.3f} {H:.3f}">']
        for ly in ("GRAVIR", "POTONG"):
            s.append(f'<g id="{ly}" fill="none" stroke="{warna[ly]}" stroke-width="0.1">')
            for l, j, d in self.el:
                if l != ly: continue
                if j == "garis":
                    s.append(f'<line x1="{X(d[0]):.3f}" y1="{Y(d[1]):.3f}" x2="{X(d[2]):.3f}" y2="{Y(d[3]):.3f}"/>')
                elif j == "lingkaran":
                    s.append(f'<circle cx="{X(d[0]):.3f}" cy="{Y(d[1]):.3f}" r="{d[2]:.3f}"/>')
                elif j == "busur":
                    cx, cy, r, a1, a2 = d
                    p1 = (cx + r * math.cos(math.radians(a1)), cy + r * math.sin(math.radians(a1)))
                    p2 = (cx + r * math.cos(math.radians(a2)), cy + r * math.sin(math.radians(a2)))
                    besar = 1 if (a2 - a1) % 360 > 180 else 0
                    s.append(f'<path d="M{X(p1[0]):.3f},{Y(p1[1]):.3f} A{r:.3f},{r:.3f} 0 {besar} 0 {X(p2[0]):.3f},{Y(p2[1]):.3f}"/>')
                elif j == "teks":
                    s.append(f'<text x="{X(d[0]):.3f}" y="{Y(d[1]):.3f}" font-size="{d[3]}" font-family="Arial" fill="{warna[ly]}" stroke="none">{d[2]}</text>')
            s.append("</g>")
        s.append("</svg>")
        open(nama, "w").write("\n".join(s) + "\n")

# ============================================================= bagian-bagian
def sudut_sensor():
    """Pusat 4 lubang sudut sensor, relatif ke lubang tengah (0,0)."""
    h = JARAK_LUBANG_SUDUT / 2
    cy = -GESER_LUBANG_TENGAH     # pusat sensor
    return [(sx * h, cy + sy * h) for sx in (-1, 1) for sy in (-1, 1)]

def diagonal(r):
    k = r / math.sqrt(2)
    return [(sx * k, sy * k) for sx in (-1, 1) for sy in (-1, 1)]

def sumbu(r):
    return [(r, 0), (-r, 0), (0, r), (0, -r)]

def dasar(g, ox, oy):
    g.lingkaran(ox, oy, DASAR)
    for x, y in sudut_sensor():
        g.lingkaran(ox + x, oy + y, D_LUBANG_SUDUT)
    g.lingkaran(ox, oy, D_LUBANG_MUR)
    for x, y in diagonal(R_STOPPER):
        g.lingkaran(ox + x, oy + y, D_STOPPER)
    for x, y in diagonal(R_KAKI):
        g.lingkaran(ox + x, oy + y, D_KAKI)
    # cable ties di sisi kabel (+y)
    yk = oy - GESER_LUBANG_TENGAH + SENSOR_LEBAR / 2 + 12
    g.lingkaran(ox - 5, yk, D_LUBANG_TIES); g.lingkaran(ox + 5, yk, D_LUBANG_TIES)
    # bantu posisi sensor (gravir)
    g.kotak_bulat(ox, oy - GESER_LUBANG_TENGAH, SENSOR_LEBAR, SENSOR_LEBAR, 0, layer="GRAVIR")
    g.teks(ox - 9, yk + 4, "kabel", 3.5)
    g.teks(ox - 22, oy - 42, "ProMild Hammer - dasar", 4)

def landasan(g, ox, oy, judul):
    g.lingkaran(ox, oy, LANDASAN)
    g.lingkaran(ox, oy, D_BAUT_TENGAH)
    for x, y in sumbu(R_BAUT_PELAT):
        g.lingkaran(ox + x, oy + y, D_BAUT_PELAT)
    g.teks(ox - 16, oy - 30, judul, 4)

def cincin(g, x, y, d_luar, d_dalam):
    g.lingkaran(x, y, d_luar); g.lingkaran(x, y, d_dalam)

def cek_ukuran():
    salah = []
    r_sudut = max(math.hypot(x, y) for x, y in sudut_sensor())
    if D_SPACER_TENGAH / 2 + 1 > r_sudut - D_LUBANG_SUDUT:
        salah.append("spacer tengah terlalu besar dibanding jarak ke lubang sudut")
    if D_PENGUAT / 2 + 3 > r_sudut:
        salah.append("penguat besi bisa menyentuh kepala baut sudut: kecilkan D_PENGUAT")
    if DASAR > 120:
        salah.append("dasar lebih dari 12 cm")
    h = SENSOR_LEBAR / 2
    r_sensor = math.hypot(h, h + abs(GESER_LUBANG_TENGAH))     # sudut sensor terjauh dari (0,0)
    if R_STOPPER + D_STOPPER / 2 + 2 > LANDASAN / 2:
        salah.append("stopper tidak di bawah landasan: kecilkan R_STOPPER")
    if R_STOPPER - D_STOPPER / 2 < r_sensor + 3:
        salah.append("stopper terlalu dekat sensor: besarkan R_STOPPER atau LANDASAN")
    if R_KAKI + D_KAKI / 2 + 2 > DASAR / 2:
        salah.append("kaki terlalu dekat tepi dasar")
    if R_KAKI - R_STOPPER < D_KAKI + 3:
        salah.append("kaki terlalu dekat stopper")
    if R_BAUT_PELAT + D_BAUT_PELAT / 2 + 3 > LANDASAN / 2:
        salah.append("baut pelat terlalu dekat tepi landasan")
    yk = -GESER_LUBANG_TENGAH + h + 12
    if yk + 6 > DASAR / 2:
        salah.append("lubang cable ties di luar dasar")
    if D_LUBANG_MUR / 2 + 1 > r_sudut - D_LUBANG_SUDUT / 2:
        salah.append("lubang mur terlalu besar: kena lubang sudut")
    return salah

def main():
    salah = cek_ukuran()
    if salah:
        raise SystemExit("UKURAN TIDAK COCOK:\n - " + "\n - ".join(salah))
    d = os.path.dirname(os.path.abspath(__file__))
    j = JARAK_KERTAS

    a = Gambar()                                   # ---- akrilik 5 mm
    dasar(a, DASAR / 2, DASAR / 2)
    lx = DASAR + j + LANDASAN / 2
    landasan(a, lx, DASAR - LANDASAN / 2, "landasan akrilik")
    # spacer di bawah landasan
    y = 0
    n_t, n_s = 1 + JUMLAH_CADANGAN, 4 + JUMLAH_CADANGAN
    x = DASAR + j + LANDASAN / 2 - 30 + D_SPACER_TENGAH / 2
    for i in range(n_t):
        cincin(a, x, y + D_SPACER_TENGAH / 2, D_SPACER_TENGAH, D_BAUT_TENGAH); x += D_SPACER_TENGAH + j
    for i in range(n_s):
        cincin(a, x + D_SPACER_SUDUT / 2 - D_SPACER_TENGAH / 2, y + D_SPACER_SUDUT / 2, D_SPACER_SUDUT, D_LUBANG_SUDUT); x += D_SPACER_SUDUT + j
    a.simpan_dxf(os.path.join(d, "akrilik_5mm.dxf")); a.simpan_svg(os.path.join(d, "akrilik_5mm.svg"))

    b = Gambar()                                   # ---- besi 1 mm
    landasan(b, LANDASAN / 2, LANDASAN / 2, "pelat besi atas")
    cincin(b, LANDASAN + j + D_PENGUAT / 2, D_PENGUAT / 2, D_PENGUAT, D_BAUT_TENGAH)
    b.simpan_dxf(os.path.join(d, "besi_1mm.dxf")); b.simpan_svg(os.path.join(d, "besi_1mm.svg"))

    for g, n in ((a, "akrilik_5mm"), (b, "besi_1mm")):
        x0, y0, x1, y1 = g.batas()
        print(f"{n}: {x1 - x0:.0f} x {y1 - y0:.0f} mm")

if __name__ == "__main__":
    main()
