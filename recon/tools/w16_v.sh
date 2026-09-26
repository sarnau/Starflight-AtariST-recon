#!/bin/sh
# w16_v.sh SRC START END : compile diagnostics + verify against O1 [START,END) (shows differing lines only)
cd "$(dirname "$0")/.."
tools/w1_cc.sh src/$1 2>&1 | grep -i "error\|warn"
python3 tools/w16_try.py "$@" --show | grep -v "^  "
