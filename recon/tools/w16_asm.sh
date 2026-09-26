#!/bin/sh
# w16_asm.sh FILE.c : compile with Aztec (+x3) in a private dir and print the generated assembly (diagnostics first)
d=$(mktemp -d); R="$(cd "$(dirname "$0")/.." && pwd)"; cp "$R"/include/*.h "$R"/src/*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
b=$(basename "$1" .c)
AZ_WORK=$d "$R/tools/az" cc +x3 -A "$b.c" 2>&1 | grep -v "^Aztec"
cat "$d/$b.asm"
rm -rf "$d"
