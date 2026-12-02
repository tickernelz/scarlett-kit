#!/usr/bin/env bash
set -euo pipefail
script=$(cd "$(dirname "$0")/.." && pwd)/check-file-size.sh
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
git -C "$w" init -q
seq 1 2001 > "$w/big.c"
seq 1 1001 > "$w/mid.c"
mkdir "$w/gen"
seq 1 5000 > "$w/gen/table.inc"
printf 'gen/*\n' > "$w/.filesize-allow"
git -C "$w" add -A
rc=0
bash "$script" "$w" > "$w/out" 2>&1 || rc=$?
cat "$w/out"
[ "$rc" = 1 ]
grep -qx 'error: big.c: 2001 lines .*' "$w/out"
grep -qx 'warning: mid.c: 1001 lines (target 1000)' "$w/out"
! grep -q table.inc "$w/out"
git -C "$w" rm -q --cached big.c
bash "$script" "$w" > "$w/out" 2>&1
cat "$w/out"
! grep -q big.c "$w/out"
echo "check-file-size: an oversized tracked file fails, allowlisted and untracked files pass"
