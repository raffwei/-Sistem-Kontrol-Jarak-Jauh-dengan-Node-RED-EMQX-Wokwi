# Sistem Kontrol Jarak Jauh dengan Node-RED, EMQX, dan Wokwi

Proyek IoT untuk mengontrol perangkat dari jarak jauh menggunakan protokol **MQTT**. Perangkat disimulasikan di **Wokwi** (ESP32), pesan dikirim melalui broker **EMQX**, dan antarmuka kontrol (dashboard) dibuat dengan **Node-RED**.

> Proyek ini merupakan bagian dari **Challenge IoT Tugas 10**. Laporan lengkap tersedia pada file `Laporan Challenge IoT Tugas 10.pdf`.

---

Ini adalah link untuk menonton video level 1-3 : https://drive.google.com/drive/folders/1OvS3_j-i4KLBAps1jGwCccT7TfOz6aWG?usp=drive_link

## Daftar Isi

- [Gambaran Umum](#gambaran-umum)
- [Arsitektur Sistem](#arsitektur-sistem)
- [Teknologi yang Digunakan](#teknologi-yang-digunakan)
- [Struktur Repository](#struktur-repository)
- [Prasyarat](#prasyarat)
- [Cara Menjalankan](#cara-menjalankan)
- [Konfigurasi MQTT](#konfigurasi-mqtt)
- [Hasil dan Dokumentasi](#hasil-dan-dokumentasi)
- [Pemecahan Masalah](#pemecahan-masalah)
- [Penulis](#penulis)

---

## Gambaran Umum

Sistem ini memungkinkan pengguna mengirim perintah (misalnya menyalakan atau mematikan LED/relay) dari dashboard Node-RED ke mikrokontroler ESP32 secara *real-time* melalui internet. Status perangkat juga dapat dikirim balik dan ditampilkan pada dashboard.

Alur kerja singkat:

1. Pengguna menekan tombol/switch pada dashboard Node-RED.
2. Node-RED mem-*publish* pesan ke broker EMQX melalui topik MQTT.
3. ESP32 di Wokwi yang *subscribe* ke topik tersebut menerima pesan dan menjalankan perintah.
4. ESP32 mengirim status balik ke broker, lalu Node-RED menampilkannya di dashboard.

## Arsitektur Sistem

```
┌──────────────┐   publish    ┌─────────────┐   subscribe   ┌──────────────────┐
│   Node-RED   │ ───────────▶ │    EMQX     │ ────────────▶ │  ESP32 (Wokwi)   │
│  (Dashboard) │              │ (MQTT Broker)│               │  LED / Aktuator  │
│              │ ◀─────────── │             │ ◀──────────── │  (+ Sensor)      │
└──────────────┘  subscribe   └─────────────┘    publish    └──────────────────┘
```

## Teknologi yang Digunakan

| Komponen | Fungsi |
|----------|--------|
| [Node-RED](https://nodered.org/) | Pembuat alur (flow) dan dashboard kontrol |
| [EMQX](https://www.emqx.io/) | Broker MQTT |
| [Wokwi](https://wokwi.com/) | Simulator ESP32 secara online |
| MQTT | Protokol komunikasi antar perangkat |
| Arduino C++ | Bahasa pemrograman firmware ESP32 |

## Struktur Repository

```
.
├── iot/                                  # Kode proyek (firmware Wokwi / flow Node-RED)
├── Laporan Challenge IoT Tugas 10.pdf    # Laporan lengkap proyek
└── README.md                             # Dokumentasi proyek
```

## Prasyarat

- Akun [Wokwi](https://wokwi.com/) (gratis)
- [Node.js](https://nodejs.org/) (disarankan versi LTS) dan [Node-RED](https://nodered.org/docs/getting-started/) terpasang
- Modul dashboard Node-RED: `node-red-dashboard`
- Akses ke broker EMQX (broker publik `broker.emqx.io` atau EMQX Cloud/lokal)
- Koneksi internet

## Cara Menjalankan

### 1. Clone repository

```bash
git clone https://github.com/raffwei/-Sistem-Kontrol-Jarak-Jauh-dengan-Node-RED-EMQX-Wokwi.git
cd -Sistem-Kontrol-Jarak-Jauh-dengan-Node-RED-EMQX-Wokwi
```

### 2. Siapkan Node-RED

```bash
npm install -g --unsafe-perm node-red
node-red
```

1. Buka `http://localhost:1880` di browser.
2. Pasang paket dashboard: **Menu → Manage palette → Install → `node-red-dashboard`**.
3. Impor flow: **Menu → Import**, lalu pilih file flow (`.json`) dari folder `iot/`.
4. Sesuaikan konfigurasi node MQTT (alamat broker, port, dan topik), lalu klik **Deploy**.
5. Buka dashboard di `http://localhost:1880/ui`.

### 3. Jalankan simulasi di Wokwi

1. Buat proyek ESP32 baru di [wokwi.com](https://wokwi.com/).
2. Salin kode dan `diagram.json` dari folder `iot/` ke proyek Wokwi.
3. Pastikan alamat broker dan topik MQTT sama dengan yang ada di Node-RED.
4. Klik tombol **Start Simulation**.

### 4. Uji sistem

Tekan tombol/switch pada dashboard Node-RED dan amati perangkat pada simulasi Wokwi merespons perintah tersebut.

## Konfigurasi MQTT

Sesuaikan dengan konfigurasi yang Anda gunakan di kode:

| Parameter | Contoh Nilai |
|-----------|--------------|
| Broker | `broker.emqx.io` |
| Port (TCP) | `1883` |
| Topik perintah | `iot/kontrol/perintah` |
| Topik status | `iot/kontrol/status` |
| Client ID | Gunakan nilai unik agar tidak bentrok |

> **Catatan keamanan:** broker publik dapat diakses siapa saja. Gunakan topik yang unik, dan jangan menaruh username/password atau data sensitif langsung di dalam repository.

## Hasil dan Dokumentasi

Tangkapan layar dan penjelasan lengkap hasil pengujian dapat dilihat pada file [`Laporan Challenge IoT Tugas 10.pdf`](./Laporan%20Challenge%20IoT%20Tugas%2010.pdf).

<!-- Opsional: tambahkan screenshot
![Dashboard Node-RED](iot/screenshot-dashboard.png)
![Simulasi Wokwi](iot/screenshot-wokwi.png)
-->

## Pemecahan Masalah

- **ESP32 tidak terhubung ke broker:** periksa alamat broker, port, dan koneksi internet. Pastikan Wokwi menggunakan WiFi `Wokwi-GUEST`.
- **Pesan tidak diterima:** pastikan topik di Node-RED dan di kode ESP32 sama persis (huruf besar/kecil berpengaruh).
- **Dashboard tidak muncul:** pastikan `node-red-dashboard` sudah terpasang dan flow sudah di-*deploy*.
- **Client ID bentrok:** gunakan Client ID yang berbeda pada tiap klien MQTT.

## Penulis

**raffwei** — [github.com/raffwei](https://github.com/raffwei)

---

Dibuat untuk keperluan pembelajaran **Internet of Things (IoT)**.
