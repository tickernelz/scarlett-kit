#!/usr/bin/env bash
set -euo pipefail

GDK_ZIP="${GDK_ZIP:-}"
SDK="${SDK:-}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
GDK_OUT="$HERE/../evidence/gdk"
PC_OUT="$HERE/graphics/pc_headers"
XBOX_INC="Microsoft GDK/*/xbox/include"

usage() {
  echo "usage: GDK_ZIP=/path/2026.10-GDKX-ExtractedforBuildSystems.ZIP SDK=/path/to/sdk/include tools/fetch-headers.sh" >&2
  echo "  GDK_ZIP: the GDKX 'ExtractedforBuildSystems' package from Microsoft (contains xbox/include/*.h)" >&2
  echo "  SDK:     a Windows SDK 10.0.26100 include directory holding um/ and shared/ (as xwin splat writes <dir>/sdk/include)" >&2
  exit 2
}

[ -n "$GDK_ZIP" ] || usage
[ -n "$SDK" ] || usage
[ -f "$GDK_ZIP" ] || { echo "GDK_ZIP not found: $GDK_ZIP" >&2; exit 2; }

mkdir -p "$GDK_OUT" "$PC_OUT"

GDK_HEADERS="GameInput.h XGameRuntime.h XGameRuntimeFeature.h XGameRuntimeInit.h XGameRuntimeTypes.h acphal.h apu.h d3d12_xs.h dstorageerr.h httpClient.h xapu.h xdsp.h xdspaudio.h xg_xs.h xmem.h"
PC_HEADERS="d3d12.h d3d12sdklayers.h d3d12shader.h d3dcommon.h dxgicommon.h dxgiformat.h dxgitype.h dxgi.h dxgi1_2.h dxgi1_3.h dxgi1_4.h dxgi1_5.h dxgi1_6.h"

listing="$(unzip -Z1 "$GDK_ZIP" | grep -E '/xbox/include/([^/]+/)*[A-Za-z0-9_]+\.h$' | grep -v '/devpctools/' || true)"
count=0
for h in $GDK_HEADERS; do
  entry="$(printf '%s\n' "$listing" | grep -E "/$h\$" | head -1 || true)"
  if [ -z "$entry" ]; then echo "  missing in GDK_ZIP: $h" >&2; continue; fi
  unzip -p "$GDK_ZIP" "$entry" > "$GDK_OUT/$h"; count=$((count + 1))
done
echo "GDK: extracted $count of 15 header(s) into $GDK_OUT"

for h in $PC_HEADERS; do
  src="$(find "$SDK" -name "$h" 2>/dev/null | head -1 || true)"
  if [ -z "$src" ]; then echo "  missing in SDK: $h" >&2; continue; fi
  cp -Lf "$src" "$PC_OUT/$h"; count=$((count + 1))
done
echo "Windows SDK: copied the PC headers found into $PC_OUT"
echo "done. build with: bash graphics/build.sh, then install with: tools/launcher.sh build"
