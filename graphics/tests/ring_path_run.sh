#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=x86_64-w64-mingw32-g++
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter)
mkdir -p build
$CXX "${CFLAGS[@]}" tests/descriptor_lookup_test.cpp -o build/descriptor_lookup_test.exe
$CXX "${CFLAGS[@]}" tests/ring_hook_test.cpp -o build/ring_hook_test.exe
$CXX "${CFLAGS[@]}" tests/ring_mirror_test.cpp -o build/ring_mirror_test.exe
$CXX "${CFLAGS[@]}" tests/ring_fill_test.cpp -o build/ring_fill_test.exe
mkdir -p build/native
if command -v clang++ >/dev/null 2>&1; then
  clang++ -std=c++17 -O1 -g -fsanitize=address -I tests/native tests/native/descriptor_lookup_asan.cpp -o build/native/descriptor_lookup_asan
fi
WINE="${WINE:-wine}"
set +e
"$WINE" build/descriptor_lookup_test.exe --compare | grep -a '^DL:'
compare=$?
"$WINE" build/descriptor_lookup_test.exe --stress | grep -a '^DL:'
stress=$?
"$WINE" build/descriptor_lookup_test.exe --negative | grep -a '^DL:'
negative=$?
"$WINE" build/descriptor_lookup_test.exe --bench 5000000 | grep -a '^DL:'
dlbench=$?
"$WINE" build/ring_hook_test.exe | grep -a -E '^RH: (FAIL|failures)'
hook=$?
"$WINE" build/ring_mirror_test.exe | grep -a -E '^RM: (FAIL|failures)'
mirror=$?
"$WINE" build/ring_fill_test.exe | grep -a -E '^RF: (FAIL|failures)'
fill=$?
"$WINE" build/ring_mirror_test.exe --bench 55000 | grep -a '^RM: bench'
mbench=$?
"$WINE" build/ring_fill_test.exe --window | grep -a -E '^RF: (FAIL|failures)'
window=$?
set -e
if [ -f build/native/descriptor_lookup_asan ]; then
  ./build/native/descriptor_lookup_asan > build/native/asan.log 2>&1
  asan=$?
  grep -a 'ASAN: translated' build/native/asan.log || true
else
  asan=0
fi
echo "descriptor lookup compare=$compare stress=$stress negative=$negative dlbench=$dlbench mbench=$mbench ring hook=$hook ring mirror=$mirror ring fill=$fill window=$window asan=$asan"
[ "$compare" -eq 0 ] && [ "$stress" -eq 0 ] && [ "$negative" -eq 0 ] && [ "$dlbench" -eq 0 ] && [ "$mbench" -eq 0 ] && [ "$hook" -eq 0 ] && [ "$mirror" -eq 0 ] && [ "$fill" -eq 0 ] && [ "$window" -eq 0 ] && [ "$asan" -eq 0 ]
