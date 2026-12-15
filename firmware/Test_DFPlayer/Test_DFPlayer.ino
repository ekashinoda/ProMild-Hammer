/*
 * =====================================================================
 *  TEST DFPLAYER MINI + MICROSD  (ProMild Hammer)
 * =====================================================================
 *  Sketch terpisah khusus untuk mengetes suara: DFPlayer Mini, isi
 *  microSD (folder 01, file 001.mp3 s.d. 006.mp3), speaker, dan kabel
 *  BUSY. Tidak memakai LED, sensor, maupun WiFi.
 *
 *  Board    : NodeMCU V3 -> Arduino IDE: "NodeMCU 1.0 (ESP-12E Module)"
 *  Library  : DFRobotDFPlayerMini (oleh DFRobot)
 *  Wiring   : sama dengan program utama
 *               ESP D5 -> resistor 1k -> DFPlayer RX
 *               ESP D6 <- resistor 1k <- DFPlayer TX
 *               ESP D7 <- DFPlayer BUSY (LOW = sedang memutar)
 *               DFPlayer VCC -> 5 V, GND -> G (GND bersama)
 *               Speaker 3 W -> SPK_1 dan SPK_2
 *  microSD  : FAT32, berisi folder 01 dari repository (sd-card/01)
 *
 *  CARA PAKAI
 *    1. Upload, buka Serial Monitor 9600 (line ending: "Newline").
 *    2. Saat menyala, sketch mengecek DFPlayer dan isi microSD, lalu
 *       memutar 001 s.d. 006 satu per satu (tes otomatis).
 *       Untuk setiap file tercetak lama bunyinya menurut pin BUSY:
 *         01/003.mp3  Hasil rendah   OK, berbunyi 2,2 dtk
 *    3. Setelah itu, ketik perintah untuk mengetes lagi.
 *
 *  PERINTAH (ketik lalu Enter)
 *    1..6   putar 01/001.mp3 .. 01/006.mp3
 *    a      tes otomatis: putar 001 s.d. 006 berurutan
 *    l      musik idle (001) diulang terus, seperti program utama
 *    s      stop
 *    + / -  volume naik / turun (0-30)
 *    i      info: status, volume, jumlah file di SD dan di folder 01
 *    r      reset DFPlayer (seperti dicabut-pasang)
 *
 *  CEK MASALAH
 *    - "DFPlayer TIDAK MEMBALAS": cek kabel D6 <- TX, D5 -> RX (jangan
 *      tertukar), resistor 1k, daya 5 V, GND bersama. Beberapa modul
 *      tiruan memang tidak pernah membalas; jika file tetap berbunyi,
 *      program utama tetap bisa dipakai (program utama tidak menunggu
 *      balasan).
 *    - Jumlah file 0 / "SD card tidak terbaca": microSD harus FAT32,
 *      maks. 32 GB, terpasang rapat. Coba format ulang.
 *    - "TIDAK BERBUNYI": file tidak ada / salah nama (harus 01/001.mp3),
 *      atau kabel BUSY (D7) belum tersambung. Jika speaker berbunyi
 *      tetapi tertulis TIDAK BERBUNYI -> kabel BUSY yang bermasalah.
 *    - File yang diputar salah urutan: salin ulang file ke microSD satu
 *      per satu mulai dari 001.mp3 (sebagian modul memakai urutan salin).
 *    - Suara pecah / modul reset saat keras: daya 5 V kurang kuat, pasang
 *      kapasitor 470-1000 uF di VCC DFPlayer, atau turunkan volume.
 * =====================================================================
 */

#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// --- Pin (sama dengan program utama) ---
#define DFPLAYER_TX_PIN    D5   // ESP kirim  -> DFPlayer RX
#define DFPLAYER_RX_PIN    D6   // ESP terima <- DFPlayer TX
#define DFPLAYER_BUSY_PIN  D7   // LOW = sedang memutar

// --- Pengaturan ---
const int  FOLDER_SUARA   = 1;      // folder "01" di microSD
const int  JUMLAH_FILE    = 6;      // 001.mp3 .. 006.mp3
int        volume         = 20;     // 0-30 (program utama awalnya 25)
const unsigned long BATAS_MULAI_MS = 2000;   // BUSY harus LOW dalam waktu ini
const unsigned long BATAS_LAMA_MS  = 30000;  // satu file paling lama diputar

const char *NAMA_SUARA[JUMLAH_FILE + 1] = {
  "", "Musik idle", "Bunyi pukulan", "Hasil rendah",
  "Hasil sedang", "Hasil tinggi", "Nilai penuh"
};

SoftwareSerial      dfSerial(DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);
DFRobotDFPlayerMini dfPlayer;

bool          membalas    = false;  // DFPlayer menjawab perintah?
bool          ulangIdle   = false;  // mode 'l'
bool          busyTadi    = false;
unsigned long waktuPutar  = 0;      // kapan perintah putar terakhir dikirim


// ---------------------------------------------------------------------
//  Bantu
// ---------------------------------------------------------------------
bool sedangMemutar() {
  return digitalRead(DFPLAYER_BUSY_PIN) == LOW;
}

void cetakNamaFile(int nomor) {
  Serial.print("01/00");
  Serial.print(nomor);
  Serial.print(".mp3  ");
  Serial.print(NAMA_SUARA[nomor]);
}

// Tampilkan pesan yang dikirim DFPlayer sendiri (kartu dicabut, error, dll).
void cetakPesanDFPlayer() {
  if (!dfPlayer.available()) return;
  uint8_t jenis = dfPlayer.readType();
  int     nilai = dfPlayer.read();
  switch (jenis) {
    case DFPlayerCardInserted: Serial.println("[DFPlayer] microSD dipasang"); break;
    case DFPlayerCardRemoved:  Serial.println("[DFPlayer] microSD DICABUT"); break;
    case DFPlayerCardOnline:   Serial.println("[DFPlayer] microSD siap"); break;
    case DFPlayerPlayFinished:
      Serial.print("[DFPlayer] selesai memutar file #");
      Serial.println(nilai);
      break;
    case DFPlayerError:
      Serial.print("[DFPlayer] ERROR: ");
      switch (nilai) {
        case Busy:             Serial.println("microSD tidak terbaca / belum siap"); break;
        case Sleeping:         Serial.println("modul sedang tidur"); break;
        case SerialWrongStack: Serial.println("data serial rusak (cek kabel)"); break;
        case CheckSumNotMatch: Serial.println("checksum salah (cek kabel / derau)"); break;
        case FileIndexOut:     Serial.println("nomor file di luar jumlah file"); break;
        case FileMismatch:     Serial.println("file tidak ditemukan (cek nama 01/00x.mp3)"); break;
        case Advertise:        Serial.println("perintah advertise gagal"); break;
        default:               Serial.println(nilai); break;
      }
      break;
    default: break;   // TimeOut / WrongStack: abaikan
  }
}

// Kirim perintah putar tanpa menunggu.
void putar(int nomor) {
  dfPlayer.playFolder(FOLDER_SUARA, nomor);
  waktuPutar = millis();
  Serial.print("Putar ");
  cetakNamaFile(nomor);
  Serial.println();
}

// Putar satu file sampai selesai, lalu laporkan hasilnya (tes otomatis).
// Mengembalikan true jika BUSY menunjukkan file berbunyi.
bool putarDanUkur(int nomor) {
  cetakNamaFile(nomor);
  Serial.print("  ");
  dfPlayer.playFolder(FOLDER_SUARA, nomor);
  unsigned long mulai = millis();

  while (!sedangMemutar() && millis() - mulai < BATAS_MULAI_MS) {
    cetakPesanDFPlayer();
    delay(5);
  }
  if (!sedangMemutar()) {
    Serial.println("TIDAK BERBUNYI (file tidak ada, atau kabel BUSY D7 lepas)");
    return false;
  }
  unsigned long bunyi = millis();
  while (sedangMemutar() && millis() - bunyi < BATAS_LAMA_MS) {
    cetakPesanDFPlayer();
    if (Serial.available()) {             // tombol apa saja = lewati
      while (Serial.available()) Serial.read();
      dfPlayer.stop();
      Serial.println("dilewati");
      delay(300);
      return true;
    }
    delay(5);
  }
  unsigned long lama = millis() - bunyi;
  Serial.print("OK, berbunyi ");
  Serial.print(lama / 1000);
  Serial.print(',');
  Serial.print((lama % 1000) / 100);
  Serial.println(" dtk");
  delay(300);
  return true;
}

void tesOtomatis() {
  ulangIdle = false;
  Serial.println();
  Serial.println("=== Tes otomatis 001 s.d. 006 (ketik apa saja untuk lewati satu file) ===");
  int berhasil = 0;
  for (int n = 1; n <= JUMLAH_FILE; n++) {
    if (putarDanUkur(n)) berhasil++;
  }
  Serial.print("=== Hasil: ");
  Serial.print(berhasil);
  Serial.print(" dari ");
  Serial.print(JUMLAH_FILE);
  Serial.println(" file berbunyi ===");
  if (berhasil == 0) {
    Serial.println("Tidak ada yang berbunyi menurut BUSY. Jika speaker sebenarnya berbunyi,");
    Serial.println("kabel BUSY (D7) yang bermasalah. Jika speaker diam, cek microSD & speaker.");
  }
  Serial.println();
}

void info() {
  Serial.println();
  Serial.println("--- Info DFPlayer ---");
  int status = dfPlayer.readState();
  int vol    = dfPlayer.readVolume();
  int total  = dfPlayer.readFileCounts();
  int di01   = dfPlayer.readFileCountsInFolder(FOLDER_SUARA);
  membalas = (status >= 0 || vol >= 0);

  Serial.print("Membalas perintah : ");
  Serial.println(membalas ? "ya" : "TIDAK (cek kabel D6 <- TX, atau modul tiruan)");
  Serial.print("Volume            : ");
  if (vol >= 0) Serial.println(vol); else Serial.println("(tidak terbaca)");
  Serial.print("File di microSD   : ");
  if (total >= 0) Serial.println(total); else Serial.println("(tidak terbaca)");
  Serial.print("File di folder 01 : ");
  if (di01 >= 0) {
    Serial.print(di01);
    if (di01 < JUMLAH_FILE) Serial.print("  <- KURANG, harus 6 (001.mp3 s.d. 006.mp3)");
    Serial.println();
  } else {
    Serial.println("(tidak terbaca)");
  }
  Serial.print("Pin BUSY (D7)     : ");
  Serial.println(sedangMemutar() ? "LOW (sedang memutar)" : "HIGH (diam)");
  Serial.println("---------------------");
  Serial.println();
}

void mulaiDFPlayer() {
  Serial.println("Menyambung ke DFPlayer...");
  // isACK = true: tunggu balasan, supaya ketahuan kabel TX/RX sudah benar.
  membalas = dfPlayer.begin(dfSerial, true, true);
  if (!membalas) {
    Serial.println("DFPlayer TIDAK MEMBALAS. Cek: D5 -> RX, D6 <- TX (lewat 1k),");
    Serial.println("5 V & GND, microSD terpasang. Tes tetap dilanjutkan; modul tiruan");
    Serial.println("kadang tidak membalas tetapi tetap bisa memutar suara.");
    dfPlayer.begin(dfSerial, false, false);   // lanjut tanpa menunggu balasan
  } else {
    Serial.println("DFPlayer membalas: kabel serial OK");
  }
  dfPlayer.setTimeOut(500);
  delay(200);
  dfPlayer.volume(volume);
  delay(100);
}

void cekPerintah() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '\n' || c == '\r' || c == ' ') return;

  if (c >= '1' && c <= '0' + JUMLAH_FILE) {
    ulangIdle = false;
    putar(c - '0');
  } else if (c == 'a') {
    tesOtomatis();
  } else if (c == 'l') {
    ulangIdle = true;
    Serial.println("Musik idle diulang terus (ketik s untuk berhenti)");
    putar(1);
  } else if (c == 's') {
    ulangIdle = false;
    dfPlayer.stop();
    Serial.println("Stop");
  } else if (c == '+' || c == '-') {
    volume = constrain(volume + (c == '+' ? 2 : -2), 0, 30);
    dfPlayer.volume(volume);
    Serial.print("Volume ");
    Serial.println(volume);
  } else if (c == 'i') {
    info();
  } else if (c == 'r') {
    ulangIdle = false;
    Serial.println("Reset DFPlayer...");
    dfPlayer.reset();
    delay(1500);
    dfPlayer.volume(volume);
    Serial.println("Selesai reset");
  } else {
    Serial.println("Perintah: 1-6 putar | a tes otomatis | l ulang musik idle | s stop | + - volume | i info | r reset");
  }
}


// ---------------------------------------------------------------------
//  setup & loop
// ---------------------------------------------------------------------
void setup() {
  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("=== TEST DFPLAYER + MICROSD (ProMild Hammer) ===");

  pinMode(DFPLAYER_BUSY_PIN, INPUT_PULLUP);
  dfSerial.begin(9600);
  delay(1500);                           // DFPlayer butuh waktu untuk siap

  mulaiDFPlayer();
  info();
  tesOtomatis();
  Serial.println("Perintah: 1-6 putar | a tes otomatis | l ulang musik idle | s stop | + - volume | i info | r reset");
}

void loop() {
  cekPerintah();
  cetakPesanDFPlayer();

  // Tampilkan kapan suara mulai & selesai menurut pin BUSY.
  bool busy = sedangMemutar();
  if (busy != busyTadi) {
    busyTadi = busy;
    Serial.println(busy ? "  BUSY: mulai berbunyi" : "  BUSY: selesai");
  }

  // Mode 'l': putar ulang musik idle setelah selesai (seperti program utama).
  if (ulangIdle && !busy && millis() - waktuPutar > 1000) {
    putar(1);
  }
  delay(5);
}
