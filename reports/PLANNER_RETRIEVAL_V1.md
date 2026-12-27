# RB3 Planner via RetrievalIndex v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-planner-retrieval`
- Berkas: `src/core/planner.hpp`, `src/core/planner.cpp`

## 1. Perubahan

- `Planner` tidak lagi memakai peta `conclusion → rules`; pencarian aturan untuk suatu subgoal
  kini lewat `RetrievalIndex::search(atom, ...)` (cocok atom persis, `is_rule`) lalu mengambil
  `SourcedRule` berdasarkan `block_index`.
- Urutan aturan mengikuti hasil indeks deterministik (skor lalu `block_index`); hasil rencana
  harus identik dengan Planner sebelumnya.

## 2. Verifikasi (Instabox `tesoci`)

| Uji | Hasil |
|---|---|
| `cmake --build build -j2` | sukses |
| `ctest --test-dir build --output-on-failure` | **9/9 lulus** (termasuk `test_planner`) |
| `bash scripts/planner_eval.sh build/redbean` | `queries=15 success=15 failure=0`, `total_steps=35 avg_steps=2.33`, `negative_goal=rejected`, `avg_plan_ms=2.222` |

Hasil evaluasi sama dengan sebelum perubahan (15/15 sukses, 35 langkah, 1 goal negatif ditolak).

## 3. Batasan

- `Planner` tetap backward chaining deterministik; retrieval hanya dipakai untuk memilih
  aturan per subgoal (bukan memilih fakta terkait).
- Latensi per panggilan CLI termasuk startup; angka in-process ada di `bench/planner_bench.cpp`.
- Belum ada pemetaan ke benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
ctest --test-dir build --output-on-failure
bash scripts/planner_eval.sh build/redbean
```
