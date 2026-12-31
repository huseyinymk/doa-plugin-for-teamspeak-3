<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Rilis terbaru" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Alat yang tidak pernah diberikan TeamSpeak 3, dalam satu plugin open source: aksi untuk banyak orang sekaligus, perlindungan untuk channel Anda, alat ban dan channel, log chat, tema, dan banyak lagi. Dalam 29 bahasa.</p>
</div>

<div align="center">
  <p><b>🌐 Bahasa 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <b>Bahasa Indonesia</b> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Entri DOA Plugin di menu sebuah channel"> <img src="../images/settings.png" width="500" alt="Jendela pengaturan dengan tema Dark"></p>

---

<a id="get-started"></a>
## Cara memulai

**Persyaratan:** Windows (64-bit) dan client TeamSpeak 3 versi 3.6.

1. Unduh file `.ts3_plugin` terbaru dari [halaman rilis](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Klik dua kali file itu, klik **Install**, lalu jawab "ya" untuk kedua pertanyaan. TeamSpeak menanyakannya sebelum memasang plugin apa pun.
3. Jalankan TeamSpeak. Menu **DOA Plugin** ada di bilah menu, dan di menu yang muncul saat Anda mengeklik kanan sebuah channel atau seseorang.
4. Buka **DOA Plugin › Opsi Umum** untuk mengaturnya. Bahasa, tema, dan semua hal lainnya ada di sana.

> Apa yang bisa Anda lakukan di sebuah server tetap bergantung pada izin Anda di sana. Plugin ini tidak bisa meng-kick, mem-ban, atau memindahkan siapa pun, atau membaca apa pun, jika Anda tidak punya izin untuk itu.

---

<a id="features"></a>
## Fitur (klik)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Aksi Massal</b></summary>

**Semua orang di server**

- **Poke Semua Client**
- **Kirim Pesan ke Semua Client** — Teks panjang dipecah menjadi beberapa pesan
- **Kirim Pesan Offline ke Semua Client** — Mereka tetap bisa membacanya meskipun saat itu sudah keluar
- **Kirim Pesan ke Semua Channel** — Mengunjungi setiap channel, menulis pesan Anda di sana, lalu membawa Anda kembali
- **Pindahkan Semua Client ke Channel Saya**
- **Pindahkan Grup Server ke Channel Saya** — Atau semua orang yang tidak ada di grup itu
- **Kick Semua Client dari Channelnya**
- **Kick Semua Client dari Server**
- **Ban Semua Client dari Server**
- **Hapus Semua Channel** — Hanya setelah Anda mengetik `DELETE`

**Satu channel (klik kanan channelnya)**

- **Kirim Pesan ke Semua Client di Channel**
- **Poke Semua Client di Channel**
- **Pindahkan Client ke Channel Saya**
- **Pindahkan Client di Channel Saya ke Sini**
- **Pindahkan Semua Client di Server ke Sini**
- **Pindahkan Client Terpilih ke Sini** — Pilih dulu beberapa orang di pohon server dengan Ctrl atau Shift, atau seret mereka bersama-sama. Mereka langsung dipindahkan, tanpa daftar untuk diperiksa
- **Beri Talk Power ke Client di Channel**
- **Kick Client dari Channel**
- **Ban Client dari Channel** — Memberi mereka grup channel untuk orang yang di-ban dan mengeluarkan mereka dari channel
- **Kick Client dari Server**
- **Ban Client dari Server**

**Anda tetap memegang kendali**

- **Anda tahu siapa yang terkena** — Setiap aksi terhadap orang lebih dulu menampilkan daftar mereka, per channel dan dengan pencarian. Hapus centang siapa pun yang ingin Anda kecualikan. Anda sendiri tidak pernah ada di daftar
- **Daftar Tepercaya** — Orang dan grup di dalamnya tidak ikut terkena aksi massal apa pun, kecuali Anda mencentangnya
- **Batalkan Ban Massal Terakhir**
- **Batalkan Hapus Semua Channel**
- **Batalkan Aksi yang Berjalan**
- **Perlindungan Flood** — Mengirim perintah satu per satu, untuk server yang tidak mengizinkan Anda mengirim banyak sekaligus

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Perlindungan</b></summary>

- **Anti Pindah** — Membawa Anda kembali saat seseorang memindahkan Anda atau meng-kick Anda dari channel. Anda menentukan siapa yang boleh memindahkan Anda, dan ke channel mana
- **Jauhkan Orang** — Menjauhkan orang lain dari channel tempat Anda berada: mengirim mereka kembali, meng-kick mereka, membisukan mereka untuk Anda, atau hanya memperingatkan mereka
- **Anti Masuk Channel** — Sama, tetapi untuk channel mana pun yang Anda pilih, masing-masing dengan aturannya sendiri. Siapa pun yang terus kembali bisa di-kick dari server
- **Pemblokir Spam** — Menyembunyikan poke dan pesan yang kosong, terlalu panjang, berulang, terlalu sering, atau berisi kata yang Anda blokir
- **Tampilkan Pesan yang Diblokir** — 50 pesan terakhir yang disembunyikan tetap bisa dibaca, yang lebih lama ada di Log Chat
- **Peringatan Rekaman** — Memberi tahu Anda saat seseorang mulai merekam, dan bisa membisukan mikrofon Anda sampai ia berhenti

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notifikasi</b></summary>

- **Notifikasi Channel** — Sebaris chat, suara, atau notifikasi Windows saat seseorang masuk ke channel yang Anda pilih atau keluar darinya. Bisa juga mengirim pesan kepada orang yang masuk
- **Notifikasi Teman** — Sama, tetapi saat seorang teman masuk ke salah satu server Anda atau keluar darinya
- **Teman** — Teman-teman Anda beserta label dan waktu terakhir Anda melihat mereka

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Channel</b></summary>

- **Buat Ulang Channel Terhapus** — Setiap channel dicadangkan di latar belakang. Channel yang terhapus bisa dikembalikan beserta pengaturan, deskripsi, izin, dan sub-channelnya
- **Cadangkan Channel Ini Sekarang**
- **Masuk Saat Ada Tempat** — Masuk ke channel yang penuh begitu ada tempat
- **Kembali ke Channel Terakhir**
- **Salin Nama Channel**
- **Salin Deskripsi Channel** — Beserta kode pemformatannya

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Orang</b></summary>

- **Cari Client** — Mencari seseorang di semua server yang terhubung, juga berdasarkan nama yang pernah dipakainya. Klik dua kali untuk pergi ke channelnya
- **Riwayat Nama Panggilan** — Setiap nama yang pernah Anda lihat dipakai seseorang, beserta tanggal dan servernya
- **Catatan Client** — Catatan dan tag Anda sendiri tentang seseorang. Hanya Anda yang melihatnya
- **Ikuti / Berhenti Mengikuti** — Ikut pindah bersama seseorang dari channel ke channel
- **Kirim Pesan Offline**
- **Kirim Pesan Offline menurut UID** — Untuk orang yang tidak ada di server
- **Tambah/Hapus Grup Server menurut ID**
- **Salin ID Unik**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Pengelola Daftar Ban</b></summary>

- **Cari dan urutkan** — Berdasarkan alamat IP, nama, ID unik, ID myTeamSpeak, alasan, atau siapa yang mem-ban
- **Tambah, ubah, dan hapus ban** — Beberapa atau semuanya bisa dihapus sekaligus
- **Ban dari Riwayat** — Mem-ban orang yang sudah keluar dari server
- **Ekspor dan impor** — Membawa daftar ban ke server lain atau menyimpan salinannya

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Log Chat</b></summary>

- **Menyimpan pesan Anda** — Pesan server, pesan channel, pesan pribadi, dan poke, dalam database di komputer Anda. Anda menentukan servernya, berapa banyak pesan, dan berapa lama
- **Pencarian teks lengkap** — Juga berdasarkan orang, server, jenis, dan tanggal. Berfungsi tanpa koneksi
- **Percakapan** — Semua pesan pribadi dengan satu orang, secara berurutan
- **Ekspor Teks**, **Ekspor HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Away dan Balasan Otomatis</b></summary>

- **Away otomatis** — Setelah beberapa menit tanpa keyboard dan mouse, atau saat Windows dikunci. Bisa membisukan Anda dan memindahkan Anda ke channel AFK, lalu mengembalikan semuanya seperti semula saat Anda kembali
- **Setel Away / Kembali** — Secara manual, dari menu atau dengan hotkey
- **Balasan Otomatis** — Membalas pesan pribadi dan poke dengan teks Anda, hanya saat Anda away atau selalu

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Alat</b></summary>

- **Riwayat Koneksi** — Setiap server yang pernah Anda masuki, beserta alamatnya, nama panggilan Anda, dan tanggalnya. Klik dua kali untuk terhubung lagi
- **Info Tambahan** — Baris tambahan di panel info TeamSpeak tentang server, channel, atau seseorang. Anda yang memilih baris mana saja
- **Log Peristiwa** — Semua yang dilaporkan TeamSpeak ke plugin, secara langsung, dengan filter
- **Konsol Query** — Mengirim perintah ServerQuery ke server tempat Anda berada
- **Kick Koneksi Lama** — Saat Anda terhubung, mengeluarkan koneksi lama Anda sendiri (yang kehabisan waktu atau dari komputer lain) dan mengembalikan nama panggilan Anda

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Tema</b></summary>

- **Dark**, **Black** — Bawaan. Mengubah seluruh jendela TeamSpeak
- **Buatan Anda sendiri** — Duplikasikan sebuah tema dan ubah 25 warnanya. Setiap perubahan langsung terlihat
- **Normal** — Tampilan asli TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Umum</b></summary>

- **Bahasa** — 29 bahasa. Mengikuti bahasa Windows sampai Anda memilih yang lain
- **Hotkey** — Untuk aksi yang paling sering Anda pakai, di TeamSpeak pada **Tools › Options › Hotkeys**
- **Perintah chat** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Cadangkan Pengaturan**, **Pulihkan Pengaturan**
- **Cari versi baru sekali sehari**

</details>

---

<a id="faq"></a>
## FAQ

**Sebuah aksi tidak berfungsi.**
Kemungkinan besar Anda tidak punya izin untuk itu di server tersebut. Chat menampilkan jawaban dari server.

**Ada entri menu yang bertuliskan "tidak tersedia".**
Bagian itu mengalami kesalahan dan mematikan dirinya sendiri agar TeamSpeak tetap berjalan. Mulai ulang TeamSpeak untuk memakainya lagi, dan mohon [laporkan masalahnya](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Bagaimana cara mengubah bahasa?**
Di **DOA Plugin › Opsi Umum › Bahasa**. Tidak perlu memulai ulang. Hanya nama-nama di daftar hotkey TeamSpeak yang berubah setelah TeamSpeak dimulai ulang.

**Ada teks yang terasa janggal dalam bahasa saya.**
Mohon [laporkan](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Teksnya ada di [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), satu file per bahasa.

**Apakah channel yang dibuat ulang mendapatkan kembali kata sandinya?**
Tidak. TeamSpeak tidak memberikan kata sandi channel ke plugin, jadi Anda akan diminta memasukkan yang baru.

**Apakah plugin ini mengirim data saya ke suatu tempat?**
Tidak. Pengaturan, log chat, orang-orang yang pernah Anda lihat, dan cadangan channel adalah file di komputer Anda, di `%APPDATA%\TS3Client\doa-plugin`. Untuk informasi terperinci, lihat [PRIVACY.md](../../PRIVACY.md).

**Apakah plugin ini memberi tahu saya tentang versi baru?**
Ya. Plugin ini menunjukkan apa yang baru dan, jika Anda mau, memasang sendiri versi barunya. Anda bisa mematikannya di **DOA Plugin › Opsi Umum › Versi baru**.

**Bagaimana cara menghapus plugin ini?**
Di TeamSpeak pada **Tools › Options › Addons**. Data Anda tetap ada di folder yang disebutkan di atas sampai Anda menghapusnya.

---

## Membangun dari kode sumber

Anda memerlukan Visual Studio 2022 atau Build Tools-nya (dengan C++ dan CMake), PowerShell 7, client TeamSpeak 3 yang sudah terinstal, dan Qt 5.15.2, versi yang dipakai TeamSpeak. [aqtinstall](https://github.com/miurahr/aqtinstall) mengunduh Qt ke folder yang tepat:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Perintah build pertama menjalankan pengujian, yang kedua menaruh paket penginstal di `build\packages`.

| Folder | Isi |
|---|---|
| `plugins/doa_plugin` | Plugin beserta pengujian unitnya |
| `plugins/doa_testkit` | Mengendalikan client TeamSpeak sungguhan untuk pengujian end-to-end; hanya untuk pengembangan |
| `plugins/hello_world` | Plugin terkecil, templat untuk plugin baru |
| `scripts` | Build, instalasi, pengujian, terjemahan |
| `third_party` | SDK plugin TeamSpeak, dan tempat untuk Qt |

---

## Lisensi

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Perangkat lunak bebas dengan lisensi [GPL-3.0-only](../../LICENSE), tanpa jaminan apa pun. Lisensi pustaka yang dipakai: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Informasi hukum

### 1. Bukan produk TeamSpeak

DOA Plugin for TeamSpeak 3 tidak dibuat, disahkan, atau didukung oleh TeamSpeak Systems GmbH. TeamSpeak adalah merek dagang TeamSpeak Systems GmbH. [Merek dagang](../../TRADEMARKS.md)

### 2. Tanpa file program TeamSpeak

Repositori ini tidak berisi client atau server TeamSpeak. Repositori ini berisi SDK plugin publik TeamSpeak, yang merupakan milik TeamSpeak dan tidak tercakup dalam lisensi DOA Plugin.

### 3. Tidak menerobos batasan

Plugin ini tidak menerobos izin, ban, kata sandi, atau batas lisensi sebuah server.

### 4. Tanggung jawab Anda

Ikuti aturan server tempat Anda berada. Aksi terhadap banyak orang, seperti kick, ban, dan penghapusan channel, berdampak pada orang sungguhan. Program ini hadir tanpa jaminan apa pun, dan Anda menggunakannya dengan risiko sendiri. [Penafian](../../DISCLAIMER.md)

### 5. Privasi

Untuk informasi terperinci, lihat [PRIVACY.md](../../PRIVACY.md).
