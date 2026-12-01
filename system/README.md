# scarlett-kit system DLLs (M4)

Replacement DLLs for the eight Xbox-system modules `game_scarlett_master.exe` imports, so the retail Xbox
build can load on PC through scarlett-kit. Every export name matches the title's import table exactly;
prove it with `make verify` against a dump of that table. Nothing here pretends success: a semantic this kit does not implement returns a
real error code and prints one `scarlett-kit:` line to the debugger.

Build (through the box-wide queue):

    make all
    python3 tools/verify_exports.py --out out --imports <import-table dump of the game executable>

Output lands in `out/`. C modules: `-O2`, x86_64-w64-mingw32-gcc 16.2.1, exports fixed by the `.def` beside each source.
`XboxBvhBuilder.dll` is built with clang-cl 22.1.8 + lld-link instead: its exports are MSVC-decorated C++ names
(`?...@Z`), which the Itanium ABI of mingw-g++ cannot produce, and the MSVC x64 ABI puts `this` in RCX where the game expects it.

| DLL | Exports | Behaviour | Not correct yet |
|---|---|---|---|
| xapu.dll | XApuConnect, XApuDisconnect, XApuEnqueueCommand, XApuDequeueResult, XApuGetResultCount | Connect allocates `baseDataLength` bytes of real memory and an optional manual-reset event; Enqueue accepts and drops the command; Dequeue returns `XAPU_E_PENDING_RESULTS` (0x8ac81001); GetResultCount returns 0 | No Opus decode or PCM conversion runs. Audio never sounds. Needs an XAudio2 or WASAPI decode and voice path |
| chad.dll | XDspActivate, XDspConnectWithMaximumStreamLimit, XDspDeactivate, XDspDisconnect, XDspSubmitCommand | Connect and Activate hand out tracked handles; Submit returns S_OK, increments `lastSubmittedCommandSequence`, leaves `lastProcessedCommandSequence` at 0 (nothing is processed, per plan rule R-quiet) and zeroes the output block when it lies inside the registered base buffer | No convolution or FFT runs. A game that waits for `lastProcessed == lastSubmitted` will wait forever. Needs a CPU DSP implementation or an XAudio2 effect chain |
| AcpHal.dll | AcpHalAllocateShapeContexts, AcpHalCreate, AcpHalReleaseShapeContexts, ApuAlloc, ApuCreateHeap, ApuFree, ApuIsVirtualAddressValid, ApuMapApuAddress, ApuMapVirtualAddress | AcpHalCreate returns an `IAcpHal` with the 6 slots the header declares (Connect, Disconnect, SubmitCommand, PopMessage, GetNumMessages, Release; no IUnknown); Connect and SubmitCommand succeed without processing; PopMessage is always false. `ApuCreateHeap` reserves one contiguous region (cached then non-cached, at most `0xF0000000` bytes) and is process-global; `ApuAlloc` bump-allocates inside it (alignment above 64 KiB returns E_INVALIDARG); physical = `0x10000000 + offset`; both maps are lock-free O(1) and succeed only for offsets that were actually allocated | AcpHalAllocateShapeContexts returns E_NOTIMPL and AcpHalReleaseShapeContexts returns `ACP_E_NOT_ALLOCATED`. `ApuFree` logs and does not reuse the block. `SHAPE_CONTEXTS` layout is unknown (ShapeContexts.h is not in evidence/gdk), so its parameter is treated as opaque. The ACP audio graph never runs |
| XCRDAPI.dll | DStorageGetFactory | Real COM factory: QueryInterface/AddRef/Release work for IUnknown, IDStorageFactoryX, X1, X2; CreateQueue, OpenFile, CreateStatusArray, CreateQueue1, SetCpuAffinity, SetStagingBufferSize return E_NOTIMPL | No file reads. Needs PC DirectStorage on Windows; preadv or preadv plus worker threads on Linux |
| GameInput.dll | GameInputCreate (ordinal 1) | Returns E_NOINTERFACE and a NULL out pointer | No input at all. Needs the PC GameInput redist or a raw-input backend |
| xg_xs.dll | XGSuggestSwizzleMode | Writes XG_TEXTURE_LAYOUT_SWIZZLE_MODE_LINEAR (0x100) and returns S_OK | PC D3D12 has no console swizzle modes, so every texture is linear; the game then lays out its own data linearly. Correct for boot, slower for bandwidth |
| XboxBvhBuilder.dll | ??0XboxBvhBuilder@@QEAA@PEAUID3D12Device11@@_N@Z, ??1XboxBvhBuilder@@QEAA@XZ, ?BuildRaytracingAccelerationStructureBatched2X@..., ?CopyRaytracingAccelerationStructure@..., ?GetRaytracingAccelerationStructurePrebuildInfo@..., ?RehydrateRaytracingAccelerationStructureBatched2X@... | ctor allocates nothing beyond the object, dtor does nothing; Rehydrate returns E_NOTIMPL; Build, Copy and GetPrebuildInfo log and return without work (GetPrebuildInfo zeroes the out struct) | No ray tracing acceleration structures exist. Needs the M2 d3d12_xs command-list bridge |
| amd_fidelityfx_loader_xbox.dll | ffxCreateContext, ffxDestroyContext, ffxDispatch, ffxQuery | Every call returns FFX_API_RETURN_NO_PROVIDER (4) with a NULL context | No FSR 4. Needs forwarding to the PC FidelityFX SDK, an integration task |

## ABI notes

- Xbox headers are not included; each interface is redeclared by hand with the vtable order copied from
  `the GDK headers fetched by tools/fetch-headers.sh`. `IDStorageFactoryX` chain: IUnknown, then CreateQueue, OpenFile, CreateStatusArray,
  SetCpuAffinity, SetDebugFlags, SetStagingBufferSize; X1 adds GetStats; X2 adds CreateQueue1. `IAcpHal` is
  `DECLARE_INTERFACE` without a base: exactly 6 slots, slot 0 is Connect (the game calls `*(%rax)` with
  `edx=r8d=0x1000` right after AcpHalCreate). `ApuCreateHeap`, `ApuAlloc` and `ApuIsVirtualAddressValid` take
  no heap parameter; the APU heap is process-global.
- Layout is pinned in the kit headers themselves by `_Static_assert` (XApuResult 80, XApuCommandId 24,
  XDspStatus 16, XDspActivationParameters 28, XDspCommand 32, DSTORAGE_PRIORITY_STATS 48, DSTORAGE_STATS 256,
  DSTORAGE_QUEUE_DESC 24, DSTORAGE_QUEUE_DESC1 32, ApuHeapState 20, plus `offsetof` on tail fields). The DStorage,
  XApu and XDsp numbers are cross-checked by `tools/layout_*_ref.cpp`: each file carries a hand-copied subset of the
  GDK struct text (line ranges named in the file) next to the kit header and compares `sizeof` and `offsetof` at
  runtime (`make layout`, then run the three `out/layout_*_ref.exe`; exit 0). They do not `#include` the GDK headers,
  which need MSVC-only headers, so a struct the copy omits is not covered.
- `XApuGetResultCount` returns `uint32_t`, not HRESULT; `ApuFree` returns void; `ApuMapVirtualAddress` returns
  a 32-bit `APU_ADDRESS`; `ApuIsVirtualAddressValid` returns `bool`. The kit keeps all four.
- The `APU_ADDRESS` values are invented by the kit (`0x10000000` plus the offset in the reserved region), not bus
  addresses. They round-trip exactly through ApuMapVirtualAddress and ApuMapApuAddress. The region is bounded by
  the sizes the game passes to `ApuCreateHeap`, so exhaustion returns `E_OUTOFMEMORY` like the hardware would.
- `RehydrateRaytracingAccelerationStructureBatched2X` takes `const UINT64*` as its last parameter, decoded from
  the MSVC decorated name `PEB_K`, not `(UINT8*, UINT64)`.
- `GameInputCreate` is imported by ordinal 1 only; `GameInput.def` pins `GameInputCreate @1`.
- `ffxConfigure` exists in `ffx_api.h` but the game does not import it, so the kit does not export it.
