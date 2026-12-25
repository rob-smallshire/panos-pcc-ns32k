#!/bin/sh
# Run adfs-file.py with the ADFS library of Beebium's Python client.
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
: "${BEEBIUM_DIRPATH:=$project_dirpath/../beebium}"
exec uv run --quiet --project "$BEEBIUM_DIRPATH/clients/beebium-python-client" \
    --extra console --extra imaging python "$project_dirpath/tools/adfs-file.py" "$@"
