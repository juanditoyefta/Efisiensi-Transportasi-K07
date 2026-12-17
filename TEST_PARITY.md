# TEST_PARITY — C++17 vs Demo Web (JS)

Tujuan: membuktikan logika/rumus demo web (`web/app.js`) mencerminkan implementasi C++17 (`src/`).

## Metode aktual

- C++: kompilasi harness parity (`/tmp/opencode/k07s12/parity.cpp`) yang memanggil modul produksi (`csv_loader`, `m1`, `m2`, `scoring`, `ranking`, `search`, `candidate`).
- JS: menjalankan `web/app.js` via Node (`/tmp/opencode/k07s12/parity_js.mjs`) dengan `DEFAULT_CSV` yang sama dengan `data/dataset_synthetic.csv`.
- Perbandingan: nilai numerik dibandingkan dengan toleransi absolut `1e-9`; status/alasan/urutan dibandingkan string/angka persis.
- Lingkungan: `g++ (Ubuntu 13.3.0) 13.3.0`, Node `v24.22.2`.

## Perintah aktual

```bash
g++ -std=c++17 -Wall -Wextra -pedantic /tmp/opencode/k07s12/parity.cpp \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
  src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp \
  -o /tmp/opencode/k07s12/parity
/tmp/opencode/k07s12/parity data/dataset_synthetic.csv

node --check web/app.js
node /tmp/opencode/k07s12/parity_js.mjs
# perbandingan otomatis => PARITY_OK
```

## Hasil (5+ test vector)

| # | Vektor | C++17 (aktual) | Web JS (aktual) | Status |
|---|---|---|---|---|
| 1 | Muat dataset default | `LOAD_SUCCESS=1 COUNT=30`, `SCORE_OK=1` | `LOAD_SUCCESS=true COUNT=30`, `SCORE_OK=true` | PASS |
| 2 | Skor R001 (manual control) | jarak=92.537313432835816, waktu=72.49190938511326, macet=0, M1=61.384823455537841, okupansi=110.34482758620689, kap=59.722222222222221, okupScore=42.364532019704448, freq=60, M2=54.570470717022445, S=57.977647086280143 | jarak=92.53731343283582, waktu=72.49190938511326, macet=0, M1=61.38482345553784, okupansi=110.34482758620689, kap=59.72222222222222, okupScore=42.36453201970445, freq=60, M2=54.570470717022445, S=57.97764708628014 (delta <=1e-9) | PASS |
| 3 | Ranking top-1 & tie-break | `RANK_TOP=R011` (S=82.356669244873842), `RANK_R005=7 RANK_R023=8` | `RANK_TOP=R011` (S=82.35666924487384), `RANK_R005=7 RANK_R023=8` | PASS |
| 4 | Searching (Linear Search manual) | `SEARCH_cendana=1`, `SEARCH_zzz=0` | `SEARCH_cendana=1`, `SEARCH_zzz=0` | PASS |
| 5 | Validasi status | `INVALID|INVALID; jarak_km harus > 0`; `DATA_INCOMPLETE|DATA_INCOMPLETE; field kosong/tidak diketahui: jarak_km` | sama persis | PASS |
| 6 | Nilai ekstrem (min/max) | R010: jarak=0, waktu=0, macet=50, M1=12.5, okupansi=70.114942528735639, kap=100, okupScore=99.835796387520517, freq=5, M2=80.950738916256157, S=46.725369458128078 | sama (delta <=1e-9) | PASS |

Ringkasan: **6/6 vektor PASS (PARITY_OK)**.

## Batasan

- Demo web statis tidak menjalankan binary C++17.
- Parity numerik diverifikasi untuk vektor di atas dan dataset default; bukan bukti formal untuk semua input yang mungkin.
- Uji interaksi browser visual: dilakukan manual oleh mahasiswa pada server lokal (python3 -m http.server -d web); tampilan data, ranking, pencarian, dan form validasi dapat dibuka. Bukti tangkapan layar ada pada laporan teknis (Lampiran D). Belum diuji pada URL GitHub Pages.
