#!/bin/sh
# Compile C programs with PCC running on Panos, and compare the results of all three
# programs with those of the cross-compiler. Run tools/build-self.sh first.
#
#   tests/run-self.sh FILE.c ...     default: all of tests/pandora
#
# FILE may also be preprocessed: build/self/*.i are PCC's own sources, after tools/build-self.sh.
#
# Each is compiled on a machine of its own, JOBS at a time. LIMIT is in emulated seconds, for one pass.
# PRESET is the Beebium machine: model-b-plus-large-32016-copro has 4 MB, which PCC's cgram.c needs.
set -eu
cd "$(dirname "$0")/.."
root_dirpath=$PWD
cross=$root_dirpath/build/two/ns32k-acorn-panos
flags="-xuchar -xtemps -xdeljumps -xinline"

if [ "${1:-}" != --one ]; then
    [ $# -gt 0 ] || set -- tests/pandora/*.c
    status=0
    printf '%s\n' "$@" | xargs -P "${JOBS:-4}" -n 1 "$0" --one || status=1
    exit $status
fi

c_filepath=$2
name=$(basename "${c_filepath%.[ci]}" | cut -c1-7)
work_dirpath=$root_dirpath/${SELF_DIRPATH:-build/self}test/$name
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

cp "${SELF_DIRPATH:-build/self}/panos.dat" "$work_dirpath/disc.dat"
cp "${SELF_DIRPATH:-build/self}/panos.dsc" "$work_dirpath/disc.dsc"
tools/adfs-file.sh put "$work_dirpath/disc.dat" "$work_dirpath/$name-c" "work.$name-c"
console launch --preset "${PRESET:-model-b-plus-32016-copro}" -- --speed 50 \
    --scsi-hdd "id=disc:image=$work_dirpath/disc.dat" >> "$log_filepath" 2>&1 || { echo "$name: the emulator didn't start: see $log_filepath"; exit 1; }
console run "*Panos" --prompt "->" --timeout 120 >/dev/null
panos "set dir adfs::0.\$.work"
# Panos would take the -c in "name-c" for an option of its own, if the arguments weren't in quotes
panos "pcpp \"$name-c $name-i\"" "${LIMIT:-1500}"
panos "pcc0 \"$flags $name-i $name-m\"" "${LIMIT:-1500}"
panos "pcc1 \"$flags $name-m $name-s\"" "${LIMIT:-1500}"
console stop >/dev/null
result=
status=0
for kind in i m s; do
    tools/adfs-file.sh get "$work_dirpath/disc.dat" "work.$name-$kind" "$work_dirpath/panos/$name-$kind" || true
    if cmp -s "$work_dirpath/$name-$kind" "$work_dirpath/panos/$name-$kind"; then
        result="$result $kind same"
    else
        result="$result $kind DIFFERENT"; status=1
    fi
done
grep "error" "$log_filepath" | sed "s/^/$name: /" || true
echo "$name ($(wc -c < "$work_dirpath/$name-c" | tr -d ' ') bytes):$result"
exit $status
