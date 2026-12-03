#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=x86_64-w64-mingw32-g++
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes)
RUNTIME_DIR="${1:?usage: rt_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> [base d3d12_xs.dll] [run dir]}"
BASE_SHIM="${2:-}"
RUN_DIR="${3:-build/rt-run}"
DXC="${DXC:-../../tools/dxc/bin/dxc}"
WINE="${WINE:-wine}"
for f in d3d12.dll d3d12core.dll dxgi.dll; do test -f "$RUNTIME_DIR/$f"; done
test -x "$DXC"

./build.sh build/d3d12_xs.dll >/dev/null
( cd ../system && CXX=clang-cl make out/XboxBvhBuilder.dll >/dev/null )
rm -rf build/bvh-base && mkdir -p build/bvh-base
git -C . show HEAD:system/XboxBvhBuilder.cpp > build/bvh-base/XboxBvhBuilder.cpp
git -C . show HEAD:system/graphics_bvh_types.h > build/bvh-base/graphics_bvh_types.h
git -C . show HEAD:system/XboxBvhBuilder.def > build/bvh-base/XboxBvhBuilder.def
( cd build/bvh-base && clang-cl /O2 /W3 /std:c++17 /EHs-c- /GR- /GS- /D_WIN32_WINNT=0x0A00 /imsvc /usr/x86_64-w64-mingw32/sys-root/mingw/include -c XboxBvhBuilder.cpp -FoXboxBvhBuilder.o &&
  lld-link /dll /noentry /nodefaultlib /timestamp:0 /out:XboxBvhBuilder.dll /def:XboxBvhBuilder.def XboxBvhBuilder.o /libpath:/usr/x86_64-w64-mingw32/sys-root/mingw/lib libkernel32.a )
"$DXC" -T cs_6_5 -E main -Fo build/rt_query.dxil tests/rt_query.hlsl
$CXX "${CFLAGS[@]}" -static -I../../evidence/gdk tests/rt_shim_test.cpp -o build/rt_shim_test.exe -lole32 -luuid -luser32
$CXX "${CFLAGS[@]}" -static -I../../evidence/gdk tests/slot_order_test.cpp -o build/slot_order_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -static -Ipc_headers tests/rt_query_test.cpp -o build/rt_query_test.exe -lole32 -luuid

stage() {
  local shim=$1 dir=$2 BVH_DLL=$3
  rm -rf "$dir"
  mkdir -p "$dir"
  dir=$(cd "$dir" && pwd)
  cp "$shim" "$dir/d3d12_xs.dll"
  cp ../xmem/xmem.dll "$dir/"
  cp build/rt_shim_test.exe build/rt_query_test.exe build/slot_order_test.exe build/rt_query.dxil "$dir/"
  cp "$BVH_DLL" "$dir/XboxBvhBuilder.dll"
  cp "$RUNTIME_DIR"/d3d12.dll "$RUNTIME_DIR"/d3d12core.dll "$RUNTIME_DIR"/dxgi.dll "$dir/"
}

run_exe() {
  local dir exe=$2
  dir=$(cd "$1" && pwd)
  shift 2
  ( cd "$dir" && WINEPREFIX="$dir/pfx" WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n;winedbg.exe=d' WINEDLLPATH="$dir" \
      WINEDEBUG="${WINEDEBUG:--all}" XMEM_KIT_ARENA_MB="${XMEM_KIT_ARENA_MB:-64}" timeout 300 "$WINE" "./$exe" "$@" 2>&1 )
}

stage build/d3d12_xs.dll "$RUN_DIR/fixed" ../system/out/XboxBvhBuilder.dll
echo "## fixed shim: $(sha256sum "$RUN_DIR/fixed/d3d12_xs.dll" | cut -c1-16)"
set +e
run_exe "$RUN_DIR/fixed" rt_query_test.exe rt_query.dxil > "$RUN_DIR/fixed/rt_query.log"; rq=$?
run_exe "$RUN_DIR/fixed" rt_shim_test.exe > "$RUN_DIR/fixed/rt_shim.log"; rs=$?
run_exe "$RUN_DIR/fixed" slot_order_test.exe > "$RUN_DIR/fixed/slot_order.log"; so=$?
set -e
grep -E '^RQ: ' "$RUN_DIR/fixed/rt_query.log" | tail -4
grep -E '^RT: ' "$RUN_DIR/fixed/rt_shim.log" | tail -4
{ grep -cE '^FAIL ' "$RUN_DIR/fixed/slot_order.log" || true; } | sed 's/^/slot_order FAIL lines: /'
echo "fixed exit: rt_query=$rq rt_shim=$rs slot_order(informational)=$so"

bso=-1
if [ -n "$BASE_SHIM" ]; then
  stage "$BASE_SHIM" "$RUN_DIR/base" build/bvh-base/XboxBvhBuilder.dll
  echo "## base shim: $(sha256sum "$RUN_DIR/base/d3d12_xs.dll" | cut -c1-16)"
  set +e
  run_exe "$RUN_DIR/base" rt_shim_test.exe > "$RUN_DIR/base/rt_shim.log"; brs=$?
  run_exe "$RUN_DIR/base" slot_order_test.exe > "$RUN_DIR/base/slot_order.log"; bso=$?
  set -e
  grep -E '^RT: |slot 102|unimplemented' "$RUN_DIR/base/rt_shim.log" | tail -4
  { grep -cE '^FAIL ' "$RUN_DIR/base/slot_order.log" || true; } | sed 's/^/base slot_order FAIL lines: /'
  echo "base exit: rt_shim=$brs slot_order(informational)=$bso"
fi

echo "slot_order exit (informational): fixed=$so base=$bso"
[ "$rq" -eq 0 ] && [ "$rs" -eq 0 ]
