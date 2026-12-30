#!/bin/sh
# Test PCC's objects on an emulated 32016 with Panos 1.40, where Acorn's linker joins them
# to Acorn's C library and to code from Acorn's own compiler.
#
#   BUILD=two tests/run-panos.sh    uses the two-pass compiler
#
# The programs are in groups, each with a machine of its own, at the same time.
set -eu
cd "$(dirname "$0")/.."
work_dirpath=build/panos

# Code by cc 1.6 changes any register
export KEEP=0
MAIN= tools/panos-compile.sh $work_dirpath tests/panos/floats.c tests/panos/abi-main.c lib/longlong.c
MAIN= tools/panos-compile.sh $work_dirpath -DPCCHALF tests/panos/abi-half.c
unset KEEP

tools/panos-compile.sh $work_dirpath/lib tests/panos/files.c tests/panos/dirs.c tests/panos/memory.c tests/panos/panosapi.c tests/panos/ansi.c tests/panos/maths.c tests/panos/names.c tests/panos/blocks.c tests/panos/strings.c tests/panos/formats.c tests/panos/scans.c lib/*.c > $work_dirpath/lib.txt 2>&1 || { cat $work_dirpath/lib.txt; exit 1; }

# The programs that use infinities and NaNs, with the same library
cp tests/panos/maths.c $work_dirpath/mathsi.c
IEEE=1 tools/panos-compile.sh $work_dirpath/lib tests/panos/ieee.c $work_dirpath/mathsi.c

# Registers kept during calls: a program that relies on that, and one that doesn't, with the same library
cp tests/panos/keep.c $work_dirpath/keepoff.c
tools/panos-compile.sh $work_dirpath/lib tests/panos/keep.c
KEEP=0 tools/panos-compile.sh $work_dirpath/lib $work_dirpath/keepoff.c

library=$(sed -n 's/^library="\(.*\)"/\1/p' tools/build-self.sh)
for module in $library; do cat "$work_dirpath/lib/$module.aof"; done > $work_dirpath/pcc.lib

blank_filepath=build/blank/panos.dat
mkdir -p build/blank
[ -f $blank_filepath ] || uv run --quiet --locked python tools/panos-disc.py build/blank/panos

console() { tools/console.sh --name "panos-$group" "$@"; }
panos() { console run "$1" --prompt "->" --timeout "${2:-60}" | tr -d '\r'; }

# Code by PCC and by Acorn's compiler in one program, which needs none of PCC's library
prepare_abi() {
    console put $work_dirpath/floats.aof --as floats-aof
    console put $work_dirpath/longlong.aof --as llong-aof
    console put $work_dirpath/abi-main.aof --as abimain-aof
    console put $work_dirpath/abi-half.aof --as abipcc-aof
    console put tests/panos/abi-half.c --as abicc-c
    console put tests/panos/abi.h --as abi-h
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
}

run_group() {   # GROUP PROGRAM ...
    group=$1; shift
    group_dirpath=$PWD/$work_dirpath/$group
    rm -rf "$group_dirpath"
    mkdir -p "$group_dirpath/console"
    export BEEBIUM_CONSOLE_DIRPATH="$group_dirpath/console"
    build_filepath=$group_dirpath/build.txt
    trap 'console stop >/dev/null 2>&1 || true; rm -f "$group_dirpath"/disc.d*' EXIT
    cp $blank_filepath "$group_dirpath/disc.dat"
    cp ${blank_filepath%.dat}.dsc "$group_dirpath/disc.dsc"
    console launch --preset model-b-plus-32016-copro -- --speed 50 --scsi-hdd "id=disc:image=$group_dirpath/disc.dat" >/dev/null 2>&1
    console run "*Panos" --prompt "->" --timeout 120 >/dev/null
    if [ $group = abi ]; then
        prepare_abi > "$build_filepath"
    else
        console put $work_dirpath/pcc.lib --as pcc-lib >/dev/null
        panos "set dir dfs::0" > "$build_filepath"
    fi
    group_status=0
    for program in "$@"; do
        # These are linked one at a time, as the floppy hasn't room for all of them
        source=$program libraries=c,pas
        case $program in api) source=panosapi libraries=panos,c,pas ;; esac
        if [ $group != abi ]; then
            console put $work_dirpath/lib/$source.aof --as $program-aof >/dev/null
            panos "link $program dfs::0.pcc,$libraries" 300 >> "$build_filepath"
        fi
        panos "$program abc" 300 | grep -v "^heap [0-9]" | sed -e "/^$program abc\$/d" -e '/^-> *$/d' > "$work_dirpath/$program.out"
        if diff "tests/panos/${program%off}.expected" "$work_dirpath/$program.out"; then
            echo "$program: ok"
        else
            echo "$program: FAILED (see $build_filepath)"; group_status=1
        fi
        console rm $program-aof $program-rif >/dev/null 2>&1 || true
    done
    exit $group_status
}
pids=
(run_group abi floats abimain) & pids="$pids $!"
(run_group library files memory ansi names api) & pids="$pids $!"
(run_group maths maths keep keepoff) & pids="$pids $!"
(run_group ieee mathsi ieee dirs blocks) & pids="$pids $!"
(run_group text strings formats scans) & pids="$pids $!"
status=0
for pid in $pids; do wait $pid || status=1; done
exit $status
