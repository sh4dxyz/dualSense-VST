#!/bin/bash
# Runs a command; on failure republishes the interesting log lines as GitHub annotations (readable without login).
log=$(mktemp)
"$@" > "$log" 2>&1
rc=$?
cat "$log" | tail -n 60
if [ $rc -ne 0 ]; then
  grep -n -i -E "error|fatal|cannot|could not|not found|failed" "$log" | head -8 | while IFS= read -r l; do echo "::error::${l:0:800}"; done
  echo "::error::LAST: $(tail -n 4 "$log" | tr '\n' ' ' | cut -c1-700)"
fi
exit $rc
