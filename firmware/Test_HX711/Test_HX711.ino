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
 *    2. Saat menyala, titik nol diambil otomatis. Jangan ada beban.
 *    3. Setiap 0,2 detik tercetak satu baris:
 *         Nilai: 9 | Puncak: 95 | Mentah: -6081 | Selisih: 92
 *       - Nilai  : sama persis dengan "nilai asli" di web program utama
 *                  = |mentah - titik nol| / 10 (= "Nilai sensor" selama
 *                  kalibrasi masih nilai awal: potong derau 0, pengali 1)
 *       - Puncak : nilai tertinggi sejak puncak di-reset
 *       - Mentah : angka asli dari HX711
 *       - Selisih: mentah - titik nol. HARUS berubah besar (ribuan
 *                  atau lebih) saat load cell ditekan tangan. Jika hanya
 *                  sedikit -> cek pemasangan load cell & kabel.
 *
 *  PERINTAH (ketik lalu Enter)
 *    t   nol-kan ulang (landasan harus diam tanpa beban)
 *    p   reset nilai puncak
 *    j   jeda / lanjutkan tampilan baris
 *
 *  ANGKA UNTUK PENGATURAN DI WEB PROGRAM UTAMA
 *    Paling mudah: tombol "Kalibrasi otomatis" di web. Jika diatur sendiri:
 *    - Potong derau: sedikit di atas Nilai saat diam (mis. diam 10-20 -> 22)
 *    - Pengali     : batas atas / (Puncak terkuat - potong derau)
 *                    (mis. 300 / (32 - 22) = 30)
 *    - Tanpa kalibrasi (potong derau 0, pengali 1): batas bawah sedikit di
 *      atas Nilai saat diam, batas atas = Puncak pukulan terkuat.
 *
 *  CEK MASALAH
 *    - "HX711 TIDAK TERDETEKSI" : cek kabel DT->D1, SCK->D2, VCC, GND.
 *    - Mentah selalu 0 atau -1 / 8388607 : kabel load cell (E+ E- A+ A-)
 *      lepas atau terbalik.
 *    - Nilai melompat-lompat saat diam : cek GND, jauhkan dari kabel
 *      daya LED, pasang kapasitor 100 nF di VCC HX711.
 * =====================================================================
 */

#include "HX711.h"

// --- Pin (sama dengan program utama) ---
#define LOADCELL_DOUT_PIN  D1
#define LOADCELL_SCK_PIN   D2

// --- Pengaturan ---
const int PEMBAGI_SENSOR = 10;            // HARUS sama dengan program utama
const unsigned long JEDA_TAMPIL_MS = 200; // jarak antar baris

HX711 scale;
float titikNol = 0;      // bacaan mentah saat diam
long  mentah   = 0;
int   nilai    = 0;
int   puncak   = 0;
bool  tampil   = true;
int   jumlahMacet = 0;   // bacaan mentah 0 / -1 berturut-turut
int   jumlahSaturasi = 0;// bacaan mentah mentok 8388607 / -8388608
int   jumlahBeku = 0;    // bacaan mentah persis sama berturut-turut
long  mentahSebelum = 0;
unsigned long waktuDataAkhir = 0; // kapan HX711 terakhir mengirim data
bool  adaBacaan = false; // sudah ada bacaan baru sejak nol-kan


// Tunggu HX711 siap maksimal 'ms'. true jika siap.
bool tungguSiap(unsigned long ms) {
  unsigned long mulai = millis();
  while (!scale.is_ready()) {
    if (millis() - mulai > ms) return false;
    delay(5);
  }
  return true;
}

// Titik nol = rata-rata 10 bacaan saat diam.
// Tidak macet walau HX711 tidak tersambung (batas waktu 2 detik).
void nolkan() {
  Serial.println("Nol-kan... (jangan sentuh load cell)");
  long jumlah = 0;
  int  n = 0;
  unsigned long mulai = millis();
  while (n < 10 && millis() - mulai < 2000) {
    if (scale.is_ready()) {
      jumlah += scale.read();
      n++;
      waktuDataAkhir = millis();
    }
    delay(1);
  }
  if (n < 3) {
    Serial.println("Gagal: HX711 tidak terdeteksi. Cek kabel DT->D1, SCK->D2, VCC->3V3, GND, lalu ketik t.");
    return;
  }
  titikNol = (float)jumlah / n;
  puncak = 0;
  adaBacaan = false; // tampilkan lagi setelah ada bacaan baru
  Serial.print("Titik nol (mentah saat diam): ");
  Serial.println(lroundf(titikNol));
}

// Baca perintah dari Serial Monitor.
void cekPerintah() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if      (cmd == "t") nolkan();
  else if (cmd == "p") { puncak = 0; Serial.println("Puncak di-reset"); }
  else if (cmd == "j") { tampil = !tampil; Serial.println(tampil ? "Tampilan lanjut" : "Tampilan dijeda (ketik j)"); }
  else Serial.println("Perintah: t=nol-kan  p=reset puncak  j=jeda");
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

  nolkan();
  Serial.println("Perintah: t=nol-kan  p=reset puncak  j=jeda");
}

void loop() {
  static unsigned long waktuAkhir = 0;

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
    // Nilai sensor, sama seperti program utama (selalu positif)
    nilai = (int)lroundf(fabsf(mentah - titikNol) / PEMBAGI_SENSOR);
    if (nilai > puncak) puncak = nilai;
    waktuDataAkhir = millis();
    adaBacaan = true;
  }

  if (millis() - waktuAkhir < JEDA_TAMPIL_MS) return;
  waktuAkhir = millis();
  if (!tampil) return;

  if (millis() - waktuDataAkhir > 1000) {
    Serial.println("HX711 TIDAK MENGIRIM DATA - cek kabel DT/SCK/VCC/GND");
    return;
  }
  if (!adaBacaan) return;

  Serial.print("Nilai: ");
  Serial.print(nilai);
  Serial.print(" | Puncak: ");
  Serial.print(puncak);
  Serial.print(" | Mentah: ");
  Serial.print(mentah);
  Serial.print(" | Selisih: ");
  Serial.print(mentah - lroundf(titikNol));
  if (jumlahMacet >= 20) {
    Serial.print("  <-- MENTAH MACET 0/-1: kabel DT lepas atau HX711 rusak");
  } else if (jumlahSaturasi >= 20) {
    Serial.print("  <-- SATURASI: kabel load cell E+/E-/A+/A- lepas atau salah");
  } else if (jumlahBeku >= 50) {
    Serial.print("  <-- MENTAH MEMBEKU: sinyal load cell tidak masuk");
  }
  Serial.println();
}
