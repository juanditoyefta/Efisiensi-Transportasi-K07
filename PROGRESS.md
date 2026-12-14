# PROGRESS — K07 Efisiensi Transportasi Publik

Diperbarui: 14 Desember 2026. Kerjakan satu tahap per waktu sesuai `01`–`12`.

## Status 12 tahap

| Tahap | Judul | Status | Bukti/catatan |
|---|---|---|---|
| 01 | Analisis kebutuhan dan spesifikasi | **PASS** | `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md` dibuat; tanpa coding fitur. |
| 02 | Desain IPO dan flowchart | **PASS** | `docs/design.md` dibuat; 6 flowchart Mermaid; tanpa source code. |
| 03 | Generator 30 data (C++17) | **PASS** | `tools/generate_data.cpp`, `data/dataset_synthetic.csv`, `docs/data_dictionary.md`; build bersih dan 30 record tervalidasi. |
| 04 | Pointer, linked list, CRUD | **PASS** | `src/candidate.*`, `src/linked_list.*`, `src/csv_loader.*`, `src/main.cpp`, `tests/test_stage04.cpp`, `docs/stage04_pointer_linked_list.md`, `docs/stage04_test_log.md`; 75/75 PASS + ASan bersih. |
| 05 | Sort, search, call stack | **PASS** | `src/ranking.*`, `src/search.*`, `tests/test_stage05.cpp`, `docs/algorithm_notes.md`, `docs/stage05_test_log.md`; 36/36 PASS + ASan bersih + backtrace gdb. |
| 06 | Implementasi M1 | **PASS** | `src/m1.h`, `src/m1.cpp`, `tests/test_stage06.cpp`, `docs/m1_method.md`; 53/53 PASS + ASan bersih; regresi 04 75/75 dan 05 36/36. |
| 07 | Implementasi M2 | **PASS** | `src/m2.h`, `src/m2.cpp`, `tests/test_stage07.cpp`, `docs/m2_method.md`; 54/54 PASS + ASan bersih; regresi 04 75/75, 05 36/36, 06 53/53. |
| 08 | Integrasi menu dan ranking | **PASS** | `src/scoring.*`, `src/main.cpp`, `tests/test_stage08.cpp`; 31/31 PASS + ASan bersih; regresi 04 75/75, 05 36/36, 06 53/53, 07 54/54; menu end-to-end 30 record. |
| 09 | Stack dan file handling | **PASS** | `src/action_history.*`, `src/csv_loader.*`, `src/main.cpp`, `tests/test_stage09.cpp`, `docs/stage09_stack_filehandling.md`; 63/63 PASS + ASan/UBSan bersih; regresi 04–08 PASS; round-trip 30 record. |
| 10 | Pengujian | **PASS** | `tests/test_stage10.cpp`, `docs/stage10_test_plan.md`; 158/158 PASS + ASan/UBSan bersih; regresi 04–09 PASS; defect D1 dan D2 diperbaiki. |
| 11 | Validasi dan sensitivitas | **PASS** | `tools/validate_stage11.cpp`, `docs/validation_report.md`; 29/29 PASS + ASan/UBSan bersih; uji negatif exit 1. |
| 12 | Dokumentasi, demo, audit | **PERSIAPAN SELESAI / PUBLISH BLOCKED** | Artefak lokal siap: `web/`+`docs/` demo statis, `README.md`, `docs/laporan_teknis.md`, `docs/panduan_demo.md`, `TEST_PARITY.md`, `WEB_DEMO_URL.txt` (NOT VERIFIED). Build+smoke+regresi+parity PASS. Belum ada persetujuan push/publikasi. |

## Tahap 01 — Analisis kebutuhan dan spesifikasi (selesai)

- Dokumen sumber pembagian kelompok dan workbook data dictionary **tidak tersedia** di repository.
  Spesifikasi K07 dari prompt dipakai apa adanya; tidak ada isi workbook yang dikarang.
  Field/rentang/domain validasi dan himpunan normalisasi ditandai **ASUMSI SEMENTARA** di `PROJECT_SPEC.md`
  dan harus dikonfirmasi sebelum simulasi.
- Bobot/formula tidak diubah: M1 (35/40/25), M2 (50/30/20), `S = 0.50·M1 + 0.50·M2`.
- Status record `VALID` / `DATA_INCOMPLETE` / `INVALID` didefinisikan; hanya `VALID` dihitung dan diranking.
- Belum ada source code / fitur yang diimplementasikan pada tahap ini.
- Tidak ada perintah build/run (belum ada source). Tidak ada `git push`.
- **Revisi asumsi (14 Desember 2026):** `penumpang_aktual > kapasitas_penumpang` (okupansi > 100%)
  **tetap `VALID`**, karena rumus `max(0, 100 - abs(okupansi - 70) * 100 / 70)` sudah menanganinya
  (skor turun, tidak negatif). Sebelumnya draft menandainya `INVALID`; koreksi diterapkan di
  `PROJECT_SPEC.md` Bagian 10. `docs/design.md` belum ada sehingga tidak ada file itu yang diubah.
  Bobot/formula tidak berubah; tanpa source code; tanpa `git push`.

## Tahap 02 — Desain IPO dan flowchart (selesai)

- `docs/design.md` dibuat: IPO keseluruhan dan per modul M1/M2, pseudocode desain, struktur data
  `Candidate` dan `Node`, penjelasan pointer/linked list, menu, validasi, error handling, aturan ranking,
  serta analisis kompleksitas (Selection Sort O(n²), Linear Search O(n), traversal list O(n),
  push/pop/peek stack O(1)).
- Enam flowchart Mermaid: alur utama, input/validasi, hitung skor, sorting/ranking, searching, penyimpanan.
- Konsisten dengan revisi `PROJECT_SPEC.md`: `penumpang_aktual > kapasitas` tetap VALID.
- Bobot/formula tidak diubah. Tidak ada source code aplikasi, build/test, atau `git push`.
- **Revisi desain (14 Desember 2026):** (1) `muat_file` memakai struktur sementara dan hanya mengganti
  dataset jika semua baris berhasil diparse dan VALID; jika tidak, data lama tetap dan nomor baris
  bermasalah dilaporkan; flowchart 8.6 disesuaikan. (2) Menu ranking selalu memanggil `hitung_semua_skor`
  lebih dulu. (3) Flowchart 8.2 dibedakan: tidak dapat diparse = `DATA_INCOMPLETE`, di luar domain = `INVALID`.
  (4) Pseudocode alur utama ditambah cabang tambah, ubah, dan hapus. Tanpa source code; tanpa `git push`.

## Tahap 03 — Generator 30 data sintetis C++17 (selesai)

- File dibuat: `tools/generate_data.cpp` (C++17, `<random>`, `<vector>`, `<fstream>`, `<iomanip>`,
  `<string>`), `data/dataset_synthetic.csv`, `docs/data_dictionary.md`.
- Fitur generator: tepat 30 record, ID unik `R001`–`R030`, seed default `42`, 6 arketipe skenario,
  hubungan jarak–kecepatan–kemacetan–waktu, kapasitas/okupansi per jenis layanan, frekuensi turun
  pada jarak panjang. `penumpang_aktual` bervariasi dan **10 record di atas kapasitas** (tetap VALID).
- Fixture edge case: kemacetan level 0 dan 4 dijamin ada; pasangan `R005`/`R023` identik untuk tie-break.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
$ ./generate_data
Dataset dibuat: data/dataset_synthetic.csv
Jumlah record: 30
Seed: 42
Data origin: SYNTHETIC
Over capacity: 10
Congestion level 0-4: 2 6 10 8 4
Jarak km min/max: 4.9 / 78.6
Waktu menit min/max: 20.5 / 113.2
```

**Validasi CSV (aktual):**
- `wc -l` = 31 baris (1 header + 30 data) → tepat 30 record.
- ID duplikat: tidak ada (`cut | sort | uniq -d` kosong).
- `domain_out_of_range=0`, `unique_ids=30`, `origin=SYNTHETIC count=30`, `seed=42 count=30`.
- `over_capacity=10`, okupansi 65–75% = 13 record, kemacetan 0/1/2/3/4 = 2/6/10/8/4.
- `R005` dan `R023` memiliki metrik identik (24.6, 73.1, 2, 74, 50, 11).
- Binary `generate_data` dihapus setelah uji agar tidak menjadi artefak build di repository.
- Tidak ada `git push`; tahap 04 belum dikerjakan.

## Tahap 04 — Pointer, linked list manual, dan CRUD (selesai)

- File dibuat: `src/candidate.h`, `src/candidate.cpp`, `src/linked_list.h`, `src/linked_list.cpp`,
  `src/csv_loader.h`, `src/csv_loader.cpp`, `src/main.cpp`, `tests/test_stage04.cpp`,
  `docs/stage04_pointer_linked_list.md`, `docs/stage04_test_log.md`.
- `Candidate` memuat field sesuai spesifikasi K07 + metadata `data_origin`/`seed`, penanda `has*`,
  status `VALID`/`DATA_INCOMPLETE`/`INVALID`, dan alasan status. `penumpang_aktual > kapasitas`
  tetap `VALID` sesuai revisi `PROJECT_SPEC.md`.
- `LinkedList` manual dengan `head`, `tail`, `next`, `count`: append, prepend, findById, updateById,
  removeById, removeHead, removeTail, clear, print, printPointers. Copy dihapus; move memindahkan
  kepemilikan; destructor memanggil `clear()`.
- CRUD console: tampil, tambah, ubah, hapus, cari, jumlah node, peta pointer, muat ulang CSV,
  kosongkan list, keluar. ID duplikat dan record non-VALID ditolak; ID tidak ditemukan diberi pesan.
- Muat CSV bersifat atomik: baris gagal parse/di luar domain/dobel ID dilaporkan dengan nomor baris;
  jika ada masalah, data lama tidak diubah dan tidak ada record parsial yang dimasukkan.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/main.cpp -o app
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp tests/test_stage04.cpp -o stage04_tests
$ ./stage04_tests
Ringkasan: 75/75 PASS, 0 FAIL
$ echo $?
0
```

- Build bersih tanpa warning; uji mencakup validasi, list kosong/satu/banyak node, ID duplikat,
  ID tidak ditemukan, hapus awal/tengah/akhir, move/clear, pemuatan 30 record, dan kegagalan atomik
  (gagal parse, domain invalid, ID duplikat, file hilang).
- AddressSanitizer + UndefinedBehaviorSanitizer: `75/75 PASS`, exit `0`, tanpa leak/double free/UB.
- Smoke test `app`: muat 30 record, tambah `R900`, cari, hapus, kosongkan, muat ulang default
  kembali 30 record, keluar dengan exit `0`.
- Binary `app`, `stage04_tests`, `stage04_tests_asan` dihapus setelah uji.
- Tidak ada `git push`; tahap 05 belum dikerjakan.

## Tahap 05 — Sorting manual, searching manual, dan Call Stack (selesai)

- File dibuat: `src/ranking.h`, `src/ranking.cpp`, `src/search.h`, `src/search.cpp`,
  `tests/test_stage05.cpp`, `docs/algorithm_notes.md`, `docs/stage05_test_log.md`.
- File diubah: `src/candidate.h` (menambah field skor `m1`, `m2`, `s` untuk tie-break),
  `src/main.cpp` (opsi menu 10 ranking, 11 pencarian ID/nama; alur fungsi bertingkat nyata).
- Selection Sort manual (`selectionSortRanking`, `src/ranking.cpp:22`) mengurutkan referensi
  `Node*`; hanya record `VALID` yang masuk ranking. Tukar pointer = memindahkan record utuh;
  master linked list tidak berubah. Tie-break: S menurun → M1 menurun → M2 menurun → `id_rute`
  menaik (sesuai `docs/design.md` Bagian 7; refinement M2 dari desain proyek).
- Linear Search manual (`linearSearchById`, `linearSearchByName`, `linearSearchByKeyword`)
  untuk ID (case-insensitive) dan nama (substring case-insensitive). Tanpa STL sort/find.
- Call Stack runtime nyata `main → printRanking → buildRanking → selectionSortRanking →
  rankingPrecedes`, dibuktikan dengan backtrace gdb; tidak ada struktur `CallStack` buatan.
- Batas tahap dijaga: skor `m1/m2/s` belum dihitung (tahap 06–07); test mengisi skor terkontrol
  untuk membuktikan algoritma. Integrasi skor akhir ke menu penuh tetap tahap 08.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/ranking.cpp src/search.cpp src/main.cpp -o app
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/ranking.cpp src/search.cpp tests/test_stage05.cpp -o stage05_tests
$ ./stage05_tests
Ringkasan: 36/36 PASS, 0 FAIL
$ echo $?
0
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/ranking.cpp src/search.cpp tests/test_stage05.cpp -o stage05_tests_asan && ./stage05_tests_asan
Ringkasan: 36/36 PASS, 0 FAIL
```

- Build tanpa warning; ASan+UBSan bersih (exit 0). Regresi Tahap 04 tetap `75/75 PASS`.
- Smoke test `app`: muat 30 record, ranking (skor 0.00 karena M1/M2 tahap 06–07), cari
  "cendana" ditemukan 1, cari "zzz" tidak ditemukan, keluar exit 0.
- Bukti Call Stack: `gdb` backtrace `#0 rankingPrecedes ← #1 selectionSortRanking ←
  #2 buildRanking ← #3 printRanking ← #4 main`.
- Binary `app`, `stage05_tests`, `stage05_tests_asan`, `stage04_tests` dihapus setelah uji.
- Tidak ada `git push`; tahap 06 belum dikerjakan.

## Tahap 06 — Implementasi M1 (selesai)

- File dibuat: `src/m1.h`, `src/m1.cpp`, `tests/test_stage06.cpp`, `docs/m1_method.md`.
- File diubah: `src/candidate.h` (menambah `scoreJarak`, `scoreWaktu`, `scoreKemacetan`).
- M1 memakai bobot tetap 35/40/25 dan `min`/`max` hanya dari record `VALID`.
  `costScore` (COST min–maks) dan `ordinalCostScore` (level 0–4 → 100/75/50/25/0) terpisah
  dan mudah diuji. `max==min` → skor 50 dan alasannya dicatat pada pesan hasil. Level kemacetan
  tak dikenal ditolak dengan pesan eksplisit (bukan angka default).
- Skor indikator dan M1 disimpan `double` tanpa pembulatan; `printM1Table` menampilkan 2 desimal.
  Record `DATA_INCOMPLETE`/`INVALID` tidak dihitung dan tidak memengaruhi normalisasi.
- Batas tahap dijaga: M2/S dan integrasi menu penuh belum dikerjakan (tahap 07–08).

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp src/ranking.cpp src/search.cpp src/main.cpp -o app
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp tests/test_stage06.cpp -o stage06_tests
$ ./stage06_tests
Ringkasan: 53/53 PASS, 0 FAIL
$ echo $?
0
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp tests/test_stage06.cpp -o stage06_tests_asan && ./stage06_tests_asan
Ringkasan: 53/53 PASS, 0 FAIL
ASAN_EXIT:0
$ g++ ... tests/test_stage05.cpp ... -> Ringkasan: 36/36 PASS, 0 FAIL
$ g++ ... tests/test_stage04.cpp ... -> Ringkasan: 75/75 PASS, 0 FAIL
```

- Build bersih tanpa warning; uji mencakup bobot 100%, nilai minimum/maksimum/tengah, `max==min`,
  rentang terbalik, batas ordinal 0–4 dan level tak dikenal, list kosong, record non-VALID,
  dataset nyata 30 record, serta contoh hitung manual.
- Contoh manual R001 (seed 42): jarak 10.4 km, waktu 46.0 menit, kemacetan 4; rentang jarak
  4.9–78.6 dan waktu 20.5–113.2 →
  `skor_jarak=92.5373134328`, `skor_waktu=72.4919093851`, `skor_kemacetan=0`,
  `M1=0.35·92.5373+0.40·72.4919+0=61.3848` → tampil **61.38**.
- Binary `app`, `stage04_tests`, `stage05_tests`, `stage06_tests`, `stage06_tests_asan`
  dihapus setelah uji. Tidak ada `git push`; tahap 07 belum dikerjakan.

## Tahap 07 — Implementasi M2 (selesai)

- File dibuat: `src/m2.h`, `src/m2.cpp`, `tests/test_stage07.cpp`, `docs/m2_method.md`.
- File diubah: `src/candidate.h` (menambah `okupansiPersen`, `scoreKapasitas`, `scoreOkupansi`,
  `scoreFrekuensi`).
- M2 memakai bobot tetap 50/30/20. `benefitScore` (BENEFIT min–maks) untuk kapasitas dan frekuensi,
  `occupancyPercent` untuk `penumpang/kapasitas×100`, dan `occupancyScore` untuk target 70%
  (`max(0, 100 − abs(okupansi−70)×100/70)`, dibatasi 0..100) dipisah dan mudah diuji.
  `min`/`max` hanya dari record `VALID`; `max==min` → skor 50 dan alasannya dicatat.
  Pembagian nol dicegah: `occupancyPercent` menolak `kapasitas <= 0`. Skor indikator dan M2 disimpan
  `double` tanpa pembulatan; `printM2Table` menampilkan 2 desimal.
- Batas tahap dijaga: skor akhir `S`, integrasi menu penuh, dan ranking berbasis M1+M2 belum
  dikerjakan (tahap 08). `src/main.cpp` belum memuat `m2`.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m2.cpp tests/test_stage07.cpp -o stage07_tests
$ ./stage07_tests
Ringkasan: 54/54 PASS, 0 FAIL
$ echo $?
0
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m2.cpp tests/test_stage07.cpp -o stage07_tests_asan && ./stage07_tests_asan
Ringkasan: 54/54 PASS, 0 FAIL
ASAN_EXIT:0
$ g++ ... tests/test_stage04.cpp ... -> Ringkasan: 75/75 PASS, 0 FAIL
$ g++ ... tests/test_stage05.cpp ... -> Ringkasan: 36/36 PASS, 0 FAIL
$ g++ ... tests/test_stage06.cpp ... -> Ringkasan: 53/53 PASS, 0 FAIL
```

- Build bersih tanpa warning; uji mencakup bobot 100%, BENEFIT min/maks/tengah, `max==min`,
  rentang terbalik, nilai non-finite, okupansi normal/0/kapasitas nol/negatif, target 70%,
  clamp 0..100, list kosong, record non-VALID, pembagian nol, dataset nyata 30 record, dan
  contoh hitung manual.
- Contoh manual R001 (seed 42): kapasitas 58, penumpang 64, frekuensi 13; rentang kapasitas
  15–87 dan frekuensi 1–21 →
  `okupansi=110.3448275862`, `skor_kapasitas=59.7222222222`,
  `skor_okupansi=42.3645320197`, `skor_frekuensi=60`,
  `M2=0.50·59.7222+0.30·42.3645+0.20·60=54.5705` → tampil **54.57**.
- Binary uji dijalankan dari `/tmp/opencode`; tidak ada artefak build di repository. Tidak ada
  `git push`; tahap 08 belum dikerjakan.

## Tahap 08 — Integrasi M1/M2, skor akhir, dan menu (selesai)

- File dibuat: `src/scoring.h`, `src/scoring.cpp`, `tests/test_stage08.cpp`.
- File diubah: `src/main.cpp` (menu terintegrasi: tampil, tambah, ubah, hapus, hitung skor, ranking,
  cari, muat CSV, riwayat, simpan, jumlah node/peta pointer, keluar).
- `scoring` mengagregasi `S = 0.50·M1 + 0.50·M2` setelah `computeM1` dan `computeM2` berhasil.
  `computeAllScores` **menghitung ulang** M1/M2 lalu S setiap kali dipanggil, sehingga menu ranking
  selalu menyegarkan skor sebelum Selection Sort manual. Record `DATA_INCOMPLETE`/`INVALID`
  dipaksa `m1=m2=s=0`, tidak masuk ranking, dan alasannya ditampilkan lewat `printExcludedReasons`.
- Tampilan menghitung skor: tabel komponen (skor jarak/waktu/kemacetan, M1, okupansi, skor
  kapasitas/okupansi/frekuensi, M2, S) 2 desimal. Ranking detail menampilkan peringkat + komponen + S.
- Input divalidasi: pilihan nonangka, pilihan di luar menu, kata kunci kosong, list kosong, dan EOF
  diberi pesan tanpa crash/infinite loop. Menu `riwayat` dan `simpan` hanya menampilkan penanda
  "tahap 09" agar tidak melampaui batas tahap; `muat` memakai loader CSV yang sudah ada.
- Batas tahap dijaga: stack LIFO manual dan file handling penuh (simpan/undo) tetap tahap 09.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp -o app
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/scoring.cpp tests/test_stage08.cpp -o stage08_tests
$ ./stage08_tests
Ringkasan: 31/31 PASS, 0 FAIL
$ echo $?
0
$ g++ ... -fsanitize=address,undefined ... tests/test_stage08.cpp ... && ./stage08_tests_asan
Ringkasan: 31/31 PASS, 0 FAIL
ASAN_EXIT:0
$ g++ ... tests/test_stage04.cpp ... -> Ringkasan: 75/75 PASS, 0 FAIL
$ g++ ... tests/test_stage05.cpp ... -> Ringkasan: 36/36 PASS, 0 FAIL
$ g++ ... tests/test_stage06.cpp ... -> Ringkasan: 53/53 PASS, 0 FAIL
$ g++ ... tests/test_stage07.cpp ... -> Ringkasan: 54/54 PASS, 0 FAIL
```

- End-to-end `app` (dataset 30 record, input menu skrip):
  - Options 6 (ranking) dan 5 (hitung skor) berhasil; ranking memuncaki `R011` dengan S `82.36`.
  - Option 7 cari "cendana" menemukan 1; kata kunci kosong ditolak dengan pesan informatif.
  - Pilihan `abc` → "Pilihan tidak valid"; pilihan `999` → "Pilihan di luar menu".
  - EOF tanpa input → "EOF terdeteksi, keluar." exit `0`.
  - File dataset tidak ada → list kosong; hitung/ranking memberi "Tidak ada record VALID..." exit `0`.
  - Tambah `R900` → ranking menyertakan R900 dengan skor; hapus `R900` → ranking tidak lagi memuatnya.
- Contoh skor akhir R001 (seed 42): `M1=61.3848234555`, `M2=54.5704707170` →
  `S=0.50·61.3848234555 + 0.50·54.5704707170 = 57.9776470862` → tampil **57.98**.
- Binary `app`/test dijalankan dari `/tmp/opencode`; tidak ada artefak build di repository.
  Tidak ada `git push`; tahap 09 belum dikerjakan.

## Tahap 09 — Stack dan file handling (selesai)

- File dibuat: `src/action_history.h`, `src/action_history.cpp`, `tests/test_stage09.cpp`,
  `docs/stage09_stack_filehandling.md`.
- File diubah: `src/csv_loader.h`, `src/csv_loader.cpp`, `src/main.cpp`.
- `ActionStack` manual (node + `top`, kapasitas 100, `push`/`pop`/`peek`/`isEmpty`/`isFull`/`clear`)
  mencatat snapshot sebelum aksi tambah/ubah/hapus/muat. Menu 9 menampilkan riwayat LIFO; menu 12
  melakukan undo dari aksi terbaru. Tidak memakai `std::stack`.
- Save CSV memakai header 10 kolom, escaping koma/kutip/CR/LF, dan file sementara lalu rename.
  Simpan ditolak bila list kosong atau ada record non-VALID sehingga file lama tidak rusak.
- Load CSV transaksional: header divalidasi, semua baris diparse ke struktur sementara, kutip rusak/
  kolom kurang/domain invalid/ID duplikat dilaporkan dengan nomor baris, dataset lama baru diganti
  jika seluruh baris valid. Round-trip 30 record identik, termasuk nama ber-koma dan ber-kutip.
- Perbedaan Stack aplikasi vs Call Stack runtime dijelaskan di
  `docs/stage09_stack_filehandling.md` Bagian 4: stack aplikasi adalah struktur heap eksplisit untuk
  riwayat/undo; Call Stack runtime adalah frame pemanggilan fungsi yang dikelola compiler/runtime.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp -o /tmp/opencode/k07_app_stage09
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp tests/test_stage09.cpp -o /tmp/opencode/k07_stage09_tests
$ /tmp/opencode/k07_stage09_tests
Ringkasan: 63/63 PASS, 0 FAIL
$ echo $?
0
$ ... -fsanitize=address,undefined tests/test_stage09.cpp ... && ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/k07_stage09_asan
Ringkasan: 63/63 PASS, 0 FAIL
ASAN_EXIT: 0
$ ... tests/test_stage04.cpp ... -> Ringkasan: 75/75 PASS, 0 FAIL
$ ... tests/test_stage05.cpp ... -> Ringkasan: 36/36 PASS, 0 FAIL
$ ... tests/test_stage06.cpp ... -> Ringkasan: 53/53 PASS, 0 FAIL
$ ... tests/test_stage07.cpp ... -> Ringkasan: 54/54 PASS, 0 FAIL
$ ... tests/test_stage08.cpp ... -> Ringkasan: 31/31 PASS, 0 FAIL
```

- Smoke test `app`: awal 30 record; tambah `R900` menjadi 31; riwayat `1/100` berisi `TAMBAH`;
  undo kembali 30; hapus `R900` setelah undo tidak ditemukan; simpan 30 record ke
  `/tmp/opencode/k07_stage09_app_saved.csv`; muat kembali 30; undo `MUAT` memulihkan 30 node;
  exit `0`. File simpan = 31 baris (header + 30 record). Build app dengan ASan/UBSan juga exit `0`.
- Binary/test berada di `/tmp/opencode`; tidak ada artefak build di repository.
  Tidak ada `git push`; tahap 10 belum dikerjakan.

## Tahap 10 — Pengujian (selesai)

- File dibuat: `tests/test_stage10.cpp`, `docs/stage10_test_plan.md`.
- File diubah: `src/csv_loader.cpp` (defect D1), `src/linked_list.cpp` (defect D2);
  `PROGRESS.md`.
- Test plan berisi 158 check ber-ID pada 10 kelompok: DS (dataset), VL (validasi),
  LL (linked list/pointer/CRUD), M1, M2, SC (skor akhir S), RK (sorting/ranking),
  SR (searching), ST (stack/undo), FL (simpan/muat). Harness memakai fungsi produksi
  yang sudah ada; exit `0` bila semua PASS.

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp tests/test_stage10.cpp -o /tmp/opencode/k07s10/stage10_tests
$ /tmp/opencode/k07s10/stage10_tests data/dataset_synthetic.csv
Ringkasan: 158/158 PASS, 0 FAIL
$ echo $?
0
$ ... -fsanitize=address,undefined tests/test_stage10.cpp ... && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/opencode/k07s10/stage10_asan data/dataset_synthetic.csv
Ringkasan: 158/158 PASS, 0 FAIL
ASAN_EXIT: 0
$ ... tests/test_stage04.cpp ... -> Ringkasan: 75/75 PASS, 0 FAIL
$ ... tests/test_stage05.cpp ... -> Ringkasan: 36/36 PASS, 0 FAIL
$ ... tests/test_stage06.cpp ... -> Ringkasan: 53/53 PASS, 0 FAIL
$ ... tests/test_stage07.cpp ... -> Ringkasan: 54/54 PASS, 0 FAIL
$ ... tests/test_stage08.cpp ... -> Ringkasan: 31/31 PASS, 0 FAIL
$ ... tests/test_stage09.cpp ... -> Ringkasan: 63/63 PASS, 0 FAIL
```

- Contoh manual terverifikasi: R001 `M1=61.3848234555`, `M2=54.5704707170`,
  `S=57.9776470862` (tampil 57.98); peringkat 1 `R011` dengan `S≈82.36`; tie `R005`
  sebelum `R023`.
- Dataset terverifikasi: 30 record, 30 ID unik, semua VALID, `SYNTHETIC`/`seed 42`,
  jarak 4.9–78.6, waktu 20.5–113.2, kapasitas 15–87, penumpang 10–68, frekuensi 1–21,
  kemacetan 2/6/10/8/4, 10 over-capacity tetap VALID.
- App end-to-end: muat 30, hitung skor, ranking (R011 82.36), cari `cendana`=1,
  `zzz`=0, `abc`/`999` ditolak informatif, exit 0; tambah `R900`→31, riwayat TAMBAH,
  undo→30, simpan 30 (31 baris file), muat 30, exit 0.
- ID beda kapitalisasi lewat menu: tambah `R900`→31; tambah `r900` ditolak
  (`id_rute duplikat r900`, tetap 31); cari `r900` menemukan 1; hapus via `r900`→30;
  exit 0.

**Defect ditemukan:**

- **D1 (DIPERBAIKI):** `saveListToCsv` menulis `jarak_km`/`waktu_tempuh_menit` dengan
  1 desimal sehingga nilai `double` seperti `12.345` hilang presisi saat round-trip.
  `formatDecimal` di `src/csv_loader.cpp` diganti memakai `std::to_chars` (round-trip
  terpendek) + fallback `max_digits10`. Bukti: FL-05 kini memulihkan `12.345`/`6.789`
  persis; FL-04 dan regresi 04–09 tetap PASS. Tanpa perubahan rumus/bobot.
- **D2 (DIPERBAIKI):** ID kini dianggap sama tanpa membedakan huruf besar/kecil pada
  tambah, ubah, hapus, cari, dan muat CSV. `src/linked_list.cpp` memakai helper `idsEqual`
  pada `findById`/`updateById`/`removeById` (append/prepend ikut), dan `src/csv_loader.cpp`
  memakai `lowerCopy` untuk deteksi duplikat. Bukti: LL-23..LL-28 dan FL-15 PASS;
  `r002` ditolak jika `R002` ada; `r900` dapat dicari/dihapus saat `R900` ada; regresi
  04–09 tetap PASS. Tanpa perubahan rumus/bobot.

- Binary/test berada di `/tmp/opencode/k07s10`; tidak ada artefak build di repository.
  Tidak ada `git push`; tahap 11 belum dikerjakan.

## Tahap 11 — Validasi dan sensitivitas (selesai)

- File dibuat: `tools/validate_stage11.cpp`, `docs/validation_report.md`.
- File diubah: `PROGRESS.md` (hanya status/dokumentasi; tidak ada perubahan bobot/formula).
- Validator C++17 memakai modul produksi yang sudah ada (`csv_loader`, `m1`, `m2`,
  `scoring`, `ranking`, `candidate`, `linked_list`). Pemeriksaan: header, tepat 30 record,
  ID unik (case-insensitive), tipe/field wajib, domain, status, konsistensi turunan
  (okupansi, skor indikator, M1/M2/S), normalisasi hanya VALID, `max==min`, rentang terbalik,
  pembagian nol, outlier IQR, dan sanity unit kecepatan.
- Statistik deskriptif (min/max/mean/median/Q1/Q3) untuk semua field dan M1/M2/S; frekuensi
  kategori kemacetan dan okupansi. Korelasi Pearson dihitung manual dan ditandai sebagai
  karakteristik data sintetis, bukan bukti empiris/kausal.
- Sensitivitas bobot dijalankan **terpisah** sebagai skenario what-if (7 skenario ditambah
  baseline); konstanta bobot baseline di `src/` tidak diubah. Peringkat 1 R011 stabil,
  Spearman ≥ 0.9079, pergeseran maksimum 11 peringkat pada skenario M1 kemacetan dominan.
- Sorting/median/peringkat pada validator diimplementasikan manual (tanpa `std::sort`/`std::find`).

**Perintah dan hasil aktual:**

```
$ g++ -std=c++17 -Wall -Wextra -pedantic tools/validate_stage11.cpp src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/scoring.cpp -o /tmp/opencode/k07s11/validate11
BUILD_EXIT:0
$ /tmp/opencode/k07s11/validate11 data/dataset_synthetic.csv
Ringkasan validasi: 29/29 PASS, 0 FAIL
RUN_EXIT:0
$ ... -fsanitize=address,undefined ... && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 /tmp/opencode/k07s11/validate11_asan data/dataset_synthetic.csv
ASAN_EXIT:0
Ringkasan validasi: 29/29 PASS, 0 FAIL
```

- Dataset: 30 record, 30 ID unik, semua VALID, SYNTHETIC/seed 42, 10 over-capacity tetap VALID.
- Statistik utama: `jarak` 4.9–78.6 km, `waktu` 20.5–113.2 menit, `kapasitas` 15–87,
  `frekuensi` 1–21; okupansi 36.36–126.67%. Skor S min/max/mean/median =
  46.725369 / 82.356669 / 62.031445 / 59.992084; top-1 R011 (82.36).
- Korelasi sintetis: jarak~waktu r=0.831266, jarak~frekuensi r=-0.741981,
  kemacetan~waktu r=-0.385145.
- Outlier IQR: jarak R004/R010/R016/R022/R028, waktu R010, frekuensi R004/R022;
  kecepatan implisit 9.97–52.55 km/jam (tanpa indikasi salah unit).
- Sensitivitas: semua skenario top-1 R011, Spearman 0.907898–1.000000.
- Tindak lanjut korelasi negatif kemacetan~waktu (r=-0.385145): `kemacetan~jarak`
  r=-0.597275 dan `kemacetan~kecepatan_implisit` r=-0.707513; efek komposisi karena
  rute macet cenderung pendek dan jarak mendominasi waktu. Penjelasan aktual ditambahkan
  di `docs/validation_report.md` Bagian 6.1. Dataset/bobot/formula tidak diubah.
- Uji negatif: dataset 29 record → exit 1 (2 FAIL); jarak -10.4 → exit 1 (6 FAIL).
- Binary/log berada di `/tmp/opencode/k07s11`; tidak ada artefak build di repository.
  Tidak ada `git push`; tahap 12 belum dikerjakan.

## Kendala & keputusan
- Riwayat: 13 Desember 2026 — sempat FULL STOP karena Big Pickle "Free limit reached"; tidak subscribe dan tidak ganti model. Pada 14 Desember 2026 tahap 01 dikerjakan dengan Big Pickle.
- `PUBLISH_BLOCKED`: belum ada persetujuan eksplisit untuk push/publikasi, dan belum ada permintaan push.
- Tahap 11 selesai dan teruji (validator 29/29 PASS + ASan/UBSan bersih; uji negatif exit 1);
  tahap 12 menunggu instruksi terpisah (belum dikerjakan).

## Larangan yang dipatuhi
- Hanya Big Pickle/OpenCode; tanpa fallback; hanya layanan gratis.
- Tanpa `std::sort`, `std::find`, `std::list`, `std::stack` sebagai pengganti implementasi manual.
- Tanpa secret/kredensial di repository; dataset sintetis.

Tahap 12: BELUM SELESAI. FULL STOP karena Big Pickle "Free usage exceeded".
Folder web/ sudah mulai dibuat, belum diuji dan belum dipublikasikan.
Tidak subscribe, tidak ganti model.
## Tahap 12 — Dokumentasi, demo, audit (persiapan lokal)

- File dibuat/diubah: `web/index.html`, `web/style.css`, `web/app.js`, `docs/index.html`, `docs/style.css`, `docs/app.js` (salinan Pages), `README.md`, `docs/laporan_teknis.md`, `docs/panduan_demo.md`, `TEST_PARITY.md`, `WEB_DEMO_URL.txt`, `PROGRESS.md`.
- Demo web statis menyediakan: 30 data sintetis bawaan, validasi DATA_INCOMPLETE/INVALID, hitung M1/M2/S, ranking, pencarian ID/nama, riwayat aksi stack LIFO (undo), muat/unduh CSV. Batas dicantumkan: bukan eksekusi binary C++17.

**Perintah & hasil aktual (14 Desember 2026):**

```bash
$ g++ --version | head -1
g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
$ node --version
v24.22.2
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp -o /tmp/opencode/k07s12/k07_app
BUILD_APP_EXIT:0
$ printf '6\n0\n' | /tmp/opencode/k07s12/k07_app > /tmp/opencode/k07s12/app_ranking.txt
# top-1: R011 Koridor Sawo S=82.36; 30 record VALID; tidak ada DATA_INCOMPLETE/INVALID
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp tests/test_stage10.cpp -o /tmp/opencode/k07s12/stage10_tests
$ /tmp/opencode/k07s12/stage10_tests data/dataset_synthetic.csv | tail -n 2
Ringkasan: 158/158 PASS, 0 FAIL
$ node --check web/app.js
NODE_CHECK_EXIT:0
# Parity harness C++ vs web/app.js (5+ vektor, toleransi 1e-9): PARITY_OK
# Vektor: load 30, skor R001/R005/R010/R011/R023, ranking top-1 R011, tie R005<R023, search cendana=1/zzz=0, INVALID/DATA_INCOMPLETE.
```

- Audit secret/data pribadi (pola token/password/secret/api key/private key): hanya istilah kebijakan pada dokumen/instruksi; tidak ada kredensial nyata. Dataset sintetis.
- `WEB_DEMO_URL.txt`: NOT VERIFIED (belum deploy/tes tanpa login).
- Git status: ada perubahan lokal belum di-commit/push (menunggu persetujuan).
- **PUBLISH_BLOCKED / AUTH menunggu keputusan**: belum ada persetujuan eksplisit untuk publikasi public + GitHub Pages, dan belum ada perintah push. Tidak ada `git push`, tidak mengubah visibility, tidak mengaktifkan Pages.

**Belum dijalankan / butuh tindakan pengguna:**
- Persetujuan eksplisit publikasi: "Saya menyetujui repository kelompok ini dipublikasikan secara public dan demo diterbitkan melalui GitHub Pages. Saya sudah memeriksa bahwa tidak ada data pribadi, token, password, API key, atau secret."
- Setelah persetujuan: commit/push, aktifkan GitHub Pages (folder `docs/` pada branch `main`), verifikasi URL tanpa login, lalu isi `WEB_DEMO_URL.txt`.
- Uji browser visual manual: NOT RUN.
