# RB3 Datalog Argument-Position Index v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-arg-index`
- Berkas: `src/core/logic_engine.cpp`, `reports/DATALOG_ARG_INDEX_V1.md`

## 1. Perubahan

- `FactIndex` kini punya indeks argumen posisi:
  `by_argument[predicate][pos][value] → daftar fakta` (pos = indeks token setelah predikat).
- `semi_match`: untuk premis dengan predikat konstan, dicari posisi argumen yang sudah terikat
  (konstanta atau variabel yang sudah di-substitusi) dan hanya memindai bucket
  `(predicate, pos, value)` tersebut; bila tidak ada argumen terikat → fallback ke daftar
  predikat. Predikat variabel tetap memindai semua fakta.

## 2. Hasil (`bench/datalog_bench`, in-process, `tesoci`)

| Node | Path benar | Semi-naif (ms) | Arg-index (ms) | Speedup |
|---:|---:|---:|---:|---:|
| 20 | 190/190 | 0,699 | 0,364 | 1,9× |
| 30 | 435/435 | 1,883 | 0,763 | 2,5× |
| 40 | 780/780 | 5,331 | 1,362 | 3,9× |
| 60 | 1.770/1.770 | 14,069 | 3,081 | 4,6× |
| 80 | 3.160/3.160 | 33,741 | 6,412 | 5,3× |
| 150 | 11.175/11.175 | 197,327 | 21,290 | 9,3× |
| 200 | 19.900/19.900 | 458,148 | 39,780 | 11,5× |

`ctest`: 10/10 lulus setelah perubahan.

## 3. Batasan

- Indeks dibangun per round untuk known/delta; pemilihan posisi memakai argumen terikat pertama.
- Dataset sintetis rantai; satu run di vCPU bersama.
- Benchmark eksternal (AA/Epoch) tetap `NOT_TESTED`.

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/datalog_bench.cpp \
    src/core/logic_engine.cpp src/core/unify.cpp -o /tmp/datalog_bench
/tmp/datalog_bench 200
```
