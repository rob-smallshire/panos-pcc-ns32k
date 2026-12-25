#!/bin/sh
# Compile C programs with PCC running on Panos, and compare the results of all three
# programs with those of the cross-compiler. Run tools/build-self.sh first.
#
#   tests/run-self.sh FILE.c ...     default: all of tests/pandora
#
# FILE may also be preprocessed: build/self/*.i are PCC's own sources, after tools/build-self.sh.
#
# Each is compiled on a machine of its own, JOBS at a time. LIMIT is in emulated seconds, for one pass.
set -eu
cd "$(dirname "$0")/.."
root_dirpath=$PWD
cross=$root_dirpath/build/two/ns32k-acorn-panos
flags="-xuchar -xtemps -xdeljumps"

if [ "${1:-}" != --one ]; then
    [ $# -gt 0 ] || set -- tests/pandora/*.c
    status=0
    printf '%s\n' "$@" | xargs -P "${JOBS:-4}" -n 1 "$0" --one || status=1
    exit $status
fi

c_filepath=$2
name=$(basename "${c_filepath%.[ci]}" | cut -c1-7)
work_dirpath=$root_dirpath/build/selftest/$name
rm -rf "$work_dirpath"
mkdir -p "$work_dirpath/panos"
export BEEBIUM_CONSOLE_DIRPATH="$work_dirpath/console"
mkdir -p "$BEEBIUM_CONSOLE_DIRPATH"
log_filepath=$work_dirpath/log.txt
finish() {
    tools/console.sh --name "$name" stop >/dev/null 2>&1 || true
    rm -f "$work_dirpath"/disc.d*
}
trap finish EXIT
console() { tools/console.sh --name "$name" "$@"; }
panos() {
    console run "$1" --prompt "->" --timeout "${2:-60}" >> "$log_filepath" 2>&1 || {
        echo "$name: no answer to: $1"; exit 1; }
}

# Both compile a file with its headers already in it, so that names and lines agree
case $c_filepath in
*.i) sed '/^# [0-9]/d' "$c_filepath" > "$work_dirpath/$name-c" ;;
*) "$cross-cpp" -P -D__PCC__=1 -D__ns32k__=1 -D__panos__=1 ${INCLUDES:--I tests/pandora -I lib/include} "$c_filepath" "$work_dirpath/$name-c" ;;
esac
(cd "$work_dirpath" && "$cross-cpp" "$name-c" "$name-i" && "$cross-cc0" $flags "$name-i" "$name-m" && "$cross-cc1" $flags "$name-m" "$name-s")

cp build/self/panos.dat "$work_dirpath/disc.dat"
cp build/self/panos.dsc "$work_dirpath/disc.dsc"
tools/blank-floppy.py "$work_dirpath/floppy.dsd"
console launch --preset model-b-plus-32016-copro -- --speed 50 --floppy "0:$work_dirpath/floppy.dsd" \
    --scsi-hdd "id=disc:image=$work_dirpath/disc.dat" >> "$log_filepath" 2>&1
console run "*Panos" --prompt "->" --timeout 120 >/dev/null
panos "create -dir adfs::0.\$.work"
panos "set dir adfs::0.\$.work"
console put "$work_dirpath/$name-c" --as "::2.$name-c" >/dev/null
panos "copy dfs::2.$name-c -to $name-c"
# Panos would take the -c in "name-c" for an option of its own, if the arguments weren't in quotes
panos "adfs::0.\$.cpp \"$name-c $name-i\"" "${LIMIT:-600}"
panos "adfs::0.\$.cc0 \"$flags $name-i $name-m\"" "${LIMIT:-600}"
panos "adfs::0.\$.cc1 \"$flags $name-m $name-s\"" "${LIMIT:-600}"
result=
status=0
for kind in i m s; do
    # one at a time, for they may be large
    panos "copy $name-$kind -to dfs::2.result-c -force"
    console get --to "$work_dirpath/panos" ::2.result-c >> "$log_filepath" 2>&1 || true
    console rm ::2.result-c >/dev/null 2>&1 || true
    for got_filepath in "$work_dirpath"/panos/*esult*; do
        [ ! -f "$got_filepath" ] || mv "$got_filepath" "$work_dirpath/panos/$name-$kind"
    done
    if cmp -s "$work_dirpath/$name-$kind" "$work_dirpath/panos/$name-$kind"; then
        result="$result $kind same"
    else
        result="$result $kind DIFFERENT"; status=1
    fi
done
echo "$name ($(wc -c < "$work_dirpath/$name-c" | tr -d ' ') bytes):$result"
exit $status
