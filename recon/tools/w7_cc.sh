#!/bin/sh
# w7_cc.sh FILE.c : compile with Aztec +x3 in a private dir, print diagnostics and the assembly
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
b=$(basename "$1" .c)
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 -A "$b.c"; cat "$d/$b.asm"; rm -rf "$d"
