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
 *             (SoftwareSerial sudah termasuk di core ESP8266)
 *
 *  CARA KERJA
 *    1. Saat menyala, load cell di-tare (nol-kan). Jangan ada beban.
 *    2. Saat menunggu, strip utama menampilkan animasi meteor.
 *    3. Saat dipukul, nilai puncak diambil, lalu strip naik sesuai
 *       kekuatan pukulan dan berkedip. Jika mencapai skala penuh,
 *       kedua strip berkedip lebih lama.
 *    4. Tombol = mode setting. Putar potensio selama 10 detik untuk
 *       mengatur nilai skala penuh (posisinya terlihat sebagai 1 LED).
 *    5. Kalibrasi via Serial Monitor (9600): '+'/'a' naik, '-'/'z' turun.
 *    6. Suara dari DFPlayer Mini (microSD): musik idle, bunyi pukulan,
 *       bunyi hasil (rendah/sedang/tinggi/penuh), bunyi mode setting.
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
 *    BAGIAN 7  : Potensio, reset & mode setting
 *    BAGIAN 8  : Load cell (deteksi pukulan)
 *    BAGIAN 9  : Tampilan hasil pukulan
 *    BAGIAN 10 : Kalibrasi lewat Serial Monitor
 *    BAGIAN 11 : setup() dan loop()
 *
 *  Setiap fungsi ditulis SEBELUM dipakai, jadi urutan file ini juga
 *  urutan membacanya.
 * =====================================================================
 */

#include "HX711.h"
#include <Adafruit_NeoPixel.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>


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

// --- LED ---
#define JUMLAH_LED   26            // jumlah LED per strip
#define TIPE_LED     NEO_RGB       // ganti NEO_GRB jika warna merah/hijau tertukar
#define BRIGHTNESS   255           // 0-255. Turunkan jika power supply kurang kuat

// --- Load cell ---
float      calibration_factor = -7050;      // faktor kalibrasi HX711
const int  AMBANG_PUKULAN     = 15;         // bacaan > nilai ini dianggap pukulan
const unsigned long JENDELA_PUNCAK_MS = 250; // lama mencari nilai puncak pukulan

// --- Skala (diatur dengan potensio) ---
const int  SKALA_MIN = 50;         // nilai skala penuh paling kecil
const int  SKALA_MAX = 500;        // nilai skala penuh paling besar

// --- Waktu animasi ---
const unsigned long LAMA_MODE_SETTING_MS = 10000; // lama mode setting
const int  KECEPATAN_METEOR_MS = 30;  // makin besar makin lambat
const int  KECEPATAN_WIPE_MS   = 7;   // kilatan putih sebelum meteran naik
const int  JEDA_KEDIP_MS       = 100; // lama nyala / mati saat berkedip
const int  JUMLAH_KEDIP_NORMAL = 10;  // jumlah kedip pukulan biasa
const int  JUMLAH_KEDIP_MAX    = 30;  // jumlah kedip saat skala penuh

// --- Audio (DFPlayer Mini) ---
#define PAKAI_AUDIO        1       // 1 = pakai DFPlayer, 0 = tanpa suara
const int  VOLUME_AUDIO      = 25;  // 0-30
const bool MUSIK_IDLE_AKTIF  = true;// putar musik idle berulang saat menunggu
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

int  nilaiSkala   = 0;      // nilai pukulan yang dianggap "penuh" (dari potensio)
int  nilaiPukulan = 0;      // nilai puncak pukulan terakhir
bool tombolLama   = HIGH;   // status tombol sebelumnya (untuk deteksi tekan)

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
  dfPlayer.volume(VOLUME_AUDIO);
  delay(100);
  Serial.println("DFPlayer siap");
#endif
}

// Putar satu file dari folder suara. File baru menghentikan file lama.
void putarSuara(int nomorFile) {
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
  if (MUSIK_IDLE_AKTIF && !audioSedangMain()) {
    putarSuara(SUARA_IDLE);
  }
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
//  BAGIAN 7 : POTENSIO, RESET & MODE SETTING
// =====================================================================

// Baca potensio -> nilai skala penuh (SKALA_MIN..SKALA_MAX).
int bacaPotensio() {
  int nilai = map(analogRead(POT_PIN), 0, 1023, SKALA_MIN, SKALA_MAX);
  return constrain(nilai, SKALA_MIN, SKALA_MAX);
}

// Kembali ke kondisi siap: LED mati, baca skala, tare ulang load cell.
// Dipanggil setelah setiap pukulan dan setelah mode setting.
void resetGame() {
  matikanSemua();

  nilaiSkala = bacaPotensio();
  Serial.print("Skala penuh: ");
  Serial.println(nilaiSkala);

  scale.set_scale(calibration_factor);
  scale.tare();            // nol-kan ulang (landasan harus diam)

  nilaiPukulan = 0;
}

// Mode setting: posisi potensio ditampilkan sebagai 1 LED putih
// selama LAMA_MODE_SETTING_MS, lalu nilai disimpan.
void modeSetting() {
  Serial.println("Mode setting...");
  putarSuara(SUARA_SETTING);
  matikanSemua();

  unsigned long mulai = millis();
  while (millis() - mulai < LAMA_MODE_SETTING_MS) {
    nilaiSkala = bacaPotensio();
    int led = map(nilaiSkala, SKALA_MIN, SKALA_MAX, 0, JUMLAH_LED - 1);
    stripUtama.clear();
    stripUtama.setPixelColor(led, PUTIH);
    stripUtama.show();
    delay(50);
  }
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

// Pukulan hanya berlangsung sesaat, jadi bacaan pertama belum tentu
// puncaknya. Ambil nilai terbesar selama JENDELA_PUNCAK_MS.
int ambilNilaiPuncak(int nilaiAwal) {
  int puncak = nilaiAwal;
  unsigned long mulai = millis();
  while (millis() - mulai < JENDELA_PUNCAK_MS) {
    if (scale.is_ready()) {
      int nilai = scale.get_units();
      Serial.print("\t");
      Serial.println(nilai);
      if (nilai > puncak) puncak = nilai;
    }
    yield();
  }
  return puncak;
}

// Cek apakah ada pukulan. Mengembalikan true jika ada,
// dan nilainya disimpan di 'nilaiPukulan'.
bool adaPukulan() {
  if (!scale.is_ready()) return false;   // jangan menunggu HX711

  int nilai = scale.get_units();
  if (nilai <= AMBANG_PUKULAN) return false;

  Serial.print("\t");
  Serial.println(nilai);
  nilaiPukulan = ambilNilaiPuncak(nilai);
  Serial.print("Puncak: ");
  Serial.println(nilaiPukulan);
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
    if (jumlahLed <= 10) delay(j * 5);
    if (jumlahLed > 10)  delay(j * 7);
    if (jumlahLed > 20)  delay(j * 10);
    if (jumlahLed > 30)  delay(j * 12);
    if (jumlahLed > 40)  delay(j * 15);
    if (jumlahLed > 50)  delay(j * 17);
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
    delay(JEDA_KEDIP_MS);

    // mati
    isiStrip(stripUtama, MATI, jumlahLed);
    if (skalaPenuh) isiStrip(stripKedua, MATI, JUMLAH_LED);
    stripUtama.show();
    stripKedua.show();
    delay(JEDA_KEDIP_MS);
  }
}

// Ubah nilai pukulan menjadi jumlah LED, lalu tampilkan.
void tampilkanHasil() {
  int jumlahLed = map(nilaiPukulan, 0, nilaiSkala, 0, JUMLAH_LED);
  bool skalaPenuh = (jumlahLed >= JUMLAH_LED);
  jumlahLed = constrain(jumlahLed, 0, JUMLAH_LED);

  int persen = (long)nilaiPukulan * 100 / nilaiSkala;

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
//  BAGIAN 10 : KALIBRASI LEWAT SERIAL MONITOR
// =====================================================================

// Ketik '+' atau 'a' untuk menaikkan, '-' atau 'z' untuk menurunkan.
void cekKalibrasiSerial() {
  if (!Serial.available()) return;

  char huruf = Serial.read();
  if (huruf == '+' || huruf == 'a')      calibration_factor += 10;
  else if (huruf == '-' || huruf == 'z') calibration_factor -= 10;
  else return;

  scale.set_scale(calibration_factor);
  Serial.print("calibration_factor: ");
  Serial.println(calibration_factor);
}


// =====================================================================
//  BAGIAN 11 : SETUP & LOOP
// =====================================================================

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // di D0 tetap butuh resistor 10k ke 3V3
  pinMode(POT_PIN, INPUT);

  stripUtama.begin();
  stripKedua.begin();
  stripUtama.setBrightness(BRIGHTNESS);
  stripKedua.setBrightness(BRIGHTNESS);

  Serial.begin(9600);
  Serial.println();
  Serial.println("ProMild Hammer");
  Serial.println("Remove all weight from scale");

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  Serial.print("Zero factor: ");
  Serial.println(scale.read_average());

  mulaiAudio();
  resetGame();
}

void loop() {
  cekTombol();

  if (adaPukulan()) {
    tampilkanHasil();
    return;
  }

  animasiMeteor();
  jagaMusikIdle();
  cekKalibrasiSerial();
}
