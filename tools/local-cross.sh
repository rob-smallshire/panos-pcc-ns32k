#!/bin/sh
# Make the cross-compiler from the working copies of PCC, panasm and this repository, for trying changes before a release:
#   tools/local-cross.sh PLATFORM
# with PLATFORM as for tools/make-cross.sh. It is then build/local/panos-pcc/bin/panos-pcc, always at that path, with the
# commits it came from in build/local/panos-pcc/commits.txt.
set -eu
cd "$(dirname "$0")/.."
platform=$1
local_dirpath=$PWD/build/local
new_dirpath=$local_dirpath/new
rm -rf "$new_dirpath"
mkdir -p "$new_dirpath"
for repository in pcc=${PCC_DIRPATH:-../pcc} panasm=${PANASM_DIRPATH:-../panasm} panos-pcc-ns32k=.; do
    echo "${repository%%=*} $(git -C "${repository#*=}" describe --always --dirty --abbrev=10 --exclude '*')"
done > "$new_dirpath/commits.txt"
tools/make-cross.sh "$platform" > "$new_dirpath/make.log" 2>&1 || { tail -20 "$new_dirpath/make.log"; exit 1; }
python3 tools/package-cross.py "$platform" "$new_dirpath"
tests/run-cross.sh "$new_dirpath"/*.tar.gz "$new_dirpath/test"
tar -xzf "$new_dirpath"/*.tar.gz -C "$new_dirpath" --strip-components 1
rm -rf "$local_dirpath/old"
[ ! -d "$local_dirpath/panos-pcc" ] || mv "$local_dirpath/panos-pcc" "$local_dirpath/old"
mv "$new_dirpath" "$local_dirpath/panos-pcc"
rm -rf "$local_dirpath/old"
cat "$local_dirpath/panos-pcc/commits.txt"
echo "$local_dirpath/panos-pcc/bin/panos-pcc"
