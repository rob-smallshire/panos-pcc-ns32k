#!/bin/sh
# Run beebium-console against this project's own emulated machine, in build/console.
# BEEBIUM_DIRPATH is a Beebium source tree with a built server.
project_dirpath=$(cd "$(dirname "$0")/.." && pwd)
: "${BEEBIUM_DIRPATH:=$project_dirpath/../beebium}"
: "${BEEBIUM_CONSOLE_DIRPATH:=$project_dirpath/build/console}"
: "${BEEBIUM_SERVER:=$BEEBIUM_DIRPATH/build/src/server/beebium-server}"
export BEEBIUM_CONSOLE_DIRPATH BEEBIUM_SERVER
exec uv run --quiet --project "$BEEBIUM_DIRPATH/clients/beebium-python-client" \
    --extra console --extra imaging beebium-console "$@"
