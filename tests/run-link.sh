#!/bin/sh
# Test panos-pcc --link of an archive of the cross-compiler, or of a directory with one unpacked:
#   tests/run-link.sh ARCHIVE|DIRPATH
# Its programs must be the same as those of Acorn's linker on an emulated Panos, and run there. Acorn's libraries come from the
# disc of Beebium's preset. What happened on Panos is in build/linktest.
set -eu
cd "$(dirname "$0")/.." && root_dirpath=$PWD && cd "$OLDPWD"
work_dirpath=$root_dirpath/build/linktest
rm -rf "$work_dirpath"
mkdir -p "$work_dirpath/package" "$work_dirpath/console" "$work_dirpath/acorn libraries" "$work_dirpath/dir one" "$work_dirpath/two"
if [ -d "$1" ]; then cp -R "$1/." "$work_dirpath/package"; else tar xzf "$1" -C "$work_dirpath/package" --strip-components 1; fi
cd "$root_dirpath"
blank_filepath=build/blank/panos.dat
mkdir -p build/blank
[ -f $blank_filepath ] || uv run --quiet --locked python tools/panos-disc.py build/blank/panos
for name in C Pas Panos; do
    tools/adfs-file.sh get $blank_filepath "PanosLib.$name-lib" "$work_dirpath/acorn libraries/$name-lib"
done
export PANOS_LIBRARIES_DIRPATH="$work_dirpath/acorn libraries" BEEBIUM_CONSOLE_DIRPATH="$work_dirpath/console"
check() { if [ "$2" = "$3" ]; then echo "$1: ok"; else echo "$1: got '$2', not '$3'"; exit 1; fi; }

cd "$work_dirpath"
pcc() { package/bin/panos-pcc "$@"; }
cp "$root_dirpath/floppy/hello.c" .
cp "$root_dirpath/tests/panos/panosapi.c" .
# Two files of the same name, in directories, an object, and a function that replaces one of the library
echo 'int one(void) { return 1; }' > "dir one/part.c"
cat > two/part.c <<'EOF'
#include <stdio.h>
int two(void) { return puts("def") + 1; }
EOF
cat > main.c <<'EOF'
#include <stdio.h>
int one(void); int two(void); int three(void);
int puts(const char *s) { printf("mine: %s\n", s); return N; }
int main(void) { puts("abc"); printf("%d %d %d\n", one(), two(), three()); return 0; }
EOF
echo 'int three(void) { return 3; }' > three.c
pcc three.c
pcc --link hello.c
pcc --link --map api.map -o api.rif panosapi.c
check "names of results" "$(ls ./*.rif) $(grep -c '^Symbols' api.map)" "./api.rif
./hello.rif 1"
pcc --link -DN=1 main.c "dir one/part.c" two/part.c three.aof 2> main.txt
check "a function in place of the library's" "$(grep -c 'warning: ansi_puts is that of main in main.aof' main.txt)" 1
mkdir library
pcc -o library/three.aof three.c
rm three.aof
pcc --link -o main2.rif -DN=1 main.c "dir one/part.c" two/part.c -l library/three.aof 2>/dev/null
check "a library" "$(cmp main.rif main2.rif && echo same)" same
if pcc --link three.c -o wrong.rif 2> wrong.txt; then echo "no main: not reported"; exit 1; fi
check "no main" "$(grep -c 'main is not defined, for' wrong.txt) $(ls wrong.rif 2>/dev/null)" "1 "
pcc hello.c panosapi.c

cp "$root_dirpath/$blank_filepath" disc.dat
cp "$root_dirpath/${blank_filepath%.dat}.dsc" disc.dsc
cd "$root_dirpath"
console() { tools/console.sh --name linktest "$@"; }
panos() { console run "$1" --prompt "->" --timeout "${2:-60}" | tr -d '\r'; }
trap 'console stop >/dev/null 2>&1 || true; rm -f "$work_dirpath"/disc.d*' EXIT
w=$work_dirpath
tools/adfs-file.sh put "$w/disc.dat" "$w/package/lib/pcc.lib" PanosLib.pcc-lib "$w/hello.aof" t.hello-aof "$w/panosapi.aof" t.api-aof \
    "$w/hello.rif" u.hello-rif "$w/main.rif" u.main-rif
console launch --preset model-b-plus-32016-copro -- --speed 50 --scsi-hdd "id=disc:image=$w/disc.dat" >/dev/null 2>&1
console run "*Panos" --prompt "->" --timeout 120 >/dev/null
{ panos "set dir adfs::0.\$.t"; for name in hello api; do panos "link $name PanosLib:pcc,panos,c,pas" 300; done; } > "$w/link.txt"
for name in hello api; do
    tools/adfs-file.sh get "$w/disc.dat" "t.$name-rif" "$w/acorn-$name.rif"
    check "$name, compared with Acorn's linker" "$(cmp "$w/$name.rif" "$w/acorn-$name.rif" && echo same)" same
done
panos "set dir adfs::0.\$.u" > /dev/null
check "hello on Panos" "$(panos "hello abc" | grep -v '^hello\|^-> *$')" "Hello from the 32016
argument 1 is abc"
check "main on Panos" "$(panos main | grep -v '^main\|^-> *$')" "mine: abc
mine: def
1 2 3"
# This one reads and writes files on a floppy
console put "$w/api.rif" --as api-rif >/dev/null
panos "set dir dfs::0" > /dev/null
panos "api abc" 300 | sed -e '/^api abc$/d' -e '/^-> *$/d' > "$w/api.txt"
check "panos.h on Panos" "$(diff tests/panos/api.expected "$w/api.txt")" ""
console stop >/dev/null
