# RB3 Variable Query v1 — Query Datalog dengan `?variabel` (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-query-vars`
- Berkas: `src/main.cpp`, `scripts/datalog_eval.sh`, `reports/QUERY_VARS_V1.md`

## 1. Perubahan

- `redbean query <vault> <goal>` kini mendukung goal dengan variabel (mis. `path:n0:?y`):
  setelah inferensi (`GroundedReasoner`), goal di-unify terhadap semua fakta turunan/awal,
  setiap hasil dicetak `MATCH\t<fakta>`, lalu `MATCHES\t<N>`; exit 0 bila ada match (exit 4 bila tidak).
- Goal ground tetap seperti sebelumnya (`INFERRED`, `SOURCES`, `PLAN`).
- `scripts/datalog_eval.sh` juga memeriksa `path:n0:?y`.

## 2. Hasil (Instabox `tesoci`, rantai 10 node: 9 fakta edge + 2 aturan bervariabel)

| Uji | Hasil |
|---|---|
| `ctest --test-dir build --output-on-failure` | 10/10 lulus |
| `derived_path_facts` | 45/45 |
| Query ground `path:n0:n9` | sukses (`rc=0`) |
| Query variabel `path:n0:?y` | **9 match** (harapan 9), `rc=0` |
| Query negatif `path:n9:n0` | ditolak (exit 4) |
| `knowledge-infer` | 2,472 ms (termasuk startup CLI) |
| Plan `path:n0:n9` | `PLAN OK: 9 step(s)` |

## 3. Batasan

- Query variabel hanya menjawab pasangan binding yang cocok dengan fakta turunan (bukan
  Datalog penuh dengan `not`/agregat); tidak menampilkan tabel substitusi eksplisit selain fakta.
- Unifikasi tetap pola-atom ↔ atom-ground.

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
bash scripts/datalog_eval.sh build/redbean
```
