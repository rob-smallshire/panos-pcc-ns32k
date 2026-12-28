#!/bin/sh
# Build the cross-compiler's programs for Linux: tools/make-cross-linux.sh PLATFORM
# PLATFORM is linux-x86_64 or linux-aarch64. The one that this computer isn't takes longer.
# In Alpine, for its musl, and as its compiler makes code for any x86-64 processor. Needs Docker.
set -eu
root_dirpath=$(cd "$(dirname "$0")/.." && pwd)
pcc_dirpath=$(cd "${PCC_DIRPATH:-$root_dirpath/../pcc}" && pwd)
panasm_dirpath=$(cd "${PANASM_DIRPATH:-$root_dirpath/../panasm}" && pwd)
panlink_dirpath=$(cd "${PANLINK_DIRPATH:-$root_dirpath/../panlink}" && pwd)
case $1 in
    linux-x86_64) processor=amd64 ;;
    linux-aarch64) processor=arm64 ;;
    *) echo "unknown platform $1" >&2; exit 2 ;;
esac
mkdir -p "$root_dirpath/build/cross"
docker run --rm --platform linux/$processor --tmpfs /var/cache/apk -v "$root_dirpath:/src/panos-pcc-ns32k" -v "$pcc_dirpath:/src/pcc:ro" \
    -v "$panasm_dirpath:/src/panasm:ro" -v "$panlink_dirpath:/src/panlink:ro" \
    -e PCC_DIRPATH= -e PANASM_DIRPATH= -e PANLINK_DIRPATH= alpine:3.22 sh -c "
        apk add -q gcc musl-dev make bison flex &&
        /src/panos-pcc-ns32k/tools/make-cross.sh $1 &&
        chown -R $(id -u):$(id -g) /src/panos-pcc-ns32k/build/cross"
