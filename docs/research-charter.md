# Piagam Riset Eksperimental Red Bean 3

## Mengapa proyek ini ada

Red Bean 3 mengeksplorasi jalur yang berbeda dari ketergantungan pada model besar dan layanan berbayar: mesin lokal yang ramping, memori pengetahuan yang terpisah dan dapat dibawa, proses yang deterministik bila memungkinkan, serta kontrol yang tetap berada pada pemilik perangkat dan datanya. Ini juga merupakan tanggapan kritis terhadap biaya, sentralisasi, dan kurangnya kendali yang dapat dirasakan pengguna pada sebagian layanan AI.

Tujuan tersebut penting sebagai arah riset, tetapi bukan bukti bahwa pendekatan ini sudah bekerja atau akan menyamai model besar. Kami akan memperlakukannya sebagai hipotesis yang harus bisa diuji dan, bila gagal, direvisi atau ditolak.

## Batas produk dan arsitektur

Red Bean 3 adalah proyek **mesin AI miliknya sendiri**. Runtime inti tidak boleh mengimpor, membungkus, atau mengandalkan Messagrant, SDK penyedia model, API inferensi eksternal, maupun LLM lain sebagai otak. Messagrant boleh menjadi harness/pengujian atau proyek agregator yang terpisah, tetapi tidak menjadi komponen runtime Red Bean 3; batas ini harus tetap jelas di source tree, dependency graph, dokumentasi, dan pengujian.

Mesin `core/logic_engine` yang mulai tersedia adalah inferensi simbolik deterministik atas aturan Horn eksplisit. Ia merupakan bagian dari eksperimen Red Bean 3, bukan model bahasa: tidak menafsirkan bahasa alami, tidak belajar parameter, dan tidak memberi jaminan kebenaran pada fakta atau aturan yang dimasukkan.

## Hipotesis yang akan diuji

1. Pemisahan mekanisme pemrosesan dari basis fakta eksternal dapat membuat jawaban faktual lebih mudah ditelusuri, diperbarui, diekspor, dan diuji daripada menyimpan seluruh fakta hanya di parameter model.
2. Untuk kelas tugas tertentu yang didefinisikan dengan jelas, kombinasi mesin deterministik, indeks lokal, dan aturan/domain yang eksplisit dapat memberi manfaat praktis dengan biaya komputasi dan penyimpanan yang lebih rendah.
3. Sistem lokal, modular, dan dapat diaudit dapat memberi pengguna lebih banyak kedaulatan atas data serta operasi dibanding layanan yang wajib mengirim data ke server.

Hipotesis-hipotesis tersebut **tidak** menyatakan bahwa LLM konvensional sekadar menghafal, bahwa pemisahan logika dan memori belum pernah diteliti, atau bahwa mesin kecil sudah setara dengan model frontier. Retrieval-augmented generation, basis pengetahuan, sistem aturan, dan model kecil sudah memiliki sejarah riset dan implementasi. Klaim kebaruan Red Bean 3 harus dibatasi pada desain dan hasil terukur yang benar-benar berbeda dari pekerjaan terdahulu.

## Disiplin bukti

- Setiap hasil harus menyertakan versi kode, konfigurasi, perangkat keras, data/benchmark dan prosedur yang dapat diulang.
- Ukur akurasi tugas, kalibrasi/ketidakpastian, tingkat jawaban tanpa dukungan sumber, latensi, RAM, ukuran penyimpanan, energi bila tersedia, dan biaya operasional. Laporkan baseline yang wajar, termasuk pendekatan retrieval dan model kecil bila relevan.
- Pisahkan hasil deterministik (input/seed sama memberi hasil bit-identik) dari mutu penalaran. Determinisme tidak dengan sendirinya berarti jawaban benar.
- Tampilkan kegagalan, batas domain, dan interval variasi; jangan mengubah hasil eksperimen menjadi janji universal.
- Klaim seperti “nol halusinasi”, “konteks tak terbatas”, “setara model frontier”, “5T parameter sintetis”, “100% aman”, atau “lebih efisien” memerlukan definisi dan bukti spesifik. Sampai itu tersedia, tandai sebagai visi atau hipotesis.

## Kedaulatan dan privasi

- Mode lokal sebaiknya tidak melakukan koneksi jaringan secara implisit. Fitur jaringan harus opsional, terlihat, dan dapat dimatikan; uji dengan pemantauan trafik.
- Jangan menyebut Zero Data Retention (ZDR) sebagai jaminan absolut tanpa model ancaman yang jelas dan verifikasi aliran data, log, cache, crash dump, backup, serta layanan pihak ketiga. Mode offline mengurangi permukaan pengiriman data, tetapi tidak menggantikan audit penyimpanan dan kontrol perangkat.
- Pemilik harus dapat memeriksa, mengekspor, mencadangkan, dan menghapus data sesuai kebijakan retensi yang jelas. Sifat append-only perlu dirancang bersama kebutuhan penghapusan dan privasi, bukan dianggap otomatis aman.
- Riset web, eksekusi kode, dan mutasi sistem tidak boleh berjalan bebas tanpa batas. Terapkan izin minimum, sandbox, audit log, kuota, dan persetujuan manusia untuk tindakan yang berdampak.

## Arti “belajar” dalam proyek ini

Pembaruan fakta ke vault bukan hal yang sama dengan pembelajaran parameter atau peningkatan penalaran. Setiap fitur pembelajaran harus menjelaskan apa yang berubah (data, indeks, aturan, atau bobot), bagaimana sumber diverifikasi, bagaimana regresi dideteksi, bagaimana rollback dilakukan, dan bagaimana pengguna menyetujui sumber serta perubahan. Daemon tidak boleh diklaim sebagai AI mandiri sebelum kemampuan tersebut ada dan lolos evaluasi.

## Kriteria keberhasilan awal

Keberhasilan tahap awal bukan mengalahkan semua model AI. Tahap awal berhasil bila satu atau lebih kelas tugas terbatas menunjukkan hasil yang dapat direproduksi, tingkat kesalahan dan batasnya diungkapkan, kebutuhan sumber daya diukur, serta seluruh operasi dan data dapat diperiksa pengguna. Hasil negatif yang jelas juga merupakan hasil riset yang berguna.
