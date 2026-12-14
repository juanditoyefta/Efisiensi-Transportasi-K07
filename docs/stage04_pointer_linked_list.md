# Tahap 04 — Pointer, Linked List Manual, dan CRUD

> Dokumen ini menjelaskan implementasi **Tahap 04** untuk K07 Efisiensi Transportasi Publik.
> Fokus: `struct Candidate`, `struct Node`, singly linked list manual, operasi CRUD,
> pemuatan CSV dengan validasi, dan analisis kompleksitas.
> Bobot/formula K07 tidak diubah pada tahap ini; perhitungan skor belum diimplementasikan.

## 1. File implementasi

| File | Peran |
|---|---|
| `src/candidate.h`, `src/candidate.cpp` | `struct Candidate`, `struct RawCandidateFields`, parsing, validasi status, format tampilan. |
| `src/linked_list.h`, `src/linked_list.cpp` | `struct Node`, `class LinkedList` manual dengan `head`, `tail`, `next`, `count`. |
| `src/csv_loader.h`, `src/csv_loader.cpp` | Muat CSV dengan validasi dan pelaporan nomor baris; bersifat atomik. |
| `src/main.cpp` | Menu console CRUD tahap 04. |
| `tests/test_stage04.cpp` | Uji validasi, list kosong/satu/banyak node, duplikat, ID hilang, hapus semua posisi, move/clear, dan pemuatan CSV. |

## 2. Struktur data

### 2.1 `Candidate`

Field mentah mengikuti spesifikasi K07: `idRute`, `namaRute`, `jarakKm`, `waktuTempuhMenit`,
`tingkatKemacetan`, `kapasitasPenumpang`, `penumpangAktual`, `frekuensiPerHari`, ditambah metadata
`dataOrigin` dan `seed`.

Setiap field inti memiliki penanda `has*` (mis. `hasJarakKm`). Penanda ini membedakan field kosong
atau tidak dapat diparse dari nilai numerik 0. Status akhir:

- `VALID` — semua field inti terisi, dapat diparse, dan berada dalam domain.
- `DATA_INCOMPLETE` — ada field inti kosong, token tidak dikenal (`-`, `N/A`, `null`, `unknown`, `?`),
  atau tidak dapat diparse.
- `INVALID` — semua field terisi, tetapi ada nilai di luar domain:
  `jarak <= 0`, `waktu <= 0`, `kemacetan` bukan 0–4, `kapasitas <= 0`, `penumpang < 0`,
  `frekuensi <= 0`.

`penumpangAktual > kapasitasPenumpang` tetap `VALID` sesuai revisi `PROJECT_SPEC.md`.
Hanya record `VALID` yang dapat masuk linked list master pada tahap ini.

### 2.2 `Node` dan `LinkedList`

```text
Node { Candidate data; Node* next; }

LinkedList
  head_  -> node pertama (nullptr jika kosong)
  tail_  -> node terakhir (nullptr jika kosong)
  count_ -> jumlah node
```

Linked list diimplementasikan manual: tidak memakai `std::list`, tidak ada container STL yang
menggantikan operasi pointer. `std::vector` hanya dipakai sebagai buffer sementara saat memuat CSV,
bukan sebagai struktur master.

## 3. Pointer dan alamat secara konseptual

- Setiap node dialokasikan dengan `new Node(value)`. Alamat node adalah lokasi objek di memori
  (ditampilkan konseptual lewat `static_cast<const void*>(node)` pada menu **Peta pointer**).
  Alamat aktual berubah setiap eksekusi dan tidak boleh dianggap identitas permanen.
- `head_` menyimpan alamat node pertama; `tail_` menyimpan alamat node terakhir.
- `next` menyimpan alamat node berikutnya; node terakhir memiliki `next == nullptr`.
- Traversal dilakukan manual: `for (Node* cur = head_; cur != nullptr; cur = cur->next)`.
  Setiap iterasi membaca `cur->data` dan memindahkan pointer ke alamat berikutnya.
- Sebelum dereference, pointer selalu diperiksa terhadap `nullptr`
  (`findById`, `removeById`, `updateById`, `removeHead`, `removeTail`).
- Kepemilikan memori ada pada `LinkedList`. Destructor memanggil `clear()`, yang menyimpan
  `next` sebelum `delete` agar tidak mengakses node yang sudah dibebaskan.
- Copy constructor dan copy assignment dihapus untuk mencegah dua list memegang pointer yang sama
  (risiko double free). Move constructor/assignment memindahkan `head_`, `tail_`, dan `count_`,
  lalu mengosongkan sumber sehingga tetap hanya satu pemilik.
- `clear()` mengembalikan `head_`, `tail_`, dan `count_` ke keadaan kosong, sehingga aman dipanggil
  berulang (tidak ada dangling pointer atau double free).

## 4. Operasi dan kompleksitas

| Operasi | Implementasi | Kompleksitas | Catatan |
|---|---|---|---|
| `append` | Cek duplikat ID, tautkan setelah `tail_` | O(n) total | Pencarian duplikat O(n); penautan O(1). |
| `prepend` | Cek duplikat ID, sisip di `head_` | O(n) total | Pencarian duplikat O(n); penyisipan O(1). |
| `findById` | Linear search manual | O(n) | Berhenti pada kecocokan pertama. |
| `updateById` | Cari node, cek ID baru, salin data | O(n) | Tidak mengubah posisi/pointer node. |
| `removeById` | Cari node, tautkan `previous->next` | O(n) | Menangani hapus awal/tengah/akhir. |
| `removeHead` | Pindahkan `head_` | O(1) | `tail_` dinull jika list menjadi kosong. |
| `removeTail` | Telusuri sampai sebelum `tail_` | O(n) | Karena singly linked list tidak punya `prev`. |
| `clear` | Telusuri dan `delete` semua node | O(n) | Aman berulang. |
| `print` / `printPointers` | Traversal penuh | O(n) | Menampilkan data atau alamat node. |
| Muat CSV | Baca semua baris, validasi, commit | O(m) | `m` = jumlah baris; commit atomik. |

## 5. CRUD dan menu console

Menu tahap 04: tampilkan data, tambah di akhir, ubah berdasarkan ID, hapus berdasarkan ID,
cari berdasarkan ID, jumlah node, peta pointer, muat ulang CSV, kosongkan list, keluar.

Aturan CRUD:

- Tambah menolak record non-`VALID` dan menolak ID duplikat.
- Ubah mencari ID lama; ID baru yang menabrak ID lain ditolak (`DuplicateId`).
- Hapus berdasarkan ID bekerja untuk posisi awal, tengah, dan akhir.
- ID tidak ditemukan menghasilkan pesan, bukan crash.
- Input non-numerik pada pilihan menu ditolak; EOF mengakhiri loop.

## 6. Pemuatan CSV dan validasi

`loadCsvIntoList(path, target)` membaca seluruh baris ke buffer sementara `std::vector<Candidate>`.
Setiap baris divalidasi dengan `buildCandidate`. Baris yang gagal parse atau di luar domain dicatat
beserta **nomor baris** dan statusnya. Pemuatan bersifat **atomik**:

- Jika ada satu saja baris bermasalah, atau file tidak berisi record valid, `target` tidak diubah.
- Tidak ada record parsial yang dimasukkan.
- Jika semua baris valid, `target` dibersihkan lalu diisi record hasil parse.

Dengan demikian dataset lama tetap aman saat file masukan rusak, dan nomor baris bermasalah dapat
dilaporkan untuk perbaikan.

## 7. Bukti pengujian

Perintah dan hasil aktual ada di `docs/stage04_test_log.md`. Ringkas:

- Build `-Wall -Wextra -pedantic`: bersih tanpa peringatan.
- Uji `tests/test_stage04.cpp`: **75/75 PASS**.
- Build ulang dengan AddressSanitizer + UndefinedBehaviorSanitizer: **75/75 PASS**, tanpa laporan
  kebocoran memori, double free, atau UB.
- Smoke test menu `app`: muat 30 record, tambah, cari, hapus, kosongkan, muat ulang berjalan.

## 8. Batasan tahap ini dan lanjutan

- Belum ada perhitungan M1/M2/S (tahap 06–07), sorting/ranking dan searching lanjutan (tahap 05),
  stack riwayat (tahap 09), serta simpan ke file (tahap 09).
- Menu tahap 04 hanya untuk CRUD dan inspeksi pointer; integrasi penuh dilakukan pada tahap 08.
- Kategori skor belum ditetapkan; tidak ada ambang kategori yang dikarang.
