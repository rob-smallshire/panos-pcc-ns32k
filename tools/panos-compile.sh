#!/bin/sh
# Compile C files with PCC and assemble them to Acorn objects:
#   tools/panos-compile.sh OUTPUT_DIRPATH [-DNAME ...] FILE.c ...
# BUILD chooses the compiler: one (default) or two passes. IEEE=1 is the option --ieee of panos-pcc.
set -eu
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
out_dirpath=$1; shift
pcc="$project_dirpath/build/${BUILD:-one}/ns32k-acorn-panos"
: "${PANASM:=uv run --quiet --locked --project $project_dirpath panasm}"      # a command, which may have arguments
main=${MAIN--Dmain=ansi_main}      # see lib/include/stdio.h; MAIN= for a program that uses only Acorn's library
flags="-xuchar -xtemps -xdeljumps -xinline${IEEE:+ -xieee}"
defines=${IEEE:+-D__PCC_ieee__=1}
mkdir -p "$out_dirpath"
for argument in "$@"; do
    case $argument in -*) defines="$defines $argument"; continue ;; esac
    stem="$out_dirpath/$(basename "$argument" .c)"
    "$pcc-cpp" -D__PCC__=1 -D__ns32k__=1 -D__panos__=1 $main -I "$project_dirpath/lib/include" $defines "$argument" "$stem.i"
    if [ "${BUILD:-one}" = two ]; then
        "$pcc-cc0" $flags "$stem.i" "$stem.mid"
        "$pcc-cc1" $flags "$stem.mid" "$stem.s"
    else
        "$pcc-ccom" $flags "$stem.i" "$stem.s"
    fi
    $PANASM asm "$stem.s" --format aof -o "$stem.aof"
done
