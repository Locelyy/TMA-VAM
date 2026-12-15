#!/usr/bin/env python3
"""run_ss.py - menghitung jumlah iterasi stepping stone (MODI) dari IBFS tiap metode sampai solusi optimal.

Pemakaian:  sh build.sh && python3 run_ss.py [dataset69]
Hasil    :  ../hasil/stepping_stone_<dataset>.json  dan  ../hasil/stepping_stone_<dataset>.csv

Cara kerja: tiap metode dijalankan pada data/<dataset>_bal/<soal>.txt, matriks alokasinya (alloc.out) diberikan
ke bin/ss_driver (rutin stepping stone VAM-SteppingStone-fixed.c / SSM-SteppingStone-fixed.c), yang mencetak
  OK <total iterasi> <iterasi memperbaiki biaya> <iterasi degenerate> <biaya IBFS> <biaya optimal> <preprocess>
atau INFEASIBLE <biaya> bila alokasi melanggar supply/demand (iterasi tidak dihitung).
Total pada tabel paper dihitung hanya dari soal yang layak untuk semua metode."""
import os, sys, json, csv, shutil, subprocess, tempfile
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__)); B = os.path.dirname(HERE)
BIN = os.path.join(HERE, 'bin'); SS = os.path.join(BIN, 'ss_driver')
CSVAM = os.path.join(B, 'src', 'csvam', 'csvam_run.py')
# (nama, program, argumen, kolom di hasil/<dataset>_Z.csv)
METHODS = [('LCM', 'lcm', [], 'LCM'), ('VAM', 'vam', [], 'VAM'), ('TOCM-MT', 'tocm', [], 'TOCM-MT'), ('BCE', 'bce', [], 'BCE'),
           ('SSM', 'ssm', [], 'SSM'), ('SAM', 'sam', [], 'SAM (Modif SSM)'),
           ('CSVAM', None, None, 'CSVAM'),
           ('VAM Pasangan', 'vampasangan', ['--one', 'input.txt'], 'VAM Pasangan'),
           ('TMA-VAM', 'tma', ['input.txt', '-q'], 'TMA-VAM')]


def one(a):
    ds, name = a
    pf = os.path.join(B, 'data', ds + '_bal', name + '.txt'); r = {'name': name}
    for lab, exe, args, col in METHODS:
        d = tempfile.mkdtemp(); shutil.copy(pf, os.path.join(d, 'input.txt'))
        try:
            if lab == 'CSVAM': cmd = ['python3', CSVAM, 'input.txt', 'alloc.out']
            else: cmd = [os.path.join(BIN, exe)] + args
            subprocess.run(cmd, cwd=d, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=30)
        except subprocess.TimeoutExpired:
            r[lab] = {'status': 'TIMEOUT'}; shutil.rmtree(d); continue
        ap = os.path.join(d, 'alloc.out')
        if not os.path.exists(ap): r[lab] = {'status': 'NOALLOC'}; shutil.rmtree(d); continue
        o = subprocess.run([SS, pf, ap], capture_output=True, text=True, timeout=120).stdout.split()
        if o and o[0] == 'OK':
            r[lab] = {'status': 'OK', 'piv': int(o[1]), 'imp': int(o[2]), 'deg': int(o[3]), 'ibfs': int(o[4]), 'opt_ss': int(o[5])}
        else:
            r[lab] = {'status': o[0] if o else 'ERR', 'ibfs': int(o[1]) if len(o) > 1 else None}
        shutil.rmtree(d)
    return r


def main():
    ds = sys.argv[1] if len(sys.argv) > 1 else 'dataset69'
    info = json.load(open(os.path.join(B, 'data', 'info.json')))[ds]
    names = sorted(info)
    with Pool(2) as p: rows = p.map(one, [(ds, n) for n in names], chunksize=2)
    for r in rows: r['opt'] = info[r['name']]['opt_lp']
    out = os.path.join(B, 'hasil'); os.makedirs(out, exist_ok=True)
    json.dump(rows, open(os.path.join(out, f'stepping_stone_{ds}.json'), 'w'), indent=1)
    M = [m[0] for m in METHODS]
    with open(os.path.join(out, f'stepping_stone_{ds}.csv'), 'w', newline='') as f:
        w = csv.writer(f); w.writerow(['Soal', 'Optimal'] + [f'{m} {k}' for m in M for k in ('total', 'memperbaiki', 'degenerate')])
        for r in rows:
            line = [r['name'], r['opt']]
            for m in M:
                x = r[m]; line += [x['piv'], x['imp'], x['deg']] if x['status'] == 'OK' else ['tidak layak'] * 3
            w.writerow(line)
    com = [r for r in rows if all(r[m]['status'] == 'OK' for m in M)]
    print(f'{ds}: {len(rows)} soal, {len(com)} soal layak untuk semua metode')
    print(f'{"Metode":14s} {"total":>6} {"memperbaiki":>12} {"degenerate":>11} {"soal tanpa iterasi memperbaiki":>32}')
    for m in M:
        print(f'{m:14s} {sum(r[m]["piv"] for r in com):6d} {sum(r[m]["imp"] for r in com):12d} {sum(r[m]["deg"] for r in com):11d} {sum(r[m]["imp"] == 0 for r in com):32d}')
    bad = [(r['name'], m) for r in rows for m in M if r[m]['status'] != 'OK']
    if bad: print('Tidak layak (supply/demand dilanggar):', ', '.join(f'{m} pada {n}' for n, m in bad))


if __name__ == '__main__': main()
