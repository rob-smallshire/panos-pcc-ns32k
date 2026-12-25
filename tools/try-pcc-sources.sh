#!/bin/sh
# Compile PCC's own sources with PCC for Panos, in parallel, and report sizes and failures.
set -u
cd "$(dirname "$0")/.."
root_dirpath=$(pwd)
pcc_dirpath=${PCC_DIRPATH:-$root_dirpath/../pcc}
gen_dirpath=$root_dirpath/build/two/obj/cc
out_dirpath=$root_dirpath/build/self
bin="$root_dirpath/build/one/ns32k-acorn-panos"
mkdir -p "$out_dirpath"
includes="-I$root_dirpath/lib/panos -I$gen_dirpath/ccom -I$pcc_dirpath/cc/ccom -I$pcc_dirpath/cc/cpp -I$pcc_dirpath/mip \
 -I$pcc_dirpath/arch/ns32k -I$pcc_dirpath/os/panos -I$pcc_dirpath/common -I$root_dirpath/lib/include"
compile() {   # NAME SOURCE [DEFINE ...]
    name=$1 source=$2; shift 2
    if "$bin-cpp" -D__PCC__=1 -D__ns32k__=1 -D__panos__=1 -Dmain=ansi_main -Dos_panos -Dmach_ns32k -DGCC_COMPAT "$@" $includes \
            "$source" "$out_dirpath/$name.i" 2>"$out_dirpath/$name.err" &&
        "$bin-ccom" -xuchar -xtemps -xdeljumps "$out_dirpath/$name.i" "$out_dirpath/$name.s" 2>>"$out_dirpath/$name.err"
    then echo "ok   $name"; else echo "FAIL $name: $(grep -v '^ *$' "$out_dirpath/$name.err" | grep -v warning | head -${LINES_SHOWN:-3})"; fi
}
for f in builtins common compat complex external gcc_compat init inline main optim params pftn scan cgram stabs symtabs trees unicode code local \
        common2 main2 local2 match optim2 order reader regs table cpp cpc token tempfile; do
    define=
    case $f in
        cgram|scan|external) source=$gen_dirpath/ccom/$f.c ;;
        code|local) source=$pcc_dirpath/arch/ns32k/$f.c ;;
        local2|order|table) source=$pcc_dirpath/arch/ns32k/$f.c; define=-DMKEXT_NO ;;
        match|optim2|reader|regs) source=$pcc_dirpath/mip/$f.c ;;
        common) source=$pcc_dirpath/mip/common.c; define=-DPASS1 ;;
        common2) source=$pcc_dirpath/mip/common.c; define=-DPASS2 ;;
        main2) source=$pcc_dirpath/cc/ccom/main.c; define=-DPASS2 ;;
        main) source=$pcc_dirpath/cc/ccom/main.c; define=-DPASS1 ;;
        compat|unicode) source=$pcc_dirpath/common/$f.c ;;
        cpp|cpc|token|tempfile) source=$pcc_dirpath/cc/cpp/$f.c ;;
        *) source=$pcc_dirpath/cc/ccom/$f.c ;;
    esac
    compile $f "$source" $define &
done | sort
wait
