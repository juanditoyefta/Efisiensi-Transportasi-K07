# 00 — README WAJIB DIBACA SEBELUM MULAI UAS

**Kelompok:** K07  
**Studi kasus:** Efisiensi Transportasi Publik

Dokumen ini adalah petunjuk kerja utama. Baca sampai selesai sebelum membuka Prompt 01. Jangan melompati urutan prompt.

## A. Hasil akhir yang wajib dikumpulkan

1. Program utama **C++17 berbasis console** yang dapat dikompilasi dan dijalankan di GitHub Codespaces.
2. Dataset sintetis tepat 30 record, seluruhnya fiktif.
3. Implementasi enam materi: Sorting manual, Searching manual, Pointer, Linked List manual, Stack LIFO manual, dan Call Stack.
4. Dokumentasi Markdown, laporan teknis, bukti pengujian, `PROGRESS.md`, dan `TEST_PARITY.md`.
5. Demo web statis di `web/` (dan salinan publikasi di `docs/` bila dipakai untuk GitHub Pages).
6. `WEB_DEMO_URL.txt` berisi URL GitHub Pages yang benar-benar sudah diuji tanpa login.
7. Tautan repository GitHub dan URL demo web untuk dosen.

**Penting:** demo web adalah antarmuka uji HTML/CSS/JavaScript. GitHub Pages tidak menjalankan binary C++17. C++17 tetap implementasi utama dan menjadi dasar penilaian algoritma.

## B. Ketentuan AI, online, dan biaya — tidak boleh dilanggar

- Gunakan **OpenCode dengan Big Pickle saja**. Tidak boleh memakai AI/provider/model lain, fallback, atau auto-switch.
- Semua pekerjaan dilakukan online di GitHub Codespaces selama kuota gratis tersedia.
- Tidak boleh membeli API, mengaktifkan billing, memasukkan kartu kredit, upgrade berbayar, atau memakai hosting/database/domain berbayar.
- Jika Big Pickle mencapai limit/rate limit/tidak tersedia/meminta pembayaran atau status gratis tidak jelas: **FULL STOP**. Jangan retry berulang dan jangan pindah model.
- Jika kuota Codespaces atau GitHub Pages gratis habis/menimbulkan risiko biaya: **FULL STOP**. Simpan progres dan laporkan kendala.
- Jangan menaruh token, password, API key, secret, atau kredensial di source code, file konfigurasi, README, commit, atau repository.

## C. Persiapan workspace online

1. Masuk ke akun GitHub sendiri melalui browser.
2. Buka repository tugas yang disediakan dosen atau repository kelompok yang telah dibuat.
3. Buka **Code → Codespaces → Create codespace** (atau buka Codespace yang sudah tersedia).
4. Pastikan terminal berada di folder repository kelompok ini.
5. Jalankan `opencode` di terminal.
6. Pilih **Big Pickle** sebagai satu-satunya model. Jika tidak tersedia, berhenti dan laporkan; jangan memilih model pengganti.
7. Minta OpenCode membaca file `00_README.md` ini terlebih dahulu. Setelah itu jalankan Prompt 01 sampai Prompt 12 satu per satu sesuai urutan. Jangan menyalin semua prompt sekaligus.

## D. Autentikasi GitHub dan izin publikasi — WAJIB DIPAHAMI

Agar file dari Codespaces dapat dikirim ke repository, Codespaces harus terhubung ke akun GitHub yang benar dan autentikasinya harus berfungsi.

1. Codespaces biasanya memakai sesi akun GitHub yang digunakan saat membuat Codespace. Periksa status dengan `gh auth status` jika GitHub CLI tersedia. Periksa remote dengan `git remote -v`.
2. Jika autentikasi gagal, ikuti alur login resmi GitHub yang muncul di browser/terminal. **Jangan pernah menempelkan token, password, atau secret ke prompt AI, source code, atau chat.** Jangan membuat token baru hanya untuk mengakali kegagalan. Jika diminta scope/izin yang tidak dipahami, berhenti dan minta bantuan dosen.
3. Sebelum OpenCode melakukan `git push` atau memublikasikan situs, mahasiswa harus memberikan persetujuan eksplisit bahwa repository kelompok boleh dibuat/diakses publik dan hasilnya boleh dipublikasikan melalui GitHub Pages.
4. Publikasi publik berarti source code dan isi repository dapat dilihat siapa pun. Periksa dan hapus data pribadi, identitas asli, kredensial, serta informasi sensitif. Dataset UAS harus sintetis.
5. **Jangan mengubah repository menjadi public tanpa persetujuan eksplisit seluruh anggota kelompok sesuai arahan dosen.** Jika belum mendapat izin, jangan push ke repository publik dan jangan mengaktifkan Pages. Catat `PUBLISH_BLOCKED` di `PROGRESS.md` dan laporkan.
6. Jangan mengubah visibility, permission, billing, atau pengaturan organisasi tanpa kewenangan. Jika kebijakan organisasi menghalangi publikasi gratis, jangan mencari jalan pintas atau layanan berbayar.

## E. Cara menjalankan urutan prompt

- Baca `01_analisis_spesifikasi.md`, lalu berikan instruksi kepada OpenCode untuk membaca dan menjalankan file tersebut.
- Lanjutkan dengan `02_...` sampai `12_...` **secara berurutan**. Satu tahap selesai dan diperiksa sebelum tahap berikutnya.
- Jangan meminta OpenCode mengerjakan semua tahap sekaligus.
- Setelah setiap tahap, pastikan file tersimpan dan `PROGRESS.md` diperbarui.
- Jika tahap gagal, perbaiki hanya jika Big Pickle masih tersedia gratis. Jika mencapai limit, FULL STOP.

Contoh instruksi singkat kepada OpenCode:

> Baca `00_README.md` sampai selesai dan patuhi seluruh batasannya. Sekarang baca file Prompt 01 dan kerjakan tahap 01 saja. Jangan lanjut ke prompt berikutnya sebelum melaporkan hasil dan bukti pengujian.

Untuk tahap berikutnya, gunakan instruksi serupa dengan nama file prompt yang sesuai.

## F. Pembuatan, pengujian, dan publikasi demo web

Prompt 12 mengarahkan OpenCode untuk membuat/mengaudit demo web, menguji kesesuaian dengan C++17, menyiapkan commit, push, dan publikasi GitHub Pages. Otomatisasi hanya boleh dilakukan jika autentikasi, izin, dan kuota gratis tersedia.

- File demo: `web/index.html`, `web/style.css`, `web/app.js`.
- File untuk Pages dapat disalin ke `docs/` sesuai instruksi Prompt 12.
- GitHub Pages memerlukan repository publik untuk skema gratis yang ditargetkan paket ini. Aktifkan melalui **Repository → Settings → Pages** jika belum aktif dan jika mahasiswa berwenang.
- Setelah push, tunggu proses Pages selesai. Buka URL dari `WEB_DEMO_URL.txt` di jendela privat/incognito atau browser tanpa login.
- Jika URL belum aktif, jangan mengarang URL atau menulis status sukses. Catat `DEPLOY_BLOCKED` atau `NOT VERIFIED` dan jelaskan sebabnya.
- OpenCode boleh menjalankan `git add`, `git commit`, dan `git push` hanya setelah mahasiswa menyetujui publikasi dan memeriksa tidak ada secret/data pribadi. Jika autentikasi gagal atau GitHub meminta pembayaran/upgrade, FULL STOP.

## G. Penyerahan kepada dosen

Kirimkan:
1. URL repository GitHub (untuk memeriksa source C++17 dan dokumentasi).
2. URL demo GitHub Pages (untuk mencoba aplikasi melalui browser).
3. Status pengujian C++17 dan parity web-vs-C++ yang benar-benar dijalankan.
4. Jika publikasi gagal, jelaskan status dan alasan secara jujur; jangan mengganti dengan tautan palsu.

## H. Pemeriksaan akhir kelompok

- [ ] Program C++17 berhasil dikompilasi dan dijalankan, atau kegagalan dicatat jelas.
- [ ] Tepat 30 data sintetis; tidak ada identitas nyata.
- [ ] Enam materi algoritma tampak pada source dan bukti demonstrasi.
- [ ] Dokumentasi dan `PROGRESS.md` lengkap.
- [ ] `TEST_PARITY.md` memuat minimal 5 test vector pembanding; hasil aktual dicatat.
- [ ] Tidak ada token/password/API key/secret di repository.
- [ ] Persetujuan publikasi sudah diperoleh sebelum push/publication.
- [ ] `WEB_DEMO_URL.txt` hanya menyatakan URL aktif jika sudah diuji tanpa login.
- [ ] Dua tautan penyerahan tersedia: repository dan demo web.

**Jika ada batas gratis, autentikasi, izin, atau publikasi yang tidak terpenuhi: berhenti, simpan progres, dan laporkan. Jangan membayar dan jangan mengganti provider AI.**
