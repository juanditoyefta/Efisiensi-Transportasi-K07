# PROJECT_SPEC — K07: Efisiensi Transportasi Publik

> Dokumen ini adalah hasil **Tahap 01 (Analisis kebutuhan dan spesifikasi)**.
> Belum ada fitur yang diimplementasikan pada tahap ini.
> Sumber spesifikasi: `01_analisis_spesifikasi.md` (spesifikasi K07 di prompt).
> Dokumen pembagian kelompok dan workbook data dictionary **tidak tersedia** di repository;
> karena itu tidak ada isi workbook yang dikarang. Bagian yang bergantung pada data dictionary
> ditandai eksplisit sebagai **ASUMSI SEMENTARA** dan harus dikonfirmasi sebelum simulasi.

---

## 1. Masalah

Efisiensi transportasi publik perlu dinilai dari dua sisi yang saling melengkapi:

- **M1 — Rute:** jarak, waktu tempuh, dan tingkat kemacetan (semakin kecil semakin baik).
- **M2 — Kapasitas:** kapasitas kendaraan, tingkat keterisian (okupansi), dan frekuensi layanan.

Tanpa perhitungan yang konsisten dan dapat direproduksi, perbandingan rute menjadi subjektif dan
rawan kesalahan. Aplikasi ini menyediakan simulasi penilaian berbasis data sintetis sehingga rute
dapat diurutkan secara transparan, dengan status data yang jelas (VALID / DATA_INCOMPLETE / INVALID).

## 2. Tujuan

1. Menyimpan dan mengelola **tepat 30 record sintetis** rute transportasi publik yang seluruhnya fiktif.
2. Menghitung skor indikator, skor modul M1 dan M2, serta skor akhir `S = 0.50·M1 + 0.50·M2`.
3. Menampilkan peringkat rute hanya dari record **VALID**.
4. Menunjukkan keenam materi RPS (sorting manual, searching manual, pointer, linked list manual,
   stack LIFO manual, call stack) secara bermakna pada fungsi aplikasi nyata.
5. Menyediakan bukti pengujian dan reproduksibilitas (default random seed `42`).

## 3. Aktor

| Aktor | Peran |
|---|---|
| Pengguna/operator (mahasiswa/dosen saat demo) | Menjalankan menu, melihat data, menghitung skor, mencari, mengurutkan, dan melihat peringkat. |
| Program C++17 | Implementasi utama: penyimpanan, validasi, perhitungan, sorting/searching manual, stack, call stack. |
| Demo web statis (tahap lanjut) | Antarmuka uji HTML/CSS/JS untuk parity; bukan pengganti implementasi C++17. |

## 4. Ruang lingkup

**Termasuk:**
- Aplikasi console/menu teks C++17, modular, dapat dikompilasi dengan `g++` dan dijalankan di Codespaces.
- Dataset sintetis tepat 30 record, default seed `42`, dapat direproduksi.
- Perhitungan skor M1, M2, dan S sesuai formula K07.
- Peringkat, pencarian, dan pengelolaan data rute (CRUD via linked list manual, sesuai tahap lanjut).
- Dokumentasi, `PROGRESS.md`, `TEST_PARITY.md`, demo web statis (tahap lanjut).

**Tidak termasuk (non-fitur):**
- Data penumpang/warga nyata; seluruh data wajib fiktif.
- Integrasi API layanan transportasi, database eksternal, atau layanan berbayar.
- Klaim bahwa target okupansi 70% adalah standar resmi transportasi.
- Rekomendasi operasional/keselamatan nyata; hasil hanya simulasi akademik.
- Binary C++ yang dijalankan melalui GitHub Pages (Pages hanya menjalankan demo web statis).
- Penggunaan `std::sort`, `std::find`, `std::list`, atau `std::stack` sebagai pengganti implementasi manual.

## 5. Fitur inti

1. **Generator dataset sintetis** tepat 30 record dengan seed `42` (tahap 03).
2. **Manajemen data rute** menggunakan linked list manual dan pointer (tahap 04).
3. **Validasi status record** (VALID / DATA_INCOMPLETE / INVALID) sebelum perhitungan.
4. **Perhitungan skor** indikator, modul M1/M2, dan skor akhir S.
5. **Sorting manual** (mis. Selection Sort) untuk peringkat skor menurun (tahap 05).
6. **Searching manual** (mis. Linear Search) berdasarkan ID/nama rute (tahap 05).
7. **Stack LIFO manual** untuk riwayat aksi/undo dan dukungan file handling (tahap 09).
8. **Call stack** melalui pemanggilan fungsi bertingkat dalam perhitungan skor (tahap 05).
9. **Menu terintegrasi** untuk data, perhitungan, ranking, pencarian, dan riwayat (tahap 08).
10. **Penyimpanan/muat data** (file handling) dan validasi sensitivitas (tahap 09, 11).
11. **Pengujian** dan dokumentasi, termasuk `TEST_PARITY.md` minimal 5 test vector (tahap 10, 12).

## 6. Kebutuhan fungsional

| Kode | Kebutuhan |
|---|---|
| F-01 | Program menghasilkan tepat 30 record sintetis fiktif dengan seed default `42`. |
| F-02 | Pengguna dapat menampilkan, menambah, mengubah, dan menghapus record rute. |
| F-03 | Sistem memberi status setiap record: `VALID`, `DATA_INCOMPLETE`, atau `INVALID`. |
| F-04 | Sistem hanya menghitung skor untuk record `VALID`. |
| F-05 | Sistem menghitung skor indikator dengan normalisasi min–maks dalam satu dataset dan skenario yang sama. |
| F-06 | Sistem menghitung `M1 = 0.35·jarak + 0.40·waktu + 0.25·kemacetan`. |
| F-07 | Sistem menghitung `M2 = 0.50·kapasitas + 0.30·okupansi + 0.20·frekuensi`. |
| F-08 | Sistem menghitung `S = 0.50·M1 + 0.50·M2` dan menampilkan skor 2 desimal. |
| F-09 | Sistem mengurutkan peringkat memakai sorting manual (bukan `std::sort`). |
| F-10 | Sistem mencari record memakai searching manual (bukan `std::find`). |
| F-11 | Sistem menyimpan riwayat aksi dengan stack LIFO manual (bukan `std::stack`). |
| F-12 | Sistem menyimpan dan memuat dataset dari file, serta menangani data tidak lengkap/invalid. |
| F-13 | Record `DATA_INCOMPLETE`/`INVALID` tidak dimasukkan ke ranking akhir. |

## 7. Kebutuhan nonfungsional

- **Bahasa/kompiler:** C++17, `g++`, standard library; console/menu teks.
- **Reproducibility:** seed `42`; seed sama + algoritma sama → dataset sama.
- **Ketelitian angka:** simpan presisi internal (double); tampilkan skor 2 desimal; jangan membulatkan sebelum agregasi.
- **Kejelasan status:** data kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan 0); di luar rentang = `INVALID`.
- **Modularitas:** fungsi terpisah untuk generator, validasi, konversi skor, agregasi modul, sorting, searching, stack, dan I/O.
- **Portabilitas:** berjalan di GitHub Codespaces dalam kuota gratis.
- **Keamanan:** tidak ada token/password/API key/secret di source, konfigurasi, README, commit, atau repository.
- **Biaya:** hanya layanan gratis; tidak ada billing/kartu kredit/upgrade berbayar.
- **Keterlacakan:** build/test hanya dilaporkan `PASS`, `FAIL`, atau `NOT RUN` berdasarkan bukti nyata.

## 8. Input — Proses — Output

### Input
Record rute transportasi publik (data sintetis) dengan field yang dibutuhkan formula K07:

| Field | Tipe | Keterangan |
|---|---|---|
| `id_rute` | string | Identitas unik record, mis. `R001`. |
| `nama_rute` | string | Nama/koridor fiktif. |
| `jarak_km` | double | Jarak rute (km); indikator M1. |
| `waktu_tempuh_menit` | double | Waktu tempuh (menit); indikator M1. |
| `tingkat_kemacetan` | int 0–4 | Level kemacetan ordinal; indikator M1. |
| `kapasitas_penumpang` | int | Kapasitas kendaraan (penumpang); indikator M2. |
| `penumpang_aktual` | int | Penumpang aktual; dipakai menghitung okupansi M2. |
| `frekuensi_per_hari` | int | Frekuensi layanan (kali/hari); indikator M2. |

> **ASUMSI SEMENTARA:** nama field dan rentang domain di atas disusun dari formula/indikator K07
> karena workbook data dictionary tidak tersedia. Field/rentang final harus dicocokkan dengan
> data dictionary bila dokumen tersebut diberikan. Tidak ada nilai/definisi workbook yang dikarang.

### Proses
1. Muat/bangkitkan 30 record (seed `42`).
2. Validasi setiap record → `VALID` / `DATA_INCOMPLETE` / `INVALID`.
3. Hitung okupansi: `okupansi(%) = penumpang_aktual / kapasitas_penumpang × 100`.
4. Konversi tiap indikator ke skor 0–100 (aturan pada Bagian 9).
5. Agregasi modul: `M = Σ((bobot indikator/100) × skor indikator)`.
6. Hitung skor akhir: `S = 0.50·M1 + 0.50·M2` (hanya untuk record VALID).
7. Urutkan peringkat dengan sorting manual; dukung pencarian manual.

### Output
- Tabel data rute beserta status.
- Skor indikator, `M1`, `M2`, dan `S` (2 desimal) untuk record VALID.
- Ranking rute (hanya VALID), hasil pencarian, dan riwayat aksi (stack).
- Ringkasan jumlah VALID / DATA_INCOMPLETE / INVALID.

## 9. Definisi indikator, bobot, arah, formula (disalin dari spesifikasi K07 — TIDAK DIUBAH)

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

**Agregasi:** untuk setiap modul, `M = Σ((bobot indikator/100) × skor indikator 0–100)`.
Jumlah bobot indikator per modul tepat 100% (M1: 35+40+25; M2: 50+30+20).

**Catatan domain khusus:** Target okupansi 70% adalah asumsi simulasi, bukan standar transportasi
resmi. Jangan menyimpulkan rute terbaik tanpa membaca permintaan dan konteks.

### Aturan konversi skor numerik
- BENEFIT: `score = 100 * (x - min) / (max - min)`.
- COST: `score = 100 * (max - x) / (max - min)`.
- URGENCY: diperlakukan seperti BENEFIT (tidak dipakai pada K07).
- Jika `max == min`, tetapkan skor 50 untuk seluruh record indikator tersebut dan jelaskan.
- Ordinal urgency level 0–4: 0, 25, 50, 75, 100 (tidak dipakai pada K07).
- Ordinal cost level 0–4: 100, 75, 50, 25, 0 (dipakai untuk tingkat kemacetan M1).
- Normalisasi min–maks dilakukan di antara record dalam satu dataset dan satu skenario yang sama.
  Jangan membandingkan skor lintas kelompok seolah-olah skala mentahnya identik.
- Kategori memakai rubrik eksplisit per kelompok; kategori yang belum didefinisikan harus
  dilaporkan sebagai asumsi yang disetujui sebelum simulasi, bukan diberi angka diam-diam.

**ASUMSI SEMENTARA yang perlu konfirmasi:**
1. **Himpunan normalisasi** = record `VALID` dalam dataset/skenario yang sama (karena record
   tidak valid tidak dihitung). Spesifikasi menyebut "di antara 30 record"; keputusan ini harus
   dikonfirmasi agar tidak menyimpang dari data dictionary.
2. **Kategori** (mis. Sangat Efisien/Efisien/Cukup/Kurang) **belum ditetapkan** oleh spesifikasi K07.
   Tidak ada ambang angka yang diterapkan pada tahap ini. Usulan ambang harus disetujui lebih dulu.
3. **Pembulatan:** nilai internal `double`; pembulatan hanya saat menampilkan (2 desimal). Skor
   okupansi dihitung penuh sebelum `max(0, …)`, lalu dibatasi tidak melebihi 100.

## 10. Status record

Hanya record **VALID** yang boleh dihitung dan diranking.

| Status | Definisi | Perlakuan |
|---|---|---|
| `VALID` | Semua field wajib ada, bertipe benar, dan berada dalam domain yang sah. | Dihitung skor M1/M2/S dan boleh masuk ranking. |
| `DATA_INCOMPLETE` | Ada field wajib yang kosong, tidak diketahui, atau tidak dapat diparse (mis. `-`, `N/A`, string kosong). | Tidak dihitung; tidak masuk ranking; dicatat jumlahnya. |
| `INVALID` | Semua field ada tetapi ada nilai di luar domain/bertentangan (mis. jarak ≤ 0, waktu ≤ 0, kemacetan bukan integer 0–4, kapasitas ≤ 0, penumpang aktual < 0, frekuensi ≤ 0). | Tidak dihitung; tidak masuk ranking; dicatat beserta alasannya. |

**ASUMSI SEMENTARA domain validasi:** `jarak_km > 0`, `waktu_tempuh_menit > 0`,
`tingkat_kemacetan ∈ {0,1,2,3,4}`, `kapasitas_penumpang > 0`, `penumpang_aktual ≥ 0`,
`frekuensi_per_hari > 0`. Batas atas numerik belum ditetapkan sampai data dictionary tersedia.
`penumpang_aktual > kapasitas_penumpang` (okupansi > 100%) **tetap `VALID`**; rumus skor okupansi
`max(0, 100 - abs(okupansi - 70) * 100 / 70)` sudah menangani nilai okupansi tersebut (skor turun,
tidak menjadi negatif), sehingga tidak perlu ditandai `INVALID`.

## 11. Pemetaan enam materi RPS ke fungsi aplikasi

| Materi RPS | Fungsi aplikasi nyata | Bukti implementasi (tahap) |
|---|---|---|
| Sorting manual | Mengurutkan peringkat rute berdasarkan skor akhir S (menurun), mis. Selection Sort manual. | 05, 08 |
| Searching manual | Mencari rute berdasarkan `id_rute`/`nama_rute` dengan Linear Search manual. | 05, 08 |
| Pointer | Akses record dan node melalui pointer; parameter pointer/reference pada fungsi pengelolaan data. | 04, 05 |
| Linked List manual | Menyimpan master 30 record rute dalam singly linked list dengan `next` yang dikelola manual. | 04 |
| Stack LIFO manual | Menyimpan riwayat aksi (mis. tambah/ubah/hapus) untuk undo/tampil riwayat; mendukung alur file handling. | 09 |
| Call Stack | Pemanggilan fungsi bertingkat: hitung skor akhir → agregasi modul → konversi indikator → normalisasi, untuk menunjukkan urutan call stack. | 05 |

## 12. Risiko dan batasan

| Risiko | Dampak | Mitigasi |
|---|---|---|
| Workbook data dictionary & dokumen pembagian kelompok tidak ada di repo | Field/rentang bisa tidak sesuai | Gunakan spesifikasi K07 di prompt; tandai asumsi; jangan mengarang isi workbook; catat di `PROGRESS.md`. |
| Dataset sintetis dianggap data nyata | Pelanggaran etika/privasi | Semua record fiktif; seed `42`; tanpa identitas nyata. |
| Normalisasi lintas dataset disalahartikan | Perbandingan tidak sah | Normalisasi hanya dalam satu dataset/skenario; dokumentasikan. |
| Record incomplete/invalid ikut terhitung | Ranking menyesatkan | Validasi status sebelum hitung; hanya VALID masuk ranking. |
| Menggunakan `std::sort`/`std::find`/`std::list`/`std::stack` | Tidak memenuhi materi RPS | Implementasi manual; larang pengganti tersebut. |
| Kuota gratis Big Pickle/Codespaces habis | Pekerjaan terhenti | FULL STOP, simpan progres, laporkan; tanpa billing/upgrade. |
| Klaim build/test tanpa bukti | Laporan tidak jujur | Catat `PASS`/`FAIL`/`NOT RUN` berdasarkan eksekusi nyata. |
| Publikasi repository/Pages tanpa izin | Pelanggaran kebijakan | Minta persetujuan eksplisit; catat `PUBLISH_BLOCKED` bila belum ada izin. |

**Batasan:** simulasi akademik; target okupansi 70% adalah asumsi; bukan kebijakan/standar resmi;
tidak untuk keputusan operasional nyata; C++17 adalah implementasi utama, demo web hanya parity.

## 13. Acceptance criteria

**Kriteria produk (keseluruhan, diverifikasi pada tahap lanjut):**
- [ ] C++17 berhasil dikompilasi dengan `g++` dan dijalankan, atau kegagalan dicatat jujur.
- [ ] Tepat 30 record sintetis fiktif; seed `42`; dapat direproduksi.
- [ ] Bobot tidak berubah: M1 (35/40/25), M2 (50/30/20), S = 0.50·M1 + 0.50·M2.
- [ ] Hanya record VALID yang dihitung dan diranking; `DATA_INCOMPLETE`/`INVALID` dikecualikan.
- [ ] Keenam materi RPS tampak pada source dan bukti demonstrasi.
- [ ] Sorting, searching, linked list, dan stack diimplementasikan manual.
- [ ] Skor internal presisi penuh; tampilan 2 desimal; `max==min` → 50.
- [ ] `PROGRESS.md`, dokumentasi, dan `TEST_PARITY.md` (min. 5 test vector) lengkap.
- [ ] Tidak ada token/password/API key/secret di repository.
- [ ] Persetujuan publikasi diperoleh sebelum push/publikasi; `WEB_DEMO_URL.txt` hanya berisi URL teruji.

**Kriteria penyelesaian Tahap 01 (dokumen ini):**
- [x] `PROJECT_SPEC.md` memuat masalah, tujuan, aktor, ruang lingkup, fitur inti, non-fitur,
      kebutuhan fungsional/nonfungsional, input-proses-output, status data, risiko, batasan,
      dan acceptance criteria.
- [x] Definisi indikator, satuan, bobot, arah, formula, dan catatan khusus disalin dari spesifikasi K07 tanpa mengubah bobot.
- [x] Tabel pemetaan enam materi RPS ke fungsi aplikasi tersedia.
- [x] Status record `VALID` / `DATA_INCOMPLETE` / `INVALID` didefinisikan.
- [x] `AGENTS.md` dan `PROGRESS.md` (12 tahap) dibuat.
- [x] Tidak ada coding fitur pada tahap ini.
