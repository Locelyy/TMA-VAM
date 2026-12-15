BANDINGKAN SEMUA METODE - TMA-VAM vs 23 metode IBFS lain

Kebutuhan: gcc, g++, Python 3, scipy (untuk nilai optimal), Linux atau macOS.

  ./build.sh                                   salin src/ ke patched/ lalu kompilasi 20 program ke bin/
  python3 prep.py dataset69 dataset96 dataset640 kasus
                                               siapkan data/<dataset>/ dan data/<dataset>_bal/, hitung optimal (LP)
  python3 run_all.py dataset69 --rep 3         jalankan 24 metode (TMA-VAM dan 23 pembanding), simpan hasil/<dataset>_Z.csv dan _runtime_ms.csv
  python3 ringkasan.py dataset69               akurasi, gap, solusi tidak layak, menang/seri/kalah, runtime
  python3 satu_soal.py data/dataset69/G3_N33.txt

src/        kode asli dari folder Program IBFS (tidak diubah), HRFVAM.c, dan ibfs.c
patch_sources.py  daftar SEMUA perubahan pada kode asli. Hanya:
            - nama file input diganti input.txt
            - SSM.c, SSM-original.c: total_alloc diinisialisasi (total tercetak acak)
            - SSM-original, SAM, LCM, NWCM, JHM: berhenti setelah satu soal (loop while(!feof)
              membaca ulang file dan memproses data sampah)
            - CSM, RBSM: "Soal Salah" diganti mencetak total bila alokasi FLC awal sudah layak
            - LCM, NWCM, RCWMCAM: header khusus Windows dihapus, limits.h ditambah
data/       <dataset>_raw = file asli; info.json = ukuran, status seimbang, nilai optimal
hasil/      hasil lengkap (CSV per soal, ringkasan JSON)

Kode pembanding menerima soal yang sudah seimbang (dummy biaya 0). TMA-VAM, THP, TOCM-SC
menerima soal asli lewat ibfs.c. Z di bawah nilai optimal ditandai "tidak layak".

  python3 uji_kompleksitas.py                  percobaan kompleksitas waktu (soal acak 10x10 sampai 100x100)


------------------------------------------------------------------------------------------
METODE PEMBANDING TAMBAHAN: CSVAM dan VAM Pasangan
------------------------------------------------------------------------------------------
Kolom CSVAM dan VAM Pasangan di hasil/*_Z.csv dan *_runtime_ms.csv:
  CSVAM         src/csvam/csvam.py       kode asli repo csvam (tidak diubah); src/csvam/csvam_run.py hanya pembungkus
  VAM Pasangan  src/VAMPasangan.c        perbandingan.c dari repo kelompok2_risop_VAM_pasangan, ditambah mode "--one"
                                         dan penulisan alloc.out (logika metode tidak diubah)
run_all.py melanjutkan dari cache: hasil metode yang sudah ada dipakai ulang, hanya metode yang belum ada
yang dijalankan.
  sh build.sh && python3 run_all.py dataset69 dataset96 kasus dataset640 --rep 3
Hasil 22 metode lama tidak berubah setelah penambahan ini. Waktu CSVAM (kolom CSVAM di *_runtime_ms.csv)
termasuk waktu menyalakan interpreter Python sehingga tidak sebanding dengan program C.

------------------------------------------------------------------------------------------
STEPPING STONE (jumlah iterasi dari IBFS sampai optimal)
------------------------------------------------------------------------------------------
stepping_stone/ menghitung iterasi stepping stone (MODI) dari IBFS 9 metode (LCM, VAM, TOCM-MT, BCE, SSM, SAM,
CSVAM, VAM Pasangan, TMA-VAM) pada dataset69.
  cd stepping_stone && sh build.sh && python3 run_ss.py dataset69
Hasil: hasil/stepping_stone_dataset69.csv dan .json (total, memperbaiki biaya, degenerate per soal dan metode).
Rutin yang dipakai sama untuk semua metode (dari VAM-SteppingStone-fixed.c dan SSM-SteppingStone-fixed.c).
Alokasi yang melanggar supply/demand ditandai "tidak layak" dan tidak dihitung: BCE pada G2_P12, G6_S04, G8_S01,
G8_S02; SSM pada G8_S06; SAM pada G8_S05, G8_S06. Total di paper dihitung dari 63 soal yang layak untuk semua metode.

------------------------------------------------------------------------------------------
HASIL TAMBAHAN
------------------------------------------------------------------------------------------
hasil/TMA-VAM_vs_metode_baru.csv     TMA-VAM vs VAM Pasangan dan CSVAM pada dataset69, dataset96, dataset640
hasil/ringkasan_*.json, all.json     ringkasan akurasi, gap, menang/seri/kalah (dibuat ulang dengan ringkasan.py)
../paper/                            paper dan lampiran
