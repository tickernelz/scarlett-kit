#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CC=x86_64-w64-mingw32-gcc
OBJDUMP=x86_64-w64-mingw32-objdump
MARKER="bookkeeping plus the XSystem API (console id, sandbox id)"
rm -f xgameruntime.dll test/xgameruntime_kit_test.exe
"$CC" -std=gnu11 -O2 -Wall -Wextra -Werror -shared -static-libgcc -Wl,--enable-stdcall-fixup -Wl,-s -Wl,--no-insert-timestamp \
  xgameruntime.c xgameruntime.def -o xgameruntime.dll -lkernel32
"$CC" -std=gnu11 -O2 -Wall -Wextra -Werror -o test/xgameruntime_kit_test.exe test/xgameruntime_kit_test.c
"$OBJDUMP" -p xgameruntime.dll > objdump-p.txt
sed -n '/\[Ordinal\/Name Pointer\] Table/,/^$/p' objdump-p.txt | awk '/^[[:space:]]*\[ *[0-9]+\] /{print $NF}' | sort > exports.txt
grep "DLL Name" objdump-p.txt > imports.txt
file xgameruntime.dll > file.txt
sha256sum xgameruntime.dll >> file.txt
grep -qF "$MARKER" <(strings -n 8 xgameruntime.dll) || { echo "BUILD GATE: marker string missing from xgameruntime.dll" >&2; exit 2; }
diff <(printf '%s\n' DllCanUnloadNow InitializeApiImpl InitializeApiImplEx InitializeApiImplEx2 QueryApiImpl UninitializeApiImpl XErrorReport) exports.txt > /dev/null || { echo "BUILD GATE: export set differs from the 7 names" >&2; cat exports.txt >&2; exit 3; }
echo "build ok: $(wc -l < exports.txt) exports, sha256 $(cut -c1-16 < <(sha256sum xgameruntime.dll))"
