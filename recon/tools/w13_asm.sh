#!/bin/sh
# w13_asm.sh FILE.c [flags] : compile FILE.c with Aztec in a private scratch dir and print the assembly (comments stripped)
d=$(mktemp -d); cp "$1" "$d"/; f=$(basename "$1"); shift
cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 "$@" -A "$f" 2>&1 | grep -v "^Aztec"
cat "$d/${f%.c}.asm"; rm -rf "$d"
