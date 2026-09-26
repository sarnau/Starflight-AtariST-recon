#!/bin/sh
# w8_t.sh FILE.c : compile in private dir with +x3 and print the asm (no header cruft)
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
b=$(basename "$1" .c)
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 -A "$b.c" >$d/log 2>&1; grep -v "^Aztec" $d/log; grep -v "^\s*\(public\|dseg\|cseg\|end\|ds\|data\|procdef\|func\|xref\|xdef\|even\)" $d/$b.asm | head -${2:-200}
rm -rf $d
