#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -pthread)
mkdir -p build
"$CXX" "${CFLAGS[@]}" -I. tests/frametime_test.cpp -o build/frametime_test
./build/frametime_test
top=$(git rev-parse --show-toplevel 2>/dev/null || true)
fix=$(git -C "$top" log --format=%H -1 -- graphics/xbox_side/sk_frametime.inc 2>/dev/null || true)
if [ -n "$fix" ] && git -C "$top" cat-file -e "$fix^:graphics/xbox_side/sk_frametime.inc" 2>/dev/null; then
  mkdir -p build/frametime_old/xbox_side
  git -C "$top" show "$fix^:graphics/xbox_side/sk_frametime.inc" > build/frametime_old/xbox_side/sk_frametime.inc
  "$CXX" "${CFLAGS[@]}" -DSK_FT_HOOK_TAKES_TICKS -Ibuild/frametime_old tests/frametime_test.cpp -o build/frametime_test_old 2>/dev/null
  if ./build/frametime_test_old > build/frametime_old.log 2>&1; then
    echo "negative control: the fragment that reads the tick outside the lock passed"
    exit 1
  fi
  echo "negative control: the fragment that reads the tick outside the lock failed as it must"
  tail -2 build/frametime_old.log
else
  echo "negative control skipped: no pre-fix fragment in this history"
fi
