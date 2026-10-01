#!/bin/sh
# Check the reconstruction, both releases byte for byte: tools/check.py (check.sh [eoa|usa]).
exec python3 "$(dirname "$0")/tools/check.py" "$@"
