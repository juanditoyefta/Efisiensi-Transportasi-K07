# Laporan Teknis — K07 Efisiensi Transportasi Publik

## 1. Masalah

Penilaian efisiensi rute transportasi publik perlu dilakukan konsisten dari dua sisi: M1 (rute: jarak, waktu, kemacetan) dan M2 (kapasitas: kapasitas kendaraan, okupansi, frekuensi). Aplikasi ini menyediakan simulasi berbasis data sintetis agar perhitungan, ranking, dan penanganan data dapat diaudit.

## 2. Kebutuhan

- C++17 console, `g++`, standard library.
- Tepat 30 record sintetis fiktif, seed 42.
- Bobot tetap: M1 (35/40/25), M2 (50/30/20), `S = 0.50*M1 + 0.50*M2`.
- Status: `VALID`, `DATA_INCOMPLETE`, `INVALID`; hanya VALID dihitung/ranking.
- Enam materi RPS: sorting manual, searching manual, pointer, linked list manual, stack LIFO manual, call stack.

## 3. Desain (IPO/flowchart)

Detail desain ada di `docs/design.md` (IPO keseluruhan/per modul, pseudocode, 6 flowchart Mermaid, analisis kompleksitas). Ringkasan:

- Input: 30 record CSV sintetis + perintah menu.
- Proses: load/validasi -> hitung M1/M2/S -> ranking Selection Sort -> pencarian Linear Search -> riwayat stack -> simpan/muat CSV.
- Output: tabel data, skor, ranking, hasil pencarian, riwayat, status.

## 4. Struktur data

- `Candidate` (`src/candidate.h`): field rute, status/alasan, skor komponen, M1/M2/S.
- `Node` + `LinkedList` manual (`src/linked_list.h/.cpp`): singly linked list dengan `head/tail/count/next`.
- `ActionStack` manual (`src/action_history.h/.cpp`): stack LIFO snapshot untuk undo.
- `vector<Node*>` sementara untuk ranking (tidak mengubah list utama).

## 5. Formula

- COST: `100*(max-x)/(max-min)`; jika `max==min` -> 50.
- BENEFIT: `100*(x-min)/(max-min)`; jika `max==min` -> 50.
- Kemacetan (ordinal COST): 0->100,1->75,2->50,3->25,4->0.
- Okupansi: `penumpang/kapasitas*100`; skor = clamp(`100 - abs(okupansi-70)*100/70`, 0..100). Target 70% = asumsi simulasi.
- `M1 = 0.35*skor_jarak + 0.40*skor_waktu + 0.25*skor_kemacetan`.
- `M2 = 0.50*skor_kapasitas + 0.30*skor_okupansi + 0.20*skor_frekuensi`.
- `S = 0.50*M1 + 0.50*M2`.
- Presisi internal `double`; tampilan 2 desimal.

## 6. Generator data

`tools/generate_data.cpp` (C++17, `<random>`) menghasilkan `data/dataset_synthetic.csv` (30 baris data + header), seed default 42, ID R001-R030, `SYNTHETIC`, distribusi kemacetan 0-4 = 2/6/10/8/4, 10 kasus over-capacity (tetap VALID), pasangan tie R005/R023. Detail: `docs/data_dictionary.md`.

## 7. Enam materi RPS

| Materi | File/fungsi | Bukti |
|---|---|---|
| Sorting manual (Selection Sort) | `src/ranking.cpp` `selectionSortRanking`, `buildRanking` | Menu 6; `tests/test_stage05.cpp`, `tests/test_stage10.cpp` (RK) |
| Searching manual (Linear Search) | `src/search.cpp` `linearSearchByKeyword/ById/ByName` | Menu 7; test SR |
| Pointer | `src/linked_list.*`, `src/ranking.cpp` (`vector<Node*>`) | Menu 11 peta pointer; node address/next |
| Linked List manual | `src/linked_list.*` | CRUD menu 1-4/11; test LL |
| Stack LIFO manual | `src/action_history.*` | Menu 9/12 undo; test ST |
| Call Stack | `src/main.cpp` -> `printDetailedRanking` -> `buildRanking` -> `selectionSortRanking` -> `rankingPrecedes`; `computeAllScores` -> `computeM1/computeM2` | Call graph nyata; tahap 05 bukti gdb backtrace |

## 8. Implementasi

- `src/candidate.*`: parsing/validasi status.
- `src/csv_loader.*`: load transaksional, save aman, escape CSV.
- `src/m1.*`, `src/m2.*`, `src/scoring.*`: perhitungan skor.
- `src/ranking.*`, `src/search.*`: ranking/pencarian manual.
- `src/action_history.*`: stack undo.
- `src/main.cpp`: menu console.
- `web/` + `docs/`: demo web statis parity.

## 9. Pengujian

Bukti aktual tahap 10/11/12 (lihat `PROGRESS.md`, `docs/stage10_test_plan.md`, `TEST_PARITY.md`):

- `test_stage10.cpp`: 158/158 PASS.
- Regresi tahap 04-09: PASS (tercatat di PROGRESS).
- Stage 11 validator: 29/29 PASS; uji negatif exit 1.
- Build app: PASS (`g++ -std=c++17 -Wall -Wextra -pedantic ...`).
- Smoke test menu ranking: PASS (top-1 R011, 30 VALID).
- Parity C++ vs JS: 6/6 PASS (`PARITY_OK`).
- `node --check web/app.js`: PASS.

## 10. Validasi dan sensitivitas

Lihat `docs/validation_report.md`. Ringkasan: 30 record VALID, domain/rentang konsisten, 10 over-capacity tetap VALID, tidak ada missing/duplikat, outlier IQR dijelaskan, korelasi sintetis (bukan kausal), sensitivitas 7 skenario + baseline menunjukkan top-1 R011 stabil (Spearman >= 0.9079).

## 11. Keterbatasan

- Data sintetis; bukan data operasional nyata.
- Target okupansi 70% asumsi simulasi, bukan standar resmi.
- Demo web statis bukan eksekusi binary C++17; parity diverifikasi pada vektor/dataset default.
- Kategori efisiensi tidak ditetapkan (tidak diberi ambang diam-diam).
- Publikasi GitHub Pages belum dilakukan (butuh persetujuan eksplisit); URL belum diverifikasi.
