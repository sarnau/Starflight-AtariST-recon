#!/bin/sh
# The full relink: rebuild every module, reconcile the symbols with the original, generate what no module provides, link with the
# real Aztec `ln`, and compare with the original STARFLT.AGO / overlays.   See recon/README.md ("The relink").
#   relink.sh            everything
#   relink.sh quick      re-run only the last steps (prep, stage 1 objects, link, diff): use after editing tools/prep.py
set -e
cd "$(dirname "$0")"
T=tools
if [ "$1" != quick ]; then
  python3 $T/relink.py build0
  rm -rf build/obd build/mk
  python3 $T/symmap.py obd
  python3 $T/symmap.py extract
  rm -f build/dummy.o build/dummy.asm
  python3 $T/relink.py dummies
fi
python3 $T/prep.py | tail -4
python3 $T/relink.py build1
python3 $T/relink.py link
python3 $T/relink_diff.py > build/out/diff.txt || true
tail -1 build/out/diff.txt
python3 $T/stubcmp.py | head -1
python3 $T/pack.py
