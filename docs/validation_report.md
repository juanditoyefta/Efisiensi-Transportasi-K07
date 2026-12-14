# Validation Report — K07 Efisiensi Transportasi Publik (Tahap 11)

> Tanggal: 14 Desember 2026.
> Lingkup: validasi data, statistik deskriptif, pemeriksaan normalisasi/edge case,
> dan analisis sensitivitas **what-if** pada dataset sintetis K07.
> Alat: `tools/validate_stage11.cpp` (C++17) yang memakai modul produksi di `src/`.
> **Bobot baseline tidak diubah:** M1 = 0.35/0.40/0.25, M2 = 0.50/0.30/0.20,
> `S = 0.50·M1 + 0.50·M2`.

---

## 1. Tujuan dan batas

Laporan ini memeriksa apakah dataset sintetis 30 record konsisten dengan spesifikasi K07,
menghitung statistik deskriptif, dan menguji seberapa sensitif peringkat terhadap perubahan
bobot **sebagai skenario terpisah**. Hasil hanya berlaku untuk data simulasi ini.
Tidak ada klaim validitas empiris, kausalitas, keadilan (fairness), diagnosis, keamanan,
atau standar profesional.

## 2. Metode dan perintah

Validator membaca CSV dengan loader produksi, menghitung skor dengan `computeAllScores`,
lalu memeriksa struktur, statistik, konsistensi turunan, edge case, dan sensitivitas.
Median/kuartil, pengurutan peringkat, dan korelasi dihitung manual (tanpa `std::sort`/`std::find`).

Perintah build dan run aktual:

```
$ g++ -std=c++17 -Wall -Wextra -pedantic tools/validate_stage11.cpp \
    src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/m1.cpp \
    src/m2.cpp src/ranking.cpp src/scoring.cpp -o /tmp/opencode/k07s11/validate11
BUILD_EXIT:0

$ /tmp/opencode/k07s11/validate11 data/dataset_synthetic.csv
Ringkasan validasi: 29/29 PASS, 0 FAIL
RUN_EXIT:0
```

Sanitizer (AddressSanitizer + UndefinedBehaviorSanitizer, `halt_on_error=1`, leak detect):
`ASAN_EXIT:0`, ringkasan `29/29 PASS`.

Uji negatif untuk memastikan validator benar-benar bisa gagal:

```
$ /tmp/opencode/k07s11/validate11 /tmp/opencode/k07s11/neg_29.csv   # 29 record
EXIT:1
FAIL | Jumlah record tepat 30
FAIL | Himpunan VALID berisi 30 record
Ringkasan validasi: 27/29 PASS, 2 FAIL

$ /tmp/opencode/k07s11/validate11 /tmp/opencode/k07s11/neg_domain.csv  # jarak -10.4
EXIT:1
FAIL | CSV berhasil dimuat tanpa baris bermasalah
FAIL | Jumlah record tepat 30
FAIL | Tidak ada issue parsing saat muat
FAIL | Himpunan VALID berisi 30 record
FAIL | Perhitungan skor M1/M2/S berhasil
Ringkasan validasi: 6/12 PASS, 6 FAIL
```

## 3. Hasil validasi struktur dan data (dataset default seed 42)

Semua pemeriksaan berikut **PASS** pada `data/dataset_synthetic.csv`:

- Header CSV 10 kolom sesuai spesifikasi.
- CSV termuat tanpa baris bermasalah; tidak ada issue parsing.
- Jumlah record tepat **30**; seluruhnya berstatus **VALID**.
- ID rute unik (pemeriksaan tanpa membedakan kapitalisasi).
- Semua field wajib terisi dan bertipe benar.
- `data_origin = SYNTHETIC` dan `seed = 42` untuk semua record.
- Semua nilai berada dalam domain validasi
  (`jarak>0`, `waktu>0`, `kemacetan 0..4`, `kapasitas>0`, `penumpang>=0`, `frekuensi>0`).
- `penumpang_aktual > kapasitas`: **10 record** dan **tetap VALID** sesuai
  `PROJECT_SPEC.md` Bagian 10.

## 4. Statistik deskriptif (record VALID, n = 30)

| Field | Min | Max | Mean | Median | Q1 | Q3 |
|---|---:|---:|---:|---:|---:|---:|
| `jarak_km` | 4.900000 | 78.600000 | 19.226667 | 10.300000 | 7.125000 | 18.925000 |
| `waktu_tempuh_menit` | 20.500000 | 113.200000 | 46.463333 | 42.500000 | 30.325000 | 61.225000 |
| `tingkat_kemacetan` | 0.000000 | 4.000000 | 2.200000 | 2.000000 | 1.250000 | 3.000000 |
| `kapasitas_penumpang` | 15.000000 | 87.000000 | 49.333333 | 44.500000 | 30.750000 | 72.000000 |
| `penumpang_aktual` | 10.000000 | 68.000000 | 38.766667 | 39.500000 | 19.500000 | 56.000000 |
| `frekuensi_per_hari` | 1.000000 | 21.000000 | 11.366667 | 11.000000 | 10.000000 | 15.500000 |
| `okupansi_persen` | 36.363636 | 126.666667 | 80.018251 | 72.032520 | 65.660511 | 107.070707 |

Frekuensi kategori:

- Kemacetan level 0/1/2/3/4 = **2 / 6 / 10 / 8 / 4**.
- Okupansi (deskriptif, **bukan** ambang skor resmi): `<65%` = 7, `65–75%` = 13, `>75%` = 10.

## 5. Ringkasan skor M1/M2/S (baseline, n = 30)

| Skor | Min | Max | Mean | Median | Q1 | Q3 |
|---|---:|---:|---:|---:|---:|---:|
| M1 | 12.500000 | 87.452510 | 68.243127 | 75.749324 | 58.997614 | 79.921947 |
| M2 | 31.130952 | 84.773810 | 55.819764 | 49.790718 | 43.210395 | 69.919872 |
| S | 46.725369 | 82.356669 | 62.031445 | 59.992084 | 56.667461 | 67.381884 |

Peringkat baseline (top 5): **R011 (82.36)**, R029 (76.14), R017 (73.53),
R016 (72.30), R014 (71.02). Hasil ini konsisten dengan Tahap 08–10.

## 6. Hubungan variabel (karakteristik data sintetis)

| Pasangan | Pearson r |
|---|---:|
| jarak ~ waktu | 0.831266 |
| jarak ~ frekuensi | -0.741981 |
| kemacetan ~ waktu | -0.385145 |
| **kemacetan ~ jarak** | **-0.597275** |
| **kemacetan ~ kecepatan implisit** | **-0.707513** |
| jarak ~ kecepatan implisit | 0.897649 |
| kecepatan implisit ~ waktu | 0.569403 |
| kapasitas ~ frekuensi | -0.531206 |
| kapasitas ~ okupansi | -0.131230 |

Rincian per level kemacetan (record VALID):

| Level | n | Mean jarak (km) | Mean waktu (menit) | Mean kecepatan (km/jam) |
|---|---:|---:|---:|---:|
| 0 | 2 | 64.90 | 79.35 | 48.99 |
| 1 | 6 | 24.12 | 43.62 | 31.40 |
| 2 | 10 | 20.62 | 56.71 | 18.78 |
| 3 | 8 | 7.35 | 29.31 | 14.97 |
| 4 | 4 | 9.32 | 42.97 | 12.91 |

### 6.1 Mengapa korelasi kemacetan ~ waktu bernilai negatif

Nilai **r = -0.385145** bukan berarti kemacetan mempercepat perjalanan. Di data sintetis ini
terjadi **efek komposisi/confounding**: level kemacetan tinggi ditempatkan pada rute perkotaan
yang **pendek**, sedangkan rute **panjang** diberi level kemacetan rendah. Bukti dari data:

- Kemacetan berkorelasi negatif kuat dengan **jarak** (r = -0.597275): makin tinggi level,
  makin pendek rute (level 4 rata-rata 9.32 km vs level 0 rata-rata 64.90 km).
- Kemacetan berkorelasi negatif kuat dengan **kecepatan implisit** (r = -0.707513): level 4
  rata-rata 12.91 km/jam vs level 0 rata-rata 48.99 km/jam. Arah ini masuk akal secara
  rancangan (makin macet, makin lambat), tetapi kecepatan bukan faktor yang dihitung dalam rumus.
- Waktu tempuh didominasi oleh **jarak** (jarak ~ waktu r = 0.831266). Rute level 0 yang
  tidak macet tetap memakan waktu paling lama (rata-rata 79.35 menit) karena jaraknya jauh.
- Rute level 3 justru punya rata-rata waktu terendah (29.31 menit) karena jaraknya paling pendek
  (7.35 km), meski kecepatannya rendah (14.97 km/jam).

Jadi tanda negatif pada `kemacetan ~ waktu` muncul dari **perbandingan antar-rute** yang
jaraknya sangat berbeda, bukan hubungan sebab-akibat di dalam satu rute. Bila jarak dibuat
setara, hubungan yang terlihat adalah kemacetan menurunkan kecepatan (dan menaikkan waktu).
Karena itu korelasi ini adalah **karakteristik rancangan data sintetis**, bukan bukti empiris
atau kausal.

**Catatan:** dataset, bobot, dan formula tidak diubah; angka di atas hanya hasil pemeriksaan
korelasi dari data yang sudah ada.

Korelasi lain juga merupakan **karakteristik rancangan generator sintetis** (mis. rute jarak
jauh cenderung berwaktu lama dan frekuensi rendah). Nilai tersebut **bukan bukti empiris dan
bukan hubungan kausal** pada transportasi nyata.

## 7. Outlier, normalisasi, pembagian nol, dan satuan

Outlier dengan fence IQR 1.5 (bukan otomatis berarti data salah):

- `jarak_km`: 5 outlier → R004, R010, R016, R022, R028 (rute jarak jauh yang memang dirancang).
- `waktu_tempuh_menit`: 1 outlier → R010 (rute terpanjang).
- `frekuensi_per_hari`: 2 outlier → R004, R022 (frekuensi rendah pada rute panjang).
- `kapasitas_penumpang`, `penumpang_aktual`, `okupansi_persen`: 0 outlier.

Pemeriksaan satuan (implisit): kecepatan `jarak / (waktu/60)` berkisar **9.97–52.55 km/jam**;
tidak ada record di luar rentang wajar (0, 120] km/jam, sehingga tidak ada indikasi
ketidaksesuaian unit km vs menit.

Pemeriksaan normalisasi dan edge case (semua PASS):

- Total bobot baseline tepat 100% untuk M1, M2, dan final.
- `okupansi = penumpang/kapasitas×100` konsisten.
- Skor indikator cocok dengan normalisasi min–maks baseline dan berada pada 0..100.
- `M1`, `M2`, `S` konsisten dengan bobot baseline.
- `max==min` pada COST dan BENEFIT → skor **50** (terverifikasi).
- Rentang terbalik COST/BENEFIT ditolak (tidak diberi angka diam-diam).
- Pembagian nol okupansi (`kapasitas = 0`) dan penumpang negatif ditolak.
- Skor okupansi jauh di luar target dibatasi 0.
- Normalisasi hanya memakai record **VALID**; record INVALID ekstrem tidak memengaruhi
  min/max record VALID (terverifikasi dengan daftar uji terpisah).

## 8. Analisis sensitivitas bobot (WHAT-IF, terpisah dari baseline)

Baseline tetap dipakai untuk hasil utama. Skenario berikut hanya **eksplorasi**:
komponen skor indikator sudah dinormalisasi lebih dulu, lalu bobot alternatif diterapkan
tanpa mengubah konstanta di `src/`. Total bobot tiap skenario tetap 100%.

| Skenario | Top-1 | Top-3 | Spearman vs baseline | Max rank move | Top-1 sama |
|---|---|---|---:|---:|---|
| baseline | R011 | R011,R029,R017 | 1.000000 | 0.00 | ya |
| M1 waktu dominan (0.25/0.50/0.25) | R011 | R011,R029,R016 | 0.995106 | 2.00 | ya |
| M1 jarak dominan (0.45/0.35/0.20) | R011 | R011,R029,R017 | 0.945273 | 10.00 | ya |
| M1 macet dominan (0.30/0.30/0.40) | R011 | R011,R029,R016 | 0.907898 | 11.00 | ya |
| M2 kapasitas dominan (0.60/0.25/0.15) | R011 | R011,R029,R017 | 0.967519 | 7.00 | ya |
| M2 okupansi dominan (0.40/0.40/0.20) | R011 | R011,R029,R017 | 0.954616 | 6.00 | ya |
| final M1 dominan (0.60/0.40) | R011 | R011,R029,R014 | 0.943048 | 8.00 | ya |
| final M2 dominan (0.40/0.60) | R011 | R011,R029,R017 | 0.938598 | 9.00 | ya |

Temuan sensitivitas:

- Peringkat 1 (**R011**) stabil di semua skenario what-if.
- Korelasi peringkat Spearman tetap **≥ 0.9079**; peringkat relatif cukup stabil.
- Perubahan bobot yang paling menggeser susunan adalah penekanan kemacetan
  (M1 macet dominan, max move 11 peringkat) dan penekanan jarak (max move 10).
- Peringkat 2 (**R029**) juga stabil di semua skenario.

## 9. Temuan

1. Dataset default lolos seluruh pemeriksaan struktur, tipe, domain, status, dan konsistensi
   turunan; **29/29 check PASS**.
2. Statistik dan peringkat konsisten dengan implementasi Tahap 08–10 (top-1 R011, S ≈ 82.36).
3. Outlier IQR yang muncul sesuai pola generator (rute jarak jauh/frekuensi rendah),
   bukan indikasi data rusak.
4. Peringkat stabil terhadap variasi bobot yang diuji; R011 tetap unggul.
5. Korelasi kemacetan ~ waktu negatif (r = -0.385145) dijelaskan oleh efek komposisi:
   kemacetan tinggi pada rute pendek dan jarak mendominasi waktu tempuh (lihat Bagian 6.1).
   Kemacetan tetap berkorelasi negatif dengan kecepatan implisit (r = -0.707513).
6. Uji negatif membuktikan validator menolak dataset 29 record dan nilai di luar domain
   (exit code 1).

## 10. Keterbatasan

- Seluruh data **sintetis**; tidak boleh disimpulkan sebagai performa transportasi nyata.
- Normalisasi min–maks hanya sah dalam dataset/skenario ini, bukan lintas dataset/kelompok.
- Target okupansi 70% adalah **asumsi simulasi**, bukan standar resmi.
- Ambang kategori resmi belum ditetapkan; tabel okupansi di atas hanya deskriptif.
- Outlier IQR adalah sinyal statistik, bukan vonis kesalahan data.
- Skenario sensitivitas bersifat ilustratif (bukan grid lengkap semua kemungkinan bobot).

## 11. Rekomendasi

- Pertahankan bobot baseline M1/M2/final apa adanya; jika kelompok ingin memakai bobot lain,
  dokumentasikan sebagai skenario terpisah dan jalankan ulang laporan.
- Konfirmasi field/rentang dengan data dictionary dosen bila tersedia; jangan mengarang isi workbook.
- Sajikan korelasi sebagai karakteristik desain sintetis pada demo/laporan.
- Untuk analisis sensitivitas lebih kuat di masa depan, gunakan grid bobot yang lebih rapat
  dan laporkan stabilitas top-k, bukan hanya top-1.

## 12. Status

- Validator + statistik + sensitivitas: **PASS** (29/29, sanitizer bersih, uji negatif berhasil).
- Tidak ada perubahan bobot/formula baseline di `src/`.
- Tidak ada `git push`; tahap 12 belum dikerjakan.
