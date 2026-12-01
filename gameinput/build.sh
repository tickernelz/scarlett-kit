#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
CXX=x86_64-w64-mingw32-g++
CC=x86_64-w64-mingw32-gcc
HDR=../../evidence/gdk
MARK=GameInputCreate
FLAGS=(-std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Wno-unused-parameter -I "$HDR" -I .)
"$CXX" "${FLAGS[@]}" -shared -static -static-libgcc -static-libstdc++ gameinput_kit.cpp gameinput_kit.def -o GameInput.dll -Wl,--kill-at,--no-insert-timestamp -lkernel32
"$CXX" "${FLAGS[@]}" -DKIT_TRACE -shared -static -static-libgcc -static-libstdc++ gameinput_kit.cpp gameinput_kit_trace.def -o build/GameInput.dll -Wl,--kill-at,--no-insert-timestamp -lkernel32
"$CXX" "${FLAGS[@]}" -static test/gameinput_kit_host_test.cpp -o test/gameinput_kit_host_test.exe -Wl,--no-insert-timestamp
"$CC" -std=gnu11 -O2 -Wall -Wextra -Werror -static -I "$HDR" -I . test/vtable_slots_test.c -o test/vtable_slots_test.exe -Wl,--no-insert-timestamp
for d in GameInput.dll build/GameInput.dll; do
  x86_64-w64-mingw32-objdump -p "$d" | grep -F -- "+base[   1]" | grep -F -x -- "	[   0] +base[   1]  0000 $MARK" > /dev/null || { echo "build failed: $d: $MARK is not ordinal 1"; exit 1; }
done
x86_64-w64-mingw32-objdump -p GameInput.dll > objdump-p.txt
sed -n '/\[Ordinal\/Name Pointer\] Table/,/^$/p' objdump-p.txt | awk '/^[[:space:]]*\[ *[0-9]+\] /{print $NF}' | sort > exports.txt
grep "DLL Name" objdump-p.txt > imports.txt
file GameInput.dll build/GameInput.dll > file.txt
sha256sum GameInput.dll build/GameInput.dll test/gameinput_kit_host_test.exe test/vtable_slots_test.exe gameinput_kit.cpp gameinput_kit.def gameinput_kit_trace.def kit_timestamp.h build.sh test/gameinput_kit_host_test.cpp test/vtable_slots_test.c >> file.txt
python3 section_hashes.py GameInput.dll build/GameInput.dll >> file.txt
