# Red Bean 3

Red Bean 3 adalah proyek riset eksperimental untuk membangun mesin AI lokal yang mandiri, deterministik sejauh mungkin, dan memisahkan pemrosesan dari vault pengetahuan. Kode yang tersedia mencakup fondasi vault serta mesin inferensi simbolik kecil; ini **belum** model generatif atau AI umum.

- **Arah riset, belum tercapai:** memisahkan pemrosesan dari memori fakta dan menjalankan sistem lokal yang hemat sumber daya.
- **Sudah tersedia:** `core/logic_engine` melakukan forward-chaining deterministik pada aturan Horn eksplisit; `core/grounded_reasoner` merambatkan indeks blok sumber ke setiap hasil turunan. Keduanya tidak memahami bahasa alami atau menjamin bahwa fakta input benar.
- **Belum diimplementasikan:** inti logika 33 MB, operasi SIMD/PEXT/PDEP sebagai model penalaran, retrieval semantik, pembelajaran parameter, dan kemampuan multimodal.
- **Fondasi tersedia:** format `.rbn` berantai SHA-256 dengan blok bermodalitas dan checksum CRC-64/XZ. Operasi tambah blok bersifat append secara logis; penyimpanan file saat ini mengganti serialisasi cartridge secara atomik.
- Setiap klaim performa atau akurasi harus dibuktikan melalui pengukuran dan pengujian yang dapat diulang.

## Status saat ini

Fondasi yang benar-benar tersedia saat ini: SHA-256, CRC-64/XZ, CLI hash/checksum, dan pustaka vault `.rbn` versi 1 dengan append, serialisasi, validasi rantai, serta penolakan data rusak. Ini **belum** merupakan model AI, mesin penalaran universal, atau daemon belajar mandiri. Klaim visi dan batas yang belum terbukti dicatat di `docs/blueprint.md`; pendekatan riset, kriteria bukti, dan prinsip kedaulatan data dirangkum di `docs/research-charter.md`.

Build dan test (CMake 3.20+):

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CLI lokal: `redbean hash <file|->`, `redbean crc <file|->`, `redbean vault-init <file.rbn>`, `redbean vault-add <file.rbn> <text|code|cad|audio|vision|agent|tool> <confidence 0..10000> <payload-file>`, `redbean vault-list <file.rbn>`, `redbean vault-search <file.rbn> <query-file>`, `redbean vault-verify <file.rbn>`, `redbean knowledge-check <file.rbn>`, `redbean knowledge-infer <file.rbn>`, dan `redbean knowledge-query <file.rbn> <proposition-id> [source-allowlist.rba]`. Query hanya menerima ID persis: hasil `NULL` diberikan bila inferensi lengkap dan proposisi tidak didukung; batas inferensi menghasilkan `INCOMPLETE`, bukan `NULL`. Allowlist opsional hanya menandai digest payload yang ditinjau secara lokal—bukan tanda tangan atau jaminan kebenaran. Format fakta/aturan dan allowlist dijelaskan di `docs/knowledge-format.md` dan `docs/source-allowlist.md`. `vault-search` adalah pencarian substring byte persis, sensitif kapital (KMP, pola maksimal 1 MiB, hasil dibatasi 100.000) dan bukan pencarian semantik. File vault dibaca dengan batas 1 GiB dan penulisan dilakukan melalui temporary file, flush, lalu atomic replace pada filesystem yang mendukungnya. Setiap `vault-add` menulis ulang serialisasi cartridge secara atomik; ini **bukan** append fisik in-place dan belum memiliki pemulihan transaksi setelah crash.

Format `.rbn` v1 saat ini merupakan format biner proyek yang baru; perubahan format ke depan harus memakai versi baru atau migrasi eksplisit. Hash chain mendeteksi perubahan dibanding tip tepercaya, tetapi bukan tanda tangan kriptografis dan tidak membuktikan kebenaran fakta.

## Prinsip

- Tanpa Python/PyTorch/ONNX/Node.js di runtime inti.
- Deterministik bit-reproducible untuk input dan seed yang sama.
- Lisensi terbuka (MIT / Apache 2.0) sesuai dokumen sumber.
