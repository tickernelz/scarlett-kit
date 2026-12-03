#!/usr/bin/env bash
set -euo pipefail

GDK_ZIP="${GDK_ZIP:-}"
SDK="${SDK:-}"
SDK_NUPKG="${SDK_NUPKG:-}"
PC_ONLY=0
[ "${1:-}" != --pc-only ] || PC_ONLY=1
HERE="$(cd "$(dirname "$0")/.." && pwd)"
GDK_OUT="$HERE/../evidence/gdk"
PC_OUT="$HERE/graphics/pc_headers"

usage() {
  echo "usage: GDK_ZIP=/path/2026.10-GDKX-ExtractedforBuildSystems.ZIP SDK=/path/to/Include/10.0.26100.0 tools/fetch-headers.sh" >&2
  echo "       SDK_NUPKG=/path/Microsoft.Windows.SDK.CPP.10.0.26100.9457.nupkg tools/fetch-headers.sh --pc-only" >&2
  echo "  GDK_ZIP: the GDKX 'ExtractedforBuildSystems' package from Microsoft (contains xbox/include/*.h)" >&2
  echo "  SDK:     a Windows SDK 10.0.26100 include directory holding um/ and shared/ (as xwin splat writes <dir>/sdk/include)" >&2
  echo "  SDK_NUPKG: Microsoft.Windows.SDK.CPP from nuget.org; the same 13 headers, licence inside the package" >&2
  exit 2
}

GDK_HEADERS="GameInput.h XGameRuntime.h XGameRuntimeFeature.h XGameRuntimeInit.h XGameRuntimeTypes.h acphal.h apu.h d3d12_xs.h dstorageerr.h httpClient.h xapu.h xdsp.h xdspaudio.h xg_xs.h xmem.h"
PC_HEADERS="d3d12.h d3d12sdklayers.h d3d12shader.h d3dcommon.h dxgicommon.h dxgiformat.h dxgitype.h dxgi.h dxgi1_2.h dxgi1_3.h dxgi1_4.h dxgi1_5.h dxgi1_6.h"

TMP_SDK=""
TMP_PC=""
TMP_GDK=""
cleanup() { [ -z "$TMP_SDK" ] || rm -rf "$TMP_SDK"; [ -z "$TMP_PC" ] || rm -rf "$TMP_PC"; [ -z "$TMP_GDK" ] || rm -rf "$TMP_GDK"; }
trap cleanup EXIT

if [ -z "$SDK" ] && [ -n "$SDK_NUPKG" ]; then
  [ -f "$SDK_NUPKG" ] || { echo "SDK_NUPKG not found: $SDK_NUPKG" >&2; exit 2; }
  TMP_SDK="$(mktemp -d)"
  unzip -q -o "$SDK_NUPKG" 'c/Include/*/um/*.h' 'c/Include/*/shared/*.h' -d "$TMP_SDK"
  SDK="$(find "$TMP_SDK/c/Include" -mindepth 1 -maxdepth 1 -type d | head -1)"
fi
[ -n "$SDK" ] || usage

if [ "$PC_ONLY" -eq 0 ]; then
  [ -n "$GDK_ZIP" ] || usage
  [ -f "$GDK_ZIP" ] || { echo "GDK_ZIP not found: $GDK_ZIP" >&2; exit 2; }
  TMP_GDK="$(mktemp -d)"
  listing="$(unzip -Z1 "$GDK_ZIP" | grep -E '/xbox/include/([^/]+/)*[A-Za-z0-9_]+\.h$' | grep -v '/devpctools/' || true)"
  count=0
  for h in $GDK_HEADERS; do
    entry="$(printf '%s\n' "$listing" | grep -E "/$h\$" | head -1 || true)"
    if [ -z "$entry" ]; then echo "  missing in GDK_ZIP: $h" >&2; continue; fi
    unzip -p "$GDK_ZIP" "$entry" > "$TMP_GDK/$h"; count=$((count + 1))
  done
  [ "$count" -eq 15 ] || { echo "extracted $count of 15 GDKX headers: this ZIP holds an older or incomplete include set" >&2; exit 3; }
  mkdir -p "$GDK_OUT"
  for h in $GDK_HEADERS; do
    cp "$TMP_GDK/$h" "$GDK_OUT/.$h.new"
    mv -f "$GDK_OUT/.$h.new" "$GDK_OUT/$h"
  done
  echo "GDK: extracted 15 of 15 header(s) into $GDK_OUT"
fi

TMP_PC="$(mktemp -d)"
count=0
for h in $PC_HEADERS; do
  src="$(find "$SDK" -name "$h" 2>/dev/null | head -1 || true)"
  if [ -z "$src" ]; then echo "  missing in SDK: $h" >&2; continue; fi
  cp -L "$src" "$TMP_PC/$h"; count=$((count + 1))
done
[ "$count" -eq 13 ] || { echo "copied $count of 13 PC headers: this SDK holds an older or incomplete include set" >&2; exit 3; }
for s in ID3D12Device11 D3D12_RESOURCE_STATE_RESERVED_INTERNAL_80000000; do
  grep -q "$s" "$TMP_PC/d3d12.h" || { echo "d3d12.h has no $s: the SDK is older than 10.0.26100" >&2; exit 3; }
done
grep -q D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN "$TMP_PC/d3dcommon.h" || { echo "d3dcommon.h has no D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN: the SDK is older than 10.0.26100" >&2; exit 3; }

mkdir -p "$PC_OUT"
for h in $PC_HEADERS; do
  cp "$TMP_PC/$h" "$PC_OUT/.$h.new"
  mv -f "$PC_OUT/.$h.new" "$PC_OUT/$h"
done
echo "Windows SDK: copied 13 PC header(s) into $PC_OUT"
echo "done. build with: bash graphics/build.sh (pc_side only: bash graphics/build.sh --pc-only)"
