# Praktik 10 — Pengujian fungsional dan algoritma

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
- Gunakan aplikasi console/menu teks yang kecil, modular, dapat dikompilasi, dijalankan, diuji, dan didemonstrasikan.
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
1. Buat test plan dengan ID, tujuan, prasyarat, input, expected result, actual result, PASS/FAIL/NOT RUN.
2. Uji CRUD, validasi, M1/M2, formula akhir, sorting, searching, pointer/list, stack, save/load.
3. Uji 30 record, ID unik, seluruh rentang dan kategori, serta relasi antarvariabel sintetis.
4. Uji normal, kosong, duplikat, tidak ditemukan, nilai batas, invalid, incomplete, dan tie.
5. Jalankan clean build C++17 dengan `-Wall -Wextra -pedantic`.
6. Catat hanya hasil aktual. Jangan menulis PASS jika belum dijalankan.
7. Perbaiki defect tanpa mengubah formula; jika spesifikasi ambigu, dokumentasikan dulu.

## Efisiensi token dan kontrol perubahan
- Baca hanya dokumen dan source yang relevan; jangan cetak seluruh dataset atau seluruh source code di percakapan.
- Gunakan file proyek yang sudah ada; jangan membuat ulang semua file tanpa alasan.
- Ubah hanya file yang diperlukan untuk tahap ini.
- Jangan mengarang hasil build/test. Simpan log ringkas dalam file.
- Laporkan file yang dibuat/diubah, perintah yang dijalankan, hasil aktual, dan masalah yang belum selesai.
- Perbarui `PROGRESS.md` berdasarkan bukti aktual.


## Tambahan pengujian demo web
Jika folder `web/` sudah dibuat, uji fungsi utama di browser dan siapkan test vector yang sama dengan program C++17. Perbandingan hasil harus mencakup nilai M1, M2, skor akhir, urutan ranking, pencarian, serta status data tidak valid/tidak lengkap. Catat bukti dan hasil di `TEST_PARITY.md`; jangan mengklaim lulus tanpa menjalankan pengujian.
