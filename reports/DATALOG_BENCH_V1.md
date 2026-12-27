# RB3 Datalog Bench v1 — Skala Aturan Bervariabel (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-datalog-bench`
- Berkas: `bench/datalog_bench.cpp`, `reports/DATALOG_BENCH_V1.md`

## 1. Apa yang diukur

`LogicEngine::infer` dengan aturan bervariabel standar Datalog pada rantai N node:
fakta `edge:n{i}:n{i+1}`; aturan `edge:?x:?y → path:?x:?y` dan
`edge:?x:?y, path:?y:?z → path:?x:?z`. Diharapkan path = N(N−1)/2.

## 2. Hasil (in-process, satu run `tesoci`)

| Node | Fakta edge | Path diharapkan | Path dihasilkan | Derivasi | infer (ms) |
|---:|---:|---:|---:|---:|---:|
| 20 | 19 | 190 | 190 | 190 | 7,584 |
| 30 | 29 | 435 | 435 | 435 | 35,525 |
| 40 | 39 | 780 | 780 | 780 | 99,825 |
| 60 | 59 | 1.770 | 1.770 | 1.770 | 491,526 |
| 80 | 79 | 3.160 | 3.160 | 3.160 | 1.518,680 |

- Semua path diharapkan cocok (akurasi 1,0); `limit_reached=0`.
- Biaya naik superlinear (unifikasi backtracking + pencarian fakta linear); 80 node ≈ 1,5 s.

## 3. Batasan

- Implementasi acuan (bukan terindeks): belum memakai join index per predikat; target optimasi berikutnya.
- Dataset sintetis rantai; belum ada benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/datalog_bench.cpp \
    src/core/logic_engine.cpp src/core/unify.cpp -o /tmp/datalog_bench
/tmp/datalog_bench 80
```
