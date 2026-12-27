# RB3 Vault Reinforcement v1 — `redbean reinforce` (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-reinforce`
- Berkas: `src/main.cpp`, `scripts/reinforce_eval.sh`, `reports/REINFORCE_V1.md`

## 1. Perubahan

- CLI baru: `redbean reinforce <cartridge.rbn>` — menjalankan `GroundedReasoner` atas fakta +
  aturan vault, lalu menambahkan fakta turunan yang belum ada sebagai blok `RBFACT1`
  (modalitas text, confidence 10000) ke vault dan menyimpan atomik
  (`save_vault_file_atomic`). Idempoten: panggilan kedua tidak menambah apa pun.
- Vault yang diperkuat tetap lolos rantai integritas (`vault-verify`).

## 2. Hasil (Instabox `tesoci`, vault silsilah 6 orang)

| Metrik | Sebelum | Sesudah |
|---|---:|---:|
| Blok vault | 20 | 35 |
| Rencana `ancestor:p0:p5` | `PLAN OK: 5 step(s)` | `PLAN OK: 0 step(s)` (fakta langsung) |

- `reinforce` pertama: `APPENDED 15`; kedua: `APPENDED 0`.
- `vault-verify` setelah penulisan: `OK: 35 blocks, tip f23a6a18...`.
- `ctest`: 9/9 lulus setelah perubahan `main.cpp`.

## 3. Batasan

- Fakta turunan disimpan tanpa provenance blok asal (kehilangan jejak derivasi) — kandidat perbaikan berikutnya.
- Aturan Horn tetap ground (tanpa variabel); tidak ada kebijakan memilih fakta mana yang layak disimpan.
- `reinforce` menulis ulang seluruh file vault secara atomik (O(ukuran vault)).
- Belum ada benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake --build build -j2 && ctest --test-dir build --output-on-failure
bash scripts/reinforce_eval.sh build/redbean
```
