# Launcher

`tools/launcher.sh` builds an overlay folder for the unmodified game exe with the replacement DLLs beside it, checks every DLL against the exe's import table, and runs the exe from that overlay through Wine. It never writes into the game folder: the overlay links every game file and parks the shipped GDK DLLs it replaces in `overlay/<profile>/original/`.

## Commands

| Command | What it does |
|---|---|
| `tools/launcher.sh build` | (Re)creates `overlay/<profile>`, links the game files, installs the module outputs of `SCARLETT_KIT` and the upstream D3D12 runtime, builds or reuses the [DXIL cache](#dxil-cache), then runs `check` |
| `tools/launcher.sh check` | Preload check: every DLL in the import table and every DLL name the exe references dynamically (UTF-16 and ASCII strings) must resolve beside the exe, and every GDK DLL there must export what the import table asks for |
| `tools/launcher.sh run [wine\|native]` | Display preflight, then runs the exe from the overlay (`wine` by default) |

The launcher installs module outputs; it does not build them. Build the modules first with the commands in the [README](../README.md#03--try-it).

Candidates are taken only from each module's official output: `system/first-party/*.dll`, `system/out/*.dll`, `graphics/build/d3d12_xs.dll`, `xmem/xmem.dll`, `xgameruntime/xgameruntime.dll`, `gameinput/GameInput.dll`, `dstorage/out/*.dll`. For the same file name a later module replaces an earlier one, in the order `system`, `graphics`, `xmem`, `xgameruntime`, `gameinput`, `dstorage`; inside `system`, a `system/out` file replaces a `system/first-party` file of the same name. A candidate whose exports do not match the import table is rejected and counted.

`gameinput/GameInput.dll` is required, not optional: `build` refuses with an integrity failure when it is missing, when it is older than the `gameinput/` sources, or when a leftover `system/` stub is still on disk. `dstorage/out/XCRDAPI.dll` is required the same way: `build` refuses when it is missing, older than the `dstorage/` sources, or a leftover `system/` stub is on disk. The same refusal covers every DLL another module owns (`d3d12_xs.dll`, `xmem.dll`, `xgameruntime.dll`): a `system/out` or `first-party` copy of one of those names is a silent fallback for a module that was never built, so `build` stops before installing it. Every `system/out` DLL is checked the same way: `build` refuses when one is older than the `system/` sources, because a stale system DLL is exactly how the dead stub reached the overlay. The remedy is `make -C system clean all`: make relinks only the DLL whose own inputs changed, so one edited source leaves every other system DLL stale to the launcher. The title int3s at `game+0x5925915` the moment `GameInputCreate` returns a failure, so a profile whose GameInput is not the one from `gameinput/` must never be called a build.

## Kit provenance

`build` writes `overlay/<profile>/kit-build.txt`: the kit commit the DLLs were installed from, the shaders submodule pin, whether the kit tree had uncommitted changes, which installed DLLs were older than their module sources, and the sha256 of every installed DLL. `run` writes a `# kit <sha> ok|STALE: <reasons>` line as the first line of every run log, and `check` prints the same line, so every log names the code that ran. The line is `STALE` when the code the game loads cannot be the recorded commit build: the kit tree was dirty at build time, a DLL was older than the sources it should have been rebuilt from, or a DLL in `kit/` or `game/` no longer matches the build manifest. Facts that do not hide the code (a feature branch build, a checkout that moved on after the build, a launcher run from another checkout) are named inside the `ok` variant instead. The check sees the module build inputs (C/C++ sources, headers, defs, asm, the Makefile and build.sh of each module, and the xmem submodule) and not the GDK headers or the vendored `pc_headers`, so a header-only change is invisible to it. The line on its own does not stop a run: replaying an older DLL on the same overlay stays possible, but the log says so. A profile that produces evidence is stricter. `CERT` and `m0` (or whatever `SCARLETT_EVIDENCE_PROFILES` names) start only when the first line is `ok` **and** the kit commit in the build manifest is a descendant of the fetched `origin/main`, read through the remote-tracking ref `refs/remotes/origin/main` so that a local branch or tag named `origin/main` cannot stand in for it. For those profiles a missing `origin/main` or a kit commit outside its history is a reason inside that same first line, so a log whose first line says `ok` is the only one that reads as evidence; otherwise `run` repeats the line, prints `PROVENANCE FAILURE` and exits 71 without starting Wine. The gate never fetches on its own, so `origin/main` is the last ref you fetched: `git -C <kit> fetch origin` first when the branch may have moved.

`SK_ALLOW_STALE=1` in the environment runs an evidence profile anyway, as an experiment. The log then starts with `# kit <sha> STALE-OVERRIDE: <reasons>` instead of `STALE:`, carries a `STALE-OVERRIDE:` banner line, and records `allow_stale=1` and `evidence_profiles=<list>` in the run identity line, so a run that used the override can never be read as evidence. The variable is deliberately not read from `tools/launcher.env`: an override must be typed per run.

## Running safely

Use the launcher, never the game exe directly. The launcher builds its own overlay, parks the console DLLs rather than touching them, and isolates the run's network. Run one game instance at a time; a second run on the same overlay is refused while the profile is locked. If you experiment with the launcher, do it on your own overlay name and delete the overlay afterwards.

## Configuration

Every value comes from the environment or from a local config file, `tools/launcher.env` by default, which git ignores. The file holds `KEY=value` lines without quotes or expansion; the launcher reads only the keys listed below, and a value already set in the environment wins over the file.

```sh
SCARLETT_GAME=/path/to/installed/game
SCARLETT_EXE=<game exe file name>
SCARLETT_IMPORTS=/path/to/imports_by_dll.txt
```

Required:

| Variable | Meaning |
|---|---|
| `SCARLETT_GAME` | Folder of the installed game, read only |
| `SCARLETT_EXE` | File name of the game exe inside `SCARLETT_GAME` |
| `SCARLETT_IMPORTS` | Import list of the exe, needed by `build` and `check`: per imported DLL a `## <dll> (<count>)` line followed by one `  iat=0x<va> ord=<ordinal\|<none>> hint=<hint> <name>` line per function, as read from `objdump -p` of the exe |

Optional:

| Variable | Meaning | Default |
|---|---|---|
| `SCARLETT_KIT` | Kit checkout whose module outputs are installed | the repository that holds the script |
| `SCARLETT_WORK` | Work folder; overlays live in `$SCARLETT_WORK/overlay/<profile>` | `${XDG_STATE_HOME:-$HOME/.local/state}/scarlett-kit` |
| `SCARLETT_PROFILE` | Overlay name | `default` |
| `SCARLETT_UPSTREAM_D3D12` | Folder with `d3d12.dll`, `d3d12core.dll` and `dxgi.dll` (vkd3d-proton) | `$SCARLETT_WORK/overlay/runtime-upstream` |
| `SCARLETT_HOST` | `wine` installs the upstream D3D12 runtime into the overlay; any other value leaves d3d12, d3d12core and dxgi to the OS | `wine` |
| `SCARLETT_CONFIG` | Config file | `$SCARLETT_KIT/tools/launcher.env` |
| `SCARLETT_DXIL_CACHE` | Use this prebuilt DXIL cache folder as it is, instead of the one `build` names and builds | unset |
| `SCARLETT_EVIDENCE_PROFILES` | Space-separated profile names whose `run` refuses a stale or non-descendant kit tree. Read from the environment only, never from the config file, because one config line must not be able to turn the gate off | `CERT m0` |
| `SK_ALLOW_STALE` | `1` lets an evidence profile run from such a tree; the log is marked `STALE-OVERRIDE` and is not evidence. Read from the environment only, never from the config file | unset |
| `SCARLETT_DXC` | dxc binary used to build the DXIL cache | `$SCARLETT_KIT/../tools/dxc/bin/dxc` |
| `WINE` | Wine binary | `wine` |
| `WINEPREFIX` | Wine prefix | `<overlay>/wineprefix` |
| `GATE_RUN_TIMEOUT` | Seconds before the run is stopped | `60` |
| `GATE_REBOOT_PREFIX` | `1` re-initialises the Wine prefix before the run | `0` |
| `XMEM_KIT_ALIAS` | Arena alias mode passed to `xmem.dll` | `mirror` |

Requires `x86_64-w64-mingw32-objdump`, `objdump`, `strings`, `xdpyinfo` and Wine 11 or newer. When `unshare -rn` works, the game runs without network access.

## DXIL cache

`d3d12_xs.dll` resolves each console shader to PC DXIL from the folder named by `SK_DXIL_CACHE`. `build` names that folder `$SCARLETT_WORK/dxil-cache/<SK_DXIL_LIFTER_VERSION>-<shaders pin>-rpf<size of shaders.rpf>-<its mtime in epoch seconds>`. Size and mtime are read without hashing the 400 MB archive: a game update or a copy that resets the mtime gets a new folder and one rebuild, while an archive rewritten in place with the same size and a restored mtime would still reuse the old folder. That folder never serves wrong DXIL, because files are looked up by a content key of the console blob and each header carries the source sha256; changed shaders would show up as `cache_miss`. When the folder has no `.complete` stamp, `build` runs `graphics/tools/dxil_cache.py` over `$SCARLETT_GAME/shaders.rpf` with the lifter of the pinned `shaders` submodule, then moves the finished folder into place, so a cache is never half written. The build log stays in the folder as `build.log`. `build` refuses with 78 when the `shaders` checkout is not at the commit the kit pins, has local edits, or `SCARLETT_DXC` is missing; run `git submodule update --init shaders` first. A folder of that name without `.complete` (an interrupted build) is refused with 78 before building; remove it and run `build` again. A new lifter version, shaders pin or game build gets a new folder.

`run` exports `SK_DXIL_CACHE` as an absolute path (`Z:\...` under Wine) and logs `dxil cache: SK_DXIL_CACHE=<path> (<n> .dxil files in <folder>)`. When the folder cannot be named or is not built, the run log says so in a `WARNING` line.

When the device is created the kit logs `dxil cache: dir=<path> files=<n> lifter=<version> not_lifted=<m> source=<SK_DXIL_CACHE or default>`, with a `WARNING` when the folder does not exist or holds no `.dxil` file. `dxil_cache.py` writes an empty `<key>.notlifted` file for every shader the lifter or dxc rejected, so the kit tells the outcomes apart. `CreatePipelineState: translate summary ok=<n> blocked=<n> cache_miss=<n> not_lifted=<n> dxil_refused=<n> other=<n> create_failed=<n> rect_gs=<n> rect_gs_missing=<n>` splits the blocked pipelines by the first shader stage that did not resolve: `cache_miss` (no file for its key), `not_lifted` (the lifter or dxc rejected it), `dxil_refused` (the file exists but its header, lifter version or source hash does not match; a `dxil cache refused:` line names the reason), `other` (both stages resolved, or the stage had no usable blob, and the translation still refused). `rect_gs` counts rect-list pipelines built with their rect geometry shader, `rect_gs_missing` the ones refused because the cache has none for the VS output signature; `launcher.sh build` adds the missing ones to a reused cache with `graphics/tools/rect_gs.py` and stamps it `.rect-gs`.

## Display preflight

Without a usable X display Wine falls back to its `nodrv` driver: window creation returns NULL and the boot stops early with nothing in the log that points at the display. `run` therefore checks the display before `wineboot` and before the game, in both modes:

1. `DISPLAY` from the environment, else from the user session (`systemctl --user show-environment`).
2. `XAUTHORITY` from the first existing file of: the environment, the user session, the newest `$XDG_RUNTIME_DIR/xauth_*`, `~/.Xauthority`.
3. `xdpyinfo` must open the display within 10 seconds.

A failure prints `ENVIRONMENT FAILURE: display preflight failed: <reason>` and exits with 69 without starting Wine. Run from the desktop session, or export `DISPLAY` and `XAUTHORITY` of that session.

## Run log

Each run writes `overlay/<profile>/logs/run-<time>.log`: a `# run identity:` line (time, profile, host, xmem alias, display, X authority file, preflight result), a `# sha <sha256 prefix> <dll> <resolved path>` line for every DLL in `overlay/<profile>/game` written right before Wine starts, the Wine output with `WINEDEBUG=+loaddll,+debugstr` unless set, `exit=<code>` of the game, the matching lines of the game's own crash report when one was written, and a `# sha-after` line per DLL hashed again after the game exits. Hashes come from the file each `game/` entry resolves to (`readlink -f`), which is the file Wine loads, not from the `kit/` copies that `build` keeps.

When a DLL differs between the two blocks, appears or disappears, the log gets `INTEGRITY FAILURE: <dll> <before> -> <after>` (`missing` for an absent file) and the launcher exits with 70: the log cannot name the code that ran, so the run is not a game gate result.

## Profile lock

`build` and `run` hold an exclusive `flock` on `overlay/<profile>/.profile.lock` until they exit, so no build can replace DLLs in a profile while its game runs, and no two runs share one profile. The lock file names its holder. A second `build` or `run` on a held profile does not wait: it prints `PROFILE BUSY: profile <p> is in use by pid <n> since <time> (<command>)` and exits with 75. Wine and the game do not inherit the lock, so a lingering `wineserver` never holds a profile after the launcher exits. `check` reads only and takes no lock. Install DLLs into a profile only through `build`; a copy into `overlay/<profile>/game` by hand shows up in the `# sha` block or as an integrity failure. Wine's `G:`, `T:` and `D:` drives map to the game folder, `overlay/<profile>/scratch-T` and `overlay/<profile>/persistent-D`.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | `build`/`check`: every referenced DLL resolves and every GDK DLL matches the import table. `run`: the run finished; the game's own code is the `exit=` line of the run log (124 = stopped by `GATE_RUN_TIMEOUT`) |
| 1 | `build`/`check`: a DLL is missing or does not match the import table; or an unknown command |
| 69 | Environment failure: the display preflight failed, or Wine logged `nodrv_CreateWindow`. The run says nothing about the kit; fix the session and run again |
| 70 | Integrity failure: a DLL in `overlay/<profile>/game` changed while the game ran. The run says nothing about the kit; find who wrote into the profile and run again |
| 71 | Provenance failure: `run` on an evidence profile found a stale build manifest or a kit commit that is not a descendant of the fetched `origin/main`. The game was not started; fetch, update to `origin/main`, rebuild |
| 75 | Profile busy: another `build` or `run` holds the profile lock. Nothing was changed; wait for it or use another `SCARLETT_PROFILE` |
| 78 | Configuration failure: a required variable is unset or names a file that does not exist; for `run`, also an overlay without the exe (the profile was never built); for `build`, also a `shaders` checkout that is not the pinned commit, or a DXIL cache build that failed |
