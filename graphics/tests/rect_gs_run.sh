#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUNTIME="${1:?usage: rect_gs_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll> <run dir>}"
RUN_DIR="${2:?usage: rect_gs_run.sh <runtime dir> <run dir>}"
DXC="${DXC:-$PWD/../../tools/dxc/bin/dxc}"
CXX=x86_64-w64-mingw32-g++
mkdir -p "$RUN_DIR"
printf 'struct VSOut { float4 pos : SV_Position; float4 color : TEXCOORD0; };\nVSOut main(float2 p : POSITION) { VSOut o; o.pos = float4(p, 0, 1); o.color = float4(p * 0.5 + 0.5, 0, 1); return o; }\n' > "$RUN_DIR/rect_vs.hlsl"
printf 'float4 main(float4 pos : SV_Position, float4 color : TEXCOORD0) : SV_Target { return color; }\n' > "$RUN_DIR/rect_ps.hlsl"
"$DXC" -T vs_6_0 -E main -Fo "$RUN_DIR/rect_vs.dxil" "$RUN_DIR/rect_vs.hlsl" >/dev/null
"$DXC" -T ps_6_0 -E main -Fo "$RUN_DIR/rect_ps.dxil" "$RUN_DIR/rect_ps.hlsl" >/dev/null
python3 -c 'import sys; sys.path.insert(0, "tools"); import rect_gs; open(sys.argv[3], "wb").write(rect_gs.compile_gs(sys.argv[1], open(sys.argv[2], "rb").read()))' \
  "$DXC" "$RUN_DIR/rect_vs.dxil" "$RUN_DIR/rect_gs.dxil"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-missing-field-initializers \
  -static -Ipc_headers tests/rect_gs_test.cpp -o "$RUN_DIR/rect_gs_test.exe" -ld3d12 -lole32 -luuid
cp "$RUNTIME"/d3d12.dll "$RUNTIME"/d3d12core.dll "$RUNTIME"/dxgi.dll "$RUN_DIR/"
for f in "$RUNTIME"/libvkd3d-*.dll; do [ -f "$f" ] && cp "$f" "$RUN_DIR/"; done
export WINEPREFIX="$(cd "$RUN_DIR" && pwd)/pfx"
export WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export VKD3D_DEBUG="${VKD3D_DEBUG:-warn}"
mkdir -p "$WINEPREFIX"
cd "$RUN_DIR"
set +e
timeout "${RG_TIMEOUT:-180}" "${WINE:-wine}" ./rect_gs_test.exe rect_vs.dxil rect_ps.dxil rect_gs.dxil > rect_gs_test.log 2>&1
status=$?
timeout "${RG_TIMEOUT:-180}" "${WINE:-wine}" ./rect_gs_test.exe rect_vs.dxil rect_ps.dxil rect_gs.dxil cull-back > rect_gs_cull_back.log 2>&1
cull=$?
timeout "${RG_TIMEOUT:-180}" "${WINE:-wine}" ./rect_gs_test.exe rect_vs.dxil rect_ps.dxil - > rect_gs_negative.log 2>&1
negative=$?
set -e
"${WINE:-wine}" wineserver -k >/dev/null 2>&1 || true
grep -a '^RG: ' rect_gs_test.log || true
grep -a '^RG: ' rect_gs_cull_back.log | sed 's/^/back-face culling: /' || true
grep -a '^RG: ' rect_gs_negative.log | sed 's/^/negative control (no GS): /' || true
echo "rect_gs_test exit=$status (want 0), cull-back exit=$cull (want 0), negative control exit=$negative (want 1)"
[ "$status" -eq 0 ] && [ "$cull" -eq 0 ] && [ "$negative" -eq 1 ]
