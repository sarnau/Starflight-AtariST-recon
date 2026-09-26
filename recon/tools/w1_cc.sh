#!/bin/sh
# w1_cc.sh FILE.c : compile with Aztec (+x3) in a private dir and print compiler diagnostics (verify.py hides them)
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 -A "$(basename "$1")"; echo "asm in $d"
