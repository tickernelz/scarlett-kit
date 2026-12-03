#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: placed_structured_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir> [d3d12_xs.dll]}"
RUN_DIR="${2:?usage: placed_structured_run.sh <runtime dir> <run dir> [d3d12_xs.dll]}"
SHIM="${3:-build/d3d12_xs.dll}"
DXC="${DXC:-$PWD/../../tools/dxc/bin/dxc}"
CXX=x86_64-w64-mingw32-g++
mkdir -p "$RUN_DIR"
"$DXC" -T cs_6_0 -E main -Fo "$RUN_DIR/placed_structured_cs.dxil" tests/placed_structured_cs.hlsl
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -fno-exceptions -fno-rtti -Ipc_headers -c pc_side/pc_d3d12.cpp -o "$RUN_DIR/placed_structured_pc_d3d12.o"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes \
  -static -I../../evidence/gdk -Ixbox_side tests/placed_structured_test.cpp "$RUN_DIR/placed_structured_pc_d3d12.o" -o "$RUN_DIR/placed_structured_test.exe" -lole32 -luuid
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
timeout "${PS_TIMEOUT:-180}" "${WINE:-wine}" ./placed_structured_test.exe > placed_structured_test.log 2>&1
status=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a '^PS: ' placed_structured_test.log || true
grep -a 'scarlett-kit d3d12_xs: CreatePlacedRawShaderResourceViewX' placed_structured_test.log | sed 's/^.*OutputDebugStringA //' || true
fallback=$(grep -ac 'is rewritten as a raw view (first=6 count=16 dwords)' placed_structured_test.log || true)
shifted=$(grep -ac 'is rewritten as a raw view (first=10 count=16 dwords)' placed_structured_test.log || true)
refused=$(grep -ac 'cannot carry that offset (fmt=0 stride=16 skew=0x1a)' placed_structured_test.log || true)
countered=$(grep -ac 'CreatePlacedRawUnorderedAccessViewX: the view starts inside a placed page and its format cannot carry that offset (fmt=0 stride=16 skew=0x18)' placed_structured_test.log || true)
garbage=$(grep -ac 'CreatePlacedRawShaderResourceViewX: the view starts inside a placed page and its format cannot carry that offset (fmt=0 stride=16 skew=0x28)' placed_structured_test.log || true)
addwrap=$(grep -ac 'CreatePlacedRawShaderResourceViewX: the view starts inside a placed page and its format cannot carry that offset (fmt=0 stride=16 skew=0x20)' placed_structured_test.log || true)
bytewrap=$(grep -ac 'CreatePlacedRawShaderResourceViewX: the view starts inside a placed page and its format cannot carry that offset (fmt=0 stride=0 skew=0x20)' placed_structured_test.log || true)
echo "structured views rewritten as raw: $fallback (want 1), with FirstElement honored: $shifted (want 1)"
echo "views refused with stride/skew logged: $refused (want 1), counted UAV refused: $countered (want 1)"
echo "garbage-FirstElement view refused and not rewritten: $garbage (want 1)"
echo "wrapping FirstElement add refused and not written: $addwrap (want 1)"
echo "wrapping byte-offset add refused and not written: $bytewrap (want 1)"
echo "placed_structured_test exit=$status"
[ "$status" -eq 0 ] && [ "$fallback" -eq 1 ] && [ "$shifted" -eq 1 ] && [ "$refused" -eq 1 ] && [ "$countered" -eq 1 ] && [ "$garbage" -eq 1 ] && [ "$addwrap" -eq 1 ] && [ "$bytewrap" -eq 1 ]
