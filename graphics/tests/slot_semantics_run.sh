#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: slot_semantics_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: slot_semantics_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
mkdir -p "$RUN_DIR"
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk tests/slot_semantics_test.cpp -o "$RUN_DIR/slot_semantics_test.exe" -lole32 -luuid
cp "$SHIM" "$RUN_DIR/d3d12_xs.dll"
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
sha256sum "$RUN_DIR"/*.dll | sed "s#$RUN_DIR/##" > "$RUN_DIR/hashes.txt"
export WINEPREFIX="$RUN_DIR/pfx"
export WINEDEBUG="${WINEDEBUG:-+debugstr}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export VKD3D_DEBUG="${VKD3D_DEBUG:-warn}"
export XMEM_KIT_ARENA_MB="${XMEM_KIT_ARENA_MB:-64}"
cd "$RUN_DIR"
set +e
timeout "${SS_TIMEOUT:-120}" "${WINE:-wine}" ./slot_semantics_test.exe > slot_semantics_test.log 2>&1
status=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a 'SS:\|scarlett-kit d3d12_xs: \(Barrier\|label\|Wait64\|Write\|ExecuteCommandLists2X\|enhanced\)\|enhanced barriers\|err:\|Unhandled' slot_semantics_test.log | sed 's/^.*OutputDebugStringA //' || true
echo "slot_semantics_test exit=$status"
[ "$status" -eq 0 ]
