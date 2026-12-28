#!/bin/sh
# Test an archive of the cross-compiler, as someone who has downloaded it would use it, on this kind of computer:
#   tests/run-cross.sh ARCHIVE [OUTPUT_DIRPATH]
# RUN is a command to run the programs with, such as "arch -x86_64". Leaves the objects of tests/pandora, panasm and the library in
# OUTPUT_DIRPATH, build/crosstest by default. tests/compare-cross.sh compares them with those of the compiler tested on Panos.
set -eu
archive_filepath=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
cd "$(dirname "$0")/.."
root_dirpath=$PWD
panasm_dirpath=$(cd "${PANASM_DIRPATH:-../panasm}" && pwd)
output_dirpath=${2:-build/crosstest}
rm -rf "$output_dirpath"
mkdir -p "$output_dirpath"
output_dirpath=$(cd "$output_dirpath" && pwd)
work_dirpath=$(mktemp -d "${TMPDIR:-/tmp}/panos cross.XXXXXX")       # a space in the name, to see that it does no harm
trap 'rm -rf "$work_dirpath"' EXIT
check() { if [ "$2" = "$3" ]; then echo "$1: ok"; else echo "$1: got '$2', not '$3'"; exit 1; fi; }

cd "$work_dirpath"
tar xzf "$archive_filepath"
mv panos-pcc-*-cross-* "the package"
mkdir bin "my headers" temporary
ln -s "../the package/bin/panos-pcc" bin/panos-pcc
export TMPDIR="$work_dirpath/temporary"
pcc() { ${RUN:-} "$work_dirpath/bin/panos-pcc" "$@"; }

pcc "the package/hello.c"
check "a file in the current directory" "$(ls)" "bin
hello.aof
my headers
temporary
the package"
cat > "my headers/mine.h" <<'EOF'
#define PLUS +
EOF
cat > "my program.c" <<'EOF'
#include <mine.h>
#include <stdio.h>
int main(void) { printf("%s %d\n", WORDS, NUMBER PLUS 1); return 0; }
EOF
pcc -I "my headers" -D 'WORDS="two words"' -DNUMBER=4 -E "my program.c" -o my.i
check "macros, headers and spaces" "$(tail -1 my.i | tr -d ' ')" 'intansi_main(void){printf("%s%d\n","twowords",4+1);return0;}'
pcc -S "my program.c" -I"my headers" '-DWORDS="x"' -DNUMBER=1 --acorn-main
check "assembly language" "$(grep -c '_main\|^main' "my program.s" | sed 's/[1-9].*/some/')" some
echo 'int f(void) { return x; }' > bad.c
if pcc bad.c "the package/hello.c" -o out.aof 2>/dev/null; then echo "-o with two files: accepted"; exit 1; fi
if pcc bad.c "the package/hello.c" 2>errors.txt; then echo "an error in C: not reported"; exit 1; fi
check "an error in C" "$(grep -c 'bad.c.*line 1' errors.txt | sed 's/[1-9].*/some/') $(ls bad.aof 2>/dev/null)" "some "
printf 'char *s = "abc;\nint x;\n' > bad.c
pcc -E bad.c -o bad.i 2>errors.txt
check "a string without its end" "$(grep -c 'unterminated literal' errors.txt | sed 's/[1-9].*/some/') $(tail -1 bad.i)" "some int x;"
# Without Acorn's libraries it can only say so. tests/run-link.sh links
unset PANOS_LIBRARIES_DIRPATH
if pcc --link "the package/hello.c" 2>errors.txt; then echo "no libraries of Acorn's: not reported"; exit 1; fi
check "no libraries of Acorn's" "$(grep -c 'there is no C-lib in .*the package/lib/acorn' errors.txt) $(ls ./*.rif 2>/dev/null)" "1 "
check "its linker" "$(${RUN:-} "the package/libexec/panlink" -V | sed 's/ .*//')" panlink
check "no files left over" "$(ls temporary)" ""

mkdir objects
cd objects
pcc -I "$root_dirpath/tests/pandora" "$root_dirpath"/tests/pandora/*.c
pcc -Dansi_fopen=pcc_fopen -Dansi_freopen=pcc_freopen "$panasm_dirpath"/core/*.c
cp ./*.aof "$output_dirpath"
cp "$work_dirpath/the package/lib/pcc.lib" "$output_dirpath"
echo "$(ls "$output_dirpath"/*.aof | wc -l | tr -d ' ') files compiled"
