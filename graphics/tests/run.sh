#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT=$(pwd)
CXX=x86_64-w64-mingw32-g++
DXC="${DXC:-$PWD/../../tools/dxc/bin/dxc}"
CFLAGS=(-std=c++17 -O2 -Wall -Wextra -Werror=return-type -Wno-unknown-pragmas -Wno-unused-parameter -Wno-cast-function-type -Wno-invalid-offsetof -Wno-attributes)
PROTON_FILES="${1:-}"
PROTON_ROOT="${2:-}"
RACE_REPEAT="${SK_RACE_REPEAT:-120}"
case "$RACE_REPEAT" in
  *[!0-9]*) echo "SK_RACE_REPEAT must be a positive integer, got '$RACE_REPEAT'" >&2; exit 2 ;;
esac
if [ ${#RACE_REPEAT} -gt 6 ]; then
  echo "SK_RACE_REPEAT must have at most 6 digits, got '$SK_RACE_REPEAT'" >&2
  exit 2
fi
RACE_REPEAT=$((10#$RACE_REPEAT))
if [ "$RACE_REPEAT" -lt 1 ]; then
  echo "SK_RACE_REPEAT must be at least 1, got '$SK_RACE_REPEAT'" >&2
  exit 2
fi
./build.sh build/d3d12_xs.dll >/dev/null

grep -q 'sk_pso_resolve_payloads' xbox_side/pipeline_state.inc
grep -q 'sk_pso_resolve.h' xbox_side/xbox_device.cpp
grep -q 'sk_perf_list_slot(83, 1,' xbox_side/generated/sk_tables.inc
grep -q 'sk_perf_list_slot(123, 0,' xbox_side/generated/sk_tables.inc
if grep -n 'stream + sub.payload_offset' xbox_side/pipeline_state.inc | grep -v 'sub.offset' >/dev/null; then
  echo "pipeline_state.inc resolves payloads without the subobject offset" >&2
  exit 1
fi

$CXX "${CFLAGS[@]}" -I../../evidence/gdk tests/slot_order_test.cpp -o build/slot_order_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -static tests/perf_counters_test.cpp -o build/perf_counters_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I../../evidence/gdk tests/fence1_slot_test.cpp -o build/fence1_slot_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I../../evidence/gdk tests/fence_hotpath_bench.cpp -o build/fence_hotpath_bench.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" tests/cpu_shim_test.cpp -o build/cpu_shim_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I. tests/fast_wait_test.cpp xbox_side/sk_fast_wait.cpp -o build/fast_wait_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I. -DSK_FAST_WAIT_NOOP tests/fast_wait_test.cpp xbox_side/sk_fast_wait.cpp -o build/fast_wait_test_noop.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I. -DSK_FAST_WAIT_LEGACY -DSK_FAST_WAIT_NO_CTXFIX tests/fast_wait_test.cpp xbox_side/sk_fast_wait.cpp -o build/fast_wait_test_legacy.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I. -DSK_FAST_WAIT_LATE_PUBLISH tests/fast_wait_test.cpp xbox_side/sk_fast_wait.cpp -o build/fast_wait_test_latepublish.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -Ixbox_side tests/page_mapping_test.cpp -o build/page_mapping_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -I../../evidence/gdk -Ixbox_side -DSK_PAGE_MAPPING_STUB tests/page_mapping_test.cpp -o build/page_mapping_test_stub.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -fno-exceptions -fno-rtti -Ipc_headers -c pc_side/pc_d3d12.cpp -o build/abi_probe_pc_d3d12.o
$CXX "${CFLAGS[@]}" -Ipc_headers tests/abi_probe.cpp build/abi_probe_pc_d3d12.o -o build/abi_probe.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/flag_translation_test.cpp build/abi_probe_pc_d3d12.o -o build/flag_translation_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/rs_lift_bindings_test.cpp build/abi_probe_pc_d3d12.o -o build/rs_lift_bindings_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/pso_translate_test.cpp pc_side/sk_pso.cpp -o build/pso_translate_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/pso_resolve_test.cpp -o build/pso_resolve_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/dxil_race_test.cpp pc_side/sk_dxil.cpp -o build/dxil_race_test.exe -lole32 -luuid
$CXX "${CFLAGS[@]}" -Ipc_headers tests/pso_build_test.cpp pc_side/sk_pso.cpp pc_side/sk_dxil.cpp build/abi_probe_pc_d3d12.o -o build/pso_build_test.exe -ld3d12 -lole32 -luuid
if [ -z "$PROTON_FILES" ]; then
  echo "no Proton files dir given; built build/slot_order_test.exe and build/abi_probe.exe, not run"
  exit 0
fi
VK3D="$PROTON_FILES/lib/wine/vkd3d-proton/x86_64-windows"
VKLIB="$PROTON_FILES/lib/vkd3d/x86_64-windows"
DXVK="$PROTON_FILES/lib/wine/dxvk/x86_64-windows"
for f in "$VK3D/d3d12.dll" "$VK3D/d3d12core.dll" "$VKLIB/libvkd3d-1.dll" "$VKLIB/libvkd3d-shader-1.dll" "$VKLIB/libvkd3d-utils-1.dll" "$DXVK/dxgi.dll"; do
  test -f "$f"
done
if [ -n "$PROTON_ROOT" ]; then
  export PATH="$PROTON_ROOT/files/bin:$PATH"
  export LD_LIBRARY_PATH="$PROTON_ROOT/files/lib:$PROTON_ROOT/files/lib64:${LD_LIBRARY_PATH:-}"
  WINE="$PROTON_ROOT/files/bin/wine"
  WINESERVER="$PROTON_ROOT/files/bin/wineserver"
else
  WINE=wine64
  WINESERVER=wineserver
fi
sk_kill_wineserver() {
  WINEPREFIX="$WINEPREFIX" timeout 15 "$WINESERVER" -k >/dev/null 2>&1 || true
}
DEFAULT_WINEPREFIX=0
if [ -z "${WINEPREFIX:-}" ]; then
  DEFAULT_WINEPREFIX=1
  WINEPREFIX="$PWD/build/run/pfx"
  sk_kill_wineserver
fi
rm -rf build/run
mkdir -p build/run
cp build/page_mapping_test.exe build/page_mapping_test_stub.exe build/d3d12_xs.dll build/perf_counters_test.exe build/slot_order_test.exe build/fence1_slot_test.exe build/fence_hotpath_bench.exe build/cpu_shim_test.exe build/fast_wait_test.exe build/fast_wait_test_noop.exe build/fast_wait_test_legacy.exe build/fast_wait_test_latepublish.exe build/abi_probe.exe build/flag_translation_test.exe build/rs_lift_bindings_test.exe ../xmem/xmem.dll build/pso_translate_test.exe build/pso_resolve_test.exe build/dxil_race_test.exe "$VK3D/d3d12.dll" "$VK3D/d3d12core.dll" "$VKLIB"/libvkd3d-*.dll "$DXVK/dxgi.dll" build/run/
export WINEPREFIX="${WINEPREFIX:-$PWD/build/run/pfx}"
export WINEDEBUG="+loaddll,+debugstr"
export WINEDLLOVERRIDES='d3d12=n;d3d12core=n;dxgi=n;dxvk_d3d10core=n;d3d11=n;d3d10core=n;d3d9=n;winex11.drv=y'
export WINEDLLPATH="$VK3D:$VKLIB:$DXVK:$PROTON_FILES/lib/wine"
export XMEM_KIT_ARENA_MB="${XMEM_KIT_ARENA_MB:-64}"
sk_wine() {
  local rc=0
  timeout --kill-after=10s 300 "$WINE" "$@" || rc=$?
  if [ "$rc" -eq 124 ] || [ "$rc" -eq 137 ]; then
    sk_kill_wineserver
  fi
  return "$rc"
}
mkdir -p "$WINEPREFIX"
cd build/run
set +e
sk_wine ./abi_probe.exe > abi_probe.log 2>&1
abi_status=$?
mkdir -p csfixture dxil
timeout 300 python3 "$ROOT/tests/compute_pso_fixture.py" "$PWD/csfixture/blob-1-cs.dxbc" "$PWD/dxil" --dxc "$DXC" > compute_pso_fixture.log 2>&1
compute_fixture_status=$?
SK_COMPUTE_SOURCE='csfixture\blob-1-cs.dxbc' sk_wine ./perf_counters_test.exe > perf_counters_test.log 2>&1
perf_status=$?
sk_wine ./slot_order_test.exe > slot_order_test.log 2>&1
status=$?
sk_wine ./fence1_slot_test.exe > fence1_slot_test.log 2>&1
fence_status=$?
sk_wine ./fence_hotpath_bench.exe > fence_hotpath_bench.log 2>&1
bench_status=$?
sk_wine ./cpu_shim_test.exe > cpu_shim_test.log 2>&1
cpu_status=$?
sk_wine ./page_mapping_test.exe > page_mapping_test.log 2>&1
page_mapping_status=$?
sk_wine ./page_mapping_test_stub.exe > page_mapping_test_stub.log 2>&1
page_mapping_stub_status=$?
sk_wine ./fast_wait_test.exe > fast_wait_test.log 2>&1
fast_wait_status=$?
sk_wine ./fast_wait_test.exe --stress 300 > fast_wait_stress.log 2>&1
fast_wait_stress_status=$?
sk_wine ./fast_wait_test_noop.exe > fast_wait_test_noop.log 2>&1
fast_wait_noop_status=$?
sk_wine ./fast_wait_test_legacy.exe --stress 300 > fast_wait_legacy.log 2>&1
fast_wait_legacy_status=$?
sk_wine ./fast_wait_test_latepublish.exe --stress 1000 > fast_wait_latepublish.log 2>&1
fast_wait_latepublish_status=$?
sk_wine ./flag_translation_test.exe > flag_translation_test.log 2>&1
flag_status=$?
"$DXC" -T cs_6_0 -E main -Fo rs_lift_bindings_cs.dxil "$ROOT/tests/rs_lift_bindings_cs.hlsl" > rs_lift_bindings_test.log 2>&1 && sk_wine ./rs_lift_bindings_test.exe rs_lift_bindings_cs.dxil >> rs_lift_bindings_test.log 2>&1
rs_lift_status=$?
TEST_DATA="$ROOT/tests/data/probes"
DATA_DIR="${SK_TEST_DATA:-$TEST_DATA}"
DATA="Z:$(printf '%s' "$DATA_DIR" | tr '/' '\\')"
sk_wine ./pso_translate_test.exe "$DATA" > pso_translate_test.log 2>&1
pso_translate_status=$?
sk_wine ./pso_resolve_test.exe "$DATA\stream-1.bin" "$DATA\stream-9.bin" > pso_resolve_test.log 2>&1
pso_resolve_status=$?
mkdir -p dxilcache
timeout 600 python3 "$ROOT/tools/dxil_cache.py" "$DATA_DIR" "$PWD/dxilcache" > dxil_cache.log 2>&1
dxil_cache_status=$?
dxil_race_status=0
dxil_race_iteration=0
for race_run in $(seq 1 "$RACE_REPEAT"); do
  sk_wine ./dxil_race_test.exe "Z:$(printf '%s' "$PWD/dxilcache" | tr '/' '\\')" "$DATA\blob-1-vs.dxbc" > dxil_race_test.log 2>&1
  dxil_race_status=$?
  dxil_race_iteration=$race_run
  if [ "$dxil_race_status" -ne 0 ]; then
    cp dxil_race_test.log dxil_race_test.fail.log
    break
  fi
done
if [ "$DEFAULT_WINEPREFIX" -eq 1 ]; then
  sk_kill_wineserver
fi
set -e
inline_rva_status=0
grep -qE 'cpu shim: monitorx emulated target=0x[0-9a-f]+ cell=[^ ]+ rva=0x[0-9a-f]*[1-9a-f][0-9a-f]* \[caller rva 0x[0-9a-f]*[1-9a-f][0-9a-f]*\] count=1' cpu_shim_test.log || inline_rva_status=1
{
  echo "## modules loaded (loaddll)"
  grep -i 'loaddll.*\(d3d12\|dxgi\|libvkd3d\|abi_probe\|slot_order\)' slot_order_test.log | sed 's/^[0-9a-f]*://' || true
  echo
  echo "## abi_probe (pc_side direct vs shim)"
  grep -i 'hr=\|hidden-pointer\|desc\|luid\|abi_probe\|vkd3d-proton:\|pc: ' abi_probe.log || true
  echo
  echo "## perf_counters_test (counter totals, emitter line, ns/call)"
  grep -E 'PF: (cost|failures|log perf|FAIL)' perf_counters_test.log || true
  echo
  echo "## slot_order_test"
  grep -i 'hr=\|FAIL\|failure\|increment\|GetDesc\|after inline\|Close after\|scarlett-kit\|page fault\|Unhandled\|vkd3d-proton:\|arena\|xmem\|readback\|fence completed\|TimestampFrequency\|stage-b' slot_order_test.log | sed 's/^.*OutputDebugStringA //' || true
  echo
  echo "## fence1_slot_test (ID3D12Fence1 slot 12 = GetGpuAddressX on a real fence)"
  grep -E 'CreateFence|GetGpuAddressX|FAIL|failure|page fault|Unhandled' fence1_slot_test.log || true
  echo
  echo "## fence_hotpath_bench (ns/call)"
  grep -E '^bench ' fence_hotpath_bench.log || true
  echo
  echo "## cpu_shim_test (monitorx/mwaitx emitted by the DLL's vectored handler)"
  grep -E 'monitorx|mwaitx|cpu shim|FAIL|PASS|failure' cpu_shim_test.log | sed 's/^.*OutputDebugStringA //' || true
  echo "inline caller rva present: $([ "$inline_rva_status" -eq 0 ] && echo yes || echo NO)"
  echo
  echo "## page_mapping_test (CONSTANT/INCREMENTING/NULL/SKIP, commit of a reserved destination, readback; the stub control must fail)"
  grep -E 'P9:|P9 RESULT' page_mapping_test.log || true
  grep -E 'P9 RESULT' page_mapping_test_stub.log || true
  echo
  echo "## fast_wait_test (change before, change after, timeout, cap; the negative control must fail)"
  grep -E 'PASS|FAIL|failure|tsc=' fast_wait_test.log || true
  echo "patch stress: $(grep -E 'patch stress' fast_wait_stress.log || echo NO OUTPUT) exit=$fast_wait_stress_status"
  echo "fast wait negative control exit=$fast_wait_noop_status (must be non-zero)"
  grep -E 'FAIL|failure' fast_wait_test_noop.log || true
  echo "legacy installer control exit=$fast_wait_legacy_status (must be non-zero)"
  grep -E 'patch stress|illegal instruction|Unhandled' fast_wait_legacy.log | head -2 || true
  echo "late-publish control exit=$fast_wait_latepublish_status (must be non-zero)"
  grep -E 'patch stress|page fault|Unhandled' fast_wait_latepublish.log | head -2 || true
  echo
  echo "## dxil_cache (offline lift and dxc on the probe blobs)"
  grep -E '^(ok|skip|dxc|written)' dxil_cache.log || true
  echo
  echo "## flag_translation_test (D32 DS+UAV and colour RT+DS through every create path)"
  grep -E '^create_|^committed|^placed|^reserved|^RESULT' flag_translation_test.log || true
  echo
  echo "## rs_lift_bindings_test (lifted g_mem t0 / g_out u0 against root signatures that lack them)"
  grep -E '^case |^RESULT' rs_lift_bindings_test.log || true
  echo
  echo "page_mapping_test exit=$page_mapping_status stub exit=$page_mapping_stub_status (control must be non-zero)"
  echo "abi_probe exit=$abi_status perf_counters_test exit=$perf_status slot_order_test exit=$status compute_pso_fixture exit=$compute_fixture_status flag_translation_test exit=$flag_status rs_lift_bindings_test exit=$rs_lift_status fence1_slot_test exit=$fence_status fence_hotpath_bench exit=$bench_status cpu_shim_test exit=$cpu_status inline_rva_status=$inline_rva_status fast_wait_test exit=$fast_wait_status fast_wait_stress exit=$fast_wait_stress_status fast_wait_noop exit=$fast_wait_noop_status fast_wait_legacy exit=$fast_wait_legacy_status fast_wait_latepublish exit=$fast_wait_latepublish_status"
  echo "dxil_cache exit=$dxil_cache_status pso_translate_test exit=$pso_translate_status pso_resolve_test exit=$pso_resolve_status dxil_race_test exit=$dxil_race_status (run $dxil_race_iteration of $RACE_REPEAT)"
  [ "$dxil_race_status" -eq 0 ] || grep -E 'ok |FAIL|bad|poison|threads' dxil_race_test.fail.log | sed 's/^.*OutputDebugStringA //' || true
}
[ "$abi_status" -eq 0 ] && [ "$perf_status" -eq 0 ] && [ "$status" -eq 0 ] && [ "$compute_fixture_status" -eq 0 ] && [ "$flag_status" -eq 0 ] && [ "$rs_lift_status" -eq 0 ] && [ "$fence_status" -eq 0 ] && [ "$bench_status" -eq 0 ] && [ "$cpu_status" -eq 0 ] && [ "$page_mapping_status" -eq 0 ] && [ "$page_mapping_stub_status" -ne 0 ] && [ "$inline_rva_status" -eq 0 ] && [ "$fast_wait_status" -eq 0 ] && [ "$fast_wait_stress_status" -eq 0 ] && [ "$fast_wait_noop_status" -ne 0 ] && [ "$fast_wait_legacy_status" -ne 0 ] && [ "$fast_wait_latepublish_status" -ne 0 ] && [ "$pso_translate_status" -eq 0 ] && [ "$pso_resolve_status" -eq 0 ] && [ "$dxil_cache_status" -eq 0 ] && [ "$dxil_race_status" -eq 0 ] && [ "$dxil_race_iteration" -ge 1 ]
