#!/bin/bash
# One-time setup of the reconstruction toolchain (runs Aztec C 3.6a on this machine under vamos).
#   recon/setup.sh
# Needs: python3, a C compiler (Xcode command line tools) for the 68000 core.  Nothing is installed outside recon/.
set -e
cd "$(dirname "$0")"
[ -d .venv ] || python3 -m venv .venv
.venv/bin/pip install --quiet --upgrade pip
# amitools 0.8.1 needs exactly machine68k 0.3.0 (0.4.x removed an API vamos uses)
.venv/bin/pip install --quiet amitools "machine68k==0.3.0" capstone
python3 tools/setup_aztec.py
python3 tools/setup_lattice.py          # Lattice C 3.03 (and 4.00's asm) for the Amiga's c/loop.ago (loop/build.py)
# library sources (Aztec .arc archives) for reference
mkdir -p aztec36/libsrc
for a in aztec36/srcarc/*.arc; do
  n=$(basename "$a" .arc); mkdir -p "aztec36/libsrc/$n"; cp "$a" "aztec36/libsrc/$n/"
  (AZ_WORK="$PWD/aztec36/libsrc/$n" tools/az arcv "$n.arc" >/dev/null 2>&1); rm -f "aztec36/libsrc/$n/$n.arc"
done
# smoke test: compile, assemble, link a tiny program
mkdir -p work; printf 'main() { return 42; }\n' > work/smoke.c
tools/az cc smoke.c >/dev/null && tools/az ln -o smoke smoke.o az:lib/c.lib >/dev/null && echo "toolchain OK (Aztec C 3.6a)"
