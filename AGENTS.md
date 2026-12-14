# AGENTS.md — Aturan kerja OpenCode (K07)

Dokumen ini mengikat semua pekerjaan pada repository **K07 — Efisiensi Transportasi Publik**.
Baca `00_README.md`, `01_analisis_spesifikasi.md`, `PROJECT_SPEC.md`, dan `PROGRESS.md` sebelum mengubah file.

## 1. Provider, biaya, dan batas layanan
- Gunakan **hanya Big Pickle melalui OpenCode**. Jangan memakai, menawarkan, mengonfigurasi, atau berpindah ke model/provider lain, termasuk fallback/auto-switch.
- Hanya layanan **gratis** (GitHub, Codespaces, Pages sesuai kuota gratis). Jangan membeli API, mengaktifkan billing, memasukkan kartu kredit, atau memakai layanan berbayar.
- **FULL STOP** bila Big Pickle limit/rate limit/tidak tersedia/meminta bayar, atau kuota gratis Codespaces/Pages habis/berisiko biaya. Saat FULL STOP: jangan retry berulang, jangan ganti model/provider, simpan progres, perbarui `PROGRESS.md`, dan laporkan.
- Jangan menaruh token, password, API key, secret, atau kredensial di source, konfigurasi, README, commit, atau repository.

## 2. Bahasa dan teknologi
- Implementasi utama: **C++17**, compiler `g++`, standard library, aplikasi console/menu teks.
- Jangan memakai Python sebagai implementasi/generator/validator utama.
- **Dilarang** memakai `std::sort`, `std::find`, `std::list`, `std::stack` sebagai pengganti implementasi manual.
- Sorting, searching, linked list, dan stack harus diimplementasikan manual.

## 3. Data dan perhitungan
- Dataset **tepat 30 record**, seluruhnya fiktif; default seed `42`; dapat direproduksi.
- Jangan mengubah bobot/formula K07: M1 (jarak 35%, waktu 40%, kemacetan 25%), M2 (kapasitas 50%, okupansi 30%, frekuensi 20%), `S = 0.50·M1 + 0.50·M2`.
- Normalisasi min–maks hanya dalam satu dataset dan satu skenario yang sama.
- Jika `max == min`, skor indikator = 50 dan alasannya dicatat.
- Simpan presisi internal (`double`); tampilkan skor 2 desimal; jangan membulatkan sebelum agregasi.
- Data kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan 0). Nilai di luar rentang = `INVALID`.
- Hanya record `VALID` yang dihitung dan diranking.
- Target okupansi 70% adalah asumsi simulasi, bukan standar resmi.

## 4. Alur kerja per tahap
- Kerjakan **satu prompt/tahap pada satu waktu** sesuai urutan `01`–`12`. Jangan melompat atau mengerjakan tahap berikutnya tanpa instruksi.
- Baca file proyek yang relevan sebelum mengubah. Jangan menimpa pekerjaan yang ada tanpa memeriksa.
- Ubah hanya file yang diperlukan untuk tahap berjalan.
- Jangan menambahkan komentar kode kecuali diminta.
- Setelah setiap tahap: perbarui `PROGRESS.md` berdasarkan bukti aktual.

## 5. Build, run, dan pengujian
- Build direncanakan dengan `g++ -std=c++17 -Wall -Wextra` (perintah final ditentukan saat source tersedia, mis. `g++ -std=c++17 -Wall -Wextra -o app src/*.cpp`).
- Jalankan program dan uji fitur yang baru ditambahkan.
- Jangan mengklaim `PASS`/berhasil tanpa eksekusi nyata. Catat `PASS`, `FAIL`, atau `NOT RUN` beserta perintah dan log ringkas.
- Jangan mencetak seluruh dataset/source di percakapan; cukup ringkasan dan bukti yang relevan.

## 6. Git dan publikasi
- Jangan `git push`, membuat repository publik, atau mengaktifkan Pages tanpa **persetujuan eksplisit** pengguna/kelompok.
- Bila izin belum ada: catat `PUBLISH_BLOCKED` di `PROGRESS.md` dan jangan publikasi.
- Periksa tidak ada data pribadi/secret sebelum commit/publikasi. Dataset wajib sintetis.
- Jangan mengubah visibility/permission/billing/organisasi tanpa kewenangan.

## 7. Sumber kebenaran
- Spesifikasi kebijakan: `01_analisis_spesifikasi.md`; batasan utama: `00_README.md`.
- Bila dokumen pembagian kelompok/data dictionary tidak tersedia, gunakan spesifikasi K07 di prompt dan tandai asumsi secara eksplisit. **Jangan mengarang isi workbook.**
- Status kemajuan: `PROGRESS.md`; rincian kebutuhan: `PROJECT_SPEC.md`.
