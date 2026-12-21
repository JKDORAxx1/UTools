#!/bin/bash
# Compara el motor en C con el motor original en JavaScript. Necesita node y gcc.
# El JS de referencia (motor original del BOTW Save Editor) esta en tools/botw.
set -e
cd "$(dirname "$0")/.."
D=${1:-/tmp/botw_test}
node tests/botw_engine_ref.js "$D"
gcc -O1 -Wall -o "$D/botw_test" tests/botw_engine_test.c
"$D/botw_test" "$D"
ok=1
for t in items0 items1; do diff -q "$D/$t.tsv" "$D/c_$t.tsv" >/dev/null || { echo "FALLO: $t.tsv"; ok=0; }; done
diff -q "$D/describe.tsv" "$D/c_describe.tsv" >/dev/null || { echo "FALLO: describe.tsv"; diff "$D/describe.tsv" "$D/c_describe.tsv" | head; ok=0; }
diff -q "$D/ops_result.txt" "$D/c_ops_result.txt" >/dev/null || { echo "FALLO: ops_result.txt"; diff "$D/ops_result.txt" "$D/c_ops_result.txt"; ok=0; }
cmp -s "$D/out.sav" "$D/c_out.sav" || { echo "FALLO: el archivo guardado difiere"; ok=0; }
[ $ok = 1 ] && echo "OK: el motor en C coincide con el original (items, describe de $(wc -l < $D/describe.tsv) ids, operaciones y bytes del archivo)."
