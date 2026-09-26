#!/bin/sh
# w14_cc.sh MODULE-SOURCE.c [cflags...] : compile with Aztec in a private dir and print compiler diagnostics (verify.py hides them)
f="$1"; shift
d=$(mktemp -d); cp "$(dirname "$0")/../include/"*.h "$(dirname "$0")/../src/"*.h "$d"/ 2>/dev/null; cp "$f" "$d"/
AZ_WORK=$d "$(dirname "$0")/az" cc +x3 "$@" -A "$(basename "$f")" 2>&1 | grep -v "^Aztec C68K"; rm -rf "$d"
