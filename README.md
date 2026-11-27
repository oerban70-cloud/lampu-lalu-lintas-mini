# Lampu Lalu Lintas Mini — ESP32 + 3 LED + Tombol + Buzzer

Lampu lalu lintas mini yang mengatur giliran jalan sendiri. Hijau lima
detik untuk jalan, kuning dua detik bersiap, merah lima detik berhenti —
lalu kembali hijau. Selama merah, buzzer berbunyi bip pendek berulang
sebagai tanda pejalan kaki boleh menyeberang. Tekan tombol pejalan kaki
saat hijau: fase hijau dipersingkat (setelah minimal dua detik) supaya
giliran menyeberang datang lebih cepat.

Video penjelasan (60 detik):
https://youtube.com/shorts/v0EvVlrlcfg

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| LED merah | Menyala saat MERAH (berhenti) |
| LED kuning | Menyala saat KUNING (bersiap) |
| LED hijau | Menyala saat HIJAU (jalan) |
| Resistor 220 Ω | Satu per LED, seri ke GND |
| Tombol | Minta menyeberang (INPUT_PULLUP, aktif LOW) |
| Buzzer | Bip saat MERAH (aktif HIGH) |
| Adaptor USB 5V | Catu daya ke VIN ESP32 |

## Wiring

| Dari | Ke |
|---|---|
| LED merah (anoda) | ESP32 GPIO25, seri resistor 220 Ω ke GND |
| LED kuning (anoda) | ESP32 GPIO26, seri resistor 220 Ω ke GND |
| LED hijau (anoda) | ESP32 GPIO27, seri resistor 220 Ω ke GND |
| Tombol | ESP32 GPIO14 → GND |
| Buzzer (+) | ESP32 GPIO32 |
| Buzzer (−) | GND |
| Adaptor 5V | ESP32 VIN 5V |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. Siklus otomatis dengan `millis()` (non-blocking): HIJAU 5 detik →
   KUNING 2 detik → MERAH 5 detik → kembali HIJAU.
2. Selama MERAH, buzzer berbunyi bip 400 ms, diam 400 ms, berulang.
3. Tombol ditekan saat HIJAU → hijau berakhir lebih cepat (tetapi tetap
   minimal 2 detik supaya lampu tidak berkedip terlalu cepat), lalu
   KUNING → MERAH dengan buzzer. Tombol ditekan di fase lain dicatat
   untuk siklus berikutnya.
4. Tombol memakai debounce 50 ms supaya satu tekanan tidak terbaca
   berkali-kali.

## Konfigurasi (di awal sketch)

- `DURASI_HIJAU_MS` (5000) — lama lampu hijau.
- `DURASI_KUNING_MS` (2000) — lama lampu kuning.
- `DURASI_MERAH_MS` (5000) — lama lampu merah.
- `HIJAU_MINIMAL_MS` (2000) — hijau paling cepat dipotong tombol.
- `BUNYI_BUZZER_MS` / `JEDA_BUZZER_MS` (400 / 400) — pola bip buzzer.
- `PIN_LED_MERAH` / `PIN_LED_KUNING` / `PIN_LED_HIJAU` (25 / 26 / 27),
  `PIN_TOMBOL` (14), `PIN_BUZZER` (32) — ubah bila pin dipakai proyek lain.

## Angka compile (terverifikasi)

- Sketch: 292.101 byte (22% flash), RAM 23.224 byte (7%)
- Board: ESP32 DevKit, ESP32 core 4.0.0, arduino-cli 1.6.0
- Tanggal verifikasi: 27 November 2026
- Library eksternal: tidak ada (hanya Arduino core ESP32)

## Cara pakai

1. Rangkai sesuai skema di atas.
2. Buka `LampuLaluLintasMini/LampuLaluLintasMini.ino` di Arduino IDE
   atau compile dengan arduino-cli:
   `arduino-cli compile --fqbn esp32:esp32:esp32 LampuLaluLintasMini`
3. Upload ke ESP32, buka Serial Monitor 115200 untuk melihat log fase
   ("HIJAU - jalan", "KUNING - bersiap", "MERAH - berhenti").
4. Tekan tombol saat hijau untuk mempercepat giliran merah.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
