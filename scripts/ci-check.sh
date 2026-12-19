#!/usr/bin/env bash
# Show failures on the check summary, including for contributors without log access.
set -euo pipefail
log=$(mktemp)
if "$@" 2>&1 | tee "$log"; then
    exit 0
else
    status=$?
fi
if [[ $1 == ctest ]]; then
    detail=$(grep -Ei -A 4 'FAIL!|QFATAL|[0-9]+ - .*\(|Exception:|Timeout|Error:' "$log" | head -n 30 || true)
else
    detail=$(tail -n 20 "$log")
fi
detail=${detail//'%'/'%25'}
detail=${detail//$'\r'/}
detail=${detail//$'\n'/'%0A'}
printf '::error title=%s failed::%s\n' "$1" "${detail:-See the job log.}"
exit "$status"
