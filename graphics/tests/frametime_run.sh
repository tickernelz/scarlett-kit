#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -pthread)
mkdir -p build
"$CXX" "${CFLAGS[@]}" -I. tests/frametime_test.cpp -o build/frametime_test
./build/frametime_test
"$CXX" "${CFLAGS[@]}" -DSK_FT_HOOK_TAKES_TICKS -Itests/frametime_prefix tests/frametime_test.cpp -o build/frametime_test_old
if ./build/frametime_test_old > build/frametime_old.log 2>&1; then
  echo "negative control: the fragment that reads the tick outside the lock passed"
  exit 1
fi
echo "negative control: the fragment that reads the tick outside the lock failed as it must"
tail -2 build/frametime_old.log
