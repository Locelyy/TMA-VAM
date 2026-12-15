#!/bin/sh
# build.sh - kompilasi program stepping stone (Linux / macOS, butuh gcc dan g++)
cd "$(dirname "$0")"
mkdir -p bin
gcc -O2 -w -o bin/ss_driver src/ss_driver.c -lm || echo "GAGAL: ss_driver"
for f in vam bce ssm sam tocm tma; do gcc -O2 -w -o bin/$f src/$f.c -lm || echo "GAGAL: $f"; done
g++ -O2 -w -fpermissive -o bin/lcm src/lcm.cpp || echo "GAGAL: lcm"
gcc -O2 -w -o bin/vampasangan ../src/VAMPasangan.c -lm || echo "GAGAL: vampasangan"
echo "Selesai: $(ls bin | wc -l) program"
