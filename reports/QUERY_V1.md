# RB3 Unified Query v1 — Inference + Plan + Provenance (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-query`
- Berkas: `src/main.cpp`, `scripts/planner_eval.sh`, `reports/QUERY_V1.md`

## 1. Perubahan

- CLI baru: `redbean query <cartridge.rbn> <goal>` — satu panggilan menjalankan:
  1. `GroundedReasoner` (forward chaining + provenance) → `INFERRED yes/no` dan `SOURCES <blok>`;
  2. `Planner` (backward chaining via `RetrievalIndex`) → `PLAN OK steps=N` atau `NO_PLAN` + `MISSING`.
  - Exit 0 hanya bila `INFERRED yes` dan `PLAN OK`; selain itu exit 4.
- `scripts/planner_eval.sh` kini juga menghitung `query_agreement` (query yang INFERRED=yes dan PLAN=OK).

## 2. Hasil (Instabox `tesoci`, vault silsilah 6 orang, 20 blok)

| Metrik | Nilai |
|---|---:|
| Blok vault | 20 |
| Query plan | 15 |
| Sukses | 15 (`failure=0`) |
| Total langkah | 35 (avg 2,33) |
| Query agreement (INFERRED=yes & PLAN=OK) | 15/15 |
| Goal negatif (`ancestor:p5:p0`) | `rejected` |
| Rata-rata latensi plan | 2,475 ms (termasuk startup CLI) |

`ctest`: 9/9 lulus setelah perubahan `main.cpp`.

## 3. Batasan

- Vault kecil (silsilah 6 orang, ground Horn rules tanpa variabel).
- `query` belum mendukung pertanyaan bahasa alami; goal harus berupa atom persis.
- Belum ada pemetaan ke benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
bash scripts/planner_eval.sh build/redbean
```
