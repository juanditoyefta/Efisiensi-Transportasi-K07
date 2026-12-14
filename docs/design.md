# Design — K07 Efisiensi Transportasi Publik (Tahap 02)

> Dokumen desain untuk **Tahap 02: IPO, pseudocode, flowchart, dan kompleksitas**.
> Belum berisi source code aplikasi. Acuan: `PROJECT_SPEC.md` (sudah direvisi), `00_README.md`, `AGENTS.md`.
> Bobot/formula tidak diubah: M1 (35/40/25), M2 (50/30/20), `S = 0.50·M1 + 0.50·M2`.

---

## 1. IPO keseluruhan

| Bagian | Isi |
|---|---|
| **Input** | Tepat 30 record rute sintetis (seed `42`) dengan field `id_rute`, `nama_rute`, `jarak_km`, `waktu_tempuh_menit`, `tingkat_kemacetan` (0–4), `kapasitas_penumpang`, `penumpang_aktual`, `frekuensi_per_hari`; ditambah pilihan menu pengguna. |
| **Proses** | Muat/bangkitkan data → validasi status → hitung okupansi → normalisasi min–maks dalam satu dataset/skenario → skor indikator → agregasi M1/M2 → skor akhir S → sorting/ranking → searching → riwayat stack → simpan/muat file. |
| **Output** | Tabel data + status, skor indikator/M1/M2/S (2 desimal), ranking hanya VALID, hasil pencarian, ringkasan status, riwayat aksi, konfirmasi simpan/muat. |

## 2. IPO per modul

### 2.1 M1 — Rute

| Bagian | Isi |
|---|---|
| **Input** | Untuk setiap record VALID: `jarak_km`, `waktu_tempuh_menit`, `tingkat_kemacetan`. |
| **Proses** | Cari `min/max` jarak dan waktu di antara record VALID pada dataset/skenario yang sama → skor COST jarak dan waktu (atau 50 bila `max==min`) → ubah kemacetan ordinal 0–4 menjadi 100/75/50/25/0 → `M1 = 0.35·skor_jarak + 0.40·skor_waktu + 0.25·skor_kemacetan`. |
| **Output** | `score_jarak`, `score_waktu`, `score_kemacetan`, `M1` (presisi internal penuh). |

### 2.2 M2 — Kapasitas

| Bagian | Isi |
|---|---|
| **Input** | Untuk setiap record VALID: `kapasitas_penumpang`, `penumpang_aktual`, `frekuensi_per_hari`. |
| **Proses** | `okupansi = penumpang_aktual / kapasitas_penumpang × 100` (kapasitas > 0 dijamin validasi) → `skor_okupansi = max(0, 100 − abs(okupansi − 70) × 100 / 70)` lalu dibatasi [0,100] → skor kapasitas dan frekuensi BENEFIT min–maks (atau 50 bila `max==min`) → `M2 = 0.50·skor_kapasitas + 0.30·skor_okupansi + 0.20·skor_frekuensi`. |
| **Output** | `score_kapasitas`, `score_okupansi`, `score_frekuensi`, `M2` (presisi internal penuh). |

**Catatan:** `penumpang_aktual > kapasitas_penumpang` **tetap VALID**; rumus okupansi menghasilkan skor turun dan tidak negatif. Target okupansi 70% adalah asumsi simulasi, bukan standar resmi.

## 3. Struktur data

### 3.1 Candidate

Struktur konseptual (bukan source code aplikasi). Semua skor disimpan sebagai `double`; status dan penanda kelengkapan dipakai saat validasi.

| Field | Tipe konseptual | Peran |
|---|---|---|
| `id_rute` | string | Identitas unik. |
| `nama_rute` | string | Nama koridor fiktif. |
| `jarak_km` | double | Indikator M1. |
| `waktu_tempuh_menit` | double | Indikator M1. |
| `tingkat_kemacetan` | int 0–4 | Indikator M1 (ordinal COST). |
| `kapasitas_penumpang` | int | Indikator M2. |
| `penumpang_aktual` | int | Dasar okupansi M2. |
| `frekuensi_per_hari` | int | Indikator M2. |
| `has_*` | bool per field | Menandai field wajib terisi/terparse (mendeteksi DATA_INCOMPLETE). |
| `status` | enum {VALID, DATA_INCOMPLETE, INVALID} | Status record. |
| `alasan_status` | string | Alasan singkat untuk status non-VALID. |
| `score_jarak`, `score_waktu`, `score_kemacetan` | double | Skor indikator M1. |
| `score_kapasitas`, `score_okupansi`, `score_frekuensi` | double | Skor indikator M2. |
| `m1`, `m2`, `s` | double | Skor modul dan skor akhir. |

### 3.2 Node (linked list manual)

| Field | Tipe konseptual | Peran |
|---|---|---|
| `data` | Candidate | Record rute. |
| `next` | Node* | Pointer ke node berikutnya; `nullptr` di akhir. |

- **Master data** disimpan sebagai **singly linked list manual** dengan `head`, `tail`, dan `count`. Tidak memakai `std::list`.
- **Pointer**: traversal `cur = cur->next`; akses record melalui `cur->data`; `tail` memungkinkan append O(1); hapus/ubah setelah pencarian memanipulasi `next` secara manual.
- **Ranking** tidak mengubah urutan linked list: dibuat array `Node*` sebagai referensi, lalu Selection Sort manual mengurutkan **pointer** berdasarkan `s` menurun. Ini menunjukkan pointer + sorting manual tanpa menyalin seluruh record.
- **Stack riwayat** memakai node terpisah `ActionNode { string aksi; string detail; ActionNode* next; }` dengan `top`; push/pop/peek di kepala → O(1).

## 4. Pseudocode tingkat desain

### 4.1 Alur utama
```
START
  dataset = muat_atau_bangkitkan(30, seed=42)
  validasi_semua(dataset)
  ulangi
    tampilkan_menu()
    pilih = baca_pilihan()
    jika pilih == DATA      -> tampilkan_data(dataset)
    jika pilih == TAMBAH    -> tambah_rute(dataset, input); validasi ulang; push riwayat
    jika pilih == UBAH      -> ubah_rute(dataset, id_rute, input); validasi ulang; push riwayat
    jika pilih == HAPUS     -> hapus_rute(dataset, id_rute); push riwayat
    jika pilih == HITUNG    -> hitung_semua_skor(dataset)
    jika pilih == RANKING   -> hitung_semua_skor(dataset); selection_sort_ranking(dataset)
    jika pilih == CARI      -> linear_search(dataset, kata_kunci)
    jika pilih == RIWAYAT   -> tampilkan_stack(top)
    jika pilih == SIMPAN    -> simpan_file(dataset, nama_file)
    jika pilih == MUAT      -> muat_file(nama_file)
    jika pilih == KELUAR    -> berhenti
  sampai berhenti
END
```

### 4.2 Validasi record
```
FUNCTION validasi(record):
  jika ada field wajib kosong/tidak dapat diparse:
      status = DATA_INCOMPLETE; catat field; RETURN
  jika jarak <= 0 atau waktu <= 0 atau kemacetan bukan 0..4:
      status = INVALID; catat alasan; RETURN
  jika kapasitas <= 0 atau penumpang < 0 atau frekuensi <= 0:
      status = INVALID; catat alasan; RETURN
  status = VALID
  (penumpang > kapasitas TIDAK membuat INVALID)
```

### 4.3 Hitung skor
```
FUNCTION hitung_semua_skor(dataset):
  valid = kumpulan record VALID
  jika valid kosong: laporkan; RETURN
  minta min/max jarak, waktu, kapasitas, frekuensi dari valid
  untuk setiap record di valid:
      skor_jarak   = COST(jarak, minJarak, maxJarak)
      skor_waktu   = COST(waktu, minWaktu, maxWaktu)
      skor_kemacetan = ORDINAL_COST(kemacetan)
      okupansi = penumpang / kapasitas * 100
      skor_okupansi = max(0, 100 - abs(okupansi - 70) * 100 / 70)
      skor_kapasitas = BENEFIT(kapasitas, minKapasitas, maxKapasitas)
      skor_frekuensi = BENEFIT(frekuensi, minFrekuensi, maxFrekuensi)
      m1 = 0.35*skor_jarak + 0.40*skor_waktu + 0.25*skor_kemacetan
      m2 = 0.50*skor_kapasitas + 0.30*skor_okupansi + 0.20*skor_frekuensi
      s  = 0.50*m1 + 0.50*m2

FUNCTION COST(x, lo, hi):
  jika hi == lo: RETURN 50
  RETURN 100 * (hi - x) / (hi - lo)

FUNCTION BENEFIT(x, lo, hi):
  jika hi == lo: RETURN 50
  RETURN 100 * (x - lo) / (hi - lo)
```

### 4.4 Sorting/ranking (Selection Sort manual)
```
FUNCTION selection_sort_ranking(dataset):
  ref = array pointer ke node VALID
  untuk i = 0 .. n-2:
      idxMax = i
      untuk j = i+1 .. n-1:
          jika lebih_tinggi(ref[j], ref[idxMax]): idxMax = j
      tukar(ref[i], ref[idxMax])
  tampilkan skor 2 desimal
```

### 4.5 Searching (Linear Search manual)
```
FUNCTION linear_search(dataset, kata_kunci):
  cur = head
  hasil = kosong
  selama cur != null:
      jika cocok(cur->data.id_rute, kata_kunci)
         atau cocok(cur->data.nama_rute, kata_kunci):
          tambahkan cur->data ke hasil
      cur = cur->next
  RETURN hasil
```

### 4.6 Stack LIFO & penyimpanan
```
FUNCTION push(top, aksi, detail):
  baru = node_aksi(aksi, detail)
  baru->next = top; top = baru; RETURN top

FUNCTION pop(top):
  jika top == null: RETURN null
  node = top; top = top->next; RETURN node

FUNCTION simpan_file(dataset, nama):
  buka file tulis; jika gagal -> pesan error
  tulis header + tepat satu baris per record
  tutup file; catat aksi ke stack

FUNCTION muat_file(nama):
  buka file baca; jika gagal -> pesan error, data lama tetap; RETURN gagal
  sementara = struktur kosong
  daftar_masalah = kosong
  untuk setiap baris data dengan nomor_baris:
      jika tidak dapat diparse:
          tambahkan (nomor_baris, DATA_INCOMPLETE) ke daftar_masalah
      selain itu jika di luar domain:
          tambahkan (nomor_baris, INVALID) ke daftar_masalah
      selain itu:
          tambahkan record VALID ke sementara
  jika daftar_masalah tidak kosong:
      laporkan semua nomor baris bermasalah beserta statusnya
      data lama tetap; RETURN gagal
  jika sementara kosong:
      laporkan file tidak berisi record; data lama tetap; RETURN gagal
  ganti dataset dengan sementara; catat riwayat; RETURN berhasil
```

## 5. Menu aplikasi (rencana)

| No | Menu | Aksi |
|---:|---|---|
| 1 | Muat/bangkitkan 30 data | Bangkitkan dataset seed `42` atau muat dari file. |
| 2 | Tampilkan data | Tabel record + status + alasan non-VALID. |
| 3 | Tambah rute | Input record baru; validasi; push riwayat. |
| 4 | Ubah rute | Cari ID; ubah field; validasi ulang; push riwayat. |
| 5 | Hapus rute | Cari ID; hapus node; push riwayat. |
| 6 | Hitung skor | Hitung M1, M2, S untuk record VALID. |
| 7 | Ranking | Selalu panggil hitung skor lebih dulu, lalu Selection Sort manual; hanya VALID. |
| 8 | Cari rute | Linear Search manual berdasarkan ID/nama. |
| 9 | Riwayat aksi | Tampilkan stack LIFO. |
| 10 | Simpan ke file | Tulis dataset; catat riwayat. |
| 11 | Muat dari file | Baca + validasi ulang. |
| 12 | Ringkasan status | Jumlah VALID / DATA_INCOMPLETE / INVALID. |
| 0 | Keluar | Akhiri program. |

## 6. Validasi dan error handling

- **Parsing input**: input non-numerik → pesan kesalahan, ulangi tanpa crash.
- **Field kosong/tidak diketahui** (`-`, `N/A`, string kosong) → `DATA_INCOMPLETE`, bukan 0.
- **Di luar rentang** (`jarak ≤ 0`, `waktu ≤ 0`, kemacetan bukan 0–4, `kapasitas ≤ 0`, `penumpang < 0`, `frekuensi ≤ 0`) → `INVALID`.
- **`penumpang_aktual > kapasitas`** → tetap `VALID` (ditangani rumus okupansi).
- **`max == min`** saat normalisasi → skor indikator 50, alasan dicatat.
- **ID duplikat** → tolak penambahan/ubah, tampilkan pesan.
- **Operasi pada list kosong / ID tidak ditemukan** → pesan informatif, bukan crash.
- **File tidak ditemukan / gagal tulis** → pesan error; dataset lama tidak rusak.
- **Muat file tidak atomik** → baris dibaca ke struktur sementara; dataset hanya diganti jika **semua** baris berhasil diparse dan VALID. Jika ada baris bermasalah, laporkan nomor barisnya (unparseable = `DATA_INCOMPLETE`, di luar domain = `INVALID`) dan data lama tetap dipakai.
- **Pembagian dengan nol** dicegah karena `kapasitas ≤ 0` sudah `INVALID`.
- Skor internal tidak dibulatkan; pembulatan hanya saat menampilkan 2 desimal.

## 7. Aturan ranking

1. Hanya record **VALID** yang dihitung dan diranking.
2. Urutkan menurun berdasarkan skor akhir `S`.
3. Tie-break deterministik: `S` menurun → `M1` menurun → `M2` menurun → `id_rute` menaik.
4. Tampilkan skor 2 desimal; nilai internal tetap presisi penuh.
5. Kategori (mis. Sangat Efisien/Efisien) **belum ditetapkan** oleh spesifikasi K07; tidak diberi ambang angka diam-diam. Ranking bersifat ordinal sampai kategori disetujui.

## 8. Flowchart (Mermaid)

### 8.1 Alur utama
```mermaid
flowchart TD
    A["Mulai"] --> B["Muat atau bangkitkan 30 data seed 42"]
    B --> C["Validasi status record"]
    C --> D["Tampilkan menu"]
    D --> E{"Pilihan"}
    E -->|"Data"| F["Tampilkan data dan status"]
    E -->|"Hitung"| G["Hitung M1 M2 S"]
    E -->|"Ranking"| H["Hitung skor lalu Selection Sort manual"]
    E -->|"Cari"| I["Linear Search manual"]
    E -->|"Riwayat"| J["Tampilkan stack LIFO"]
    E -->|"Simpan atau Muat"| K["File handling"]
    E -->|"Keluar"| L["Selesai"]
    F --> D
    G --> D
    H --> D
    I --> D
    J --> D
    K --> D
```

### 8.2 Input dan validasi
```mermaid
flowchart TD
    A["Input record"] --> B{"Semua field wajib terisi"}
    B -->|"Tidak"| C["DATA_INCOMPLETE"]
    B -->|"Ya"| D{"Semua nilai dapat diparse"}
    D -->|"Tidak"| C
    D -->|"Ya"| E{"Nilai dalam domain"}
    E -->|"Tidak"| F["INVALID"]
    E -->|"Ya"| G["VALID"]
    C --> H["Tidak dihitung dan tidak diranking"]
    F --> H
    G --> I["Dapat dihitung dan diranking"]
```

### 8.3 Hitung skor
```mermaid
flowchart TD
    A["Kumpulan record VALID"] --> B["Cari min dan max jarak, waktu, kapasitas, frekuensi"]
    B --> C{"max sama dengan min"}
    C -->|"Ya"| D["Skor indikator 50"]
    C -->|"Tidak"| E["Skor COST atau BENEFIT min-maks"]
    D --> F["Okupansi sama dengan penumpang dibagi kapasitas kali 100"]
    E --> F
    F --> G["Skor okupansi max 0 dari 100 dikurangi selisih 70"]
    G --> H["M1 sama dengan 0.35 jarak + 0.40 waktu + 0.25 kemacetan"]
    H --> I["M2 sama dengan 0.50 kapasitas + 0.30 okupansi + 0.20 frekuensi"]
    I --> J["S sama dengan 0.50 M1 + 0.50 M2"]
    J --> K["Simpan presisi internal"]
```

### 8.4 Sorting dan ranking
```mermaid
flowchart TD
    A["Mulai ranking"] --> B["Kumpulkan pointer node VALID"]
    B --> C["i sama dengan 0"]
    C --> D{"i kurang dari n-1"}
    D -->|"Tidak"| E["Tampilkan ranking skor 2 desimal"]
    D -->|"Ya"| F["idxMax sama dengan i"]
    F --> G["j sama dengan i+1"]
    G --> H{"j kurang dari n"}
    H -->|"Ya"| I{"ref j lebih tinggi dari ref idxMax"}
    I -->|"Ya"| J["idxMax sama dengan j"]
    I -->|"Tidak"| K["j bertambah"]
    J --> K
    K --> G
    H -->|"Tidak"| L["Tukar ref i dengan ref idxMax"]
    L --> M["i bertambah"]
    M --> D
    E --> N["Selesai"]
```

### 8.5 Searching
```mermaid
flowchart TD
    A["Mulai pencarian"] --> B["cur sama dengan head"]
    B --> C{"cur tidak null"}
    C -->|"Tidak"| D["Tampilkan hasil"]
    C -->|"Ya"| E{"id atau nama cocok"}
    E -->|"Ya"| F["Tambahkan record ke hasil"]
    E -->|"Tidak"| G["Lanjut"]
    F --> G
    G --> H["cur sama dengan cur next"]
    H --> C
    D --> I["Selesai"]
```

### 8.6 Penyimpanan
```mermaid
flowchart TD
    A["Mulai simpan atau muat"] --> B{"Mode"}
    B -->|"Simpan"| C{"File dapat dibuka untuk tulis"}
    C -->|"Tidak"| D["Tampilkan error, data tidak berubah"]
    C -->|"Ya"| E["Tulis header dan satu baris per record"]
    E --> F["Tutup file dan catat riwayat"]
    B -->|"Muat"| G{"File dapat dibuka untuk baca"}
    G -->|"Tidak"| D
    G -->|"Ya"| H["Baca semua baris ke struktur sementara"]
    H --> I["Parse dan validasi tiap baris"]
    I --> J{"Minimal satu baris dan semua VALID"}
    J -->|"Tidak"| K["Laporkan nomor baris bermasalah atau file kosong, data lama tetap"]
    J -->|"Ya"| L["Ganti dataset dengan struktur sementara"]
    L --> M["Catat riwayat"]
    D --> N["Selesai"]
    F --> N
    K --> N
    M --> N
```

## 9. Analisis kompleksitas

| Operasi | Kompleksitas | Keterangan |
|---|---|---|
| Validasi seluruh dataset | O(n) | Satu lintasan; `n = 30`. |
| Hitung min/max + skor | O(n) | Beberapa lintasan linear tetap O(n). |
| Selection Sort ranking | O(n²) | Perbandingan dominan; tukar pointer O(1). |
| Linear Search | O(n) | Kasus terburuk memeriksa semua node. |
| Traversal linked list | O(n) | Mengikuti `next` satu per satu. |
| Append dengan `tail` | O(1) | Tanpa traversal. |
| Insert di kepala | O(1) | Manipulasi pointer. |
| Hapus/ubah by ID | O(n) | Perlu pencarian node lebih dulu. |
| Stack push/pop/peek | O(1) | Operasi di `top`; jika implementasi linked stack benar. |
| Simpan/muat file | O(n) | Satu baris per record. |

## 10. Keputusan desain dan asumsi

1. **Himpunan normalisasi** = record VALID dalam dataset/skenario yang sama (konsisten dengan `PROJECT_SPEC.md`; asumsi perlu konfirmasi bila data dictionary tersedia).
2. **Ranking** memakai array `Node*` agar linked list tetap utuh dan pointer terlihat bermakna.
3. **Stack** menyimpan riwayat aksi (teks aksi + detail) untuk mendukung undo/tampil riwayat.
4. **Kategori skor** belum ditetapkan; tidak ada ambang angka yang diterapkan pada tahap ini.
5. **File** direncanakan menyimpan seluruh field mentah; status dihitung ulang saat muat untuk konsistensi.
6. Belum ada source code, build, atau test pada tahap ini.
