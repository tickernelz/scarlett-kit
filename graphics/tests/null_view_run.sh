#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: null_view_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: null_view_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
DXC="${DXC:-$PWD/../../tools/dxc/bin/dxc}"
CXX=x86_64-w64-mingw32-g++
mkdir -p "$RUN_DIR"
"$DXC" -T cs_6_0 -E main -Fo "$RUN_DIR/null_view_cs.dxil" tests/null_view_cs.hlsl
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -fno-exceptions -fno-rtti -Ipc_headers -c pc_side/pc_d3d12.cpp -o "$RUN_DIR/null_view_pc_d3d12.o"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk -Ixbox_side tests/null_view_test.cpp "$RUN_DIR/null_view_pc_d3d12.o" -o "$RUN_DIR/null_view_test.exe" -lole32 -luuid
rm -f "$RUN_DIR/d3d12.dll" "$RUN_DIR/d3d12core.dll" "$RUN_DIR/dxgi.dll" "$RUN_DIR"/libvkd3d-*.dll "$RUN_DIR/xmem.dll" "$RUN_DIR/d3d12_xs.dll"
cp "$SHIM" "$RUN_DIR/d3d12_xs.dll"
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
for f in "$RUNTIME"/libvkd3d-*.dll; do [ -f "$f" ] && cp "$f" "$RUN_DIR/"; done
cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
sha256sum "$RUN_DIR"/*.dll | sed "s#$RUN_DIR/##" > "$RUN_DIR/hashes.txt"
export WINEPREFIX="$(cd "$RUN_DIR" && pwd)/pfx"
export WINEDEBUG="${WINEDEBUG:-+debugstr}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export VKD3D_DEBUG="${VKD3D_DEBUG:-warn}"
export XMEM_KIT_RESERVE_MB="${XMEM_KIT_RESERVE_MB:-64}"
mkdir -p "$WINEPREFIX"
cd "$RUN_DIR"
set +e
timeout "${NV_TIMEOUT:-180}" "${WINE:-wine}" ./null_view_test.exe > null_view_test.log 2>&1
status=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a '^NV: ' null_view_test.log || true
grep -a 'scarlett-kit d3d12_xs: null view\|scarlett-kit d3d12_xs: CreatePlacedRaw\|scarlett-kit d3d12_xs: materialize: the location\|scarlett-kit d3d12_xs: external binding' null_view_test.log | sed 's/^.*OutputDebugStringA //' || true
written=$(grep -ac 'null view: CreatePlacedRaw' null_view_test.log || true)
null_srv=$(grep -ac 'CreatePlacedRawShaderResourceViewX location 0' null_view_test.log || true)
refused=$(grep -ac 'unfilled descriptor used' null_view_test.log || true)
negative=$(grep -ac 'CreatePlacedRawShaderResourceViewX: location=0x12345000.*NOT IN ARENA MAP, not written' null_view_test.log || true)
vkd3d_errors=$(grep -ac 'vkd3d-proton:.*\(err\|fixme\).*\(invalid\|null\|failed\)' null_view_test.log || true)
echo "null view writes logged: $written (null SRV lines: $null_srv)"
echo "unfilled descriptor used: $refused (want 0)"
echo "negative control refused a non-zero unmapped location: $negative (want 1)"
echo "vkd3d-proton descriptor complaints: $vkd3d_errors"
echo "null_view_test exit=$status"
[ "$status" -eq 0 ] && [ "$refused" -eq 0 ] && [ "$written" -ge 2 ] && [ "$null_srv" -ge 1 ] && [ "$negative" -ge 1 ]
