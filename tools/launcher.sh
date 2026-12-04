#!/bin/bash
set -euo pipefail
ENV_FAILURE_RC=69
CONFIG_FAILURE_RC=78
INTEGRITY_FAILURE_RC=70
PROVENANCE_FAILURE_RC=71
PROFILE_BUSY_RC=75
SELF_KIT=$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)
CONFIG=${SCARLETT_CONFIG:-${SCARLETT_KIT:-$SELF_KIT}/tools/launcher.env}

load_config() {
  local k v
  [ -f "$CONFIG" ] || return 0
  while IFS='=' read -r k v || [ -n "$k" ]; do
    if [[ $k =~ ^(SCARLETT_[A-Z0-9_]+|WINE|WINEPREFIX|GATE_[A-Z0-9_]+|XMEM_KIT_ALIAS)$ ]] && [ "$k" != SCARLETT_EVIDENCE_PROFILES ] && [ -z "${!k:-}" ]; then
      export "$k=$v"
    fi
  done < "$CONFIG"
  return 0
}
load_config
KIT=${SCARLETT_KIT:-$SELF_KIT}
WORK=${SCARLETT_WORK:-${XDG_STATE_HOME:-$HOME/.local/state}/scarlett-kit}
GAME=${SCARLETT_GAME:-}
EXE=${SCARLETT_EXE:-}
IMPORTS=${SCARLETT_IMPORTS:-}
PROFILE=${SCARLETT_PROFILE:-default}
HOST=${SCARLETT_HOST:-wine}
UP=${SCARLETT_UPSTREAM_D3D12:-$WORK/overlay/runtime-upstream}
DXC=${SCARLETT_DXC:-$KIT/../tools/dxc/bin/dxc}
RPF="$GAME/shaders.rpf"
O="$WORK/overlay/$PROFILE"
SHIPPED_GDK=(XboxBvhBuilder.dll amd_fidelityfx_loader_xbox.dll)
GDK_RE='^(xmem|d3d12_xs|xg_xs|XboxBvhBuilder|amd_fidelityfx_loader_xbox|XCRDAPI|xapu|chad|AcpHal|GameInput|xgameruntime)\.dll$'
OS_RE='^(api-ms-win-.*|ext-ms-win-.*|kernel32|kernelbase|ntdll|user32|gdi32|advapi32|shell32|ole32|oleaut32|ws2_32|winhttp|wininet|bcrypt|crypt32|ncrypt|secur32|version|shlwapi|comdlg32|imm32|uxtheme|dwmapi|setupapi|cfgmgr32|dbghelp|psapi|winmm|xinput[0-9a-z_]*|d3d[0-9a-z]*|dxgi|opengl32|msvcrt|ucrtbase|msvcp140[0-9a-z_]*|vcruntime140[0-9a-z_]*|concrt140|vcomp140|mf[a-z0-9]*|xaudio2_[0-9]*|mscoree|rpcrt4|combase|sechost|devobj|hid|joy|mmdevapi|audioses|wine[a-z]*|winedbg)\.(dll|exe)$'
PREFLIGHT=not-run

config_failure() {
  echo "CONFIG FAILURE: $1 (environment or $CONFIG)" >&2
  exit "$CONFIG_FAILURE_RC"
}
require() {
  local k missing=()
  for k in "$@"; do [ -n "${!k:-}" ] || missing+=("$k"); done
  [ ${#missing[@]} -eq 0 ] || config_failure "set ${missing[*]}"
}
require_inputs() {
  require SCARLETT_GAME SCARLETT_EXE SCARLETT_IMPORTS
  [ -f "$GAME/$EXE" ] || config_failure "SCARLETT_GAME/SCARLETT_EXE: no file $GAME/$EXE"
  [ -f "$IMPORTS" ] || config_failure "SCARLETT_IMPORTS: no file $IMPORTS"
}
integrity_failure() {
  printf 'INTEGRITY FAILURE: %s\n' "$1" >&2
  shift
  local line
  for line in "$@"; do printf '  %s\n' "$line" >&2; done
  echo "exit=$INTEGRITY_FAILURE_RC (integrity failure)" >&2
  exit "$INTEGRITY_FAILURE_RC"
}
require_kit_outputs() {
  local dll="$KIT/gameinput/GameInput.dll" xdll leftover reason
  for leftover in "$KIT/system/out/GameInput.dll" "$KIT/system/first-party/GameInput.dll"; do
    [ -e "$leftover" ] || continue
    if [ "$leftover" = "$KIT/system/first-party/GameInput.dll" ]; then
      remedy="remove $leftover; make clean does not touch first-party, and GameInput.dll is installed from gameinput/ only"
    else
      remedy="make -C $KIT/system clean removes it; GameInput.dll is installed from gameinput/ only"
    fi
    integrity_failure "a leftover GameInput.dll is still on disk: ${leftover#$KIT/}" "$remedy" "it answers E_NOINTERFACE and the title int3s at game+0x5925915, so it must never reach the overlay"
  done
  [ -f "$dll" ] || integrity_failure "gameinput/GameInput.dll is missing" "bash $KIT/gameinput/build.sh builds it; the GDK GameInput.h must be at the kit's ../../evidence/gdk first" "there is no system stub any more: GameInput.dll is installed from gameinput/ only" "the title int3s at game+0x5925915 when GameInputCreate fails"
  unset "STALE_OUTPUTS[GameInput.dll]"
  stale_output_check "$dll" gameinput
  reason="${STALE_OUTPUTS[GameInput.dll]:-}"
  [ -z "$reason" ] || integrity_failure "gameinput/GameInput.dll is $reason" "bash $KIT/gameinput/build.sh rebuilds it"
  local xdll="$KIT/dstorage/out/XCRDAPI.dll"
  for leftover in "$KIT/system/out/XCRDAPI.dll" "$KIT/system/first-party/XCRDAPI.dll"; do
    [ -e "$leftover" ] || continue
    if [ "$leftover" = "$KIT/system/first-party/XCRDAPI.dll" ]; then
      remedy="remove $leftover; make clean does not touch first-party, and XCRDAPI.dll is installed from dstorage/ only"
    else
      remedy="make -C $KIT/system clean removes it; XCRDAPI.dll is installed from dstorage/ only"
    fi
    integrity_failure "a leftover XCRDAPI.dll is still on disk: ${leftover#$KIT/}" "$remedy" "it refuses DStorageGetFactory and the title int3s at game+0x1d8e51c, so it must never reach the overlay"
  done
  [ -f "$xdll" ] || integrity_failure "dstorage/out/XCRDAPI.dll is missing" "make -C $KIT/dstorage builds it; there is no system stub any more: XCRDAPI.dll is installed from dstorage/ only" "the title int3s at game+0x1d8e51c when DStorageGetFactory fails"
  unset "STALE_OUTPUTS[XCRDAPI.dll]"
  stale_output_check "$xdll" dstorage
  reason="${STALE_OUTPUTS[XCRDAPI.dll]:-}"
  [ -z "$reason" ] || integrity_failure "dstorage/out/XCRDAPI.dll is $reason" "make -C $KIT/dstorage rebuilds it"
  for dll in "$KIT/system/out"/*.dll; do
    [ -f "$dll" ] || continue
    name=${dll##*/}
    unset "STALE_OUTPUTS[$name]"
    stale_output_check "$dll" system
    reason="${STALE_OUTPUTS[$name]:-}"
    [ -z "$reason" ] || integrity_failure "$name is $reason" "make -C $KIT/system clean all rebuilds every system DLL; a stale system DLL is how the dead GameInput stub reached the overlay"
  done
}

exports_of() {
  x86_64-w64-mingw32-objdump -p "$1" 2>/dev/null | awk '/^\[Ordinal\/Name Pointer\] Table/{f=1; next} f && /^[[:space:]]*\[ *[0-9]+\] /{print $NF; next} f && /^[^[:space:]]/{f=0}' | sort -u
}
ordinals_of() {
  x86_64-w64-mingw32-objdump -p "$1" 2>/dev/null | grep -oE '\+base\[ *[0-9]+\]' | grep -oE '[0-9]+' | sort -u
}
wanted_names() {
  awk -v n="$1" 'tolower($0) ~ "^## "tolower(n)" " {f=1; next} /^## / {f=0} f && $1 ~ /^iat=/ {sub(/^.* /,""); print}' "$IMPORTS" | sort -u
}
wanted_ordinals() {
  awk -v n="$1" 'tolower($0) ~ "^## "tolower(n)" " {f=1; next} /^## / {f=0} f && $1 ~ /^iat=/ && $2 ~ /^ord=[0-9]+$/ {sub("ord=","",$2); print $2}' "$IMPORTS" | sort -u
}
verify_exports() {
  local dll=$1 name=$2 want have ords w o miss=0
  [ -f "$dll" ] || { echo "    $name: file missing"; return 1; }
  want=$(wanted_names "$name"); have=$(exports_of "$dll"); ords=$(ordinals_of "$dll")
  [ -z "$want" ] && return 0
  for w in $want; do
    if [ "$w" = "<none>" ]; then
      for o in $(wanted_ordinals "$name"); do
        printf '%s\n' "$ords" | grep -qxF -- "$o" || { echo "    $name: no export at ordinal $o"; miss=1; }
      done
      continue
    fi
    printf '%s\n' "$have" | grep -qxF -- "$w" || { echo "    $name: missing export $w"; miss=1; }
  done
  return $miss
}
resolve_beside() {
  local d=$1 f
  for f in "$O/game"/*; do
    [ "$(printf '%s' "${f##*/}" | tr 'A-Z' 'a-z')" = "$d" ] && return 0
  done
  return 1
}
check() {
  mkdir -p "$O/game"
  local want d missing=() present=0 dyn notfound=()
  echo "preload check (profile $PROFILE)"
  want=$(objdump -p "$GAME/$EXE" 2>/dev/null | grep -oE 'DLL Name: [^ ]+' | awk '{print tolower($3)}' | sort -u)
  for d in $want; do resolve_beside "$d" && present=$((present+1)) || missing+=("$d"); done
  echo "  import table: $(echo "$want" | wc -w) DLLs; $present resolve beside the exe, ${#missing[@]} come from the OS/Wine"
  echo "  Xbox-specific ones WE must provide that are NOT beside the exe:"
  printf '    %s\n' "${missing[@]}" | grep -E "$GDK_RE" || echo "    (none missing)"
  echo "  dynamically referenced DLL names in the exe (never in the import table):"
  dyn=$({ strings -n 6 "$GAME/$EXE"; strings -e l -n 6 "$GAME/$EXE"; } 2>/dev/null | grep -E '^[A-Za-z0-9_.-]+\.dll$' | tr 'A-Z' 'a-z' | sort -u)
  for d in $dyn; do
    printf '%s' "$d" | grep -qE "$OS_RE" && continue
    resolve_beside "$d" || notfound+=("$d")
  done
  if [ ${#notfound[@]} -eq 0 ]; then echo "    all referenced DLL names resolve beside the exe"; else
    echo "    REFERENCED BY THE EXE BUT NOT PRESENT beside the exe (the loader will fail at runtime):"
    printf '      %s\n' "${notfound[@]}"
  fi
  local stale=() hit
  for d in $want; do
    printf '%s' "$d" | grep -qE "$GDK_RE" || continue
    resolve_beside "$d" || continue
    hit=$(verify_exports "$O/game/$d" "$d") || stale+=("$hit")
  done
  if [ ${#stale[@]} -gt 0 ]; then
    echo "  GDK DLLs beside the exe whose exports do not match the import table:"
    printf '    %s\n' "${stale[@]}"
  fi
  [ ${#notfound[@]} -eq 0 ] && [ ${#stale[@]} -eq 0 ] && ! printf '%s\n' "${missing[@]}" | grep -qE "$GDK_RE"
}
lock_profile() {
  local lock="$O/.profile.lock" holder
  mkdir -p "$O"
  exec 9<>"$lock"
  if ! flock -n 9; then
    holder=$(head -1 "$lock" 2>/dev/null || true)
    echo "PROFILE BUSY: profile $PROFILE is in use by ${holder:-a process that left no owner line}; wait for it to finish or use another SCARLETT_PROFILE" >&2
    exit "$PROFILE_BUSY_RC"
  fi
  printf 'pid %s since %s (%s)\n' "$$" "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$1" > "$lock"
}
dxil_cache_dir() {
  if [ -n "${SCARLETT_DXIL_CACHE:-}" ]; then
    readlink -m -- "$SCARLETT_DXIL_CACHE"
    return 0
  fi
  local lifter pin
  lifter=$(sed -n 's/^#define SK_DXIL_LIFTER_VERSION "\(.*\)"$/\1/p' "$KIT/graphics/pc_side/sk_dxil.h" 2>/dev/null || true)
  pin=$(git -C "$KIT" rev-parse -q --verify HEAD:shaders 2>/dev/null || true)
  [ -n "$lifter" ] || { echo "no SK_DXIL_LIFTER_VERSION in $KIT/graphics/pc_side/sk_dxil.h" >&2; return 1; }
  [ -n "$pin" ] || { echo "$KIT does not pin a shaders submodule" >&2; return 1; }
  [ -f "$RPF" ] || { echo "no $RPF" >&2; return 1; }
  printf '%s/dxil-cache/%s-%s-rpf%s\n' "$WORK" "$lifter" "${pin:0:12}" "$(stat -c %s-%Y "$RPF")"
}
dxil_cache_build() {
  local dir pin head part
  if ! dir=$(dxil_cache_dir 2>&1); then
    echo "  WARNING: no DXIL cache: $dir; every console shader will be a cache_miss"
    return 0
  fi
  if [ -n "${SCARLETT_DXIL_CACHE:-}" ] || [ -f "$dir/.complete" ]; then
    echo "  dxil cache: reusing $dir ($(find "$dir" -maxdepth 1 -name '*.dxil' 2>/dev/null | wc -l) .dxil files)"
    if [ ! -f "$dir/.rect-gs" ]; then
      if [ -x "$DXC" ]; then
        python3 "$KIT/graphics/tools/rect_gs.py" "$dir" --dxc "$DXC" > "$dir/rect-gs.log" 2>&1 || echo "  WARNING: rect_gs.py failed on $dir (see $dir/rect-gs.log); rect-list pipelines stay blocked"
        [ -f "$dir/.rect-gs" ] && echo "  dxil cache: $(cat "$dir/.rect-gs")"
      else
        echo "  WARNING: no dxc at $DXC, rect geometry shaders not added to $dir; rect-list pipelines stay blocked"
      fi
    fi
    return 0
  fi
  pin=$(git -C "$KIT" rev-parse HEAD:shaders)
  head=$(git -C "$KIT/shaders" rev-parse -q --verify HEAD 2>/dev/null || true)
  [ "$head" = "$pin" ] || config_failure "$KIT/shaders is at ${head:-no checkout}, the kit pins $pin: run git -C $KIT submodule update --init shaders"
  [ -z "$(git -C "$KIT/shaders" status --porcelain --untracked-files=no)" ] || config_failure "$KIT/shaders has local edits; a cache named after pin ${pin:0:12} must come from that commit"
  [ -x "$DXC" ] || config_failure "SCARLETT_DXC: no dxc at $DXC"
  [ ! -e "$dir" ] || config_failure "$dir exists without a .complete stamp (an interrupted or foreign build); remove it and run build again"
  part="$dir.partial.$$"
  rm -rf "$part"
  mkdir -p "$part"
  echo "  dxil cache: building $dir from $RPF with shaders ${pin:0:12} (log $part/build.log)"
  if ! python3 "$KIT/graphics/tools/dxil_cache.py" "$RPF" "$part" --dxc "$DXC" --keep-going > "$part/build.log" 2>&1; then
    tail -3 "$part/build.log" >&2
    rm -rf "$part"
    echo "DXIL CACHE FAILURE: graphics/tools/dxil_cache.py failed on $RPF" >&2
    return "$CONFIG_FAILURE_RC"
  fi
  tail -1 "$part/build.log" | sed 's/ cache=.*//' > "$part/.complete"
  if ! mv -T "$part" "$dir" 2>/dev/null; then
    rm -rf "$part"
    [ -f "$dir/.complete" ] || { echo "DXIL CACHE FAILURE: could not move the cache into $dir" >&2; return "$CONFIG_FAILURE_RC"; }
  fi
  echo "  dxil cache: $(cat "$dir/.complete")"
}
dxil_cache_export() {
  local how=$1 log=$2 dir win n
  if ! dir=$(dxil_cache_dir 2>&1); then
    echo "  WARNING: SK_DXIL_CACHE not exported: $dir; every console shader will be a cache_miss" | tee -a "$log"
    return 0
  fi
  n=$(find "$dir" -maxdepth 1 -name '*.dxil' 2>/dev/null | wc -l)
  [ -n "${SCARLETT_DXIL_CACHE:-}" ] || [ -f "$dir/.complete" ] || echo "  WARNING: the DXIL cache $dir is not built; run launcher.sh build first" | tee -a "$log"
  win=$dir
  if [ "$how" = wine ] && [ "$(readlink "$WINEPREFIX/dosdevices/z:" 2>/dev/null)" = / ]; then
    win="Z:${dir//\//\\}"
  elif [ "$how" = wine ]; then
    echo "  WARNING: $WINEPREFIX has no Z: drive mapped to /, so SK_DXIL_CACHE stays a Unix path" | tee -a "$log"
  fi
  export SK_DXIL_CACHE="$win"
  echo "  dxil cache: SK_DXIL_CACHE=$SK_DXIL_CACHE ($n .dxil files in $dir)" | tee -a "$log"
}
build() {
  lock_profile build
  mkdir -p "$O/game" "$O/original" "$O/kit" "$O/logs"
  local d f b n=0 bad=0
  local -a cands=()
  local -A STALE_OUTPUTS=()
  local -A INSTALLED_MODULES=()
  local -a UNTRACKED_INPUTS=()
  require_kit_outputs
  if [ "$HOST" = wine ]; then
    for d in d3d12.dll d3d12core.dll dxgi.dll; do
      [ -f "$UP/$d" ] && cp -f "$UP/$d" "$O/game/$d" || echo "WARNING: upstream D3D12 runtime $UP/$d missing (d3d12_xs cannot create a device on system Wine)"
    done
  else
    rm -f "$O/game"/d3d12.dll "$O/game"/d3d12core.dll "$O/game"/dxgi.dll
    echo "host runtime: SCARLETT_HOST=$HOST; the OS supplies d3d12/d3d12core/dxgi, none imported from $UP"
  fi
  for f in "$GAME"/*; do
    b=$(basename "$f")
    case " ${SHIPPED_GDK[*]} " in *" $b "*) continue;; esac
    ln -sfn "$f" "$O/game/$b"
  done
  for b in "${SHIPPED_GDK[@]}"; do cp -f "$GAME/$b" "$O/original/$b"; done
  rm -f "$O/kit"/*.dll
  local d
  for d in "$KIT/system/first-party"/*.dll "$KIT/system/out"/*.dll "$KIT/graphics/build/d3d12_xs.dll" "$KIT/xmem/xmem.dll" \
           "$KIT/xgameruntime/xgameruntime.dll" "$KIT/gameinput/GameInput.dll" "$KIT/dstorage/out"/*.dll; do
    [ -f "$d" ] && cands+=("$d")
  done
  local pri='system graphics xmem xgameruntime gameinput dstorage' mod
  for mod in $pri; do
    for d in "${cands[@]}"; do
      case "$d" in "$KIT/$mod/"*) verify_exports "$d" "$(basename "$d")" && { cp -f "$d" "$O/game/$(basename "$d")"; cp -f "$d" "$O/kit/$(basename "$d")"; n=$((n+1)); INSTALLED_MODULES[$mod]=1; stale_output_check "$d" "$mod"; } || bad=$((bad+1));; esac
    done
  done
  echo "overlay: $O"
  echo "  game files linked: $(find "$O/game" -maxdepth 1 -type l | wc -l); shipped GDK DLLs parked: ${#SHIPPED_GDK[@]}; upstream D3D12 runtime: $(ls "$UP" 2>/dev/null | wc -l) files"
  echo "  replacement DLLs installed from kit/: $n; rejected (exports do not match the import table): $bad"
  local f
  for f in "$O/kit"/*.dll; do
    [ -f "$f" ] || continue
    printf '  sha %s %s\n' "$(sha256sum "$f" | cut -c1-8)" "$(basename "$f")"
  done
  for mod in $pri; do
    [ -n "${INSTALLED_MODULES[$mod]:-}" ] || continue
    while IFS= read -r -d '' line; do
      case "$line" in "$mod"/*) line=${line#"$mod"/};; esac
      [ -n "$line" ] && UNTRACKED_INPUTS+=("$mod/$line")
    done < <(untracked_module_inputs "$mod")
  done
  kit_manifest_write
  ls -1 "$O/kit" 2>/dev/null | sed 's/^/    /'
  dxil_cache_build || return $?
  check
}
map_console_volumes() {
  local dd="$WINEPREFIX/dosdevices" scratch="$O/scratch-T" persistent="$O/persistent-D"
  mkdir -p "$dd" "$scratch" "$persistent"
  ln -sfn "$GAME" "$dd/g:"
  ln -sfn "$scratch" "$dd/t:"
  ln -sfn "$persistent" "$dd/d:"
}

session_env() {
  timeout 5 systemctl --user show-environment 2>/dev/null | sed -n "s/^$1=//p" | head -1 || true
}
resolve_xauthority() {
  local rt=${XDG_RUNTIME_DIR:-/run/user/$(id -u)} src c
  for src in env session runtime-dir home; do
    case $src in
      env) c=${XAUTHORITY:-};;
      session) c=$(session_env XAUTHORITY);;
      runtime-dir) c=$(ls -t "$rt"/xauth_* 2>/dev/null | head -1 || true);;
      home) c=$HOME/.Xauthority;;
    esac
    if [ -n "$c" ] && [ -f "$c" ]; then
      XAUTHORITY=$c
      XAUTH_SOURCE=$src
      return 0
    fi
  done
  return 1
}
module_root() {
  if [ -e "$KIT/$1/.git" ]; then echo "$KIT/$1"; else echo "$KIT"; fi
}

module_build_inputs() {
  local root spec
  root=$(module_root "$1")
  spec=.
  [ "$root" = "$KIT" ] && spec=$1
  git -C "$root" ls-files -z "$2" --exclude-standard -- "$spec" 2>/dev/null | grep -zvE '(^|/)(evidence/|tests?/)' | grep -zE '\.(c|cc|cpp|h|hpp|inc|def|S|asm|mk|json|rs)$|(^|/)(Makefile|build\.sh|Cargo\.(toml|lock))$|(^|/)tools/gen_tables\.py$'
}

newest_module_mtime() {
  local root
  root=$(module_root "$1")
  module_build_inputs "$1" -co | (cd "$root" && xargs -0 -r stat -c %Y 2>/dev/null) | sort -n | tail -1
}

stale_output_check() {
  local dll=$1 mod=$2 newest name
  name=$(basename "$dll")
  case "$dll" in "$KIT/system/first-party/"*) return 0;; esac
  unset "STALE_OUTPUTS[$name]"
  newest=$(newest_module_mtime "$mod")
  if [ -n "$newest" ] && [ "$(stat -c %Y "$dll")" -lt "$newest" ]; then
    STALE_OUTPUTS[$name]="older than $mod/ sources"
  fi
}

untracked_module_inputs() {
  module_build_inputs "$1" -o
}

kit_manifest_write() {
  local f head dirty s u
  head=$(git -C "$KIT" rev-parse HEAD 2>/dev/null) || head=unknown
  dirty=unknown
  [ "$head" = unknown ] || dirty=$(git -C "$KIT" status --porcelain --untracked-files=no | wc -l)
  {
    printf 'kit=%s\n' "$head"
    printf 'shaders=%s\n' "$(git -C "$KIT" rev-parse -q --verify HEAD:shaders 2>/dev/null || echo unknown)"
    printf 'dirty=%s\n' "$dirty"
    for s in "${!STALE_OUTPUTS[@]}"; do printf 'stale_output=%s:%s\n' "$s" "${STALE_OUTPUTS[$s]}"; done
    for u in "${UNTRACKED_INPUTS[@]}"; do printf 'untracked_input=%s\n' "$u"; done
    for f in "$O/kit"/*.dll; do
      [ -f "$f" ] && printf '%s  %s\n' "$(sha256sum "$f" | cut -d' ' -f1)" "$(basename "$f")"
    done
  } > "$O/kit-build.txt"
  printf '  kit build manifest: %s (kit %s, shaders %s, dirty %s)\n' "$O/kit-build.txt" "${head:0:8}" "$(sed -n 's/^shaders=//p' "$O/kit-build.txt" | cut -c1-8)" "$dirty"
}

kit_provenance_line() {
  local m="$O/kit-build.txt" kit_sha shaders dirty now om lsha h n g s info="" mark=STALE
  local -a reasons=()
  if [ ! -f "$m" ]; then
    echo "# kit UNKNOWN STALE: no build manifest at $m; run launcher.sh build"
    return 0
  fi
  kit_sha=$(sed -n 's/^kit=//p' "$m" | head -1)
  shaders=$(sed -n 's/^shaders=//p' "$m" | head -1)
  dirty=$(sed -n 's/^dirty=//p' "$m" | head -1)
  now=$(git -C "$KIT" rev-parse HEAD 2>/dev/null || echo unknown)
  om=$(git -C "$KIT" rev-parse -q --verify refs/remotes/origin/main 2>/dev/null || true)
  lsha=$(git -C "$SELF_KIT" rev-parse HEAD 2>/dev/null || echo unknown)
  if [ "$lsha" != unknown ] && [ "$lsha" != "$now" ]; then info="launcher ${lsha:0:8}"; fi
  if [ "$dirty" != 0 ] && [ "$dirty" != unknown ]; then reasons+=("built from a dirty kit tree"); fi
  while IFS= read -r s; do
    [ -n "$s" ] && reasons+=("${s%%:*} ${s#*:}")
  done < <(sed -n 's/^stale_output=//p' "$m")
  for u in $(sed -n 's/^untracked_input=//p' "$m"); do
    reasons+=("untracked source $u")
  done
  while read -r h n; do
    [ -n "$h" ] || continue
    g=$(readlink -f "$O/game/$n" 2>/dev/null || echo "$O/game/$n")
    if [ ! -f "$g" ] || [ "$(sha256sum "$g" | cut -d' ' -f1)" != "$h" ]; then
      reasons+=("game/$n differs from the build manifest")
    fi
    if [ ! -f "$O/kit/$n" ] || [ "$(sha256sum "$O/kit/$n" | cut -d' ' -f1)" != "$h" ]; then
      reasons+=("kit/$n differs from the build manifest")
    fi
  done <<< "$(awk 'NF==2 {print $1, $2}' "$m")"
  if evidence_profile; then
    if [ -z "$om" ]; then
      reasons+=("no origin/main in $KIT to compare the build against")
    elif ! git -C "$KIT" cat-file -e "${kit_sha}^{commit}" 2>/dev/null; then
      reasons+=("the build manifest names kit $kit_sha, which is not a commit in $KIT")
    elif ! git -C "$KIT" merge-base --is-ancestor "$om" "$kit_sha" 2>/dev/null; then
      reasons+=("kit ${kit_sha:0:8} is not a descendant of origin/main ${om:0:8}")
    fi
  fi
  if [ ${#reasons[@]} -eq 0 ]; then
    info="${info:+$info, }shaders ${shaders:0:8}"
    if [ -n "$om" ]; then info="$info, origin/main ${om:0:8}"; fi
    if [ -n "$om" ] && [ "$kit_sha" != "$om" ]; then info="$info, branch"; fi
    if [ "$now" != "$kit_sha" ]; then info="$info, checkout now ${now:0:8}"; fi
    echo "# kit ${kit_sha:0:8} ok ($info)"
  else
    if [ "${SK_ALLOW_STALE:-0}" = 1 ]; then mark=STALE-OVERRIDE; fi
    if [ -n "$info" ]; then
      echo "# kit ${kit_sha:0:8} $mark: ${reasons[*]} ($info)"
    else
      echo "# kit ${kit_sha:0:8} $mark: ${reasons[*]}"
    fi
  fi
  return 0
}

run_identity() {
  echo "# run identity: $(date -u +%Y-%m-%dT%H:%M:%SZ) profile=$PROFILE host=$HOST alias=${XMEM_KIT_ALIAS:-unset} display=${DISPLAY:-unset} xauthority=${XAUTHORITY:-unset} preflight=$PREFLIGHT allow_stale=${SK_ALLOW_STALE:-unset} evidence_profiles=${SCARLETT_EVIDENCE_PROFILES:-CERT m0}"
}

evidence_profile() {
  case " ${SCARLETT_EVIDENCE_PROFILES:-CERT m0} " in *" $PROFILE "*) return 0;; esac
  return 1
}

evidence_refusal() {
  local prov=$1 log=$2
  case "$prov" in *STALE*) ;; *) return 0;; esac
  {
    echo "PROVENANCE FAILURE: profile $PROFILE is an evidence profile and only starts from evidence-grade kit code"
    printf '  %s\n' "$prov"
    echo "build from a clean checkout of origin/main (git -C $KIT fetch origin, then $0 build) and run again"
    echo "SK_ALLOW_STALE=1 runs it anyway as an experiment: the log says STALE-OVERRIDE and is not evidence"
    echo "exit=$PROVENANCE_FAILURE_RC (provenance failure)"
  } | tee -a "$log" >&2
  return "$PROVENANCE_FAILURE_RC"
}

evidence_precheck() {
  local prov=$1 log=$2
  evidence_profile || return 0
  if [ "${SK_ALLOW_STALE:-0}" = 1 ]; then
    echo "STALE-OVERRIDE: SK_ALLOW_STALE=1 set for evidence profile $PROFILE; this run is not evidence" | tee -a "$log" >&2
    return 0
  fi
  evidence_refusal "$prov" "$log"
}
dll_hashes() {
  local f r
  for f in "$O/game"/*.[dD][lL][lL]; do
    [ -e "$f" ] || continue
    r=$(readlink -f "$f")
    printf '%s %s %s\n' "$(sha256sum "$r" | cut -d' ' -f1)" "${f##*/}" "$r"
  done
}
sha_block() {
  local h n p
  while read -r h n p; do
    if [ -n "$h" ]; then printf '# %s %s %s %s\n' "$1" "${h:0:8}" "$n" "$p"; fi
  done <<< "$2"
}
hash_changes() {
  LC_ALL=C join -a1 -a2 -e missing -o 0,1.2,2.2 \
    <(awk 'NF {print $2, $1}' <<< "$1" | LC_ALL=C sort) <(awk 'NF {print $2, $1}' <<< "$2" | LC_ALL=C sort) |
    awk '$2 != $3 {print $1, substr($2, 1, 8), "->", substr($3, 1, 8)}'
}
hashes_before() {
  RUN_HASHES=$(dll_hashes)
  { run_identity; sha_block sha "$RUN_HASHES"; } >> "$1"
}
hashes_after() {
  local log=$1 after changed
  after=$(dll_hashes)
  sha_block sha-after "$after" >> "$log"
  changed=$(hash_changes "$RUN_HASHES" "$after")
  [ -z "$changed" ] && return 0
  {
    sed 's/^/INTEGRITY FAILURE: /' <<< "$changed"
    echo "a DLL in $O/game changed while the game ran, so this log cannot name the code that ran; it is not a game gate result"
    echo "exit=$INTEGRITY_FAILURE_RC (integrity failure)"
  } | tee -a "$log" >&2
  return "$INTEGRITY_FAILURE_RC"
}
display_preflight() {
  local log=$1 asked=${XAUTHORITY:-unset} why="" err
  DISPLAY=${DISPLAY:-$(session_env DISPLAY)}
  if [ -z "$DISPLAY" ]; then
    why="DISPLAY is unset and the user session exports none"
  elif ! resolve_xauthority; then
    why="no X authority file: XAUTHORITY=$asked, none in the user session, in ${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/xauth_* or in $HOME/.Xauthority"
  else
    export DISPLAY XAUTHORITY
    err=$(timeout 10 xdpyinfo 2>&1 >/dev/null) || why="xdpyinfo cannot open DISPLAY=$DISPLAY with XAUTHORITY=$XAUTHORITY ($XAUTH_SOURCE): $(printf '%s' "$err" | tr '\n' ' ')"
  fi
  if [ -n "$why" ]; then
    PREFLIGHT=failed
    run_identity >> "$log"
    {
      echo "ENVIRONMENT FAILURE: display preflight failed: $why"
      echo "the game was not started: without a usable X display Wine falls back to nodrv, CreateWindowExA returns NULL and the title stops at System Init, which says nothing about the kit"
      echo "run from the desktop session, or export DISPLAY and XAUTHORITY of that session"
      echo "exit=$ENV_FAILURE_RC (environment failure)"
    } | tee -a "$log" >&2
    return "$ENV_FAILURE_RC"
  fi
  PREFLIGHT="ok:$XAUTH_SOURCE"
  echo "  display preflight: ok (DISPLAY=$DISPLAY XAUTHORITY=$XAUTHORITY from $XAUTH_SOURCE)"
}

run() {
  local how=${1:-wine} log="$O/logs/run-$(date +%Y%m%d-%H%M%S).log"
  [ -f "$O/game/$EXE" ] || config_failure "no $O/game/$EXE: check SCARLETT_GAME and SCARLETT_EXE, then run build for profile $PROFILE"
  lock_profile run
  local prov
  prov=$(kit_provenance_line)
  printf '%s\n' "$prov" > "$log"
  echo "$prov"
  echo "run ($how) -> $log"
  evidence_precheck "$prov" "$log" || return $?
  display_preflight "$log" || return $?
  if [ "$how" = native ]; then
    local nrc=0
    dxil_cache_export native "$log"
    hashes_before "$log"
    "$O/game/$EXE" 2>&1 9>&- | tee -a "$log" || nrc=$?
    hashes_after "$log" || return $?
    return "$nrc"
  fi
  export XMEM_KIT_ALIAS="${XMEM_KIT_ALIAS:-mirror}"
  export WINEPREFIX="${WINEPREFIX:-$O/wineprefix}"
  export WINEDLLOVERRIDES="${WINEDLLOVERRIDES:-mmdevapi=b;d3d12,d3d12core,dxgi=n,b;d3dcompiler_47=n,b;winemenubuilder.exe=d;winedbg.exe=d}"
  mkdir -p "$WINEPREFIX"
  if [ ! -f "$WINEPREFIX/.scarlett-booted" ] || [ "${GATE_REBOOT_PREFIX:-0}" = 1 ]; then
    echo "initialising wine prefix (wineboot) first; the game must not race it" | tee -a "$log"
    ( cd "$O" && WINEDEBUG=-all timeout 300 "${WINE:-wine}" wineboot -u >/dev/null 2>&1 9>&- || true )
    ( cd "$O" && WINEDEBUG=-all timeout 120 "${WINE:-wine}" wineboot >/dev/null 2>&1 9>&- || true )
    touch "$WINEPREFIX/.scarlett-booted"
  fi
  map_console_volumes
  touch "$O/.run-started"; sleep 1
  local rc=0
  netiso=(unshare -rn)
  unshare -rn true 2>/dev/null || netiso=()
  if [ ${#netiso[@]} -eq 0 ]; then iso="NONE - unshare -rn unavailable, the title's crash uploader can reach submit.backtrace.io"; else iso="unshare -rn"; fi
  echo "  network isolation for the game: $iso"
  dxil_cache_export wine "$log"
  hashes_before "$log"
  ( cd "$O/game" && WINEDEBUG="${WINEDEBUG:-+loaddll,+debugstr}" timeout "${GATE_RUN_TIMEOUT:-60}" "${netiso[@]}" "${WINE:-wine}" "$EXE" 2>&1 9>&- ) | tee -a "$log" || rc=$?
  echo "exit=$rc (124 = timeout, i.e. it was still running)" | tee -a "$log"
  local cl; cl=$(ls -t "$O"/scratch-T/*.crash.log 2>/dev/null | head -1 || true)
  if [ -n "$cl" ] && [ "$cl" -nt "$O/.run-started" ]; then
    echo "--- the game's own crash report ($(basename "$cl")) ---" | tee -a "$log"
    sed -n '/Game State/p;/Streaming Requests/p;/TileHeap/p' "$cl" | tee -a "$log"
    echo "full report: $cl" | tee -a "$log"
  fi
  hashes_after "$log" || return $?
  local nodrv; nodrv=$(grep -c nodrv_CreateWindow "$log" || true)
  if [ "$nodrv" -gt 0 ]; then
    echo "ENVIRONMENT FAILURE: $nodrv nodrv_CreateWindow line(s): Wine had no X display, so window creation failed; this run is not a game gate result" | tee -a "$log"
    return "$ENV_FAILURE_RC"
  fi
}
case "${1:-build}" in
  build) require_inputs; build;;
  check) require_inputs; kit_provenance_line; check;;
  run) require SCARLETT_GAME SCARLETT_EXE; run "${2:-wine}";;
  help|*) echo "usage: launcher.sh build|check|run [wine|native]"; exit 1;;
esac
