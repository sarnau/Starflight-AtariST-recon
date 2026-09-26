#!/bin/sh
# w17_chk.sh: compile all w17 sources and print compiler diagnostics (verify.py hides them)
cd "$(dirname "$0")/.."
for m in $(cut -d, -f2 modules.d/w17.csv | tail -n +2); do
  out=$(tools/w1_cc.sh src/$m 2>&1 | grep -v "^Aztec C68K" | grep -v "^asm in")
  [ -n "$out" ] && { echo "== $m"; echo "$out"; }
done
