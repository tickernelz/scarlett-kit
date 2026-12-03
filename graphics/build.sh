#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
CXX=x86_64-w64-mingw32-g++
OUT="${1:-build/d3d12_xs.dll}"
mkdir -p build "$(dirname "$OUT")"
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes -fno-exceptions -fno-rtti)
python3 tools/gen_tables.py tools/slots.json xbox_side/generated >/dev/null
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -c xbox_side/xbox_device.cpp -o build/xbox_device.o
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -c xbox_side/xbox_exports.cpp -o build/xbox_exports.o
$CXX "${CFLAGS[@]}" -c xbox_side/sk_fast_wait.cpp -o build/sk_fast_wait.o
$CXX "${CFLAGS[@]}" -Ipc_headers -c pc_side/pc_d3d12.cpp -o build/pc_d3d12.o
$CXX "${CFLAGS[@]}" -Ipc_headers -c pc_side/sk_pso.cpp -o build/sk_pso.o
$CXX "${CFLAGS[@]}" -Ipc_headers -c pc_side/sk_dxil.cpp -o build/sk_dxil.o
${CC:-x86_64-w64-mingw32-gcc} -std=gnu11 -O2 -Wall -Wextra -DSK_SURVEY_OWNER='"d3d12_xs"' -c ../survey/survey.c -o build/survey.o
$CXX -shared -static-libgcc -static-libstdc++ -Wl,--exclude-all-symbols,--no-insert-timestamp,--image-base,0x180000000 build/xbox_device.o build/xbox_exports.o build/sk_fast_wait.o build/pc_d3d12.o build/sk_pso.o build/sk_dxil.o build/survey.o d3d12_xs.def -o "$OUT" -lole32 -luuid
rm -f build/sk_fast_wait.o build/sk_pso.o build/sk_dxil.o build/xbox_device.o build/xbox_exports.o build/pc_d3d12.o build/survey.o
x86_64-w64-mingw32-objdump -p "$OUT" | sed -n '/Export Table/,/^$/p'
