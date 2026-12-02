#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CARGO=${CARGO:-cargo}
RUST_TOOLCHAIN=${RUST_TOOLCHAIN:-1.98.1}
CC=${CC:-x86_64-w64-mingw32-gcc}
OBJDUMP=${OBJDUMP:-x86_64-w64-mingw32-objdump}
TARGET=x86_64-pc-windows-gnu
OUT=$(cd .. && pwd)/out
CARGO_HOME_DIR=${CARGO_HOME:-$HOME/.cargo}
mkdir -p "$OUT"
RUSTFLAGS="--remap-path-prefix=$PWD=tuxbox --remap-path-prefix=$CARGO_HOME_DIR=cargo" \
  "$CARGO" "+$RUST_TOOLCHAIN" build -q -p tuxbox-xg --target "$TARGET" --release --locked --target-dir "$OUT/cargo"
(cd .. && "$CC" -shared -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup -Wl,--no-insert-timestamp -s -o out/xg_xs.dll xg_xs.def \
  "$OUT/cargo/$TARGET/release/libtuxbox_xg.a" -lntdll -luserenv -lws2_32 -lbcrypt)
exports=$("$OBJDUMP" -p "$OUT/xg_xs.dll" | sed -n '/\[Ordinal\/Name Pointer\] Table/,/^$/p' | awk '/^[[:space:]]*\[ *[0-9]+\] /{print $NF}' | sort)
[ "$exports" = "$(printf '%s\n' XGCreateTextureComputer XGSuggestSwizzleMode)" ] || { echo "BUILD GATE: xg_xs.dll exports differ from the 2 imported names" >&2; echo "$exports" >&2; exit 3; }
echo "build ok: 2 exports, sha256 $(sha256sum "$OUT/xg_xs.dll" | cut -c1-64)"
