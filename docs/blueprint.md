# Blueprint: Red Bean 3

Rangkuman arsitektur dari dokumen sumber lokal proyek, dengan status klaim jujur di bagian akhir.

## Visi

Mendemokratisasi AI tingkat tinggi: penalaran universal, multimodalitas, dan otonomi di hardware konsumen standar (CPU x86_64 AVX2 / ARM64 NEON, RAM 4-8 GB, GPU lama opsional).

## Arsitektur modul

| Modul | Fungsi |
|---|---|
| `hal/platform_hal.hpp` | Zero-copy mmap (POSIX/Windows/Wasm fallback), append-only lock (`FS_APPEND_FL` / `FILE_APPEND_DATA`), SIMD XOR/popcnt (AVX2/NEON) |
| `core/rubik_synth` | Sintesis permutasi bit dari seed primitif (XOR, ROTL64, PEXT, PDEP), state kubus 6x64-bit |
| `core/state_vault` | Fixed-size recurrent state (ring 512 KB), O(1) memori terhadap panjang konteks |
| `core/grammar_mask` | Bitmask grammar constraint (JSON, C++20, Rust, OpenSCAD, DXF, dll.) + strict grounding gate |
| `vault/merkle_vault` | `.rbn` append-only, rantai Merkle SHA-256, zero-deletion (`SUPERSEDES_BLOCK_ID`), crash recovery |
| `vault/vun_federation` | Box-in-Box Radix-Trie + B-Tree (hash semantik 128-bit), federasi multi-kartrid, arbitrase konflik |
| `bapc/` | Kompilasi/dekompilasi prompt <-> `.rbn`; Matrix-Key DRM (ChaCha20-Poly1305) dengan mode terbuka/terkunci/hybrid |
| `autonomous/gap_scanner` | Antrean `challenge/` (inotify / ReadDirectoryChangesW), pemindaian celah modalitas, validasi di sandbox |
| `autonomous/stream_distiller` | Penyerapan aliran web, ekstraksi aksioma + persona cartridge |
| `core/rb4_evolver` | Shadow permutation mutator + regression gate menuju Red Bean 4 |
| `mcp_bridge.hpp` | JSON-RPC 2.0 / MCP (stdio/HTTP), Human-in-the-Loop safety gatekeeper |
| `web_ui.hpp` | Web UI tertanam (HTML5/CSS/JS constexpr), telemetri, approval queue |

## Format `.rbn`

- Header 64 byte: `magic[8] = "RBN3CORE"`, `format_version`, `flags` (APPEND_ONLY, MERKLE_LOCKED, MATRIX_LOCKED), `genesis_timestamp`, `total_blocks`, `genesis_hash` (SHA-256).
- Blok Merkle berantai: `block_index`, `ModalityType` (TEXT_AXIOM, CODE_SYNTHESIS, CAD_GEOMETRY_3D, AUDIO_SPECTRAL, VISION_STRUCT, AGENTIC_WORKFLOW, NATIVE_TOOL_BIN), `compression_type` (ZSTD / XOR_DELTA+ZSTD), `payload_size`, `prev_block_hash`, `payload_hash`, `confidence_score`, footer `ENDBLOCK`.
- Pembaruan = blok baru yang menandai `SUPERSEDES_BLOCK_ID`, bukan penimpaan.

## Antarmuka

- CLI: `redbean --query`, `--daemon`, `--bapc-compile`, `--bapc-decompile`.
- Kontrol daemon: `SIGUSR1` (pause + checkpoint atomik < 50 ms), `SIGUSR2` (resume), endpoint `/v1/daemon/*` dan tombol Web UI.
- API OpenAI/Ollama-compatible: `/v1/chat/completions` (SSE), `/v1/models`, `/api/tags`, tool calling.
- Marketplace (Red Bean Hub): registry terfederasi Git-backed + distribusi P2P/object mirror, inspeksi header 64 byte tanpa membuka payload (Ed25519 + Merkle root + ZK quality proof).

## Landasan riset yang dikutip dokumen sumber

- Differentiable Logic Gate Networks (`arXiv:2210.08277`, `arXiv:2411.04732`)
- BitNet b1.58 (`arXiv:2402.17764`, `arXiv:2504.12285`)
- Mamba (`arXiv:2312.00752`)
- Lottery Ticket Hypothesis (`arXiv:1803.03635`), RAG (`arXiv:2005.11401`)

## Status klaim

**Terukur / standar:** format biner sendiri, mmap, Merkle/SHA-256, ChaCha20-Poly1305, zstd, grammar-constrained decoding, SIMD bitwise ops, API gateway OpenAI-compatible.

**Perlu diukur:** kecepatan lookup `< 0.2 ms`, RSS `< 50 MB`, TPS di hardware target.

**Visi / belum terbukti:** "0% halusinasi", "infinite context O(1)", "3.000-15.000 TPS", "setara 5T parameter dari seed 32 MB", pencapaian penalaran setara model frontier dari mesin kecil. Klaim-klaim ini adalah target desain, bukan hasil terverifikasi. Penalaran berkualitas berasal dari knowledge/bobot yang dipelajari; mesin kecil + retrieval kuat untuk tugas terstruktur, bukan pengganti model frontier untuk penalaran umum.

## Urutan build

1. `CMakeLists.txt` + `platform_hal.hpp`, kompilasi bersih.
2. `core/` (rubik_synth, state_vault, grammar_mask), verifikasi jejak RAM.
3. `vault/` (merkle_vault, vun_federation) + test.
4. `bapc/` + matrix DRM + test.
5. `autonomous/` + `main.cpp` (daemon, sinyal) + seluruh suite test.
