#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: lift_table_bench_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: lift_table_bench_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
mkdir -p "$RUN_DIR"
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk tests/lift_table_bench.cpp -o "$RUN_DIR/lift_table_bench.exe" -lole32 -luuid
rm -f "$RUN_DIR/d3d12.dll" "$RUN_DIR/d3d12core.dll" "$RUN_DIR/dxgi.dll" "$RUN_DIR"/libvkd3d-*.dll "$RUN_DIR/xmem.dll" "$RUN_DIR/d3d12_xs.dll"
cp "$SHIM" "$RUN_DIR/d3d12_xs.dll"
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
for f in "$RUNTIME"/libvkd3d-*.dll; do [ -f "$f" ] && cp "$f" "$RUN_DIR/"; done
cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
export WINEPREFIX="$(cd "$RUN_DIR" && pwd)/pfx"
export WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export SK_RING=0
export XMEM_KIT_RESERVE_MB="${XMEM_KIT_RESERVE_MB:-64}"
mkdir -p "$WINEPREFIX"
cd "$RUN_DIR"
set +e
timeout "${LB_TIMEOUT:-300}" "${WINE:-wine}" ./lift_table_bench.exe > lift_table_bench.log 2>&1
status=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a '^LB: ' lift_table_bench.log || true
echo "lift_table_bench exit=$status"
[ "$status" -eq 0 ]
