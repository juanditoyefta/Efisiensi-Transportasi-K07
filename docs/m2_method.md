# Metode M2 — Kapasitas (Tahap 07)

> Modul **M2-Kapasitas** untuk K07 Efisiensi Transportasi Publik. Dokumen ini menjelaskan formula,
> bobot, aturan konversi skor, contoh perhitungan, asumsi, dan keterbatasan. Implementasi:
> `src/m2.h`, `src/m2.cpp`; pengujian: `tests/test_stage07.cpp`.

## 1. Indikator, bobot, dan arah

| Indikator | Field sumber | Bobot | Satuan | Arah | Metode |
|---|---|---:|---|---|---|
| Kapasitas kendaraan | `kapasitas_penumpang` | 50% | penumpang | BENEFIT | Normalisasi min–maks; kapasitas lebih tinggi = skor lebih tinggi |
| Tingkat keterisian | `penumpang_aktual` / `kapasitas_penumpang` | 30% | % | TARGET | Okupansi = penumpang/kapasitas×100; skor = `max(0, 100 − abs(okupansi − 70)×100/70)`, dibatasi [0,100] |
| Frekuensi layanan | `frekuensi_per_hari` | 20% | kali/hari | BENEFIT | Normalisasi min–maks; frekuensi lebih tinggi = skor lebih tinggi |

Total bobot M2 = 50% + 30% + 20% = **100%**.

## 2. Formula

```
okupansi(%)   = penumpang_aktual / kapasitas_penumpang * 100
skor_okupansi = max(0, 100 - abs(okupansi - 70) * 100 / 70)   (dibatasi 0..100)
M2            = 0.50 * skor_kapasitas + 0.30 * skor_okupansi + 0.20 * skor_frekuensi
```

Konversi BENEFIT min–maks:

```
skor = 100 * (x - min) / (max - min)
```

- Jika `max == min`, skor indikator = **50** dan alasannya dicatat pada pesan hasil.
- Nilai `min`/`max` kapasitas dan frekuensi dihitung hanya dari record **VALID** pada
  dataset/skenario yang sama.
- Target okupansi **70% adalah asumsi simulasi**, bukan standar transportasi resmi.
- Skor indikator disimpan sebagai `double` tanpa pembulatan; pembulatan dua desimal hanya dilakukan
  saat menampilkan.
- Record `DATA_INCOMPLETE`/`INVALID` tidak dihitung dan tidak memengaruhi `min`/`max`.
- `penumpang_aktual > kapasitas_penumpang` (okupansi > 100%) **tetap VALID**; rumus okupansi
  menurunkan skor dan membatasinya pada 0, bukan menghasilkan nilai negatif.
- Pembagian nol dicegah: `occupancyPercent` menolak `kapasitas <= 0`. Validasi record sudah menandai
  kapasitas ≤ 0 sebagai `INVALID`, sehingga perhitungan hanya berjalan untuk record VALID.

## 3. Contoh perhitungan manual (R001, dataset seed 42)

Data R001: `kapasitas_penumpang = 58`, `penumpang_aktual = 64`, `frekuensi_per_hari = 13`.

Rentang data VALID: kapasitas 15–87 penumpang; frekuensi 1–21 kali/hari.

```
okupansi       = 64 / 58 * 100
               = 110.3448275862 %

skor_okupansi  = max(0, 100 - abs(110.3448275862 - 70) * 100 / 70)
               = max(0, 100 - 40.3448275862 * 100 / 70)
               = max(0, 100 - 57.6354679803)
               = 42.3645320197

skor_kapasitas = 100 * (58 - 15) / (87 - 15)
               = 100 * 43 / 72
               = 59.7222222222

skor_frekuensi = 100 * (13 - 1) / (21 - 1)
               = 100 * 12 / 20
               = 60.0000000000

M2 = 0.50 * 59.7222222222
   + 0.30 * 42.3645320197
   + 0.20 * 60.0000000000
   = 29.8611111111 + 12.7093596059 + 12.0000000000
   = 54.5704707170  -> ditampilkan 54.57
```

Contoh lain (tiga record uji okupansi 70% untuk semua):

| Record | kapasitas | penumpang | frekuensi | skor_kap | skor_okupansi | skor_freq | M2 |
|---|---:|---:|---:|---:|---:|---:|---:|
| R001 | 20 | 14 | 10 | 0 | 100 | 0 | 30.00 |
| R002 | 40 | 28 | 20 | 50 | 100 | 50 | 65.00 |
| R003 | 60 | 42 | 30 | 100 | 100 | 100 | 100.00 |

## 4. Fungsi implementasi

| Fungsi | Peran |
|---|---|
| `m2WeightTotal()` | Mengembalikan total bobot M2 (harus 1.0). |
| `benefitScore(value, min, max, out)` | Konversi BENEFIT min–maks; `max==min` → 50; rentang terbalik/non-finite ditolak. |
| `occupancyPercent(penumpang, kapasitas, out)` | Menghitung `penumpang/kapasitas×100`; menolak kapasitas ≤ 0 atau penumpang negatif. |
| `occupancyScore(okupansi, out)` | Skor TARGET terhadap 70%, dibatasi ke [0,100]; menolak nilai non-finite. |
| `computeM2(list, message)` | Menghitung `min`/`max` dari record VALID, lalu mengisi okupansi, skor indikator, dan `M2` tiap record VALID. |
| `printM2Table(out, list)` | Menampilkan okupansi, skor indikator, dan `M2` (2 desimal) untuk record VALID. |

## 5. Asumsi

1. Himpunan normalisasi adalah record **VALID** pada dataset/skenario yang sama, konsisten dengan
   `PROJECT_SPEC.md` dan `docs/design.md`.
2. Target okupansi 70% adalah asumsi simulasi dari rubrik K07, bukan standar resmi.
3. Dataset utama berisi 30 record VALID; fixture non-VALID hanya dipakai pada pengujian.
4. Bobot M2 tidak diubah dari spesifikasi K07 (50/30/20).

## 6. Keterbatasan

- Skor M2 bergantung pada sebaran dataset; `min`/`max` kapasitas dan frekuensi berbeda bila dataset
  berubah, sehingga skor tidak boleh dibandingkan lintas dataset.
- Modul ini belum menghitung skor akhir `S = 0.50·M1 + 0.50·M2`; integrasi M1+M2+S dan menu penuh
  dikerjakan pada tahap 08.
- Hasil hanya untuk simulasi akademik, bukan rekomendasi operasional.
