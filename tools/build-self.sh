#!/bin/sh
# Build PCC with itself for Panos: pcpp, pcc0 (pass 1) and pcc1 (pass 2), and the assembler panasm in C.
# Links them on emulated machines, and makes a hard disc with Panos and all of them, build/self/panos.dat. There $.PanosLib has the
# programs, the command file pcc-cmd and the library pcc-lib, and $.PanosLib.pcc the headers.
set -eu
cd "$(dirname "$0")/.."
work_dirpath=${SELF_DIRPATH:-build/self}
programs=${PROGRAMS:-pcpp pcc0 pcc1 panasm}

tools/try-pcc-sources.sh >$work_dirpath.txt 2>&1
if grep FAIL $work_dirpath.txt; then exit 1; fi
panasm_dirpath=${PANASM_DIRPATH:-../panasm}
renamed="-Dansi_fopen=pcc_fopen -Dansi_freopen=pcc_freopen -Daccess=pcc_access"
compile() { tools/panos-compile.sh $work_dirpath "$@" >$work_dirpath.txt 2>&1 || { cat $work_dirpath.txt; exit 1; }; }
compile lib/*.c lib/panos/pccmain.c
export MAIN=-Dmain=pcc_main
# The programs neither print nor read floating point numbers, and the floppies are nearly full
small_dirpath=$work_dirpath/small
tools/panos-compile.sh $small_dirpath -DNO_FLOAT lib/cprintf.c lib/cscanf.c >$work_dirpath.txt 2>&1 || { cat $work_dirpath.txt; exit 1; }
compile $renamed "$panasm_dirpath"/core/*.c
unset MAIN
for s_filepath in $work_dirpath/*.s; do echo "${s_filepath%.s}"; done | xargs -P 8 -I{} sh -c \
    'uv run --quiet --locked panasm asm {}.s --format aof -o {}.aof >{}.log 2>&1 || cat {}.log'

library="C_INIT cheap cstdio cprintf cstdlib cstring cstrtod csystem cextra cmath cexp chyper ctrig cgamma cscanf cstrftm ctime longlong longflt"
pcpp="pccmain cpp bltin cpc token tempfile compat"
pcc0="pccmain main builtins cgram code common compat complex external gcc_compat init inline local optim params pftn scan softfloat stabs symtabs trees unicode"
pcc1="pccmain main2 common2 compat external local2 match optim2 order reader regs table"
panasm="pccmain pautil palex papars paexpr paflt paenc patab padir paasm paaof paio pamain"

for program in $programs; do
    eval "modules=\$$program"
    tools/check-links.py $(for module in $modules $library; do echo "$work_dirpath/$module.s"; done)
done
if [ -n "${CHECK_ONLY:-}" ]; then exit; fi

# Link each program on a machine of its own, with the objects on its hard disc
blank_filepath=${PANOS_DISC_FILEPATH:-build/blank/panos.dat}
if [ -z "${PANOS_DISC_FILEPATH:-}" ]; then
    mkdir -p build/blank
    uv run --quiet --locked python tools/panos-disc.py build/blank/panos
fi
link() {   # PROGRAM MODULE ...
    program=$1; shift
    link_dirpath=$PWD/$work_dirpath/link/$program
    rm -rf "$link_dirpath"
    mkdir -p "$link_dirpath/console"
    export BEEBIUM_CONSOLE_DIRPATH="$link_dirpath/console"
    cp "$blank_filepath" "$link_dirpath/disc.dat"
    cp "${blank_filepath%.dat}.dsc" "$link_dirpath/disc.dsc"
    n=0 files=
    for module in "$@"; do      # ADFS allows ten characters
        n=$((n + 1))
        aof_filepath=$work_dirpath/$module.aof
        [ ! -f $small_dirpath/$module.aof ] || aof_filepath=$small_dirpath/$module.aof
        files="$files $aof_filepath link.$(printf 'p%02d%.6s' $n "$module" | tr -d _)-aof"
    done
    tools/adfs-file.sh put "$link_dirpath/disc.dat" $files
    tools/console.sh --name "link$program" launch --preset model-b-plus-32016-copro -- --speed 50 \
        --scsi-hdd "id=disc:image=$link_dirpath/disc.dat" >/dev/null 2>&1
    for line in "*Panos" "set dir adfs::0.\$.link" "link p* c,pas -image $program-rif"; do
        tools/console.sh --name "link$program" run "$line" --prompt "->" --timeout 300 | tr -d '\r'
    done > "$link_dirpath/log.txt" 2>&1
    tools/console.sh --name "link$program" stop >/dev/null
    tools/adfs-file.sh get "$link_dirpath/disc.dat" "link.$program-rif" "$work_dirpath/$program.rif" &&
        ! grep -iE "error|undefined|no definition" "$link_dirpath/log.txt" || {
            echo "$program: not linked"; cat "$link_dirpath/log.txt"; exit 1; }
    rm -f "$link_dirpath"/disc.d*
}
pids=
for program in $programs; do
    eval "modules=\$$program"
    rm -f "$work_dirpath/$program.rif"
    link $program $modules $library & pids="$pids $!"
done
status=0
for pid in $pids; do wait $pid || status=1; done
[ $status = 0 ] || exit 1

# The hard disc with all of it, for the tests
cp "$blank_filepath" $work_dirpath/panos.dat
cp "${blank_filepath%.dat}.dsc" $work_dirpath/panos.dsc
set -- lib/panos/pcc.cmd PanosLib.pcc-cmd
for program in $programs; do set -- "$@" $work_dirpath/$program.rif PanosLib.$program-rif; done
tools/make-panos-h.py --brief > $work_dirpath/panos.h
set -- "$@" $work_dirpath/panos.h PanosLib.pcc.panos-h
for h_filepath in $(cd lib/include && find . -name '*.h' ! -name panos.h); do
    name=${h_filepath#./}
    set -- "$@" "lib/include/$name" "PanosLib.pcc.$(echo "${name%.h}" | tr / .)-h"
done
# A library is its objects, one after another
for module in $library; do cat "$work_dirpath/$module.aof"; done > $work_dirpath/pcc.lib
set -- "$@" $work_dirpath/pcc.lib PanosLib.pcc-lib
tools/adfs-file.sh put $work_dirpath/panos.dat "$@"
ls -l $work_dirpath/*.rif
