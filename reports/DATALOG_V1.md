# RB3 Datalog Rules v1 — Variabel & Unifikasi di RBRULE1 + LogicEngine + Planner (C04)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-datalog`
- Berkas: `src/core/unify.hpp/.cpp`, `src/core/logic_engine.cpp`, `src/core/planner.hpp/.cpp`,
  `src/vault/knowledge_codec.cpp`, `tests/test_datalog.cpp`, `scripts/datalog_eval.sh`,
  `CMakeLists.txt`

## 1. Perubahan

- **Variabel di atom**: token yang dimulai `?` (mis. `parent:?x:?y`) adalah variabel; `is_atom`
  di `knowledge_codec` kini mengizinkan karakter `?`. Format `RBRULE1` tidak berubah selain itu.
- **`core/unify`**: `split_atom`, `is_variable_token`, `atom_has_variable`, `unify_atom`
  (cocokkan pola ↔ atom ground, termasuk variabel berulang harus sama), `substitute_atom`.
- **LogicEngine**: aturan bervariabel dievaluasi dengan backtracking pencocokan premis ↔ fakta
  known, menghasilkan fakta ground turunan (dengan `Derivation` memuat premis terinstansiasi).
  Aturan ground tetap memakai jalur cepat lama.
- **Planner**: backward chaining kini meng-handle variabel — unifikasi kesimpulan aturan dengan
  goal (ground), lalu menyelesaikan premis; variabel yang belum terikat dicari lewat fakta yang
  cocok (`solve_premises`). Aturan ground tetap lewat `RetrievalIndex` fast-path.
- **Tes**: `tests/test_datalog.cpp` (unify, variable rule closure, planner variable).

## 2. Hasil (Instabox `tesoci`)

| Uji | Hasil |
|---|---|
| `cmake --build build -j2` | sukses |
| `ctest --test-dir build --output-on-failure` | **10/10 lulus** (termasuk `test_datalog`) |
| `scripts/datalog_eval.sh build/redbean` (rantai 10 node) | `derived_path_facts=45 (harapan 45)`; `knowledge_infer_ms=2,035` (termasuk startup CLI); `plan=PLAN OK: 9 step(s) for path:n0:n9`; `query_rc=0`; `negative_rc=4` |

Aturan yang diuji di vault: `RBRULE1\tedge:?x:?y\tpath:?x:?y` dan
`RBRULE1\tedge:?x:?y,path:?y:?z\tpath:?x:?z`.

## 3. Batasan

- Semua variabel bersifat lokal per aturan (tanpa pernyataan kesetaraan antar token / fungsi).
- Unifikasi hanya pola-atom ↔ atom-ground; belum ada negasi (`not`) atau agregat.
- Planner tidak memakai memo lintas query; evaluasi variabel memakai pencarian fakta linear.
- Benchmark eksternal (AA/Epoch) tetap `NOT_TESTED`; belum ada klaim 33 MB.

## 4. Reproduksi

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
ctest --test-dir build --output-on-failure
bash scripts/datalog_eval.sh build/redbean
```
