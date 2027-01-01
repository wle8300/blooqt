# blooqt

[Bahasa](../languages.md) · [English](../../README.md) · [Peta jalan (bahasa Inggris)](../../ROADMAP.md)

Buat antarmuka layar sentuh dengan [Blood](https://blood-lang.org/) dan gunakan Qt Quick untuk merendernya. Di Blood, Anda menentukan status, tampilan, tata letak, masukan, dan transisi. Program induk yang ditulis dalam C++17 meneruskan perintah penggambaran ke scene graph Qt. Anda tidak perlu menulis QML.

**Pratinjau pengembang Fase 8** · Apple silicon · macOS 15+ · Blood 0.0.28 · Qt 6.10.2

[Jelajahi 20 aplikasi](../../showcase/README.md) · [Tonton video panduan](../../showcase/media/tour.mp4) · [Baca panduan kerangka kerja](../../GUIDE.md) · [Lihat hasil uji kinerja](../../bench/README.md)

[![Antarmuka 20 aplikasi, termasuk pengatur suhu kabin, osiloskop, editor piksel, panel kendali lampu, dan mesin tiket mandiri](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

## Coba koleksi aplikasi

Instal alat baris perintah Apple terlebih dahulu. Skrip penyiapan mengunduh rangkaian alat pengembangan Blood dan Qt ke cache lokal, lalu memverifikasinya. Saat Anda pertama kali menjalankan aplikasi yang dipilih, peluncur akan mengompilasinya.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Pilih aplikasi, lalu ketuk **Present**. Usap ke bawah dari tepi atas layar untuk menampilkan kontrol, atau tekan Escape untuk kembali ke pustaka aplikasi. Untuk langsung membuka Room lighting, jalankan `./Run.command --present 12`.

Semua aplikasi menggunakan data lokal. Misalnya, Anda bisa mengatur pencahayaan dapur melalui denah rumah, menyesuaikan pesanan di kafe, atau memesan kursi di bioskop. Koleksi aplikasi ini menyimulasikan cara kerja perangkat keras dan proses transaksi. Sejauh ini, pengujian dilakukan di macOS pada Mac dengan Apple silicon.

## Buat aplikasi pertama Anda

Mulailah di direktori utama repositori. Kerangka kerja dan koleksi aplikasi menggunakan ruang kerja Blood yang terpisah, masing-masing dengan cache build sendiri. Direktori utama memuat versi yang digunakan untuk mengukur kinerja Cabin. Koleksi aplikasi juga mendukung grafis vektor, pemrosesan gestur, dan penyimpanan data sesi.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Edit [kode penghitung](../../examples/counter/app.blood) lalu simpan untuk mencoba fitur hot reload. Lihat [Cabin](../../cabin/app.blood) untuk contoh kenop yang bergerak selaras, penggunaan ulang tata letak, dan transisi. Untuk contoh bentuk gelombang interaktif, lihat [Signal Studio](../../examples/gallery/app.blood).

## Verifikasi secara lokal

Dari direktori utama repositori, jalankan pengujian native Blood dan pemeriksaan Qt untuk Cabin tanpa membuka jendela. Kemudian, buat ulang laporan dari sampel yang disertakan.

```sh
./build.sh cabin --test
./bench/pooled.sh
```

[Perbandingan Fase 7 dan Fase 8](../benchmark/pooled.md) mencakup 39.168 frame animasi per build dari dua sesi pengujian pada Apple M1. Bagian [metode dan keterbatasan](../../bench/README.md) membahas latensi GPU pada ujung atas distribusi, perbandingan piksel, dan variasi hasil antarpercobaan. Untuk menguji semua alur kerja dalam koleksi aplikasi, selesaikan penyiapan koleksi terlebih dahulu, lalu jalankan `./tests/rehearse.sh` dari direktori `showcase/`. Pengujian ini memerlukan akses ke Metal.

## Lisensi

Kode dan dokumentasi asli blooqt tersedia di bawah [Lisensi MIT](../../LICENSE). Blood, Qt, dan komponen pihak ketiga lainnya tetap menggunakan lisensi masing-masing. Lihat [pemberitahuan pihak ketiga](../../notices/).

<!-- README.md sha256 0f6c43259f6be8e9ee4af218c0f4a22b5b16837a13dbc5a2c9d94381c83d2856 -->
