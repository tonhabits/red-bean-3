# RB3 Query Real-Data v1 — `redbean query` pada 30 Negara → Ibu Kota (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0, CMake 3.31.6
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-realdata`
- Berkas: `scripts/query_eval_realdata.sh`, `reports/QUERY_REALDATA_V1.md`

## 1. Apa yang diukur

Vault berisi 30 fakta `ibu-kota:<negara>:<kota>` + 30 aturan `ibu-kota:<negara>:<kota> →
beribukota:<negara>:<kota>` (60 blok). Untuk tiap pasangan, `redbean query <vault>
beribukota:<negara>:<kota>` dijalankan dan dihitung sukses hanya bila `INFERRED yes` dan
`PLAN OK`. Satu goal negatif `beribukota:indonesia:tokyo` diuji harus gagal (exit ≠ 0).

## 2. Hasil (Instabox `tesoci`, satu run)

| Metrik | Nilai |
|---|---:|
| Blok vault | 60 |
| Query | 30 |
| Sukses (`INFERRED=yes` & `PLAN=OK`) | 30 |
| Akurasi | 1,0000 |
| Goal negatif | exit 4 (ditolak) |
| Latensi rata-rata | 3,871 ms/query (termasuk startup CLI `redbean`) |

## 3. Batasan

- Data fakta/aturan dibuat manual (ground Horn propositional, tanpa variabel); bukan ekstraksi otomatis.
- Jawaban terbatas pada atom yang ditanyakan (belum pertanyaan bahasa alami).
- Latensi termasuk startup proses; benchmark in-process terpisah ada di `bench/`.
- Belum ada benchmark eksternal (AA/Epoch: `NOT_TESTED`).

## 4. Reproduksi

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
ctest --test-dir build --output-on-failure
bash scripts/query_eval_realdata.sh build/redbean
```
