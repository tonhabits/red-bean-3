# Red Bean 3

Mesin penalaran deterministik bare-metal (C++20) + vault pengetahuan terindeks (`.rbn`).

- Inti logika kecil (~33 MB) yang **terpisah** dari gudang fakta (`vault.rbn`) - memisahkan kecerdasan dari hafalan.
- Operasi bitwise/SIMD (XOR, POPCNT, ROTL, PEXT/PDEP) alih-alih matriks floating-point raksasa.
- Format `.rbn`: append-only, rantai Merkle SHA-256, blok bermodalitas, validasi CRC64.
- Zero-stub policy: setiap modul wajib punya unit test deterministik; tanpa `// TODO`.

## Status

Proyek dalam tahap rancangan. `docs/blueprint.md` memuat peta arsitektur dan status klaim (terukur / perlu diukur / visi).

## Prinsip

- Tanpa Python/PyTorch/ONNX/Node.js di runtime inti.
- Deterministik bit-reproducible untuk input dan seed yang sama.
- Lisensi terbuka (MIT / Apache 2.0) sesuai dokumen sumber.
