# Data Dictionary — Dataset Sintetis K07 (Tahap 03)

> Dataset simulasi akademik untuk **K07 Efisiensi Transportasi Publik**.
> Seluruh record **fiktif**; tidak memakai identitas orang, warga, pelanggan, atau rute nyata.
> Dokumen workbook data dictionary dari dosen tidak tersedia; nama/rentang kolom di sini adalah
> **asumsi sementara** yang diturunkan dari spesifikasi K07 dan harus dicocokkan bila workbook diberikan.

## 1. Berkas dan reproduksibilitas

| Item | Nilai |
|---|---|
| Dataset | `data/dataset_synthetic.csv` |
| Generator | `tools/generate_data.cpp` (C++17, standard library) |
| Jumlah record | tepat **30** baris data (di luar header) |
| Seed default | **42** |
| `data_origin` | **SYNTHETIC** (konstan pada setiap baris) |
| Urutan | `R001` sampai `R030` |
| Build | `g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data` |
| Jalankan | `./generate_data` |
| Reproducible | Seed sama + generator sama menghasilkan dataset yang sama. |

## 2. Definisi kolom

| Kolom | Tipe | Satuan | Rentang sah | Rentang aktual (seed 42) | Definisi |
|---|---|---|---|---|---|
| `id_rute` | string | — | unik, `R001`–`R030` | 30 ID unik | Identitas record. |
| `nama_rute` | string | — | teks fiktif | 30 nama fiktif | Nama koridor simulasi (nama tumbuhan, bukan rute nyata). |
| `jarak_km` | double (1 desimal) | km | > 0 | 4.9–78.6 | Panjang rute; indikator M1 (COST). |
| `waktu_tempuh_menit` | double (1 desimal) | menit | > 0 | 20.5–113.2 | Waktu tempuh; indikator M1 (COST). |
| `tingkat_kemacetan` | int | level | 0–4 | 0–4 (lihat distribusi) | Level kemacetan ordinal; indikator M1 (COST). |
| `kapasitas_penumpang` | int | penumpang | > 0 | 15–87 | Kapasitas kendaraan; indikator M2 (BENEFIT). |
| `penumpang_aktual` | int | penumpang | ≥ 0 | 10–68 | Penumpang aktual; dasar okupansi M2. **Boleh > kapasitas** dan tetap VALID. |
| `frekuensi_per_hari` | int | kali/hari | > 0 | 1–21 | Frekuensi layanan; indikator M2 (BENEFIT). |
| `data_origin` | string | — | `SYNTHETIC` | `SYNTHETIC` (30/30) | Penanda data sintetis. |
| `seed` | int | — | `42` | `42` (30/30) | Seed generator. |

**Status record:** seluruh 30 record utama dirancang **VALID** menurut `PROJECT_SPEC.md`.
Record `DATA_INCOMPLETE`/`INVALID` tidak dicampur ke dataset utama; bila diperlukan untuk pengujian,
harus dibuat sebagai **test fixture terpisah** dan ditandai eksplisit (tidak menyamarkan data kosong sebagai 0).

## 3. Distribusi dan hubungan yang dibangun

Data dibangkitkan dari **6 skenario/arketipe** yang diulang bergiliran (masing-masing 5 record).
Variabel tidak independen penuh: waktu diturunkan dari jarak, kecepatan, dan kemacetan; frekuensi
dipengaruhi jarak; kapasitas dan okupansi mengikuti karakter layanan. Ini hubungan **sebab-skenario
simulasi**, bukan klaim kausalitas empiris.

| Arketipe | Jarak (km) | Kecepatan (km/jam) | Kemacetan | Kapasitas | Rasio okupansi target | Frekuensi/hari |
|---|---:|---:|---:|---:|---:|---:|
| Pusat padat | 4–12 | 16–24 | 3–4 | 40–70 | 0.95–1.30 | 12–20 |
| Pusat sepi | 5–14 | 18–26 | 2–4 | 30–50 | 0.35–0.65 | 6–12 |
| Feeder pinggiran | 8–20 | 20–30 | 1–3 | 12–28 | 0.55–0.85 | 10–18 |
| Antarkota | 35–80 | 45–65 | 0–2 | 60–90 | 0.55–0.80 | 2–6 |
| BRT sedang | 10–25 | 22–32 | 1–3 | 55–85 | 0.62–0.78 | 8–14 |
| Koridor sekolah | 3–10 | 15–22 | 2–4 | 24–45 | 1.05–1.45 | 14–22 |

Rumus pembangkitan (ringkas):

- `waktu_tempuh_menit ≈ jarak_km / kecepatan × 60 × (1 + 0.15 × kemacetan) + noise`, minimal 3 menit.
- `penumpang_aktual = round(kapasitas × rasio_okupansi)`; rasio > 1 menghasilkan penumpang di atas kapasitas.
- `frekuensi_per_hari = acak(arketipe) − floor(jarak_km / 25)`, minimal 1.
- Jarak dan waktu ditulis dengan 1 desimal; nilai lain bilangan bulat.

### 3.1 Distribusi aktual (seed 42)

| Ukuran | Hasil |
|---|---|
| Jumlah record | 30 |
| ID unik | 30 |
| Nilai di luar domain | 0 |
| `data_origin=SYNTHETIC` | 30/30 |
| `seed=42` | 30/30 |
| Penumpang > kapasitas | **10 record** (tetap VALID) |
| Okupansi 65–75% (dekat target 70%) | 13 record |
| Kemacetan level 0/1/2/3/4 | 2 / 6 / 10 / 8 / 4 |
| Jarak km min–maks | 4.9–78.6 |
| Waktu menit min–maks | 20.5–113.2 |
| Kapasitas min–maks | 15–87 |
| Penumpang aktual min–maks | 10–68 |
| Frekuensi min–maks | 1–21 |

### 3.2 Fixture edge case yang disengaja

- **Kemacetan level 0** dijamin ada (record pertama arketipe antarkota).
- **Kemacetan level 4** dijamin ada (record pertama arketipe pusat padat).
- **10 record over-capacity** dari arketipe pusat padat dan koridor sekolah; semuanya tetap VALID
  karena rumus okupansi `max(0, 100 − abs(okupansi − 70) × 100 / 70)` menangani okupansi > 100%.
- **Satu pasang record identik pada seluruh indikator** (`R005` dan `R023`) untuk menguji tie-break:
  skor S/M1/M2 sama, sehingga urutan ditentukan `id_rute` menaik.
- Variasi cukup untuk menguji ranking, tie-break, ambang kategori (bila disetujui), batas ordinal,
  dan okupansi di atas/bawah target.

## 4. Asumsi

1. Nama kolom, satuan, dan rentang mengikuti indikator K07; workbook data dictionary tidak tersedia.
2. Target okupansi **70%** adalah asumsi simulasi, bukan standar resmi transportasi.
3. Normalisasi min–maks dilakukan hanya dalam satu dataset/skenario; bukan perbandingan lintas kelompok.
4. Kategori skor belum ditetapkan; tidak ada ambang kategori yang diterapkan pada dataset.
5. `data_origin` dan `seed` disimpan sebagai kolom agar provenance terbaca langsung di CSV.
6. Dataset ditulis dengan 1 desimal untuk jarak dan waktu; perhitungan skor tetap memakai `double`.

## 5. Keterbatasan

- Data sintetis dari 6 arketipe dan hanya 30 record; bukan sampel acak populasi nyata.
- Hubungan antarvariabel adalah rancangan skenario, bukan bukti kausalitas atau temuan empiris.
- Rentang nilai tidak mewakili standar resmi transportasi dan tidak untuk keputusan operasional.
- Nama rute fiktif; tidak merujuk lokasi, instansi, atau orang nyata.
- Perubahan pada generator atau seed akan mengubah dataset; reproduksibilitas hanya berlaku untuk
  versi generator dan seed yang sama.
