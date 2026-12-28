#!/bin/sh
# Make the cross-compiler from the working copies of PCC, panasm, panlink and this repository, for trying changes before a release:
#   tools/local-cross.sh PLATFORM
# with PLATFORM as for tools/make-cross.sh. It is then build/local/panos-pcc/bin/panos-pcc, always at that path, with the
# commits it came from in build/local/panos-pcc/commits.txt. That is a link, changed in one step, so that a program which is
# using the compiler never finds half of it, and the build before stays until the next.
set -eu
cd "$(dirname "$0")/.."
platform=$1
local_dirpath=$PWD/build/local
if [ "$(readlink "$local_dirpath/panos-pcc")" = one ]; then name=two; else name=one; fi
new_dirpath=$local_dirpath/$name
rm -rf "$new_dirpath"
mkdir -p "$new_dirpath"
for repository in pcc=${PCC_DIRPATH:-../pcc} panasm=${PANASM_DIRPATH:-../panasm} panlink=${PANLINK_DIRPATH:-../panlink} panos-pcc-ns32k=.; do
    echo "${repository%%=*} $(git -C "${repository#*=}" describe --always --dirty --abbrev=10 --exclude '*')"
done > "$new_dirpath/commits.txt"
tools/make-cross.sh "$platform" > "$new_dirpath/make.log" 2>&1 || { tail -20 "$new_dirpath/make.log"; exit 1; }
python3 tools/package-cross.py "$platform" "$new_dirpath"
tests/run-cross.sh "$new_dirpath"/*.tar.gz "$new_dirpath/test"
tar -xzf "$new_dirpath"/*.tar.gz -C "$new_dirpath" --strip-components 1
python3 - "$local_dirpath" "$name" <<'EOF'
import os, sys
os.chdir(sys.argv[1])
os.symlink(sys.argv[2], "next")
os.replace("next", "panos-pcc")
EOF
cat "$local_dirpath/panos-pcc/commits.txt"
echo "$local_dirpath/panos-pcc/bin/panos-pcc"
