# RB3 Datalog Predicate Index v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-datalog-index`
- Berkas: `src/core/logic_engine.cpp`, `reports/DATALOG_INDEX_V1.md`

## 1. Perubahan

- `LogicEngine::infer` untuk aturan bervariabel membuat indeks sementara
  `predicate → daftar fakta` tiap round; `match_premises` hanya memindai fakta dengan
  predikat yang sama dengan predikat premis (jika predikat konstanta). Premis dengan
  predikat variabel tetap memindai semua fakta.

## 2. Hasil (bench `datalog_bench`, in-process, `tesoci`)

| Node | Path benar | Sebelum (ms) | Sesudah (ms) | Perubahan |
|---:|---:|---:|---:|---:|
| 20 | 190/190 | 7,584 | 6,201 | −18% |
| 30 | 435/435 | 35,525 | 30,548 | −14% |
| 40 | 780/780 | 99,825 | 92,479 | −7% |
| 60 | 1.770/1.770 | 491,526 | 451,564 | −8% |
| 80 | 3.160/3.160 | 1.518,680 | 1.432,372 | −6% |

`ctest`: 10/10 lulus setelah perubahan.

## 3. Batasan

- Perbaikan kecil (6–18%): bottleneck utama adalah evaluasi semi-naif yang belum ada
  (setiap round mencocokkan ulang semua kombinasi edge × path).
- Indeks predikat dibangun ulang tiap rule per round (belum global/persisten).

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/datalog_bench.cpp \
    src/core/logic_engine.cpp src/core/unify.cpp -o /tmp/datalog_bench
/tmp/datalog_bench 80
```
