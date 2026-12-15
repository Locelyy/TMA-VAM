#!/usr/bin/env python3
"""csvam_run.py - menjalankan CSVAM (csvam.py, tidak diubah) pada satu file soal yang sudah seimbang.
Pemakaian: python3 csvam_run.py input.txt [alloc.out]
Mencetak "Z = <biaya>" dan, bila diminta, menulis matriks alokasi ke alloc.out."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from csvam import csvam, parse_problem
c, s, d, _ = parse_problem(open(sys.argv[1]).read())
X, _ = csvam([r[:] for r in c], list(s), list(d))
X = [[int(round(v)) for v in row] for row in X]
z = sum(c[i][j] * X[i][j] for i in range(len(c)) for j in range(len(c[0])))
if len(sys.argv) > 2:
    with open(sys.argv[2], 'w') as f:
        f.write(f"{len(X)} {len(X[0])}\n" + "\n".join(" ".join(map(str, r)) for r in X) + "\n")
print(f"Z = {int(round(z))}")
