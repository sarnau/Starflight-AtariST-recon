#!/bin/sh
# w12_try.sh FILE.c : compile with Aztec +x3 in a private dir and print the assembly (no verifier)
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$1" "$d"/
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 -A "$(basename "$1")" >/dev/null 2>&1; cat "$d/$(basename "${1%.c}").asm"; rm -rf "$d"
