<div align="center">

# ![blooqt](../blooqt.svg)

**Buat antarmuka Qt Quick dengan Blood tanpa menulis QML.**

[Coba koleksi aplikasi](#showcase) · [Buat aplikasi](#first-app) · [Verifikasi lokal](#checks) · [Lisensi](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[**Bahasa&nbsp;Indonesia**](README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

Gunakan [Blood](https://blood-lang.org/) untuk membuat antarmuka yang mendukung layar sentuh, papan ketik, dan tetikus. Qt Quick menangani proses rendering. Di Blood, Anda menentukan status, tampilan, tata letak, masukan, dan transisi. Program induk yang ditulis dalam C++17 meneruskan perintah penggambaran ke scene graph Qt.

**Pratinjau pengembang Fase 11** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Untuk Ubuntu 24.04 x86-64 dan macOS, lihat [panduan kompilasi dengan CMake](../phase11.md). Peluncur dan galeri di bawah ini khusus untuk macOS.

[Jelajahi 20 aplikasi](../../showcase/README.md) · [Tonton video panduan](../../showcase/media/tour.mp4) · [Baca panduan kerangka kerja](../../GUIDE.md) · [Lihat hasil uji kinerja](../../bench/README.md) · [Peta jalan (bahasa Inggris)](../../ROADMAP.md) · [Bahasa](../languages.md)

[![Antarmuka 20 aplikasi, termasuk pengatur suhu kabin, osiloskop, editor piksel, panel kendali lampu, dan mesin tiket mandiri](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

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

<a name="first-app"></a>

## Buat aplikasi pertama Anda

Mulailah di direktori utama repositori. Kerangka kerja dan koleksi aplikasi menggunakan ruang kerja Blood yang terpisah, masing-masing dengan cache build sendiri. Ruang kerja di direktori utama kini menggunakan versi Fase 11. Data pengukuran Cabin yang disertakan membandingkan kinerja pada Fase 7 dan 8. Koleksi aplikasi juga mendukung grafis vektor, pemrosesan gestur, dan penyimpanan data sesi.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Edit [kode penghitung](../../examples/counter/app.blood) lalu simpan untuk mencoba fitur hot reload. Lihat [Cabin](../../cabin/app.blood) untuk contoh kenop yang bergerak selaras, penggunaan ulang tata letak, dan transisi. Untuk contoh bentuk gelombang interaktif, lihat [Signal Studio](../../examples/gallery/app.blood).

Jalankan contoh mandiri [Preferences](../../examples/preferences/app.blood) dengan `./build.sh preferences --dev`. Gulir daftar profil atau cari **Studio**. Pilih profil tersebut, klik penggeser volume, lalu atur volume dengan tombol panah. Klik kanan penggeser dan pilih **Restore defaults**. Gunakan Tab dan Shift+Tab untuk berpindah antarkontrol.

Pengujian tanpa tampilan di layar memeriksa nama, nilai, dan tindakan setiap kontrol melalui antarmuka aksesibilitas Qt. Pengujian dengan pembaca layar bawaan sistem seperti VoiceOver masih perlu dilakukan.

<a name="checks"></a>

## Verifikasi secara lokal

Dari direktori utama repositori, jalankan pengujian native Blood dan pemeriksaan Qt untuk Cabin dan Preferences tanpa membuka jendela. Kemudian, buat ulang laporan dari sampel yang disertakan.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

[Perbandingan Fase 7 dan Fase 8](../benchmark/pooled.md) mencakup 39.168 frame animasi per build dari dua sesi pengujian pada Apple M1. Bagian [metode dan keterbatasan](../../bench/README.md) membahas latensi GPU pada ujung atas distribusi, perbandingan piksel, dan variasi hasil antarpercobaan. Untuk menguji semua alur kerja dalam koleksi aplikasi, selesaikan penyiapan koleksi terlebih dahulu, lalu jalankan `./tests/rehearse.sh` dari direktori `showcase/`. Pengujian ini memerlukan akses ke Metal.

<a name="licensing"></a>

## Lisensi

Kode dan dokumentasi asli blooqt tersedia di bawah [Lisensi MIT](../../LICENSE). Blood, Qt, dan komponen pihak ketiga lainnya tetap menggunakan lisensi masing-masing. Lihat [pemberitahuan pihak ketiga](../../notices/).

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
