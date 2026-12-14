# Log Pengujian Tahap 05 (aktual)

Tanggal eksekusi: 14 Desember 2026. Semua hasil di bawah berasal dari eksekusi nyata di Codespace.

## 1. Build aplikasi

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp \
    src/csv_loader.cpp src/ranking.cpp src/search.cpp src/main.cpp -o app
(selesai tanpa keluaran; tanpa warning)
```

## 2. Build test

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp \
    src/csv_loader.cpp src/ranking.cpp src/search.cpp tests/test_stage05.cpp -o stage05_tests
(selesai tanpa keluaran; tanpa warning)
```

## 3. Uji sorting/searching

```
$ ./stage05_tests
...
Ringkasan: 36/36 PASS, 0 FAIL
$ echo $?
0
```

Cakupan yang lulus:

- Data kosong: ranking kosong, Selection Sort aman pada array kosong, pesan informatif,
  pencarian ID/nama/kata kunci tidak ditemukan.
- Satu elemen: ranking tepat satu node; pencarian ID persis, case-insensitive, substring nama,
  kata kunci gabungan; target lain tidak ditemukan.
- Urutan terbalik: `R002(30) → R003(20) → R001(10)` (S menurun).
- Skor seri: S sama → M1 menurun; S dan M1 sama → M2 menurun; S/M1/M2 sama → `id_rute` menaik.
- Filter status: hanya record `VALID` yang diranking; `DATA_INCOMPLETE`/`INVALID` dikecualikan.
- Pertukaran pointer: urutan master linked list tetap; referensi ranking menunjuk node yang sama.
- Dataset nyata 30 record: ranking 30 `VALID`, skor masih 0 (M1/M2 tahap 06–07),
  tie-break ID `R001`–`R030`, `R005` sebelum `R023` saat seri.
- Pencarian dataset nyata: `R005` tepat satu, 30 nama mengandung "Koridor", kata kunci asing kosong.
- Pencarian mencakup record tersimpan termasuk `INVALID` (tujuan pencarian data).

## 4. Uji memori (AddressSanitizer + UndefinedBehaviorSanitizer)

```
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp \
    src/ranking.cpp src/search.cpp tests/test_stage05.cpp -o stage05_tests_asan
$ ./stage05_tests_asan
...
Ringkasan: 36/36 PASS, 0 FAIL
$ echo $?
0
```

Tidak ada laporan memory leak, double free, invalid free, atau undefined behavior.

## 5. Regresi Tahap 04

Perubahan `Candidate` (menambah `m1/m2/s`) diuji ulang terhadap test Tahap 04:

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp \
    src/csv_loader.cpp tests/test_stage04.cpp -o stage04_tests
$ ./stage04_tests
...
Ringkasan: 75/75 PASS, 0 FAIL
$ echo $?
0
```

## 6. Smoke test aplikasi menu

Input mewakili: ranking (opsi 10), cari "cendana" (opsi 11), cari "zzz" (opsi 11), keluar.

```
$ printf '10\n11\ncendana\n11\nzzz\n0\n' | ./app
```

Keluaran penting:

```
Berhasil memuat 30 record.
Peringkat | id | nama | S | M1 | M2
1 | R001 | Koridor Cendana | 0.00 | 0.00 | 0.00
...
Ditemukan 1 rute untuk kata kunci: cendana
R001 | Koridor Cendana | 10.4 | 46.0 | 4 | 58 | 64 | 13 | VALID | OK
Tidak ada rute yang cocok dengan kata kunci: zzz
$ echo $?
0
```

Catatan: nilai S/M1/M2 masih 0.00 karena perhitungan M1/M2 adalah Tahap 06–07 dan integrasi
skor akhir ke menu adalah Tahap 08. Tahap 05 membuktikan algoritma dengan skor terkontrol di test.

## 7. Bukti Call Stack runtime (gdb backtrace)

```
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -O0 src/candidate.cpp src/linked_list.cpp \
    src/csv_loader.cpp src/ranking.cpp src/search.cpp src/main.cpp -o /tmp/opencode/app_gdb
$ printf '10\n0\n' > /tmp/opencode/gdb_input.txt
$ gdb -q -batch -ex 'break k07::rankingPrecedes' \
    -ex 'run < /tmp/opencode/gdb_input.txt' -ex 'bt' /tmp/opencode/app_gdb
```

Keluaran aktual:

```
Breakpoint 1, k07::rankingPrecedes (left=..., right=...) at src/ranking.cpp:10
#0  k07::rankingPrecedes (...) at src/ranking.cpp:10
#1  k07::selectionSortRanking (refs=std::vector of length 30, capacity 32 = {...}) at src/ranking.cpp:27
#2  k07::buildRanking (list=...) at src/ranking.cpp:47
#3  k07::printRanking (out=..., list=...) at src/ranking.cpp:52
#4  main (argc=1, argv=...) at src/main.cpp:208
```

Backtrace menunjukkan call stack mesin nyata `main → printRanking → buildRanking →
selectionSortRanking → rankingPrecedes` (tanpa struktur CallStack buatan).

## 8. Pemeriksaan larangan STL

Pencarian `std::sort`, `std::find`, `std::list`, `std::stack` pada `src/*` dan `tests/*`:
tidak ada hasil. Sorting/searching memakai implementasi manual.

## 9. Pembersihan artefak

Binary `app`, `stage05_tests`, `stage05_tests_asan`, dan `stage04_tests` dihapus setelah pengujian
agar tidak menjadi artefak build di repository. Tidak ada `git push` pada tahap ini.
