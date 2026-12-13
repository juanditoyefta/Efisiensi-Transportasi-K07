# Praktik 12 — Dokumentasi, demo, dan audit final

> Kelompok: **K07 — Efisiensi transportasi publik**. Jalankan tahap ini saja, periksa hasilnya, baru lanjut ke prompt berikutnya.

## Kunci provider dan batas biaya — WAJIB DIPATUHI
- **Satu-satunya model/provider AI Big Pickle yang diizinkan: Big Pickle melalui OpenCode.**
- Jangan menggunakan, menawarkan, mengonfigurasi, atau berpindah ke provider/model AI lain, termasuk provider cadangan/fallback.
- Gunakan Big Pickle hanya selama aksesnya benar-benar gratis dan tersedia pada akun pengguna. Jangan menganggap kuota atau akses gratis tidak terbatas.
- **FULL STOP wajib:** jika Big Pickle mencapai limit/kuota, rate limit, tidak tersedia, meminta upgrade, meminta pembayaran, meminta API key berbayar, atau akses gratis tidak dapat dipastikan, hentikan pekerjaan saat itu juga.
- Saat FULL STOP: jangan retry berulang, jangan auto-switch, jangan memilih model lain, jangan membuat akun/layanan baru, jangan mengaktifkan billing, jangan memasukkan kartu, dan jangan melakukan tindakan yang menimbulkan biaya.
- Setelah berhenti, simpan pekerjaan yang sudah selesai secara lokal di workspace/repository, catat tahap terakhir dan alasan berhenti dalam `PROGRESS.md`, lalu laporkan bahwa pengguna harus memutuskan kapan melanjutkan. Jangan melanjutkan inferensi AI sampai pengguna secara eksplisit meminta dan akses Big Pickle gratis tersedia kembali.
- GitHub Codespaces juga hanya boleh digunakan dalam kuota gratis yang tersedia. Jika kuota gratis habis atau ada indikasi biaya, hentikan sesi; jangan upgrade atau aktifkan billing.
- Jika Big Pickle tidak muncul/tersedia di OpenCode, **jangan menggantinya dengan provider lain**. Laporkan kendala dan berhenti.

## Standar wajib semua kelompok
- **Full online dan full gratis**: kerjakan di GitHub repository + GitHub Codespaces + OpenCode. Gunakan hanya layanan dan kuota gratis yang tersedia. Jangan meminta kartu kredit, API key berbayar, cloud berbayar, database berbayar, atau layanan berlangganan.
- **Bahasa implementasi utama C++17**; compiler `g++`; gunakan standard library. Jangan gunakan Python sebagai implementasi utama, generator utama, atau validator utama.
- **Data sintetis: tepat 30 record untuk setiap kelompok**, seluruhnya fiktif, bukan data mahasiswa/warga/pasien/pelanggan nyata. Default random seed `42`; seed sama + algoritma sama menghasilkan dataset yang dapat direproduksi.
- Enam materi wajib harus terintegrasi secara bermakna: Sorting manual (mis. Selection Sort), Searching manual (mis. Linear Search), Pointer, Linked List manual, Stack LIFO manual, dan Call Stack melalui pemanggilan fungsi bertingkat.
- Gunakan aplikasi console/menu teks C++17 yang kecil, modular, dapat dikompilasi, dijalankan, diuji, dan didemonstrasikan. Tambahkan demo web statis sesuai spesifikasi di bawah; demo web bukan pengganti source C++17.
- Jangan memakai `std::sort` untuk menggantikan sorting manual, `std::find` untuk menggantikan searching manual, `std::list` untuk menggantikan linked list, atau `std::stack` untuk menggantikan stack.
- Simpan presisi internal; tampilkan skor 2 desimal. Jangan membulatkan skor indikator sebelum agregasi.
- Data kosong/tidak diketahui = `DATA_INCOMPLETE`, bukan skor 0. Nilai di luar rentang = `INVALID`. Jangan masukkan record invalid/incomplete ke ranking akhir.
- Formula/bobot/rubrik adalah rancangan simulasi UAS dari data dictionary; bukan kebijakan resmi, standar keselamatan, diagnosis, rekomendasi klinis/agronomi, atau bukti empiris.
- Jangan mengklaim build/test berhasil jika belum benar-benar dijalankan. Catat hasil `PASS`, `FAIL`, atau `NOT RUN` berdasarkan bukti.
- Jika Big Pickle mencapai limit atau kuota Codespaces gratis habis, FULL STOP. Jangan berpindah provider/model atau mengaktifkan pembayaran.
- Satu prompt per tahap; baca file proyek sebelum mengubahnya; jangan menimpa pekerjaan yang sudah ada tanpa memeriksa.


## Spesifikasi kasus K07: Efisiensi transportasi publik
**Modul:** M1-Rute dan M2-Kapasitas  
**Formula skor akhir:** `S = 0.50M1 + 0.50M2`

| Modul | Indikator | Bobot | Satuan | Arah | Rubrik/metode |
|---|---|---:|---|---|---|
| M1 | Jarak rute | 35% | km | COST | Jarak lebih pendek mendapat skor lebih tinggi |
| M1 | Waktu tempuh | 40% | menit | COST | Waktu lebih singkat mendapat skor lebih tinggi |
| M1 | Tingkat kemacetan | 25% | level 0–4 | COST | Level dibalik: level 0=100; 1=75; 2=50; 3=25; 4=0 |
| M2 | Kapasitas kendaraan | 50% | penumpang | BENEFIT | Kapasitas lebih tinggi mendapat skor lebih tinggi dalam konteks permintaan |
| M2 | Tingkat keterisian | 30% | % | TARGET | Okupansi=penumpang aktual/kapasitas×100; skor=max(0,100-abs(okupansi-70)*100/70) |
| M2 | Frekuensi layanan | 20% | kali/hari | BENEFIT | Frekuensi lebih tinggi dalam batas skenario |

**Catatan domain khusus:** Target okupansi 70% adalah asumsi simulasi, bukan standar transportasi resmi. Jangan menyimpulkan rute terbaik tanpa membaca permintaan dan konteks.

**Agregasi:** untuk setiap modul, `M = Σ((bobot indikator/100) × skor indikator 0–100)`. Jumlah bobot indikator per modul harus tepat 100%. Formula akhir kelompok diterapkan setelah modul valid.


## Aturan konversi skor numerik
- BENEFIT: `score = 100 * (x - min) / (max - min)`.
- COST: `score = 100 * (max - x) / (max - min)`.
- URGENCY: perlakukan seperti BENEFIT untuk tingkat urgensi (nilai lebih besar = prioritas lebih tinggi).
- Jika `max == min`, tetapkan skor 50 untuk seluruh record indikator tersebut dan jelaskan.
- Ordinal urgency level 0–4: 0, 25, 50, 75, 100. Ordinal cost level 0–4: 100, 75, 50, 25, 0.
- Normalisasi min–maks dilakukan di antara 30 record dalam satu dataset dan satu skenario yang sama. Jangan bandingkan skor lintas kelompok seolah-olah skala mentahnya identik.
- Kategori gunakan rubrik eksplisit per kelompok. Kategori yang belum didefinisikan harus dilaporkan sebagai asumsi yang disetujui sebelum simulasi, bukan diberi angka diam-diam.


---

## Tugas tahap ini
1. Lengkapi README: tujuan, fitur, kebutuhan C++17, build/run di Codespaces, struktur folder, cara memakai dataset, dan troubleshooting.
2. Buat laporan teknis: masalah, kebutuhan, desain IPO/flowchart, struktur data, formula M1/M2/final, generator data, enam materi RPS, implementasi, test, validasi, keterbatasan.
3. Buat panduan demo 8–12 menit yang memperlihatkan build, load 30 data, CRUD, hitung skor, ranking, search, sorting, pointer, linked list, stack, call stack, save/load.
4. Buat tabel pemetaan enam materi RPS ke file/fungsi/bukti.
5. Audit tidak ada token, API key, password, atau secret dalam repository.
6. Audit full-online/free-tier: jangan menambah layanan berbayar atau dependency berbayar. Ingat kuota gratis bisa berubah; jika habis berhenti, jangan aktifkan pembayaran.
7. Jalankan build/test final dan laporkan hasil aktual; yang belum dijalankan diberi NOT RUN.
8. Perbarui `PROGRESS.md`; jangan mengklaim selesai bila ada acceptance criteria gagal.

## Efisiensi token dan kontrol perubahan
- Baca hanya dokumen dan source yang relevan; jangan cetak seluruh dataset atau seluruh source code di percakapan.
- Gunakan file proyek yang sudah ada; jangan membuat ulang semua file tanpa alasan.
- Ubah hanya file yang diperlukan untuk tahap ini.
- Jangan mengarang hasil build/test. Simpan log ringkas dalam file.
- Laporkan file yang dibuat/diubah, perintah yang dijalankan, hasil aktual, dan masalah yang belum selesai.
- Perbarui `PROGRESS.md` berdasarkan bukti aktual.


## Tambahan wajib: demo aplikasi web yang dapat diakses dosen melalui URL
- Selain program utama C++17 berbasis console, buat **demo web statis** di folder `web/` yang dapat dibuka melalui browser: `web/index.html`, `web/style.css`, dan `web/app.js`.
- Demo web harus menyediakan antarmuka untuk melihat 30 data sintetis, menjalankan fungsi utama kasus (input/validasi, perhitungan M1/M2/skor akhir, pengurutan, pencarian, serta ranking atau keluaran relevan), dan menampilkan status `DATA_INCOMPLETE`/`INVALID` dengan benar. Sesuaikan fitur dengan studi kasus kelompok.
- **Batas teknis harus jujur:** GitHub Pages hanya meng-host file statis. Browser demo menggunakan HTML/CSS/JavaScript; ia bukan eksekusi langsung binary C++17 dan bukan backend C++. C++17 tetap menjadi implementasi algoritma utama yang wajib dikumpulkan dan diuji di Codespaces.
- Logika dan rumus JavaScript pada demo wajib mencerminkan spesifikasi C++17. Buat `TEST_PARITY.md` berisi sekurang-kurangnya 5 test vector yang sama untuk program C++17 dan demo web; hasil numerik/status harus sama. Jangan mengklaim parity lulus sebelum diuji.
- Deploy demo melalui **GitHub Pages** dari repository publik (misalnya folder `/docs` atau branch yang didukung). Jika memakai `/docs`, salin/letakkan file web yang diperlukan ke `docs/`. Jangan memakai hosting pihak ketiga, server berbayar, database berbayar, domain berbayar, atau layanan yang meminta kartu/billing.
- Hasil akhir wajib mencantumkan `WEB_DEMO_URL.txt` berisi URL GitHub Pages yang benar-benar aktif dan telah diuji dalam mode tanpa login. Jangan mengarang URL atau menyatakan deploy berhasil jika belum diverifikasi.
- Repository harus dapat diakses publik agar dosen dapat membuka URL tanpa login. Jangan unggah data pribadi, token, password, API key, atau informasi sensitif. Jika kebijakan akun/repository menghalangi publikasi gratis, jangan aktifkan pembayaran atau mencari hosting berbayar; catat `DEPLOY_BLOCKED` dan laporkan kendalanya.
- Jika GitHub Pages/Codespaces meminta upgrade, billing, kartu, atau kuota gratis habis, **FULL STOP**. Simpan progres, catat alasan di `PROGRESS.md`, dan jangan berpindah layanan.
- Sertakan di README cara dosen mengakses URL, daftar fitur yang bisa dicoba, batasan demo, serta cara menjalankan C++17 di Codespaces untuk audit. Dosen cukup membuka URL untuk mencoba demo; akses repository opsional untuk memeriksa source code.


## Otomasi GitHub: autentikasi, persetujuan publikasi, commit/push, dan Pages

### Gerbang wajib sebelum publikasi
1. Periksa `git remote -v`, `git status`, dan jika tersedia `gh auth status`. Pastikan Codespaces terautentikasi ke akun GitHub pemilik/kolaborator repository. Jika autentikasi gagal, jangan meminta atau menampilkan token/password; hentikan dan tulis `AUTH_BLOCKED` di `PROGRESS.md`.
2. Tanyakan dan tunggu persetujuan eksplisit mahasiswa: **“Saya menyetujui repository kelompok ini dipublikasikan secara public dan demo diterbitkan melalui GitHub Pages. Saya sudah memeriksa bahwa tidak ada data pribadi, token, password, API key, atau secret.”** Jangan lanjut `git push` atau mengubah visibility sebelum persetujuan diberikan.
3. Pastikan remote adalah repository kelompok yang benar. Jangan mengubah repository menjadi public tanpa kewenangan/izin. Jika repository belum public dan mahasiswa tidak memiliki kewenangan untuk mengubahnya, catat `PUBLISH_BLOCKED` dan berhenti pada publikasi.
4. Audit semua file yang akan dikirim. Jangan pernah membaca/menyalin secret ke output. Jika terdeteksi kredensial atau data pribadi, jangan push; minta pemilik menghapusnya dan periksa ulang.

### Commit dan push
5. Setelah persetujuan eksplisit dan audit bersih, tampilkan ringkasan file yang akan dikirim, lalu jalankan `git status`.
6. Jalankan `git add` pada file hasil proyek yang relevan, `git commit` dengan pesan yang jelas, lalu `git push` ke branch repository yang benar. Jangan force-push, jangan menghapus riwayat, dan jangan mengubah remote tanpa izin.
7. Jika Git meminta login, gunakan hanya alur autentikasi resmi GitHub di browser/terminal. Jangan meminta mahasiswa menempelkan token/password ke OpenCode atau menyimpannya di file. Jika autentikasi tidak berhasil, catat `AUTH_BLOCKED`; jangan mencoba jalan pintas.

### GitHub Pages dan verifikasi URL
8. Pastikan file statis yang akan diterbitkan tersedia di `docs/` (atau pilih konfigurasi Pages yang didukung repository). Jangan menaruh source rahasia atau data pribadi di sana.
9. Jika Pages belum aktif, berikan instruksi kepada mahasiswa untuk membuka **Repository → Settings → Pages**, memilih branch dan folder publikasi yang benar, lalu menyimpan pengaturan. Lakukan tindakan melalui UI hanya dengan izin pemilik repository. Jangan mengubah pengaturan organisasi atau permission tanpa kewenangan.
10. Otomatisasi aktivasi Pages melalui CLI/API hanya boleh dilakukan jika perintah tersedia, autentikasi sudah sah, izin mencukupi, dan tidak meminta token manual, upgrade, billing, atau pembayaran. Jika tidak, gunakan langkah UI di atas; jangan mengklaim sudah aktif.
11. Tunggu status deployment yang nyata. Ambil URL dari konfigurasi/hasil GitHub Pages, bukan menebaknya. Buka URL tanpa login (misalnya jendela privat) dan uji fungsi utama.
12. Isi `WEB_DEMO_URL.txt` dengan URL hanya jika URL benar-benar aktif dan lolos uji tanpa login. Jika belum, isi status `NOT VERIFIED` atau `DEPLOY_BLOCKED` disertai alasan; jangan membuat URL palsu.
13. Perbarui `PROGRESS.md` dengan status autentikasi, persetujuan publikasi (ya/tidak), commit/push, Pages deployment, URL teruji, dan bukti uji. Jangan mencatat token/password.

### Batas biaya dan FULL STOP
- Jika GitHub meminta upgrade, billing, kartu kredit, atau kuota gratis habis/berisiko biaya: **FULL STOP**. Jangan menyetujui, jangan memasukkan metode pembayaran, jangan pindah hosting.
- Jika Big Pickle mencapai limit atau tidak tersedia: **FULL STOP**. Jangan auto-switch atau menggunakan AI lain.
- Jika mahasiswa belum memberi persetujuan eksplisit, jangan push atau memublikasikan. Hentikan proses publikasi dan laporkan statusnya.
