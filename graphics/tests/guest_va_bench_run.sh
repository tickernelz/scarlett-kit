#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: guest_va_bench_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: guest_va_bench_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
mkdir -p "$RUN_DIR"
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk tests/guest_va_bench.cpp -o "$RUN_DIR/guest_va_bench.exe" -lole32 -luuid
rm -f "$RUN_DIR/d3d12.dll" "$RUN_DIR/d3d12core.dll" "$RUN_DIR/dxgi.dll" "$RUN_DIR"/libvkd3d-*.dll "$RUN_DIR/xmem.dll" "$RUN_DIR/d3d12_xs.dll"
cp "$SHIM" "$RUN_DIR/d3d12_xs.dll"
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
for f in "$RUNTIME"/libvkd3d-*.dll; do [ -f "$f" ] && cp "$f" "$RUN_DIR/"; done
cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
export WINEPREFIX="$RUN_DIR/pfx"
export WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export TMPDIR="$RUN_DIR/tmp"
mkdir -p "$TMPDIR"
cd "$RUN_DIR"
timeout "${BV_TIMEOUT:-180}" "${WINE:-wine}" ./guest_va_bench.exe > guest_va_bench.log 2>&1 || true
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a 'BV:' guest_va_bench.log | sed 's/^.*OutputDebugStringA //' || true
