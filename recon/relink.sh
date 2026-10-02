#!/bin/sh
# The full relink: compile and assemble every module, link with the real Aztec `ln`, and compare with the original STARFLT.AGO /
# overlays.   See recon/README.md ("The relink").
#   relink.sh            the release include/sf.h selects (SF_USA; the EOA release by default)
#   relink.sh usa        the USA release: compiled with -DSF_USA=1 into build_usa, linked, and compared with STARFLT.AGO of
#                        games/Star Flight - Electronic Arts (USA).stx
#   relink.sh nowheel    (also `relink.sh usa nowheel`) without the code-wheel question (include/sf.h SF_NO_CODEWHEEL) into
#                        build_nowheel / build_usa_nowheel: NOT the original program, so the comparison reports O1's changes
#   relink.sh fixed      (with usa and / or nowheel) the fixes of the original's bugs (include/sf.h SF_FIXES, docs/bugs.md) into
#                        build[_usa]_fixed[_nowheel]: NOT the original program either
#   relink.sh extra      (with usa, fixed, mono, nowheel) the further fixes, off even in `fixed` (include/sf.h
#                        SF_FIXES_EXTRA, docs/bugs.md) into build[_usa][_fixed]_extra...: NOT the original program either
#   relink.sh mono       (with usa, fixed, nowheel) the version that also runs on the monochrome monitor (include/sf.h
#                        SF_MONO) into build[_usa][_fixed]_mono[_nowheel]: NOT the original program either
set -e
cd "$(dirname "$0")"
T=tools
for a in "$@"; do
  case "$a" in
    usa) export RELINK_USA=1 ;;
    nowheel) export RELINK_NOWHEEL=1 ;;
    fixed) export RELINK_FIXED=1 ;;
    mono) export RELINK_MONO=1 ;;
    extra) export RELINK_EXTRA=1 ;;
    *) echo "relink.sh: unknown argument $a (usa, nowheel, fixed, extra, mono)"; exit 2 ;;
  esac
done
python3 $T/relink.py build
python3 $T/relink.py link
if [ "$(python3 $T/relink.py which)" = eoa ]; then
  B=$(python3 $T/relink.py builddir)
  python3 $T/relink_diff.py > $B/out/diff.txt || true
  tail -1 $B/out/diff.txt
  python3 $T/stubcmp.py | head -1
fi
python3 $T/pack.py
