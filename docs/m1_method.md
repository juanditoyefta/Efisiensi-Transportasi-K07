# Metode M1 — Rute (Tahap 06)

> Modul **M1-Rute** untuk K07 Efisiensi Transportasi Publik. Dokumen ini menjelaskan formula,
> bobot, aturan konversi skor, contoh perhitungan, asumsi, dan keterbatasan. Implementasi:
> `src/m1.h`, `src/m1.cpp`; pengujian: `tests/test_stage06.cpp`.

## 1. Indikator, bobot, dan arah

| Indikator | Field | Bobot | Satuan | Arah | Metode |
|---|---|---:|---|---|---|
| Jarak rute | `jarak_km` | 35% | km | COST | Normalisasi min–maks; jarak lebih pendek = skor lebih tinggi |
| Waktu tempuh | `waktu_tempuh_menit` | 40% | menit | COST | Normalisasi min–maks; waktu lebih singkat = skor lebih tinggi |
| Tingkat kemacetan | `tingkat_kemacetan` | 25% | level 0–4 | COST | Ordinal dibalik: 0=100; 1=75; 2=50; 3=25; 4=0 |

Total bobot M1 = 35% + 40% + 25% = **100%**.

## 2. Formula

```
M1 = 0.35 * skor_jarak + 0.40 * skor_waktu + 0.25 * skor_kemacetan
```

Konversi COST min–maks:

```
skor = 100 * (max - x) / (max - min)
```

- Jika `max == min`, skor indikator = **50** dan alasannya dicatat pada pesan hasil.
- Nilai `min`/`max` dihitung hanya dari record **VALID** dalam dataset/skenario yang sama.
- Skor indikator disimpan sebagai `double` tanpa pembulatan; pembulatan dua desimal hanya
  dilakukan saat menampilkan.
- Record `DATA_INCOMPLETE`/`INVALID` tidak dihitung dan tidak memengaruhi `min`/`max`.
- Level kemacetan di luar 0–4 **tidak** diberi angka default; fungsi `ordinalCostScore`
  menolaknya dan perhitungan M1 gagal dengan pesan eksplisit.

## 3. Contoh perhitungan manual (R001, dataset seed 42)

Data R001: `jarak_km = 10.4`, `waktu_tempuh_menit = 46.0`, `tingkat_kemacetan = 4`.

Rentang data VALID: jarak 4.9–78.6 km; waktu 20.5–113.2 menit.

```
skor_jarak     = 100 * (78.6 - 10.4) / (78.6 - 4.9)
               = 100 * 68.2 / 73.7
               = 92.5373134328

skor_waktu     = 100 * (113.2 - 46.0) / (113.2 - 20.5)
               = 100 * 67.2 / 92.7
               = 72.4919093851

skor_kemacetan = level 4 -> 0

M1 = 0.35 * 92.5373134328
   + 0.40 * 72.4919093851
   + 0.25 * 0
   = 32.3880597015 + 28.9967637540
   = 61.3848234555  -> ditampilkan 61.38
```

Contoh lain (tiga record uji 10/20/0, 20/40/2, 30/60/4):

| Record | skor_jarak | skor_waktu | skor_kemacetan | M1 |
|---|---:|---:|---:|---:|
| 10 km, 20 menit, level 0 | 100 | 100 | 100 | 100.00 |
| 20 km, 40 menit, level 2 | 50 | 50 | 50 | 50.00 |
| 30 km, 60 menit, level 4 | 0 | 0 | 0 | 0.00 |

## 4. Fungsi implementasi

| Fungsi | Peran |
|---|---|
| `m1WeightTotal()` | Mengembalikan total bobot M1 (harus 1.0). |
| `costScore(value, min, max, out)` | Konversi COST min–maks; `max==min` → 50; rentang terbalik ditolak. |
| `ordinalCostScore(level, out)` | Mapping eksplisit level kemacetan 0–4; level lain ditolak. |
| `computeM1(list, message)` | Menghitung `min`/`max` dari record VALID, lalu mengisi skor indikator dan `M1` tiap record VALID. |
| `printM1Table(out, list)` | Menampilkan skor indikator dan `M1` (2 desimal) untuk record VALID. |

## 5. Asumsi

1. Himpunan normalisasi adalah record **VALID** pada dataset/skenario yang sama, konsisten dengan
   `PROJECT_SPEC.md` dan `docs/design.md`.
2. Target/rentang ideal tidak dipakai pada M1; tidak ada ambang kategori skor yang diterapkan.
3. Dataset utama berisi 30 record VALID; fixture non-VALID hanya dipakai pada pengujian.
4. Bobot M1 tidak diubah dari spesifikasi K07.

## 6. Keterbatasan

- Skor M1 bergantung pada sebaran dataset; `min`/`max` berbeda bila dataset berubah, sehingga skor
  tidak boleh dibandingkan lintas dataset.
- Belum ada M2 dan skor akhir `S`; keduanya dikerjakan pada tahap berikutnya.
- Belum ada integrasi menu penuh; tahap ini hanya menyediakan modul perhitungan dan pengujiannya.
- Hasil hanya untuk simulasi akademik, bukan rekomendasi operasional.
