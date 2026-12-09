#!/bin/zsh
# Benchmarks every CTRU-Light AVR variant in simavr (ATmega1284P, 20 MHz).
# Usage: zsh bench_all.sh <path-to-CTRU-Light-and-PQC-on-AVR> <path-to-ctru-avr-bench>
REPO="$1"; BENCH="$2"
OUT="$PWD/results"; mkdir -p "$OUT"
for d in "$REPO/crypto_kem/CTRU-Light/avr implementation"/*/; do
  v=$(basename "$d"); src="$d$v"
  [ -d "$src" ] || continue
  w="$OUT/$v"; rm -rf "$w"; cp -R "$src" "$w"; rm -rf "$w/Debug"
  cp "$BENCH/main.c" "$BENCH/Makefile" "$w/"
  echo "===== $v ====="
  if (cd "$w" && make -s >/dev/null 2>"$w/build.log"); then
    (cd "$w" && avr-size ctru.elf | tail -1)
    (cd "$w" && simavr -m atmega1284p -f 20000000 ctru.elf 2>&1 | grep -E "KeyGen|Encaps|Decaps|MATCH|DIFFER" | sed 's/\x1b\[[0-9;]*m//g')
  else
    echo "build failed (see $w/build.log)"; tail -5 "$w/build.log"
  fi
done | tee "$OUT/summary.txt"
