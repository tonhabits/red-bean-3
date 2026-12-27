# RB3 Planner v0 + Retrieval Allocation v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Windows x64 (DESKTOP-1FS93EU), MSVC 14.51 (VS 18 Community), CMake + Ninja
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-planner`
- Berkas: `src/core/retrieval_index.cpp`, `src/core/planner.hpp/.cpp`,
  `tests/test_planner.cpp`, `src/main.cpp`, `CMakeLists.txt`,
  `bench/retrieval_bench.cpp`, `bench/planner_bench.cpp`

## 1. Perubahan

- **Optimasi alokasi retrieval**: `RetrievalIndex::search` tidak lagi membuat `std::set` per
  panggilan — token query diurutkan ke `std::vector`, kandidat memakai
  `std::set_intersection` atas vector postings yang sudah terurut.
- **Planner v0** (`Planner`): backward chaining deterministik atas fakta + aturan Horn:
  - `plan(goal)` mengembalikan urutan `PlanStep` (`rule_block_index`, `premises`, `conclusion`)
    agar goal diturunkan dari fakta; siklus dicegah dengan `visiting`/`failed`;
  - gagal → daftar `missing` (leaf yang tidak terpenuhi).
- **CLI**: `redbean plan <cartridge.rbn> <goal>` → `STEP n rule_block=… prems => concl` lalu
  `PLAN OK: N step(s)` (exit 0) atau `NO_PLAN` + `MISSING` (exit 4).
- **Tes**: `tests/test_planner.cpp` (sukses 2 langkah, fact-goal, unknown, siklus).
- **Bench**: `bench/planner_bench.cpp` (rantai 200 aturan).

## 2. Verifikasi (Windows MSVC 14.51, Release)

| Uji | Hasil |
|---|---|
| `cmake --build build` | sukses (0 error) |
| `ctest --test-dir build --output-on-failure` | **9/9 lulus** (termasuk `test_planner` baru) |

### Retrieval (in-process, 10.000 query; 3 query per siklus campuran fakta/aturan)

| Dataset | Build (ms) | Hit | Match rata-rata | Indeks (ns/query) | Linear scan (ns/query) |
|---|---:|---:|---:|---:|---:|
| 5.000 fakta + 1.000 aturan | 58,932 | 10.000/10.000 | 1,35 | 19.475,2 | 77.375,5 |
| 20.000 fakta + 5.000 aturan | 303,874 | 10.000/10.000 | 2,12 | 65.162,9 | 812.326,0 |

(~4× lebih cepat dari linear scan pada 5k record, ~12,5× pada 20k record.)

### Planner

| Rantai | Iterasi | Langkah | Latensi |
|---|---:|---:|---:|
| 200 aturan | 1.000 | 200 | 344.850,5 ns/panggilan (≈ 0,34 ms) |

## 3. Batasan

- Planner masih backward chaining sederhana tanpa heuristik/biaya; belum mengambil keputusan
  dari retrieval (semua aturan diindeks per kesimpulan di map).
- Dataset benchmark sintetis; angka bervariasi antar mesin (MSVC Release di laptop ini).
- Belum ada pemetaan langsung ke benchmark eksternal (AA/Epoch: `NOT_TESTED`); belum ada klaim 33 MB.

## 4. Reproduksi

```bat
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cl /nologo /O2 /std:c++20 /EHsc /Isrc bench\retrieval_bench.cpp src\core\retrieval_index.cpp /Fe:bench\retrieval_bench.exe
bench\retrieval_bench.exe 20000 5000 10000
cl /nologo /O2 /std:c++20 /EHsc /Isrc bench\planner_bench.cpp src\core\planner.cpp /Fe:bench\planner_bench.exe
bench\planner_bench.exe 200 1000
```
