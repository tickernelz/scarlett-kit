#!/bin/bash
set -uo pipefail
here=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
launcher="$here/../launcher.sh"
T=$(mktemp -d "${TMPDIR:-/tmp}/launcher-test.XXXXXX")
cleanup() {
  [ -f "$T/daemon.pid" ] && kill "$(cat "$T/daemon.pid")" 2>/dev/null
  rm -rf "$T"
}
trap cleanup EXIT
fails=0
ok() { if [ "$1" -eq 0 ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }
sha8() { sha256sum "$1" | cut -c1-8; }

mkdir -p "$T/game" "$T/kit/graphics/build" "$T/kit/system/first-party" "$T/kit/system/out" "$T/up" "$T/bin"
printf 'int main(void) { return 0; }\n' | x86_64-w64-mingw32-gcc -x c - -o "$T/game/game.exe" || { echo "FAIL x86_64-w64-mingw32-gcc is needed for the fake game exe"; exit 1; }
for d in XboxBvhBuilder.dll amd_fidelityfx_loader_xbox.dll title.dll; do printf '%s\n' "$d" > "$T/game/$d"; done
for d in d3d12.dll d3d12core.dll dxgi.dll; do printf 'upstream %s\n' "$d" > "$T/up/$d"; done
printf 'kit build one\n' > "$T/kit/graphics/build/d3d12_xs.dll"
printf 'graphics/build/\n
first-party/\ngameinput/GameInput.dll\ndstorage/out/\n' > "$T/kit/.gitignore"
mkdir -p "$T/kit/gameinput" "$T/kit/dstorage/out"
printf 'int gi;\n' > "$T/kit/gameinput/gameinput_kit.cpp"
printf 'real gameinput\n' > "$T/kit/gameinput/GameInput.dll"
touch -d @2000000000 "$T/kit/gameinput/gameinput_kit.cpp" "$T/kit/gameinput/GameInput.dll"
printf 'int dx;\n' > "$T/kit/dstorage/XCRDAPI.c"
printf 'real xcrdapi\n' > "$T/kit/dstorage/out/XCRDAPI.dll"
touch -d @2000000000 "$T/kit/dstorage/XCRDAPI.c" "$T/kit/dstorage/out/XCRDAPI.dll"
printf 'int x;\n' > "$T/kit/graphics/src.c"
printf 'stale one\n' > "$T/kit/system/first-party/xg_xs.dll"
printf 'fresh two\n' > "$T/kit/system/out/xg_xs.dll"
printf 'stale chad\n' > "$T/kit/system/out/chad.dll"
printf 'int w;\n' > "$T/kit/system/chad_src.c"
touch -d @2000000000 "$T/kit/system/out/chad.dll"
touch -d @2000000000 "$T/kit/system/chad_src.c"
touch -d @2000000000 "$T/kit/system/out/xg_xs.dll"
touch -d @1500000000 "$T/kit/system/first-party/xg_xs.dll"
printf 'int z;\n' > "$T/kit/system/out/other.c"
printf 'kit build two\n' > "$T/two.dll"
: > "$T/imports.txt"
: > "$T/xauth"
printf '%s\n' '#!/bin/sh' 'exit 0' > "$T/bin/xdpyinfo"
cat > "$T/bin/fakewine" <<'EOF'
#!/bin/bash
[ "$1" = wineboot ] && exit 0
[ -n "${FAKE_SWAP:-}" ] && cp -f "$FAKE_SWAP" d3d12_xs.dll
if [ -n "${FAKE_DAEMON:-}" ]; then sleep 30 </dev/null >/dev/null 2>&1 & echo $! > "$FAKE_DAEMON"; fi
[ -n "${FAKE_READY:-}" ] && : > "$FAKE_READY"
sleep "${FAKE_SLEEP:-0}"
echo "fake game saw SK_DXIL_CACHE=${SK_DXIL_CACHE:-unset}"
echo "fake game ran"
EOF
chmod +x "$T/bin/xdpyinfo" "$T/bin/fakewine"
git -C "$T/kit" init -q -b main
git -C "$T/kit" add -A
git -C "$T/kit" -c user.name=test -c user.email=test@example.com commit -qm kit
printf 'int y;\n' > "$T/kit/graphics/evidence_note.c"
mkdir -p "$T/kit/graphics/evidence"
printf 'note\n' > "$T/kit/graphics/evidence/NEXT.md"
touch -d @2100000000 "$T/kit/graphics/evidence/NEXT.md"
unset WINEPREFIX WINEDEBUG WINEDLLOVERRIDES XMEM_KIT_ALIAS GATE_REBOOT_PREFIX GATE_RUN_TIMEOUT
export SCARLETT_CONFIG="$T/none" SCARLETT_KIT="$T/kit" SCARLETT_WORK="$T/work" SCARLETT_GAME="$T/game" \
  SCARLETT_EXE=game.exe SCARLETT_IMPORTS="$T/imports.txt" SCARLETT_HOST=wine SCARLETT_UPSTREAM_D3D12="$T/up" \
  WINE="$T/bin/fakewine" DISPLAY=:99 XAUTHORITY="$T/xauth" PATH="$T/bin:$PATH"
one=$(sha8 "$T/kit/graphics/build/d3d12_xs.dll")
two=$(sha8 "$T/two.dll")
title=$(sha8 "$T/game/title.dll")

run_case() {
  local p=$1; shift
  SCARLETT_PROFILE=$p bash "$launcher" build > "$T/$p-build.out" 2>&1
  ok $? "$p: build exits 0"
  env SCARLETT_PROFILE="$p" "$@" bash "$launcher" run > "$T/$p-run.out" 2>&1
  rc=$?
  log=$(sed -n 's/^run (wine) -> //p' "$T/$p-run.out")
  [ -f "$log" ]
  ok $? "$p: run log exists"
}

run_case control
ok $((rc != 0)) "control: run exits 0 (got $rc)"
before=$(grep '^# sha ' "$log" | cut -d' ' -f3-)
after=$(grep '^# sha-after ' "$log" | cut -d' ' -f3-)
[ -n "$before" ] && [ "$before" = "$after" ]
ok $? "control: before and after sha blocks are identical"
grep -qxF "# sha $one d3d12_xs.dll $T/work/overlay/control/game/d3d12_xs.dll" "$log"
ok $? "control: installed DLL hashed from the game folder"
grep -qxF "# sha $title title.dll $T/game/title.dll" "$log"
ok $? "control: symlinked game DLL hashed at its resolved path"
! grep -q 'INTEGRITY FAILURE' "$log"
ok $? "control: no INTEGRITY FAILURE line"
grep -q 'WARNING: SK_DXIL_CACHE not exported: no SK_DXIL_LIFTER_VERSION' "$log"
ok $? "control: a kit that cannot name its DXIL cache says so in the run log"

touch -d @2100000000 "$T/kit/system/chad_src.c"
SCARLETT_PROFILE=sys-stale bash "$launcher" build > "$T/sys-stale-build.out" 2>&1
rc=$?
ok $((rc != 70)) "sys-stale: a stale system/out DLL refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: chad.dll is older than system/ sources' "$T/sys-stale-build.out"
grep -q 'make -C .* clean all rebuilds every system DLL' "$T/sys-stale-build.out"
ok $? "sys-stale: the message names the stale system DLL"
touch -d @2000000000 "$T/kit/system/chad_src.c"

mv "$T/kit/gameinput/GameInput.dll" "$T/gameinput.saved"
SCARLETT_PROFILE=gi-missing bash "$launcher" build > "$T/gi-missing-build.out" 2>&1
rc=$?
ok $((rc != 70)) "gi-missing: a kit without gameinput/GameInput.dll refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: gameinput/GameInput.dll is missing' "$T/gi-missing-build.out"
ok $? "gi-missing: the message names the missing DLL"
grep -q 'gameinput/build.sh' "$T/gi-missing-build.out"
ok $? "gi-missing: the message names the build command"
mv "$T/gameinput.saved" "$T/kit/gameinput/GameInput.dll"

printf 'stub gameinput\n' > "$T/kit/system/out/GameInput.dll"
SCARLETT_PROFILE=gi-stub bash "$launcher" build > "$T/gi-stub-build.out" 2>&1
rc=$?
ok $((rc != 70)) "gi-stub: a leftover system stub refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: a leftover GameInput.dll is still on disk: system/out/GameInput.dll' "$T/gi-stub-build.out"
grep -q 'make -C .* clean removes it' "$T/gi-stub-build.out"
ok $? "gi-stub: the message names the leftover stub"
rm "$T/kit/system/out/GameInput.dll"

printf 'first-party gameinput\n' > "$T/kit/system/first-party/GameInput.dll"
SCARLETT_PROFILE=gi-fp bash "$launcher" build > "$T/gi-fp-build.out" 2>&1
rc=$?
ok $((rc != 70)) "gi-fp: a first-party GameInput.dll refuses the build (got $rc)"
grep -q 'make clean does not touch first-party' "$T/gi-fp-build.out"
ok $? "gi-fp: the remedy names the file instead of make clean"
rm "$T/kit/system/first-party/GameInput.dll"

touch -d @2100000000 "$T/kit/gameinput/gameinput_kit.cpp"
SCARLETT_PROFILE=gi-stale bash "$launcher" build > "$T/gi-stale-build.out" 2>&1
rc=$?
ok $((rc != 70)) "gi-stale: a stale gameinput/GameInput.dll refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: gameinput/GameInput.dll is older than gameinput/ sources' "$T/gi-stale-build.out"
ok $? "gi-stale: the message names the stale DLL"
touch -d @2000000000 "$T/kit/gameinput/gameinput_kit.cpp"

mv "$T/kit/dstorage/out/XCRDAPI.dll" "$T/xcrdapi.saved"
SCARLETT_PROFILE=xc-missing bash "$launcher" build > "$T/xc-missing-build.out" 2>&1
rc=$?
ok $((rc != 70)) "xc-missing: a kit without dstorage/out/XCRDAPI.dll refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: dstorage/out/XCRDAPI.dll is missing' "$T/xc-missing-build.out"
ok $? "xc-missing: the message names the missing DLL"
grep -q "make -C" "$T/xc-missing-build.out"
ok $? "xc-missing: the message names the build command"
mv "$T/xcrdapi.saved" "$T/kit/dstorage/out/XCRDAPI.dll"

printf 'stub xcrdapi\n' > "$T/kit/system/out/XCRDAPI.dll"
SCARLETT_PROFILE=xc-stub bash "$launcher" build > "$T/xc-stub-build.out" 2>&1
rc=$?
ok $((rc != 70)) "xc-stub: a leftover system stub refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: a leftover XCRDAPI.dll is still on disk: system/out/XCRDAPI.dll' "$T/xc-stub-build.out"
ok $? "xc-stub: the message names the leftover stub"
rm "$T/kit/system/out/XCRDAPI.dll"

printf 'leftover d3d12\n' > "$T/kit/system/out/d3d12_xs.dll"
SCARLETT_PROFILE=owned-dll bash "$launcher" build > "$T/owned-dll-build.out" 2>&1
rc=$?
ok $((rc != 70)) "owned-dll: a system/out copy of another module's DLL refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: a leftover d3d12_xs.dll is still on disk: system/out/d3d12_xs.dll' "$T/owned-dll-build.out"
ok $? "owned-dll: the message names the owned DLL"
grep -q 'installed from graphics/ only' "$T/owned-dll-build.out"
ok $? "owned-dll: the message names the owning module"
rm "$T/kit/system/out/d3d12_xs.dll"

touch -d @2100000000 "$T/kit/dstorage/XCRDAPI.c"
SCARLETT_PROFILE=xc-stale bash "$launcher" build > "$T/xc-stale-build.out" 2>&1
rc=$?
ok $((rc != 70)) "xc-stale: a stale dstorage/out/XCRDAPI.dll refuses the build (got $rc)"
grep -q 'INTEGRITY FAILURE: dstorage/out/XCRDAPI.dll is older than dstorage/ sources' "$T/xc-stale-build.out"
ok $? "xc-stale: the message names the stale DLL"
grep -q 'make -C .*dstorage clean all rebuilds it' "$T/xc-stale-build.out"
ok $? "xc-stale: the remedy names clean all"
touch -d @2000000000 "$T/kit/dstorage/XCRDAPI.c"

run_only() {
  local p=$1; shift
  env SCARLETT_PROFILE="$p" "$@" bash "$launcher" run > "$T/$p-run.out" 2>&1
  rc=$?
  log=$(sed -n 's/^run (wine) -> //p' "$T/$p-run.out")
  [ -f "$log" ]
  ok $? "$p: run log exists"
}

touch -d @2000000000 "$T/kit/graphics/build/d3d12_xs.dll"
touch -d @1900000000 "$T/kit/graphics/evidence_note.c"
SCARLETT_PROFILE=prov bash "$launcher" build > "$T/prov-build.out" 2>&1
ok $? "prov: build exits 0"
provsha=$(git -C "$T/kit" rev-parse --short=8 HEAD)
run_only prov
ok $((rc != 0)) "prov: run exits 0 (got $rc)"
head -1 "$log" | grep -qF "untracked source graphics/evidence_note.c"
ok $? "prov: an untracked source is stale (got $(head -1 "$log"))"
! head -1 "$log" | grep -q 'xg_xs.dll older than system/ sources'
ok $? "prov: an overwritten first-party DLL is not stale"
! head -1 "$log" | grep -q 'd3d12_xs.dll older than graphics/ sources'
ok $? "prov: the freshest output of a module is not stale"
! head -1 "$log" | grep -q 'untracked source graphics/evidence/'
ok $? "prov: an evidence note is not a build input"
head -1 "$log" | grep -qF "# kit $provsha STALE:"
ok $? "prov: untracked sources still make the line stale"
rm "$T/kit/graphics/evidence_note.c"

printf 'tampered\n' > "$T/work/overlay/prov/kit/d3d12_xs.dll"
run_only prov
ok $((rc != 0)) "prov-kit-drift: run exits 0 (got $rc)"
head -1 "$log" | grep -q 'kit/d3d12_xs.dll differs from the build manifest'
ok $? "prov-kit-drift: first log line flags the tampered kit DLL"

SCARLETT_PROFILE=prov bash "$launcher" build > "$T/prov-build2.out" 2>&1
ok $? "prov: rebuild exits 0"
printf 'handswap\n' > "$T/work/overlay/prov/game/d3d12_xs.dll"
run_only prov
ok $((rc != 0)) "prov-game-swap: run exits 0 (got $rc)"
head -1 "$log" | grep -q 'game/d3d12_xs.dll differs from the build manifest'
ok $? "prov-game-swap: first log line flags the hand-swapped game DLL"

touch -d @1900000000 "$T/kit/graphics/src.c"
git -C "$T/kit" add graphics/src.c
git -C "$T/kit" -c user.name=test -c user.email=test@example.com commit -qm newer
touch -d @1500000000 "$T/kit/graphics/build/d3d12_xs.dll"
SCARLETT_PROFILE=prov bash "$launcher" build > "$T/prov-build3.out" 2>&1
ok $? "prov: rebuild against the newer source exits 0"
run_only prov
ok $((rc != 0)) "prov-stale-output: run exits 0 (got $rc)"
head -1 "$log" | grep -q 'd3d12_xs.dll older than graphics/ sources'
ok $? "prov-stale-output: first log line flags the unbuilt source"

touch -d @2000000000 "$T/kit/graphics/build/d3d12_xs.dll"
touch -d @2000000000 "$T/kit/system/out/chad.dll"
SCARLETT_PROFILE=prov bash "$launcher" build > "$T/prov-build4.out" 2>&1
ok $? "prov: rebuild with the fresh output exits 0"
git -C "$T/kit" -c user.name=test -c user.email=test@example.com commit -qm move --allow-empty
run_only prov
ok $((rc != 0)) "prov-moved: run exits 0 (got $rc)"
head -1 "$log" | grep -q 'ok (.*checkout now'
ok $? "prov-moved: first log line names the moved checkout as info (got $(head -1 "$log"))"
! head -1 "$log" | grep -q 'STALE'
ok $? "prov-moved: a moved checkout alone is not stale"

mkdir -p "$T/cache" "$T/work/overlay/cache/wineprefix/dosdevices"
: > "$T/cache/0123456789abcdef00000040.dxil"
ln -s / "$T/work/overlay/cache/wineprefix/dosdevices/z:"
wincache="Z:${T//\//\\}\\cache"
run_case cache SCARLETT_DXIL_CACHE="$T/cache"
ok $((rc != 0)) "cache: run exits 0 (got $rc)"
grep -qxF "  dxil cache: SK_DXIL_CACHE=$wincache (1 .dxil files in $T/cache)" "$log"
ok $? "cache: run logs the exported cache as an absolute Z: path with its file count"
grep -qxF "fake game saw SK_DXIL_CACHE=$wincache" "$log"
ok $? "cache: the game process receives SK_DXIL_CACHE"

run_case swap FAKE_SWAP="$T/two.dll"
ok $((rc != 70)) "swap: run exits 70 (got $rc)"
grep -qxF "INTEGRITY FAILURE: d3d12_xs.dll $one -> $two" "$log"
ok $? "swap: INTEGRITY FAILURE names the DLL with both hashes"
grep -qxF "# sha-after $two d3d12_xs.dll $T/work/overlay/swap/game/d3d12_xs.dll" "$log"
ok $? "swap: after block records the swapped DLL"

git -C "$T/kit" update-ref refs/remotes/origin/main "$(git -C "$T/kit" rev-parse HEAD)"
touch -d @2000000000 "$T/kit/graphics/build/d3d12_xs.dll"
touch -d @2100000000 "$T/kit/graphics/src.c"
SCARLETT_PROFILE=CERT bash "$launcher" build > "$T/cert-build.out" 2>&1
ok $? "cert: build exits 0"
run_only CERT
ok $((rc != 71)) "cert-stale: an older DLL refuses the run (got $rc)"
head -1 "$log" | grep -q 'STALE: d3d12_xs.dll older than graphics/ sources'
ok $? "cert-stale: the log records why the tree is stale (got $(head -1 "$log"))"
grep -q 'PROVENANCE FAILURE: profile CERT' "$log"
ok $? "cert-stale: the refusal is written into the run log"
grep -q 'd3d12_xs.dll older than graphics/ sources' "$log"
ok $? "cert-stale: the refusal names the stale DLL"
! grep -q 'fake game ran' "$log"
ok $? "cert-stale: the game never started"

printf 'int dirty_extra;\n' > "$T/kit/graphics/dirty_extra.c"
SCARLETT_PROFILE=CERT bash "$launcher" build > "$T/cert-dirty-build.out" 2>&1
ok $? "cert-dirty: build exits 0"
run_only CERT
ok $((rc != 71)) "cert-dirty: an untracked source refuses the run (got $rc)"
head -1 "$log" | grep -qF 'untracked source graphics/dirty_extra.c'
ok $? "cert-dirty: the log names the untracked source"

run_only CERT SK_ALLOW_STALE=1
ok $((rc != 0)) "cert-override: SK_ALLOW_STALE=1 runs anyway (got $rc)"
head -1 "$log" | grep -q 'STALE-OVERRIDE:'
ok $? "cert-override: the first log line says STALE-OVERRIDE (got $(head -1 "$log"))"
grep -q '^STALE-OVERRIDE: SK_ALLOW_STALE=1 set for evidence profile CERT' "$log"
ok $? "cert-override: the log says the run is not evidence"

rm "$T/kit/graphics/dirty_extra.c"
touch -d @1500000000 "$T/kit/graphics/src.c"
SCARLETT_PROFILE=CERT bash "$launcher" build > "$T/cert-clean-build.out" 2>&1
ok $? "cert-clean: build exits 0"
run_only CERT
ok $((rc != 0)) "cert-clean: a clean tree on origin/main runs (got $rc)"
head -1 "$log" | grep -q '^# kit [0-9a-f]\{8\} ok ('
ok $? "cert-clean: the first log line says ok (got $(head -1 "$log"))"
grep -q '# run identity: .*evidence_profiles=CERT m0' "$log"
ok $? "cert-clean: the run identity names the evidence profile list"

SCARLETT_PROFILE=m0 bash "$launcher" build > "$T/m0-build.out" 2>&1
ok $? "m0: build exits 0"
run_only m0
ok $((rc != 0)) "m0-clean: a clean tree on origin/main runs (got $rc)"

om=$(git -C "$T/kit" -c user.name=test -c user.email=test@example.com commit-tree 'HEAD^{tree}' -p HEAD -m ahead)
git -C "$T/kit" update-ref refs/remotes/origin/main "$om"
run_only m0
ok $((rc != 71)) "m0-behind: a tree behind origin/main refuses the run (got $rc)"
head -1 "$log" | grep -q 'STALE: kit .* is not a descendant of origin/main'
ok $? "m0-behind: the first log line names origin/main (got $(head -1 "$log"))"

run_only CERT SK_ALLOW_STALE=1
ok $((rc != 0)) "cert-behind-override: SK_ALLOW_STALE=1 runs anyway (got $rc)"
head -1 "$log" | grep -q 'STALE-OVERRIDE: kit .* is not a descendant of origin/main'
ok $? "cert-behind-override: the first log line says STALE-OVERRIDE and names origin/main (got $(head -1 "$log"))"

printf 'SCARLETT_EVIDENCE_PROFILES=none\n' > "$T/gate.env"
run_only CERT SCARLETT_CONFIG="$T/gate.env"
ok $((rc != 71)) "cert-config: a config file cannot turn the gate off (got $rc)"
grep -q 'PROVENANCE FAILURE: profile CERT' "$log"
ok $? "cert-config: the refusal stands with the config line present"

git -C "$T/kit" branch origin/main HEAD
run_only CERT
ok $((rc != 71)) "cert-shadow-branch: a local origin/main branch cannot shadow the remote ref (got $rc)"
head -1 "$log" | grep -q 'is not a descendant of origin/main'
ok $? "cert-shadow-branch: the first log line still names origin/main (got $(head -1 "$log"))"
git -C "$T/kit" branch -D origin/main > /dev/null

git -C "$T/kit" tag origin/main HEAD
run_only CERT
ok $((rc != 71)) "cert-shadow-tag: a local origin/main tag cannot shadow the remote ref (got $rc)"
head -1 "$log" | grep -q 'is not a descendant of origin/main'
ok $? "cert-shadow-tag: the first log line still names origin/main (got $(head -1 "$log"))"
git -C "$T/kit" tag -d origin/main > /dev/null

git -C "$T/kit" update-ref -d refs/remotes/origin/main
run_only CERT
ok $((rc != 71)) "cert-no-origin: no origin/main refuses the run (got $rc)"
head -1 "$log" | grep -q 'STALE: no origin/main in .* to compare the build against'
ok $? "cert-no-origin: the first log line says there is no origin/main (got $(head -1 "$log"))"

git -C "$T/kit" update-ref refs/remotes/origin/main "$(git -C "$T/kit" rev-parse HEAD)"

SCARLETT_PROFILE=lock bash "$launcher" build > "$T/lock-build.out" 2>&1
ok $? "lock: build exits 0"
SCARLETT_PROFILE=lock FAKE_SLEEP=4 FAKE_READY="$T/ready" FAKE_DAEMON="$T/daemon.pid" bash "$launcher" run > "$T/lock-run.out" 2>&1 &
runpid=$!
for _ in $(seq 100); do [ -f "$T/ready" ] && break; sleep 0.1; done
start=$(date +%s%N)
SCARLETT_PROFILE=lock bash "$launcher" build > "$T/lock-busy.out" 2>&1
rc=$?
ms=$(( ($(date +%s%N) - start) / 1000000 ))
ok $((rc != 75)) "lock: build during a run exits 75 (got $rc)"
holder=$(sed -n 's/^PROFILE BUSY: profile lock is in use by pid \([0-9]*\) since [0-9T:-]*Z (run);.*/\1/p' "$T/lock-busy.out")
[ -n "$holder" ] && { [ "$holder" = "$runpid" ] || [ "$(ps -o ppid= -p "$holder" | tr -d ' ')" = "$runpid" ]; }
ok $? "lock: message names the profile, the running launcher's pid and the start time"
ok $((ms >= 2000)) "lock: build fails fast (${ms} ms)"
wait "$runpid"
ok $? "lock: the locked run exits 0"
SCARLETT_PROFILE=lock bash "$launcher" build > "$T/lock-after.out" 2>&1
ok $? "lock: build after the run exits 0 while a process the game started still lives"

cat "$T/lock-busy.out"
[ "$fails" -eq 0 ] && echo "all launcher tests passed" && exit 0
for f in "$T"/*.out; do echo "== $f"; tail -5 "$f"; done
exit 1
