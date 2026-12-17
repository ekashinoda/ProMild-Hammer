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
 *    1. Saat menyala, titik nol sensor diambil. Jangan ada beban.
 *    2. Saat menunggu, strip utama menampilkan animasi meteor.
 *       Kecepatan animasi meteor dan animasi pukulan diatur di web.
 *    3. Nilai sensor = seberapa jauh bacaan load cell berubah dari titik
 *       nol, lalu dikalibrasi:
 *          nilai asli   = |bacaan - titik nol| / 10
 *          nilai sensor = (nilai asli - potong derau) x pengali
 *       Diam = 0 / kecil, ditekan atau dipukul = besar. Potong derau,
 *       pengali, dan penghalus diatur di web, atau otomatis lewat tombol
 *       "Kalibrasi otomatis" (atau ketik 'k' di Serial Monitor).
 *    4. Nilai sensor >= BATAS BAWAH -> pukulan. Nilai puncaknya diambil,
 *       strip naik sesuai pukulan dibanding BATAS ATAS, lalu berkedip.
 *       Jika mencapai batas atas, strip putih ikut berkedip lebih lama.
 *    5. SEMUA PENGATURAN LEWAT WEB (tanpa potensio, tanpa tombol).
 *       ESP tersambung ke hotspot HP (isi WIFI_SSID/WIFI_PASSWORD di
 *       Bagian 2). Buka http://<IP ESP> di browser HP: nilai sensor
 *       langsung + grafik, hasil pukulan, dan pengaturan batas bawah,
 *       batas atas, kalibrasi, kecerahan, kecepatan animasi, volume,
 *       musik idle. Pengaturan disimpan di memori flash (tetap ada
 *       setelah alat dimatikan).
 *    6. Serial Monitor (9600): satu baris setiap 0,5 detik berisi nilai
 *       sensor, nilai asli, batas bawah, batas atas, status, dan suara.
 *       Ketik 's' untuk hidup/mati monitor, 't' untuk nol-kan sensor,
 *       'k' untuk kalibrasi otomatis, 'a' untuk masuk/keluar mode aman.
 *    8. MODE AMAN: jika sensor terpicu terus, HX711 error, atau listrik
 *       dicabut-colok 3x cepat, pukulan & musik dimatikan, strip putih
 *       berkedip pelan, dan hotspot cadangan langsung menyala. Lihat Bagian 9B.
 *    7. Suara dari DFPlayer Mini (microSD): musik idle, bunyi pukulan,
 *       bunyi hasil (rendah/sedang/tinggi/penuh).
 *
 *  ISI SD CARD (FAT32, maks 32 GB) -> folder "01":
 *    01/001.mp3  musik idle (diulang)       01/004.mp3  hasil sedang
 *    01/002.mp3  bunyi pukulan              01/005.mp3  hasil tinggi
 *    01/003.mp3  hasil rendah               01/006.mp3  NILAI PENUH
 *
 *  ISI FILE (urut dari atas ke bawah)
 *    BAGIAN 1  : Pin hardware
 *    BAGIAN 2  : Pengaturan (angka-angka yang boleh diubah)
 *    BAGIAN 3  : Objek & variabel global
 *    BAGIAN 4  : Fungsi bantu LED
 *    BAGIAN 5  : Audio (DFPlayer Mini)
 *    BAGIAN 6  : Animasi idle & efek cadangan
 *    BAGIAN 7  : Pengaturan tersimpan & reset
 *    BAGIAN 8  : Sensor load cell (nilai sensor, kalibrasi & pukulan)
 *    BAGIAN 9  : Tampilan hasil pukulan
 *    BAGIAN 10 : Serial Monitor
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
//  Pin bebas: D0 dan A0 (dulu tombol & potensio, sekarang tidak dipakai),
//             D4 (GPIO2, LED biru bawaan board), RX/TX (USB Serial).
//  Jangan pakai SD2/SD3/CMD/CLK/SD0/SD1 (terhubung ke flash).

#define LED_PIN_UTAMA      D8   // strip utama (meteran): 2 strip LED addressable MERAH, data diparalel
#define LED_PIN_KEDUA      D3   // strip kedua (nilai penuh & tanda status): 1 strip LED addressable PUTIH
#define LOADCELL_DOUT_PIN  D1   // HX711 DOUT
#define LOADCELL_SCK_PIN   D2   // HX711 SCK

// DFPlayer Mini
#define DFPLAYER_TX_PIN    D5   // ESP kirim  -> DFPlayer RX (lewat resistor 1k)
#define DFPLAYER_RX_PIN    D6   // ESP terima <- DFPlayer TX (lewat resistor 1k)
#define DFPLAYER_BUSY_PIN  D7   // DFPlayer BUSY: LOW = sedang memutar


// =====================================================================
//  BAGIAN 2 : PENGATURAN (silakan ubah di sini)
// =====================================================================

// --- WiFi (hotspot HP) ---
#define PAKAI_WIFI   1                         // 1 = pakai web, 0 = tanpa WiFi
// Nama & password hotspot AWAL. Bisa diganti lewat web (kartu WiFi) dan
// tersimpan di EEPROM; setelah itu nilai di EEPROM yang dipakai.
const char* WIFI_SSID      = "HotspotHP";      // nama hotspot HP (huruf besar/kecil harus sama)
const char* WIFI_PASSWORD  = "12345678";       // password hotspot HP
// Hotspot CADANGAN dari alat sendiri: menyala jika hotspot HP gagal
// tersambung, supaya web tetap bisa dibuka (http://192.168.4.1) untuk
// memperbaiki nama/password hotspot.
const char* AP_NAMA        = "ProMild-Hammer";
const char* AP_PASSWORD    = "promild123";     // minimal 8 karakter
const unsigned long WIFI_TUNGGU_MS  = 30000;   // gagal menyambung selama ini -> hotspot cadangan
const unsigned long AP_COBA_LAGI_MS = 120000;  // hotspot cadangan tanpa HP tersambung -> coba hotspot HP lagi
const char* NAMA_PERANGKAT = "promild";        // alamat http://promild.local (jika HP mendukung)

// --- Nilai sensor ---
// nilai asli   = |bacaan HX711 - titik nol| / PEMBAGI_SENSOR
// nilai sensor = (nilai asli - potong derau) x pengali   (KALIBRASI, minimal 0)
// Contoh tanpa kalibrasi (potong derau 0, pengali 1): bacaan berubah 900
// -> nilai sensor 90. Nilai sensor inilah yang dibandingkan dengan batas
// bawah / batas atas. Potong derau, pengali & penghalus diatur di web.
const int PEMBAGI_SENSOR = 10;

// --- Nilai AWAL pengaturan ---
// Dipakai saat pertama kali menyala atau setelah "Default" di web.
// Setelah diubah lewat web, nilai yang tersimpan di flash yang dipakai.
const int   BATAS_BAWAH_AWAL = 30;     // nilai sensor >= ini = pukulan (makin kecil makin mudah terpicu)
const int   BATAS_ATAS_AWAL  = 300;    // nilai pukulan agar semua LED menyala (nilai penuh)
const int   BRIGHTNESS_AWAL  = 255;    // 0-255. Turunkan jika power supply kurang kuat
const int   VOLUME_AWAL      = 25;     // 0-30
const bool  MUSIK_IDLE_AWAL  = true;   // putar musik idle berulang saat menunggu
const float POTONG_DERAU_AWAL = 0;     // kalibrasi: nilai asli sampai angka ini dianggap 0
const float PENGALI_AWAL      = 1;     // kalibrasi: pembesar nilai sensor (1 = tidak diubah)
const int   PENGHALUS_AWAL    = 1;     // kalibrasi: rata-rata N bacaan terakhir (1 = mati)
const int   KECEPATAN_IDLE_AWAL  = 100; // kecepatan animasi meteor saat menunggu, % (100 = normal)
const int   KECEPATAN_PUKUL_AWAL = 100; // kecepatan animasi saat pukulan, % (kilatan, meteran naik, kedip)

// --- Kalibrasi otomatis (tombol di web / ketik 'k') ---
const unsigned long KALIBRASI_DIAM_MS  = 3000; // tahap 1: landasan jangan disentuh (ukur derau)
const unsigned long KALIBRASI_TEKAN_MS = 5000; // tahap 2: tekan / pukul sekuat-kuatnya
const int MAKS_PENGHALUS          = 10;        // penghalus terbesar yang boleh diisi di web
const int MAKS_PENGHALUS_OTOMATIS = 5;         // penghalus terbesar yang dipilih kalibrasi otomatis

// --- LED ---
#define JUMLAH_LED   26            // jumlah LED per strip
#define TIPE_LED     NEO_RGB       // LED satu warna: tidak berpengaruh (semua tampilan memakai PUTIH)

// --- Deteksi pukulan ---
const unsigned long JENDELA_PUNCAK_MS = 250;  // lama mencari nilai puncak pukulan
const float LAJU_TITIK_NOL = 0.02;            // seberapa cepat titik nol mengikuti drift saat diam
const unsigned long LAMA_TERTAHAN_MS = 3000;  // tidak tenang > 3 dtk setelah pukulan -> titik nol diulang

// --- MODE AMAN (darurat) ---
// Alat masuk mode aman jika:
//   1. listrik dicabut-colok / tombol RST ditekan NYALA_CEPAT_AMAN kali,
//      masing-masing kurang dari NYALA_NORMAL_MS setelah menyala;
//   2. sensor terpicu sendiri: AMAN_TIDAK_TENANG kali berturut-turut tidak
//      kembali tenang setelah "pukulan", atau AMAN_PICU_CEPAT "pukulan"
//      berturut-turut muncul kurang dari PICU_CEPAT_MS setelah sensor siap lagi;
//   3. SENSOR ERROR lebih dari AMAN_SENSOR_ERROR_MS (keluar sendiri saat normal).
// Saat mode aman: pukulan mati, musik mati, strip putih kedip pelan, hotspot cadangan
// langsung menyala (jika belum tersambung ke hotspot HP), derau diukur dan
// potong derau dinaikkan SEMENTARA (tidak disimpan). Keluar lewat web
// (Keluar mode aman / Kalibrasi otomatis berhasil) atau ketik 'a' di Serial.
const int  NYALA_CEPAT_AMAN    = 3;
const unsigned long NYALA_NORMAL_MS      = 10000;
const int  AMAN_TIDAK_TENANG   = 3;
const int  AMAN_PICU_CEPAT     = 6;
const unsigned long PICU_CEPAT_MS        = 800;
const unsigned long AMAN_SENSOR_ERROR_MS = 10000;
const unsigned long UKUR_DERAU_AMAN_MS   = 3000;

// --- Waktu animasi (pada kecepatan 100%) ---
// Semua jeda di bawah dibagi kecepatan animasi dari web:
//   jeda sebenarnya = jeda x 100 / kecepatan (%)
//   200% = 2x lebih cepat (jeda setengahnya), 50% = 2x lebih lambat.
// Kecepatan animasi idle  -> KECEPATAN_METEOR_MS
// Kecepatan animasi pukulan -> KECEPATAN_WIPE_MS, jeda meteran naik, JEDA_KEDIP_MS
const int  KECEPATAN_METEOR_MS = 30;  // jeda tiap langkah meteor (makin besar makin lambat)
const int  KECEPATAN_WIPE_MS   = 7;   // kilatan putih sebelum meteran naik
const int  JEDA_KEDIP_MS       = 100; // lama nyala / mati saat berkedip
const int  JUMLAH_KEDIP_NORMAL = 10;  // jumlah kedip pukulan biasa
const int  JUMLAH_KEDIP_MAX    = 30;  // jumlah kedip saat nilai penuh
const int  KECEPATAN_MIN       = 25;  // batas kecepatan animasi yang boleh diisi di web (%)
const int  KECEPATAN_MAKS      = 400;

// --- Monitor di Serial Monitor ---
bool       monitorSerialAktif = true;       // tampilkan data berkala (ketik 's' untuk hidup/mati)
const unsigned long JEDA_MONITOR_MS = 500; // jarak antar baris monitor

// --- Audio (DFPlayer Mini) ---
#define PAKAI_AUDIO        1       // 1 = pakai DFPlayer, 0 = tanpa suara
const int  FOLDER_SUARA      = 1;   // folder "01" di SD card
// Kejadian yang punya suara. Nomor file MP3 untuk tiap kejadian bisa
// diganti di web (bagian Suara); nilai awalnya 001-006.
const int  SUARA_IDLE        = 1;   // awal: 01/001.mp3
const int  SUARA_PUKULAN     = 2;   // awal: 01/002.mp3
const int  SUARA_RENDAH      = 3;   // awal: 01/003.mp3
const int  SUARA_SEDANG      = 4;   // awal: 01/004.mp3
const int  SUARA_TINGGI      = 5;   // awal: 01/005.mp3
const int  SUARA_PENUH       = 6;   // awal: 01/006.mp3
const int  JUMLAH_SUARA      = 6;
const int  FILE_MAKS         = 255; // DFPlayer: maksimal 255 file per folder
const int  BATAS_SEDANG_PERSEN = 40; // hasil >= 40% batas atas -> sedang
const int  BATAS_TINGGI_PERSEN = 80; // hasil >= 80% batas atas -> tinggi (100% = penuh)

// --- Warna ---
// LED yang terpasang satu warna (strip utama merah, strip kedua putih).
// Semua tampilan memakai PUTIH (ketiga kanal penuh) supaya LED satu warna
// pasti menyala, apa pun kanal yang tersambung di chip-nya. Tanda status
// dibedakan lewat POLA kedip, bukan warna.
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
bool          idleDijeda = false;      // tombol Stop di web: musik idle berhenti sampai suara berikutnya

// Pengaturan yang diubah lewat web, disimpan di flash (EEPROM).
struct Pengaturan {
  uint32_t kode;        // penanda data valid
  int      batasBawah;  // nilai sensor >= ini = pukulan
  int      batasAtas;   // nilai pukulan yang dianggap "penuh"
  int      brightness;  // kecerahan LED 0-255
  int      volume;      // volume DFPlayer 0-30
  bool     musikIdle;   // musik idle aktif / mati
  // Kalibrasi. Ditambahkan di AKHIR struct, supaya pengaturan yang
  // disimpan versi sebelumnya (tanpa kalibrasi) tetap terbaca.
  float    potongDerau; // nilai asli sampai angka ini dianggap 0
  float    pengali;     // nilai sensor = (nilai asli - potongDerau) x pengali
  int      penghalus;   // rata-rata N bacaan terakhir (1 = mati)
  // Kecepatan animasi (%), juga ditambahkan di AKHIR struct.
  int      kecepatanIdle;  // animasi meteor saat menunggu
  int      kecepatanPukul; // animasi saat pukulan
  // Nomor file MP3 (di folder 01) untuk tiap kejadian, juga di AKHIR struct.
  // fileSuara[0] = musik idle ... fileSuara[5] = nilai penuh.
  uint8_t  fileSuara[JUMLAH_SUARA];
  // WiFi (hotspot HP), juga sebelum checksum.
  char     wifiSsid[33];   // maksimal 32 karakter + penutup
  char     wifiPass[65];   // maksimal 63 karakter + penutup ("" = tanpa password)
  // Checksum (CRC32) semua isi di atas. Selalu kolom TERAKHIR: data yang
  // rusak / tertulis setengah terdeteksi saat menyala, lalu diganti nilai awal.
  uint32_t cekData;
};
const uint32_t KODE_PENGATURAN      = 0x504D4808;   // ganti jika isi struct / nilai awal diubah
// Kode versi sebelumnya: isinya tetap dipakai, kolom yang belum ada diisi nilai awal.
const uint32_t KODE_TANPA_WIFI      = 0x504D4807;   // sudah ada checksum, belum ada WiFi
const uint32_t KODE_TANPA_CEK       = 0x504D4806;   // sudah ada semua pengaturan, belum ada checksum
const uint32_t KODE_TANPA_FILE      = 0x504D4805;   // sudah ada kecepatan animasi, belum ada pilihan file suara
const uint32_t KODE_TANPA_KECEPATAN = 0x504D4804;   // sudah ada kalibrasi, belum ada kecepatan animasi
const uint32_t KODE_TANPA_KALIBRASI = 0x504D4803;   // belum ada kalibrasi & kecepatan animasi
Pengaturan cfg;

// Sensor
long          bacaanMentah   = 0;        // angka asli HX711 terbaru
float         bacaanHalus    = 0;        // rata-rata 'penghalus' bacaan terakhir (dipakai logika)
long          bufHalus[MAKS_PENGHALUS];  // bacaan terakhir untuk penghalus
int           isiHalus       = 0;        // jumlah bacaan di bufHalus
int           posHalus       = 0;        // posisi tulis berikutnya di bufHalus
float         titikNol       = 0;        // bacaan HX711 saat landasan diam (mengikuti drift)
float         titikNolLama   = 0;        // titik nol sebelum diambil ulang karena beban tertahan
bool          adaNolLama     = false;    // true jika titikNolLama berlaku (beban belum diangkat)
float         nilaiAsli      = 0;        // nilai sensor SEBELUM potong derau & pengali
int           nilaiSensor    = 0;        // nilai sensor setelah kalibrasi (lihat Bagian 8)
int           puncakWeb      = 0;        // nilai sensor terbesar sejak web terakhir membaca
int           puncakSerial   = 0;        // nilai sensor terbesar sejak baris Serial terakhir
int           asliWeb        = 0;        // nilai asli terbesar sejak web terakhir membaca
int           asliSerial     = 0;        // nilai asli terbesar sejak baris Serial terakhir
bool          siapPukul      = true;     // false sampai sensor tenang lagi setelah pukulan
unsigned long waktuTidakTenang = 0;      // sejak kapan sensor belum tenang
unsigned long waktuSensorAkhir = 0;      // kapan HX711 terakhir mengirim data
long          mentahSebelum  = 0;        // untuk deteksi bacaan membeku
int           jumlahMacet    = 0;        // bacaan 0 / -1 / saturasi berturut-turut
int           jumlahBeku     = 0;        // bacaan persis sama berturut-turut
bool          sensorOk       = true;     // false jika HX711 / kabel bermasalah
const char*   pesanSensor    = "";       // penjelasan jika sensor error

// Kalibrasi otomatis (lihat akhir Bagian 8)
int           tahapKalibrasi = 0;        // 0 = tidak, 1 = ukur diam, 2 = ukur tekanan
unsigned long waktuTahap     = 0;        // kapan tahap kalibrasi dimulai
struct UkurKalibrasi {                    // pengukuran untuk satu nilai penghalus
  float jumlah, kuadrat;                 // jumlah & jumlah kuadrat selisih saat diam
  float terkecil, terbesar;              // selisih terkecil & terbesar saat diam (bertanda)
  int   sampel;                          // jumlah bacaan saat diam
  float derau;                           // simpangan terbesar dari rata-rata saat diam
  float potong;                          // potong derau usulan
  float tekan;                           // nilai asli terbesar saat ditekan
};
UkurKalibrasi ukur[MAKS_PENGHALUS_OTOMATIS + 1];   // [1..5] = penghalus 1..5
bool          kalibrasiBerhasil = false; // hasil kalibrasi terakhir
String        pesanKalibrasi = "";       // penjelasan hasil kalibrasi terakhir (web & Serial)

// Hasil pukulan (juga untuk halaman web)
const int     JUMLAH_RIWAYAT = 10;
int           nilaiPukulan   = 0;        // nilai puncak pukulan yang sedang diproses
int           hasilTerakhir  = 0;        // nilai pukulan terakhir
int           persenTerakhir = 0;        // persen pukulan terakhir terhadap batas atas
int           rekor          = 0;        // pukulan tertinggi sejak dinyalakan
unsigned long jumlahPukulan  = 0;
int           riwayat[JUMLAH_RIWAYAT];   // pukulan terakhir, [0] = terbaru
int           isiRiwayat     = 0;
bool          sedangTampil   = false;    // true selama animasi hasil pukulan
int           suaraTerakhir  = 0;        // kejadian suara terakhir (SUARA_xxx, 0 = belum ada / tes dari web)
int           fileTerakhir   = 0;        // nomor file MP3 terakhir diputar (0 = belum ada)

// Mode aman
enum { AMAN_TIDAK, AMAN_NYALA_CEPAT, AMAN_TERPICU, AMAN_SENSOR, AMAN_MANUAL };
int           modeAman       = AMAN_TIDAK;   // alasan mode aman (AMAN_TIDAK = normal)
String        pesanAman      = "";           // penjelasan untuk web & Serial
int           jumlahTidakTenang = 0;         // "pukulan" berturut-turut yang tidak kembali tenang
int           jumlahPicuCepat   = 0;         // "pukulan" berturut-turut tepat setelah sensor siap
unsigned long waktuSiap          = 0;        // kapan sensor terakhir menjadi siap dipukul
unsigned long waktuMulaiError    = 0;        // kapan sensor mulai error (0 = tidak error)
unsigned long waktuSensorNormal  = 0;        // kapan sensor kembali normal saat mode aman
unsigned long waktuUkurAman      = 0;        // mulai ukur derau mode aman (0 = tidak mengukur)
float         derauAman          = 0;        // nilai asli terbesar saat ukur derau
bool          potongSementara    = false;    // potong derau dinaikkan mode aman, belum disimpan

#if PAKAI_WIFI
ESP8266WebServer server(80);
#endif
// Keadaan WiFi
enum { WIFI_MENYAMBUNG, WIFI_TERSAMBUNG, WIFI_CADANGAN };
int           modeWifi       = WIFI_MENYAMBUNG;
unsigned long waktuModeWifi  = 0;        // kapan modeWifi terakhir berubah
bool          wifiDiganti    = false;    // true: sambung ulang dengan nama/password baru
unsigned long waktuWifiDiganti = 0;

// Fungsi mode aman (Bagian 9B) yang dipakai lebih awal
void masukModeAman(int alasan, const char* ket);
void keluarModeAman(const char* sebab);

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

void tunggu(unsigned long ms);

// Tanda status di strip kedua: nyalakan penuh 'kali' kali.
void kedipStripKedua(int kali, unsigned long nyala, unsigned long mati) {
  for (int n = 0; n < kali; n++) {
    isiStrip(stripKedua, PUTIH, JUMLAH_LED);
    stripKedua.show();
    tunggu(nyala);
    stripKedua.clear();
    stripKedua.show();
    tunggu(mati);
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

// Jeda animasi sesuai kecepatan (%) dari web: 100 = jeda asli,
// 200 = setengahnya (2x lebih cepat), 50 = dua kalinya (2x lebih lambat).
unsigned long jedaAnimasi(unsigned long ms, int kecepatan) {
  if (kecepatan <= 0) return ms;
  return (ms * 100 + kecepatan / 2) / kecepatan;   // dibulatkan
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
  // Setelah reset, DFPlayer kembali ke volume 30 (MAKSIMAL) dan masih
  // membaca microSD 1-3 detik. Perintah volume yang dikirim terlalu cepat
  // diabaikan, jadi musik berbunyi penuh. Tunggu lalu kirim beberapa kali.
  delay(1000);
  for (int i = 0; i < 3; i++) {
    dfPlayer.volume(cfg.volume);
    delay(150);
  }
  Serial.print("DFPlayer siap, volume ");
  Serial.println(cfg.volume);
#endif
}

// Nama suara untuk ditampilkan di web dan Serial Monitor.
const char* namaSuara(int nomor) {
  if (nomor == SUARA_IDLE)    return "Musik idle";
  if (nomor == SUARA_PUKULAN) return "Bunyi pukulan";
  if (nomor == SUARA_RENDAH)  return "Hasil rendah";
  if (nomor == SUARA_SEDANG)  return "Hasil sedang";
  if (nomor == SUARA_TINGGI)  return "Hasil tinggi";
  if (nomor == SUARA_PENUH)   return "Nilai penuh";
  if (nomor == 0)             return "Tes dari web";
  return "-";
}

// Nomor file MP3 untuk satu kejadian (diatur di web).
int fileUntuk(int kejadian) {
  if (kejadian < 1 || kejadian > JUMLAH_SUARA) return kejadian;
  return cfg.fileSuara[kejadian - 1];
}

// Putar satu file dari folder suara. File baru menghentikan file lama.
// kejadian = SUARA_xxx, atau 0 untuk tes file dari web.
// Nama suara hanya dicetak jika berganti, supaya musik idle yang
// diputar ulang tidak memenuhi Serial Monitor.
void putarFile(int kejadian, int nomorFile) {
#if PAKAI_AUDIO
  if (kejadian != suaraTerakhir || nomorFile != fileTerakhir) {
    Serial.print("Suara: 01/");
    if (nomorFile < 100) Serial.print('0');
    if (nomorFile < 10)  Serial.print('0');
    Serial.print(nomorFile);
    Serial.print(".mp3 ");
    Serial.println(kejadian ? namaSuara(kejadian) : "Tes dari web");
  }
  // Volume dikirim ulang sebelum setiap suara: kalau perintah volume
  // sebelumnya terbuang (DFPlayer belum siap / derau kabel), suara tetap
  // mengikuti pengaturan, tidak kembali ke volume penuh.
  dfPlayer.volume(cfg.volume);
  delay(30);
  dfPlayer.playFolder(FOLDER_SUARA, nomorFile);
  waktuPerintahAudio = millis();
#endif
  suaraTerakhir = kejadian;            // untuk ditampilkan di web
  fileTerakhir  = nomorFile;
  idleDijeda    = false;
}

// Putar suara untuk satu kejadian (SUARA_xxx), memakai file pilihan di web.
void putarSuara(int kejadian) {
  putarFile(kejadian, fileUntuk(kejadian));
}

// Hentikan suara (tombol Stop di web).
// Musik idle juga berhenti sampai ada suara berikutnya (pukulan / tes).
void hentikanSuara() {
#if PAKAI_AUDIO
  dfPlayer.stop();
  waktuPerintahAudio = millis();
#endif
  idleDijeda = true;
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
  if (cfg.musikIdle && !idleDijeda && !audioSedangMain()) {
    putarSuara(SUARA_IDLE);
  }
}

// Pilih suara hasil berdasarkan persentase pukulan terhadap batas atas.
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
// Tidak memblok: hanya maju satu langkah setiap KECEPATAN_METEOR_MS
// (disesuaikan kecepatan animasi idle), jadi load cell dan web tetap
// terlayani terus.
void animasiMeteor() {
  if (millis() - waktuMeteorAkhir < jedaAnimasi(KECEPATAN_METEOR_MS, cfg.kecepatanIdle)) return;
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
//  BAGIAN 7 : PENGATURAN TERSIMPAN & RESET
// =====================================================================

// Nomor file suara awal: kejadian 1 = 001.mp3 ... kejadian 6 = 006.mp3.
void fileSuaraDefault() {
  for (int i = 0; i < JUMLAH_SUARA; i++) cfg.fileSuara[i] = i + 1;
}

// Nama & password hotspot awal dari Bagian 2.
void wifiDefault() {
  strncpy(cfg.wifiSsid, WIFI_SSID, sizeof(cfg.wifiSsid) - 1);
  cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = 0;
  strncpy(cfg.wifiPass, WIFI_PASSWORD, sizeof(cfg.wifiPass) - 1);
  cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = 0;
}

// Isi pengaturan dengan nilai awal dari Bagian 2.
void pengaturanDefault() {
  cfg.kode       = KODE_PENGATURAN;
  cfg.batasBawah = BATAS_BAWAH_AWAL;
  cfg.batasAtas  = BATAS_ATAS_AWAL;
  cfg.brightness = BRIGHTNESS_AWAL;
  cfg.volume     = VOLUME_AWAL;
  cfg.musikIdle  = MUSIK_IDLE_AWAL;
  cfg.potongDerau = POTONG_DERAU_AWAL;
  cfg.pengali     = PENGALI_AWAL;
  cfg.penghalus   = PENGHALUS_AWAL;
  cfg.kecepatanIdle  = KECEPATAN_IDLE_AWAL;
  cfg.kecepatanPukul = KECEPATAN_PUKUL_AWAL;
  fileSuaraDefault();
  wifiDefault();
}

// Jaga agar semua nilai masuk akal. Batas atas selalu di atas batas
// bawah (juga mencegah pembagian nol).
void rapikanPengaturan() {
  cfg.batasBawah = constrain(cfg.batasBawah, 1, 999999);
  cfg.batasAtas  = constrain(cfg.batasAtas, cfg.batasBawah + 1, 1000000);
  cfg.brightness = constrain(cfg.brightness, 5, 255);
  cfg.volume     = constrain(cfg.volume, 0, 30);
  if (isnan(cfg.potongDerau)) cfg.potongDerau = POTONG_DERAU_AWAL;
  if (isnan(cfg.pengali))     cfg.pengali     = PENGALI_AWAL;
  cfg.potongDerau = constrain(cfg.potongDerau, 0.0f, 100000.0f);
  cfg.pengali     = constrain(cfg.pengali, 0.001f, 1000.0f);
  cfg.penghalus   = constrain(cfg.penghalus, 1, MAKS_PENGHALUS);
  cfg.kecepatanIdle  = constrain(cfg.kecepatanIdle,  KECEPATAN_MIN, KECEPATAN_MAKS);
  cfg.kecepatanPukul = constrain(cfg.kecepatanPukul, KECEPATAN_MIN, KECEPATAN_MAKS);
  for (int i = 0; i < JUMLAH_SUARA; i++) {
    if (cfg.fileSuara[i] < 1) cfg.fileSuara[i] = i + 1;   // 0 tidak boleh
  }
  cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = 0;
  cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = 0;
  if (cfg.wifiSsid[0] == 0) wifiDefault();
}

bool simpanPengaturan();   // didefinisikan di bawah, dipakai muatPengaturan()

// CRC32 isi pengaturan (semua byte sebelum kolom cekData).
uint32_t crc32(const uint8_t* b, size_t n) {
  uint32_t crc = 0xFFFFFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= b[i];
    for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
  }
  return ~crc;
}
uint32_t hitungCek(const Pengaturan &p) {
  return crc32((const uint8_t*)&p, offsetof(Pengaturan, cekData));
}
// Versi 0x504D4807 (tanpa WiFi): checksum-nya ada di awal kolom wifiSsid
// (dibulatkan ke kelipatan 4) dan menghitung semua byte sebelumnya.
const size_t POSISI_CEK_TANPA_WIFI = (offsetof(Pengaturan, wifiSsid) + 3) & ~(size_t)3;

// Baca pengaturan dari flash. Jika belum pernah disimpan, atau datanya
// rusak, pakai nilai awal.
// Penghitung nyala cepat (mode aman), disimpan tepat SETELAH pengaturan.
struct HitungNyala { uint32_t tanda; uint8_t jumlah; };
const int      POSISI_HITUNG_NYALA = sizeof(Pengaturan);
const uint32_t TANDA_HITUNG_NYALA  = 0x4E59414C;
const int      UKURAN_EEPROM = sizeof(Pengaturan) + sizeof(HitungNyala);

void muatPengaturan() {
  EEPROM.begin(UKURAN_EEPROM);
  EEPROM.get(0, cfg);
  bool simpanUlang = false;
  if (cfg.kode == KODE_PENGATURAN) {
    if (cfg.cekData != hitungCek(cfg)) {
      Serial.println("Pengaturan RUSAK (checksum salah): pakai nilai awal");
      pengaturanDefault();
      simpanUlang = true;
    } else {
      Serial.println("Pengaturan dimuat dari EEPROM (checksum OK)");
    }
  } else if (cfg.kode == KODE_TANPA_WIFI) {
    // Versi sebelumnya: semua pengaturan + checksum, belum ada WiFi.
    uint32_t cekLama;
    EEPROM.get(POSISI_CEK_TANPA_WIFI, cekLama);
    if (cekLama != crc32((const uint8_t*)&cfg, POSISI_CEK_TANPA_WIFI)) {
      Serial.println("Pengaturan RUSAK (checksum salah): pakai nilai awal");
      pengaturanDefault();
    } else {
      Serial.println("Pengaturan lama dipakai, WiFi dari program (WIFI_SSID)");
      wifiDefault();
    }
    cfg.kode = KODE_PENGATURAN;
    simpanUlang = true;
  } else if (cfg.kode == KODE_TANPA_CEK) {
    // Versi sebelumnya: isinya lengkap, hanya belum ada checksum & WiFi.
    Serial.println("Pengaturan lama dipakai (checksum ditambahkan, WiFi dari program)");
    wifiDefault();
    cfg.kode = KODE_PENGATURAN;
    simpanUlang = true;
  } else if (cfg.kode == KODE_TANPA_KALIBRASI || cfg.kode == KODE_TANPA_KECEPATAN ||
      cfg.kode == KODE_TANPA_FILE) {
    // Disimpan versi sebelumnya: isi yang sudah ada tetap dipakai,
    // kolom yang belum ada di versi itu diisi nilai awal.
    Serial.print("Pengaturan lama dipakai, nilai awal untuk:");
    if (cfg.kode == KODE_TANPA_KALIBRASI) {
      Serial.print(" kalibrasi,");
      cfg.potongDerau = POTONG_DERAU_AWAL;
      cfg.pengali     = PENGALI_AWAL;
      cfg.penghalus   = PENGHALUS_AWAL;
    }
    if (cfg.kode != KODE_TANPA_FILE) {
      Serial.print(" kecepatan animasi,");
      cfg.kecepatanIdle  = KECEPATAN_IDLE_AWAL;
      cfg.kecepatanPukul = KECEPATAN_PUKUL_AWAL;
    }
    Serial.println(" file suara, WiFi");
    fileSuaraDefault();
    wifiDefault();
    cfg.kode = KODE_PENGATURAN;
    simpanUlang = true;
  } else {
    Serial.println("Pengaturan: belum pernah disimpan, pakai nilai awal");
    pengaturanDefault();
  }
  rapikanPengaturan();
  if (simpanUlang) simpanPengaturan();
}

// Cetak pengaturan sensor & animasi ke Serial Monitor (satu baris).
void cetakPengaturan() {
  Serial.print("batas bawah ");
  Serial.print(cfg.batasBawah);
  Serial.print(" | batas atas ");
  Serial.print(cfg.batasAtas);
  Serial.print(" | potong derau ");
  Serial.print(cfg.potongDerau, 2);
  Serial.print(" | pengali ");
  Serial.print(cfg.pengali, 3);
  Serial.print(" | penghalus ");
  Serial.print(cfg.penghalus);
  Serial.print(" | animasi idle ");
  Serial.print(cfg.kecepatanIdle);
  Serial.print("% | animasi pukulan ");
  Serial.print(cfg.kecepatanPukul);
  Serial.println("%");
}

// Simpan pengaturan ke flash, lalu baca ulang untuk memastikan.
// false jika flash gagal ditulis.
bool simpanPengaturan() {
  potongSementara = false;               // potong derau sementara ikut tersimpan
  cfg.kode    = KODE_PENGATURAN;
  cfg.cekData = hitungCek(cfg);
  EEPROM.put(0, cfg);
  bool ok = EEPROM.commit();
  // Baca ulang LANGSUNG DARI FLASH (end() membuang salinan di RAM, begin()
  // membaca sektor flash lagi), jadi yang dicek benar-benar isi flash.
  EEPROM.end();
  EEPROM.begin(UKURAN_EEPROM);
  Pengaturan baca;
  EEPROM.get(0, baca);
  ok = ok && memcmp(&baca, &cfg, sizeof(Pengaturan)) == 0;
  Serial.print(ok ? "Pengaturan disimpan: " : "GAGAL menyimpan pengaturan ke EEPROM! ");
  cetakPengaturan();
  return ok;
}

// Terapkan pengaturan ke LED dan DFPlayer.
// (Batas, kalibrasi & kecepatan animasi langsung terpakai, tidak perlu diterapkan.)
void terapkanPengaturan() {
  stripUtama.setBrightness(cfg.brightness);
  stripKedua.setBrightness(cfg.brightness);
#if PAKAI_AUDIO
  dfPlayer.volume(cfg.volume);
  if (!cfg.musikIdle) dfPlayer.stop();
#endif
}

// Kembali ke kondisi siap: LED mati. Dipanggil setelah setiap pukulan.
// Sensor TIDAK di-nol-kan di sini: tepat setelah pukulan landasan masih
// bergetar / masih ditekan, jadi titik nol bisa salah. Drift ditangani
// titik nol yang mengikuti pelan-pelan saat diam (Bagian 8).
void resetGame() {
  matikanSemua();
  nilaiPukulan     = 0;
  sedangTampil     = false;
  waktuTidakTenang = millis();           // hitung "tidak tenang" mulai dari sekarang
  waktuSensorAkhir = millis();           // selama animasi sensor memang tidak dibaca (bukan error)
}


// =====================================================================
//  BAGIAN 8 : SENSOR LOAD CELL (NILAI SENSOR & DETEKSI PUKULAN)
// =====================================================================
//  Nilai sensor dihitung dalam dua langkah:
//      nilai asli   = |bacaan HX711 - titik nol| / PEMBAGI_SENSOR
//      nilai sensor = (nilai asli - potong derau) x pengali   (minimal 0)
//  - Selalu positif, jadi tetap terbaca walau kabel A+/A- terbalik.
//  - Titik nol diambil saat menyala (atau tombol "Nol-kan sensor" di
//    web / ketik 't'), lalu pelan-pelan mengikuti drift saat diam.
//  - KALIBRASI (diatur di web):
//      potong derau : derau saat diam dibuang, jadi saat diam nilai = 0
//      pengali      : memperbesar nilai, supaya sinyal kecil tetap bisa
//                     mencapai batas bawah & batas atas
//      penghalus N  : bacaan HX711 = rata-rata N bacaan terakhir. Nilai
//                     saat diam lebih tenang, tetapi pukulan yang sangat
//                     singkat terbaca lebih kecil. 1 = mati.
//
//  Logika pukulan (sederhana):
//    1. Siap & nilai sensor >= batas bawah -> PUKULAN.
//       Nilai terbesar selama 250 ms diambil sebagai hasil.
//    2. Setelah pukulan, tunggu nilai sensor < setengah batas bawah
//       (tenang) sebelum bisa memicu lagi: 1 pukulan = 1 hasil.
//    3. Jika tidak tenang dalam 3 detik (ada beban tertahan / titik nol
//       bergeser), titik nol diambil ulang di posisi itu. Saat beban itu
//       diangkat, bacaan kembali ke titik nol lama: dikenali sebagai
//       "beban diangkat", bukan pukulan.
//
//  Kalibrasi otomatis ada di akhir bagian ini.

// Simpan satu bacaan HX711 ke penghalus.
void simpanKePenghalus(long mentah) {
  bufHalus[posHalus] = mentah;
  posHalus = (posHalus + 1) % MAKS_PENGHALUS;
  if (isiHalus < MAKS_PENGHALUS) isiHalus++;
}

// Rata-rata 'n' bacaan terakhir di penghalus.
float rataTerakhir(int n) {
  if (n > isiHalus) n = isiHalus;
  if (n < 1) return bacaanMentah;
  long jumlah = 0;
  for (int i = 1; i <= n; i++) {
    jumlah += bufHalus[(posHalus - i + MAKS_PENGHALUS) % MAKS_PENGHALUS];
  }
  return (float)jumlah / n;
}

// Nilai asli (sebelum potong derau & pengali) dari bacaan HX711.
float hitungAsli(float bacaan) {
  return fabsf(bacaan - titikNol) / PEMBAGI_SENSOR;
}

// KALIBRASI: nilai sensor = (nilai asli - potong derau) x pengali, minimal 0.
// Maksimal 9.999.999 (10x batas atas terbesar), supaya hitungan persen
// (nilai x 100) dan jumlah LED (nilai x 26) tidak melebihi batas int 32-bit.
int kalibrasi(float asli) {
  float nilai = (asli - cfg.potongDerau) * cfg.pengali;
  if (nilai <= 0) return 0;
  if (nilai > 9999999.0f) return 9999999;
  return (int)lroundf(nilai);
}

// Bacaan HX711 yang pasti salah:
//  - 0 atau -1           : kabel DT lepas (pin mengambang)
//  - 8388607 / -8388608  : SATURASI, kabel load cell E+/E-/A+/A- lepas
bool bacaanRusak(long mentah) {
  return mentah == 0 || mentah == -1 || mentah >= 8388607 || mentah <= -8388608;
}

// Nol-kan sensor: titik nol = rata-rata 10 bacaan saat landasan diam.
// Tidak macet walau HX711 tidak tersambung (batas waktu 2 detik).
// (scale.tare() bawaan library menunggu HX711 selamanya, sehingga LED
//  dan web ikut berhenti jika sensor bermasalah.)
bool nolkanSensor() {
  long jumlah = 0;
  int  n = 0;
  unsigned long mulai = millis();
  while (n < 10 && millis() - mulai < 2000) {
    if (scale.is_ready()) {
      long mentah = scale.read();
      if (!bacaanRusak(mentah)) {
        jumlah += mentah;
        n++;
      }
    }
    yield();
  }
  if (n < 3) {
    sensorOk = false;
    pesanSensor = "HX711 TIDAK MENGIRIM DATA";
    Serial.println("Nol-kan GAGAL: tidak ada bacaan HX711 yang benar. Cek kabel DT->D1, SCK->D2, VCC, GND & load cell.");
    return false;
  }
  titikNol    = (float)jumlah / n;
  bacaanHalus = titikNol;
  isiHalus    = 0;                       // penghalus mulai dari awal
  posHalus    = 0;
  adaNolLama  = false;
  nilaiAsli   = 0;
  nilaiSensor = 0;
  siapPukul   = true;
  waktuSiap = millis();
  waktuSensorAkhir = millis();
  Serial.print("Sensor di-nol-kan (bacaan HX711 saat diam: ");
  Serial.print(lroundf(titikNol));
  Serial.println(")");
  return true;
}

// Baca HX711 satu kali (panggil hanya jika scale.is_ready()).
// Mengisi bacaanMentah, bacaanHalus, nilaiAsli & nilaiSensor, dan memeriksa kabel.
// Mengembalikan false jika bacaan ini tidak boleh dipakai (rusak / sensor error).
bool bacaSensor() {
  bacaanMentah = scale.read();
  waktuSensorAkhir = millis();
  bool tadiError = !sensorOk;

  // Satu-dua bacaan rusak diabaikan. 20 berturut-turut = SENSOR ERROR.
  // Mentah persis sama terus juga error: HX711 24-bit selalu sedikit
  // bergoyang, jadi angka yang membeku berarti sinyal tidak masuk.
  bool rusak = bacaanRusak(bacaanMentah);
  if (rusak) { if (jumlahMacet < 1000) jumlahMacet++; }
  else       jumlahMacet = 0;
  if (bacaanMentah == mentahSebelum) { if (jumlahBeku < 1000) jumlahBeku++; }
  else                               jumlahBeku = 0;
  mentahSebelum = bacaanMentah;

  if (jumlahMacet >= 20) {
    sensorOk = false;
    pesanSensor = (bacaanMentah == 0 || bacaanMentah == -1)
                  ? "MENTAH 0/-1: kabel DT lepas"
                  : "SATURASI: kabel load cell E+/E-/A+/A- lepas";
  } else if (jumlahBeku >= 50) {
    sensorOk = false;
    pesanSensor = "MENTAH MEMBEKU: cek load cell & kabel A+/A-";
  } else if (!rusak) {
    sensorOk = true;
    pesanSensor = "";
  }

  // Bacaan rusak tidak dipakai, supaya tidak terhitung sebagai pukulan.
  if (rusak) {
    nilaiSensor = 0;
    return false;
  }

  // Sensor baru pulih (mis. kabel tersambung lagi): titik nol lama tidak
  // berlaku, ambil ulang (rata-rata 10 bacaan).
  if (sensorOk && tadiError) {
    Serial.println("Sensor normal kembali -> titik nol diambil ulang");
    nolkanSensor();
    return false;
  }

  simpanKePenghalus(bacaanMentah);
  bacaanHalus = rataTerakhir(cfg.penghalus);
  nilaiAsli   = hitungAsli(bacaanHalus);
  nilaiSensor = kalibrasi(nilaiAsli);
  if (nilaiSensor > puncakWeb)    puncakWeb    = nilaiSensor;
  if (nilaiSensor > puncakSerial) puncakSerial = nilaiSensor;
  int asli = (int)lroundf(nilaiAsli);
  if (asli > asliWeb)    asliWeb    = asli;
  if (asli > asliSerial) asliSerial = asli;
  return sensorOk;
}

// Cek apakah HX711 masih mengirim data (dipanggil dari loop).
// Normalnya data datang 10 atau 80 kali per detik.
void cekSensor() {
  if (millis() - waktuSensorAkhir > 2000) {
    if (sensorOk) Serial.println("HX711 TIDAK MENGIRIM DATA - cek kabel DT->D1, SCK->D2, VCC, GND.");
    sensorOk = false;
    pesanSensor = "HX711 TIDAK MENGIRIM DATA";
  }
}

// Pukulan hanya berlangsung sesaat, jadi bacaan pertama belum tentu
// puncaknya. Ambil nilai sensor terbesar selama JENDELA_PUNCAK_MS.
// Dengan penghalus nilai naik lebih lambat, jadi jendela ditambah 100 ms
// (satu bacaan pada 10 sampel/detik) untuk setiap bacaan yang dirata-rata.
int ambilNilaiPuncak() {
  int puncak = nilaiSensor;
  unsigned long jendela = JENDELA_PUNCAK_MS + (unsigned long)(cfg.penghalus - 1) * 100;
  unsigned long mulai = millis();
  while (millis() - mulai < jendela) {
    if (scale.is_ready() && bacaSensor()) {
      if (nilaiSensor > puncak) puncak = nilaiSensor;
    }
    yield();
  }
  return puncak;
}

// Cek apakah ada pukulan. Mengembalikan true jika ada,
// dan nilainya disimpan di 'nilaiPukulan'.
bool adaPukulan() {
  if (!scale.is_ready()) return false;   // jangan menunggu HX711
  if (!bacaSensor()) return false;       // bacaan rusak / sensor error, jangan dianggap pukulan

  // Setelah pukulan: tunggu tenang dulu.
  if (!siapPukul) {
    if (nilaiSensor < cfg.batasBawah / 2.0) {
      siapPukul = true;                  // sudah tenang, siap pukulan berikutnya
      waktuSiap = millis();
      jumlahTidakTenang = 0;
    } else if (millis() - waktuTidakTenang > LAMA_TERTAHAN_MS) {
      Serial.println("Sensor tidak kembali tenang -> titik nol diambil ulang");
      jumlahTidakTenang++;
      if (!adaNolLama) {                 // ingat titik nol tanpa beban
        titikNolLama = titikNol;
        adaNolLama   = true;
      }
      titikNol  = bacaanHalus;
      siapPukul = true;
      waktuSiap = millis();
    }
    return false;
  }

  // Di bawah batas bawah = diam: titik nol mengikuti drift pelan-pelan.
  if (nilaiSensor < cfg.batasBawah) {
    titikNol += (bacaanHalus - titikNol) * LAJU_TITIK_NOL;
    // Titik nol sudah dekat lagi dengan titik nol lama: tidak perlu diingat.
    if (adaNolLama && kalibrasi(hitungAsli(titikNolLama)) < cfg.batasBawah) adaNolLama = false;
    return false;
  }

  // Nilai sensor >= batas bawah = PUKULAN: ambil puncaknya.
  int nilaiPemicu = nilaiSensor;
  nilaiPukulan = ambilNilaiPuncak();

  // Beban yang tadi tertahan diangkat: bacaan kembali ke titik nol lama.
  // Itu bukan pukulan -> pakai lagi titik nol lama.
  if (adaNolLama && fabsf(bacaanHalus - titikNolLama) < fabsf(bacaanHalus - titikNol)) {
    Serial.println("Beban diangkat -> kembali ke titik nol lama (bukan pukulan)");
    titikNol   = titikNolLama;
    adaNolLama = false;
    return false;
  }

  // Terpicu tepat setelah sensor siap lagi: kemungkinan derau, bukan palu
  // (orang perlu waktu untuk mengangkat & mengayunkan palu).
  if (millis() - waktuSiap < PICU_CEPAT_MS) jumlahPicuCepat++;
  else                                               jumlahPicuCepat = 0;

  Serial.print("PUKULAN! nilai sensor ");
  Serial.print(nilaiPemicu);
  Serial.print(" >= batas bawah ");
  Serial.println(cfg.batasBawah);
  siapPukul = false;
  waktuTidakTenang = millis();
  return true;
}

// ---------------------------------------------------------------------
//  KALIBRASI OTOMATIS (tombol di web / ketik 'k' di Serial Monitor)
// ---------------------------------------------------------------------
//  Tahap 1 (3 detik): landasan JANGAN disentuh -> ukur derau (nilai asli
//                     terbesar saat diam). Strip utama menyala tetap.
//  Tahap 2 (5 detik): TEKAN / PUKUL sekuat-kuatnya -> ukur tekanan
//                     terbesar. Strip utama berkedip.
//  (Strip makin pendek = sisa waktu tahap itu.)
//  Akhir tahap 1: titik nol = rata-rata bacaan saat diam (lebih tepat).
//  Hasil, langsung disimpan:
//    potong derau = 5x RMS derau (atau 1,5x derau terbesar jika lebih
//                   besar) -> saat diam nilai sensor tetap 0, juga untuk
//                   derau yang jarang muncul
//    pengali      = batas atas / (tekanan - potong derau)
//                                         -> tekanan terkuat = batas atas
//    batas bawah  = 10% batas atas
//    penghalus    = 1..5. Derau & tekanan diukur untuk kelima penghalus
//                   sekaligus; dipilih yang terkecil dengan tekanan >= 1,5x
//                   potong derau (sinyal cukup jelas). Jika tidak ada,
//                   dipilih yang paling jelas dan muncul peringatan
//                   SINYAL LEMAH.
//  Selama kalibrasi pukulan tidak dideteksi.

// Mulai kalibrasi otomatis. false jika HX711 tidak mengirim data.
bool mulaiKalibrasi() {
  kalibrasiBerhasil = false;
  if (!nolkanSensor()) {                 // titik nol baru (landasan diam)
    pesanKalibrasi = F("Kalibrasi batal: HX711 tidak mengirim data.");
    Serial.println(pesanKalibrasi);
    return false;
  }
  memset(ukur, 0, sizeof(ukur));
  pesanKalibrasi = "";
  tahapKalibrasi = 1;
  waktuTahap = millis();
  matikanSemua();
  Serial.println("KALIBRASI 1/2: jangan sentuh landasan (3 detik)...");
  return true;
}

// Sisa waktu tahap kalibrasi dalam detik (untuk web).
int sisaDetikKalibrasi() {
  if (tahapKalibrasi == 0) return 0;
  unsigned long lama  = (tahapKalibrasi == 1) ? KALIBRASI_DIAM_MS : KALIBRASI_TEKAN_MS;
  unsigned long jalan = millis() - waktuTahap;
  if (jalan >= lama) return 0;
  return (int)((lama - jalan + 999) / 1000);
}

// Strip utama menunjukkan sisa waktu tahap kalibrasi.
// kedip = false: menyala tetap (tahap 1, jangan sentuh).
// kedip = true : berkedip cepat (tahap 2, tekan / pukul).
void tampilProgresKalibrasi(bool kedip, unsigned long lama) {
  static unsigned long waktuAkhir = 0;
  if (millis() - waktuAkhir < 100) return;
  waktuAkhir = millis();
  unsigned long jalan = millis() - waktuTahap;
  int sisa = JUMLAH_LED - (int)(jalan * JUMLAH_LED / lama);
  stripUtama.clear();
  if (!kedip || (millis() / 200) % 2 == 0) isiStrip(stripUtama, PUTIH, sisa);
  stripUtama.show();
}

// Strip kedua: 2 kedip lambat = berhasil, 8 kedip cepat = gagal.
void kedipKalibrasi(bool berhasil) {
  stripUtama.clear();
  stripUtama.show();
  if (berhasil) kedipStripKedua(2, 600, 400);
  else          kedipStripKedua(8, 80, 80);
}

// Catat derau (tahap 1) atau tekanan (tahap 2) untuk penghalus
// 1..MAKS_PENGHALUS_OTOMATIS sekaligus.
void catatKalibrasi() {
  for (int n = 1; n <= MAKS_PENGHALUS_OTOMATIS; n++) {
    if (isiHalus < n) continue;          // rata-rata n bacaan belum lengkap
    float selisih = (rataTerakhir(n) - titikNol) / PEMBAGI_SENSOR;
    UkurKalibrasi &u = ukur[n];
    if (tahapKalibrasi == 1) {
      if (u.sampel == 0 || selisih < u.terkecil) u.terkecil = selisih;
      if (u.sampel == 0 || selisih > u.terbesar) u.terbesar = selisih;
      u.jumlah  += selisih;
      u.kuadrat += selisih * selisih;
      u.sampel++;
    } else if (fabsf(selisih) > u.tekan) {
      u.tekan = fabsf(selisih);
    }
  }
}

// Akhir tahap 1: titik nol = rata-rata bacaan saat diam, lalu hitung
// derau dan potong derau untuk tiap penghalus.
void akhirTahapDiam() {
  if (ukur[1].sampel > 0) titikNol += ukur[1].jumlah / ukur[1].sampel * PEMBAGI_SENSOR;
  for (int n = 1; n <= MAKS_PENGHALUS_OTOMATIS; n++) {
    UkurKalibrasi &u = ukur[n];
    if (u.sampel == 0) continue;
    float rata    = u.jumlah / u.sampel;
    float varians = u.kuadrat / u.sampel - rata * rata;
    float rms     = (varians > 0) ? sqrtf(varians) : 0;
    float keAtas  = u.terbesar - rata;
    float keBawah = rata - u.terkecil;
    u.derau = (keAtas > keBawah) ? keAtas : keBawah;
    float dariRms  = 5.0f * rms;
    float dariMaks = 1.5f * u.derau;
    u.potong = ceilf(dariRms > dariMaks ? dariRms : dariMaks);
  }
}

// Hitung hasil kalibrasi, simpan, dan beri tahu lewat Serial, web & LED.
void selesaiKalibrasi() {
  tahapKalibrasi = 0;
  siapPukul = false;                     // tunggu landasan dilepas dulu
  waktuTidakTenang = millis();

  // Pilih penghalus terkecil yang sinyalnya cukup jelas
  // (tekanan >= 1,5x potong derau); jika tidak ada, yang paling jelas.
  int   pilih = 1;
  float rasioPilih = -1;
  for (int n = 1; n <= MAKS_PENGHALUS_OTOMATIS; n++) {
    if (ukur[n].sampel == 0) continue;
    float rasio = ukur[n].tekan / (ukur[n].potong < 1 ? 1 : ukur[n].potong);
    if (rasio > rasioPilih) { pilih = n; rasioPilih = rasio; }
    if (rasio >= 1.5f) break;
  }
  float derau   = ukur[pilih].derau;
  float potong  = ukur[pilih].potong;
  float tekanan = ukur[pilih].tekan;
  float rentang = tekanan - potong;

  String p;
  p.reserve(260);
  if (rentang < 1) {
    kalibrasiBerhasil = false;
    p = F("GAGAL: tekanan terbesar (");
    p += lroundf(tekanan);
    p += F(") belum melewati batas derau (");
    p += lroundf(potong);
    p += F("; derau diam ");
    p += lroundf(derau);
    p += F("). Ulangi dan tekan lebih kuat. Jika tetap kecil, cek pemasangan load cell.");
  } else {
    kalibrasiBerhasil = true;
    cfg.penghalus   = pilih;
    cfg.potongDerau = potong;
    cfg.pengali     = cfg.batasAtas / rentang;
    cfg.batasBawah  = (int)lroundf(cfg.batasAtas * 0.1f);
    rapikanPengaturan();
    simpanPengaturan();
    p = F("Berhasil: derau diam ");
    p += lroundf(derau);
    p += F(", tekanan terbesar ");
    p += lroundf(tekanan);
    p += F(" -> potong derau ");
    p += String(cfg.potongDerau, 0);
    p += F(", pengali ");
    p += String(cfg.pengali, 3);
    p += F(", penghalus ");
    p += cfg.penghalus;
    p += F(", batas bawah ");
    p += cfg.batasBawah;
    p += '.';
    if (rasioPilih < 1.5f) {
      p += F(" SINYAL LEMAH: tekanan hanya sedikit di atas derau, lampu bisa sulit terpicu atau terpicu sendiri. Cek pemasangan load cell.");
    }
  }
  pesanKalibrasi = p;
  Serial.print("KALIBRASI ");
  Serial.println(pesanKalibrasi);
  kedipKalibrasi(kalibrasiBerhasil);
  if (kalibrasiBerhasil) potongSementara = false;   // potong derau sudah tersimpan
  if (kalibrasiBerhasil && modeAman) keluarModeAman("kalibrasi berhasil");
}

// Dipanggil dari loop() selama kalibrasi (pengganti deteksi pukulan).
void jalankanKalibrasi() {
  if (scale.is_ready() && bacaSensor()) {
    catatKalibrasi();
  }
  if (!sensorOk) {
    tahapKalibrasi = 0;
    kalibrasiBerhasil = false;
    pesanKalibrasi = F("Kalibrasi batal: sensor error.");
    Serial.println(pesanKalibrasi);
    matikanSemua();
    return;
  }
  if (tahapKalibrasi == 1) {
    tampilProgresKalibrasi(false, KALIBRASI_DIAM_MS);
    if (millis() - waktuTahap >= KALIBRASI_DIAM_MS) {
      akhirTahapDiam();
      tahapKalibrasi = 2;
      waktuTahap = millis();
      Serial.println("KALIBRASI 2/2: TEKAN / PUKUL sekuat-kuatnya sekarang (5 detik)!");
    }
  } else {
    tampilProgresKalibrasi(true, KALIBRASI_TEKAN_MS);
    if (millis() - waktuTahap >= KALIBRASI_TEKAN_MS) selesaiKalibrasi();
  }
}


// =====================================================================
//  BAGIAN 9 : TAMPILAN HASIL PUKULAN
// =====================================================================

// Semua jeda di bagian ini mengikuti kecepatan animasi pukulan (web).

// Kilatan putih dari bawah ke atas (pembuka sebelum meteran naik).
void kilatanPutih() {
  stripKedua.clear();
  stripKedua.show();
  for (int i = 0; i < JUMLAH_LED; i++) {
    stripUtama.setPixelColor(i, PUTIH);
    stripUtama.show();
    tunggu(jedaAnimasi(KECEPATAN_WIPE_MS, cfg.kecepatanPukul));
  }
  stripUtama.clear();
}

// Meteran naik sampai 'jumlahLed'. Makin tinggi, makin lambat naiknya.
void meteranNaik(int jumlahLed) {
  for (int j = 0; j < jumlahLed; j++) {
    stripUtama.setPixelColor(j, PUTIH);
    stripUtama.show();

    // jeda bertambah sesuai tinggi hasil (nilai sama seperti program asli)
    unsigned long jeda = 0;
    if (jumlahLed <= 10) jeda += j * 5;
    if (jumlahLed > 10)  jeda += j * 7;
    if (jumlahLed > 20)  jeda += j * 10;
    if (jumlahLed > 30)  jeda += j * 12;
    if (jumlahLed > 40)  jeda += j * 15;
    if (jumlahLed > 50)  jeda += j * 17;
    tunggu(jedaAnimasi(jeda, cfg.kecepatanPukul));
  }
}

// Kedipkan hasil. Saat skala penuh, strip kedua ikut berkedip.
void kedipHasil(int jumlahLed, bool skalaPenuh) {
  int jumlahKedip = skalaPenuh ? JUMLAH_KEDIP_MAX : JUMLAH_KEDIP_NORMAL;
  unsigned long jeda = jedaAnimasi(JEDA_KEDIP_MS, cfg.kecepatanPukul);

  for (int n = 0; n < jumlahKedip; n++) {
    // nyala
    isiStrip(stripUtama, PUTIH, jumlahLed);
    if (skalaPenuh) isiStrip(stripKedua, PUTIH, JUMLAH_LED);
    stripUtama.show();
    stripKedua.show();
    tunggu(jeda);

    // mati
    isiStrip(stripUtama, MATI, jumlahLed);
    if (skalaPenuh) isiStrip(stripKedua, MATI, JUMLAH_LED);
    stripUtama.show();
    stripKedua.show();
    tunggu(jeda);
  }
}

// Ubah nilai pukulan menjadi jumlah LED (dibanding batas atas), lalu tampilkan.
void tampilkanHasil() {
  int jumlahLed = map(nilaiPukulan, 0, cfg.batasAtas, 0, JUMLAH_LED);
  bool skalaPenuh = (jumlahLed >= JUMLAH_LED);
  jumlahLed = constrain(jumlahLed, 0, JUMLAH_LED);

  int persen = (long)nilaiPukulan * 100 / cfg.batasAtas;

  // catat untuk halaman web
  sedangTampil   = true;
  hasilTerakhir  = nilaiPukulan;
  persenTerakhir = persen;
  if (nilaiPukulan > rekor) rekor = nilaiPukulan;
  jumlahPukulan++;
  for (int i = JUMLAH_RIWAYAT - 1; i > 0; i--) riwayat[i] = riwayat[i - 1];
  riwayat[0] = nilaiPukulan;
  if (isiRiwayat < JUMLAH_RIWAYAT) isiRiwayat++;

  Serial.print("Hasil: ");
  Serial.print(nilaiPukulan);
  Serial.print(" -> ");
  Serial.print(jumlahLed);
  Serial.print(" LED (");
  Serial.print(persen);
  Serial.println("% batas atas)");

  putarSuara(SUARA_PUKULAN);                     // "DUG!" + meteran naik
  kilatanPutih();
  meteranNaik(jumlahLed);
  putarSuara(suaraHasil(persen, skalaPenuh));    // suara hasil saat berkedip
  kedipHasil(jumlahLed, skalaPenuh);

  resetGame();
}


// =====================================================================
//  BAGIAN 9B : MODE AMAN (DARURAT)
// =====================================================================
//  Lihat penjelasan & pengaturan di Bagian 2 (--- MODE AMAN ---).

#if PAKAI_WIFI
void mulaiCadangan();   // Bagian 11
#endif

// Masuk mode aman. 'alasan' = AMAN_xxx, 'ket' = penjelasan singkat.
void masukModeAman(int alasan, const char* ket) {
  if (modeAman) return;
  modeAman = alasan;
  pesanAman = ket;
  tahapKalibrasi = 0;
  hentikanSuara();
  matikanSemua();
  Serial.print("=== MODE AMAN: ");
  Serial.print(ket);
  Serial.println(" ===");
  Serial.println("Pukulan dimatikan. Atur lewat web, lalu tekan 'Keluar mode aman' (atau ketik a).");
  // Mulai ukur derau (bukan untuk sensor error: bacaannya tidak bisa dipakai).
  if (alasan != AMAN_SENSOR && nolkanSensor()) {
    waktuUkurAman = millis();
    if (waktuUkurAman == 0) waktuUkurAman = 1;
    derauAman = 0;
  }
#if PAKAI_WIFI
  // Pastikan web bisa dibuka: hotspot cadangan langsung, tanpa menunggu.
  if (modeWifi != WIFI_TERSAMBUNG && modeWifi != WIFI_CADANGAN) mulaiCadangan();
#endif
}

// Keluar mode aman, kembali normal.
void keluarModeAman(const char* sebab) {
  if (!modeAman) return;
  modeAman = AMAN_TIDAK;
  waktuUkurAman = 0;
  jumlahTidakTenang = 0;
  jumlahPicuCepat = 0;
  waktuMulaiError = 0;
  matikanSemua();
  Serial.print("Mode aman selesai (");
  Serial.print(sebab);
  Serial.println(")");
  if (sensorOk) nolkanSensor();
  siapPukul = false;                     // tunggu tenang dulu sebelum pukulan pertama
  waktuTidakTenang = millis();
}

// Cek pemicu mode aman otomatis (dipanggil dari loop saat normal).
void cekPemicuAman() {
  if (jumlahTidakTenang >= AMAN_TIDAK_TENANG) {
    masukModeAman(AMAN_TERPICU, "sensor terpicu terus dan tidak kembali tenang");
  } else if (jumlahPicuCepat >= AMAN_PICU_CEPAT) {
    masukModeAman(AMAN_TERPICU, "sensor terpicu berulang tanpa pukulan (derau)");
  }
  if (!sensorOk) {
    if (waktuMulaiError == 0) waktuMulaiError = millis() ? millis() : 1;
    else if (millis() - waktuMulaiError > AMAN_SENSOR_ERROR_MS) {
      String t = F("SENSOR ERROR: ");
      t += pesanSensor;
      masukModeAman(AMAN_SENSOR, "SENSOR ERROR");
      pesanAman = t;
    }
  } else {
    waktuMulaiError = 0;
  }
}

// Selesai ukur derau: naikkan potong derau SEMENTARA jika perlu.
void selesaiUkurDerauAman() {
  waktuUkurAman = 0;
  float baru = ceilf(derauAman * 1.5f);
  if (baru > cfg.potongDerau) {
    cfg.potongDerau = baru;
    rapikanPengaturan();
    potongSementara = true;
    pesanAman += F(". Derau diam ");
    pesanAman += lroundf(derauAman);
    pesanAman += F(": potong derau SEMENTARA dinaikkan ke ");
    pesanAman += String(cfg.potongDerau, 0);
    pesanAman += F(" (tekan Simpan agar tetap dipakai)");
  } else {
    pesanAman += F(". Derau diam ");
    pesanAman += lroundf(derauAman);
    pesanAman += F(": potong derau sudah cukup");
  }
  Serial.println(pesanAman);
}

// Isi loop() selama mode aman: sensor dibaca (untuk web) tapi tidak
// memicu pukulan. Strip utama = nilai sensor, LED di posisi batas bawah
// berkedip; strip kedua berkedip pelan (1 detik nyala, 1 detik mati).
void jalankanModeAman() {
  if (scale.is_ready() && bacaSensor() && waktuUkurAman) {
    if (nilaiAsli > derauAman) derauAman = nilaiAsli;
  }
  if (waktuUkurAman && millis() - waktuUkurAman >= UKUR_DERAU_AMAN_MS) selesaiUkurDerauAman();

  // Sensor error: keluar sendiri setelah sensor normal 5 detik.
  if (modeAman == AMAN_SENSOR) {
    if (!sensorOk) waktuSensorNormal = 0;
    else if (waktuSensorNormal == 0) waktuSensorNormal = millis() ? millis() : 1;
    else if (millis() - waktuSensorNormal > 5000) { keluarModeAman("sensor normal kembali"); return; }
  }

  static unsigned long waktuAkhir = 0;
  if (millis() - waktuAkhir < 100) return;
  waktuAkhir = millis();
  int jumlah = map(constrain(nilaiSensor, 0, cfg.batasAtas), 0, cfg.batasAtas, 0, JUMLAH_LED);
  int posBawah = map(cfg.batasBawah, 0, cfg.batasAtas, 0, JUMLAH_LED - 1);
  stripUtama.clear();
  isiStrip(stripUtama, PUTIH, jumlah);
  bool kedipCepat = (millis() / 250) % 2 == 0;
  stripUtama.setPixelColor(constrain(posBawah, 0, JUMLAH_LED - 1), kedipCepat ? PUTIH : MATI);
  stripUtama.show();
  bool nyala = (millis() / 1000) % 2 == 0;
  stripKedua.clear();
  if (nyala) isiStrip(stripKedua, PUTIH, JUMLAH_LED);
  stripKedua.show();
}

// Hitung nyala cepat (cabut-colok listrik / tombol RST). Dipanggil sekali
// di setup() setelah pengaturan dimuat. true = masuk mode aman.
bool cekNyalaCepat() {
  HitungNyala h;
  EEPROM.get(POSISI_HITUNG_NYALA, h);
  if (h.tanda != TANDA_HITUNG_NYALA || h.jumlah > NYALA_CEPAT_AMAN) h.jumlah = 0;
  h.tanda = TANDA_HITUNG_NYALA;
  h.jumlah++;
  bool aman = h.jumlah >= NYALA_CEPAT_AMAN;
  if (aman) h.jumlah = 0;
  EEPROM.put(POSISI_HITUNG_NYALA, h);
  EEPROM.commit();
  Serial.print("Nyala cepat ke-");
  Serial.print(aman ? NYALA_CEPAT_AMAN : h.jumlah);
  Serial.print(" dari ");
  Serial.println(NYALA_CEPAT_AMAN);
  return aman;
}

// Setelah menyala normal NYALA_NORMAL_MS, penghitung nyala cepat di-nol-kan.
bool hitungNyalaDinolkan = false;
void jagaHitungNyala() {
  if (hitungNyalaDinolkan || millis() < NYALA_NORMAL_MS) return;
  hitungNyalaDinolkan = true;
  HitungNyala h = { TANDA_HITUNG_NYALA, 0 };
  EEPROM.put(POSISI_HITUNG_NYALA, h);
  EEPROM.commit();
}


// =====================================================================
//  BAGIAN 10 : SERIAL MONITOR
// =====================================================================

// Status alat dalam kata-kata (untuk Serial Monitor dan web).
const char* teksStatus() {
  if (modeAman && tahapKalibrasi == 0) return "MODE AMAN";
  if (!sensorOk)           return "SENSOR ERROR";
  if (tahapKalibrasi == 1) return "kalibrasi: jangan sentuh";
  if (tahapKalibrasi == 2) return "kalibrasi: TEKAN";
  if (sedangTampil)        return "memukul";
  return siapPukul ? "siap" : "tunggu tenang";
}

// Cetak satu baris setiap JEDA_MONITOR_MS, contoh:
//   [Sensor 120 | asli 32] [Batas bawah 30 | Batas atas 300] [siap] [Suara 1 Musik idle | bunyi]
// "Sensor" = nilai sensor TERBESAR sejak baris sebelumnya (setelah
// kalibrasi), "asli" = nilai asli terbesar (sebelum potong derau & pengali).
// Yang terbesar dipakai supaya pukulan singkat tetap terlihat.
void tampilMonitorSerial() {
  static unsigned long waktuAkhir = 0;
  if (!monitorSerialAktif) return;
  if (millis() - waktuAkhir < JEDA_MONITOR_MS) return;
  waktuAkhir = millis();

  Serial.print("[Sensor ");
  Serial.print(puncakSerial);
  Serial.print(" | asli ");
  Serial.print(asliSerial);
  Serial.print("] [Batas bawah ");
  Serial.print(cfg.batasBawah);
  Serial.print(" | Batas atas ");
  Serial.print(cfg.batasAtas);
  Serial.print("] [");
  Serial.print(teksStatus());
  Serial.print("] [Suara ");
#if PAKAI_AUDIO
  if (fileTerakhir) {
    Serial.print(fileTerakhir);
    Serial.print(' ');
    Serial.print(namaSuara(suaraTerakhir));
  } else {
    Serial.print('-');
  }
  Serial.print(audioSedangMain() ? " | bunyi" : " | diam");
#else
  Serial.print("mati");
#endif
  Serial.print("]");
  if (!sensorOk) {
    Serial.print(" -> ");
    Serial.print(pesanSensor);
  }
  Serial.println();

  puncakSerial = nilaiSensor;            // mulai hitung puncak baru
  asliSerial   = (int)lroundf(nilaiAsli);
}

// Perintah lewat Serial Monitor:
//   's' = monitor hidup / mati
//   't' = nol-kan sensor (landasan harus diam tanpa beban)
//   'k' = kalibrasi otomatis (3 dtk jangan sentuh, lalu 5 dtk tekan / pukul)
void cekPerintahSerial() {
  if (!Serial.available()) return;

  char huruf = Serial.read();
  if (huruf == 's' || huruf == 'S') {
    monitorSerialAktif = !monitorSerialAktif;
    Serial.println(monitorSerialAktif ? "Monitor: HIDUP" : "Monitor: MATI (ketik 's' untuk hidupkan)");
  } else if (huruf == 't' || huruf == 'T') {
    nolkanSensor();
  } else if (huruf == 'k' || huruf == 'K') {
    if (tahapKalibrasi == 0) mulaiKalibrasi();
  } else if (huruf == 'a' || huruf == 'A') {
    if (modeAman) keluarModeAman("perintah Serial");
    else          masukModeAman(AMAN_MANUAL, "dari Serial Monitor (ketik a)");
  }
}


// =====================================================================
//  BAGIAN 11 : WIFI & HALAMAN WEB
// =====================================================================
//  ESP tersambung ke hotspot HP. Alamat IP dicetak di Serial Monitor
//  dan terlihat di daftar "perangkat tersambung" pada setelan hotspot HP.
//  Saat pertama kali tersambung, strip kedua (putih) berkedip cepat 3 kali.
//
//  Alamat web:
//    /        halaman utama (nilai sensor, hasil, pengaturan)
//    /data    data JSON (dibaca halaman setiap 0,7 detik)
//    /set     simpan pengaturan (POST)
//    /tare    nol-kan sensor (POST)
//    /kalibrasi mulai kalibrasi otomatis (POST)
//    /reset   hapus rekor & riwayat (POST)
//    /default kembalikan pengaturan awal (POST)
//    /putar   putar satu file MP3 untuk tes, f = nomor file (POST)
//    /stop    hentikan suara (POST)
//    /volume  ubah volume langsung & simpan, v = 0-30 (POST)
//    /aman    mode aman: aksi = keluar / masuk (POST)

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
input[type=number],input[type=text],input[type=password]{width:100%;padding:8px;font-size:16px;box-sizing:border-box;background:#2a2a2a;color:#eee;border:1px solid #444;border-radius:6px}
input[type=range]{width:100%}
button{padding:10px 14px;font-size:15px;border:0;border-radius:6px;margin:10px 6px 0 0;background:#f80;color:#000;font-weight:bold}
button.abu{background:#444;color:#eee}
button:disabled{opacity:.5}
.sub{margin-top:18px;padding-top:12px;border-top:1px solid #333;font-weight:bold}
.stSimpan{font-size:13px;margin-top:8px;color:#8f8}
#aman{display:none;background:#5a0d0d;border:2px solid #f44}
#aman h2{margin:0 0 6px;font-size:18px;color:#fff}
#pesanAman{color:#ff8;font-size:14px;min-height:18px;margin-top:8px}
#pesan,#pesanSuara,#pesanWifi{color:#8f8;font-size:14px;min-height:18px;margin-top:8px}
.baris{display:grid;grid-template-columns:1fr 84px 52px;gap:8px;align-items:center;margin-top:8px;font-size:14px}
.baris input{padding:6px}
.baris button{margin:0;padding:8px 0}
</style></head><body>
<h1>ProMild Hammer</h1>

<div class="kartu" id="aman">
 <h2>&#9888; MODE AMAN</h2>
 <div id="amanAlasan" style="font-size:14px"></div>
 <div style="font-size:13px;color:#ccc;margin-top:6px">Pukulan &amp; musik dimatikan, strip putih berkedip pelan. Perbaiki sensor atau pengaturan, lalu tekan Keluar mode aman. Kalibrasi otomatis yang berhasil juga mengakhiri mode aman.</div>
 <button onclick="kalibrasi()">Kalibrasi otomatis</button>
 <button class="abu" onclick="perintah('/tare','Sensor di-nol-kan')">Nol-kan sensor</button>
 <button class="abu" onclick="if(confirm('Kembalikan semua pengaturan awal?'))perintah('/default','Pengaturan awal dipakai')">Default</button>
 <button class="abu" onclick="aman('keluar')">Keluar mode aman</button>
 <div id="pesanAman"></div>
</div>

<div class="kartu">
 <div class="ket">Pukulan terakhir</div>
 <div class="besar" id="hit">-</div>
 <div class="bar"><div class="isi" id="bar"></div></div>
 <div class="ket"><span id="pct">0</span>% dari batas atas (<span id="atasTeks">-</span>)</div>
</div>

<div class="kartu">
 <div class="ket">Nilai sensor</div>
 <div class="besar" id="now" style="font-size:52px;color:#f80">-</div>
 <div class="ket" id="nowKet">-</div>
 <div class="ket">nilai asli (sebelum kalibrasi): <b id="asli" style="color:#eee">-</b></div>
 <div id="err" style="color:#f55;font-weight:bold;text-align:center;margin-top:6px"></div>
 <canvas id="graf" height="160" style="width:100%;background:#2a2a2a;border-radius:8px;margin-top:8px"></canvas>
 <div class="ket"><span style="color:#f80">━ nilai sensor</span> &nbsp; <span style="color:#4af">┅ batas bawah</span> &nbsp; <span style="color:#f44">┅ batas atas</span></div>
</div>

<div class="kartu grid">
 <div>Rekor<b id="best">-</b></div>
 <div>Jumlah pukulan<b id="cnt">-</b></div>
 <div>Status<b id="st" style="font-size:18px">-</b></div>
 <div>Suara diputar<b id="snd" style="font-size:18px">-</b><span id="sndSt">-</span></div>
</div>

<div class="kartu">
 <div class="ket">10 pukulan terakhir (terbaru di kiri)</div>
 <div class="ket" id="hist" style="color:#eee;font-size:16px;margin-top:6px">-</div>
</div>

<div class="kartu">
 <b>Pengaturan</b>
 <label>Batas bawah (pemicu pukulan) <small>nilai sensor &ge; angka ini = pukulan. Makin kecil makin mudah terpicu</small></label>
 <input type="number" id="bawah" min="1">
 <label>Batas atas (nilai penuh) <small>nilai pukulan agar semua LED menyala</small></label>
 <input type="number" id="atas" min="2">
 <div class="sub">Kalibrasi nilai sensor</div>
 <div class="ket" style="text-align:left">Nilai sensor = (nilai asli &minus; potong derau) &times; pengali</div>
 <button class="abu" id="tombolKal" onclick="kalibrasi()">Kalibrasi otomatis</button>
 <div id="kal" style="font-size:15px;margin-top:8px"></div>
 <div class="ket" style="text-align:left;margin-top:6px">Tekan tombol, lalu: 3 detik <b>jangan sentuh</b> landasan (strip merah menyala tetap), kemudian 5 detik <b>tekan / pukul sekuat-kuatnya</b> (strip merah berkedip). Hasilnya langsung tersimpan.</div>
 <label>Potong derau <small>nilai asli sampai angka ini dianggap 0. Isi sedikit di atas nilai asli saat diam</small></label>
 <input type="number" id="potong" min="0" step="any">
 <label>Pengali <small>memperbesar nilai sensor. 1 = tidak diubah</small></label>
 <input type="number" id="kali" min="0.001" step="any">
 <label>Penghalus <small>rata-rata beberapa bacaan, 1 = mati. 3&ndash;5 membuat nilai saat diam lebih tenang, tetapi pukulan yang sangat singkat terbaca lebih kecil</small></label>
 <input type="number" id="halus" min="1" max="10">
 <div class="sub">Lampu</div>
 <label>Kecerahan LED: <span id="vbr"></span></label>
 <input type="range" id="br" min="5" max="255">
 <label>Kecepatan animasi LED (menunggu): <span id="vcIdle"></span>% <small>animasi meteor saat menunggu pukulan. 100 = normal, 200 = 2&times; lebih cepat, 50 = 2&times; lebih lambat</small></label>
 <input type="range" id="cIdle" min="25" max="400" step="5">
 <label>Kecepatan animasi pukulan: <span id="vcPukul"></span>% <small>kilatan, meteran naik, dan kedip setelah pukulan</small></label>
 <input type="range" id="cPukul" min="25" max="400" step="5">
 <button onclick="simpan()">Simpan</button>
 <button class="abu" onclick="perintah('/tare','Sensor di-nol-kan')">Nol-kan sensor</button>
 <button class="abu" onclick="perintah('/reset','Rekor &amp; riwayat dihapus')">Hapus rekor</button>
 <button class="abu" onclick="if(confirm('Kembalikan semua pengaturan awal?'))perintah('/default','Pengaturan awal dipakai')">Default</button>
 <div class="stSimpan"></div>
 <div id="pesan"></div>
 <div class="ket" style="text-align:left;margin-top:8px">Cara mengatur: tekan <b>Kalibrasi otomatis</b> dan ikuti petunjuknya.
 Atau atur sendiri: lihat <b>nilai asli</b> saat landasan diam, isi <b>Potong derau</b> sedikit di atas angka itu (nilai sensor saat diam jadi 0).
 Lalu tekan sekuat-kuatnya sambil melihat <b>Nilai sensor</b>, dan naikkan <b>Pengali</b> sampai angkanya mendekati <b>Batas atas</b>.
 Lampu terpicu sendiri &rarr; naikkan Potong derau atau Batas bawah. Sulit terpicu &rarr; turunkan Batas bawah atau naikkan Pengali.
 Tekan <b>Nol-kan sensor</b> jika nilai asli saat diam terus naik.</div>
</div>

<div class="kartu">
 <b>Suara</b>
 <div class="ket" style="text-align:left;margin-top:4px">Sedang diputar: <b id="sndNow" style="color:#eee">-</b></div>
 <label>Volume: <span id="vvol"></span> <small>dari 30. Langsung terdengar &amp; tersimpan saat slider dilepas</small></label>
 <input type="range" id="vol" min="0" max="30">
 <label><input type="checkbox" id="musik"> Musik idle saat menunggu pukulan</label>
 <div class="sub">File MP3 untuk tiap kejadian</div>
 <div class="ket" style="text-align:left">Isi nomor file di folder <b>01</b> microSD (1 = 001.mp3, 12 = 012.mp3, maksimal 255). Tekan &#9654; untuk mendengar.</div>
 <div id="daftarFile"></div>
 <div class="sub">Tes file lain</div>
 <div class="baris"><span>Nomor file</span><input type="number" id="fTes" min="1" max="255" value="1"><button onclick="putar($('fTes').value)">&#9654;</button></div>
 <button onclick="simpan()">Simpan</button>
 <button class="abu" onclick="stopSuara()">&#9632; Stop</button>
 <div class="stSimpan"></div>
 <div id="pesanSuara"></div>
 <div class="ket" style="text-align:left;margin-top:8px">Menambah lagu sendiri: salin file ke folder <b>01</b> microSD lewat komputer, beri nama 3 angka berurutan (mis. <b>007.mp3</b>, <b>008.mp3</b>), lalu isi nomornya di atas dan tekan <b>Simpan</b>. File MP3 tidak bisa dikirim lewat web ini karena microSD terpasang di DFPlayer, bukan di NodeMCU.</div>
</div>

<div class="kartu">
 <b>WiFi</b>
 <div class="ket" style="text-align:left;margin-top:4px">Status: <b id="wSt" style="color:#eee">-</b></div>
 <label>Nama hotspot HP (SSID) <small>huruf besar/kecil harus sama</small></label>
 <input type="text" id="wSsid" maxlength="32" autocomplete="off" autocapitalize="off" spellcheck="false">
 <label>Password <small id="wPassKet">kosongkan = tidak diubah</small></label>
 <input type="password" id="wPass" maxlength="63" autocomplete="new-password">
 <label><input type="checkbox" id="wLihat" onchange="$('wPass').type=this.checked?'text':'password'"> Tampilkan password</label>
 <label><input type="checkbox" id="wTerbuka"> Hotspot tanpa password</label>
 <button onclick="simpanWifi()">Simpan WiFi</button>
 <div id="pesanWifi"></div>
 <div class="ket" style="text-align:left;margin-top:8px">Tersimpan di EEPROM; alat langsung menyambung ke hotspot baru dan halaman ini bisa terputus.
 Jika gagal menyambung 30 detik, alat menyalakan hotspot sendiri <b id="apNama">-</b> (password <b id="apPass">-</b>, strip putih menyala panjang 1x):
 sambungkan HP ke situ, buka <b>http://192.168.4.1</b>, lalu perbaiki nama/password di sini.</div>
</div>

<script>
const $=id=>document.getElementById(id);
const NAMA_SUARA=['Musik idle','Bunyi pukulan','Hasil rendah','Hasil sedang','Hasil tinggi','Nilai penuh'];
const tiga=n=>String(n).padStart(3,'0');
$('daftarFile').innerHTML=NAMA_SUARA.map((n,i)=>'<div class="baris"><span>'+n+'</span><input type="number" id="file'+i+'" min="1" max="255"><button onclick="putarBaris('+i+')">&#9654;</button></div>').join('');
function putarBaris(i){putar($('file'+i).value);}
let isiForm=true;
let kalTadi=0;           // tahap kalibrasi pada data sebelumnya
const data=[];           // nilai sensor untuk grafik
const MAKS_DATA=60;
function gambar(bawah,atas){
 const c=$('graf'),w=c.width=c.clientWidth*devicePixelRatio,h=c.height=160*devicePixelRatio,g=c.getContext('2d');
 const maks=Math.max(atas*1.15,...data,1);
 const y=v=>h-v/maks*(h-8)-4;
 const garis=(v,warna)=>{g.strokeStyle=warna;g.setLineDash([6,5]);g.lineWidth=devicePixelRatio;
  g.beginPath();g.moveTo(0,y(v));g.lineTo(w,y(v));g.stroke();g.setLineDash([]);};
 garis(atas,'#f44');garis(bawah,'#4af');
 g.strokeStyle='#f80';g.lineWidth=2*devicePixelRatio;g.beginPath();
 data.forEach((v,i)=>{const x=i*w/(MAKS_DATA-1);i?g.lineTo(x,y(v)):g.moveTo(x,y(v));});
 g.stroke();
}
$('br').oninput=()=>$('vbr').textContent=$('br').value;
$('vol').oninput=()=>$('vvol').textContent=$('vol').value;
$('vol').onchange=()=>fetch('/volume',{method:'POST',body:new URLSearchParams({v:$('vol').value})})
 .then(r=>r.text().then(t=>pesanS(r.ok?'Volume '+$('vol').value+' tersimpan':(t||'Gagal mengubah volume')))).catch(()=>pesanS('Gagal mengubah volume'));
$('cIdle').oninput=()=>$('vcIdle').textContent=$('cIdle').value;
$('cPukul').oninput=()=>$('vcPukul').textContent=$('cPukul').value;
function tampil(d){
 data.push(d.now); if(data.length>MAKS_DATA)data.shift();
 $('now').textContent=d.now;
 $('now').style.color=d.now>=d.bawah?'#f44':'#f80';
 $('nowKet').textContent=d.now>=d.bawah?'≥ batas bawah ('+d.bawah+') → memicu pukulan':'di bawah batas bawah ('+d.bawah+')';
 $('asli').textContent=d.asli;
 $('err').textContent=d.pesan?('SENSOR ERROR: '+d.pesan):'';
 $('aman').style.display=d.aman?'block':'none';
 if(d.aman)$('amanAlasan').textContent='Alasan: '+d.amanPesan+(d.amanUkur?' (mengukur derau, jangan sentuh landasan…)':'');
 gambar(d.bawah,d.atas);
 $('hit').textContent=d.hit; $('pct').textContent=d.pct;
 $('bar').style.width=Math.min(d.pct,100)+'%';
 $('atasTeks').textContent=d.atas; $('best').textContent=d.best;
 $('cnt').textContent=d.count; $('st').textContent=d.status;
 $('snd').textContent=d.audio?(d.sndFile?tiga(d.sndFile)+' '+d.sndNama:'-'):'audio mati';
 $('sndNow').textContent=!d.audio?'audio mati':(d.main&&d.sndFile?'01/'+tiga(d.sndFile)+'.mp3 ('+d.sndNama+')':(d.jeda?'diam (dihentikan)':'diam'));
 $('sndSt').textContent=d.audio?(d.main?'sedang bunyi':'diam'):'';
 $('hist').textContent=d.hist.length?d.hist.join('  ·  '):'-';
 if(d.kal){
  $('kal').style.color=d.kal==1?'#4af':'#8f8';
  $('kal').textContent=(d.kal==1?'1/2 Jangan sentuh landasan… ':'2/2 TEKAN / PUKUL sekuat-kuatnya sekarang! ')+d.kalSisa+' detik';
  $('tombolKal').disabled=true;
 }else if(kalTadi){
  $('kal').style.color=d.kalOk?'#8f8':'#f55';
  $('kal').textContent=d.kalPesan;
  $('tombolKal').disabled=false;
  isiForm=true;          // tampilkan hasil kalibrasi di form
 }
 kalTadi=d.kal;
 $('wSt').textContent=d.wMode==1?'tersambung ke '+d.wSsid+' ('+d.ip+')':
  d.wMode==2?'hotspot cadangan '+d.apNama+' menyala ('+d.ip+')':'menyambung ke '+d.wSsid+' ...';
 $('apNama').textContent=d.apNama; $('apPass').textContent=d.apPass;
 $('wPassKet').textContent=d.wPassAda?'kosongkan = tidak diubah':'belum ada password tersimpan';
// Form selalu menampilkan isi alat, kecuali sedang diubah (belum tersimpan).
 if(!adaUbah){
  const isi=(id,v)=>{if(document.activeElement!==$(id))$(id).value=v;};
  if(document.activeElement!==$('wSsid')&&isiForm)$('wSsid').value=d.wSsid;
  isi('bawah',d.bawah); isi('atas',d.atas);
  isi('potong',d.potong); isi('kali',d.kali); isi('halus',d.halus);
  isi('br',d.br); $('vbr').textContent=$('br').value;
  if(document.activeElement!==$('vol')){$('vol').value=d.vol;$('vvol').textContent=d.vol;}
  isi('cIdle',d.cIdle); $('vcIdle').textContent=$('cIdle').value;
  isi('cPukul',d.cPukul); $('vcPukul').textContent=$('cPukul').value;
  $('musik').checked=d.musik;
  (d.file||[]).forEach((f,i)=>isi('file'+i,f));
  isiForm=false;
 }
}
function ambil(){
 fetch('/data').then(r=>r.json()).then(tampil)
  .catch(()=>{$('st').textContent='terputus'})
  .finally(()=>setTimeout(ambil,700));
}
function pesan(t){$('pesan').textContent=t;$('pesanSuara').textContent=t;setTimeout(()=>{$('pesan').textContent='';$('pesanSuara').textContent='';},3000);}
function pesanW(t){$('pesanWifi').textContent=t;}
function simpanWifi(){
 const s=$('wSsid').value,pw=$('wPass').value,buka=$('wTerbuka').checked;
 if(!s){pesanW('Nama hotspot belum diisi');return;}
 if(!buka&&pw&&(pw.length<8||pw.length>63)){pesanW('Password harus 8 sampai 63 karakter');return;}
 if(!confirm('Simpan WiFi dan sambungkan alat ke hotspot "'+s+'"? Halaman ini bisa terputus.'))return;
 fetch('/wifi',{method:'POST',body:new URLSearchParams({ssid:s,pass:buka?'':pw,terbuka:buka?1:0})})
  .then(r=>r.text().then(t=>{pesanW(t);if(r.ok)$('wPass').value='';})).catch(()=>pesanW('Gagal'));
}
function pesanS(t){$('pesanSuara').textContent=t;setTimeout(()=>$('pesanSuara').textContent='',3000);}
function putar(f){
 f=parseInt(f);
 if(!(f>=1&&f<=255)){pesanS('Nomor file harus 1 sampai 255');return;}
 fetch('/putar',{method:'POST',body:new URLSearchParams({f})})
  .then(r=>r.text().then(t=>pesanS(r.ok?'Memutar 01/'+tiga(f)+'.mp3':t))).catch(()=>pesanS('Gagal'));
}
function stopSuara(){
 fetch('/stop',{method:'POST'}).then(r=>pesanS(r.ok?'Suara dihentikan':'Gagal')).catch(()=>pesanS('Gagal'));
}
// SIMPAN OTOMATIS: setiap pengaturan yang diubah langsung disimpan ke
// EEPROM (1,2 detik setelah berhenti mengubah). Selama ada perubahan yang
// belum tersimpan, form tidak ditimpa nilai dari alat.
let adaUbah=false, tSimpan=null, sedangSimpan=false;
function stSimpan(t,warna){document.querySelectorAll('.stSimpan').forEach(e=>{e.textContent=t;e.style.color=warna;});}
function diubah(){
 adaUbah=true; stSimpan('● Ada perubahan, menyimpan…','#fc4');
 clearTimeout(tSimpan); tSimpan=setTimeout(simpan,1200);
}
['bawah','atas','potong','kali','halus','br','cIdle','cPukul','musik'].concat(NAMA_SUARA.map((n,i)=>'file'+i))
 .forEach(id=>{$(id).addEventListener('input',diubah);$(id).addEventListener('change',diubah);});
window.addEventListener('beforeunload',e=>{if(adaUbah){e.preventDefault();e.returnValue='';}});
function simpan(){
 clearTimeout(tSimpan);
 if(sedangSimpan){tSimpan=setTimeout(simpan,500);return;}
 sedangSimpan=true;
 const p=new URLSearchParams({bawah:$('bawah').value,atas:$('atas').value,
  potong:$('potong').value,kali:$('kali').value,halus:$('halus').value,
  br:$('br').value,cIdle:$('cIdle').value,cPukul:$('cPukul').value,
  vol:$('vol').value,musik:$('musik').checked?1:0});
 NAMA_SUARA.forEach((n,i)=>p.append('file'+i,$('file'+i).value));
 fetch('/set',{method:'POST',body:p})
  .then(r=>r.text().then(t=>{
   sedangSimpan=false;
   if(r.ok){
    if(tSimpan===null){adaUbah=false;stSimpan('✓ Semua pengaturan tersimpan di EEPROM','#8f8');}
   }else{stSimpan('✗ '+(t||'Gagal menyimpan')+' — coba lagi','#f55');}
  }))
  .catch(()=>{sedangSimpan=false;stSimpan('✗ Gagal menyimpan (alat tidak terhubung) — coba lagi','#f55');});
 tSimpan=null;
}

function perintah(url,ok){
 fetch(url,{method:'POST'}).then(r=>r.text().then(t=>{pesan(r.ok?ok:(t||'Gagal'));pesanA(r.ok?ok:(t||'Gagal'));isiForm=true;})).catch(()=>pesan('Gagal'));
}
function pesanA(t){$('pesanAman').textContent=t;setTimeout(()=>$('pesanAman').textContent='',4000);}
function aman(a){
 fetch('/aman',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'aksi='+a}).then(r=>r.text().then(t=>{pesanA(t);pesan(t);isiForm=true;})).catch(()=>pesanA('Gagal'));
}
function kalibrasi(){
 $('tombolKal').disabled=true;
 $('kal').style.color='#4af'; $('kal').textContent='Memulai kalibrasi…';
 fetch('/kalibrasi',{method:'POST'}).then(r=>r.text().then(t=>{
  if(r.ok){kalTadi=1;}
  else{$('kal').style.color='#f55';$('kal').textContent=t;$('tombolKal').disabled=false;}
 })).catch(()=>{$('kal').textContent='Gagal';$('tombolKal').disabled=false;});
}
ambil();
</script>
</body></html>)rawliteral";

// Halaman utama.
void webHalaman() {
  server.send_P(200, "text/html", HALAMAN_WEB);
}

// Teks aman untuk JSON (tanda kutip, garis miring balik, karakter kontrol).
String jsonAman(const char* t) {
  String h;
  for (; *t; t++) {
    char c = *t;
    if (c == '"' || c == '\\') { h += '\\'; h += c; }
    else if ((uint8_t)c < 0x20) h += ' ';
    else h += c;
  }
  return h;
}

// Data untuk halaman web dalam format JSON.
// "now" = nilai sensor TERBESAR sejak web terakhir membaca, jadi pukulan
// singkat tetap terlihat di angka dan grafik. "asli" = nilai asli terbesar.
void webData() {
  String j;
  j.reserve(1100);
  j += F("{\"now\":");    j += puncakWeb;
  puncakWeb = nilaiSensor;              // mulai hitung puncak baru
  j += F(",\"asli\":");   j += asliWeb;
  asliWeb = (int)lroundf(nilaiAsli);
  j += F(",\"hit\":");    j += hasilTerakhir;
  j += F(",\"pct\":");    j += persenTerakhir;
  j += F(",\"best\":");   j += rekor;
  j += F(",\"count\":");  j += jumlahPukulan;
  j += F(",\"status\":\""); j += teksStatus(); j += '"';
  j += F(",\"pesan\":\""); j += pesanSensor; j += '"';
  j += F(",\"snd\":");    j += suaraTerakhir;
  j += F(",\"sndFile\":"); j += fileTerakhir;
  j += F(",\"jeda\":");   j += idleDijeda ? F("true") : F("false");
  j += F(",\"sndNama\":\""); j += namaSuara(suaraTerakhir); j += '"';
  j += F(",\"main\":");   j += audioSedangMain() ? F("true") : F("false");
  j += F(",\"audio\":");  j += PAKAI_AUDIO ? F("true") : F("false");
  j += F(",\"hist\":[");
  for (int i = 0; i < isiRiwayat; i++) {
    if (i) j += ',';
    j += riwayat[i];
  }
  j += F("],\"bawah\":"); j += cfg.batasBawah;
  j += F(",\"atas\":");   j += cfg.batasAtas;
  j += F(",\"br\":");     j += cfg.brightness;
  j += F(",\"cIdle\":");  j += cfg.kecepatanIdle;
  j += F(",\"cPukul\":"); j += cfg.kecepatanPukul;
  j += F(",\"vol\":");    j += cfg.volume;
  j += F(",\"musik\":");  j += cfg.musikIdle ? F("true") : F("false");
  j += F(",\"file\":[");
  for (int i = 0; i < JUMLAH_SUARA; i++) {
    if (i) j += ',';
    j += cfg.fileSuara[i];
  }
  j += ']';
  j += F(",\"potong\":"); j += String(cfg.potongDerau, 2);
  j += F(",\"kali\":");   j += String(cfg.pengali, 4);
  j += F(",\"halus\":");  j += cfg.penghalus;
  j += F(",\"kal\":");    j += tahapKalibrasi;
  j += F(",\"kalSisa\":"); j += sisaDetikKalibrasi();
  j += F(",\"kalOk\":");  j += kalibrasiBerhasil ? F("true") : F("false");
  j += F(",\"kalPesan\":\""); j += pesanKalibrasi; j += '"';
  j += F(",\"wSsid\":\""); j += jsonAman(cfg.wifiSsid); j += '"';
  j += F(",\"wPassAda\":"); j += cfg.wifiPass[0] ? F("true") : F("false");
  j += F(",\"wMode\":");  j += modeWifi;
  j += F(",\"ip\":\"");  j += (modeWifi == WIFI_CADANGAN ? WiFi.softAPIP() : WiFi.localIP()).toString(); j += '"';
  j += F(",\"apNama\":\""); j += AP_NAMA; j += '"';
  j += F(",\"apPass\":\""); j += AP_PASSWORD; j += '"';
  j += F(",\"aman\":");  j += modeAman;
  j += F(",\"amanPesan\":\""); j += jsonAman(pesanAman.c_str()); j += '"';
  j += F(",\"amanUkur\":"); j += waktuUkurAman ? F("true") : F("false");
  j += '}';
  server.send(200, "application/json", j);
}

// Ambil angka dari form web. Kolom kosong = nilai lama tidak diubah.
void angkaDariWeb(const char* nama, int &tujuan) {
  String teks = server.arg(nama);
  teks.trim();
  if (teks.length() > 0) tujuan = teks.toInt();
}

// Ambil angka desimal dari form web (koma juga boleh, mis. "2,5").
// Kolom kosong / bukan angka = nilai lama tidak diubah.
void desimalDariWeb(const char* nama, float &tujuan) {
  String teks = server.arg(nama);
  teks.trim();
  teks.replace(',', '.');
  if (teks.length() == 0) return;
  char* akhir;
  float nilai = (float)strtod(teks.c_str(), &akhir);
  if (akhir != teks.c_str()) tujuan = nilai;
}

// Simpan ke EEPROM lalu balas ke web: "ok", atau pesan gagal.
void kirimHasilSimpan() {
  if (simpanPengaturan()) server.send(200, "text/plain", "ok");
  else server.send(500, "text/plain", "Pengaturan dipakai, tapi GAGAL disimpan ke EEPROM (hilang saat mati)");
}

// Simpan pengaturan yang dikirim dari halaman web.
void webSimpan() {
  angkaDariWeb("bawah", cfg.batasBawah);
  angkaDariWeb("atas",  cfg.batasAtas);
  angkaDariWeb("br",    cfg.brightness);
  angkaDariWeb("cIdle",  cfg.kecepatanIdle);
  angkaDariWeb("cPukul", cfg.kecepatanPukul);
  angkaDariWeb("vol",   cfg.volume);
  desimalDariWeb("potong", cfg.potongDerau);
  desimalDariWeb("kali",   cfg.pengali);
  angkaDariWeb("halus",    cfg.penghalus);
  if (server.hasArg("musik")) cfg.musikIdle = server.arg("musik") == "1";
  for (int i = 0; i < JUMLAH_SUARA; i++) {
    char nama[] = "file0";
    nama[4] = '0' + i;
    int nomor = cfg.fileSuara[i];
    angkaDariWeb(nama, nomor);
    cfg.fileSuara[i] = constrain(nomor, 1, FILE_MAKS);
  }
  rapikanPengaturan();
  terapkanPengaturan();
  kirimHasilSimpan();
}

// Nol-kan sensor (landasan harus diam).
void webTare() {
  if (nolkanSensor()) server.send(200, "text/plain", "ok");
  else                server.send(500, "text/plain", "HX711 tidak terdeteksi");
}

// Mode aman: aksi=keluar / masuk.
void webAman() {
  String a = server.arg("aksi");
  if (a == "keluar") {
    keluarModeAman("dari web");
    server.send(200, "text/plain", "Mode aman selesai, alat kembali normal");
  } else if (a == "masuk") {
    if (sedangTampil || tahapKalibrasi) {
      server.send(409, "text/plain", "Alat sedang sibuk, coba lagi sebentar lagi");
      return;
    }
    masukModeAman(AMAN_MANUAL, "dari web");
    server.send(200, "text/plain", "Mode aman aktif");
  } else {
    server.send(400, "text/plain", "aksi harus keluar atau masuk");
  }
}

// Mulai kalibrasi otomatis. Kemajuan & hasilnya dibaca lewat /data.
void webKalibrasi() {
  if (sedangTampil || tahapKalibrasi) {
    server.send(409, "text/plain", "Alat sedang sibuk, coba lagi sebentar lagi");
    return;
  }
  if (mulaiKalibrasi()) server.send(200, "text/plain", "ok");
  else                  server.send(500, "text/plain", pesanKalibrasi);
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

// Putar satu file MP3 untuk tes (tidak saat animasi pukulan / kalibrasi).
void webPutar() {
  int nomor = server.arg("f").toInt();
  if (nomor < 1 || nomor > FILE_MAKS) {
    server.send(400, "text/plain", "Nomor file harus 1 sampai 255");
    return;
  }
  if (!PAKAI_AUDIO) {
    server.send(503, "text/plain", "Audio dimatikan di program (PAKAI_AUDIO 0)");
    return;
  }
  if (sedangTampil || tahapKalibrasi) {
    server.send(409, "text/plain", "Alat sedang sibuk, coba lagi sebentar lagi");
    return;
  }
  putarFile(0, nomor);
  server.send(200, "text/plain", "ok");
}

// Hentikan suara. Musik idle menunggu sampai ada suara berikutnya.
void webStop() {
  hentikanSuara();
  server.send(200, "text/plain", "ok");
}

// Ubah volume langsung, lalu simpan.
void webVolume() {
  if (!server.hasArg("v")) {
    server.send(400, "text/plain", "v kosong");
    return;
  }
  angkaDariWeb("v", cfg.volume);
  rapikanPengaturan();
#if PAKAI_AUDIO
  dfPlayer.volume(cfg.volume);
#endif
  kirimHasilSimpan();
}

// Simpan nama & password hotspot, lalu sambung ulang.
// ssid wajib (1-32 karakter). pass kosong = tidak diubah, kecuali
// terbuka=1 (hotspot tanpa password). Password 8-63 karakter.
void webWifi() {
  String ssid = server.arg("ssid");
  String pass = server.arg("pass");
  bool terbuka = server.arg("terbuka") == "1";
  if (ssid.length() < 1 || ssid.length() > 32) {
    server.send(400, "text/plain", "Nama hotspot harus 1 sampai 32 karakter");
    return;
  }
  if (!terbuka && pass.length() > 0 && (pass.length() < 8 || pass.length() > 63)) {
    server.send(400, "text/plain", "Password harus 8 sampai 63 karakter");
    return;
  }
  strncpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid) - 1);
  cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = 0;
  if (terbuka) cfg.wifiPass[0] = 0;
  else if (pass.length() > 0) {
    strncpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass) - 1);
    cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = 0;
  }
  if (!simpanPengaturan()) {
    server.send(500, "text/plain", "WiFi GAGAL disimpan ke EEPROM");
    return;
  }
  String t = F("Tersimpan di EEPROM. Alat menyambung ke hotspot ");
  t += cfg.wifiSsid;
  t += F(" sekarang: halaman ini bisa terputus. Sambungkan HP ke hotspot itu lalu buka http://");
  t += NAMA_PERANGKAT;
  t += F(".local atau IP di Serial Monitor.");
  server.send(200, "text/plain", t);
  wifiDiganti = true;            // sambung ulang sebentar lagi (setelah balasan terkirim)
  waktuWifiDiganti = millis();
}

// Kembalikan pengaturan awal dari Bagian 2.
void webDefault() {
  // WiFi TIDAK ikut dikembalikan, supaya alat tidak terputus dari web.
  char ssid[sizeof(cfg.wifiSsid)], pass[sizeof(cfg.wifiPass)];
  memcpy(ssid, cfg.wifiSsid, sizeof(ssid));
  memcpy(pass, cfg.wifiPass, sizeof(pass));
  pengaturanDefault();
  memcpy(cfg.wifiSsid, ssid, sizeof(ssid));
  memcpy(cfg.wifiPass, pass, sizeof(pass));
  terapkanPengaturan();
  kirimHasilSimpan();
}

#endif  // PAKAI_WIFI

#if PAKAI_WIFI
// Sambung ke hotspot HP (nama & password dari EEPROM). Tidak menunggu.
void mulaiSambung() {
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
  modeWifi = WIFI_MENYAMBUNG;
  waktuModeWifi = millis();
  Serial.print("Menyambung ke hotspot: ");
  Serial.println(cfg.wifiSsid);
}

// Nyalakan hotspot cadangan dari alat sendiri. Strip putih menyala panjang 1x.
void mulaiCadangan() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAMA, AP_PASSWORD);
  modeWifi = WIFI_CADANGAN;
  waktuModeWifi = millis();
  Serial.print("Hotspot HP tidak tersambung. Hotspot cadangan menyala: ");
  Serial.print(AP_NAMA);
  Serial.print(" (password ");
  Serial.print(AP_PASSWORD);
  Serial.print("). Buka http://");
  Serial.println(WiFi.softAPIP());
  kedipStripKedua(1, 800, 100);    // hotspot cadangan: 1x menyala panjang (lama total sama seperti sebelumnya)
}
#endif

// Mulai WiFi dan web. Tidak menunggu tersambung, jadi alat langsung
// bisa dipakai walau hotspot belum menyala.
void mulaiWifi() {
#if PAKAI_WIFI
  WiFi.persistent(false);
  WiFi.hostname(NAMA_PERANGKAT);
  WiFi.setAutoReconnect(true);
  mulaiSambung();

  server.on("/",        HTTP_GET,  webHalaman);
  server.on("/data",    HTTP_GET,  webData);
  server.on("/set",     HTTP_POST, webSimpan);
  server.on("/tare",    HTTP_POST, webTare);
  server.on("/kalibrasi", HTTP_POST, webKalibrasi);
  server.on("/reset",   HTTP_POST, webResetRekor);
  server.on("/default", HTTP_POST, webDefault);
  server.on("/putar",   HTTP_POST, webPutar);
  server.on("/stop",    HTTP_POST, webStop);
  server.on("/volume",  HTTP_POST, webVolume);
  server.on("/wifi",    HTTP_POST, webWifi);
  server.on("/aman",    HTTP_POST, webAman);
  server.onNotFound([]() { server.send(404, "text/plain", "Tidak ada"); });
  server.begin();
#endif
}

// Cek status WiFi. Saat baru tersambung: cetak IP dan kedipkan
// strip kedua hijau 3 kali sebagai tanda. Gagal tersambung terlalu lama:
// nyalakan hotspot cadangan; hotspot cadangan tidak dipakai: coba lagi.
void cekWifi() {
#if PAKAI_WIFI
  static bool tadiTersambung = false;
  static bool mdnsJalan = false;

  if (wifiDiganti && millis() - waktuWifiDiganti > 1500) {
    wifiDiganti = false;
    WiFi.disconnect();
    tadiTersambung = false;
    mulaiSambung();
    return;
  }
  if (modeWifi == WIFI_CADANGAN) {
    if (WiFi.softAPgetStationNum() > 0) waktuModeWifi = millis();   // ada HP tersambung: tetap
    else if (modeAman) waktuModeWifi = millis();   // mode aman: hotspot cadangan tetap
    else if (millis() - waktuModeWifi > AP_COBA_LAGI_MS) mulaiSambung();
    return;
  }

  bool tersambung = (WiFi.status() == WL_CONNECTED);
  if (tersambung && !tadiTersambung) {
    modeWifi = WIFI_TERSAMBUNG;
    Serial.print("WiFi tersambung ke ");
    Serial.print(cfg.wifiSsid);
    Serial.print(". Buka di browser HP: http://");
    Serial.println(WiFi.localIP());
    if (!mdnsJalan && MDNS.begin(NAMA_PERANGKAT)) {
      MDNS.addService("http", "tcp", 80);
      mdnsJalan = true;
    }
    kedipStripKedua(3, 150, 150);  // tersambung ke hotspot HP: 3x kedip cepat
  } else if (!tersambung && tadiTersambung) {
    Serial.println("WiFi terputus, mencoba lagi...");
    modeWifi = WIFI_MENYAMBUNG;
    waktuModeWifi = millis();
  } else if (!tersambung && millis() - waktuModeWifi > WIFI_TUNGGU_MS) {
    mulaiCadangan();
  }
  tadiTersambung = tersambung;
#endif
}


// =====================================================================
//  BAGIAN 12 : SETUP & LOOP
// =====================================================================

void setup() {
  Serial.begin(9600);
  Serial.println();
  Serial.println("ProMild Hammer");
  Serial.println("Jangan ada beban di landasan: sensor akan di-nol-kan");

  muatPengaturan();
  Serial.print("Pengaturan: ");
  cetakPengaturan();
  bool nyalaCepat = cekNyalaCepat();

  stripUtama.begin();
  stripKedua.begin();
  stripUtama.setBrightness(cfg.brightness);
  stripKedua.setBrightness(cfg.brightness);

  mulaiWifi();     // tidak menunggu; sambungan berjalan di latar belakang

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  mulaiAudio();    // +-2 detik, sekalian memberi waktu HX711 stabil
  nolkanSensor();  // titik nol awal (tidak macet walau HX711 tidak tersambung)
  resetGame();
  if (nyalaCepat) masukModeAman(AMAN_NYALA_CEPAT, "listrik dicabut-colok / RST ditekan 3 kali cepat");
}

void loop() {
  layaniWeb();
  cekWifi();
  cekSensor();

  jagaHitungNyala();

  if (tahapKalibrasi) {
    jalankanKalibrasi();             // selama kalibrasi pukulan tidak dideteksi
  } else if (modeAman) {
    jalankanModeAman();              // pukulan mati, web tetap jalan
  } else if (adaPukulan()) {
    tampilkanHasil();
    return;
  } else {
    animasiMeteor();
    cekPemicuAman();
  }
  if (!modeAman) jagaMusikIdle();
  cekPerintahSerial();
  tampilMonitorSerial();
}
