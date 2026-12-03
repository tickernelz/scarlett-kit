#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: cube_depth_alloc_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: cube_depth_alloc_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
mkdir -p "$RUN_DIR"
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk tests/cube_depth_alloc_test.cpp -o "$RUN_DIR/cube_depth_alloc_test.exe" -lole32 -luuid
rm -f "$RUN_DIR/d3d12.dll" "$RUN_DIR/d3d12core.dll" "$RUN_DIR/dxgi.dll" "$RUN_DIR"/libvkd3d-*.dll "$RUN_DIR/xmem.dll" "$RUN_DIR/xg_xs.dll" "$RUN_DIR/d3d12_xs.dll"
cp "$SHIM" "$RUN_DIR/d3d12_xs.dll"
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
for f in "$RUNTIME"/libvkd3d-*.dll; do [ -f "$f" ] && cp "$f" "$RUN_DIR/"; done
cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
cp "${XG_DLL:-../system/out/xg_xs.dll}" "$RUN_DIR/xg_xs.dll"
sha256sum "$RUN_DIR"/*.dll | sed "s#$RUN_DIR/##" > "$RUN_DIR/hashes.txt"
export WINEPREFIX="$RUN_DIR/pfx"
export WINEDEBUG="${WINEDEBUG:-+debugstr}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export VKD3D_DEBUG="${VKD3D_DEBUG:-err}"
export XMEM_KIT_RESERVE_MB="${XMEM_KIT_RESERVE_MB:-64}"
export TMPDIR="$RUN_DIR/tmp"
mkdir -p "$TMPDIR"
cd "$RUN_DIR"
set +e
timeout "${T5_TIMEOUT:-180}" "${WINE:-wine}" ./cube_depth_alloc_test.exe > cube_depth_alloc_test.log 2>&1
status=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a 'T5:\|scarlett-kit d3d12_xs\|ALLOW_UNORDERED_ACCESS\|Unhandled' cube_depth_alloc_test.log | sed 's/^.*OutputDebugStringA //' || true
echo "cube_depth_alloc_test exit=$status"
[ "$status" -eq 0 ]
