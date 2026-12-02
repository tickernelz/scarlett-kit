#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CFLAGS=(-O2 -std=c11 -Wall -Wextra -Wno-unused-function)
mkdir -p build
"$CC" "${CFLAGS[@]}" -pthread tests/va_shift_test.c -o build/va_shift_test
"$CC" "${CFLAGS[@]}" tests/va_shift_bench.c -o build/va_shift_bench
./build/va_shift_test
./build/va_shift_bench
bash tests/va_shift_controls.sh
