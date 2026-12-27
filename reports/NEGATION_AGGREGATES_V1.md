# RB3 Negasi & Agregat v1 (C04)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-negation`
- Berkas: `src/core/logic_engine.cpp`, `src/core/grounded_reasoner.cpp`,
  `src/vault/knowledge_codec.cpp`, `src/main.cpp`, `tests/test_datalog.cpp`,
  `scripts/negation_eval.sh`, `reports/NEGATION_AGGREGATES_V1.md`

## 1. Perubahan

- **Negasi pada premis**: premis yang diawali `!` (mis. `!blocked:?y`) berarti negasi
  (negation-as-failure) — `is_atom` mengizinkan `!`. `LogicEngine` mengevaluasi aturan
  bernotasi negatif setelah pencocokan premis positif: jika hasil substitusi membuat atom
  ternegasi sudah ada di `known`, rule dilewati; jika belum ada, kesimpulan ditambahkan.
  `GroundedReasoner` melewati premis ternegasi saat menghitung provenance.
- **Agregat dasar**: CLI `redbean count <cartridge.rbn> <pattern>` menghitung jumlah fakta
  (awal + turunan) yang cocok dengan pola bervariabel; mencetak `COUNT\t<N>`.
- **Tes**: `tests/test_datalog.cpp` (negasi variabel & ground); `scripts/negation_eval.sh`.

## 2. Hasil (Instabox `tesoci`)

| Uji | Hasil |
|---|---|
| `cmake --build build -j2` | sukses |
| `ctest --test-dir build --output-on-failure` | **10/10 lulus** |
| `scripts/negation_eval.sh build/redbean` | `path_count=4` (harapan 4); `safe_count=3` (harapan 3; edge ke n2 diblokir); `blocked_query_rc=4` (ditolak) |

Aturan uji: `edge:?x:?y → path:?x:?y`; `edge:?x:?y, !blocked:?y → safe:?x:?y`; fakta
`edge:n0:n1`..`edge:n3:n4` + `blocked:n2`.

## 3. Batasan

- Negasi berbasis "negation-as-failure" terhadap `known` saat evaluasi; belum ada pemeriksaan
  stratifikasi otomatis (program non-terstratifikasi bisa memberi hasil yang bergantung urutan).
- Agregat baru `COUNT` (belum ada sum/min/max/group-by di aturan).
- Belum ada benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
bash scripts/negation_eval.sh build/redbean
```
