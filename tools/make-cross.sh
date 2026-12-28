#!/bin/sh
# Build the programs of the cross-compiler for other people's computers, in build/cross/PLATFORM:
#   tools/make-cross.sh PLATFORM
# PLATFORM is macos-universal, on a Mac, or linux-x86_64 or linux-aarch64, on Linux with musl: its programs are static, so that
# they run on any distribution. tools/make-cross-linux.sh does that in a container. Then run tools/package-cross.py.
set -eu
cd "$(dirname "$0")/.."
root_dirpath=$PWD
platform=$1
pcc_dirpath=$(cd "${PCC_DIRPATH:-../pcc}" && pwd)
panasm_dirpath=$(cd "${PANASM_DIRPATH:-../panasm}" && pwd)
panlink_dirpath=$(cd "${PANLINK_DIRPATH:-../panlink}" && pwd)
work_dirpath=$root_dirpath/build/cross/$platform
rm -rf "$work_dirpath"

build() {   # DIRECTORY MACHINE_FLAGS LINK_FLAGS
    mkdir -p "$1/obj"
    cd "$1/obj"
    CFLAGS="-O2 -w -Wno-implicit-int $2" LDFLAGS="$2 $3" "$pcc_dirpath/configure" --target=ns32k-acorn-panos \
        >configure.log 2>&1 || { tail -20 configure.log; exit 1; }
    make -j4 >make.log 2>&1 || { grep -E 'error|ndefined' make.log || tail -20 make.log; exit 1; }
    cp cc/cpp/ns32k-acorn-panos-cpp ../cpp
    cp cc/ccom/ns32k-acorn-panos-ccom ../ccom
    ${CC:-cc} -std=c89 -O2 $2 $3 -o ../panasm "$panasm_dirpath"/core/*.c
    ${CC:-cc} -std=c89 -O2 $2 $3 -o ../panlink "$panlink_dirpath"/core/*.c
}

case $platform in
    macos-universal)     # one program for both processors, joined from one for each
        pids=
        for machine in arm64 x86_64; do
            (build "$work_dirpath/$machine" "-arch $machine -mmacosx-version-min=11.0" "") & pids="$pids $!"
        done
        for pid in $pids; do wait $pid; done
        for program in cpp ccom panasm panlink; do
            lipo -create "$work_dirpath/arm64/$program" "$work_dirpath/x86_64/$program" -output "$work_dirpath/$program"
        done ;;
    linux-*) (build "$work_dirpath" "" "-static -s") ;;
    *) echo "unknown platform $platform" >&2; exit 2 ;;
esac
cd "$work_dirpath"
ls -l cpp ccom panasm panlink
