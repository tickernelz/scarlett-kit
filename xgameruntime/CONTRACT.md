# CONTRACT: xgameruntime.dll as game_scarlett_master.exe (1.0.2.1) uses it

Sources, all read-only:
- GAME = the retail `GTA6.Xbox.v1.0.2.1/game_scarlett_master.exe` from the owner's installed copy (never modified, never run outside the launcher)
- REF = Microsoft PC build, `evidence/xgameruntime_pc_reference.dll` (GDK 261000 `windows/bin/x64`), disassembly `evidence/xgameruntime_pc_reference.asm`, exports `evidence/xgameruntime_pc_exports.txt`
- RUN = director's boot logs `overlay/m0/logs/m0relay3.log`, `m0run12.log`, `m0run13.log`

Legend: **[F]** fact read from a binary or a log, with the address or file:line. **[I]** inference. **[U]** unknown.

## 0. There is no header for this API

[F] No GDKX header names `InitializeApiImpl`, `QueryApiImpl`, `XErrorReport`, `UninitializeApiImpl`: 0 hits in the 213 headers under `Microsoft GDK/261000/windows/include` plus the small text files of the ZIP (director scan, 2026-11-30). Everything below is therefore "from binary", never "from header".

## 1. How the game reaches the DLL

[F] GAME `0x1455e2910`: `GetModuleFileNameW` → `wcsrchr` → `wcscat_s(\"xgameruntime.dll\")` → `GetFileAttributesW`. `0x1455e29dc`: state 2 → `LoadLibraryExW(L"xgameruntime.dll", 0, 0xa00)`, state 1 → flag `0x800` (`0x1455e2a3b` / `0x1455e2a43`). Handle is kept in GAME `0x146e04ea0`.
[F] RUN m0relay3.log:498085: `LoadLibraryExW(L"xgameruntime.dll",0,0x800) → c0000135` when the DLL is absent.
[F] GAME `0x1455e2a70` (init, under SRW lock `0x146e04e80`) resolves exactly six names through `GetProcAddress` (IAT `0x146793530`), each stored in a global:

| call site | name string | stored in |
|---|---|---|
| `0x1455e2ae1` | `0x14678d8b8` `QueryApiImpl` | `0x146e04eb0` |
| `0x1455e2b06` | `0x14678d8e0` `InitializeApiImpl` | `0x146e04eb8` |
| `0x1455e2b2d` | `0x14678d4d8` `InitializeApiImplEx` | `0x146e04ec0` |
| `0x1455e2b54` | `0x14678e1a8` `InitializeApiImplEx2` | `0x146e04ec8` |
| `0x1455e2b85` | `0x14678d550` `XErrorReport` | `0x146e04ed0` |
| `0x1455e2bbd` | `0x14678d8c8` `UninitializeApiImpl` | `0x146e04ed8` |

[F] Gate `0x1455e2be2..0x1455e2c14`: `QueryApiImpl` != NULL; (`InitializeApiImplEx` != NULL) or (`InitializeApiImplEx2` != NULL and `InitializeApiImpl` != NULL); `XErrorReport` != NULL; `UninitializeApiImpl` != NULL. Otherwise `0x1455e2d53`: `ebx = 0x89240101` (`E_GAMERUNTIME_DLL_NOT_FOUND`).
[F] The game never calls `GetProcAddress` for any `HC*`, `Xbl*`, `XGame*` name: the 51 strings of `evidence/xgameruntime_symbols_used.txt` have no code reference (0 `lea` targets and 0 pointer entries in GAME). [F] REF exports exactly 7 names and 0 of the 51.
[F] `WinMain` → `0x1456a1e55 call 0x145a91bd0` → `0x145a91bd8 call 0x1455dcf74` (`jmp 0x1455e2a70`) → `test eax,eax; js 0x145a91c21` → `int3`. A negative HRESULT from the init is a deliberate break in the game.

## 2. The seven exports

### DllCanUnloadNow
[F] REF exports it (RVA `0xfaf70`). [F] GAME never calls it (not among the resolved names).
[I] Standard COM meaning: S_OK = may unload, S_FALSE = stay loaded. The kit returns S_FALSE while initialized.

### HRESULT InitializeApiImplEx2(UINT64 sdk, UINT64 gdk, UINT32 flags, void *options)
Caller side [F]:
- GAME `0x1455e2c72..`0x1455e2c98`: `rcx = 0x633600002712`, `rdx = 0x65f400001edd`, `r8 = flags | 6`, `r9 = rbp`; result in `eax`, `js` = fail.
- `rbp` is the second argument (`rdx`) of the init function `0x1455e2a70` (`0x1455e2a87 mov rbp,rdx`). The init has exactly two callers in GAME, and both zero `edx`: `0x1455dcf78` (`jmp`, from `0x1455dcf74 xor edx,edx; xor ecx,ecx`) and `0x1455de06e` (`call`, after `0x1455de069 xor edx,edx`). So `options` is always NULL in the game.
- After success GAME only does `test rbp,rbp` (`0x1455e2d15`): non-NULL and `0x146e04ec8 == NULL` → `UninitializeApiImpl()` then `XErrorReport(0x89240100, L"…")`. The game never reads or writes `*rbp`.
Implementation side [F], REF `0x180017fe0`:
- `InitializeApiImpl` (`0x180017fb0`) = `r8 = r9 = 0; jmp Ex2`. `InitializeApiImplEx` (`0x180017fd0`) = `r9 = 0; jmp Ex2`.
- `flags & ~0xF` ≠ 0 → `0x80070057` (E_INVALIDARG). So bits 0..3 are the only defined flags.
- `flags & 2` ≠ 0 → `arg1_hi = rcx >> 32`, `arg1_lo = ecx`, `arg2_hi = rdx >> 32`, `arg2_lo = edx`. With bit 2 of the game's request (`0x6`): `rdi = 0x6336`, `r12 = 0x2712`, `rbx = 0x65f4`, `eax = 0x1edd`.
- `0x1800180ed..`0x180018104`: `rdi > 0x6336` (`ja`), or `rdi == 0x6336` and `r12 > 0x2712` (`jbe 0x1800181a5` accepts any lower or equal low part), goes to `0x18001810a..0x180018178`, which ends in `ebx = 0x89240102` (`E_GAMERUNTIME_VERSION_MISMATCH`). So only the first argument is compared, and it is a **maximum accepted SDK version**, not an id. The second argument (GDK) is not compared on this path; it is only passed on for reporting.
- `r9` (`options`): `test r14,r14`; when non-NULL REF **reads** `BYTE [r14+4] & 2` (`0x1800180d6`) and passes `r14` down as an argument. REF never stores an object through it.
[I] The two 64-bit values are the SDK and GDK version the game was built against: `0x6336.2712` = 10.0.26100.10002, `0x65f4.1edd` = 26100.7901 (the 0x65f4 = 26100 match is the evidence; the meaning of 0x6336 is inferred from the split).
[U] What REF does with `options` beyond the flag byte; what the other flag bits (0x1, 0x8) mean.
Kit behaviour: flags outside bits 0..3 fail with `E_INVALIDARG` (the REF code for that case, `0x18070057` at `0x18001805d`). An SDK version above `0x6336.2712` fails with `0x89240102`, as REF does. The GDK argument is not checked, as REF does not check it. Otherwise `S_OK` and bookkeeping only. It writes nothing through `options`.

### HRESULT QueryApiImpl(const void *api_id, void *unknown, void **api)
Caller side [F]:
- GAME `0x1455de048` is the dispatcher every API call goes through: `rcx = request pointer`, `rdx` = caller's second argument, `r8` = caller's third argument; the call goes through the guard `0x1456a2070`; result `eax`.
- `0x1455de08e`: `eax == 0x80040154` (REGDB_E_CLASSNOTREG) is rewritten to `0x89240107` (`E_GAMERUNTIME_MISSING_DEPENDENCY`) and reported through `XErrorReport(ecx = 0x89240107, rdx = 0x14678eec0 "XGameRuntime is missing required dependencies, run GamingRepair.exe to resolve.")`. Any other value is returned as is.
- 160 call sites call the dispatcher, and every one of them loads `rcx` with `lea rcx,[rip+X]` where X is one of 17 sixteen-byte values in `.rdata` `0x145f41020..`0x145f411f0`. These are GUIDs, e.g. `0x145f41050` = `{8836FE87-EDB9-4FE3-8DAD-05F0D2CD5B40}` (21 callers), `0x145f41190` = `{0DD112AC-7C24-448C-B92B-3960FB5BD30C}` (43 callers).
- After a successful query the wrapper calls through the returned pointer, e.g. `0x1455dca99`: `call *(vtbl+0x18)`; `0x1455dd112`: `vtbl+0x48`.
- RUN m0run13.log: a probe that wrote through `rdx`/`r8` faulted on a write to `0x145F41040`, which is `.rdata` of GAME. So `rdx`/`r8` are not output pointers the DLL may write unconditionally.
Implementation side [F], REF `0x1800185b0`: walks the table `0x180435410..`0x1804354d8` (stride 8 = one object pointer per entry); for each object calls `vtbl[1](obj)` → a pointer to a 16-byte id; compares `[id] == [rcx]` and `[id+8] == [rcx+8]`; on a match returns `vtbl[2](obj, rdx, r8)` (HRESULT); no match → `0x80070032` (HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED)).
[I] `api_id` is the GUID of the API the caller wants; the returned pointer is an object with a vtable whose slots are the HC*/Xbl*/XGame* functions. `unknown`/`api` are the two arguments REF hands to the matched object's query slot.
[U] Which GUID maps to which API (the names behind the 17 GUIDs), and the vtable layout behind each.
Kit behaviour: writes nothing through any argument and returns `0x80070032` for every id, the value REF itself returns for an unknown id.

### HRESULT UninitializeApiImpl(void)
[F] GAME `0x1455e2d26` calls it with no arguments set. [F] REF RVA `0x18720`. [I] Releases what init acquired. Kit: releases the bookkeeping, returns S_OK.

### void XErrorReport(HRESULT error, const char *message)
[F] GAME `0x1455e2c33`: `ecx = ebx` (the HRESULT), `rdx = 0x14678ee10` (a string), `r8` not set by this site (it still holds a function pointer from `0x1455e2c30`). GAME `0x1455de0ad`: `ecx = 0x89240107`, `rdx = 0x14678eec0`, `r8` not set. Two arguments. The return value is never used.
[I] A diagnostic sink: REF logs the error with the message.
Kit behaviour: emits one `OutputDebugStringA` line carrying the HRESULT and the message, writes nothing, returns.

### InitializeApiImpl(UINT64, UINT64) and InitializeApiImplEx(UINT64, UINT64, UINT32)
[F] GAME `0x1455e2cef..`0x1455e2d00` calls `InitializeApiImplEx` with `ecx = 0x6336`, `edx = 0x2712` only when `InitializeApiImplEx2` is NULL (the fallback). [F] REF `0x180017fd0` forwards to Ex2 with `options = NULL`; `0x180017fb0` also with `flags = 0`.
Kit behaviour: same forwarding.

## 3. What the game does with each outcome (measured)

| DLL behaviour | Game behaviour | Evidence |
|---|---|---|
| any of the 6 names missing from the DLL | init returns `0x89240101`, `int3 0x145A91C21` | RUN m0relay3 (DLL absent), director probe with 51 HC* names |
| `InitializeApiImplEx2` returns a negative HRESULT | the HRESULT is read, `QueryApiImpl` is never called, `int3 0x145A91C21` | kit commit f3d70b3 (`evidence-boot.txt` of that commit), director probe B |
| `InitializeApiImplEx2` returns S_OK, `QueryApiImpl` returns `0x80070032` | `QueryApiImpl` is called 9 times (threads 24 and e4), every failure ignored, boot continues to `GameInputCreate` | RUN m0run12.log (director probe3) |

[U] The GUIDs of the 9 requests made during boot: the probe that would have logged them (m0run13) faulted before it could, and no later run logged them. Reading them needs a probe that only formats `[rcx..rcx+16]` and writes nothing.
