#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
CXX=x86_64-w64-mingw32-g++
OUT=build/d3d12_xs.dll
PC_ONLY=0
case "${1:-}" in
  --pc-only) PC_ONLY=1;;
  "") ;;
  *) OUT=$1;;
esac
PC_HEADERS="d3d12.h d3d12sdklayers.h d3d12shader.h d3dcommon.h dxgicommon.h dxgiformat.h dxgitype.h dxgi.h dxgi1_2.h dxgi1_3.h dxgi1_4.h dxgi1_5.h dxgi1_6.h"
missing=()
for h in $PC_HEADERS; do
  [ -f "pc_headers/$h" ] || missing+=("graphics/pc_headers/$h")
done
if [ "$PC_ONLY" -eq 0 ] && [ ! -f ../../evidence/gdk/d3d12_xs.h ]; then
  missing+=("../evidence/gdk/d3d12_xs.h")
fi
if [ ${#missing[@]} -gt 0 ]; then
  echo "graphics: missing headers: ${missing[*]}" >&2
  echo "graphics: run tools/fetch-headers.sh first (GDK_ZIP=... SDK=..., or SDK_NUPKG=... with --pc-only)" >&2
  exit 75
fi
mkdir -p build "$(dirname "$OUT")"
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes -fno-exceptions -fno-rtti)
pc_units() {
  for f in pc_d3d12 sk_pso sk_dxil; do
    $CXX "${CFLAGS[@]}" -Ipc_headers -c pc_side/$f.cpp -o build/$f.o
  done
}
if [ "$PC_ONLY" -eq 1 ]; then
  pc_units
  rm -f build/pc_d3d12.o build/sk_pso.o build/sk_dxil.o
  echo "pc_side: 3 translation units compile against pc_headers"
  exit 0
fi
python3 tools/gen_tables.py tools/slots.json xbox_side/generated >/dev/null
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -c xbox_side/xbox_device.cpp -o build/xbox_device.o
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -c xbox_side/xbox_exports.cpp -o build/xbox_exports.o
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -c xbox_side/xbox_rt.cpp -o build/xbox_rt.o
$CXX "${CFLAGS[@]}" -c xbox_side/sk_fast_wait.cpp -o build/sk_fast_wait.o
pc_units
${CC:-x86_64-w64-mingw32-gcc} -std=gnu11 -O2 -Wall -Wextra -DSK_SURVEY_OWNER='"d3d12_xs"' -c ../survey/survey.c -o build/survey.o
$CXX -shared -static-libgcc -static-libstdc++ -Wl,--exclude-all-symbols,--no-insert-timestamp,--image-base,0x180000000 build/xbox_device.o build/xbox_exports.o build/xbox_rt.o build/sk_fast_wait.o build/pc_d3d12.o build/sk_pso.o build/sk_dxil.o build/survey.o d3d12_xs.def -o "$OUT" -lole32 -luuid
rm -f build/xbox_rt.o build/sk_fast_wait.o build/sk_pso.o build/sk_dxil.o build/xbox_device.o build/xbox_exports.o build/pc_d3d12.o build/survey.o
x86_64-w64-mingw32-objdump -p "$OUT" | sed -n '/Export Table/,/^$/p'
