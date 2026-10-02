#!/bin/sh
# Check the reconstruction, both ST releases and the Amiga byte for byte: tools/check.py (check.sh [both|eoa|usa|amiga]).
exec python3 "$(dirname "$0")/tools/check.py" "$@"
