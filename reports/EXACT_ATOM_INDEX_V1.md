# RB3 Retrieval Exact-Atom Index v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-exact-index`
- Berkas: `src/core/retrieval_index.hpp`, `src/core/retrieval_index.cpp`

## 1. Perubahan

- `RetrievalIndex` menyimpan peta `exact_` (atom lowercase → record id).
- `search(query)` fast-path: bila `query` lowercase persis sama dengan sebuah atom, kandidat
  langsung diambil dari `exact_` (tanpa irisan postings token). Query non-eksak tetap memakai
  jalur token/AND.

## 2. Hasil (Planner scale eval, in-process, satu run `tesoci`)

| Orang | Aturan | Query | Sukses | Sebelum (ns/query) | Sesudah (ns/query) | Percepatan |
|---:|---:|---:|---:|---:|---:|---:|
| 30 | 435 | 435 | 435 | 13.093,4 | 5.830,9 | 2,25× |
| 60 | 1.770 | 1.770 | 1.770 | 45.983,3 | 14.125,1 | 3,26× |
| 100 | 4.950 | 4.950 | 4.950 | 220.123,1 | 38.273,7 | 5,75× |

Semua query sukses (akurasi 1,000000), `ctest` 9/9 lulus setelah perubahan.

## 3. Batasan

- Dataset silsilah sintetis (ground Horn rules); angka satu run di vCPU bersama.
- Query parsial (bukan atom utuh) masih memakai irisan postings dan belum dioptimalkan.
- Belum ada benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/planner_scale_eval.cpp \
    src/core/planner.cpp src/core/retrieval_index.cpp src/core/grounded_reasoner.cpp \
    src/core/logic_engine.cpp -o /tmp/planner_scale_eval
/tmp/planner_scale_eval 100
```
