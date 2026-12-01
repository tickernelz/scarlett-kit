#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
CXX=x86_64-w64-mingw32-g++
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes)
VKD3D_DIR="${1:?usage: host_present_run.sh <dir with d3d12.dll d3d12core.dll dxgi.dll libvkd3d-*.dll> <run dir> [hold_ms]}"
RUN_DIR="${2:?usage: host_present_run.sh <vkd3d dir> <run dir> [hold_ms]}"
mkdir -p "$RUN_DIR"
HOLD_MS="${3:-0}"
TEST="${HP_TEST:-host_present_test}"
for f in d3d12.dll d3d12core.dll dxgi.dll; do test -f "$VKD3D_DIR/$f"; done
./build.sh build/d3d12_xs.dll >/dev/null
$CXX "${CFLAGS[@]}" -static -I../../evidence/gdk "tests/$TEST.cpp" -o "$RUN_DIR/$TEST.exe" -lole32 -luuid -luser32 -lgdi32
cp build/d3d12_xs.dll "$VKD3D_DIR"/d3d12.dll "$VKD3D_DIR"/d3d12core.dll "$VKD3D_DIR"/dxgi.dll "$RUN_DIR/"
for f in "$VKD3D_DIR"/libvkd3d-*.dll; do if [ -f "$f" ]; then cp "$f" "$RUN_DIR/"; fi; done
if [ "${XMEM_DLL:-}" = "fake" ]; then
  x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -Werror=return-type -shared -static-libgcc -Wl,--exclude-all-symbols,--no-insert-timestamp tests/xmem_fake.c -o build/xmem_fake.dll -lkernel32
  cp build/xmem_fake.dll "$RUN_DIR/xmem.dll"
else
  cp "${XMEM_DLL:-../xmem/xmem.dll}" "$RUN_DIR/xmem.dll"
fi
sha256sum "$RUN_DIR/xmem.dll" "$RUN_DIR/d3d12_xs.dll" | cut -c1-64,65- > "$RUN_DIR/hashes.txt"
export WINEPREFIX="$RUN_DIR/pfx"
WINE="${WINE:-wine64}"
export WINEDEBUG="${WINEDEBUG:-+loaddll,+debugstr}"
export VKD3D_DEBUG="${VKD3D_DEBUG:-warn}"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n'
export WINEDLLPATH="$RUN_DIR"
export XMEM_KIT_ARENA_MB="${XMEM_KIT_ARENA_MB:-64}"
export DISPLAY="${DISPLAY:-:0}"
if [ -z "${XAUTHORITY:-}" ]; then
  for pid in $(pgrep -u "$(id -u)" -x Xwayland 2>/dev/null; pgrep -u "$(id -u)" -x Xorg 2>/dev/null); do
    candidate=$(tr '\0' '\n' < "/proc/$pid/cmdline" 2>/dev/null | grep -A1 '^-auth$' | tail -n 1)
    if [ -n "$candidate" ] && [ -f "$candidate" ]; then export XAUTHORITY="$candidate"; break; fi
  done
fi
export WAYLAND_DISPLAY="${WAYLAND_DISPLAY-}"
echo "display: DISPLAY=$DISPLAY XAUTHORITY=${XAUTHORITY:-unset}"
export WINE_DRIVER="${WINE_DRIVER:-x11}"
export HP_HOLD_MS="$HOLD_MS"
export HP_FRAMES="${HP_FRAMES:-3}"
export HP_CAPTURE="${HP_CAPTURE:-$RUN_DIR/host_present_client.bmp}"
mkdir -p "$WINEPREFIX"
if [ ! -f "$WINEPREFIX/.host-present-driver-set" ]; then
  "$WINE" reg add 'HKCU\Software\Wine\Drivers' /v Graphics /t REG_SZ /d "$WINE_DRIVER" /f >/dev/null 2>&1 || true
  touch "$WINEPREFIX/.host-present-driver-set"
fi
cd "$RUN_DIR"
set +e
timeout "${HP_TIMEOUT:-60}" "$WINE" "./$TEST.exe" > "$TEST.log" 2>&1
status=$?
set -e
"$WINE" wineserver -k >/dev/null 2>&1 || true
{
  echo "## modules loaded (loaddll)"
  grep -i 'loaddll.*\(d3d12\|dxgi\|libvkd3d\|host_present\|xmem\)' "$TEST.log" | sed 's/^[0-9a-f]*://' || true
  echo
  echo "## vkd3d-proton device"
  grep -i 'vkd3d-proton:\(vkd3d_init\|d3d12_device_caps_init\|.*adapter\|.*device.*created\|.*Found device\)' "$TEST.log" | head -n 12 || true
  echo
  echo "## $TEST"
  grep -a 'HP:\|PP:\|present_path_test:\|never been rendered\|host_present_test:\|scarlett-kit\|Unhandled\|page fault\|err:' "$TEST.log" | sed 's/^.*OutputDebugStringA //' || true
  echo
  echo "## client capture"
  if [ -f host_present_client.bmp ]; then magick host_present_client.bmp -format '%wx%h colors=%k mean=%[fx:mean.r],%[fx:mean.g],%[fx:mean.b]\n' info: 2>/dev/null || convert host_present_client.bmp -format '%wx%h colors=%k mean=%[fx:mean.r],%[fx:mean.g],%[fx:mean.b]\n' info: 2>/dev/null || echo "capture present, no ImageMagick"; sha256sum host_present_client.bmp | cut -c1-64; else echo "MISSING"; fi
  echo
  rendered_warnings=$(grep -a -c 'never been rendered' "$TEST.log" || true)
  echo "$TEST exit=$status vkd3d never-rendered warnings=$rendered_warnings"
  echo
  echo "## hashes (xmem.dll, d3d12_xs.dll as run)"
  cat hashes.txt
}
[ "$status" -eq 0 ] && [ "$(grep -a -c 'never been rendered' "$TEST.log" || true)" -eq 0 ]
