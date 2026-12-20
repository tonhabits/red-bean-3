# Desain: manifest persetujuan sumber bertanda tangan

Status: **rancangan; belum diimplementasikan**. Jangan memakai status allowlist lokal sebagai pengganti tanda tangan. Red Bean 3 saat ini hanya dapat mencocokkan SHA-256 payload terhadap file allowlist biasa.

## Tujuan dan batas klaim

Manifest bertanda tangan nantinya memberi cara untuk memeriksa bahwa pemegang kunci tertentu menyetujui byte record tertentu. Tanda tangan tidak membuktikan klaim ilmiah/faktual benar, identitas dunia nyata pemegang kunci, atau bahwa kunci tetap aman. Verifikasi harus menghasilkan status terpisah dari hasil inferensi.

## Bentuk data yang direncanakan

Versi pertama adalah manifest detached dan kanonis, bukan perubahan diam-diam pada format `.rbn`. Isi yang ditandatangani mencakup:

- domain separation khusus Red Bean 3 dan versi format;
- ID kunci publik yang dihitung dari kunci publik;
- daftar record dalam urutan kanonis, tiap entri berisi schema record (`RBFACT1`/`RBRULE1`), modality, panjang payload, dan SHA-256 payload;
- signature detached atas serialisasi kanonis lengkap.

Verifier harus menghitung ulang panjang dan digest dari payload blok aktual sebelum menerima manifest. Penggunaan digest saja mengikat persetujuan pada byte konten yang tepat; bila kelak identitas penerbit, tanggal, lisensi, atau URL sumber memiliki makna semantik, field itu harus dimasukkan ke record yang ditandatangani, bukan dipercaya dari metadata yang tidak terikat.

## Model kunci dan status verifikasi

- Pemilik mengimpor/pin public key secara eksplisit lewat trust store lokal. Private key tidak disimpan di vault `.rbn`, tidak dicetak ke log, dan tidak dibuat otomatis.
- Kunci yang tidak dikenal menghasilkan `UNKNOWN_KEY`; signature salah atau isi berubah menghasilkan `INVALID`; manifest valid dengan kunci yang dipin menghasilkan `SIGNATURE_VALID`.
- `SIGNATURE_VALID` berarti persetujuan kriptografis dari kunci yang dipin, bukan `FACT_TRUE`. Label itu tidak boleh menaikkan confidence atau mengubah inferensi tanpa kebijakan terpisah.
- Rotasi/revokasi memerlukan prosedur eksplisit dan format berversi. Tanggal kedaluwarsa hanya bermakna bila sumber waktu tepercaya ditetapkan; jangan menganggap jam sistem cukup.
- Local trust store tetap file yang dapat dimodifikasi oleh pemilik/penyerang lokal. Menandatangani manifest tidak melindungi trust store dari pengambilalihan host.

## Pilihan kriptografi dan larangan

Gunakan implementasi Ed25519 dari dependensi kriptografi yang dipelihara dan dapat diaudit, melalui API publiknya. Sebelum memilih dependency, verifikasi lisensi, dukungan toolchain Windows/Linux/ARM, cara static linking, ukuran runtime, dan tersedianya test-vector resmi. **Dilarang** membuat algoritma tanda tangan sendiri, mengandalkan `openssl`/`ssh-keygen` sebagai subprocess runtime, atau menganggap SHA-256 allowlist sebagai signature.

Integrasi belum boleh dinyatakan siap sampai dependensi dapat dibangun dan diuji di CI target. Pada lingkungan pengembangan saat rancangan ini dibuat, executable OpenSSL tersedia tetapi header pengembangan OpenSSL dan CMake tidak tersedia; karena itu verifier berbasis OpenSSL belum dapat diverifikasi end-to-end di sini.

## Acceptance tests sebelum dianggap selesai

1. RFC 8032 known-answer vectors untuk keypair, sign, dan verify.
2. Manifest valid dengan key yang dipin -> `SIGNATURE_VALID`; key tidak dikenal -> `UNKNOWN_KEY`.
3. Ubah satu byte payload, modality, schema, urutan entri, key ID, atau signature -> penolakan.
4. Tolak serialisasi non-kanonis, duplicate entry, truncated input, ukuran/count berlebih, dan versi yang tidak dikenal.
5. Round-trip menghasilkan byte serialisasi yang sama pada compiler/platform yang didukung.
6. Uji bahwa signature valid tidak mengubah nilai kebenaran fakta, hasil inferensi, atau confidence secara implisit.
7. Catat benchmark ukuran, waktu verifikasi, ukuran biner, dan perilaku build statis/dinamis.
