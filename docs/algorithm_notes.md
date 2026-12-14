# Catatan Algoritma — Tahap 05: Sorting, Searching, dan Call Stack

> Kelompok K07 — Efisiensi Transportasi Publik. Dokumen ini mencatat pseudocode, trace,
> kompleksitas, lokasi kode, dan bukti Call Stack runtime untuk Tahap 05.
> Cakupan Tahap 05 adalah **mekanisme** sorting/searching dan alur fungsi bertingkat.
> Nilai `m1`, `m2`, `s` pada `Candidate` **belum dihitung** di tahap ini; perhitungan resmi
> M1 (tahap 06), M2 (tahap 07), dan integrasi skor akhir/ranking ke menu penuh (tahap 08)
> dikerjakan terpisah. Pengujian Tahap 05 mengisi `m1/m2/s` secara terkontrol untuk membuktikan
> algoritma dan tie-break bekerja. Tidak ada `std::sort`, `std::find`, `std::list`, atau `std::stack`.

## 1. Lokasi kode

| Materi | Fungsi | Lokasi |
|---|---|---|
| Sorting manual (Selection Sort) | `k07::rankingPrecedes` | `src/ranking.cpp:9` |
| Sorting manual (Selection Sort) | `k07::selectionSortRanking` | `src/ranking.cpp:22` |
| Filter VALID + bangun ranking | `k07::buildRanking` | `src/ranking.cpp:39` |
| Tampilan ranking + alur bertingkat | `k07::printRanking` | `src/ranking.cpp:51` |
| Searching manual (Linear Search) | `k07::linearSearchById` | `src/search.cpp:52` |
| Searching manual (Linear Search) | `k07::linearSearchByName` | `src/search.cpp:64` |
| Searching manual (Linear Search) | `k07::linearSearchByKeyword` | `src/search.cpp:76` |
| Bantuan pencocokan case-insensitive manual | `equalsIgnoreCase`, `containsIgnoreCase` | `src/search.cpp:16`, `src/search.cpp:28` |
| Menu pemanggil (alur nyata) | opsi menu 10 dan 11 | `src/main.cpp` (`case 10`, `case 11`) |
| Field skor pada record | `m1`, `m2`, `s` | `src/candidate.h` |

## 2. Selection Sort manual

### 2.1 Pseudocode

```
FUNCTION rankingPrecedes(a, b):
    jika a.s  != b.s  : RETURN a.s  > b.s      # skor akhir menurun
    jika a.m1 != b.m1 : RETURN a.m1 > b.m1     # tie-break M1 menurun
    jika a.m2 != b.m2 : RETURN a.m2 > b.m2     # tie-break M2 menurun
    RETURN a.idRute < b.idRute                 # tie-break ID menaik

FUNCTION selectionSortRanking(refs):
    n = jumlah refs
    untuk i = 0 .. n-2:
        best = i
        untuk j = i+1 .. n-1:
            jika rankingPrecedes(refs[j]->data, refs[best]->data):
                best = j
        jika best != i:
            tukar refs[i] dengan refs[best]      # tukar pointer Node (record utuh)
```

`buildRanking` hanya mengumpulkan `Node*` dengan `status == VALID` (traversal manual
`current = current->next`), lalu memanggil `selectionSortRanking`. Record
`DATA_INCOMPLETE`/`INVALID` tidak pernah masuk array ranking.

### 2.2 Tie-break

Aturan yang diterapkan: **S menurun → M1 menurun → M2 menurun → `id_rute` menaik**.

- Prompt Tahap 05 mewajibkan S menurun, lalu M1 menurun, lalu `id_rute` menaik.
- `docs/design.md` Bagian 7 (spesifikasi desain proyek) menambahkan refinement M2 menurun
  sebelum `id_rute`; aturan itu dipakai konsisten. M2 hanya menentukan ketika S **dan** M1 sama.
- Perbandingan memakai nilai `double` apa adanya (tanpa pembulatan). Record yang indikatornya
  identik menghasilkan S/M1/M2 yang identik persis, sehingga tie-break `id_rute` deterministik
  (mis. `R005` dan `R023` pada dataset seed 42).

### 2.3 "Tukar seluruh record" dan pointer

Selection Sort menukar **pointer `Node*`** pada array referensi. Setiap entri mewakili satu record
utuh, sehingga menukar entri sama dengan memindahkan record utuh ke posisi peringkat baru—tanpa
menyalin field dan tanpa membongkar `next`. Master linked list tetap utuh (urutan asli tidak
berubah); ranking hanya membaca melalui pointer. Ini sesuai `docs/design.md` Bagian 3.1 dan
dibuktikan test "pointer swap: urutan master linked list tidak berubah".

### 2.4 Trace (input urutan terbalik)

Data uji: `R001.s=10`, `R002.s=30`, `R003.s=20` (M1/M2 sama).

| Langkah | i | best awal | Perbandingan | best akhir | Aksi | refs |
|---|---:|---:|---|---:|---|---|
| 1 | 0 | 0 (R001,10) | R002(30)>10 → best=1; R003(20)>30? tidak | 1 | tukar refs[0]↔refs[1] | R002,R001,R003 |
| 2 | 1 | 1 (R001,10) | R003(20)>10 → best=2 | 2 | tukar refs[1]↔refs[2] | R002,R003,R001 |
| selesai | — | — | `i+1 < n` gagal (n=3) | — | — | R002,R003,R001 |

Hasil: `R002 (30) → R003 (20) → R001 (10)`; sesuai test "ranking urutan terbalik".

### 2.5 Tie-break trace

- S sama (80), M1 berbeda: `R001(m1=40,m2=90)` vs `R002(m1=60,m2=10)` → `R002` lebih dulu.
- S=70, M1=50 sama, M2 berbeda: `R003(m2=20)` vs `R004(m2=30)` → `R004` lebih dulu.
- S=M1=M2=60: `R006`, `R002`, `R004` → urut `R002, R004, R006`.

### 2.6 Kompleksitas

| Aspek | Kompleksitas | Keterangan |
|---|---|---|
| Perbandingan | O(n²) | `n(n−1)/2` perbandingan; dominan. |
| Pertukaran | O(n) | Maksimum `n−1` tukar pointer. |
| Memori tambahan | O(n) | Array `Node*` referensi (tidak menyalin record). |
| Filter VALID | O(n) | Satu traversal linked list. |

## 3. Linear Search manual

### 3.1 Pseudocode

```
FUNCTION linearSearchById(list, id):
    hasil = kosong
    cur = list.head
    selama cur != null:
        jika equalsIgnoreCase(cur->data.idRute, id): tambah cur ke hasil
        cur = cur->next
    RETURN hasil

FUNCTION linearSearchByName(list, keyword):
    hasil = kosong
    cur = list.head
    selama cur != null:
        jika containsIgnoreCase(cur->data.namaRute, keyword): tambah cur ke hasil
        cur = cur->next
    RETURN hasil

FUNCTION linearSearchByKeyword(list, keyword):
    hasil = kosong
    cur = list.head
    selama cur != null:
        jika equalsIgnoreCase(cur->data.idRute, keyword)
           ATAU containsIgnoreCase(cur->data.namaRute, keyword): tambah cur ke hasil
        cur = cur->next
    RETURN hasil
```

Pencarian menyusuri linked list satu per satu (tanpa `std::find`). Pencocokan ID bersifat
**persis tanpa membedakan huruf besar/kecil**; pencocokan nama bersifat **substring tanpa
membedakan huruf besar/kecil**. Pencarian mencakup seluruh record tersimpan (termasuk
`DATA_INCOMPLETE`/`INVALID`) karena tujuannya menemukan data; filter VALID hanya berlaku untuk
ranking. Kata kunci kosong pada pencarian nama dianggap cocok dengan semua record.

### 3.2 Trace

Dataset/master `R001 "Koridor Cendana"`, `R002 "Koridor Beringin"`:

| Pencarian | Kata kunci | Langkah | Hasil |
|---|---|---|---|
| ID | `r001` | cek R001 cocok (case-insensitive) | R001 |
| Nama | `cendana` | cek R001 mengandung "cendana" | R001 |
| Gabungan | `beringin` | R001 tidak; R002 nama cocok | R002 |
| Gabungan | `R001` | R001 ID cocok | R001 |
| Nama | `zzz` | R001, R002 tidak cocok | kosong |

### 3.3 Kompleksitas

| Operasi | Kompleksitas | Keterangan |
|---|---|---|
| `linearSearchById` | O(n·m) | `n` node, `m` panjang ID; kasus terburuk memeriksa semua node. |
| `linearSearchByName` | O(n·m·k) | Substring naive pada tiap record. |
| `linearSearchByKeyword` | O(n·(m + m·k)) | Gabungan ID + nama per node. |
| Memori hasil | O(r) | `r` = jumlah node yang cocok. |

Dengan `n = 30`, biaya linear ini sangat kecil dan cukup untuk skala simulasi.

## 4. Call Stack runtime

### 4.1 Rantai pemanggilan nyata

Tidak ada struktur `CallStack` buatan. Call Stack yang didokumentasikan adalah **call stack mesin**
yang terbentuk dari pemanggilan fungsi bertingkat pada kode nyata:

```
main()                         (src/main.cpp, menu opsi 10)
  └─ k07::printRanking()       (src/ranking.cpp:51)
       └─ k07::buildRanking()  (src/ranking.cpp:39)
            └─ k07::selectionSortRanking()  (src/ranking.cpp:22)
                 └─ k07::rankingPrecedes()  (src/ranking.cpp:9)
```

Untuk pencarian, rantainya:

```
main()                          (src/main.cpp, menu opsi 11)
  └─ k07::linearSearchByKeyword()  (src/search.cpp:76)
       └─ k07::containsIgnoreCase() / k07::equalsIgnoreCase()
```

### 4.2 Bukti runtime (gdb backtrace)

Perintah (binary dibangun dengan `-g -O0`):

```
$ g++ -std=c++17 -Wall -Wextra -pedantic -g -O0 \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp \
    src/ranking.cpp src/search.cpp src/main.cpp -o /tmp/opencode/app_gdb
$ printf '10\n0\n' > /tmp/opencode/gdb_input.txt
$ gdb -q -batch -ex 'break k07::rankingPrecedes' \
    -ex 'run < /tmp/opencode/gdb_input.txt' -ex 'bt' /tmp/opencode/app_gdb
```

Keluaran aktual:

```
Breakpoint 1, k07::rankingPrecedes (left=..., right=...) at src/ranking.cpp:10
#0  k07::rankingPrecedes (...) at src/ranking.cpp:10
#1  k07::selectionSortRanking (refs=std::vector of length 30, ...) at src/ranking.cpp:27
#2  k07::buildRanking (list=...) at src/ranking.cpp:47
#3  k07::printRanking (out=..., list=...) at src/ranking.cpp:52
#4  main (...) at src/main.cpp:208
```

Stack frame `#0`–`#4` menunjukkan urutan masuk (push) dan akan keluar (pop) secara LIFO:
`rankingPrecedes` kembali ke `selectionSortRanking`, lalu `buildRanking`, `printRanking`, dan
`main`. Inilah Call Stack runtime yang sesungguhnya.

## 5. Pengujian

Test otomatis: `tests/test_stage05.cpp` — **36/36 PASS**. Cakupan wajib:

- Data kosong: ranking kosong, sort aman, pencarian tidak ditemukan, pesan informatif.
- Satu elemen: ranking satu node, pencarian ID/nama ditemukan.
- Urutan terbalik: Selection Sort menghasilkan S menurun.
- Skor seri: tie-break M1, M2, lalu `id_rute` menaik.
- Hanya VALID yang diranking; `DATA_INCOMPLETE`/`INVALID` dikecualikan.
- Master linked list tidak berubah; referensi ranking menunjuk node yang sama.
- Target ditemukan/tidak ditemukan (ID, nama, gabungan; case-insensitive).
- Dataset nyata 30 record: ranking 30 VALID, `R005` sebelum `R023` saat seri.

Log lengkap perintah dan hasil ada di `docs/stage05_test_log.md`.

## 6. Asumsi dan batasan

1. `m1/m2/s` diisi tahap 06–08; Tahap 05 hanya menyediakan mekanisme sorting dan pengujiannya.
2. Tie-break mengikuti desain proyek (S→M1→M2→ID). Bila kebijakan resmi berbeda, sesuaikan
   `rankingPrecedes` saja.
3. Perbandingan `double` memakai nilai presisi internal tanpa pembulatan; tampilan 2 desimal
   hanya di lapisan cetak.
4. Normalisasi min–maks, bobot, dan formula tidak diubah di tahap ini (dikerjakan tahap 06–08).
5. Kategori skor belum ditetapkan; ranking bersifat ordinal.
