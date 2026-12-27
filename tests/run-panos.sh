#!/bin/sh
# Test PCC's objects on an emulated 32016 with Panos 1.40, where Acorn's linker joins them
# to Acorn's C library and to code from Acorn's own compiler.
#
#   tests/run-panos.sh              launches a machine if none is running, and leaves it running
#   BUILD=two tests/run-panos.sh    uses the two-pass compiler
set -eu
cd "$(dirname "$0")/.."
work_dirpath=build/panos
console() { tools/console.sh "$@"; }
panos() { console run "$1" --prompt "->" --timeout "${2:-60}" | tr -d '\r'; }

MAIN= tools/panos-compile.sh $work_dirpath tests/panos/floats.c tests/panos/abi-main.c lib/longlong.c
MAIN= tools/panos-compile.sh $work_dirpath -DPCCHALF tests/panos/abi-half.c

tools/panos-compile.sh $work_dirpath/lib tests/panos/files.c tests/panos/panosapi.c tests/panos/ansi.c tests/panos/maths.c tests/panos/names.c lib/*.c > $work_dirpath/lib.txt 2>&1 || { cat $work_dirpath/lib.txt; exit 1; }

# The programs that use infinities and NaNs, with the same library
cp tests/panos/maths.c $work_dirpath/mathsi.c
IEEE=1 tools/panos-compile.sh $work_dirpath/lib tests/panos/ieee.c $work_dirpath/mathsi.c

console read >/dev/null 2>&1 || {
    console launch --preset model-b-plus-32016-copro -- --speed 50 >/dev/null
    console run "*Panos" --prompt "->" --timeout 120 >/dev/null
}
console put $work_dirpath/floats.aof --as floats-aof
console put $work_dirpath/longlong.aof --as llong-aof
console put $work_dirpath/abi-main.aof --as abimain-aof
console put $work_dirpath/abi-half.aof --as abipcc-aof
console put tests/panos/abi-half.c --as abicc-c
console put tests/panos/abi.h --as abi-h
library=$(sed -n 's/^library="\(.*\)"/\1/p' tools/build-self.sh)
for module in $library; do cat "$work_dirpath/lib/$module.aof"; done > $work_dirpath/pcc.lib
console put $work_dirpath/pcc.lib --as pcc-lib
{
    # Acorn's compiler needs a hard disc for its temporary file
    panos "create -dir adfs::0.\$.pcctest"
    panos "set dir adfs::0.\$.pcctest"
    panos "copy dfs::0.abicc-c -to abicc-c -force"
    panos "copy dfs::0.abi-h -to abi-h -force"
    panos "cc abicc" 300
    panos "copy abicc-aof -to dfs::0.abicc-aof -force"
    panos "set dir dfs::0"
    panos "link floats,llong c,pas"
    panos "link abimain,abipcc,abicc c,pas"
} > $work_dirpath/build.txt
status=0
for program in floats abimain files ansi maths mathsi ieee names api; do
    # These are linked one at a time, as the floppy hasn't room for all of them
    source=$program libraries=c,pas
    case $program in api) source=panosapi libraries=panos,c,pas ;; esac
    case $program in files|ansi|maths|mathsi|ieee|names|api)
        console put $work_dirpath/lib/$source.aof --as $program-aof
        panos "link $program dfs::0.pcc,$libraries" 300 >> $work_dirpath/build.txt ;;
    esac
    panos "$program abc" 300 | grep -v "^heap [0-9]" | sed -e "/^$program abc\$/d" -e '/^-> *$/d' > "$work_dirpath/$program.out"
    if diff "tests/panos/$program.expected" "$work_dirpath/$program.out"; then
        echo "$program: ok"
    else
        echo "$program: FAILED (see $work_dirpath/build.txt)"; status=1
    fi
    console rm $program-aof $program-rif >/dev/null 2>&1 || true
done
exit $status
