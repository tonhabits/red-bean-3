# RB3 Datalog Scale v1 — Semi-Naif 100–200 Node (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-datalog-scale`
- Berkas: `bench/datalog_bench.cpp`, `reports/DATALOG_SCALE_V1.md`

## 1. Perubahan

- `bench/datalog_bench.cpp` memanggil `LogicEngine::infer(facts, rules, 1.000.000, 100.000)`
  agar batas default 10.000 derivasi tidak menghentikan closure skala besar.

## 2. Hasil (in-process, satu run `tesoci`)

| Node | Fakta edge | Path benar | Derivasi | infer (ms) | `limit_reached` |
|---:|---:|---:|---:|---:|---:|
| 100 | 99 | 4.950 | 4.950 | 60,927 | 0 |
| 150 | 149 | 11.175 | 11.175 | 197,327 | 0 |
| 200 | 199 | 19.900 | 19.900 | 458,148 | 0 |

- Semua path diharapkan cocok (akurasi 1,0 pada ketiga ukuran).
- Perhatikan: dengan batas default `max_derived_facts=10.000`, node ≥ 150 berhenti di
  10.000 derivasi (`limit_reached=1`); perlu batas lebih besar untuk closure penuh.

## 3. Batasan

- Dataset sintetis rantai; satu run di vCPU bersama.
- Benchmark eksternal (AA/Epoch) tetap `NOT_TESTED`.

## 4. Reproduksi

```sh
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/datalog_bench.cpp \
    src/core/logic_engine.cpp src/core/unify.cpp -o /tmp/datalog_bench
/tmp/datalog_bench 200
```
