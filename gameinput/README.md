# GameInput.dll (scarlett-kit M6, stage 1)

Replacement for the `GameInput.dll` import of `game_scarlett_master.exe` (imported by **ordinal 1**, no name:
`evidence/imports_by_dll.txt` line 33, IAT `0x146793f10`). M4's stub (`kit/system/out/GameInput.dll`) returns
`E_NOINTERFACE`, and the title fast-fails on that (`int3` at `0x145925915`, notes.md "M0-boot pass 6").
This module returns a real `IGameInput` object whose vtable is the one the official header declares.

Build (from the repository root): `bash gameinput/build.sh`
(`x86_64-w64-mingw32-g++` 16.2.1, C++17, `-Wall -Wextra -Wpedantic -Werror`). Sources: `gameinput_kit.cpp`
+ `gameinput_kit.def`. `evidence/gdk/GameInput.h` is included unchanged. No comment in the code.

## Which build the launcher installs

`launcher/scarlett.sh` (the director's file, rewritten 2026-11-30 20:30 +0700) takes its candidates only from each module's official
output and applies the module priority `system < graphics < xmem < xgameruntime < gameinput < dstorage` for the same file name,
so `kit/gameinput/GameInput.dll` replaces M4's stub (`kit/system/out/GameInput.dll`, `GameInputCreate` -> `E_NOINTERFACE`).
The director's M0 run of 20:31 loaded this module from `overlay/m0` (sha256 below). `build/GameInput.dll` is never
installed by the launcher: it is the tracing build (see below).

## What the title calls on this interface (static, from `evidence/text.asm`)

The title's accessor `0x1459258a0` returns `g_gameInput` (`0x149ab15e8`), creating it once with
`GameInputCreate` and `__fastfail`-ing on a negative HRESULT. Ten call sites then use these slots (offsets in the
vtable, verified against the header by `test/vtable_slots_test.c`):

| offset | header method | call sites | what the title does with the result |
|---|---|---|---|
| `0x20` | `GetCurrentReading` | `0x142211b88`, `0x1443a1cf5` | needs `hr >= 0 && reading != NULL`, else treats the pad as having no new reading |
| `0x28` | `GetNextReading` | `0x1443a1e49` | same test |
| `0x30` | `GetPreviousReading` | `0x142211c2f` | same test |
| `0x48` | `RegisterDeviceCallback` | `0x14592586a` (kind `0x40000`, statusFilter `GameInputDeviceConnected`, enumeration `GameInputBlockingEnumeration`, callback `0x142211cc0`), `0x1443a109f` (kind `0x10` keyboard, same filter and enumeration, callback `0x1443a11d0`) | return value ignored; each site passes 7 arguments (device NULL, kind, status, enumeration, context, callback, `&token`), the `RegisterDeviceCallback` signature, never the 6-argument `RegisterReadingCallback` |
| `0x68` | `UnregisterCallback` | `0x142211010`, `0x1443a1bb3` | return ignored |
| `0x80` | `FindDeviceFromId` | `0x1422127a5` | needs `hr >= 0 && device != NULL`, else "no device" |

So no call site requires a device or a reading to exist. The three reading getters are the only ones whose
result the title tests, and a failure HRESULT with a NULL out pointer is a handled path there.

## Stage 1 behaviour (honest: no device exists)

- `GameInputCreate`: `S_OK` and a heap object with an atomic refcount (`InterlockedIncrement/Decrement`),
  `QueryInterface` succeeds for `IID_IUnknown` and `IID_IGameInput` (`11BE2A7E-4254-445A-9C09-FFC40F006918`), `E_NOINTERFACE` otherwise, `E_POINTER` for a NULL out pointer.
- `GetCurrentTimestamp`: the real `QueryPerformanceCounter` clock in microseconds (`kit_timestamp.h`: `(q / f) * 1e6 + (q % f) * 1e6 / f`, no 64-bit overflow; the title compares timestamps; a constant 0 would be a lie about time, not about devices).
- `GetCurrentReading`: `GAMEINPUT_E_READING_NOT_FOUND` (`0x838A0003`) and `NULL`. The task text named `S_FALSE`; that contradicts the header's `_COM_Outptr_` contract (NULL only on failure) and the sibling getters, so the director's decision on review  finding 6 took the header's own code. The title only tests `hr >= 0 && reading != NULL`, so both values are a handled path there.
- `GetNextReading` / `GetPreviousReading` / `GetTemporalReading`: `GAMEINPUT_E_READING_NOT_FOUND` (`0x838A0003`) and `NULL` (no history exists).
- `RegisterReadingCallback` / `RegisterDeviceCallback` / `RegisterGuideButtonCallback` / `RegisterKeyboardLayoutCallback`: `S_OK` with a nonzero token; the callback is recorded and **never invoked** (no device, so no event).
- `StopCallback` / `UnregisterCallback`: operate on the recorded token; `UnregisterCallback` returns `false` for an unknown token. Tokens are `(serial << 32) | index + 1` with a per-slot serial that increases on every registration, so a stale token never reaches a newer registration.
- `EnableOemDeviceSupport`: records vendor, product, interface and collection (a table of 32; an entry already present answers `S_OK` again) and enables nothing: `S_OK` is the bookkeeping only. A 33rd distinct device is not recorded and answers `E_OUTOFMEMORY`.
- `FindDeviceFrom*`: `GAMEINPUT_E_DEVICE_NOT_FOUND` (`0x838A0002`) and `NULL`.
- `CreateAggregateDevice`: `E_NOTIMPL`. `SetFocusPolicy`: no-op.
- `CreateDispatcher`: `S_OK` and a dispatcher whose `Dispatch` returns `false`. `OpenWaitHandle` returns a **duplicated** handle (`DuplicateHandle`, `DUPLICATE_SAME_ACCESS`) of a manual-reset event that is never set: the caller owns that handle and closes it (the official contract), the dispatcher's own event stays alive until `Release`.
- `IGameInputReading`, `IGameInputDevice`: not implemented in stage 1 (nothing ever hands one out). Their layout is proved against the header by `test/vtable_slots_test.c` (Reading 25 slots, Device 22).

No gamepad reading is ever fabricated.

## Verification (raw outputs in `test/`)

Revision 3: `GameInput.dll` sha256 `71c4977c3dc4617a5af5bdc6025cb06cbf300896a2382b1223bcaba207a918a0`, 998,481 B, imports `KERNEL32.dll` + `msvcrt.dll` only.
The build is reproducible (`-Wl,--no-insert-timestamp`): two consecutive builds give byte-identical DLLs and test
executables (`test/evidence-reproducible-build.txt`). For a review that rebuilds, the stable identity of the code is the
`.text` section hash (`python3 section_hashes.py GameInput.dll`): `8d2c8d5a1aac25e22fb5d1fd28c8391f3cd0b05611eac84a14499b7b8c725726`.
Source `gameinput_kit.cpp` sha256 `e7c2dae97fc30ca8e718e06d9a521d6322d527d88978a3cfaff52ea4313b31c1`.

Revision history: revision 1 (sha `1c736840…`, first APPROVE-less run), revision 2 (review round 2 APPROVE,
sha `8dba47ae…`), revision 3 (this one: `EnableOemDeviceSupport` answers `E_OUTOFMEMORY` when its table is full, README
line fixed, reproducible link).

| Check | File | Result |
|---|---|---|
| two consecutive builds compared with `cmp` and `sha256sum` (both DLLs and both test executables) | `evidence-reproducible-build.txt` | 4 of 4 byte-identical; PE `TimeDateStamp` = 0 |
| vtable slot order from the official header, C `CINTERFACE` layout (`IGameInputVtbl` 22 slots, Reading 25, Device 22, Dispatcher 5), plus the timestamp conversion of `kit_timestamp.h` against a 128-bit reference with a negative control (the naive product overflows in 2 of 7 cases) | `evidence-vtable-slots.txt` | checks=42 failures=0 |
| the vtable of `KitInput` read from the final DLL (`.rdata`, Itanium layout) with `nm -C` names: slot 9 = `0x48` = `RegisterDeviceCallback`, destructors at slots 22/23 after `SetFocusPolicy` (21) | `evidence-vtable-dump.txt` | 24 slots, matches the header |
| `objdump -p`: ordinal 1 = `GameInputCreate`, also by name; import table of the game needs exactly ordinal 1 | `evidence-exports-vs-imports.txt`, `../exports.txt`, `../objdump-p.txt` | 1 export, `+base[1] GameInputCreate` |
| host test in a fresh Wine prefix (`WINEDLLOVERRIDES=winedbg.exe=d`), every call through the official header: ordinal 1 == name, `GameInputCreate`, `QueryInterface` x4, refcount 1->2->3->2->1->0, clock, `GetCurrentReading` = `READING_NOT_FOUND` + NULL, token reuse refused (stale token cannot unregister a new registration), dispatcher wait handle duplicated per call and owned by the caller, `EnableOemDeviceSupport` table boundary (32 recorded, 33rd distinct refused with `E_OUTOFMEMORY`, a recorded entry still `S_OK`), all 22 methods | `evidence-host.txt` | checks=46 failures=0, exit 0 |
| `file` + sha256 of the DLL and sources, plus every section hash (`section_hashes.py`) | `evidence-file.txt`, `../file.txt` | PE32+ DLL x86-64, static (`KERNEL32` + `msvcrt` only) |
| tracing build (`build.sh` also builds `build/GameInput.dll` with `-DKIT_TRACE`): every method the title calls prints `[gameinput_kit] <MethodName> self=<ptr>` to stderr and `OutputDebugStringA`; same test, 89 lines | `evidence-trace.txt` | checks=46 failures=0, exit 0 |
| launcher `scarlett.sh build` in profile `kit-m6check` (the director's launcher of 20:26 +0700, before the module priority `gameinput > system` existed) | `evidence-launcher-build.txt`, `-summary.txt` | import table 68 DLLs, 21 beside the exe, 0 Xbox-specific missing; this DLL passes `verify_exports` (ordinal 1 present). Historical: with that launcher revision M4's stub was installed over it; the launcher of 20:30 installs this module (the director's run below loaded it) |

| real boot, the director's run: `overlay/m0`, `GameInput.dll` = revision 1 of this module (sha256 `1c736840…`), `scarlett.sh run wine` 2026-11-30 20:31 +0700 | `evidence-m0-boot.txt` (log copied unedited) | the `GameInputCreate` gate is passed: no message from the old stub, no `int3` at `0x145925915`; the title goes on to `DStorageGetFactory` and stops at its own `int3` at `0x141D8E51C` (`IDStorageFactoryX::SetStagingBufferSize(0x2000000)` returned `E_NOTIMPL` from M4's XCRDAPI). The director's later runs of 20:51-20:53 +0700 loaded revision 2 (`8dba47ae…`) from `overlay/m0` and passed the same gate; revision 3 has not been run in the real boot (the director's `launcher/scarlett.sh build` installs it from this folder) |

Reproduce: `bash build.sh` (twice, compare `sha256sum GameInput.dll`), then in a scratch dir with `GameInput.dll` beside it run
`WINEDEBUG=-all WINEDLLOVERRIDES=winedbg.exe=d wine test/gameinput_kit_host_test.exe` and `wine test/vtable_slots_test.exe`.

## Tracing build for the real boot (`build/GameInput.dll`)

The director's note on the issue asks that slot -> method names be proven by the compiler, not typed from memory. The
module is compiled twice from the same source: `GameInput.dll` (silent) and `build/GameInput.dll` (`-DKIT_TRACE`), where
each `IGameInput` override prints `[gameinput_kit] <MethodName> self=<ptr>` before it runs. For a diagnostic M0 run the
director copies `build/GameInput.dll` over `overlay/m0/game/GameInput.dll`; the Wine log (`+debugstr`) then names every
method the title calls at `0x20`, `0x28`, `0x30`, `0x48`, `0x68`, `0x80`. The trace build is for that one run only:
the quiet build is the deliverable.

The names were also fixed without running the game: `KitCom` inherits the official interface, the compiler rejects any
signature that does not match, and `test/vtable_slots_test.c` reads the slot index of each method from the header's own
C vtable struct (`IGameInputVtbl`: 22 slots). The game's offsets map to
`0x20 GetCurrentReading`, `0x28 GetNextReading`, `0x30 GetPreviousReading`, `0x48 RegisterDeviceCallback`,
`0x68 UnregisterCallback`, `0x80 FindDeviceFromId` (`test/evidence-vtable-dump.txt`: the vtable of `KitInput` read from the
final DLL). An earlier revision of this README and of the closing comment named `0x48` as
`RegisterReadingCallback`; that was wrong (review, finding 1) and matters for stage 2: the title finds its pads
through the **device** callback with blocking enumeration, so stage 2 must call that callback synchronously inside
`RegisterDeviceCallback` for every connected device.

## Stage 2 (real input) — not started

Not designed and not implemented: it waits for stage 1 being proven in the real boot (`DESIGN.md` first, director approval).
