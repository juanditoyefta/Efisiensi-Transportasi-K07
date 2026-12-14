# Tahap 10 — Rencana dan Bukti Pengujian (K07)

> Dokumen ini mencatat **test plan** dan **hasil aktual** pengujian Tahap 10.
> Semua hasil di bawah benar-benar dijalankan pada 14 Desember 2026 dengan `g++ 13.3.0`
> (`-std=c++17 -Wall -Wextra -pedantic`) di GitHub Codespaces.> Dataset: `data/dataset_synthetic.csv` (30 record sintetis, seed 42).
> Rumus/bobot tidak diubah: M1 (35/40/25), M2 (50/30/20), `S = 0.50·M1 + 0.50·M2`.

## 1. Lingkungan dan perintah

```
$ g++ --version | head -1
g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0

$ g++ -std=c++17 -Wall -Wextra -pedantic \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
    src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp \
    tests/test_stage10.cpp -o /tmp/opencode/k07s10/stage10_tests
$ /tmp/opencode/k07s10/stage10_tests data/dataset_synthetic.csv
Ringkasan: 158/158 PASS, 0 FAIL
$ echo $?
0

$ g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
    src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp \
    tests/test_stage10.cpp -o /tmp/opencode/k07s10/stage10_asan
$ ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
    /tmp/opencode/k07s10/stage10_asan data/dataset_synthetic.csv
Ringkasan: 158/158 PASS, 0 FAIL
exit 0 (tanpa error ASan/UBSan, tanpa leak)
```

File uji: `tests/test_stage10.cpp`. Harness memakai fungsi produksi yang sudah ada
(`buildCandidate`, `LinkedList`, `computeM1`, `computeM2`, `computeAllScores`,
`buildRanking`, pencarian, `ActionStack`, `loadCsvIntoList`, `saveListToCsv`).

Kode uji mengembalikan exit `0` bila seluruh check PASS dan `1` bila ada FAIL.

## 2. Ringkasan hasil

| Kelompok | Jumlah check | PASS | FAIL |
|---|---:|---:|---:|
| DS — integritas dataset 30 record | 13 | 13 | 0 |
| VL — validasi status & batas | 21 | 21 | 0 |
| LL — linked list, pointer, CRUD | 28 | 28 | 0 |
| M1 — skor modul rute | 15 | 15 | 0 |
| M2 — skor modul kapasitas | 20 | 20 | 0 |
| SC — formula akhir S | 10 | 10 | 0 |
| RK — sorting & ranking | 9 | 9 | 0 |
| SR — searching manual | 14 | 14 | 0 |
| ST — stack LIFO & undo | 13 | 13 | 0 |
| FL — simpan/muat file | 15 | 15 | 0 |
| **Total** | **158** | **158** | **0** |

Regresi tahap sebelumnya dijalankan ulang setelah perubahan `csv_loader` (lihat §5):
04 = 75/75, 05 = 36/36, 06 = 53/53, 07 = 54/54, 08 = 31/31, 09 = 63/63 — semua PASS.

## 3. Test plan dan hasil aktual

Kolom **Actual** diisi hasil eksekusi nyata. Status `PASS` berarti hasil aktual sama
dengan expected. Tidak ada `NOT RUN`.

### 3.1 DS — integritas dataset 30 record

Prasyarat: `data/dataset_synthetic.csv` tersedia.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| DS-01 | Dataset termuat 30 record | file dataset | sukses, 30 record, tanpa issue | 30 record, 0 issue | PASS |
| DS-02 | ID unik | seluruh ID | 30 ID unik | 30 unik | PASS |
| DS-03 | Semua record valid | dataset | 30/30 VALID | 30/30 VALID | PASS |
| DS-04 | Provenance sintetis | `data_origin` | 30/30 `SYNTHETIC` | 30/30 | PASS |
| DS-05 | Seed reproducible | `seed` | 30/30 `42` | 30/30 | PASS |
| DS-06 | Rentang jarak | `jarak_km` | 4.9–78.6 | 4.9–78.6 | PASS |
| DS-07 | Rentang waktu | `waktu_tempuh_menit` | 20.5–113.2 | 20.5–113.2 | PASS |
| DS-08 | Rentang kapasitas | `kapasitas_penumpang` | 15–87 | 15–87 | PASS |
| DS-09 | Rentang penumpang | `penumpang_aktual` | 10–68 | 10–68 | PASS |
| DS-10 | Rentang frekuensi | `frekuensi_per_hari` | 1–21 | 1–21 | PASS |
| DS-11 | Distribusi kemacetan | level 0–4 | 2/6/10/8/4 | 2/6/10/8/4 | PASS |
| DS-12 | Over-capacity tetap VALID | penumpang>kapasitas | 10 record VALID | 10 record VALID | PASS |
| DS-13 | Fixture tie | R005 vs R023 | seluruh indikator identik | identik | PASS |

### 3.2 VL — validasi status dan batas domain

Prasyarat: fungsi `buildCandidate` (modul yang ada). Input berupa token string.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| VL-01 | Record lengkap wajar | semua field valid | VALID | VALID | PASS |
| VL-02 | Field kosong `-` | jarak `-` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-03 | ID kosong | id `""` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-04 | Nama `N/A` | nama `N/A` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-05 | Nilai `unknown` | jarak `unknown` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-06 | Tidak dapat diparse | jarak `abc` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-07 | Kemacetan non-integer | macet `2.5` | DATA_INCOMPLETE | DATA_INCOMPLETE | PASS |
| VL-08 | Jarak 0 | jarak `0` | INVALID | INVALID | PASS |
| VL-09 | Jarak negatif | jarak `-1` | INVALID | INVALID | PASS |
| VL-10 | Waktu 0 | waktu `0` | INVALID | INVALID | PASS |
| VL-11 | Kemacetan 5 | macet `5` | INVALID | INVALID | PASS |
| VL-12 | Kemacetan -1 | macet `-1` | INVALID | INVALID | PASS |
| VL-13 | Kapasitas 0 | kapasitas `0` | INVALID | INVALID | PASS |
| VL-14 | Penumpang negatif | penumpang `-1` | INVALID | INVALID | PASS |
| VL-15 | Frekuensi 0 | frekuensi `0` | INVALID | INVALID | PASS |
| VL-16 | Penumpang > kapasitas | 100/40 | VALID | VALID | PASS |
| VL-17 | Batas jarak kecil | jarak `0.0001` | VALID | VALID | PASS |
| VL-18 | Batas waktu kecil | waktu `0.0001` | VALID | VALID | PASS |
| VL-19 | Batas kemacetan 0 | macet `0` | VALID | VALID | PASS |
| VL-20 | Batas kemacetan 4 | macet `4` | VALID | VALID | PASS |
| VL-21 | Batas kapasitas/penumpang/frekuensi | 1 / 0 / 1 | VALID | VALID | PASS |

### 3.3 LL — linked list manual, pointer, dan CRUD

Prasyarat: `LinkedList` manual (node + `next`).

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| LL-01 | List kosong | tanpa node | head/tail null, count 0 | sesuai | PASS |
| LL-02 | findById kosong | ID apa pun | null | null | PASS |
| LL-03 | removeHead/Tail kosong | — | false | false | PASS |
| LL-04 | removeById tak ada | ID tak ada | false | false | PASS |
| LL-05 | Append 3 node | R001–R003 | berhasil | berhasil | PASS |
| LL-06 | Konsistensi head/tail/count | 3 node | tail R003, next null | sesuai | PASS |
| LL-07 | Traversal pointer | 3 node | jumlah node = count | 3 = 3 | PASS |
| LL-08 | findById ada | R002 | node ditemukan | ditemukan | PASS |
| LL-09 | findById tak ada | R999 | null | null | PASS |
| LL-10 | Append duplikat | R002 | ditolak, count tetap | ditolak | PASS |
| LL-11 | Prepend | R000 | di head, tail tetap | sesuai | PASS |
| LL-12 | Prepend duplikat | R001 | ditolak | ditolak | PASS |
| LL-13 | UpdateById | R002 field baru | Updated, field berubah | Updated | PASS |
| LL-14 | Update ID tak ada | R999 | NotFound | NotFound | PASS |
| LL-15 | Update ke ID ada | R002→R003 | DuplicateId | DuplicateId | PASS |
| LL-16 | Hapus head | R000 | head berpindah | sesuai | PASS |
| LL-17 | Hapus tail | R003 | tail berpindah, next null | sesuai | PASS |
| LL-18 | Hapus node terhapus | R003 | false | false | PASS |
| LL-19 | removeHead | list 1 node | head berpindah | sesuai | PASS |
| LL-20 | removeTail terakhir | list 1 node | list kosong | kosong | PASS |
| LL-21 | Move ownership | move list | sumber kosong, target utuh | sesuai | PASS |
| LL-22 | Clear | 2 node | list kosong | kosong | PASS |
| LL-23 | findById case-insensitive | R001 ada, cari `r001` | node R001 ditemukan | ditemukan | PASS |
| LL-24 | Append beda kapitalisasi | R001 ada, tambah `r001` | ditolak, count tetap | ditolak | PASS |
| LL-25 | Prepend beda kapitalisasi | R001 ada, prepend `R001` | ditolak | ditolak | PASS |
| LL-26 | Update target case-insensitive | ubah `R001` via id `R001` menjadi `r001` | Updated, kapitalisasi ID boleh berubah | Updated | PASS |
| LL-27 | Update ke ID lain beda kapitalisasi | `r002` saat R002 ada | DuplicateId | DuplicateId | PASS |
| LL-28 | removeById case-insensitive | hapus `R002` via `r002` | terhapus | terhapus | PASS |

### 3.4 M1 — skor modul rute (COST)

Prasyarat: modul `m1`; dataset seed 42 untuk contoh manual.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| M1-01 | Total bobot | 35+40+25 | 1.0 | 1.0 | PASS |
| M1-02 | COST minimum | v=0 range 0..100 | 100 | 100 | PASS |
| M1-03 | COST maksimum | v=100 | 0 | 0 | PASS |
| M1-04 | COST tengah | v=50 | 50 | 50 | PASS |
| M1-05 | COST max==min | v=5, 5..5 | 50 | 50 | PASS |
| M1-06 | COST rentang terbalik | min>max | ditolak | ditolak | PASS |
| M1-07 | Ordinal level 0–4 | 0,1,2,3,4 | 100/75/50/25/0 | sesuai | PASS |
| M1-08 | Ordinal luar domain | 5 dan -1 | ditolak | ditolak | PASS |
| M1-09 | computeM1 dataset | 30 record | berhasil | berhasil | PASS |
| M1-10 | Contoh R001 | jarak 10.4, waktu 46.0, macet 4 | skor 92.5373/72.4919/0, M1 61.3848 | sesuai (1e-6) | PASS |
| M1-11 | Jarak/waktu identik | 2 record | berhasil | berhasil | PASS |
| M1-12 | max==min jarak/waktu | input identik | skor 50 & 50 | 50 & 50 | PASS |
| M1-13 | List kosong | tanpa VALID | ditolak + pesan | sesuai | PASS |
| M1-14 | Abaikan non-VALID | 2 VALID + 1 INVALID | berhasil | berhasil | PASS |
| M1-15 | Normalisasi hanya VALID | V1=10, V2=20, invalid=1000 | V1 100, V2 0 | 100 / 0 | PASS |

### 3.5 M2 — skor modul kapasitas (BENEFIT/TARGET)

Prasyarat: modul `m2`.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| M2-01 | Total bobot | 50+30+20 | 1.0 | 1.0 | PASS |
| M2-02 | BENEFIT minimum | v=0 | 0 | 0 | PASS |
| M2-03 | BENEFIT maksimum | v=100 | 100 | 100 | PASS |
| M2-04 | BENEFIT tengah | v=50 | 50 | 50 | PASS |
| M2-05 | BENEFIT max==min | 5..5 | 50 | 50 | PASS |
| M2-06 | BENEFIT rentang terbalik | min>max | ditolak | ditolak | PASS |
| M2-07 | Okupansi 28/40 | 28,40 | 70% | 70% | PASS |
| M2-08 | Okupansi 0 | 0,40 | 0% | 0% | PASS |
| M2-09 | Kapasitas 0 | 28,0 | ditolak | ditolak | PASS |
| M2-10 | Penumpang negatif | -1,40 | ditolak | ditolak | PASS |
| M2-11 | Target 70% | okupansi 70 | 100 | 100 | PASS |
| M2-12 | Okupansi 0% | 0 | 0 | 0 | PASS |
| M2-13 | Okupansi 140% | 140 | 0 (clamp) | 0 | PASS |
| M2-14 | Okupansi 35% | 35 | 50 | 50 | PASS |
| M2-15 | Okupansi 105% | 105 | 50 | 50 | PASS |
| M2-16 | computeM2 dataset | 30 record | berhasil | berhasil | PASS |
| M2-17 | Contoh R001 | kap 58, penumpang 64, frek 13 | okupansi 110.3448, M2 54.5705 | sesuai (1e-6) | PASS |
| M2-18 | Kapasitas/frekuensi identik | 2 record | berhasil | berhasil | PASS |
| M2-19 | max==min | input identik | skor 50 & 50 | 50 & 50 | PASS |
| M2-20 | List kosong | tanpa VALID | ditolak + pesan | sesuai | PASS |

### 3.6 SC — formula akhir S

Prasyarat: modul `scoring`.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| SC-01 | Total bobot akhir | 0.5+0.5 | 1.0 | 1.0 | PASS |
| SC-02 | Dataset termuat | file dataset | sukses | sukses | PASS |
| SC-03 | computeAllScores | 30 record | berhasil | berhasil | PASS |
| SC-04 | Contoh R001 | M1, M2 | S 57.9776 | 57.9776470862 | PASS |
| SC-05 | Konsistensi formula | semua VALID | S=0.5M1+0.5M2 | terpenuhi | PASS |
| SC-06 | Rentang skor | semua VALID | 0..100 | 0..100 | PASS |
| SC-07 | Tampilan 2 desimal | tabel skor | R001 & 57.98 | ditemukan | PASS |
| SC-08 | Campuran VALID/INVALID | 1 valid + 1 invalid | berhasil | berhasil | PASS |
| SC-09 | Non-VALID dipaksa 0 | record invalid | m1=m2=s=0 | 0/0/0 | PASS |
| SC-10 | List kosong | tanpa VALID | ditolak | ditolak | PASS |

### 3.7 RK — sorting manual dan ranking

Prasyarat: modul `ranking`; skor sudah dihitung.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| RK-01 | Jumlah ranking | 30 VALID | 30 | 30 | PASS |
| RK-02 | Urutan menurun | comparator | konsisten | konsisten | PASS |
| RK-03 | Peringkat 1 | dataset | R011, S≈82.36 | R011, 82.3566 | PASS |
| RK-04 | Tie R005/R023 | metrik identik | R005 sebelum R023 | R005 < R023 | PASS |
| RK-05 | Master list utuh | sorting pointer | urutan tidak berubah | tidak berubah | PASS |
| RK-06 | Tie-break M1 | S sama | M1 tinggi dulu | sesuai | PASS |
| RK-07 | Tie-break M2 | S,M1 sama | M2 tinggi dulu | sesuai | PASS |
| RK-08 | Tie-break ID | semua sama | id menaik | sesuai | PASS |
| RK-09 | Exclude INVALID | invalid skor 999 | tidak diranking | tidak diranking | PASS |

### 3.8 SR — searching manual

Prasyarat: modul `search`; dataset termuat.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| SR-01 | Case-insensitive sama | R001 vs r001 | true | true | PASS |
| SR-02 | ID berbeda | R001 vs R002 | false | false | PASS |
| SR-03 | Substring ada | "dana" di Cendana | true | true | PASS |
| SR-04 | Substring tak ada | "zzz" | false | false | PASS |
| SR-05 | Cari ID case-insensitive | r001 | 1 hasil | 1 | PASS |
| SR-06 | Cari ID tak ada | R999 | kosong | kosong | PASS |
| SR-07 | Cari nama substring | cendana | 1 hasil | 1 | PASS |
| SR-08 | Cari kata umum | KORIDOR | 30 hasil | 30 | PASS |
| SR-09 | Cari nama tak ada | zzz | kosong | kosong | PASS |
| SR-10 | Keyword ID | R011 | ditemukan | ditemukan | PASS |
| SR-11 | Keyword nama | sawo | 1 hasil | 1 | PASS |
| SR-12 | Keyword tak ada | zzz | kosong | kosong | PASS |
| SR-13 | List kosong | R001 | kosong | kosong | PASS |
| SR-14 | Pesan hasil kosong | tampilan | "Tidak ada" | sesuai | PASS |

### 3.9 ST — stack LIFO manual dan undo

Prasyarat: modul `action_history`.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| ST-01 | Awal kosong | stack baru | kosong | kosong | PASS |
| ST-02 | Pop kosong | — | false | false | PASS |
| ST-03 | Push dua | aksi-1, aksi-2 | berhasil | berhasil | PASS |
| ST-04 | Peek | — | aksi-2 | aksi-2 | PASS |
| ST-05 | Pop LIFO | — | aksi-2 lalu aksi-1 | sesuai | PASS |
| ST-06 | Kapasitas | 100 push | penuh tepat 100 | penuh | PASS |
| ST-07 | Overflow | push ke-101 | ditolak, top tetap | ditolak | PASS |
| ST-08 | Clear | — | kosong | kosong | PASS |
| ST-09 | Undo TAMBAH | snapshot | record baru hilang | dipulihkan | PASS |
| ST-10 | Undo UBAH | snapshot | field lama pulih | dipulihkan | PASS |
| ST-11 | Undo HAPUS | snapshot | record & urutan pulih | dipulihkan | PASS |
| ST-12 | Undo MUAT | snapshot | dataset lama pulih | dipulihkan | PASS |
| ST-13 | Undo riwayat kosong | — | pesan informatif | sesuai | PASS |

### 3.10 FL — simpan/muat file (file handling)

Prasyarat: modul `csv_loader`; folder `/tmp/opencode` tersedia.

| ID | Tujuan | Input | Expected | Actual | Status |
|---|---|---|---|---|---|
| FL-01 | Baseline 30 record | dataset | 30 termuat | 30 | PASS |
| FL-02 | Simpan 30 record | dataset | sukses, 30 | sukses, 30 | PASS |
| FL-03 | Muat kembali | file hasil simpan | 30, tanpa issue | 30, 0 issue | PASS |
| FL-04 | Round-trip dataset | 30 record | identik field+urutan | identik | PASS |
| FL-05 | Presisi double | 12.345 / 6.789 | sama persis setelah muat | sama (1e-12) | PASS |
| FL-06 | Simpan list kosong | list kosong | ditolak, tanpa file | ditolak | PASS |
| FL-07 | Simpan non-VALID | 1 valid + 1 invalid | ditolak, file lama utuh | ditolak | PASS |
| FL-08 | Muat file hilang | path tak ada | ditolak, data lama tetap | ditolak | PASS |
| FL-09 | Muat baris INVALID | kemacetan 9 | ditolak, laporkan baris 2 | baris 2 | PASS |
| FL-10 | Muat baris incomplete | jarak `-` | ditolak DATA_INCOMPLETE | sesuai | PASS |
| FL-11 | Muat ID duplikat | R723 dua kali | ditolak, baris 3 | baris 3 | PASS |
| FL-12 | Nama berkoma | "Koridor, Melati" | dikutip, pulih benar | sesuai | PASS |
| FL-13 | Gagal muat tak mengganti | file hilang | dataset aktif tetap | tetap | PASS |
| FL-14 | Muat valid mengganti | 2 record baru | sukses ganti | sukses | PASS |
| FL-15 | Muat ID beda kapitalisasi | R723 lalu r723 | duplikat, baris 3, data lama tetap | baris 3, data tetap | PASS |

## 4. Uji integrasi menu (end-to-end, eksekusi nyata)

Perintah:

```
$ printf '1\n5\n6\n7\ncendana\n7\nzzz\nabc\n999\n0\n' | \
    /tmp/opencode/k07s10/app data/dataset_synthetic.csv > app_e2e.log 2>&1
$ echo $?
0
```

Hasil aktual (`app_e2e.log`):

- Startup: `Berhasil memuat 30 record.`
- Menu 1 (tampilkan): 30 baris `R0xx` + header.
- Menu 5 (hitung skor): tabel komponen M1/M2/S tampil; R011 `S=82.36`.
- Menu 6 (ranking): peringkat 1 `R011 | Koridor Sawo ... 82.36`; record non-valid: `(tidak ada record DATA_INCOMPLETE/INVALID)`.
- Menu 7 `cendana`: `Ditemukan 1 rute`.
- Menu 7 `zzz`: `Tidak ada rute yang cocok`.
- Input `abc`: `Pilihan tidak valid (masukkan angka menu).`
- Input `999`: `Pilihan di luar menu.`
- Input `0`: keluar, exit `0`.

Uji CRUD + undo + simpan/muat melalui menu:

```
$ printf '2\nR900\nKoridor Uji\n10.0\n20.0\n2\n40\n28\n10\n11\n9\n12\n10\n/tmp/opencode/k07s10/app_saved.csv\n8\n/tmp/opencode/k07s10/app_saved.csv\n11\n0\n' | \
    /tmp/opencode/k07s10/app data/dataset_synthetic.csv > app_e2e_crud.log 2>&1
$ echo $?
0
```

Hasil aktual:

- Menu 2 tambah `R900`: `Rute ditambahkan. Jumlah node: 31`.
- Menu 11: `Jumlah node: 31` + peta pointer (head/tail/next).
- Menu 9 riwayat: `1. TAMBAH | R900`.
- Menu 12 undo: `Undo TAMBAH: R900. Jumlah node: 30.`
- Menu 10 simpan: `Berhasil menyimpan 30 record.` File = 31 baris (header + 30).
- Menu 8 muat: `Berhasil memuat 30 record.`
- Menu 11: `Jumlah node: 30`; exit `0`.

Uji ID beda kapitalisasi melalui menu (setelah perbaikan D2):

```
$ printf '2\nR900\nKoridor Uji\n10.0\n20.0\n2\n40\n28\n10\n2\nr900\nKoridor Kembar\n11.0\n21.0\n2\n41\n29\n11\n7\nr900\n4\nr900\n11\n0\n' | \
    /tmp/opencode/k07s10/app data/dataset_synthetic.csv > app_e2e_case_id.log 2>&1
$ echo $?
0
```

Hasil aktual:

- Tambah `R900`: `Rute ditambahkan. Jumlah node: 31`.
- Tambah `r900` (kapitalisasi beda): `Ditolak: id_rute duplikat r900` (count tetap 31).
- Cari `r900`: `Ditemukan 1 rute`.
- Hapus via `r900`: `Rute dihapus. Jumlah node: 30`.
- Menu 11: `Jumlah node: 30`; exit `0`.

## 5. Regresi tahap 04–09 (setelah perubahan `csv_loader` dan `linked_list`)

`src/csv_loader.cpp` diubah untuk memperbaiki defect D1 dan `src/linked_list.cpp` untuk
defect D2 (lihat §6), sehingga seluruh regresi dijalankan ulang dengan compile bersih
tanpa warning:

| Tahap | Perintah ringkas | Hasil aktual |
|---|---|---|
| 04 | build + run `tests/test_stage04.cpp` | 75/75 PASS, exit 0 |
| 05 | build + run `tests/test_stage05.cpp` | 36/36 PASS, exit 0 |
| 06 | build + run `tests/test_stage06.cpp` | 53/53 PASS, exit 0 |
| 07 | build + run `tests/test_stage07.cpp` | 54/54 PASS, exit 0 |
| 08 | build + run `tests/test_stage08.cpp` | 31/31 PASS, exit 0 |
| 09 | build + run `tests/test_stage09.cpp` | 63/63 PASS, exit 0 |

## 6. Defect yang ditemukan

### D1 — Kehilangan presisi saat simpan/muat (DIPERBAIKI)

- **Gejala:** `saveListToCsv` menulis `jarak_km`/`waktu_tempuh_menit` dengan
  `std::fixed << setprecision(1)`. Record dengan nilai `12.345` disimpan menjadi `12.3`
  dan setelah dimuat kembali menjadi `12.3`, bukan `12.345`.
- **Dampak:** round-trip tidak identik untuk input `double` di luar 1 desimal; bertentangan
  dengan aturan menyimpan presisi internal `double`.
- **Bukti sebelum perbaikan:** probe menyimpan `jarak=12.345, waktu=12.345` → file berisi
  `12.3`; muat menghasilkan `12.3`.
- **Perbaikan:** `formatDecimal` di `src/csv_loader.cpp` memakai `std::to_chars`
  (representasi terpendek yang round-trip) dengan fallback `max_digits10`. Tidak ada
  perubahan rumus/bobot.
- **Bukti sesudah perbaikan:** FL-05 `12.345`/`6.789` pulih persis (toleransi `1e-12`);
  FL-04 round-trip 30 record tetap identik; regresi 04–09 tetap PASS.

### D2 — ID duplikat berbeda kapitalisasi diterima (DIPERBAIKI)

- **Gejala:** `LinkedList::append`/`findById`/`removeById`/`updateById` membandingkan ID
  secara persis (case-sensitive), sehingga `"R002"` dan `"r002"` dapat hidup bersama
  walaupun pencarian ID (`linearSearchById`) sudah case-insensitive.
- **Dampak:** potensi duplikat logis; dataset resmi memakai ID huruf besar sehingga tidak
  memengaruhi hasil 30 record, tetapi konsistensi tambah/ubah/hapus/cari/muat perlu disamakan.
- **Bukti sebelum perbaikan:** probe menambahkan `r002` saat `R002` sudah ada → diterima,
  `count` menjadi 2.
- **Perbaikan (tanpa mengubah formula/bobot):**
  - `src/linked_list.cpp`: helper `idsEqual` case-insensitive dipakai oleh `findById`,
    `updateById`, dan `removeById`; `append`/`prepend` ikut memakai `findById` sehingga
    ID beda kapitalisasi ditolak. `updateById` mengizinkan perubahan kapitalisasi ID milik
    record itu sendiri, tetapi menolak ID milik record lain.
  - `src/csv_loader.cpp`: deteksi ID duplikat saat muat memakai `lowerCopy` sehingga
    `R723` dan `r723` dianggap duplikat.
- **Bukti sesudah perbaikan:** LL-23 s.d. LL-28 dan FL-15 PASS; app menu menolak tambah
  `r900` saat `R900` ada (`Ditolak: id_rute duplikat r900`), mencari `r900` menemukan R900,
  dan hapus via `r900` berhasil. Regresi 04–09 tetap PASS.

## 7. Catatan kejujuran hasil

- Semua angka dan status di dokumen ini berasal dari eksekusi nyata yang tercatat di
  `/tmp/opencode/k07s10/` (`stage10_run_d2.log`, `stage10_asan_run_d2.log`,
  `app_e2e_case_id.log`, dan log regresi).
- Tidak ada test yang ditandai PASS tanpa dijalankan.
- Tidak ada `git push` dan tidak ada pekerjaan Tahap 11 pada sesi ini.
