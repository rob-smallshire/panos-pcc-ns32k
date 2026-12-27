#!/bin/sh
# Test the command pcc on Panos: compile, link and run a program there, and see that errors stop the command.
# The object must be the same as the cross-compiler's. Run tools/build-self.sh first.
set -eu
cd "$(dirname "$0")/.."
work_dirpath=$PWD/build/pcctest
rm -rf "$work_dirpath"
mkdir -p "$work_dirpath/console"
export BEEBIUM_CONSOLE_DIRPATH="$work_dirpath/console"
console() { tools/console.sh --name pcctest "$@"; }
panos() {
    console run "$1" --prompt "->" --timeout "${2:-120}" > "$work_dirpath/answer.txt" 2>&1 || dead=yes
    tr -d '\r' < "$work_dirpath/answer.txt" | tee -a "$work_dirpath/log.txt"
    [ -z "${dead:-}" ] || { echo "no answer to: $1 (see $work_dirpath/log.txt)" >&2; kill $$; }
}
trap 'console stop >/dev/null 2>&1 || true' EXIT
trap 'exit 1' TERM
status=0
check() {   # NAME COMMAND...
    name=$1; shift
    if "$@"; then echo "$name: ok"; else echo "$name: FAILED (see $work_dirpath/log.txt)"; status=1; fi
}
contains() { grep -qF -- "$2" "$1"; }
stopped() {   # COMMAND WORDS: it fails, says WORDS, and doesn't go on to the pass after
    panos "$1" > "$work_dirpath/out.txt"
    contains "$work_dirpath/out.txt" "$2" && ! contains "$work_dirpath/out.txt" "$3" &&
        ! panos "show var cli\$resultcode" | grep -q '"16_0"'
}

disc_filepath=$work_dirpath/disc.dat
source_dirpath=tests/panos/pcc
cp build/self/panos.dat "$disc_filepath"
cp build/self/panos.dsc "$work_dirpath/disc.dsc"
tools/adfs-file.sh put "$disc_filepath" $source_dirpath/hello.c work.hello-c $source_dirpath/inf.c work.inf-c $source_dirpath/wrong.c work.wrong-c \
    $source_dirpath/nohead.c work.nohead-c $source_dirpath/greet.h work.greet-h $source_dirpath/depth.h work.sub.depth-h \
    $source_dirpath/far.h far.far-h tests/pandora/keepregs.c work.keepregs-c tests/pandora/testio.h work.testio-h
console launch --preset model-b-plus-32016-copro -- --speed 50 --scsi-hdd "id=disc:image=$disc_filepath" >/dev/null 2>&1
console run "*Panos" --prompt "->" --timeout 120 >/dev/null
panos "set dir adfs::0.\$.work" >/dev/null
check "missing header" stopped "pcc nohead" "cannot find 'nosuch.h'" "pcc0 +"
check "syntax error" stopped "pcc wrong" "line 3: syntax error" "pcc1 +"
check "missing file" stopped "pcc nosuch" "nosuch-c" "pcc0 +"
panos "pcc hello -define \"DEBUG,SIZE=100\" -include adfs::0.\$.far" 400 >/dev/null
panos "link hello PanosLib:pcc,c,pas" 200 >/dev/null
panos "hello there" > "$work_dirpath/out.txt"
check "run" contains "$work_dirpath/out.txt" "Hello from Panos 2 3 100 1"
check "floating point and arguments" contains "$work_dirpath/out.txt" "3.143 there, hello"
panos "pcc inf -float ieee" 400 >/dev/null
panos "link inf PanosLib:pcc,c,pas" 200 >/dev/null
panos "inf" > "$work_dirpath/out.txt"
check "infinities and NaNs" contains "$work_dirpath/out.txt" "inf -inf nan 11 inf"
panos "pcc keepregs -registers keep" 600 >/dev/null
panos "cat" > "$work_dirpath/cat.txt"
check "no files left over" sh -c "! grep -E '(hello|inf|keepregs)-[ims]' '$work_dirpath/cat.txt'"
console stop >/dev/null

mkdir -p "$work_dirpath/cross/sub"
cp $source_dirpath/depth.h "$work_dirpath/cross/sub"
BUILD=two tools/panos-compile.sh "$work_dirpath/cross" -DDEBUG -DSIZE=100 "-I$work_dirpath/cross" $source_dirpath/hello.c >/dev/null
# with the same assembler, as each writes its name in the object
cc -std=c89 -O1 -o "$work_dirpath/panasm" "${PANASM_DIRPATH:-../panasm}"/core/*.c
"$work_dirpath/panasm" -aof -o "$work_dirpath/cross/hello.aof" "$work_dirpath/cross/hello.s"
tools/adfs-file.sh get "$disc_filepath" work.hello-aof "$work_dirpath/hello.aof"
check "same object as the cross-compiler" cmp "$work_dirpath/hello.aof" "$work_dirpath/cross/hello.aof"
KEEP=1 BUILD=two tools/panos-compile.sh "$work_dirpath/cross" tests/pandora/keepregs.c >/dev/null
"$work_dirpath/panasm" -aof -o "$work_dirpath/cross/keepregs.aof" "$work_dirpath/cross/keepregs.s"
grep -q "enter \[r4" "$work_dirpath/cross/keepregs.s"
tools/adfs-file.sh get "$disc_filepath" work.keepregs-aof "$work_dirpath/keepregs.aof"
check "same object with registers kept" cmp "$work_dirpath/keepregs.aof" "$work_dirpath/cross/keepregs.aof"
exit $status
