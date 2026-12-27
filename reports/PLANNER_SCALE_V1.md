# RB3 Planner Scale Evaluation v1 (C04 lanjutan)

- Waktu (UTC): 2026-12-27
- Sistem: Instabox `tesoci`, Linux x86_64, g++ 14.2.0
- Branch kerja: `tonhabits/red-bean-3` `loop/c04-planner-scale`
- Berkas: `bench/planner_scale_eval.cpp`, `reports/PLANNER_SCALE_V1.md`

## 1. Apa yang diukur

Evaluasi in-process `Planner` (yang mencari aturan via `RetrievalIndex`) pada silsilah rantai
N orang: N−1 fakta `parent`, N−1 aturan dasar `ancestor`, dan aturan transisi ground
`parent(X,Y), ancestor(Y,Z) → ancestor(X,Z)` untuk semua i<j. Semua query `ancestor:p_i:p_j`
(i < j) dijalankan, lalu dibandingkan dengan `GroundedReasoner` (LogicEngine).

## 2. Hasil (satu run, `tesoci`)

| Orang | Fakta | Aturan | Query | Sukses | Akurasi | Rata-rata langkah | Build Planner (ms) | ns/query |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 30 | 29 | 435 | 435 | 435 | 1,000000 | 10,33 | 0,400 | 13.093,4 |
| 60 | 59 | 1.770 | 1.770 | 1.770 | 1,000000 | 20,33 | 1,613 | 45.983,3 |
| 100 | 99 | 4.950 | 4.950 | 4.950 | 1,000000 | 33,67 | 4,430 | 220.123,1 |

`reasoner_derived_ancestor` = jumlah query pada ketiga ukuran (435 / 1.770 / 4.950) — semua
goal yang diturunkan LogicEngine berhasil direncanakan Planner (kecocokan 100%).

## 3. Batasan

- Dataset silsilah sintetis dengan ground Horn rules (tanpa variabel); pembangkitan aturan
  transisi O(N²), sehingga 100 orang = 4.950 aturan.
- Angka latensi in-process satu run pada vCPU bersama; belum diuji pada data domain nyata
  maupun benchmark eksternal (AA/Epoch: `NOT_TESTED`).
- Planner memakai retrieval hanya untuk mencari aturan per subgoal; belum ada optimasi cache
  subgoal lintas query.

## 4. Reproduksi

```sh
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Isrc bench/planner_scale_eval.cpp \
    src/core/planner.cpp src/core/retrieval_index.cpp src/core/grounded_reasoner.cpp \
    src/core/logic_engine.cpp -o /tmp/planner_scale_eval
/tmp/planner_scale_eval 100
```
