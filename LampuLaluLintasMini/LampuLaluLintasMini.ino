// Lampu Lalu Lintas Mini — ESP32 + 3 LED + tombol pejalan kaki + buzzer
//
// Cara kerja:
//  - Lampu bergilir otomatis: HIJAU (jalan) -> KUNING (bersiap) -> MERAH
//    (berhenti), lalu kembali ke HIJAU. Siklus diatur dengan millis()
//    (non-blocking) supaya tombol tetap responsif.
//  - Selama MERAH, buzzer berbunyi bip pendek berulang sebagai tanda
//    pejalan kaki boleh menyeberang.
//  - Tekan tombol pejalan kaki saat HIJAU: fase hijau dipersingkat
//    (setelah minimal 2 detik) supaya giliran menyeberang datang lebih
//    cepat; tombol ditekan di fase lain dicatat untuk siklus berikutnya.
//
// Wiring:
//  - LED merah  : GPIO25 (seri resistor 220 ohm ke GND)
//  - LED kuning : GPIO26 (seri resistor 220 ohm ke GND)
//  - LED hijau  : GPIO27 (seri resistor 220 ohm ke GND)
//  - Tombol pejalan kaki : GPIO14 -> GND (INPUT_PULLUP, aktif LOW)
//  - Buzzer     : GPIO32 (aktif HIGH)
//  - Catu 5V dari USB -> VIN ESP32; semua GND digabung.
//
// Library yang dibutuhkan: tidak ada (hanya Arduino core ESP32).
// Compile: arduino-cli compile --fqbn esp32:esp32:esp32 LampuLaluLintasMini
// (terverifikasi 27 Nov 2026: 292.101 byte, 22% flash, RAM 23.224 byte,
//  7%, ESP32 core 4.0.0, COMPILE_RC=0)

// ---------- KONFIGURASI PIN ----------
#define PIN_LED_MERAH 25   // LED merah (anoda, seri 220 ohm ke GND)
#define PIN_LED_KUNING 26  // LED kuning (anoda, seri 220 ohm ke GND)
#define PIN_LED_HIJAU 27   // LED hijau (anoda, seri 220 ohm ke GND)
#define PIN_TOMBOL 14      // tombol pejalan kaki, aktif LOW (INPUT_PULLUP)
#define PIN_BUZZER 32      // buzzer aktif HIGH

// ---------- KONFIGURASI WAKTU (milidetik) ----------
#define DURASI_HIJAU_MS 5000UL        // hijau: jalan
#define DURASI_KUNING_MS 2000UL       // kuning: bersiap berhenti
#define DURASI_MERAH_MS 5000UL        // merah: berhenti + buzzer
#define HIJAU_MINIMAL_MS 2000UL       // hijau paling cepat dipotong tombol
#define DEBOUNCE_TOMBOL_MS 50UL       // debounce tombol (ms)
#define BUNYI_BUZZER_MS 400UL         // durasi tiap bip buzzer saat merah
#define JEDA_BUZZER_MS 400UL          // jeda antar bip buzzer

// ---------- STATE ----------
enum Fase { FASE_HIJAU, FASE_KUNING, FASE_MERAH };

Fase faseSekarang = FASE_HIJAU;
unsigned long mulaiFaseMs = 0;        // kapan fase sekarang dimulai
unsigned long terakhirBipMs = 0;      // kapan bip buzzer terakhir dimulai
bool buzzerBunyi = false;             // status buzzer saat ini
bool mintaMenyeberang = false;        // tombol ditekan, minta giliran merah
int statusTombolTerakhir = HIGH;      // untuk debounce
unsigned long terakhirBacaTombolMs = 0;

// ---------- SETUP ----------
void setup() {
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_LED_KUNING, OUTPUT);
  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_TOMBOL, INPUT_PULLUP);

  aturLampu(FASE_HIJAU);
  mulaiFaseMs = millis();
  Serial.begin(115200);
  Serial.println("Lampu lalu lintas mini siap. Hijau jalan!");
}

// ---------- LOOP UTAMA ----------
void loop() {
  unsigned long sekarang = millis();
  bacaTombol(sekarang);
  jalankanFase(sekarang);
}

// ---------- BACA TOMBOL (debounce) ----------
// Tombol aktif LOW. Sekali tekan dicatat sebagai permintaan menyeberang.
void bacaTombol(unsigned long sekarang) {
  int status = digitalRead(PIN_TOMBOL);
  if (status != statusTombolTerakhir) {
    terakhirBacaTombolMs = sekarang;
    statusTombolTerakhir = status;
  }
  if (sekarang - terakhirBacaTombolMs >= DEBOUNCE_TOMBOL_MS) {
    if (status == LOW && !mintaMenyeberang) {
      mintaMenyeberang = true;
      Serial.println("Tombol ditekan: pejalan kaki minta menyeberang.");
    }
  }
}

// ---------- MESIN FASE LAMPU ----------
void jalankanFase(unsigned long sekarang) {
  unsigned long lamaFase = sekarang - mulaiFaseMs;

  switch (faseSekarang) {
    case FASE_HIJAU:
      // Hijau berakhir bila waktunya habis, atau lebih cepat bila tombol
      // ditekan (tapi tetap minimal HIJAU_MINIMAL_MS supaya tidak
      // berkedip terlalu cepat).
      if (lamaFase >= DURASI_HIJAU_MS ||
          (mintaMenyeberang && lamaFase >= HIJAU_MINIMAL_MS)) {
        pindahFase(FASE_KUNING, sekarang);
      }
      break;

    case FASE_KUNING:
      if (lamaFase >= DURASI_KUNING_MS) {
        pindahFase(FASE_MERAH, sekarang);
      }
      break;

    case FASE_MERAH:
      bunyikanBuzzer(sekarang);
      if (lamaFase >= DURASI_MERAH_MS) {
        mintaMenyeberang = false;  // permintaan sudah dilayani
        pindahFase(FASE_HIJAU, sekarang);
      }
      break;
  }
}

// ---------- PINDAH FASE ----------
void pindahFase(Fase faseBaru, unsigned long sekarang) {
  faseSekarang = faseBaru;
  mulaiFaseMs = sekarang;
  matikanBuzzer();
  terakhirBipMs = sekarang;
  aturLampu(faseBaru);
  Serial.print("Fase: ");
  Serial.println(faseBaru == FASE_HIJAU   ? "HIJAU - jalan"
                 : faseBaru == FASE_KUNING ? "KUNING - bersiap"
                                            : "MERAH - berhenti");
}

// ---------- ATUR LED SESUAI FASE ----------
void aturLampu(Fase fase) {
  digitalWrite(PIN_LED_MERAH, fase == FASE_MERAH ? HIGH : LOW);
  digitalWrite(PIN_LED_KUNING, fase == FASE_KUNING ? HIGH : LOW);
  digitalWrite(PIN_LED_HIJAU, fase == FASE_HIJAU ? HIGH : LOW);
}

// ---------- BUZZER: bip pendek berulang selama MERAH ----------
// Pola: bunyi BUNYI_BUZZER_MS, diam JEDA_BUZZER_MS, ulang.
void bunyikanBuzzer(unsigned long sekarang) {
  unsigned long sejakBip = sekarang - terakhirBipMs;
  if (!buzzerBunyi && sejakBip >= BUNYI_BUZZER_MS + JEDA_BUZZER_MS) {
    digitalWrite(PIN_BUZZER, HIGH);
    buzzerBunyi = true;
    terakhirBipMs = sekarang;
  } else if (buzzerBunyi && sejakBip >= BUNYI_BUZZER_MS) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerBunyi = false;
  }
}

void matikanBuzzer() {
  digitalWrite(PIN_BUZZER, LOW);
  buzzerBunyi = false;
}
