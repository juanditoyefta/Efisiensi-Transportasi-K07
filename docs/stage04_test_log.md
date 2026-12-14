# Log Pengujian Tahap 04 (aktual)

Tanggal eksekusi: 14 Desember 2026. Semua hasil di bawah berasal dari eksekusi nyata di Codespace.

## 1. Build aplikasi

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/main.cpp -o app
(selesai tanpa keluaran; tanpa warning)
```

## 2. Build test

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp tests/test_stage04.cpp -o stage04_tests
(selesai tanpa keluaran; tanpa warning)
```

## 3. Uji unit/loader

```
$ ./stage04_tests
...
Ringkasan: 75/75 PASS, 0 FAIL
$ echo $?
0
```

Cakupan yang lulus:

- Validasi: record lengkap `VALID`; field kosong/token `-`/non-numerik `DATA_INCOMPLETE`;
  jarak 0, kemacetan 5, kapasitas 0, penumpang negatif, frekuensi 0 `INVALID`;
  penumpang > kapasitas tetap `VALID`; trim token numerik.
- List kosong: count 0, `head`/`tail` null, find null, remove false, clear berulang aman,
  print dan peta pointer tidak crash.
- Satu node: append/prepend mengisi `head`/`tail`, find, update, removeById/removeHead/removeTail.
- Banyak node: count, traversal berurutan, prepend memperbarui `head` tanpa mengubah `tail`.
- ID duplikat: append/prepend/update ke ID lain ditolak; update dengan ID sendiri diizinkan.
- ID tidak ditemukan: find null, update `NotFound`, remove false, count tetap.
- Hapus awal/tengah/akhir: `head`/`tail`/`count` konsisten; list kosong tidak bisa dihapus lagi.
- Move/clear: kepemilikan berpindah tanpa double free; list dapat dipakai kembali setelah clear.
- Muat `data/dataset_synthetic.csv`: sukses, tepat 30 record, urutan `R001`–`R030`, semua `VALID`.
- Muat CSV rusak bersifat atomik: baris 3 gagal parse dilaporkan `DATA_INCOMPLETE`; data lama utuh;
  tidak ada record parsial. Baris domain invalid dilaporkan `INVALID`. ID duplikat dilaporkan
  `INVALID` pada baris kemunculan kedua. File hilang ditolak tanpa mengubah data lama.

## 4. Uji memori (AddressSanitizer + UndefinedBehaviorSanitizer)

```
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp tests/test_stage04.cpp -o stage04_tests_asan
$ ASAN_OPTIONS=detect_leaks=1 ./stage04_tests_asan
...
Ringkasan: 75/75 PASS, 0 FAIL
$ echo $?
0
```

Tidak ada laporan memory leak, double free, invalid free, atau undefined behavior.

## 5. Smoke test aplikasi menu

Input yang diberikan mewakili: jumlah node, tambah `R900`, cari `R900`, hapus `R900`,
jumlah node, kosongkan list, muat ulang CSV default, jumlah node, keluar.

```
$ printf '6\n2\nR900\nKoridor Uji\n10.0\n20.0\n2\n40\n30\n10\n5\nR900\n4\nR900\n6\n9\n6\n8\n\n6\n0\n' | ./app
```

Keluaran penting:

```
Berhasil memuat 30 record.
Jumlah node: 30
Rute ditambahkan. Jumlah node: 31
R900 | Koridor Uji | 10.0 | 20.0 | 2 | 40 | 30 | 10 | VALID | OK
Rute dihapus. Jumlah node: 30
Jumlah node: 30
List dikosongkan. Jumlah node: 0
Jumlah node: 0
Berhasil memuat 30 record.
Jumlah node: 30
$ echo $?
0
```

## 6. Pembersihan artefak

Binary `app`, `stage04_tests`, dan `stage04_tests_asan` dihapus setelah pengujian agar tidak
menjadi artefak build di repository. Tidak ada `git push` pada tahap ini.
