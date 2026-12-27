# RB3 Datalog Semi-Naive v1 — Evaluasi Semi-Naif + Join per Predikat (C04)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-seminaive`
- Berkas: `src/core/logic_engine.cpp`, `reports/DATALOG_SEMINAIVE_V1.md`

## 1. Perubahan

- `LogicEngine::infer` untuk aturan bervariabel kini semi-naif:
  - tiap round hanya memakai fakta **delta** (baru round sebelumnya) untuk satu premis join,
    sedangkan premis lain memakai fakta **known**;
  - setiap premis join dicoba satu per satu (`join_index`), dengan indeks
    `predicate → daftar fakta` untuk known dan delta;
  - fakta baru dikumpulkan per round, lalu menjadi delta round berikutnya;
  - derivasi berisi premis terinstansiasi dan nomor round.
- Aturan ground tetap lewat jalur cepat lama.

## 2. Hasil (`bench/datalog_bench`, in-process, `tesoci`)

| Node | Path benar | Sebelum (indexed) ms | Semi-naif ms | Speedup |
|---:|---:|---:|---:|---:|
| 20 | 190/190 | 6,201 | 0,699 | 8,9× |
| 30 | 435/435 | 30,548 | 1,883 | 16,2× |
| 40 | 780/780 | 92,479 | 5,331 | 17,3× |
| 60 | 1.770/1.770 | 451,564 | 14,069 | 32,1× |
| 80 | 3.160/3.160 | 1.432,372 | 33,741 | 42,5× |

`ctest`: 10/10 lulus setelah perubahan.

## 3. Batasan

- Belum ada indeks join per (predikat, argumen posisi) — hanya per predikat.
- Pengukuran satu run di vCPU bersama.
- Benchmark eksternal (AA/Epoch) tetap `NOT_TESTED`.

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/datalog_bench.cpp \
    src/core/logic_engine.cpp src/core/unify.cpp -o /tmp/datalog_bench
/tmp/datalog_bench 80
```
