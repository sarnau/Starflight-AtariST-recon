#!/bin/sh
# The full relink: compile and assemble every module, link with the real Aztec `ln`, and compare with the original STARFLT.AGO /
# overlays.   See recon/README.md ("The relink").
#   relink.sh            the release include/sf.h selects (SF_USA; the EOA release by default)
#   relink.sh usa        the USA release: compiled with -DSF_USA=1 into build_usa, linked, and compared with STARFLT.AGO of
#                        games/Star Flight - Electronic Arts (USA).stx
set -e
cd "$(dirname "$0")"
T=tools
if [ "$1" = usa ]; then
  export RELINK_USA=1
fi
python3 $T/relink.py build
python3 $T/relink.py link
if [ "$(python3 $T/relink.py which)" = eoa ]; then
  B=${RELINK_BUILD:-build}
  python3 $T/relink_diff.py > $B/out/diff.txt || true
  tail -1 $B/out/diff.txt
  python3 $T/stubcmp.py | head -1
fi
python3 $T/pack.py
