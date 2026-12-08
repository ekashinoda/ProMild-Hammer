/*
 * =====================================================================
 *  TEST HX711 + LOAD CELL  (ProMild Hammer)
 * =====================================================================
 *  Sketch terpisah khusus untuk mengetes sensor. Tidak memakai LED,
 *  DFPlayer, maupun WiFi.
 *
 *  Board    : NodeMCU V3 -> Arduino IDE: "NodeMCU 1.0 (ESP-12E Module)"
 *  Library  : HX711 (oleh Bogdan Necula / bogde)
 *  Wiring   : sama dengan program utama
 *               HX711 DT/DOUT -> D1
 *               HX711 SCK     -> D2
 *               HX711 VCC     -> 3V3,  GND -> G
 *             Load cell -> HX711: Merah E+, Hitam E-, Putih A-, Hijau A+
 *             (cara pasang lengkap: docs/BOM_dan_Wiring.md bagian 6 & 7)
 *
 *  CARA PAKAI
 *    1. Upload, buka Serial Monitor 9600 (line ending: "Newline").
 *    2. Saat menyala, load cell di-tare otomatis. Jangan ada beban.
 *    3. Setiap 0,2 detik tercetak satu baris:
 *         Mentah: 8423190 | Selisih: 87420 | Nilai: 12.4 | Puncak: 250.1 | Faktor: -7050.0
 *       - Mentah : angka asli dari HX711 (tanpa tare & kalibrasi)
 *       - Selisih: mentah - tare. HARUS berubah besar (ribuan) saat
 *                  load cell ditekan. Jika tidak berubah -> masalah kabel.
 *       - Nilai  : (mentah - tare) / faktor  -> sama seperti program utama
 *       - Puncak : nilai tertinggi sejak puncak di-reset
 *       - Faktor : faktor kalibrasi yang dipakai sekarang
 *
 *  PERINTAH (ketik lalu Enter)
 *    t         tare (nol-kan) ulang. Landasan harus diam tanpa beban.
 *    p         reset nilai puncak
 *    +  / -    faktor kalibrasi naik / turun 10
 *    ++ / --   faktor kalibrasi naik / turun 100
 *    k 500     kalibrasi otomatis: letakkan beban yang diketahui
 *              (contoh 500 gram) di load cell, lalu ketik "k 500".
 *              Faktor dihitung otomatis, nilai akan terbaca 500.
 *    j         jeda / lanjutkan tampilan baris
 *
 *  CEK MASALAH
 *    - "HX711 TIDAK TERDETEKSI" : cek kabel DT->D1, SCK->D2, VCC, GND.
 *    - Mentah selalu 0 atau -1 / 8388607 : kabel load cell (E+ E- A+ A-)
 *      lepas atau terbalik.
 *    - Nilai negatif saat ditekan : tukar kabel A+ dan A-, atau
 *      ubah tanda faktor kalibrasi.
 *    - Nilai melompat-lompat saat diam : cek GND, jauhkan dari kabel
 *      daya LED, pasang kapasitor 100 nF di VCC HX711.
 *
 *  Faktor yang didapat di sini bisa dimasukkan ke program utama
 *  (halaman web -> Faktor kalibrasi -> Simpan).
 * =====================================================================
 */

#include "HX711.h"

// --- Pin (sama dengan program utama) ---
#define LOADCELL_DOUT_PIN  D1
#define LOADCELL_SCK_PIN   D2

// --- Pengaturan ---
float faktorKalibrasi = -7050;            // nilai awal, sama dengan program utama
const unsigned long JEDA_TAMPIL_MS = 200; // jarak antar baris

HX711 scale;
float puncak = 0;
bool  tampil = true;
int   jumlahMacet = 0;   // bacaan mentah 0 / -1 berturut-turut
int   jumlahSaturasi = 0;// bacaan mentah mentok 8388607 / -8388608
int   jumlahBeku = 0;    // bacaan mentah persis sama berturut-turut
long  mentahSebelum = 0;


// Tunggu HX711 siap maksimal 'ms'. true jika siap.
bool tungguSiap(unsigned long ms) {
  unsigned long mulai = millis();
  while (!scale.is_ready()) {
    if (millis() - mulai > ms) return false;
    delay(5);
  }
  return true;
}

void tare() {
  if (!tungguSiap(1000)) {               // tanpa ini program bisa macet menunggu HX711
    Serial.println("Tare gagal: HX711 tidak terdeteksi.");
    return;
  }
  Serial.println("Tare... (jangan sentuh load cell)");
  scale.tare(20);
  puncak = 0;
  Serial.print("Offset tare: ");
  Serial.println(scale.get_offset());
}

// Kalibrasi otomatis dengan beban yang diketahui.
void kalibrasi(float beban) {
  if (beban == 0) {
    Serial.println("Beban tidak boleh 0. Contoh: k 500");
    return;
  }
  Serial.print("Kalibrasi dengan beban ");
  Serial.print(beban);
  Serial.println(" ... tahan beban tetap diam");
  if (!tungguSiap(1000)) {
    Serial.println("Gagal: HX711 tidak terdeteksi.");
    return;
  }
  float selisih = scale.get_value(20);    // rata-rata (mentah - tare)
  if (selisih == 0) {
    Serial.println("Gagal: tidak ada perubahan bacaan. Beban sudah diletakkan?");
    return;
  }
  faktorKalibrasi = selisih / beban;
  scale.set_scale(faktorKalibrasi);
  puncak = 0;
  Serial.print("Faktor kalibrasi baru: ");
  Serial.println(faktorKalibrasi, 1);
  Serial.println("Masukkan angka ini ke program utama (web -> Faktor kalibrasi).");
}

void ubahFaktor(float tambah) {
  faktorKalibrasi += tambah;
  if (faktorKalibrasi == 0) faktorKalibrasi = tambah;   // cegah pembagian nol
  scale.set_scale(faktorKalibrasi);
  Serial.print("Faktor kalibrasi: ");
  Serial.println(faktorKalibrasi, 1);
}

// Baca perintah dari Serial Monitor.
void cekPerintah() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if      (cmd == "t")  tare();
  else if (cmd == "p")  { puncak = 0; Serial.println("Puncak di-reset"); }
  else if (cmd == "+")  ubahFaktor(10);
  else if (cmd == "-")  ubahFaktor(-10);
  else if (cmd == "++") ubahFaktor(100);
  else if (cmd == "--") ubahFaktor(-100);
  else if (cmd == "j")  { tampil = !tampil; Serial.println(tampil ? "Tampilan lanjut" : "Tampilan dijeda (ketik j)"); }
  else if (cmd.startsWith("k")) kalibrasi(cmd.substring(1).toFloat());
  else {
    Serial.println("Perintah: t=tare  p=reset puncak  +/- ++/--=faktor  k <beban>=kalibrasi  j=jeda");
  }
}

void setup() {
  Serial.begin(9600);
  delay(200);
  Serial.println();
  Serial.println("=== TEST HX711 + LOAD CELL ===");

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  if (!tungguSiap(2000)) {
    Serial.println("HX711 TIDAK TERDETEKSI! Cek kabel DT->D1, SCK->D2, VCC->3V3, GND.");
  } else {
    Serial.println("HX711 terdeteksi.");
  }

  scale.set_scale(faktorKalibrasi);
  tare();
  Serial.println("Perintah: t=tare  p=reset puncak  +/- ++/--=faktor  k <beban>=kalibrasi  j=jeda");
}

void loop() {
  static unsigned long waktuAkhir = 0;
  static long  mentah = 0;
  static float nilai  = 0;
  static unsigned long waktuSiapAkhir = 0;

  cekPerintah();

  // Baca secepat HX711 siap (10 atau 80 kali/detik) agar puncak pukulan tertangkap.
  if (scale.is_ready()) {
    mentah = scale.read();
    // DT lepas -> pin mengambang -> "siap" palsu, mentah selalu 0 atau -1
    if (mentah == 0 || mentah == -1) { if (jumlahMacet < 1000) jumlahMacet++; }
    else jumlahMacet = 0;
    // Load cell lepas -> HX711 saturasi -> mentah mentok di batas 24-bit
    if (mentah >= 8388607 || mentah <= -8388608) { if (jumlahSaturasi < 1000) jumlahSaturasi++; }
    else jumlahSaturasi = 0;
    // HX711 24-bit selalu sedikit bergoyang; angka yang persis sama terus = sinyal tidak masuk
    if (mentah == mentahSebelum) { if (jumlahBeku < 1000) jumlahBeku++; }
    else jumlahBeku = 0;
    mentahSebelum = mentah;
    nilai  = (mentah - scale.get_offset()) / faktorKalibrasi;
    if (nilai > puncak) puncak = nilai;
    waktuSiapAkhir = millis();
  }

  if (millis() - waktuAkhir < JEDA_TAMPIL_MS) return;
  waktuAkhir = millis();
  if (!tampil) return;

  if (millis() - waktuSiapAkhir > 1000) {
    Serial.println("HX711 TIDAK MENGIRIM DATA - cek kabel DT/SCK/VCC/GND");
    return;
  }

  Serial.print("Mentah: ");
  Serial.print(mentah);
  Serial.print(" | Selisih: ");
  Serial.print(mentah - scale.get_offset());
  Serial.print(" | Nilai: ");
  Serial.print(nilai, 1);
  Serial.print(" | Puncak: ");
  Serial.print(puncak, 1);
  Serial.print(" | Faktor: ");
  Serial.print(faktorKalibrasi, 1);
  if (jumlahMacet >= 20) {
    Serial.print("  <-- MENTAH MACET 0/-1: kabel DT lepas atau HX711 rusak");
  } else if (jumlahSaturasi >= 20) {
    Serial.print("  <-- SATURASI: kabel load cell E+/E-/A+/A- lepas atau salah");
  } else if (jumlahBeku >= 50) {
    Serial.print("  <-- MENTAH MEMBEKU: sinyal load cell tidak masuk");
  } else if (nilai < -5) {
    Serial.print("  <-- NEGATIF: tukar kabel A+/A- atau balik tanda faktor");
  }
  Serial.println();
}
