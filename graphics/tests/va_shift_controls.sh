#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CFLAGS=(-O2 -std=c11 -Wall -Wextra -Wno-unused-function)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for kind in seqlock check; do
  mkdir -p "$work/$kind/tests" "$work/$kind/xbox_side"
  cp tests/va_shift_test.c "$work/$kind/tests/"
  cp xbox_side/arena_shift.inc "$work/$kind/xbox_side/"
done
sed -i 's/__atomic_fetch_add(&sk_va_shift_epoch, 1, __ATOMIC_RELEASE);/(void)0;/' "$work/seqlock/xbox_side/arena_shift.inc"
sed -i 's/^    ++failures;$/    (void)0;/' "$work/check/tests/va_shift_test.c"
"$CC" "${CFLAGS[@]}" -pthread "$work/seqlock/tests/va_shift_test.c" -o "$work/seqlock_test"
"$CC" "${CFLAGS[@]}" -pthread "$work/check/tests/va_shift_test.c" -o "$work/check_test"
if "$work/seqlock_test" > "$work/seqlock.out" 2>&1; then
  echo "FAIL: the race test passes with the seqlock enter/leave neutralized"
  cat "$work/seqlock.out"
  exit 1
fi
if ! grep -q 'absent_on_covered_page=[1-9]' "$work/seqlock.out"; then
  echo "FAIL: the neutralized run failed without observing ABSENT on the covered page"
  cat "$work/seqlock.out"
  exit 1
fi
if "$work/check_test" > "$work/check.out" 2>&1; then
  echo "FAIL: the negative control passes with check() neutralized"
  cat "$work/check.out"
  exit 1
fi
echo "controls: seqlock neutralized -> $(grep -o 'absent_on_covered_page=[0-9]*' "$work/seqlock.out" | tail -1), check neutralized -> $(grep -o 'detected=[0-9]*' "$work/check.out" | tail -1)"
