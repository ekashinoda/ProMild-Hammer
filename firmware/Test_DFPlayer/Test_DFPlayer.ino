/*
 * =====================================================================
 *  TES & PLAY DFPLAYER MINI + MICROSD  (ProMild Hammer)
 * =====================================================================
 *  Sketch terpisah untuk mengecek suara langkah demi langkah:
 *  kabel, DFPlayer, microSD, file MP3, speaker, dan kabel BUSY.
 *  Setiap langkah ditulis OK / GAGAL, lalu di akhir ada RINGKASAN
 *  berisi apa yang harus dicek.
 *
 *  Board    : NodeMCU V3 -> Arduino IDE: "NodeMCU 1.0 (ESP-12E Module)"
 *  Library  : TIDAK PERLU library DFPlayer (perintah dikirim langsung),
 *             jadi hasilnya sama untuk DFPlayer asli maupun tiruan.
 *  Wiring   : sama dengan program utama
 *               ESP D5 -> resistor 1k -> DFPlayer RX
 *               ESP D6 <- resistor 1k <- DFPlayer TX
 *               ESP D7 <- DFPlayer BUSY
 *               DFPlayer VCC -> 5 V (VIN), GND -> G (GND bersama)
 *               Speaker -> SPK_1 dan SPK_2
 *  microSD  : FAT32, maks. 32 GB, berisi folder 01 (001.mp3 .. 006.mp3)
 *
 *  CARA PAKAI
 *    1. Upload, buka Serial Monitor 9600 (line ending: "Newline").
 *    2. Tes berjalan otomatis (± 15 detik). Baca RINGKASAN di akhir.
 *    3. Setelah itu pakai MENU untuk memutar file.
 *
 *  MENU (ketik lalu Enter)
 *    1..6   putar 01/001.mp3 .. 01/006.mp3
 *    a      putar semua 001..006 berurutan dan ukur lama bunyinya
 *    n      putar file PERTAMA di kartu (tanpa folder) - untuk cek kartu
 *    + / -  volume naik / turun (0-30)
 *    s      stop
 *    t      ulangi tes lengkap
 *    d      tampilkan / sembunyikan data byte (untuk cek kabel)
 * =====================================================================
 */

#include <SoftwareSerial.h>

// --- Pin (sama dengan program utama) ---
#define DFPLAYER_TX_PIN    D5   // ESP kirim  -> DFPlayer RX
#define DFPLAYER_RX_PIN    D6   // ESP terima <- DFPlayer TX
#define DFPLAYER_BUSY_PIN  D7   // LOW = sedang memutar

// --- Pengaturan ---
const int FOLDER_SUARA = 1;     // folder "01"
const int JUMLAH_FILE  = 6;     // 001.mp3 .. 006.mp3
int       volume       = 20;    // 0-30

const char *NAMA_SUARA[JUMLAH_FILE + 1] = {
  "", "Musik idle", "Bunyi pukulan", "Hasil rendah",
  "Hasil sedang", "Hasil tinggi", "Nilai penuh"
};

// --- Perintah DFPlayer (protokol serial 9600, 10 byte) ---
const uint8_t CMD_PUTAR_NOMOR  = 0x03;  // putar file ke-N di kartu (urutan salin)
const uint8_t CMD_VOLUME       = 0x06;
const uint8_t CMD_SUMBER       = 0x09;  // 2 = microSD
const uint8_t CMD_RESET        = 0x0C;
const uint8_t CMD_PUTAR_FOLDER = 0x0F;  // putar folder/file (01/001.mp3)
const uint8_t CMD_STOP         = 0x16;
const uint8_t CMD_TANYA_STATUS = 0x42;
const uint8_t CMD_TANYA_VOLUME = 0x43;
const uint8_t CMD_TANYA_JUMLAH = 0x48;  // jumlah file di microSD
const uint8_t CMD_TANYA_FOLDER = 0x4E;  // jumlah file di satu folder

// --- Balasan / pesan dari DFPlayer ---
const uint8_t MSG_KARTU_MASUK  = 0x3A;
const uint8_t MSG_KARTU_CABUT  = 0x3B;
const uint8_t MSG_SELESAI      = 0x3D;
const uint8_t MSG_SIAP         = 0x3F;  // setelah menyala/reset, isi = media yang ada
const uint8_t MSG_ERROR        = 0x40;
const uint8_t MSG_ACK          = 0x41;

SoftwareSerial dfSerial(DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);

void ringkasan();
void menu();

bool tampilByte = false;     // menu 'd'
bool busyTadi   = false;

// Hasil tes (untuk ringkasan)
bool hasilBusyDiam   = false;
bool hasilMembalas   = false;   // ada data apa pun dari DFPlayer
bool hasilKartu      = false;   // DFPlayer bilang microSD ada
int  hasilJumlah     = -1;      // jumlah file di microSD (-1 = tidak terbaca)
int  hasilFolder     = -1;      // jumlah file di folder 01
bool hasilBunyiFolder = false;  // 01/001.mp3 berbunyi (menurut BUSY)
bool hasilBunyiNomor  = false;  // file pertama di kartu berbunyi
int  errorTerakhir   = 0;


// =====================================================================
//  Kirim & terima data DFPlayer
// =====================================================================
void cetakHex(uint8_t b) {
  if (b < 0x10) Serial.print('0');
  Serial.print(b, HEX);
}

void kirim(uint8_t cmd, uint16_t param) {
  uint8_t d[10] = {0x7E, 0xFF, 0x06, cmd, 0x00,
                   (uint8_t)(param >> 8), (uint8_t)(param & 0xFF), 0, 0, 0xEF};
  uint16_t jumlah = 0;
  for (int i = 1; i <= 6; i++) jumlah += d[i];
  uint16_t cek = 0 - jumlah;
  d[7] = cek >> 8;
  d[8] = cek & 0xFF;
  dfSerial.write(d, 10);
  if (tampilByte) {
    Serial.print("      kirim >> ");
    for (int i = 0; i < 10; i++) { cetakHex(d[i]); Serial.print(' '); }
    Serial.println();
  }
}

// Ambil satu paket balasan (10 byte). true jika dapat paket utuh & benar.
uint8_t bufTerima[10];
int     isiTerima = 0;

bool terima(uint8_t &cmd, uint16_t &param) {
  while (dfSerial.available()) {
    uint8_t b = dfSerial.read();
    if (isiTerima == 0 && b != 0x7E) {
      if (tampilByte) { Serial.print("      byte nyasar: "); cetakHex(b); Serial.println(); }
      continue;
    }
    bufTerima[isiTerima++] = b;
    if (isiTerima < 10) continue;
    isiTerima = 0;

    if (tampilByte) {
      Serial.print("      terima << ");
      for (int i = 0; i < 10; i++) { cetakHex(bufTerima[i]); Serial.print(' '); }
      Serial.println();
    }
    uint16_t jumlah = 0;
    for (int i = 1; i <= 6; i++) jumlah += bufTerima[i];
    uint16_t cek = ((uint16_t)bufTerima[7] << 8) | bufTerima[8];
    if (bufTerima[9] != 0xEF || (uint16_t)(jumlah + cek) != 0) {
      Serial.println("    ! Data dari DFPlayer rusak (cek kabel D6, resistor, GND)");
      continue;
    }
    hasilMembalas = true;
    cmd   = bufTerima[3];
    param = ((uint16_t)bufTerima[5] << 8) | bufTerima[6];
    return true;
  }
  return false;
}

void buangMasukan() {
  uint8_t c; uint16_t p;
  while (terima(c, p)) {}
}

const char *artiError(int kode) {
  switch (kode) {
    case 1:  return "microSD belum siap / sedang membaca kartu";
    case 2:  return "modul sedang tidur";
    case 3:  return "data serial rusak (cek kabel D5)";
    case 4:  return "checksum salah (cek kabel / derau)";
    case 5:  return "nomor file melebihi jumlah file di kartu";
    case 6:  return "FILE TIDAK DITEMUKAN (cek nama folder 01 / file 00x.mp3)";
    case 7:  return "perintah iklan gagal";
    case 8:  return "GAGAL MEMBACA microSD (format FAT32? kartu rusak?)";
    case 10: return "modul masuk mode tidur";
    default: return "kode tidak dikenal";
  }
}

// Jelaskan pesan yang datang sendiri dari DFPlayer.
void jelaskan(uint8_t cmd, uint16_t param) {
  switch (cmd) {
    case MSG_SIAP:
      Serial.print("    DFPlayer: siap, media: ");
      if (param & 0x02) { Serial.println("microSD ADA"); hasilKartu = true; }
      else if (param == 0) Serial.println("TIDAK ADA microSD yang terbaca");
      else { Serial.print("kode "); Serial.println(param); }
      break;
    case MSG_KARTU_MASUK: Serial.println("    DFPlayer: microSD dipasang"); hasilKartu = true; break;
    case MSG_KARTU_CABUT: Serial.println("    DFPlayer: microSD DICABUT"); hasilKartu = false; break;
    case MSG_SELESAI:
      Serial.print("    DFPlayer: selesai memutar file #");
      Serial.println(param);
      break;
    case MSG_ERROR:
      errorTerakhir = param;
      Serial.print("    DFPlayer ERROR ");
      Serial.print(param);
      Serial.print(": ");
      Serial.println(artiError(param));
      break;
    case MSG_ACK: break;
    default:
      if (tampilByte) { Serial.print("    DFPlayer: pesan "); cetakHex(cmd); Serial.println(); }
      break;
  }
}

// Tanya sesuatu, tunggu jawabannya. -1 = tidak ada jawaban.
int tanya(uint8_t cmd, uint16_t param, unsigned long batas) {
  buangMasukan();
  kirim(cmd, param);
  unsigned long mulai = millis();
  while (millis() - mulai < batas) {
    uint8_t c; uint16_t p;
    if (terima(c, p)) {
      if (c == cmd) return p;
      jelaskan(c, p);
      if (c == MSG_ERROR) return -1;
    }
    delay(2);
  }
  return -1;
}

// Proses pesan yang masuk selama 'ms' milidetik.
void dengarkan(unsigned long ms) {
  unsigned long mulai = millis();
  do {
    uint8_t c; uint16_t p;
    if (terima(c, p)) jelaskan(c, p);
    delay(2);
  } while (millis() - mulai < ms);
}

bool sedangMemutar() {
  return digitalRead(DFPLAYER_BUSY_PIN) == LOW;
}

// Tunggu BUSY menjadi LOW (mulai bunyi). true jika mulai berbunyi.
bool tungguMulaiBunyi(unsigned long batas) {
  unsigned long mulai = millis();
  while (millis() - mulai < batas) {
    if (sedangMemutar()) return true;
    uint8_t c; uint16_t p;
    if (terima(c, p)) jelaskan(c, p);
    delay(2);
  }
  return false;
}

void cetakFile(int nomor) {
  Serial.print("01/00");
  Serial.print(nomor);
  Serial.print(".mp3 (");
  Serial.print(NAMA_SUARA[nomor]);
  Serial.print(")");
}


// =====================================================================
//  Tes lengkap
// =====================================================================
void judulLangkah(int n, const char *teks) {
  Serial.println();
  Serial.print("LANGKAH ");
  Serial.print(n);
  Serial.print("/5  ");
  Serial.println(teks);
}

void hasil(bool ok, const char *teks) {
  Serial.print(ok ? "  [ OK  ] " : "  [GAGAL] ");
  Serial.println(teks);
}

void tesLengkap() {
  hasilMembalas = hasilKartu = hasilBunyiFolder = hasilBunyiNomor = false;
  hasilJumlah = hasilFolder = -1;
  errorTerakhir = 0;

  Serial.println();
  Serial.println("=====================================================");
  Serial.println(" TES DFPLAYER MINI + MICROSD");
  Serial.println("=====================================================");

  // 1. BUSY saat diam harus HIGH
  judulLangkah(1, "Cek kabel BUSY (D7) saat diam");
  kirim(CMD_STOP, 0);
  delay(300);
  hasilBusyDiam = !sedangMemutar();
  hasil(hasilBusyDiam, hasilBusyDiam ? "BUSY = HIGH (diam), normal"
                                      : "BUSY = LOW terus: kabel D7 terhubung ke GND, atau modul macet");

  // 2. Reset, lalu tunggu DFPlayer melapor microSD
  judulLangkah(2, "Reset DFPlayer, tunggu laporan microSD (maks. 4 detik)");
  buangMasukan();
  kirim(CMD_RESET, 0);
  unsigned long mulai = millis();
  while (millis() - mulai < 4000 && !hasilKartu) {
    uint8_t c; uint16_t p;
    if (terima(c, p)) jelaskan(c, p);
    delay(2);
  }
  dengarkan(300);
  if (!hasilMembalas) {
    hasil(false, "Tidak ada balasan sama sekali dari DFPlayer");
    Serial.println("          (cek D6 <- TX, daya 5 V, GND. Modul tiruan kadang memang");
    Serial.println("           tidak membalas: lanjut ke langkah 5 untuk tes bunyi)");
  } else {
    hasil(hasilKartu, hasilKartu ? "DFPlayer membalas dan microSD terbaca"
                                 : "DFPlayer membalas, tetapi microSD TIDAK terbaca");
  }

  // 3. Pilih microSD & volume
  judulLangkah(3, "Pilih microSD sebagai sumber, atur volume");
  kirim(CMD_SUMBER, 2);
  dengarkan(400);
  kirim(CMD_VOLUME, volume);
  dengarkan(200);
  int vol = tanya(CMD_TANYA_VOLUME, 0, 800);
  if (vol >= 0) {
    Serial.print("  [ OK  ] volume terbaca: ");
    Serial.println(vol);
  } else {
    Serial.print("  [ ?   ] volume dikirim (");
    Serial.print(volume);
    Serial.println("), tetapi tidak ada jawaban");
  }

  // 4. Jumlah file
  judulLangkah(4, "Hitung file di microSD");
  hasilJumlah = tanya(CMD_TANYA_JUMLAH, 0, 800);
  hasilFolder = tanya(CMD_TANYA_FOLDER, FOLDER_SUARA, 800);
  Serial.print("  File di microSD   : ");
  if (hasilJumlah >= 0) Serial.println(hasilJumlah); else Serial.println("tidak terbaca");
  Serial.print("  File di folder 01 : ");
  if (hasilFolder >= 0) Serial.println(hasilFolder); else Serial.println("tidak terbaca");
  if (hasilJumlah == 0) hasil(false, "microSD kosong / tidak terbaca");
  else if (hasilFolder >= 0 && hasilFolder < JUMLAH_FILE) hasil(false, "folder 01 kurang file (harus 6) atau tidak ada");
  else if (hasilFolder >= JUMLAH_FILE) hasil(true, "folder 01 lengkap");

  // 5. Tes bunyi
  judulLangkah(5, "Tes bunyi");
  Serial.println("  a) Putar 01/001.mp3 selama 4 detik...");
  kirim(CMD_PUTAR_FOLDER, (FOLDER_SUARA << 8) | 1);
  hasilBunyiFolder = tungguMulaiBunyi(2500);
  if (hasilBunyiFolder) {
    dengarkan(4000);
    kirim(CMD_STOP, 0);
    dengarkan(300);
  }
  hasil(hasilBunyiFolder, hasilBunyiFolder ? "01/001.mp3 berbunyi (BUSY = LOW)"
                                           : "01/001.mp3 tidak berbunyi");

  if (!hasilBunyiFolder) {
    Serial.println("  b) Putar file PERTAMA di kartu (tanpa folder) selama 4 detik...");
    kirim(CMD_PUTAR_NOMOR, 1);
    hasilBunyiNomor = tungguMulaiBunyi(2500);
    if (hasilBunyiNomor) {
      dengarkan(4000);
      kirim(CMD_STOP, 0);
      dengarkan(300);
    }
    hasil(hasilBunyiNomor, hasilBunyiNomor ? "file pertama berbunyi -> kartu terbaca, masalah di nama folder/file"
                                           : "file pertama juga tidak berbunyi");
  }

  ringkasan();
}

void ringkasan() {
  Serial.println();
  Serial.println("=====================================================");
  Serial.println(" RINGKASAN");
  Serial.println("=====================================================");
  Serial.print("  Kabel BUSY normal      : "); Serial.println(hasilBusyDiam ? "ya" : "TIDAK");
  Serial.print("  DFPlayer membalas      : "); Serial.println(hasilMembalas ? "ya" : "TIDAK");
  Serial.print("  microSD terbaca        : ");
  Serial.println(hasilKartu || hasilJumlah > 0 ? "ya" : (hasilMembalas ? "TIDAK" : "tidak diketahui"));
  Serial.print("  File di folder 01      : ");
  if (hasilFolder >= 0) Serial.println(hasilFolder); else Serial.println("tidak diketahui");
  Serial.print("  01/001.mp3 berbunyi    : "); Serial.println(hasilBunyiFolder ? "ya" : "TIDAK");
  Serial.println();

  if (hasilBunyiFolder && hasilFolder >= JUMLAH_FILE) {
    Serial.println("  SEMUA OK. Pakai menu 'a' untuk mendengar 001-006.");
    Serial.println("  Tidak ada suara dari speaker padahal OK? Cek speaker di SPK_1 & SPK_2.");
  } else if (hasilBunyiFolder) {
    Serial.println("  Suara keluar. Cek jumlah file di folder 01 (harus 001.mp3 s.d. 006.mp3).");
  } else {
    Serial.println("  YANG HARUS DICEK:");
    if (!hasilMembalas) {
      Serial.println("  - Kabel: D5 -> RX DFPlayer, D6 <- TX DFPlayer (jangan tertukar),");
      Serial.println("    masing-masing lewat resistor 1k. VCC DFPlayer ke 5 V, GND bersama.");
      Serial.println("  - Tes tanpa ESP: beri DFPlayer 5 V + GND, tempel pin IO2 ke GND");
      Serial.println("    sebentar. Jika berbunyi, modul & kartu sehat -> masalah di kabel.");
    }
    if (hasilMembalas && !hasilKartu && hasilJumlah <= 0) {
      Serial.println("  - microSD TIDAK TERBACA:");
      Serial.println("    * Format FAT32 (bukan exFAT/NTFS), kartu maks. 32 GB, satu partisi.");
      Serial.println("      Paling aman pakai aplikasi 'SD Card Formatter'.");
      Serial.println("    * Dorong kartu sampai 'klik'. Coba kartu lain (1-16 GB paling aman).");
      Serial.println("    * Daya 5 V cukup kuat; pasang kapasitor 470-1000 uF di VCC DFPlayer.");
    }
    if (hasilBunyiNomor) {
      Serial.println("  - Kartu terbaca, tapi 01/001.mp3 tidak ditemukan:");
      Serial.println("    * Folder harus bernama 01 di ROOT kartu (bukan sd-card/01).");
      Serial.println("    * Nama file 001.mp3 ... 006.mp3 (bukan 001.mp3.mp3, cek ekstensi).");
    } else if (hasilKartu || hasilJumlah > 0) {
      Serial.println("  - Kartu terbaca tetapi tidak berbunyi:");
      if (errorTerakhir == 6) Serial.println("    * File tidak ditemukan: cek nama folder 01 dan file 00x.mp3.");
      Serial.println("    * Jika speaker sebenarnya BERBUNYI: kabel BUSY (D7) yang bermasalah.");
      Serial.println("    * Jika speaker diam: cek sambungan speaker SPK_1 & SPK_2.");
    }
  }
  Serial.println("=====================================================");
  menu();
}

void menu() {
  Serial.println();
  Serial.println("MENU (ketik lalu Enter):");
  Serial.println("  1..6  putar 01/001.mp3 .. 01/006.mp3");
  Serial.println("  a     putar semua 001..006 dan ukur lama bunyinya");
  Serial.println("  n     putar file pertama di kartu (tanpa folder)");
  Serial.println("  + -   volume naik / turun");
  Serial.println("  s     stop");
  Serial.println("  t     ulangi tes lengkap");
  Serial.println("  d     tampilkan / sembunyikan data byte");
  Serial.println();
}


// =====================================================================
//  Putar semua file & ukur lamanya
// =====================================================================
void putarSemua() {
  Serial.println();
  Serial.println("Putar 001..006 (ketik apa saja untuk melewati satu file)");
  int berbunyi = 0;
  for (int n = 1; n <= JUMLAH_FILE; n++) {
    Serial.print("  ");
    cetakFile(n);
    Serial.print("  ");
    kirim(CMD_PUTAR_FOLDER, (FOLDER_SUARA << 8) | n);
    if (!tungguMulaiBunyi(2500)) {
      Serial.println("TIDAK BERBUNYI");
      continue;
    }
    berbunyi++;
    unsigned long mulai = millis();
    bool lewati = false;
    while (sedangMemutar() && millis() - mulai < 30000) {
      if (Serial.available()) {
        while (Serial.available()) Serial.read();
        kirim(CMD_STOP, 0);
        lewati = true;
        break;
      }
      uint8_t c; uint16_t p;
      if (terima(c, p) && c != MSG_SELESAI) jelaskan(c, p);
      delay(2);
    }
    if (lewati) {
      Serial.println("dilewati");
    } else {
      unsigned long lama = millis() - mulai;
      Serial.print("OK, ");
      Serial.print(lama / 1000);
      Serial.print(',');
      Serial.print((lama % 1000) / 100);
      Serial.println(" detik");
    }
    dengarkan(300);
  }
  Serial.print("Hasil: ");
  Serial.print(berbunyi);
  Serial.print(" dari ");
  Serial.print(JUMLAH_FILE);
  Serial.println(" file berbunyi");
  menu();
}


// =====================================================================
//  Menu
// =====================================================================
void cekMenu() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '\n' || c == '\r' || c == ' ') return;

  if (c >= '1' && c <= '0' + JUMLAH_FILE) {
    int n = c - '0';
    Serial.print("Putar ");
    cetakFile(n);
    Serial.println();
    kirim(CMD_PUTAR_FOLDER, (FOLDER_SUARA << 8) | n);
    if (!tungguMulaiBunyi(2500)) Serial.println("  TIDAK BERBUNYI (lihat pesan DFPlayer di atas, jika ada)");
  } else if (c == 'a') {
    putarSemua();
  } else if (c == 'n') {
    Serial.println("Putar file pertama di kartu (tanpa folder)");
    kirim(CMD_PUTAR_NOMOR, 1);
    if (!tungguMulaiBunyi(2500)) Serial.println("  TIDAK BERBUNYI");
  } else if (c == '+' || c == '-') {
    volume = constrain(volume + (c == '+' ? 2 : -2), 0, 30);
    kirim(CMD_VOLUME, volume);
    Serial.print("Volume ");
    Serial.println(volume);
  } else if (c == 's') {
    kirim(CMD_STOP, 0);
    Serial.println("Stop");
  } else if (c == 't') {
    tesLengkap();
  } else if (c == 'd') {
    tampilByte = !tampilByte;
    Serial.println(tampilByte ? "Data byte DITAMPILKAN" : "Data byte disembunyikan");
  } else {
    menu();
  }
}


// =====================================================================
//  setup & loop
// =====================================================================
void setup() {
  Serial.begin(9600);
  delay(300);
  pinMode(DFPLAYER_BUSY_PIN, INPUT_PULLUP);
  dfSerial.begin(9600);
  Serial.println();
  Serial.println("Menunggu DFPlayer menyala (2 detik)...");
  dengarkan(2000);              // pesan saat menyala juga ditampilkan
  tesLengkap();
  busyTadi = sedangMemutar();
}

void loop() {
  cekMenu();

  uint8_t c; uint16_t p;
  if (terima(c, p)) jelaskan(c, p);

  bool busy = sedangMemutar();
  if (busy != busyTadi) {
    busyTadi = busy;
    Serial.println(busy ? "  (BUSY: mulai berbunyi)" : "  (BUSY: selesai)");
  }
  delay(2);
}
