# xgameruntime: xgameruntime.dll replacement

Replacement for the 11th GDK dependency of `game_scarlett_master.exe`: the DLL the game loads
dynamically from its own folder (`LoadLibraryExW(L"xgameruntime.dll", 0, 0x800|0xa00)`, call site
`0x1455e2a52`). The contract between the game and this DLL is in `CONTRACT.md`; this page is what the
kit does and how that was measured. Build: `bash build.sh`
(x86_64-w64-mingw32-gcc, C11, `-Werror`). Sources: `xgameruntime.c`, `xgameruntime.def`. No comments in the code.

## Exports: exactly 7

`DllCanUnloadNow`, `InitializeApiImpl`, `InitializeApiImplEx`, `InitializeApiImplEx2`, `QueryApiImpl`,
`UninitializeApiImpl`, `XErrorReport` — the same seven names the Microsoft PC build exports. The game resolves six of them with `GetProcAddress`
(`DllCanUnloadNow` is never asked for) and nothing else: no `HC*`, `Xbl*` or `XGame*` name is ever
looked up. Those functions live behind `QueryApiImpl` in the Microsoft DLL, as vtables of objects
selected by a 16-byte GUID that the caller passes.

## Stage 1 behaviour

| Export | Behaviour |
|---|---|
| `InitializeApiImplEx2(sdk, gdk, flags, options)` | Flags outside bits 0..3 fail with `E_INVALIDARG`. An sdk version above `0x6336.2712` (the version the game asks for, and the ceiling the Microsoft DLL checks) fails with `E_GAMERUNTIME_VERSION_MISMATCH` (`0x89240102`), the Microsoft code for that case; the gdk argument is not compared, as in the Microsoft DLL. Each failure has one debug line. Otherwise `S_OK`: bookkeeping. The line says so: "bookkeeping plus the XSystem API (console id, sandbox id); every other QueryApiImpl answers not supported". Nothing is written through `options`, which the game always passes as NULL. |
| `InitializeApiImpl`, `InitializeApiImplEx` | Forward to `InitializeApiImplEx2` with `options = NULL` (`flags = 0` for the first), as the Microsoft DLL does. |
| `QueryApiImpl(api_id, unknown, api)` | The XSystem class `{e349bd1a-fc20-4e40-b99c-4178cc6b409f}` with the iid `{1861cf2e-e18b-4834-a9f5-b4a4e6efb4cf}` (or IUnknown) returns the XSystem object described below; another iid of that class returns `E_NOINTERFACE` with `*api` NULL, as the reference object's QueryInterface does. Every other id writes nothing and returns `0x80070032` (`HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED)`), the value the Microsoft DLL itself returns for an id it does not implement, with one debug line naming the first two GUID fields. |
| `UninitializeApiImpl()` | Releases the bookkeeping, `S_OK`, one debug line. |
| `XErrorReport(error, message)` | One debug line carrying the HRESULT and the message. Returns nothing, writes nothing. |
| `DllCanUnloadNow()` | `S_OK` when not initialized, `S_FALSE` while initialized. |

R-quiet reading: `S_OK` from `InitializeApiImplEx2` covers only the bookkeeping (the call was accepted,
the version is one this DLL answers for). No field or return value anywhere claims that an API exists.
The "does the work exist" question is answered by `QueryApiImpl`, truthfully, on every call.

### XSystem (console id, sandbox id)

The object's vtable has the reference layout (`xgameruntime_pc_reference.dll` vtable `0x180324228`, whose
QueryInterface at `0x1801883b0` accepts this iid): slot 3 is the console id, slot 4 the Xbox Live sandbox id,
slots 5..11 return `E_NOTIMPL` with one debug line. Slot 3 copies the reference DLL's own constant
`00000000.00000000.00000000.00000000.00` (39 bytes; a smaller buffer gets `0x8007007A`, as in the reference).
Slot 4 needs 16 bytes (the reference checks `size >= 0x10`) and answers `RETAIL`, the value a retail console
reports. A launcher profile may set `SCARLETT_SANDBOX_ID` (1 to 15 characters of `A-Z a-z 0-9 . - _`, in the
environment or the launcher config); anything else answers `RETAIL` and logs why. The first call logs the
value it answers. The value is a run-profile setting, never a kit default.

Why: the title asks for the sandbox id at `0x143dda597` (`0x1455deaf4(0x20, buffer, &used)`, the class and iid
above, vtable offset `0x20`) and then calls `int3` at `0x143DDA76B` unless the id is `CERT`, `RKTR.99`,
`CERT.DEBUG` or starts with `RKTR`. Before this change the query answered not supported, the buffer stayed
empty, and every boot stopped there 35 s in.

### Why init must succeed and why that is honest

The game breaks on purpose (`int3` at `0x145A91C21`) when the init returns a negative HRESULT, and
it never checks a pointer before using the result of a successful `QueryApiImpl` (a NULL there is a
page fault, director probe A). So the honest place for "not supported" is `QueryApiImpl`, which the
game handles: measured, it calls `QueryApiImpl` nine times during boot, ignores each failure, and goes on.

## Measured result (Wine 11.21, the launcher's `run wine` on its overlay, 2026-11-30)

```
Loaded ...\overlay\<profile>\game\xgameruntime.dll ... native
[xgameruntime_kit] InitializeApiImplEx2: bookkeeping only, no API implementation is provided; every QueryApiImpl answers not supported (0x00000000)
[xgameruntime_kit] QueryApiImpl: no API implementation is provided for this id, not supported (0x80070032)   x9 (threads 24 and e8)
wine: Unhandled exception 0x80000003 in thread 24 at address 0000000145925915
```

The xgameruntime barrier is passed: the DLL loads, the six names resolve, init succeeds, nine queries
answer not supported with no fault. The game then stops at `0x145925915`, which is the GameInput path
(`GameInputCreate` returning a failure, from the system and gameinput modules), not this DLL.

## Verification

Every command below runs from `xgameruntime/` on a copy of this repository, with `xgameruntime.dll` beside
the test executable (Wine finds a builtin DLL in `system32` before the current directory).

| Check | Command | Result |
|---|---|---|
| `objdump -p` export names | `x86_64-w64-mingw32-objdump -p xgameruntime.dll \| grep -A2 'Ordinal/Name Pointer'` | 7 names, equal to the Microsoft list |
| `file` + sha256 of the tested DLL | `file xgameruntime.dll; sha256sum xgameruntime.dll` | PE32+ DLL x86-64, sha256 `d171f682…` |
| Host test: `LoadLibraryExW` + `GetProcAddress` for the 7 names != NULL, plus the contract (S_OK on the game's version and on a lower one, `0x89240102` on a higher sdk version, E_INVALIDARG on illegal flags, Query `0x80070032` with the out pointer untouched, Uninit S_OK, XErrorReport returns) | `WINEDEBUG=-all WINEDLLOVERRIDES=winedbg.exe=d wine test/xgameruntime_kit_test.exe` | 7 of 7 resolved, PASS (0 failures) |
| One `OutputDebugStringA` line per call (relayed by Wine) | the same run with `WINEDEBUG=+debugstr` | 14 lines = number of calls made by the test |
| Launcher `build` and `check`, real boot | not reproducible from this repository: the game and its overlay are outside it | xgameruntime.dll installed, "all referenced DLL names resolve beside the exe"; the boot loads it, init S_OK, 9 x not supported, no fault in this DLL |

The sha256 of the DLL that produced the boot log is the same as the hash of the build in this tree. A rebuild of the same sources may give a different hash (the mingw
linker is not bit-reproducible here), so always compare the hash in the boot evidence, not a hash
from another machine.

Reproduce: `bash build.sh`, then in a fresh Wine prefix with `WINEDLLOVERRIDES=winedbg.exe=d` run
`test/xgameruntime_kit_test.exe` with `xgameruntime.dll` beside it. The build fails (exit 2 or 3) when
the marker string is missing or the export set is not the seven names, so a stale DLL is never shipped.

## Not done (stage 2, design first)

- Only XSystem is behind `QueryApiImpl`. The other GUIDs the game passes (`CONTRACT.md` section 2) are not
  mapped to API names, and the vtable layout behind each is unread. Until that is read from the
  Microsoft reference and from the game's use of the returned pointer, no table can be written honestly.
- No HTTP (`HCHttpCall*`), no Xbox Live, by design at this stage.
- Launcher note: a launcher build on this tree now reports
  "rejected: 3" (`msvcp140.dll`, `vcruntime140.dll` found under `kit/` do not match the game's import
  table) and "installed from kit/: 1345"; the xgameruntime DLL itself is installed and verified by hash.
