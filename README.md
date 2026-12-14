# K07 — Efisiensi Transportasi Publik

Implementasi UAS Praktik Algoritma dan Pemrograman (Kelompok K07, studi kasus efisiensi transportasi publik). Implementasi utama adalah aplikasi console C++17; demo web statis disediakan sebagai antarmuka uji parity.

## Ringkasan

- Dataset sintetis: tepat 30 record (`data/dataset_synthetic.csv`), seluruhnya fiktif, `data_origin=SYNTHETIC`, `seed=42`.
- Bobot/formula (tidak diubah): M1 (jarak 35%, waktu 40%, kemacetan 25%), M2 (kapasitas 50%, okupansi 30%, frekuensi 20%), `S = 0.50*M1 + 0.50*M2`.
- Status record: `VALID`, `DATA_INCOMPLETE`, `INVALID`. Hanya record `VALID` yang dihitung dan diranking.
- Target okupansi 70% adalah asumsi simulasi, bukan standar resmi.

## Fitur

- Muat/tampilkan/tambah/ubah/hapus data rute (linked list manual + pointer).
- Validasi domain dan status data (`DATA_INCOMPLETE`/`INVALID` tidak masuk ranking).
- Hitung skor M1, M2, dan S (normalisasi min–maks pada record VALID dalam dataset/skenario yang sama).
- Ranking dengan Selection Sort manual (tie-break: S↓, M1↓, M2↓, ID↑).
- Pencarian dengan Linear Search manual (ID/nama, case-insensitive).
- Riwayat aksi dengan Stack LIFO manual + undo.
- Simpan/muat CSV dengan validasi dan mekanisme aman (load transaksional, save via file sementara).

## Kebutuhan

- `g++` dengan dukungan C++17 (diuji: `g++ (Ubuntu 13.3.0) 13.3.0`).
- Linux/Codespaces (perintah contoh di bawah).
- Browser modern untuk demo web statis.
- Node.js tersedia untuk pemeriksaan sintaks/parity skrip (opsional, untuk audit).

## Build dan jalankan C++17 (Codespaces)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
  src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp \
  -o k07_app

./k07_app
```

Program memuat `data/dataset_synthetic.csv` secara default (atau path CSV sebagai argumen pertama).

## Pengujian aktual

Perintah yang dijalankan pada tahap audit ini:

```bash
# Build aplikasi
g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp -o /tmp/opencode/k07s12/k07_app

# Smoke test aplikasi (ranking lalu keluar)
printf '6\n0\n' | /tmp/opencode/k07s12/k07_app

# Regresi tahap 10
g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp tests/test_stage10.cpp -o /tmp/opencode/k07s12/stage10_tests
/tmp/opencode/k07s12/stage10_tests data/dataset_synthetic.csv

# Parity C++ vs JS
node --check web/app.js
# (kompilasi & run harness parity C++ dan JS; lihat TEST_PARITY.md)
```

Hasil aktual:

| Pengujian | Hasil | Bukti ringkas |
|---|---|---|
| Build `k07_app` (g++ C++17, Wall/Wextra/pedantic) | PASS | build keluar 0 |
| Smoke test menu 6 (ranking) + keluar | PASS | top-1 R011 S=82.36, 30 record VALID, exit normal |
| Regresi `test_stage10.cpp` | PASS | `158/158 PASS, 0 FAIL` |
| Sintaks `web/app.js` (`node --check`) | PASS | keluar 0 |
| Parity C++ vs web JS (5 vektor) | PASS | `PARITY_OK` (lihat `TEST_PARITY.md`) |

Pengujian yang tidak dijalankan pada sesi ini: uji browser visual manual penuh (NOT RUN). Verifikasi parity numerik C++ vs JS sudah dijalankan via Node.

## Struktur folder

```text
.
├── 00_README.md ... 12_dokumentasi_demo_audit.md  # instruksi tahap
├── AGENTS.md / PROJECT_SPEC.md / PROGRESS.md
├── src/                    # implementasi utama C++17
├── tests/                  # test tahap 04-10
├── tools/                  # generator/validator C++17
├── data/dataset_synthetic.csv
├── docs/                   # laporan teknis, desain, test log, dan salinan web untuk Pages
├── web/                    # sumber demo web statis
├── TEST_PARITY.md
├── WEB_DEMO_URL.txt
└── README.md
```

## Demo web (GitHub Pages)

- Sumber: `web/index.html`, `web/style.css`, `web/app.js`.
- Salinan Pages: `docs/index.html`, `docs/style.css`, `docs/app.js`.
- URL demo: lihat `WEB_DEMO_URL.txt`. **Status saat ini: NOT VERIFIED / belum dipublikasikan** (tidak ada persetujuan publikasi dan belum ada verifikasi URL tanpa login).
- Batas: GitHub Pages hanya meng-host file statis. Browser menjalankan HTML/CSS/JavaScript, bukan binary C++17. Untuk audit algoritma utama, jalankan C++17 di Codespaces.

Cara dosen mencoba (setelah URL terverifikasi):
1. Buka URL pada `WEB_DEMO_URL.txt`.
2. Coba lihat 30 data, hitung skor/ranking, cari `cendana`/`R011`, tambah data VALID, dan uji contoh INVALID/DATA_INCOMPLETE.

## Cara memakai dataset

- Default: `./k07_app` memuat `data/dataset_synthetic.csv`.
- Muat file lain: `./k07_app path/ke/file.csv`.
- Format CSV: 10 kolom (`id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed`).
- Baris rusak/di luar domain/duplikat ID (case-insensitive) ditolak; muat bersifat transaksional (data lama tidak diganti bila ada masalah).

## Pemetaan enam materi RPS

| Materi | Lokasi bukti (C++) | Bukti fungsi |
|---|---|---|
| Sorting manual (Selection Sort) | `src/ranking.cpp` (`selectionSortRanking`, `buildRanking`) | Ranking S↓, tie-break M1↓, M2↓, ID↑ |
| Searching manual (Linear Search) | `src/search.cpp` (`linearSearchByKeyword`, `linearSearchById/Name`) | Cari ID/nama case-insensitive |
| Pointer | `src/linked_list.h/.cpp`, `src/ranking.cpp` | Node `next`, traversal pointer, ranking memakai `vector<Node*>` |
| Linked List manual | `src/linked_list.h/.cpp` | `append/prepend/find/update/remove/clear`, head/tail/count |
| Stack LIFO manual | `src/action_history.h/.cpp` | `ActionStack` push/pop/peek, undo aksi, riwayat menu |
| Call Stack | `src/main.cpp` → `printDetailedRanking`/`buildRanking` → `selectionSortRanking` → `rankingPrecedes`; `computeAllScores` → `computeM1`/`computeM2` | Pemanggilan fungsi bertingkat nyata (juga dibuktikan tahap 05 dengan gdb) |

## Troubleshooting

- **Build gagal**: pastikan perintah dijalankan dari root repo dan memakai `g++ -std=c++17`.
- **CSV gagal dimuat**: cek header 10 kolom, ID unik (case-insensitive), domain nilai (jarak/waktu/frekuensi/kapasitas > 0, kemacetan 0–4, penumpang >= 0).
- **Ada DATA_INCOMPLETE/INVALID**: record tetap tampil tetapi tidak dihitung/ranking; perbaiki nilai atau hapus record.
- **Demo web tidak sinkron**: jalankan ulang parity check sesuai `TEST_PARITY.md`.
- **Pages belum aktif**: status harus dicatat jujur (`NOT VERIFIED`/`DEPLOY_BLOCKED`), jangan mengarang URL.

## Batasan

- Data sintetis untuk simulasi akademik; bukan data nyata.
- Target okupansi 70% asumsi simulasi, bukan standar transportasi resmi.
- Demo web bukan eksekusi binary C++17.
- Tidak ada layanan berbayar, token, API key, atau data pribadi dalam repository.
