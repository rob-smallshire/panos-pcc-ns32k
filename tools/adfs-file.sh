#!/bin/sh
# Run adfs-file.py with the ADFS library that comes with Beebium's Python client.
tools_dirpath=$(cd "$(dirname "$0")" && pwd)
exec "$tools_dirpath/beebium.sh" python "$tools_dirpath/adfs-file.py" "$@"
