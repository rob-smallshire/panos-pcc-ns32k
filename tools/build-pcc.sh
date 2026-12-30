#!/bin/sh
# Build the NS32000 PCC as a cross-compiler, from ~/Code/pcc (or PCC_DIRPATH).
#
#   build/one   one program for both passes (ccom)
#   build/two   a program for each pass (cc0 and cc1), as it must be on Panos
set -e
ROOT_DIRPATH=$(cd "$(dirname "$0")/.." && pwd)
PCC_DIRPATH=${PCC_DIRPATH:-$ROOT_DIRPATH/../pcc}
PCC_DIRPATH=$(cd "$PCC_DIRPATH" && pwd)

pinned_commit=$(cat "$ROOT_DIRPATH/pcc-commit.txt")
if [ "$(git -C "$PCC_DIRPATH" rev-parse HEAD 2>/dev/null)" != "$pinned_commit" ]; then
    echo "warning: $PCC_DIRPATH is not at the commit in pcc-commit.txt, $pinned_commit" >&2
elif ! git -C "$PCC_DIRPATH" diff --quiet HEAD; then
    echo "warning: $PCC_DIRPATH has changes which are not committed" >&2
fi

build() {
    work_dirpath=$ROOT_DIRPATH/build/$1/obj
    shift
    mkdir -p "$work_dirpath"
    cd "$work_dirpath"
    if [ ! -f config.status ] || [ "$PCC_DIRPATH/configure" -nt config.status ]; then
        CFLAGS="${CFLAGS:--g -O1 -Wno-everything -Wno-implicit-int -Werror=incompatible-pointer-types}" "$PCC_DIRPATH/configure" \
            --target=ns32k-acorn-panos "$@" >configure.log 2>&1
    fi
    make -j4 >make.log 2>&1 || { grep -E 'error|ndefined' make.log; exit 1; }
    for program in cc/cc/ns32k-acorn-panos-cc cc/cpp/ns32k-acorn-panos-cpp cc/ccom/ns32k-acorn-panos-cc[0-9] \
            cc/ccom/ns32k-acorn-panos-ccom; do
        if [ -f "$program" ]; then cp "$program" "$work_dirpath/.."; fi
    done
}

build one & one_pid=$!
build two --enable-twopass & two_pid=$!
status=0
wait $one_pid || status=1
wait $two_pid || status=1
exit $status
