# RB3 Planner Evaluation v1 — End-to-End CLI pada Vault Silsilah (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-planner-eval`
- Berkas: `scripts/planner_eval.sh`

## 1. Apa yang diukur

Evaluasi end-to-end `redbean plan <vault> <goal>` atas vault nyata (rantai silsilah 6 orang
`p0 → p1 → … → p5`):

- 5 fakta `RBFACT1 parent:p{i}:p{i+1}`;
- 5 aturan dasar `parent(X,Y) → ancestor(X,Y)`;
- 10 aturan transisi `parent(X,Y), ancestor(Y,Z) → ancestor(X,Z)`;
- total 20 blok (5 fakta + 15 aturan).

Query: semua 15 pasangan `ancestor:p{i}:p{j}` (i < j), plus 1 goal negatif `ancestor:p5:p0`.

## 2. Hasil (Instabox `tesoci`, satu run)

| Metrik | Nilai |
|---|---:|
| Blok vault | 20 |
| Query | 15 |
| Sukses | 15 (`failure=0`) |
| Total langkah rencana | 35 |
| Rata-rata langkah per rencana | 2,33 |
| Goal negatif (`ancestor:p5:p0`) | `rejected` (exit != 0) |
| Latensi rata-rata | 3,249 ms/query (termasuk startup proses `redbean`) |

`ctest` sebelumnya (build sama): 9/9 lulus.

## 3. Batasan

- Vault kecil (20 blok) dan ground rules dibuat manual (Horn propositional tanpa variabel).
- Latensi per panggilan CLI termasuk startup proses; benchmark in-process terpisah ada di
  `bench/planner_bench.cpp` (rantai 200 aturan: ≈ 345 µs/panggilan di MSVC Release).
- Planner belum memakai retrieval untuk pencarian aturan (masih peta `conclusion → rules`);
  belum ada pemetaan ke benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
ctest --test-dir build --output-on-failure
bash scripts/planner_eval.sh build/redbean
```
