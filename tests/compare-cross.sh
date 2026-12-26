#!/bin/sh
# Compare the objects that tests/run-cross.sh made, on whatever computer, with those of the cross-compiler that the other tests
# run on Panos: tests/compare-cross.sh DIRPATH ...
# Run tools/build-pcc.sh first.
set -eu
cd "$(dirname "$0")/.."
expected_dirpath=build/crosstest-expected
rm -rf "$expected_dirpath"
tools/panos-compile.sh "$expected_dirpath" -Itests/pandora tests/pandora/*.c 2>/dev/null
tools/panos-compile.sh "$expected_dirpath" -Dansi_fopen=pcc_fopen -Dansi_freopen=pcc_freopen "${PANASM_DIRPATH:-../panasm}"/core/*.c 2>/dev/null
library=$(sed -n 's/^library="\(.*\)"/\1/p' tools/build-self.sh)
tools/panos-compile.sh "$expected_dirpath/lib" $(for name in $library; do echo "lib/$name.c"; done) 2>/dev/null
for name in $library; do cat "$expected_dirpath/lib/$name.aof"; done > "$expected_dirpath/pcc.lib"
status=0
for dirpath in "$@"; do
    count=0 wrong=0
    for filepath in $(cd "$expected_dirpath" && ls -d *.aof pcc.lib); do
        count=$((count + 1))
        cmp "$expected_dirpath/$filepath" "$dirpath/$filepath" || wrong=$((wrong + 1))
    done
    echo "$dirpath: $count files, $wrong wrong"
    [ $wrong = 0 ] || status=1
done
exit $status
