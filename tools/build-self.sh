#!/bin/sh
# Build PCC with itself for Panos: cpp, cc0 (pass 1) and cc1 (pass 2), as Panos programs in build/self.
# Links them on an emulated machine, which is left running.
set -eu
cd "$(dirname "$0")/.."
work_dirpath=build/self
console() { tools/console.sh "$@"; }
panos() { console run "$1" --prompt "->" --timeout "${2:-60}" | tr -d '\r'; }

tools/try-pcc-sources.sh >$work_dirpath.txt 2>&1
if grep FAIL $work_dirpath.txt; then exit 1; fi
tools/panos-compile.sh $work_dirpath lib/*.c >$work_dirpath.txt 2>&1 || { cat $work_dirpath.txt; exit 1; }
for s_filepath in $work_dirpath/*.s; do echo "${s_filepath%.s}"; done | xargs -P 8 -I{} sh -c \
    'uvx --default-index https://pypi.org/simple panasm==0.3.0 asm {}.s --format aof -o {}.aof >{}.log 2>&1 || cat {}.log'

library="cstdio cprintf cstdlib cstring cstrtod csystem longlong longflt"
cpp="cpp bltin cpc token tempfile compat"
cc0="main builtins cgram code common compat complex external gcc_compat init inline local optim params pftn scan softfloat stabs symtabs trees unicode"
cc1="main2 common2 compat external local2 match optim2 order reader regs table"

for program in ${PROGRAMS:-cpp cc0 cc1}; do
    eval "modules=\$$program"
    tools/check-links.py $(for module in $modules $library; do echo "$work_dirpath/$module.s"; done)
done
if [ -n "${CHECK_ONLY:-}" ]; then exit; fi
console stop >/dev/null 2>&1 || true
rm -f build/console/default.ssd         # the console makes an empty one
console launch --preset model-b-plus-32016-copro -- --speed 10 >/dev/null
console run "*Panos" --prompt "->" --timeout 120 >/dev/null
on_floppy=
for program in ${PROGRAMS:-cpp cc0 cc1}; do
    eval "modules=\$$program"
    for name in $on_floppy; do console rm "$name-aof" >/dev/null; done
    on_floppy=
    names=
    n=0
    for module in $modules $library; do
        n=$((n + 1))
        # the first module names the program; DFS allows seven characters
        if [ $n = 1 ]; then name=$program; else name=$(printf 'p%d%.4s' $n "$module" | tr -d _); fi
        console put $work_dirpath/$module.aof --as $name-aof >/dev/null
        names=$names${names:+,}$name
        on_floppy="$on_floppy $name"
    done
    panos "set dir dfs::0" >/dev/null
    panos "link $names c,pas -image adfs::0.\$.$program-rif" 200
done
panos "cat adfs::0.\$ -full"
