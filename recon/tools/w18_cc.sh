#!/bin/sh
# w18_cc.sh FILE.c [flags] : compile FILE.c with +x3 in a private dir and print the assembly (no header noise)
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
f=$(basename "$1" .c); shift
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 "$@" -A $f.c 2>&1 | grep -v "^Aztec"; grep -v "^;" $d/$f.asm; rm -rf $d
