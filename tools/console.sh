#!/bin/sh
# Run beebium-console against this project's own emulated machine, in build/console.
#
# Machines that start at the same moment may choose the same folder of Beebium's, and all but one then stop with "is in use by process".
# Only for that is a launch tried again. Any other failure is reported at once.
beebium() { "$(dirname "$0")/beebium.sh" beebium-console "$@"; }
case " $* " in
*" launch "*) ;;
*) exec "$(dirname "$0")/beebium.sh" beebium-console "$@" ;;
esac
message_filepath=$(mktemp)
trap 'rm -f "$message_filepath"' EXIT
for attempt in 1 2 3 4; do
    beebium "$@" 2> "$message_filepath" && exit 0
    status=$?
    grep -q "is in use by process" "$message_filepath" || break
    echo "console.sh: the machine's folder was in use, attempt $attempt" >&2
    sleep "$attempt"
done
cat "$message_filepath" >&2
exit $status
