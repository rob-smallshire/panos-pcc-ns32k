#!/bin/sh
# Compile PCC's own sources with PCC for Panos, in parallel, and report failures.
# EXTRA_DEFINES may be -DPCC_DEBUG; SELF_DIRPATH is where the results go (build/self).
set -u
cd "$(dirname "$0")/.."
root_dirpath=$(pwd)
pcc_dirpath=${PCC_DIRPATH:-$root_dirpath/../pcc}
gen_dirpath=$root_dirpath/build/two/obj/cc
out_dirpath=$root_dirpath/${SELF_DIRPATH:-build/self}
bin="$root_dirpath/build/one/ns32k-acorn-panos"
mkdir -p "$out_dirpath"
# the tables for a compiler that runs on a 32-bit machine
own_dirpath=$out_dirpath/gen
mkdir -p "$own_dirpath"
(cd "$own_dirpath" && "$gen_dirpath/ccom/mkext" -32) || exit 1
includes="-I$root_dirpath/lib/panos -I$own_dirpath -I$gen_dirpath/ccom -I$pcc_dirpath/cc/ccom -I$pcc_dirpath/cc/cpp -I$pcc_dirpath/mip \
 -I$pcc_dirpath/arch/ns32k -I$pcc_dirpath/os/panos -I$pcc_dirpath/common -I$root_dirpath/lib/include"
compile() {   # NAME SOURCE [DEFINE ...]
    name=$1 source=$2; shift 2
    if "$bin-cpp" -D__PCC__=1 -D__ns32k__=1 -D__panos__=1 -Dmain=pcc_main -Dansi_fopen=pcc_fopen -Dansi_freopen=pcc_freopen -Daccess=pcc_access -Dos_panos -Dmach_ns32k -DGCC_COMPAT ${EXTRA_DEFINES:-} "$@" $includes \
            "$source" "$out_dirpath/$name.i" 2>"$out_dirpath/$name.err" &&
        "$bin-ccom" -xuchar -xtemps -xdeljumps -xinline "$out_dirpath/$name.i" "$out_dirpath/$name.s" 2>>"$out_dirpath/$name.err"
    then echo "ok   $name"; else echo "FAIL $name: $(grep -v '^ *$' "$out_dirpath/$name.err" | grep -v warning | head -${LINES_SHOWN:-3})"; fi
}
for f in builtins common compat complex external gcc_compat init inline main optim params pftn scan cgram softfloat stabs \
        symtabs trees unicode code local common2 main2 local2 match optim2 order reader regs table bltin cpp cpc token tempfile; do
    case $f in
        *2|match|order|reader|regs|table) define="-DTWOPASS -DPASS2" ;;
        cpp|bltin|cpc|token|tempfile) define= ;;
        *) define="-DTWOPASS -DPASS1" ;;
    esac
    case $f in
        external) source=$own_dirpath/$f.c ;;
        cgram|scan) source=$gen_dirpath/ccom/$f.c ;;
        bltin) source=$gen_dirpath/cpp/$f.c ;;
        code|local|local2|order|table) source=$pcc_dirpath/arch/ns32k/$f.c ;;
        match|optim2|reader|regs|common) source=$pcc_dirpath/mip/$f.c ;;
        common2) source=$pcc_dirpath/mip/common.c ;;
        main2) source=$pcc_dirpath/cc/ccom/main.c ;;
        compat|unicode|softfloat) source=$pcc_dirpath/common/$f.c ;;
        cpp|cpc|token|tempfile) source=$pcc_dirpath/cc/cpp/$f.c ;;
        *) source=$pcc_dirpath/cc/ccom/$f.c ;;
    esac
    compile $f "$source" $define &
done | sort
wait
