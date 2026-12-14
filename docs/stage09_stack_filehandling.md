# Tahap 09 — Stack Manual, Riwayat/Undo, dan File Handling

> Implementasi tahap 09 untuk K07 Efisiensi Transportasi Publik. Bobot/formula tidak berubah:
> M1 (35/40/25), M2 (50/30/20), `S = 0.50·M1 + 0.50·M2`.

## 1. File

| File | Perubahan |
|---|---|
| `src/action_history.h`, `src/action_history.cpp` | Baru: stack LIFO manual, snapshot/restore, riwayat, undo. |
| `src/csv_loader.h`, `src/csv_loader.cpp` | Diubah: parser CSV ber-kutip, validasi header, save CSV, load transaksional. |
| `src/main.cpp` | Diubah: menu riwayat, simpan, undo; pencatatan aksi tambah/ubah/hapus/muat. |
| `tests/test_stage09.cpp` | Baru: 63 pemeriksaan stack, undo, round-trip, dan error file. |
| `docs/stage09_stack_filehandling.md` | Baru: dokumen ini, termasuk log pengujian aktual. |

## 2. Stack manual dan undo

`k07::ActionStack` adalah singly linked stack manual dengan `top_`, `size_`, dan kapasitas tetap
`100`. Operasi yang tersedia: `push`, `pop`, `peek`, `isEmpty`, `isFull`, `size`, `capacity`,
`clear`, dan `print`. Tidak ada `std::stack`.

Setiap aksi yang mengubah dataset menyimpan snapshot record **sebelum** aksi:

| Aksi | Detail riwayat | Efek undo |
|---|---|---|
| `TAMBAH` | ID record baru | Menghapus record baru dan memulihkan snapshot. |
| `UBAH` | ID lama dan ID baru | Memulihkan seluruh field record sebelum perubahan. |
| `HAPUS` | ID record | Mengembalikan record pada urutan semula. |
| `MUAT` | Path dan jumlah record | Memulihkan dataset sebelum pemuatan berhasil. |

`undoLastAction` melakukan `pop` pada elemen teratas, memulihkan snapshot, lalu melaporkan jenis aksi.
Karena elemen terbaru selalu di atas, undo membatalkan aksi paling akhir lebih dulu (LIFO nyata).
Jika stack penuh, aksi tetap boleh selesai tetapi program memberi peringatan bahwa aksi tidak
tercatat untuk undo. Aksi simpan tidak masuk stack karena tidak mengubah isi dataset.

## 3. File handling CSV

Format simpan sama dengan dataset utama: header 10 kolom dan satu baris per record.
Field teks yang mengandung koma, kutip, CR, atau LF dibungkus tanda kutip; tanda kutip di dalam
field ditulis ganda (`"` menjadi `""`). Jarak dan waktu ditulis satu desimal; nilai internal tetap
`double`.

Penyimpanan memakai file sementara `<tujuan>.tmp`, kemudian `std::filesystem::rename` ke tujuan.
Dengan cara ini file lama tidak terpotong jika penulisan gagal. Simpan ditolak bila list kosong,
path kosong, atau ada record non-`VALID`, sehingga file hasil simpan selalu dapat divalidasi ulang.

Pemuatan bersifat transaksional:

1. File dibuka dan header divalidasi (8–10 kolom dengan nama kolom yang dikenal).
2. Setiap baris diparse ke struktur sementara; kutip rusak, jumlah kolom salah, field tidak lengkap,
   nilai di luar domain, dan ID duplikat dicatat beserta nomor baris.
3. Dataset aktif hanya diganti jika minimal ada satu record dan **semua** baris valid.
4. Jika ada masalah, dataset lama tidak berubah dan seluruh issue dilaporkan.

## 4. Perbedaan Stack data aplikasi dan Call Stack runtime

- **Stack data aplikasi (`ActionStack`)** adalah struktur data eksplisit di heap. Node dibuat manual,
  `top_` menunjuk elemen teratas, dan operasi `push`/`pop` mengubah pointer. Isinya snapshot aksi
  yang tetap ada sampai di-pop atau dibersihkan; program dapat menampilkan riwayat dan melakukan undo.
- **Call Stack runtime** dikelola compiler/runtime saat fungsi dipanggil. Setiap pemanggilan membuat
  frame berisi parameter, variabel lokal, dan alamat kembali; frame di-pop otomatis ketika fungsi
  selesai. Ini bukan struktur yang dibuat aplikasi dan tidak menyimpan snapshot data.
- Pada K07, call stack nyata terlihat dari rantai `main → printRanking/printScoreTable →
  computeAllScores → computeM1/computeM2`, sedangkan `ActionStack` adalah riwayat aksi pengguna.
  Keduanya sama-sama LIFO, tetapi memiliki tujuan, pemilik, dan masa hidup yang berbeda.

## 5. Log pengujian aktual

Build aplikasi dan test (tanpa warning):

```
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp -o /tmp/opencode/k07_app_stage09
$ g++ -std=c++17 -Wall -Wextra -pedantic src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp tests/test_stage09.cpp -o /tmp/opencode/k07_stage09_tests
$ /tmp/opencode/k07_stage09_tests
Ringkasan: 63/63 PASS, 0 FAIL
$ echo $?
0
```

Cakupan 63 pemeriksaan: stack kosong/push/peek/pop/overflow/clear, undo tambah/ubah/hapus/muat,
urutan undo LIFO, tampilan riwayat, round-trip record dengan koma dan kutip, round-trip 30 record,
file hilang, file kosong, hanya header, kutip rusak, field kurang, ID duplikat, domain invalid,
header salah, kegagalan simpan, dan pembersihan file sementara.

Sanitizer dan regresi:

```
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined <source> tests/test_stage09.cpp -o /tmp/opencode/k07_stage09_asan
$ ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/k07_stage09_asan
Ringkasan: 63/63 PASS, 0 FAIL
ASAN_EXIT: 0

$ g++ ... tests/test_stage04.cpp ... && ./k07_stage04_regresi
Ringkasan: 75/75 PASS, 0 FAIL
$ ... tests/test_stage05.cpp ...
Ringkasan: 36/36 PASS, 0 FAIL
$ ... tests/test_stage06.cpp ...
Ringkasan: 53/53 PASS, 0 FAIL
$ ... tests/test_stage07.cpp ...
Ringkasan: 54/54 PASS, 0 FAIL
$ ... tests/test_stage08.cpp ...
Ringkasan: 31/31 PASS, 0 FAIL
```

Smoke test aplikasi:

```
$ /tmp/opencode/k07_app_stage09 < /tmp/opencode/k07_stage09_app_input.txt
exit=0
```

Hasil penting: dataset awal 30 record; tambah `R900` menjadi 31; riwayat `1/100` berisi `TAMBAH`;
undo mengembalikan 30 node; hapus `R900` setelah undo tidak menemukan ID; riwayat kosong;
simpan ke `/tmp/opencode/k07_stage09_app_saved.csv` berhasil 30 record; muat kembali berhasil 30;
undo `MUAT` memulihkan 30 node. File hasil simpan memiliki 31 baris (header + 30 record).

Smoke test aplikasi dengan ASan/UBSan juga berakhir `APP_ASAN_EXIT: 0` tanpa laporan sanitizer.
Binary dan file uji berada di `/tmp/opencode`, bukan artefak repository. Tidak ada `git push`;
tahap 10 belum dikerjakan.
