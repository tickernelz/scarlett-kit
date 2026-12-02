#!/usr/bin/env bash
set -euo pipefail
cd "${1:-.}"
hard=2000
soft=1000
patterns=()
if [ -f .filesize-allow ]; then
  while IFS= read -r pattern; do
    [ -n "$pattern" ] && patterns+=("$pattern")
  done < .filesize-allow
fi
allowed() {
  local pattern
  for pattern in "${patterns[@]}"; do
    [[ $1 == $pattern ]] && return 0
  done
  return 1
}
over=0
while IFS= read -r -d '' path && IFS= read -r count; do
  [ "$count" -gt "$soft" ] || continue
  allowed "$path" && continue
  if [ "$count" -gt "$hard" ]; then
    echo "error: $path: $count lines (cap $hard; split it or list generated and third-party files in .filesize-allow)"
    over=$((over + 1))
  else
    echo "warning: $path: $count lines (target $soft)"
  fi
done < <(git grep -I -z -c -e '' -- .)
[ "$over" -eq 0 ]
