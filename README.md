# TMA-VAM

Program dan hasil perbandingan metode **TMA-VAM** untuk Initial Basic Feasible Solution (IBFS) pada Transportation Problem
(Riset Operasi, Informatika ITS).

## Isi repositori

| Folder | Isi |
|---|---|
| `IBFS/` | `TMA-VAM.c` (program TMA-VAM), `ibfs.c` (TMA-VAM dan 7 metode lain), dataset69, dataset96, nilai optimal |
| `bandingkan_semua/` | perbandingan TMA-VAM dengan 23 metode lain (kode asli di `src/`, hasil di `hasil/`), lihat `bandingkan_semua/README.txt` |
| `bandingkan_semua/stepping_stone/` | jumlah iterasi stepping stone dari IBFS tiap metode sampai optimal |
| `paper/` | `TMA-VAM_Paper` (.tex dan .pdf, format paper SAM) dan `Lampiran_TMA-VAM` (.tex dan .pdf) |

## Hasil pada Dataset69 (69 soal balanced)

| Metode | Soal optimal | Akurasi | Rata-rata Dv | Iterasi stepping stone* |
|---|---:|---:|---:|---:|
| LCM | 14 | 20,29% | 6,80% | 270 |
| VAM | 36 | 52,17% | 3,57% | 89 |
| TOCM-MT | 42 | 60,87% | 2,11% | 118 |
| BCE | 42 | 60,87% | 2,78% | 86 |
| SSM | 45 | 65,22% | 2,34% | 80 |
| SAM | 48 | 69,57% | 1,80% | 70 |
| VAM Pasangan | 48 | 69,57% | 1,03% | 66 |
| CSVAM | 55 | 79,71% | 0,42% | 60 |
| **TMA-VAM** | **55** | **79,71%** | **1,14%** | **59** |

\* total pada 63 soal yang IBFS-nya layak untuk semua metode (BCE, SSM, dan SAM menghasilkan alokasi yang melanggar
supply atau demand pada beberapa soal). Iterasi yang benar-benar memperbaiki biaya: TMA-VAM 17, CSVAM 20, VAM Pasangan 28, SAM 27.

TMA-VAM dan CSVAM sama-sama optimal di 55 soal. Rata-rata Dv TMA-VAM lebih tinggi daripada CSVAM dan VAM Pasangan karena
kesalahannya besar pada soal-soal besar (G8\_S01 18,29% dan G8\_S03 17,63%).

Dataset lain (hasil lengkap di `bandingkan_semua/hasil/` dan Lampiran 3 pada paper/):

| Dataset | TMA-VAM | CSVAM | VAM Pasangan |
|---|---|---|---|
| Dataset96 (96 soal) | 84 optimal (87,5%), gap 0,55% | 83 (86,5%), gap 0,35% | 74 (77,1%), gap 0,74% |
| Dataset640 (640 soal) | 566 optimal, gap 0,52% | 566, gap 0,14% | 566, gap 0,48% |

## Metode pembanding

LCM, VAM, TOCM-MT, BCE, SSM, SAM (Modif SSM), VAM Pasangan dan CSVAM dipakai di paper. Perbandingan lengkap memuat 23 metode
pembanding (lihat `bandingkan_semua/README.txt`). Kode VAM Pasangan berasal dari repo kelompok 2 (Taqy, Fernanda, Akmal, Athariq,
Rachman, 2026) dan kode CSVAM dari repo kelompok 9 (Tanuwijaya, Alfrianto, Ismono, Dewi, 2026); algoritmanya tidak diubah.

## Menjalankan ulang

```bash
# program TMA-VAM saja
cd IBFS && gcc -O2 -o tmavam TMA-VAM.c -lm && ./tmavam dataset69/G3_N33.txt

# perbandingan semua metode
cd bandingkan_semua
sh build.sh
python3 prep.py dataset69 dataset96 dataset640 kasus      # bila data/ belum disiapkan
python3 run_all.py dataset69 dataset96 kasus dataset640 --rep 3
python3 ringkasan.py dataset69

# iterasi stepping stone
cd stepping_stone && sh build.sh && python3 run_ss.py dataset69
```

Kebutuhan: gcc, g++, Python 3, scipy, Linux atau macOS. Paper dikompilasi dengan pdfLaTeX (satu file, tanpa gambar eksternal).
