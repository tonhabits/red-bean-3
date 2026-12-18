\# AGENTS.md — RED BEAN 3 AUTONOMOUS WORKFLOW RULES

1\. \*\*Source of Truth:\*\* Seluruh spesifikasi arsitektur merujuk mutlak pada `MASTER\_PROMPT.md` v2.

2\. \*\*Mandatory Delegation Protocol (Otomatis):\*\*

&#x20;  - Setiap memulai Bab baru atau melakukan audit keamanan memori/kriptografi, panggil subagent `architect-planner` terlebih dahulu untuk menyusun rencana file dan kontrak fungsi.

&#x20;  - Delegasikan seluruh penulisan kode C++20, `CMakeLists.txt`, dan \*unit test\* ke subagent `cpp-worker`.

&#x20;  - Wajibkan `cpp-worker` menjalankan `cmake --build` dan `ctest --output-on-failure` dengan flag `-Wall -Wextra -Werror` sebelum menyatakan tugas selesai.

3\. \*\*Zero-Stub Policy:\*\* Dilarang menyisakan fungsi kosong (`// TODO`) atau menebak struktur header.

