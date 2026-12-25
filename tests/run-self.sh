#!/bin/sh
# Compile C programs with PCC running on Panos, and compare the results of all three
# programs with those of the cross-compiler. Run tools/build-self.sh first: it leaves a machine
# running with PCC on its hard disc.
#
#   tests/run-self.sh FILE.c ...     default: all of tests/pandora
set -eu
cd "$(dirname "$0")/.."
root_dirpath=$PWD
work_dirpath=$root_dirpath/build/selftest
cross=$root_dirpath/build/two/ns32k-acorn-panos
flags="-xuchar -xtemps -xdeljumps"
console() { tools/console.sh "$@"; }
panos() { console run "$1" --prompt "->" --timeout "${2:-60}" | tr -d '\r' | sed -e 1d -e '/^-> *$/d'; }

[ $# -gt 0 ] || set -- tests/pandora/*.c
mkdir -p "$work_dirpath/panos"
panos "set dir adfs::0.\$" >/dev/null
panos "create -dir work" >/dev/null
panos "set dir adfs::0.\$.work" >/dev/null
# Panos would take the -c in "name-c" for an option of its own, if the arguments weren't in quotes
status=0
for c_filepath in "$@"; do
    name=$(basename "$c_filepath" .c | cut -c1-7)
    stem=$work_dirpath/$name
    # both compile a file with its headers already in it, so that names and lines agree
    "$cross-cpp" -P -D__PCC__=1 -D__ns32k__=1 -D__panos__=1 $(echo "${INCLUDES:--I tests/pandora -I lib/include}") "$c_filepath" "$stem-c"
    (cd "$work_dirpath" && "$cross-cpp" "$name-c" "$name-i" && "$cross-cc0" $flags "$name-i" "$name-m" && "$cross-cc1" $flags "$name-m" "$name-s")
    console put "$stem-c" --as "::2.$name-c" >/dev/null
    {
        panos "copy dfs::2.$name-c -to $name-c -force"
        panos "adfs::0.\$.cpp \"$name-c $name-i\"" 600
        panos "adfs::0.\$.cc0 \"$flags $name-i $name-m\"" 2000
        panos "adfs::0.\$.cc1 \"$flags $name-m $name-s\"" 2000
    } > "$stem.txt"
    result=
    for kind in i m s; do
        # one at a time, for they may be large
        rm -f "$work_dirpath/panos/$name-$kind"
        panos "copy $name-$kind -to dfs::2.result-c -force" >> "$stem.txt"
        console get --to "$work_dirpath/panos" ::2.result-c >/dev/null 2>&1 || true
        console rm ::2.result-c >/dev/null 2>&1 || true
        got_filepath=$(ls "$work_dirpath"/panos/*esult* 2>/dev/null | head -1)
        [ -z "$got_filepath" ] || mv "$got_filepath" "$work_dirpath/panos/$name-$kind"
        if cmp -s "$stem-$kind" "$work_dirpath/panos/$name-$kind"; then result="$result $kind same"; else result="$result $kind DIFFERENT"; status=1; fi
    done
    console rm "::2.$name-c" >/dev/null
    echo "$name ($(wc -c < "$stem-c" | tr -d ' ') bytes):$result"
done
exit $status
