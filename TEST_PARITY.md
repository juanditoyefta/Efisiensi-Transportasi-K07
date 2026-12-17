# TEST_PARITY — C++17 vs Demo Web (JS)

Tujuan: membuktikan logika/rumus demo web (`web/app.js`) mencerminkan implementasi C++17 (`src/`).

## Lokasi harness (repo)

- C++: `tests/parity/parity.cpp` (memanggil modul produksi `csv_loader`, `m1`, `m2`, `scoring`, `ranking`, `search`, `candidate`).
- JS: `tests/parity/parity_js.mjs` (memuat `web/app.js` via Node `require`, memakai dataset default/CSV yang sama).
- Perbandingan: numerik dengan toleransi absolut `1e-9`; status/alasan/urutan dibandingkan string/angka persis.

## Perintah aktual (dijalankan ulang)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tests/parity/parity.cpp \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/action_history.cpp \
  src/m1.cpp src/m2.cpp src/ranking.cpp src/search.cpp src/scoring.cpp \
  -o /tmp/opencode/parity_cpp
/tmp/opencode/parity_cpp data/dataset_synthetic.csv > /tmp/opencode/cpp_out.txt

node --check web/app.js
node tests/parity/parity_js.mjs data/dataset_synthetic.csv > /tmp/opencode/js_out.txt

# perbandingan numerik (tol 1e-9) + string persis
python3 - <<'PY'
import math
def parse(p):
    out={}
    for line in open(p):
        line=line.strip()
        if '=' in line: k,v=line.split('=',1); out[k]=v
    return out
cpp,js=parse('/tmp/opencode/cpp_out.txt'),parse('/tmp/opencode/js_out.txt')
fails=[]
for k in sorted(set(cpp)|set(js)):
    a,b=cpp.get(k),js.get(k)
    if a is None or b is None: fails.append((k,a,b)); continue
    try:
        fa,fb=float(a),float(b)
        if abs(fa-fb)>1e-9: fails.append((k,a,b,abs(fa-fb)))
        continue
    except: pass
    if a!=b: fails.append((k,a,b))
print('KEYS',len(set(cpp)|set(js)),'FAILS',len(fails))
print('PARITY_OK' if not fails else 'PARITY_FAIL')
PY
```

## Hasil aktual

- Lingkungan: `g++ (Ubuntu 13.3.0) 13.3.0`, Node `v20.20.0` (lokal repo ini saat run).
- Output C++/JS: 33 key dibandingkan, `FAILS 0`, **`PARITY_OK`**.
- `diff -u` mentah menunjukkan perbedaan format tampilan saja pada beberapa nilai bulat (`0` vs `0.0000000000000000`) karena gaya print C++ defaultfloat vs JS `toPrecision(17)`; nilai numerik identik (delta <= 1e-9) dan lolos pembanding numerik.

| # | Vektor | C++17 (aktual) | Web JS (aktual) | Status |
|---|---|---|---|---|
| 1 | Muat dataset default | `LOAD_SUCCESS=1 COUNT=30`, `SCORE_OK=1` | `LOAD_SUCCESS=1 COUNT=30`, `SCORE_OK=1` | PASS |
| 2 | Skor R001 (manual control) | jarak=92.537313432835816, waktu=72.49190938511326, macet=0, M1=61.384823455537841, okupansi=110.34482758620689, kap=59.722222222222221, okupScore=42.364532019704448, freq=60, M2=54.570470717022445, S=57.977647086280143 | sama (delta <=1e-9) | PASS |
| 3 | Ranking top-1 & tie-break | `RANK_TOP=R011` (S=82.356669244873842), `RANK_R005=7 RANK_R023=8` | `RANK_TOP=R011` (S=82.35666924487384), `RANK_R005=7 RANK_R023=8` (delta <=1e-9) | PASS |
| 4 | Searching (Linear Search manual) | `SEARCH_cendana=1`, `SEARCH_zzz=0` | `SEARCH_cendana=1`, `SEARCH_zzz=0` | PASS |
| 5 | Validasi status | `INVALID \| INVALID; jarak_km harus > 0`; `DATA_INCOMPLETE \| DATA_INCOMPLETE; field kosong/tidak diketahui: jarak_km` | sama persis | PASS |
| 6 | Nilai ekstrem (min/max) | R010: jarak=0, waktu=0, macet=50, M1=12.5, okupansi=70.114942528735639, kap=100, okupScore=99.835796387520517, freq=5, M2=80.950738916256157, S=46.725369458128078 | sama (delta <=1e-9) | PASS |

Ringkasan: **6/6 vektor PASS (PARITY_OK, 33 key, FAILS 0)**.

## Batasan

- Demo web statis tidak menjalankan binary C++17.
- Parity numerik diverifikasi untuk vektor di atas dan dataset default; bukan bukti formal untuk semua input yang mungkin.
- Uji interaksi browser visual: dilakukan manual oleh mahasiswa pada server lokal (`python3 -m http.server -d web`); belum diuji pada URL GitHub Pages.
- Sudah dibuka dan dicoba pada URL GitHub Pages di jendela incognito (tanpa login) pada 17 Desember 2026: tampilan data, ranking (R011 peringkat 1, S 82.36), penyaringan tabel, dan contoh data INVALID.