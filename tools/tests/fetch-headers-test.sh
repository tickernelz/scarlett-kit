#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
fail() { echo "FAIL: $*" >&2; exit 1; }

PC_HEADERS="d3d12.h d3d12sdklayers.h d3d12shader.h d3dcommon.h dxgicommon.h dxgiformat.h dxgitype.h dxgi.h dxgi1_2.h dxgi1_3.h dxgi1_4.h dxgi1_5.h dxgi1_6.h"
GDK_HEADERS="GameInput.h XGameRuntime.h XGameRuntimeFeature.h XGameRuntimeInit.h XGameRuntimeTypes.h acphal.h apu.h d3d12_xs.h dstorageerr.h httpClient.h xapu.h xdsp.h xdspaudio.h xg_xs.h xmem.h"

mkdir -p "$TMP/repo/tools" "$TMP/repo/graphics/pc_headers"
cp "$HERE/tools/fetch-headers.sh" "$TMP/repo/tools/fetch-headers.sh"
printf 'sentinel\n' > "$TMP/keep.h"
ln -s "$TMP/keep.h" "$TMP/repo/graphics/pc_headers/d3d12.h"

mkdir -p "$TMP/old/um" "$TMP/old/shared"
for h in $PC_HEADERS; do printf 'old\n' > "$TMP/old/um/$h"; done

rc=0
SDK="$TMP/old" bash "$TMP/repo/tools/fetch-headers.sh" --pc-only || rc=$?
[ "$rc" -eq 3 ] || fail "an old SDK must exit 3, got $rc"
[ "$(cat "$TMP/keep.h")" = sentinel ] || fail "the old-SDK fetch wrote through the symlink"
[ -L "$TMP/repo/graphics/pc_headers/d3d12.h" ] || fail "the old-SDK fetch replaced the symlink"
[ -z "$(find "$TMP/repo/graphics/pc_headers" -name '*.new' -o -name 'dxgi.h' -type f)" ] || fail "the old-SDK fetch published files"

mkdir -p "$TMP/good/um" "$TMP/good/shared"
for h in $PC_HEADERS; do printf 'ID3D12Device11\nD3D12_RESOURCE_STATE_RESERVED_INTERNAL_80000000\n' > "$TMP/good/um/$h"; done
printf 'D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN\n' >> "$TMP/good/um/d3dcommon.h"

SDK="$TMP/good" bash "$TMP/repo/tools/fetch-headers.sh" --pc-only > /dev/null
[ ! -L "$TMP/repo/graphics/pc_headers/d3d12.h" ] || fail "the publish step left the symlink in place"
grep -q ID3D12Device11 "$TMP/repo/graphics/pc_headers/d3d12.h" || fail "the publish step did not write the new header"
[ "$(cat "$TMP/keep.h")" = sentinel ] || fail "the publish step wrote through the symlink"
[ "$(find "$TMP/repo/graphics/pc_headers" -type f | wc -l)" -eq 13 ] || fail "the publish step left more or fewer than 13 regular files"

echo "fetch-headers: an old SDK is refused before any write, and a symlinked destination is replaced, never written through"

mkdir -p "$TMP/gdk-src/Microsoft GDK/x/xbox/include"
for h in $GDK_HEADERS; do printf 'gdk\n' > "$TMP/gdk-src/Microsoft GDK/x/xbox/include/$h"; done
( cd "$TMP/gdk-src" && zip -qr "$TMP/gdk-full.zip" . )
rm "$TMP/gdk-src/Microsoft GDK/x/xbox/include/xmem.h"
( cd "$TMP/gdk-src" && zip -qr "$TMP/gdk-short.zip" . )

rc=0
GDK_ZIP="$TMP/gdk-short.zip" SDK="$TMP/good" bash "$TMP/repo/tools/fetch-headers.sh" || rc=$?
[ "$rc" -eq 3 ] || fail "a GDKX zip with 14 headers must exit 3, got $rc"
[ ! -d "$TMP/evidence/gdk" ] || fail "the short GDKX zip published headers"

GDK_ZIP="$TMP/gdk-full.zip" SDK="$TMP/good" bash "$TMP/repo/tools/fetch-headers.sh" > /dev/null
[ "$(find "$TMP/evidence/gdk" -type f | wc -l)" -eq 15 ] || fail "the full GDKX zip did not publish 15 headers"

echo "fetch-headers: a short GDKX zip is refused before any write, and a full one publishes 15 headers"
