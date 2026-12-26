# RB3 Retrieval Index v0 (C04)

- Waktu (UTC): 2026-12-26
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Repo: `tonhabits/red-bean-3`, branch `loop/c04-retrieval-index`
- Berkas: `src/core/retrieval_index.hpp`, `src/core/retrieval_index.cpp`, `tests/test_retrieval_index.cpp`,
  `src/main.cpp`, `CMakeLists.txt`, `scripts/retrieval_bench.sh`

## 1. Apa yang dibuat

Indeks retrieval deterministik atas pengetahuan vault (fakta `RBFACT1` + aturan Horn `RBRULE1`)
yang di-decode oleh `decode_knowledge_vault`:

- `RetrievalIndex(const KnowledgeBase&)` membangun inverted index token → record
  (fact/rule) dengan tokenisasi huruf kecil `[a-z0-9]+` (pemisah `:`, `-`, `_`, `.`, spasi).
  Aturan Horn mengindeks kesimpulan + seluruh premis.
- `search(query, limit)`:
  - kecocokan atom persis (tanpa peduli huruf besar/kecil) → skor +1000;
  - setiap token query yang cocok → +10;
  - urut deterministik: skor menurun, lalu `block_index` menaik, lalu fact sebelum rule;
  - query kosong/tanpa cocok → daftar kosong; `limit` dibatasi.
- CLI baru: `redbean retrieve <cartridge.rbn> <query> [limit]` — mencetak
  `<block_index>\t<fact|rule>\t<score>\t<atom>` lalu ringkasan
  `N match(es) from F fact(s), R rule(s), T term(s)`.

## 2. Verifikasi

| Uji | Hasil |
|---|---|
| `cmake --build build -j2` (Release, `-Wall -Wextra -Werror`) | sukses, 0 warning |
| `ctest --test-dir build --output-on-failure` | **8/8 lulus** (termasuk `test_retrieval_index` baru) |
| `scripts/retrieval_bench.sh build/redbean` | `vault_blocks=60`, `queries=60 hits=60 hit_rate=1.0000`, `avg_query_ms=2.278` (termasuk startup proses `redbean`) |

### Benchmark (data nyata: 30 negara → ibu kota)

Vault berisi 30 fakta `ibu-kota:<negara>:<kota>` + 30 aturan
`negara:<negara> → beribukota:<negara>:<kota>` (60 blok). Query: 30 nama ibu kota + 30 nama
negara, masing-masing `redbean retrieve <vault> <query> 5`. Semua 60 query menemukan fakta
yang diharapkan (hit rate 1,0000; output top-5).

## 3. Batasan

- Ini indeks leksikal (token + atom persis), belum embedding/semantik; sinonim tidak dikenali
  kecuali lewat token yang sama.
- Skor bersifat heuristik deterministik (exact 1000, token 10), bukan probabilitas.
- Latensi diukur per pemanggilan CLI (termasuk startup proses), bukan in-process per kueri.
- Dataset benchmark baru 60 blok; skala besar (ribuan blok) belum diukur.

## 4. Reproduksi

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
bash scripts/retrieval_bench.sh build/redbean
```
