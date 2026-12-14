# Panduan Demo (8–12 menit) — K07 Efisiensi Transportasi Publik

Tujuan demo: menunjukkan aplikasi C++17 berjalan, memproses 30 data sintetis, dan memenuhi 6 materi RPS.

## Persiapan (1 menit)

```bash
cd /workspaces/Efisiensi-Transportasi-K07
g++ -std=c++17 -Wall -Wextra -pedantic \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
  src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp src/main.cpp \
  -o k07_app
./k07_app
```

Bukti yang diharapkan: build tanpa error; program memuat `Berhasil memuat 30 record.`

## Skenario demo

1. **Load & tampil data (1 menit)** — pilih `1`. Tunjukkan 30 record, kolom status/alasan; sebut semua sintetis (seed 42).
2. **CRUD + pointer/linked list (2 menit)** — pilih `2` tambah rute VALID (contoh `R031`); tampilkan jumlah node bertambah. Pilih `11` untuk peta pointer (`head/tail/node address -> next`). Pilih `3` ubah ID; pilih `4` hapus ID; tunjukkan pesan ID tidak ditemukan/duplikat bila dicoba.
3. **Hitung skor M1/M2/S (1,5 menit)** — pilih `5`. Jelaskan bobot: M1=0.35 jarak+0.40 waktu+0.25 kemacetan; M2=0.50 kapasitas+0.30 okupansi+0.20 frekuensi; S=0.50*M1+0.50*M2. Tunjukkan 2 desimal, okupansi 70% asumsi simulasi.
4. **Ranking + Selection Sort manual (1,5 menit)** — pilih `6`. Tunjukkan top-1 `R011` (S ~82.36) dan tie-break `R005` sebelum `R023`. Sebut Selection Sort manual pada `src/ranking.cpp`.
5. **Searching + Call Stack (1,5 menit)** — pilih `7`, cari `cendana` (1 hasil) lalu `zzz` (tidak ada). Jelaskan Linear Search manual (`src/search.cpp`) dan call stack: `main -> printDetailedRanking -> buildRanking -> selectionSortRanking -> rankingPrecedes`.
6. **Stack LIFO + file handling (2 menit)** — pilih `9` lihat riwayat; pilih `12` undo aksi terakhir (LIFO). Pilih `10` simpan CSV; pilih `8` muat ulang CSV. Tunjukkan penolakan data invalid/incomplete tidak masuk ranking.
7. **Penutup (1 menit)** — tunjukkan `web/index.html` (demo statis parity), `TEST_PARITY.md`, dan batasan: Pages bukan eksekusi C++17.

## Bukti materi RPS yang ditunjuk saat demo

| Materi | Bukti saat demo |
|---|---|
| Sorting manual | Menu 6, `selectionSortRanking` |
| Searching manual | Menu 7, `linearSearchByKeyword` |
| Pointer | Menu 11 peta pointer, node `next` |
| Linked List manual | CRUD menu 1-4/11, `LinkedList` |
| Stack LIFO manual | Menu 9/12, `ActionStack` |
| Call Stack | Penjelasan alur fungsi bertingkat + bukti gdb tahap 05 |
