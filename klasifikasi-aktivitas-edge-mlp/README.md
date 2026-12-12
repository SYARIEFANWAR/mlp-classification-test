# Klasifikasi Aktivitas Diam, Jalan, dan Lari dengan MLP di ESP32

Klasifikasi aktivitas manusia **secara real-time di perangkat (edge)** memakai sensor akselerometer MPU6050 dan model **Multi-Layer Perceptron (MLP)** yang berjalan langsung di **ESP32**. Hasil prediksi ditampilkan di layar OLED dan dikirim ke IoT Platform RESLAB FILKOM UB lewat MQTT TLS.

Proyek ini dikerjakan untuk tugas besar mata kuliah *Edge Intelligence and Computing*, Program Studi Teknik Komputer, Universitas Brawijaya.

**Penulis:** Syarief Choirul Anwar

---

## Gambaran Singkat

Pada pendekatan konvensional, data sensor dikirim terus-menerus ke cloud untuk diolah. Cara itu boros bandwidth dan bergantung pada koneksi internet. Di proyek ini, ekstraksi fitur dan inferensi dilakukan **langsung di mikrokontroler**, sehingga yang dikirim ke cloud hanya label hasil prediksi (`DIAM`, `JALAN`, atau `LARI`).

| Item | Detail |
|---|---|
| Mikrokontroler | ESP32 (Bluino Electronics ESP32 IoT Starter Shield) |
| Sensor | MPU6050 (akselerometer 3 sumbu, rentang ±8g, 50 Hz) |
| Tampilan | OLED SSD1306 128×64 |
| Kelas | `diam`, `jalan`, `lari` |
| Model | MLP 20-16-8-3 (ReLU, Adam), 499 parameter, ±1,95 KB (float32) |
| Konektivitas | Wi-Fi + MQTT TLS (port 8883) |

## Cara Kerja

```
MPU6050 (50 Hz)
   │  ax, ay, az  + magnitudo
   ▼
Sliding window 128 sampel (2,56 s), geser 64 sampel (1,28 s)
   ▼
Ekstraksi 20 fitur  (mean, std, min, max, rms  ×  ax, ay, az, mag)
   ▼
Normalisasi z-score  →  MLP 20-16-8-3  →  argmax
   ▼
OLED  +  Serial Monitor  +  MQTT (tiap 10,5 detik)
```

- **Inferensi** berjalan tiap 1,28 detik, layar OLED ikut diperbarui.
- **Telemetri MQTT** dikirim tiap 10,5 detik untuk mengikuti rate limit platform (1 pesan per 10 detik).

## Dataset

Dataset primer direkam sendiri di koridor Gedung A FILKOM UB dengan sensor dipasang di pergelangan tangan.

- **54.000 baris**, tanpa nilai hilang dan tanpa duplikat
- **3 subjek** (S01, S02, S03), masing-masing 2 sesi
- Seimbang: **18.000 baris per kelas**
- Kolom: `timestamp_ms, subjek, sesi, posisi, ax, ay, az, label`
- 3 detik pertama tiap rekaman dibuang untuk menghindari gerakan transisi

Protokol per sesi: diam duduk 30 detik, diam berdiri 30 detik, jalan 60 detik, lari (jogging) 60 detik.

Setelah sliding window, terbentuk **810 window** (90 per kelas per subjek).

## Hasil

Evaluasi memakai **Leave-One-Subject-Out (LOSO)**: model dilatih dari dua subjek lalu diuji pada subjek ketiga, sehingga mengukur kemampuan generalisasi ke orang baru.

| Model | Parameter | Akurasi LOSO | F1 makro LOSO |
|---|---:|---:|---:|
| Regresi logistik | 63 | 0,981 | 0,981 |
| **MLP 20-16-8-3 (dipakai)** | **499** | **0,980** | **0,980** |
| MLP 20-64-64-3 | 5.699 | 0,975 | 0,975 |

MLP kecil 20-16-8-3 dipilih karena akurasinya setara model yang jauh lebih besar, tetapi hanya butuh **472 operasi MAC** dan sekitar **1,95 KB** memori, jadi ringan untuk ESP32.

## Struktur Repositori

```
.
├── data/
│   └── dataset_aktivitas.csv            # dataset 54.000 baris
├── notebook/
│   └── klasifikasi_aktivitas_mlp.ipynb  # EDA, fitur, LOSO, training, ekspor model.h
├── firmware/
│   ├── akuisisi_data/
│   │   └── akuisisi_data.ino            # ESP32: kirim ax, ay, az ke serial (perekaman data)
│   └── klasifikasi_aktivitas/
│       ├── klasifikasi_aktivitas.ino    # ESP32: inferensi real-time + OLED + MQTT
│       └── model.h                      # bobot MLP hasil training (MEAN, STD, W1..b3)
├── tools/
│   └── akuisisi_data.py                 # script laptop: rekam serial ke CSV
├── requirements.txt
└── README.md
```

## Cara Menjalankan

### 1. Training model (opsional, `model.h` sudah tersedia)

```bash
pip install -r requirements.txt
cd notebook
jupyter notebook klasifikasi_aktivitas_mlp.ipynb
```

Menjalankan seluruh sel akan melakukan evaluasi LOSO, melatih model final, dan menulis ulang `firmware/klasifikasi_aktivitas/model.h`.

### 2. Merekam dataset sendiri (opsional)

1. Upload `firmware/akuisisi_data/akuisisi_data.ino` ke ESP32.
2. Ubah `PORT` di `tools/akuisisi_data.py` sesuai port ESP32 (contoh `COM12`).
3. Jalankan `python tools/akuisisi_data.py`, lalu isi subjek, sesi, label, dan durasi sesuai instruksi di terminal.

### 3. Menjalankan inferensi di ESP32

1. Buka `firmware/klasifikasi_aktivitas/klasifikasi_aktivitas.ino` di Arduino IDE (pastikan `model.h` berada satu folder).
2. Pasang library: `PubSubClient`, `ArduinoJson` (v7), `Adafruit GFX`, `Adafruit SSD1306`.
3. Isi konfigurasi di bagian atas file:
   ```cpp
   const char* WIFI_SSID     = "NAMA_WIFI_KAMU";
   const char* WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";
   const char* ACCESS_TOKEN  = "ISI_ACCESS_TOKEN_DEVICE_RESLAB";
   ```
4. Pilih board ESP32, upload, lalu buka Serial Monitor di 115200 baud.

> **Jangan commit kredensial asli** (Wi-Fi dan access token) ke repositori publik.

### Wiring

| Komponen | Koneksi |
|---|---|
| MPU6050 (I2C `0x68`) | SDA → GPIO 21, SCL → GPIO 22, 3V3, GND |
| OLED SSD1306 (I2C `0x3C`) | SDA → GPIO 21, SCL → GPIO 22, 3V3, GND |

Keduanya berbagi satu bus I2C tanpa konflik alamat.

## Topik MQTT

| Pesan | Topik | Arah | Isi |
|---|---|---|---|
| Telemetri | `iot/<ACCESS_TOKEN>/telemetry` | publish | `{"aktivitas": "DIAM" \| "JALAN" \| "LARI"}` |
| Firmware | `iot/<ACCESS_TOKEN>/firmware` | publish | judul, versi, board, MAC |
| Status | `iot/<ACCESS_TOKEN>/status` | publish | `online` (retain), Last Will `offline` |
| Error | `iot/<ACCESS_TOKEN>/errors` | subscribe | pesan error dari platform |

## Teknologi

ESP32 · Arduino · MPU6050 · SSD1306 · MQTT (TLS) · Python · NumPy · pandas · scikit-learn · Jupyter

## Batasan

- Hanya 3 kelas aktivitas dengan sensor di posisi pergelangan tangan.
- Hanya akselerometer (tanpa giroskop), rentang ±8g, 50 Hz.
- Dataset berasal dari 3 subjek, jadi performa pada orang dengan pola gerak sangat berbeda belum teruji.

## Penulis

**Syarief Choirul Anwar**
Program Studi Teknik Komputer, Fakultas Ilmu Komputer, Universitas Brawijaya
