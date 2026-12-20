# Format record pengetahuan Red Bean 3 (v1)

Codec ini sengaja kecil dan eksplisit agar input dapat diuji tanpa model eksternal atau parsing bahasa alami. Payload berupa bytes ASCII persis, tanpa newline akhir. Integer indeks blok berasal dari posisi blok di cartridge `.rbn` yang sudah lolos pemeriksaan integritas.

## Fakta

Payload fakta harus menggunakan modality `TextAxiom` dan format:

```text
RBFACT1<TAB>proposition-id
```

Contoh: `RBFACT1\tbiology:bird`. Identifier hanya boleh berisi huruf ASCII, angka, `:`, `_`, `-`, atau `.`, dengan panjang 1–128 byte.

## Aturan Horn

Payload aturan harus menggunakan modality `CodeSynthesis` dan format:

```text
RBRULE1<TAB>premise-1,premise-2<TAB>conclusion
```

Contoh: `RBRULE1\tbiology:bird,logic:has-wings\tlogic:can-fly`. Aturan wajib memiliki 1–32 premis unik. Identifier premis dan kesimpulan mengikuti batas fakta.

## Perilaku decoder dan inferensi

- Block yang tidak diawali prefix terreservasi `RBFACT1` atau `RBRULE1` dianggap opaque dan dihitung sebagai ignored; block dengan prefix tersebut tetapi schema salah membuat pemeriksaan gagal.
- Modality harus cocok dengan tipe record. Record yang valid menjadi fakta/aturan dengan `block_index` sebagai provenance.
- `knowledge-infer` menjalankan forward-chaining atas ID proposisi yang sama persis, lalu mencetak block sumber untuk fakta dan kesimpulan terpilih. `knowledge-query <vault> <proposition-id>` hanya menerima ID eksak: mengembalikan `SUPPORTED` beserta block sumber bila ada bukti, `NULL` hanya bila closure selesai tanpa dukungan, dan `INCOMPLETE` bila batas inferensi tercapai sebelum ketiadaan dapat dipastikan. Provenance adalah jejak asal input, bukan bukti bahwa sumber benar atau kredibel.
- Confidence score belum memengaruhi inferensi. Sistem tidak membaca atau memahami kalimat alami, tidak melakukan ekstraksi otomatis, dan belum mendukung negasi, variabel, fungsi, probabilitas, maupun pencarian semantik.
- Decoder memvalidasi cartridge dan struktur record, tetapi belum mengautentikasi tip terhadap tanda tangan tepercaya. Block index selalu berasal dari cartridge yang sedang dibaca; tidak ada pointer eksternal yang diikuti.
