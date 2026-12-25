#!/bin/sh
# Run beebium-console against this project's own emulated machine, in build/console.
exec "$(dirname "$0")/beebium.sh" beebium-console "$@"
