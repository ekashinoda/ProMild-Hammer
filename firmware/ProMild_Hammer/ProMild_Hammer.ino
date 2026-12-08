/*
 * =====================================================================
 *  PROMILD HAMMER - Alat Uji Kekuatan Pukulan Palu
 * =====================================================================
 *  Board    : NodeMCU V3 (LoLin, ESP8266 ESP-12E, USB CH340G)
 *             Arduino IDE -> Board: "NodeMCU 1.0 (ESP-12E Module)"
 *             Label pin D0-D8 di NodeMCU = GPIO yang sama dengan D1 mini,
 *             jadi wiring per pin tetap sama. Daya 5 V masuk ke pin VIN
 *             (BUKAN ke pin VU). Tombol FLASH bawaan board = D3, jangan
 *             ditekan saat alat berjalan.
 *  Library  : - HX711 (oleh Bogdan Necula / bogde)
 *             - Adafruit NeoPixel
 *             - DFRobotDFPlayerMini (oleh DFRobot)
 *             (SoftwareSerial, WiFi, WebServer, mDNS, EEPROM sudah
 *              termasuk di core ESP8266)
 *
 *  CARA KERJA
 *    1. Saat menyala, load cell di-tare (nol-kan). Jangan ada beban.
 *    2. Saat menunggu, strip utama menampilkan animasi meteor.
 *    3. Saat dipukul, nilai puncak diambil, lalu strip naik sesuai
 *       kekuatan pukulan dan berkedip. Jika mencapai skala penuh,
 *       kedua strip berkedip lebih lama.
 *    4. Tombol = mode setting. Putar potensio selama 10 detik untuk
 *       mengatur nilai skala penuh (posisinya terlihat sebagai 1 LED).
 *    5. Serial Monitor (9600): baris data setiap 0,5 detik (suara, potensio,
 *       batas atas, sensor). Ketik 's' untuk hidup/mati monitor,
 *       '+'/'a' kalibrasi naik, '-'/'z' kalibrasi turun.
 *    6. Suara dari DFPlayer Mini (microSD): musik idle, bunyi pukulan,
 *       bunyi hasil (rendah/sedang/tinggi/penuh), bunyi mode setting.
 *    7. WEB: ESP tersambung ke hotspot HP (isi WIFI_SSID/WIFI_PASSWORD
 *       di Bagian 2). Buka http://<IP ESP> di browser HP untuk melihat
 *       hasil pukulan dan mengatur sensitivitas, skala, kalibrasi,
 *       kecerahan, volume, dan musik idle. Pengaturan disimpan di
 *       memori flash (tetap ada setelah alat dimatikan).
 *
 *  ISI SD CARD (FAT32, maks 32 GB) -> folder "01":
 *    01/001.mp3  musik idle (diulang)       01/005.mp3  hasil tinggi
 *    01/002.mp3  bunyi pukulan              01/006.mp3  NILAI PENUH
 *    01/003.mp3  hasil rendah               01/007.mp3  bip mode setting
 *    01/004.mp3  hasil sedang
 *
 *  ISI FILE (urut dari atas ke bawah)
 *    BAGIAN 1  : Pin hardware
 *    BAGIAN 2  : Pengaturan (angka-angka yang boleh diubah)
 *    BAGIAN 3  : Objek & variabel global
 *    BAGIAN 4  : Fungsi bantu LED
 *    BAGIAN 5  : Audio (DFPlayer Mini)
 *    BAGIAN 6  : Animasi idle & efek cadangan
 *    BAGIAN 7  : Potensio, pengaturan tersimpan, reset & mode setting
 *    BAGIAN 8  : Load cell (deteksi pukulan)
 *    BAGIAN 9  : Tampilan hasil pukulan
 *    BAGIAN 10 : Serial Monitor (monitor data & kalibrasi)
 *    BAGIAN 11 : WiFi & halaman web
 *    BAGIAN 12 : setup() dan loop()
 *
 *  Setiap fungsi ditulis SEBELUM dipakai, jadi urutan file ini juga
 *  urutan membacanya.
 * =====================================================================
 */

#include "HX711.h"
#include <Adafruit_NeoPixel.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>


// =====================================================================
//  BAGIAN 1 : PIN HARDWARE
// =====================================================================
//  Board: NodeMCU V3. Label D0..D8 di bawah sesuai tulisan di board.
//  PENTING: D0 (GPIO16) TIDAK punya pull-up internal di ESP8266.
//           Pasang resistor 10k dari D0 ke 3V3, tombol dari D0 ke GND.
//  Pin bebas: D4 (GPIO2, LED biru bawaan board), RX/TX (USB Serial).
//  Jangan pakai SD2/SD3/CMD/CLK/SD0/SD1 (terhubung ke flash).

#define BUTTON_PIN         D0   // tombol mode setting
#define POT_PIN            A0   // potensio pengatur skala
#define LED_PIN_UTAMA      D8   // strip utama (meteran)
#define LED_PIN_KEDUA      D3   // strip kedua (berkedip saat skala penuh)
#define LOADCELL_DOUT_PIN  D1   // HX711 DOUT
#define LOADCELL_SCK_PIN   D2   // HX711 SCK

// DFPlayer Mini (pin baru, sebelumnya kosong)
#define DFPLAYER_TX_PIN    D5   // ESP kirim  -> DFPlayer RX (lewat resistor 1k)
#define DFPLAYER_RX_PIN    D6   // ESP terima <- DFPlayer TX (lewat resistor 1k)
#define DFPLAYER_BUSY_PIN  D7   // DFPlayer BUSY: LOW = sedang memutar


// =====================================================================
//  BAGIAN 2 : PENGATURAN (silakan ubah di sini)
// =====================================================================

// --- WiFi (hotspot HP) ---
#define PAKAI_WIFI   1                         // 1 = pakai web, 0 = tanpa WiFi
const char* WIFI_SSID      = "HotspotHP";      // nama hotspot HP (huruf besar/kecil harus sama)
const char* WIFI_PASSWORD  = "12345678";       // password hotspot HP
const char* NAMA_PERANGKAT = "promild";        // alamat http://promild.local (jika HP mendukung)

// --- Nilai AWAL pengaturan ---
// Dipakai saat pertama kali menyala atau setelah "Kembalikan default" di web.
// Setelah diubah lewat web, nilai yang tersimpan di flash yang dipakai.
// Nilai sensor = perubahan angka mentah HX711 / faktor kalibrasi.
// Faktor 10: perubahan mentah 900 -> nilai 90. (Dulu -7050 -> 0,1 = tidak pernah memicu.)
const float KALIBRASI_AWAL   = 10;     // faktor kalibrasi HX711
const int   AMBANG_AWAL      = 30;     // perubahan > nilai ini dianggap pukulan (sensitivitas)
const int   SKALA_AWAL       = 300;    // nilai pukulan yang dianggap "penuh"
const int   BRIGHTNESS_AWAL  = 255;    // 0-255. Turunkan jika power supply kurang kuat
const int   VOLUME_AWAL      = 25;     // 0-30
const bool  MUSIK_IDLE_AWAL  = true;   // putar musik idle berulang saat menunggu

// --- LED ---
#define JUMLAH_LED   26            // jumlah LED per strip
#define TIPE_LED     NEO_RGB       // ganti NEO_GRB jika warna merah/hijau tertukar

// --- Load cell ---
const unsigned long JENDELA_PUNCAK_MS = 250; // lama mencari nilai puncak pukulan
const float PENGALI_DERAU   = 4.0;   // ambang minimal = 4 x derau rata-rata saat diam
const float LAJU_GARIS_DASAR = 0.02; // seberapa cepat garis dasar mengikuti drift saat diam
const unsigned long LAMA_TERTAHAN_MS = 10000; // beban tertahan > 10 dtk -> garis dasar diulang

// --- Skala lewat potensio (mode setting dengan tombol) ---
const int  SKALA_MIN = 50;         // nilai skala penuh paling kecil
const int  SKALA_MAX = 500;        // nilai skala penuh paling besar

// --- Waktu animasi ---
const unsigned long LAMA_MODE_SETTING_MS = 10000; // lama mode setting
const int  KECEPATAN_METEOR_MS = 30;  // makin besar makin lambat
const int  KECEPATAN_WIPE_MS   = 7;   // kilatan putih sebelum meteran naik
const int  JEDA_KEDIP_MS       = 100; // lama nyala / mati saat berkedip
const int  JUMLAH_KEDIP_NORMAL = 10;  // jumlah kedip pukulan biasa
const int  JUMLAH_KEDIP_MAX    = 30;  // jumlah kedip saat skala penuh

// --- Monitor di Serial Monitor ---
bool       monitorSerialAktif = true;       // tampilkan data berkala (ketik 's' untuk hidup/mati)
const unsigned long JEDA_MONITOR_MS = 500; // jarak antar baris monitor

// --- Audio (DFPlayer Mini) ---
#define PAKAI_AUDIO        1       // 1 = pakai DFPlayer, 0 = tanpa suara
const int  FOLDER_SUARA      = 1;   // folder "01" di SD card
const int  SUARA_IDLE        = 1;   // 01/001.mp3
const int  SUARA_PUKULAN     = 2;   // 01/002.mp3
const int  SUARA_RENDAH      = 3;   // 01/003.mp3
const int  SUARA_SEDANG      = 4;   // 01/004.mp3
const int  SUARA_TINGGI      = 5;   // 01/005.mp3
const int  SUARA_PENUH       = 6;   // 01/006.mp3
const int  SUARA_SETTING     = 7;   // 01/007.mp3
const int  BATAS_SEDANG_PERSEN = 40; // hasil >= 40% skala  -> sedang
const int  BATAS_TINGGI_PERSEN = 80; // hasil >= 80% skala  -> tinggi (100% = penuh)

// --- Warna ---
#define PUTIH  stripUtama.Color(255, 255, 255)
#define MATI   stripUtama.Color(0, 0, 0)


// =====================================================================
//  BAGIAN 3 : OBJEK & VARIABEL GLOBAL
// =====================================================================

Adafruit_NeoPixel stripUtama(JUMLAH_LED, LED_PIN_UTAMA, TIPE_LED + NEO_KHZ800);
Adafruit_NeoPixel stripKedua(JUMLAH_LED, LED_PIN_KEDUA, TIPE_LED + NEO_KHZ800);
HX711 scale;

#if PAKAI_AUDIO
SoftwareSerial      dfSerial(DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);
DFRobotDFPlayerMini dfPlayer;
#endif
unsigned long waktuPerintahAudio = 0;  // kapan perintah putar terakhir dikirim

// Pengaturan yang bisa diubah lewat web, disimpan di flash (EEPROM).
struct Pengaturan {
  uint32_t kode;        // penanda data valid
  float    kalibrasi;   // faktor kalibrasi HX711
  int      ambang;      // sensitivitas: bacaan > ambang = pukulan
  int      skala;       // nilai pukulan yang dianggap "penuh"
  int      brightness;  // kecerahan LED 0-255
  int      volume;      // volume DFPlayer 0-30
  bool     musikIdle;   // musik idle aktif / mati
};
const uint32_t KODE_PENGATURAN = 0x504D4802;   // ganti jika isi struct / nilai awal diubah
Pengaturan cfg;

int  nilaiPukulan = 0;      // nilai puncak pukulan yang sedang diproses
bool tombolLama   = HIGH;   // status tombol sebelumnya (untuk deteksi tekan)

// Data untuk halaman web
const int     JUMLAH_RIWAYAT = 10;
float         nilaiSekarang  = 0;        // bacaan load cell terbaru (dengan desimal)
float         puncakSejakBaca = 0;       // bacaan terbesar sejak web terakhir membaca
float         puncakSerial   = 0;        // bacaan terbesar sejak baris monitor Serial terakhir
long          nilaiMentah    = 0;        // angka asli HX711 (tanpa tare/kalibrasi)
long          selisihMentah  = 0;        // mentah - tare: berubah saat load cell ditekan
long          mentahSebelum  = 0;        // untuk deteksi bacaan membeku
int           jumlahSamaBeku = 0;        // bacaan mentah persis sama berturut-turut
bool          sensorOk       = true;     // false jika HX711 tidak mengirim data
const char*   pesanSensor    = "";       // penjelasan jika sensor error

// Deteksi pukulan berbasis PERUBAHAN terhadap garis dasar
float         garisDasar     = 0;        // angka mentah saat landasan diam (mengikuti drift)
float         derau          = 0;        // rata-rata goyangan mentah saat diam
bool          siapPukul      = true;     // false sampai sensor kembali tenang setelah pukulan
unsigned long waktuTidakTenang = 0;      // sejak kapan sensor belum tenang
unsigned long waktuSensorAkhir = 0;      // kapan HX711 terakhir mengirim data
int           jumlahMentahMacet = 0;     // bacaan mentah 0 / -1 berturut-turut (kabel lepas)
int           suaraTerakhir  = 0;        // nomor file suara terakhir diputar (0 = belum ada)
int           hasilTerakhir  = 0;        // nilai pukulan terakhir
int           persenTerakhir = 0;        // persen pukulan terakhir terhadap skala
int           rekor          = 0;        // pukulan tertinggi sejak dinyalakan
unsigned long jumlahPukulan  = 0;
int           riwayat[JUMLAH_RIWAYAT];   // pukulan terakhir, [0] = terbaru
int           isiRiwayat     = 0;
const char*   statusAlat     = "siap";

#if PAKAI_WIFI
ESP8266WebServer server(80);
#endif

// posisi animasi meteor
int           posisiMeteor     = 0;
unsigned long waktuMeteorAkhir = 0;


// =====================================================================
//  BAGIAN 4 : FUNGSI BANTU LED
// =====================================================================

// Isi 'jumlah' LED pertama dengan satu warna (belum ditampilkan).
void isiStrip(Adafruit_NeoPixel &strip, uint32_t warna, int jumlah) {
  if (jumlah > (int)strip.numPixels()) jumlah = strip.numPixels();
  for (int i = 0; i < jumlah; i++) {
    strip.setPixelColor(i, warna);
  }
}

// Matikan kedua strip.
void matikanSemua() {
  stripUtama.clear();
  stripUtama.show();
  stripKedua.clear();
  stripKedua.show();
}

// Layani browser (halaman web). Dipanggil terus dari loop() dan saat
// menunggu animasi, supaya web tetap responsif.
void layaniWeb() {
#if PAKAI_WIFI
  server.handleClient();
  MDNS.update();
#endif
}

// Pengganti delay() yang tetap melayani web selama menunggu.
void tunggu(unsigned long ms) {
  unsigned long mulai = millis();
  do {
    layaniWeb();
    yield();
  } while (millis() - mulai < ms);
}

// Roda warna 0-255 (dipakai efek pelangi).
uint32_t Wheel(byte pos) {
  pos = 255 - pos;
  if (pos < 85)  return stripUtama.Color(255 - pos * 3, 0, pos * 3);
  if (pos < 170) { pos -= 85;  return stripUtama.Color(0, pos * 3, 255 - pos * 3); }
  pos -= 170;
  return stripUtama.Color(pos * 3, 255 - pos * 3, 0);
}


// =====================================================================
//  BAGIAN 5 : AUDIO (DFPLAYER MINI)
// =====================================================================
//  ESP hanya MENGIRIM perintah ke DFPlayer. Status "sedang memutar"
//  dibaca dari pin BUSY, bukan lewat Serial, karena update strip LED
//  mematikan interupsi sebentar dan bisa merusak data yang diterima.

// Nyalakan DFPlayer. Dipanggil sekali di setup().
void mulaiAudio() {
#if PAKAI_AUDIO
  pinMode(DFPLAYER_BUSY_PIN, INPUT_PULLUP);
  dfSerial.begin(9600);
  delay(1500);                         // DFPlayer butuh waktu untuk siap
  // isACK = false: tetap jalan walau DFPlayer tiruan tidak membalas
  dfPlayer.begin(dfSerial, false, true);
  delay(200);
  dfPlayer.volume(cfg.volume);
  delay(100);
  Serial.println("DFPlayer siap");
#endif
}

// Putar satu file dari folder suara. File baru menghentikan file lama.
void putarSuara(int nomorFile) {
  suaraTerakhir = nomorFile;           // untuk ditampilkan di web
#if PAKAI_AUDIO
  dfPlayer.playFolder(FOLDER_SUARA, nomorFile);
  waktuPerintahAudio = millis();
  Serial.print("Suara: ");
  Serial.println(nomorFile);
#endif
}

// true jika DFPlayer sedang memutar.
// Setelah perintah putar, BUSY butuh beberapa ratus ms untuk turun,
// jadi 1 detik pertama selalu dianggap "sedang memutar".
bool audioSedangMain() {
#if PAKAI_AUDIO
  if (millis() - waktuPerintahAudio < 1000) return true;
  return digitalRead(DFPLAYER_BUSY_PIN) == LOW;
#else
  return false;
#endif
}

// Saat menunggu pukulan: jika tidak ada suara, putar (ulang) musik idle.
// Suara hasil yang masih berbunyi dibiarkan selesai dulu.
void jagaMusikIdle() {
  if (cfg.musikIdle && !audioSedangMain()) {
    putarSuara(SUARA_IDLE);
  }
}

// Nama suara untuk ditampilkan di web.
const char* namaSuara(int nomor) {
  if (nomor == SUARA_IDLE)    return "Musik idle";
  if (nomor == SUARA_PUKULAN) return "Bunyi pukulan";
  if (nomor == SUARA_RENDAH)  return "Hasil rendah";
  if (nomor == SUARA_SEDANG)  return "Hasil sedang";
  if (nomor == SUARA_TINGGI)  return "Hasil tinggi";
  if (nomor == SUARA_PENUH)   return "Nilai penuh";
  if (nomor == SUARA_SETTING) return "Bip setting";
  return "-";
}

// Pilih suara hasil berdasarkan persentase pukulan terhadap skala.
int suaraHasil(int persen, bool skalaPenuh) {
  if (skalaPenuh)                    return SUARA_PENUH;
  if (persen >= BATAS_TINGGI_PERSEN) return SUARA_TINGGI;
  if (persen >= BATAS_SEDANG_PERSEN) return SUARA_SEDANG;
  return SUARA_RENDAH;
}


// =====================================================================
//  BAGIAN 6 : ANIMASI IDLE & EFEK CADANGAN
// =====================================================================

// Animasi meteor saat menunggu pukulan.
// Tidak memblok: hanya maju satu langkah setiap KECEPATAN_METEOR_MS,
// jadi tombol dan load cell tetap terbaca terus.
void animasiMeteor() {
  if (millis() - waktuMeteorAkhir < (unsigned long)KECEPATAN_METEOR_MS) return;
  waktuMeteorAkhir = millis();

  posisiMeteor = (posisiMeteor + 1) % JUMLAH_LED;
  int panjangEkor = JUMLAH_LED / 2;

  stripKedua.clear();
  stripKedua.show();

  stripUtama.clear();
  for (int y = 0; y < panjangEkor; y++) {
    uint8_t terang = y * 255 / panjangEkor;          // ekor redup -> kepala terang
    int led = (y + posisiMeteor) % JUMLAH_LED;       // berputar di ujung strip
    stripUtama.setPixelColor(led, stripUtama.Color(terang, terang, terang));
  }
  stripUtama.show();
}

// ---- Efek cadangan (saat ini tidak dipanggil, siap dipakai) ----

// Pelangi berjalan.
void efekPelangi(int jeda) {
  for (long hue = 0; hue < 3 * 65536; hue += 256) {
    for (int i = 0; i < JUMLAH_LED; i++) {
      long h = hue + (i * 65536L / JUMLAH_LED);
      stripUtama.setPixelColor(i, stripUtama.gamma32(stripUtama.ColorHSV(h)));
    }
    stripUtama.show();
    delay(jeda);
  }
}

// Pelangi yang mengisi strip satu per satu.
void efekPelangiWipe(int jeda) {
  for (int i = 0; i < JUMLAH_LED; i++) {
    stripUtama.setPixelColor(i, Wheel((i * 256 / JUMLAH_LED) & 255));
    stripUtama.show();
    delay(jeda);
  }
}

// Warna api dari nilai panas 0-255.
void warnaPanas(int led, byte panas) {
  byte t192 = round((panas / 255.0) * 191);
  byte naik = (t192 & 0x3F) << 2;                 // 0..252
  if (t192 > 0x80)      stripUtama.setPixelColor(led, stripUtama.Color(255, 255, naik)); // paling panas
  else if (t192 > 0x40) stripUtama.setPixelColor(led, stripUtama.Color(255, naik, 0));   // tengah
  else                  stripUtama.setPixelColor(led, stripUtama.Color(naik, 0, 0));     // dingin
}

// Efek api di strip utama, strip kedua kuning.
// Contoh pemakaian di loop: efekApi(55, 120, 15);
void efekApi(int pendinginan, int percikan, int jeda) {
  static byte panas[JUMLAH_LED];

  // 1. Dinginkan setiap sel sedikit
  for (int i = 0; i < JUMLAH_LED; i++) {
    int turun = random(0, ((pendinginan * 10) / JUMLAH_LED) + 2);
    panas[i] = (turun > panas[i]) ? 0 : panas[i] - turun;
  }
  // 2. Panas naik ke atas dan menyebar
  for (int k = JUMLAH_LED - 1; k >= 2; k--) {
    panas[k] = (panas[k - 1] + panas[k - 2] + panas[k - 2]) / 3;
  }
  // 3. Percikan baru di bawah
  if (random(255) < percikan) {
    int y = random(7);
    panas[y] = panas[y] + random(160, 255);
  }
  // 4. Ubah panas menjadi warna
  for (int j = 0; j < JUMLAH_LED; j++) {
    warnaPanas(j, panas[j]);
  }
  stripUtama.show();
  isiStrip(stripKedua, stripKedua.Color(250, 250, 0), JUMLAH_LED);
  stripKedua.show();

  delay(jeda);
}


// =====================================================================
//  BAGIAN 7 : POTENSIO, PENGATURAN TERSIMPAN, RESET & MODE SETTING
// =====================================================================

// Baca potensio -> nilai skala penuh (SKALA_MIN..SKALA_MAX).
int bacaPotensio() {
  int nilai = map(analogRead(POT_PIN), 0, 1023, SKALA_MIN, SKALA_MAX);
  return constrain(nilai, SKALA_MIN, SKALA_MAX);
}

// Isi pengaturan dengan nilai awal dari Bagian 2.
void pengaturanDefault() {
  cfg.kode       = KODE_PENGATURAN;
  cfg.kalibrasi  = KALIBRASI_AWAL;
  cfg.ambang     = AMBANG_AWAL;
  cfg.skala      = SKALA_AWAL;
  cfg.brightness = BRIGHTNESS_AWAL;
  cfg.volume     = VOLUME_AWAL;
  cfg.musikIdle  = MUSIK_IDLE_AWAL;
}

// Jaga agar semua nilai masuk akal (mencegah pembagian nol, dll).
void rapikanPengaturan() {
  if (cfg.kalibrasi == 0 || isnan(cfg.kalibrasi)) cfg.kalibrasi = KALIBRASI_AWAL;
  cfg.ambang     = constrain(cfg.ambang, 1, 100000);
  cfg.skala      = constrain(cfg.skala, 1, 100000);
  cfg.brightness = constrain(cfg.brightness, 5, 255);
  cfg.volume     = constrain(cfg.volume, 0, 30);
}

// Baca pengaturan dari flash. Jika belum pernah disimpan, pakai nilai awal.
void muatPengaturan() {
  EEPROM.begin(sizeof(Pengaturan));
  EEPROM.get(0, cfg);
  if (cfg.kode != KODE_PENGATURAN) {
    Serial.println("Pengaturan: pakai nilai awal");
    pengaturanDefault();
  }
  rapikanPengaturan();
}

// Simpan pengaturan ke flash.
void simpanPengaturan() {
  cfg.kode = KODE_PENGATURAN;
  EEPROM.put(0, cfg);
  EEPROM.commit();
  Serial.println("Pengaturan disimpan");
}

// Terapkan pengaturan ke LED, load cell, dan DFPlayer.
void terapkanPengaturan() {
  stripUtama.setBrightness(cfg.brightness);
  stripKedua.setBrightness(cfg.brightness);
  scale.set_scale(cfg.kalibrasi);
#if PAKAI_AUDIO
  dfPlayer.volume(cfg.volume);
  if (!cfg.musikIdle) dfPlayer.stop();
#endif
}

// Tare (nol-kan) load cell, TANPA macet jika HX711 tidak tersambung.
// scale.tare() bawaan library menunggu HX711 selamanya, sehingga
// seluruh alat (LED, tombol, web) ikut berhenti jika sensor bermasalah.
void tareAman() {
  if (!scale.wait_ready_timeout(1000)) {
    sensorOk = false;
    Serial.println("HX711 TIDAK TERDETEKSI - tare dilewati. Cek kabel DT->D1, SCK->D2, VCC, GND.");
    return;
  }
  scale.tare(10);
  garisDasar = scale.get_offset();       // titik nol = rata-rata 10 bacaan saat diam
  derau = 0;
  siapPukul = true;
  sensorOk = true;
  waktuSensorAkhir = millis();
}

// Kembali ke kondisi siap: LED mati.
// Dipanggil setelah setiap pukulan dan setelah mode setting.
// Tidak tare lagi: tare tepat setelah pukulan (landasan masih bergetar
// atau masih ditekan) membuat titik nol salah. Drift ditangani oleh
// garis dasar yang mengikuti pelan-pelan saat diam.
void resetGame() {
  matikanSemua();

  Serial.print("Skala penuh: ");
  Serial.println(cfg.skala);

  scale.set_scale(cfg.kalibrasi);

  nilaiPukulan = 0;
  statusAlat = "siap";
  waktuTidakTenang = millis();           // hitung "tertahan" mulai dari sekarang
}

// Mode setting: posisi potensio ditampilkan sebagai 1 LED putih
// selama LAMA_MODE_SETTING_MS, lalu nilai disimpan (juga terlihat di web).
void modeSetting() {
  Serial.println("Mode setting...");
  statusAlat = "setting";
  putarSuara(SUARA_SETTING);
  matikanSemua();

  unsigned long mulai = millis();
  while (millis() - mulai < LAMA_MODE_SETTING_MS) {
    cfg.skala = bacaPotensio();
    int led = map(cfg.skala, SKALA_MIN, SKALA_MAX, 0, JUMLAH_LED - 1);
    stripUtama.clear();
    stripUtama.setPixelColor(led, PUTIH);
    stripUtama.show();
    tunggu(50);
  }
  simpanPengaturan();
  resetGame();
}

// Cek tombol ditekan (dengan debounce). Jika ya, masuk mode setting.
void cekTombol() {
  bool tombolBaru = digitalRead(BUTTON_PIN);
  if (tombolBaru == LOW && tombolLama == HIGH) {
    delay(20);                                   // debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      modeSetting();
    }
    tombolBaru = digitalRead(BUTTON_PIN);
  }
  tombolLama = tombolBaru;
}


// =====================================================================
//  BAGIAN 8 : LOAD CELL (DETEKSI PUKULAN)
// =====================================================================

// Simpan bacaan terbaru dan puncaknya (untuk grafik di web).
void catatSensor(float nilai) {
  nilaiSekarang = nilai;
  if (nilai > puncakSejakBaca) puncakSejakBaca = nilai;
  if (nilai > puncakSerial)    puncakSerial    = nilai;
}

// Baca satu nilai dari HX711 (panggil hanya jika scale.is_ready()).
// Nilai dibuat POSITIF (abs), jadi pukulan tetap terbaca walau kabel
// A+/A- load cell terbalik atau tanda faktor kalibrasi salah.
// Sebelumnya: jika arah terbalik, pukulan terbaca NEGATIF sehingga
// tidak pernah melewati ambang dan alat terlihat "tidak berfungsi".
//
// Mengembalikan nilai DENGAN DESIMAL. Sebelumnya hasilnya dibulatkan ke
// bawah (int), jadi semua nilai di bawah 1 terbaca 0. Dengan faktor
// kalibrasi -7050 tekanan tangan sering < 1, sehingga selalu tampil 0.
float bacaSensor() {
  nilaiMentah   = scale.read();
  selisihMentah = nilaiMentah - lroundf(garisDasar);
  waktuSensorAkhir = millis();

  // Bacaan rusak yang dulu tidak terdeteksi dan membuat nilai SELALU 0:
  //  - DT lepas: pin mengambang -> mentah selalu 0 atau -1
  //  - Load cell lepas (E+/E-/A+/A-): HX711 SATURASI -> mentah mentok
  //    di 8388607 atau -8388608. Tare menyamakannya -> nilai selalu 0.
  //  - Mentah persis sama terus: HX711 24-bit selalu sedikit bergoyang,
  //    jadi angka yang membeku berarti sinyal tidak masuk.
  bool macet    = (nilaiMentah == 0 || nilaiMentah == -1);
  bool saturasi = (nilaiMentah >= 8388607 || nilaiMentah <= -8388608);
  if (macet || saturasi) { if (jumlahMentahMacet < 1000) jumlahMentahMacet++; }
  else                   jumlahMentahMacet = 0;
  if (nilaiMentah == mentahSebelum) { if (jumlahSamaBeku < 1000) jumlahSamaBeku++; }
  else                              jumlahSamaBeku = 0;
  mentahSebelum = nilaiMentah;

  if (jumlahMentahMacet >= 20) {
    sensorOk = false;
    pesanSensor = saturasi ? "SATURASI: kabel load cell E+/E-/A+/A- lepas"
                           : "MENTAH 0/-1: kabel DT lepas";
  } else if (jumlahSamaBeku >= 50) {
    sensorOk = false;
    pesanSensor = "MENTAH MEMBEKU: cek load cell & kabel A+/A-";
  } else {
    sensorOk = true;
    pesanSensor = "";
  }

  return fabs(selisihMentah / scale.get_scale());
}

// Cek apakah HX711 masih mengirim data (dipanggil dari loop).
void cekSensor() {
  if (millis() - waktuSensorAkhir > 1000) {
    if (sensorOk) Serial.println("HX711 TIDAK MENGIRIM DATA - cek kabel DT->D1, SCK->D2, VCC, GND.");
    sensorOk = false;
    pesanSensor = "HX711 TIDAK MENGIRIM DATA";
  }
}

// Pukulan hanya berlangsung sesaat, jadi bacaan pertama belum tentu
// puncaknya. Ambil nilai terbesar selama JENDELA_PUNCAK_MS.
int ambilNilaiPuncak(float nilaiAwal) {
  float puncak = nilaiAwal;
  unsigned long mulai = millis();
  while (millis() - mulai < JENDELA_PUNCAK_MS) {
    if (scale.is_ready()) {
      float nilai = bacaSensor();
      catatSensor(nilai);
      if (nilai > puncak) puncak = nilai;
    }
    yield();
  }
  return (int)lroundf(puncak);
}

// Ambang yang dipakai = yang terbesar dari:
//  - ambang di pengaturan (sensitivitas), dan
//  - PENGALI_DERAU x derau saat diam (agar goyangan biasa tidak memicu).
float ambangEfektif() {
  float dariDerau = PENGALI_DERAU * derau / fabs(scale.get_scale());
  return max((float)cfg.ambang, dariDerau);
}

// Saat landasan diam: garis dasar pelan-pelan mengikuti drift,
// dan besar derau (goyangan normal) diperbarui.
void perbaruiGarisDasar() {
  float beda = nilaiMentah - garisDasar;
  garisDasar += beda * LAJU_GARIS_DASAR;
  derau      += (fabs(beda) - derau) * LAJU_GARIS_DASAR;
}

// Cek apakah ada pukulan. Mengembalikan true jika ada,
// dan nilainya disimpan di 'nilaiPukulan'.
//
// Algoritma:
//  1. Nilai = |mentah - garis dasar| / faktor  (perubahan, arah bebas)
//  2. Diam  -> garis dasar & derau diperbarui
//  3. Nilai > ambang efektif -> PUKULAN: ambil puncak 250 ms
//  4. Setelah pukulan, tunggu sensor tenang (< setengah ambang) dulu
//     sebelum bisa memicu lagi, supaya satu pukulan = satu hasil.
//  5. Jika beban tertahan > 10 detik (landasan tersangkut / ada barang),
//     garis dasar diulang ke posisi itu.
bool adaPukulan() {
  if (!scale.is_ready()) return false;   // jangan menunggu HX711

  float nilai = bacaSensor();
  catatSensor(nilai);
  if (!sensorOk) return false;           // bacaan rusak, jangan dianggap pukulan

  float ambang = ambangEfektif();

  if (!siapPukul) {
    if (nilai < ambang * 0.5) {
      siapPukul = true;                  // sudah tenang, siap pukulan berikutnya
    } else if (millis() - waktuTidakTenang > LAMA_TERTAHAN_MS) {
      Serial.println("Beban tertahan lama -> garis dasar diulang");
      garisDasar = nilaiMentah;
      siapPukul = true;
    }
    return false;
  }

  if (nilai <= ambang) {
    perbaruiGarisDasar();
    return false;
  }

  Serial.print("PUKULAN! nilai ");
  Serial.print(nilai, 1);
  Serial.print(" > ambang ");
  Serial.println(ambang, 1);
  nilaiPukulan = ambilNilaiPuncak(nilai);
  Serial.print("Puncak: ");
  Serial.println(nilaiPukulan);

  siapPukul = false;
  waktuTidakTenang = millis();
  return true;
}


// =====================================================================
//  BAGIAN 9 : TAMPILAN HASIL PUKULAN
// =====================================================================

// Kilatan putih dari bawah ke atas (pembuka sebelum meteran naik).
void kilatanPutih() {
  stripKedua.clear();
  stripKedua.show();
  for (int i = 0; i < JUMLAH_LED; i++) {
    stripUtama.setPixelColor(i, PUTIH);
    stripUtama.show();
    delay(KECEPATAN_WIPE_MS);
  }
  stripUtama.clear();
}

// Meteran naik sampai 'jumlahLed'. Makin tinggi, makin lambat naiknya.
void meteranNaik(int jumlahLed) {
  for (int j = 0; j < jumlahLed; j++) {
    stripUtama.setPixelColor(j, PUTIH);
    stripUtama.show();

    // jeda bertambah sesuai tinggi hasil (nilai sama seperti program asli)
    if (jumlahLed <= 10) tunggu(j * 5);
    if (jumlahLed > 10)  tunggu(j * 7);
    if (jumlahLed > 20)  tunggu(j * 10);
    if (jumlahLed > 30)  tunggu(j * 12);
    if (jumlahLed > 40)  tunggu(j * 15);
    if (jumlahLed > 50)  tunggu(j * 17);
  }
}

// Kedipkan hasil. Saat skala penuh, strip kedua ikut berkedip.
void kedipHasil(int jumlahLed, bool skalaPenuh) {
  int jumlahKedip = skalaPenuh ? JUMLAH_KEDIP_MAX : JUMLAH_KEDIP_NORMAL;

  for (int n = 0; n < jumlahKedip; n++) {
    // nyala
    isiStrip(stripUtama, PUTIH, jumlahLed);
    if (skalaPenuh) isiStrip(stripKedua, PUTIH, JUMLAH_LED);
    stripUtama.show();
    stripKedua.show();
    tunggu(JEDA_KEDIP_MS);

    // mati
    isiStrip(stripUtama, MATI, jumlahLed);
    if (skalaPenuh) isiStrip(stripKedua, MATI, JUMLAH_LED);
    stripUtama.show();
    stripKedua.show();
    tunggu(JEDA_KEDIP_MS);
  }
}

// Ubah nilai pukulan menjadi jumlah LED, lalu tampilkan.
void tampilkanHasil() {
  int jumlahLed = map(nilaiPukulan, 0, cfg.skala, 0, JUMLAH_LED);
  bool skalaPenuh = (jumlahLed >= JUMLAH_LED);
  jumlahLed = constrain(jumlahLed, 0, JUMLAH_LED);

  int persen = (long)nilaiPukulan * 100 / cfg.skala;

  // catat untuk halaman web
  statusAlat     = "memukul";
  hasilTerakhir  = nilaiPukulan;
  persenTerakhir = persen;
  if (nilaiPukulan > rekor) rekor = nilaiPukulan;
  jumlahPukulan++;
  for (int i = JUMLAH_RIWAYAT - 1; i > 0; i--) riwayat[i] = riwayat[i - 1];
  riwayat[0] = nilaiPukulan;
  if (isiRiwayat < JUMLAH_RIWAYAT) isiRiwayat++;

  Serial.print("LED: ");
  Serial.print(jumlahLed);
  Serial.print("  (");
  Serial.print(persen);
  Serial.println("%)");

  putarSuara(SUARA_PUKULAN);                     // "DUG!" + meteran naik
  kilatanPutih();
  meteranNaik(jumlahLed);
  putarSuara(suaraHasil(persen, skalaPenuh));    // suara hasil saat berkedip
  kedipHasil(jumlahLed, skalaPenuh);

  resetGame();
}


// =====================================================================
//  BAGIAN 10 : SERIAL MONITOR (MONITOR DATA & KALIBRASI)
// =====================================================================

// Cetak satu baris data setiap JEDA_MONITOR_MS, contoh:
// [Suara 1 Musik idle | bunyi] [Potensio 612 -> skala 319] [Batas atas 400] [Mentah -6081 | selisih 97] [Sensor 9.7 | ambang 30.0 | puncak 12.0]
// "puncak" = bacaan terbesar sejak baris sebelumnya, jadi pukulan singkat tetap terlihat.
void tampilMonitorSerial() {
  static unsigned long waktuAkhir = 0;
  if (!monitorSerialAktif) return;
  if (millis() - waktuAkhir < JEDA_MONITOR_MS) return;
  waktuAkhir = millis();

  Serial.print("[Suara ");
#if PAKAI_AUDIO
  if (suaraTerakhir) {
    Serial.print(suaraTerakhir);
    Serial.print(' ');
    Serial.print(namaSuara(suaraTerakhir));
  } else {
    Serial.print('-');
  }
  Serial.print(audioSedangMain() ? " | bunyi" : " | diam");
#else
  Serial.print("mati");
#endif
  Serial.print("] [Potensio ");
  Serial.print(analogRead(POT_PIN));
  Serial.print(" -> skala ");
  Serial.print(bacaPotensio());
  Serial.print("] [Batas atas ");
  Serial.print(cfg.skala);
  Serial.print("] [Mentah ");
  Serial.print(nilaiMentah);
  Serial.print(" | selisih ");
  Serial.print(selisihMentah);
  Serial.print("] [Sensor ");
  Serial.print(nilaiSekarang, 1);
  Serial.print(" | ambang ");
  Serial.print(ambangEfektif(), 1);
  Serial.print(" | puncak ");
  Serial.print(puncakSerial, 1);
  Serial.print("]");
  if (!sensorOk) {
    Serial.print(" SENSOR ERROR: ");
    Serial.print(pesanSensor);
  }
  Serial.println();

  puncakSerial = nilaiSekarang;          // mulai hitung puncak baru
}

// Perintah lewat Serial Monitor:
//   '+' atau 'a' = kalibrasi naik, '-' atau 'z' = kalibrasi turun
//   's'          = monitor data hidup / mati
void cekKalibrasiSerial() {
  if (!Serial.available()) return;

  char huruf = Serial.read();
  if (huruf == 's' || huruf == 'S') {
    monitorSerialAktif = !monitorSerialAktif;
    Serial.println(monitorSerialAktif ? "Monitor: HIDUP" : "Monitor: MATI (ketik 's' untuk hidupkan)");
    return;
  }
  if (huruf == '+' || huruf == 'a')      cfg.kalibrasi += 10;
  else if (huruf == '-' || huruf == 'z') cfg.kalibrasi -= 10;
  else return;
  if (cfg.kalibrasi == 0) cfg.kalibrasi = (huruf == '+' || huruf == 'a') ? 10 : -10;

  scale.set_scale(cfg.kalibrasi);
  Serial.print("calibration_factor: ");
  Serial.println(cfg.kalibrasi);
  Serial.println("(belum disimpan; simpan lewat halaman web)");
}


// =====================================================================
//  BAGIAN 11 : WIFI & HALAMAN WEB
// =====================================================================
//  ESP tersambung ke hotspot HP. Alamat IP dicetak di Serial Monitor
//  dan terlihat di daftar "perangkat tersambung" pada setelan hotspot HP.
//  Saat pertama kali tersambung, strip kedua berkedip hijau 3 kali.
//
//  Alamat web:
//    /        halaman utama (hasil + pengaturan)
//    /data    data JSON (dibaca halaman setiap 0,7 detik)
//    /set     simpan pengaturan (POST)
//    /tare    nol-kan load cell (POST)
//    /reset   hapus rekor & riwayat (POST)
//    /default kembalikan pengaturan awal (POST)
//    /kalibrasi  kalibrasi dengan beban diketahui (POST, beban=...)

#if PAKAI_WIFI

const char HALAMAN_WEB[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="id"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ProMild Hammer</title>
<style>
body{font-family:sans-serif;background:#111;color:#eee;max-width:480px;margin:auto;padding:12px}
h1{font-size:20px;margin:4px 0 12px}
.kartu{background:#1e1e1e;border-radius:10px;padding:12px;margin-bottom:12px}
.besar{font-size:64px;font-weight:bold;text-align:center;line-height:1.1}
.ket{color:#aaa;font-size:13px;text-align:center}
.bar{height:20px;background:#333;border-radius:10px;overflow:hidden;margin:10px 0 6px}
.isi{height:100%;width:0;background:#f80;transition:width .3s}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid div{background:#2a2a2a;border-radius:8px;padding:8px;text-align:center;font-size:13px;color:#aaa}
.grid b{display:block;font-size:24px;color:#eee}
.grid span{font-size:12px;color:#888}
label{display:block;margin:12px 0 4px;font-size:14px}
small{color:#888}
input[type=number]{width:100%;padding:8px;font-size:16px;box-sizing:border-box;background:#2a2a2a;color:#eee;border:1px solid #444;border-radius:6px}
input[type=range]{width:100%}
button{padding:10px 14px;font-size:15px;border:0;border-radius:6px;margin:10px 6px 0 0;background:#f80;color:#000;font-weight:bold}
button.abu{background:#444;color:#eee}
#pesan{color:#8f8;font-size:14px;min-height:18px;margin-top:8px}
</style></head><body>
<h1>ProMild Hammer</h1>

<div class="kartu">
 <div class="ket">Pukulan terakhir</div>
 <div class="besar" id="hit">-</div>
 <div class="bar"><div class="isi" id="bar"></div></div>
 <div class="ket"><span id="pct">0</span>% dari skala penuh (<span id="sk">-</span>)</div>
</div>

<div class="kartu grid">
 <div>Sensor sekarang<b id="now">-</b></div>
 <div>Rekor<b id="best">-</b></div>
 <div>Jumlah pukulan<b id="cnt">-</b></div>
 <div>Status<b id="st">-</b></div>
</div>

<div class="kartu">
 <b>Monitor</b>
 <div class="grid" style="margin-top:8px">
  <div>Suara diputar<b id="snd" style="font-size:18px">-</b><span id="sndSt">-</span></div>
  <div>Potensio<b id="pot">-</b><span id="potSk">-</span></div>
  <div>Batas atas sensor<b id="batas">-</b><span>skala penuh</span></div>
  <div>Nilai sensor<b id="sens">-</b><span id="sensPct">-</span></div>
  <div>Mentah HX711<b id="mentah" style="font-size:18px">-</b><span id="selisih">-</span></div>
  <div>Faktor kalibrasi<b id="fak" style="font-size:18px">-</b><span>nilai = selisih / faktor</span></div>
 </div>
 <div id="err" style="color:#f55;font-weight:bold;text-align:center;margin-top:8px"></div>
 <div class="ket" style="margin-top:10px">Grafik nilai sensor (± 40 detik terakhir)</div>
 <canvas id="graf" height="160" style="width:100%;background:#2a2a2a;border-radius:8px;margin-top:6px"></canvas>
 <div class="ket"><span style="color:#f80">━ sensor</span> &nbsp; <span style="color:#f44">┅ batas atas</span> &nbsp; <span style="color:#4af">┅ ambang (pemicu)</span></div>
</div>

<div class="kartu">
 <div class="ket">10 pukulan terakhir (terbaru di kiri)</div>
 <div class="ket" id="hist" style="color:#eee;font-size:16px;margin-top:6px">-</div>
</div>

<div class="kartu">
 <b>Kalibrasi dengan beban</b>
 <div class="ket" style="text-align:left;margin-top:6px">1. Kosongkan load cell, tekan <b>Tare</b>.<br>
 2. Letakkan beban yang beratnya diketahui (mis. 5 kg, atau badan Anda sendiri).<br>
 3. Isi beratnya, tekan <b>Kalibrasi</b>. Nilai sensor akan terbaca sama dengan berat itu.</div>
 <label>Berat beban <small>satuan bebas (kg, gram, ...)</small></label>
 <input type="number" id="beban" step="any" placeholder="contoh: 5">
 <button class="abu" onclick="perintah('/tare','Load cell di-nol-kan')">Tare</button>
 <button onclick="kalibrasi()">Kalibrasi</button>
 <div id="pesanKal" style="color:#8f8;font-size:14px;margin-top:8px"></div>
</div>

<div class="kartu">
 <b>Pengaturan</b>
 <label>Sensitivitas (ambang pukulan) <small>makin kecil = makin sensitif</small></label>
 <input type="number" id="ambang" min="1">
 <label>Skala penuh <small>nilai pukulan agar semua LED menyala</small></label>
 <input type="number" id="skala" min="1">
 <label>Faktor kalibrasi load cell <small>ubah jika angka sensor tidak sesuai</small></label>
 <input type="number" id="kal" step="10">
 <label>Kecerahan LED: <span id="vbr"></span></label>
 <input type="range" id="br" min="5" max="255">
 <label>Volume suara: <span id="vvol"></span></label>
 <input type="range" id="vol" min="0" max="30">
 <label><input type="checkbox" id="musik"> Musik idle saat menunggu</label>
 <button onclick="simpan()">Simpan</button>
 <button class="abu" onclick="perintah('/tare','Load cell di-nol-kan')">Tare (nol-kan)</button>
 <button class="abu" onclick="perintah('/reset','Rekor &amp; riwayat dihapus')">Hapus rekor</button>
 <button class="abu" onclick="if(confirm('Kembalikan semua pengaturan awal?'))perintah('/default','Pengaturan awal dipakai')">Default</button>
 <div id="pesan"></div>
</div>

<script>
const $=id=>document.getElementById(id);
let isiForm=true;
const data=[];           // array nilai sensor untuk grafik
const MAKS_DATA=60;
function gambar(batas,ambang){
 const c=$('graf'),w=c.width=c.clientWidth*devicePixelRatio,h=c.height=160*devicePixelRatio,g=c.getContext('2d');
 const atas=Math.max(batas*1.2,...data,1),bawah=Math.min(0,...data);
 const y=v=>h-(v-bawah)/(atas-bawah)*(h-8)-4;
 const garis=(v,warna)=>{g.strokeStyle=warna;g.setLineDash([6,5]);g.lineWidth=devicePixelRatio;
  g.beginPath();g.moveTo(0,y(v));g.lineTo(w,y(v));g.stroke();g.setLineDash([]);};
 garis(batas,'#f44');garis(ambang,'#4af');
 g.strokeStyle='#f80';g.lineWidth=2*devicePixelRatio;g.beginPath();
 data.forEach((v,i)=>{const x=i*w/(MAKS_DATA-1);i?g.lineTo(x,y(v)):g.moveTo(x,y(v));});
 g.stroke();
}
$('br').oninput=()=>$('vbr').textContent=$('br').value;
$('vol').oninput=()=>$('vvol').textContent=$('vol').value;
function tampil(d){
 data.push(d.puncak); if(data.length>MAKS_DATA)data.shift();
 $('snd').textContent=d.audio?(d.snd?d.snd+'. '+d.sndNama:'-'):'audio mati';
 $('sndSt').textContent=d.audio?(d.main?'sedang bunyi':'diam'):'';
 $('pot').textContent=d.pot; $('potSk').textContent='= skala '+d.potSkala;
 $('batas').textContent=d.skala;
 $('sens').textContent=d.now; $('sensPct').textContent=Math.round(d.now*100/d.skala)+'% batas';
 $('mentah').textContent=d.mentah; $('selisih').textContent='selisih tare: '+d.selisih;
 $('fak').textContent=d.kal; $('err').textContent=d.pesan?('SENSOR ERROR: '+d.pesan):'';
 gambar(d.skala,d.ambangEf);
 $('hit').textContent=d.hit; $('pct').textContent=d.pct;
 $('bar').style.width=Math.min(d.pct,100)+'%';
 $('sk').textContent=d.skala; $('now').textContent=d.now; $('best').textContent=d.best;
 $('cnt').textContent=d.count; $('st').textContent=d.status;
 $('hist').textContent=d.hist.length?d.hist.join('  ·  '):'-';
 if(isiForm){
  $('ambang').value=d.ambang; $('skala').value=d.skala; $('kal').value=d.kal;
  $('br').value=d.br; $('vbr').textContent=d.br; $('vol').value=d.vol; $('vvol').textContent=d.vol;
  $('musik').checked=d.musik; isiForm=false;
 }
}
function ambil(){
 fetch('/data').then(r=>r.json()).then(tampil)
  .catch(()=>{$('st').textContent='terputus'})
  .finally(()=>setTimeout(ambil,700));
}
function pesan(t){$('pesan').textContent=t;setTimeout(()=>$('pesan').textContent='',3000);}
function simpan(){
 const p=new URLSearchParams({ambang:$('ambang').value,skala:$('skala').value,kal:$('kal').value,
  br:$('br').value,vol:$('vol').value,musik:$('musik').checked?1:0});
 fetch('/set',{method:'POST',body:p})
  .then(r=>{pesan(r.ok?'Tersimpan':'Gagal menyimpan');isiForm=true;})
  .catch(()=>pesan('Gagal menyimpan'));
}
function kalibrasi(){
 const b=$('beban').value;
 if(!(b>0)){$('pesanKal').textContent='Isi berat beban dulu';return;}
 $('pesanKal').textContent='Mengukur... tahan beban tetap diam';
 fetch('/kalibrasi',{method:'POST',body:new URLSearchParams({beban:b})})
  .then(r=>r.text()).then(t=>{$('pesanKal').textContent=t;isiForm=true;})
  .catch(()=>$('pesanKal').textContent='Gagal');
}
function perintah(url,ok){
 fetch(url,{method:'POST'}).then(()=>{pesan(ok);isiForm=true;}).catch(()=>pesan('Gagal'));
}
ambil();
</script>
</body></html>)rawliteral";

// Halaman utama.
void webHalaman() {
  server.send_P(200, "text/html", HALAMAN_WEB);
}

// Data hasil + pengaturan dalam format JSON.
void webData() {
  String j;
  j.reserve(600);
  j += F("{\"hit\":");    j += hasilTerakhir;
  j += F(",\"pct\":");    j += persenTerakhir;
  j += F(",\"now\":");    j += String(nilaiSekarang, 1);
  j += F(",\"puncak\":"); j += String(puncakSejakBaca, 1);
  puncakSejakBaca = nilaiSekarang;      // mulai hitung puncak baru
  j += F(",\"pot\":");    j += analogRead(POT_PIN);
  j += F(",\"potSkala\":"); j += bacaPotensio();
  j += F(",\"snd\":");    j += suaraTerakhir;
  j += F(",\"sndNama\":\""); j += namaSuara(suaraTerakhir); j += '"';
  j += F(",\"main\":");   j += audioSedangMain() ? F("true") : F("false");
  j += F(",\"audio\":");  j += PAKAI_AUDIO ? F("true") : F("false");
  j += F(",\"best\":");   j += rekor;
  j += F(",\"count\":");  j += jumlahPukulan;
  j += F(",\"status\":\""); j += sensorOk ? statusAlat : "SENSOR ERROR"; j += '"';
  j += F(",\"pesan\":\""); j += pesanSensor; j += '"';
  j += F(",\"mentah\":"); j += nilaiMentah;
  j += F(",\"selisih\":"); j += selisihMentah;
  j += F(",\"hist\":[");
  for (int i = 0; i < isiRiwayat; i++) {
    if (i) j += ',';
    j += riwayat[i];
  }
  j += F("],\"ambang\":"); j += cfg.ambang;
  j += F(",\"ambangEf\":"); j += String(ambangEfektif(), 1);
  j += F(",\"siap\":");   j += siapPukul ? F("true") : F("false");
  j += F(",\"skala\":");  j += cfg.skala;
  j += F(",\"kal\":");    j += String(cfg.kalibrasi, 1);
  j += F(",\"br\":");     j += cfg.brightness;
  j += F(",\"vol\":");    j += cfg.volume;
  j += F(",\"musik\":");  j += cfg.musikIdle ? F("true") : F("false");
  j += '}';
  server.send(200, "application/json", j);
}

// Simpan pengaturan yang dikirim dari halaman web.
void webSimpan() {
  if (server.hasArg("ambang")) cfg.ambang     = server.arg("ambang").toInt();
  if (server.hasArg("skala"))  cfg.skala      = server.arg("skala").toInt();
  if (server.hasArg("kal"))    cfg.kalibrasi  = server.arg("kal").toFloat();
  if (server.hasArg("br"))     cfg.brightness = server.arg("br").toInt();
  if (server.hasArg("vol"))    cfg.volume     = server.arg("vol").toInt();
  if (server.hasArg("musik"))  cfg.musikIdle  = server.arg("musik") == "1";
  rapikanPengaturan();
  terapkanPengaturan();
  simpanPengaturan();
  server.send(200, "text/plain", "ok");
}

// Nol-kan load cell (landasan harus diam).
void webTare() {
  tareAman();
  server.send(200, "text/plain", "ok");
}

// Hapus rekor dan riwayat pukulan.
void webResetRekor() {
  rekor = 0;
  jumlahPukulan = 0;
  hasilTerakhir = 0;
  persenTerakhir = 0;
  isiRiwayat = 0;
  server.send(200, "text/plain", "ok");
}

// Kalibrasi dengan beban yang diketahui:
// faktor = (mentah - tare) / berat, lalu disimpan.
void webKalibrasi() {
  float beban = server.arg("beban").toFloat();
  if (beban <= 0) {
    server.send(400, "text/plain", "Isi berat beban (lebih dari 0)");
    return;
  }
  if (!scale.wait_ready_timeout(1000)) {
    server.send(500, "text/plain", "Gagal: HX711 tidak terdeteksi");
    return;
  }
  double selisih = scale.read_average(10) - garisDasar;  // rata-rata perubahan dari titik nol
  if (fabs(selisih) < 200) {
    server.send(400, "text/plain",
                "Gagal: bacaan hampir tidak berubah. Sudah Tare dulu, lalu beban diletakkan? "
                "Jika tetap gagal, cek kabel load cell.");
    return;
  }
  cfg.kalibrasi = selisih / beban;
  rapikanPengaturan();
  terapkanPengaturan();
  simpanPengaturan();
  String t = "Berhasil. Faktor kalibrasi baru: ";
  t += String(cfg.kalibrasi, 1);
  server.send(200, "text/plain", t);
}

// Kembalikan pengaturan awal dari Bagian 2.
void webDefault() {
  pengaturanDefault();
  terapkanPengaturan();
  simpanPengaturan();
  server.send(200, "text/plain", "ok");
}

#endif  // PAKAI_WIFI

// Mulai sambungan ke hotspot HP. Tidak menunggu tersambung,
// jadi alat langsung bisa dipakai walau hotspot belum menyala.
void mulaiWifi() {
#if PAKAI_WIFI
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(NAMA_PERANGKAT);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menyambung ke hotspot: ");
  Serial.println(WIFI_SSID);

  server.on("/",        HTTP_GET,  webHalaman);
  server.on("/data",    HTTP_GET,  webData);
  server.on("/set",     HTTP_POST, webSimpan);
  server.on("/tare",    HTTP_POST, webTare);
  server.on("/reset",   HTTP_POST, webResetRekor);
  server.on("/default", HTTP_POST, webDefault);
  server.on("/kalibrasi", HTTP_POST, webKalibrasi);
  server.onNotFound([]() { server.send(404, "text/plain", "Tidak ada"); });
  server.begin();
#endif
}

// Cek status WiFi. Saat baru tersambung: cetak IP dan kedipkan
// strip kedua hijau 3 kali sebagai tanda.
void cekWifi() {
#if PAKAI_WIFI
  static bool tadiTersambung = false;
  static bool mdnsJalan = false;
  bool tersambung = (WiFi.status() == WL_CONNECTED);

  if (tersambung && !tadiTersambung) {
    Serial.print("WiFi tersambung. Buka di browser HP: http://");
    Serial.println(WiFi.localIP());
    if (!mdnsJalan && MDNS.begin(NAMA_PERANGKAT)) {
      MDNS.addService("http", "tcp", 80);
      mdnsJalan = true;
    }
    for (int n = 0; n < 3; n++) {
      isiStrip(stripKedua, stripKedua.Color(0, 255, 0), JUMLAH_LED);
      stripKedua.show();
      tunggu(150);
      stripKedua.clear();
      stripKedua.show();
      tunggu(150);
    }
  } else if (!tersambung && tadiTersambung) {
    Serial.println("WiFi terputus, mencoba lagi...");
  }
  tadiTersambung = tersambung;
#endif
}


// =====================================================================
//  BAGIAN 12 : SETUP & LOOP
// =====================================================================

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // di D0 tetap butuh resistor 10k ke 3V3
  pinMode(POT_PIN, INPUT);

  Serial.begin(9600);
  Serial.println();
  Serial.println("ProMild Hammer");
  Serial.println("Remove all weight from scale");

  muatPengaturan();

  stripUtama.begin();
  stripKedua.begin();
  stripUtama.setBrightness(cfg.brightness);
  stripKedua.setBrightness(cfg.brightness);

  mulaiWifi();     // tidak menunggu; sambungan berjalan di latar belakang

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  // Dulu: scale.read_average() langsung dipanggil. Jika HX711 tidak
  // menjawab, program MACET di sini selamanya (LED, tombol, web mati).
  if (scale.wait_ready_timeout(2000)) {
    Serial.print("Zero factor: ");
    Serial.println(scale.read_average());
    waktuSensorAkhir = millis();
  } else {
    sensorOk = false;
    Serial.println("HX711 TIDAK TERDETEKSI! Cek kabel DT->D1, SCK->D2, VCC->3V3, GND.");
  }

  mulaiAudio();
  scale.set_scale(cfg.kalibrasi);
  tareAman();      // titik nol awal (landasan harus diam saat menyala)
  resetGame();
}

void loop() {
  layaniWeb();
  cekWifi();
  cekTombol();
  cekSensor();

  if (adaPukulan()) {
    tampilkanHasil();
    return;
  }

  animasiMeteor();
  jagaMusikIdle();
  cekKalibrasiSerial();
  tampilMonitorSerial();
}
