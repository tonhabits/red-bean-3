# RB3 Retrieval Scale v1 — In-Process Benchmark (C04 lanjutan)

- Waktu (UTC): 2026-12-26
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-retrieval-scale` (belum dibuka PR)
- Berkas: `src/core/retrieval_index.cpp` (pencocokan multi-token jadi AND), `bench/retrieval_bench.cpp`

## 1. Perubahan

- `RetrievalIndex::search` untuk query multi-token kini mengiris (intersect) postings semua token
  (AND) sebelum skoring → kandidat jauh lebih kecil untuk query spesifik.
  Query satu token tetap seperti sebelumnya; query tanpa token / token tidak dikenal → kosong.
- `bench/retrieval_bench.cpp`: benchmark in-process — build indeks + 10.000 query (campuran
  atom fakta & aturan) + baseline linear scan substring.

## 2. Hasil (in-process, satu run)

| Dataset | Build (ms) | Query hit | avg match | Latensi indeks (ns/query) | Linear scan (ns/query) |
|---|---:|---:|---:|---:|---:|
| 5.000 fakta + 1.000 aturan (5.003 term) | 20,000 | 10.000/10.000 | 1,35 | 17.200 | — |
| 20.000 fakta + 5.000 aturan (20.003 term) | 26,527 | 10.000/10.000 | 2,12 | 76.123,6 | 92.215,1 |

- `ctest`: 8/8 lulus setelah perubahan `search`.
- Catatan: baseline linear scan pada dataset 5k tidak terukur (nilai 0,0 ns — variabel baseline
  teroptimasi); pada 20k indeks ≈ 1,2× lebih cepat dari linear scan.

## 3. Batasan

- Dataset sintetis (atom `prop-k:entitas-n`), bukan data domain nyata; angka bervariasi di vCPU bersama.
- Latensi masih puluhan µs per query untuk 20k record karena alokasi `std::set` per panggilan;
  belum dioptimalkan (mis. vector postings + bitset).
- Belum ada planner; belum ada pembandingan dengan benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake --build build -j2
ctest --test-dir build --output-on-failure
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/retrieval_bench.cpp \
    src/core/retrieval_index.cpp -o /tmp/retrieval_bench
/tmp/retrieval_bench 5000 1000 10000
/tmp/retrieval_bench 20000 5000 10000
```
