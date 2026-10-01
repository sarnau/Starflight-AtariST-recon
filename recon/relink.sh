#!/bin/sh
# The full relink: rebuild every module, reconcile the symbols with the original, generate what no module provides, link with the
# real Aztec `ln`, and compare with the original STARFLT.AGO / overlays.   See recon/README.md ("The relink").
#   relink.sh            everything
#   relink.sh quick      re-run only the last steps (prep, stage 1 objects, link, diff): use after editing tools/prep.py
#   relink.sh usa        the USA release instead (include/sf.h SF_USA): compiled with -DSF_USA=1 into build_usa, linked, and
#                        compared with STARFLT.AGO of star_flight_electronic_arts_usa.zip.  Also chosen when include/sf.h
#                        itself defines SF_USA 1.  The symbol and data preparation of the EOA relink is not needed (its
#                        tables are empty: every name is canonical in the source, no data is generated).
set -e
cd "$(dirname "$0")"
T=tools
if [ "$1" = usa ]; then
  export RELINK_USA=1
fi
if [ "$(python3 $T/relink.py which)" = usa ]; then
  export RELINK_USA=1
  python3 $T/relink.py build0
  python3 $T/relink.py build1
  python3 $T/relink.py link
  python3 $T/pack.py
  exit $?
fi
B=${RELINK_BUILD:-build}
if [ "$1" != quick ]; then
  python3 $T/relink.py build0
  rm -rf $B/obd $B/mk
  python3 $T/symmap.py obd
  python3 $T/symmap.py extract
  rm -f $B/dummy.o $B/dummy.asm
  python3 $T/relink.py dummies
fi
python3 $T/prep.py | tail -4
python3 $T/relink.py build1
python3 $T/relink.py link
python3 $T/relink_diff.py > $B/out/diff.txt || true
tail -1 $B/out/diff.txt
python3 $T/stubcmp.py | head -1
python3 $T/pack.py
