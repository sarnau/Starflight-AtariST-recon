#!/bin/sh
# w15_inst.sh MODULE START END [FLAGS] : move src/wip/MODULE.c to src/, add manifest row, verify with w15_verify.py
cd "$(dirname "$0")/.." || exit 1
m=$1
fl=${4:-+x3}
[ -f src/wip/$m.c ] && mv src/wip/$m.c src/$m.c
[ -f modules.d/w15.csv ] || echo "module,src,unit,start,end,cflags" > modules.d/w15.csv
grep -q "^$m," modules.d/w15.csv || echo "$m,$m.c,O1,$2,$3,$fl" >> modules.d/w15.csv
python3 tools/w15_verify.py src/$m.c O1 $2 $3 --flags "$fl"
