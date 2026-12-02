# scarlett-kit system DLLs (M4)

Replacement DLLs for the eight Xbox-system modules `game_scarlett_master.exe` imports, so the retail Xbox
build can load on PC through scarlett-kit. Every export name matches the title's import table exactly;
prove it with `make verify` against a dump of that table. Nothing here pretends success: a semantic this kit does not implement returns a
real error code and prints one `scarlett-kit:` line to the debugger.

Build (through the box-wide queue):

    make all
    python3 tools/verify_exports.py --out out --imports <import-table dump of the game executable>

Output lands in `out/`. `xg_xs.dll` is built by `xg_xs/build.sh` and needs Rust 1.98.1 with the `x86_64-pc-windows-gnu` target; set `CARGO` when `cargo` is not on `PATH`. Cargo downloads the two crates.io dependencies pinned in `xg_xs/Cargo.lock` (windows-sys 0.61.2, windows-link 0.2.1) on the first build; CI caches them with `cargo fetch --locked` and builds with `CARGO_NET_OFFLINE=true`. For a machine with no network, run `cargo +1.98.1 vendor --locked vendor` inside `xg_xs/` while online and put the `[source]` lines it prints into `xg_xs/.cargo/config.toml`; git ignores both. C modules: `-O2`, x86_64-w64-mingw32-gcc 16.2.1, exports fixed by the `.def` beside each source.
`XboxBvhBuilder.dll` is built with clang-cl 22.1.8 + lld-link instead: its exports are MSVC-decorated C++ names
(`?...@Z`), which the Itanium ABI of mingw-g++ cannot produce, and the MSVC x64 ABI puts `this` in RCX where the game expects it.

| DLL | Exports | Behaviour | Not correct yet |
|---|---|---|---|
| xapu.dll | XApuConnect, XApuDisconnect, XApuEnqueueCommand, XApuDequeueResult, XApuGetResultCount | Connect allocates `baseDataLength` bytes of real memory and an optional manual-reset event; Enqueue accepts and drops the command; Dequeue returns `XAPU_E_PENDING_RESULTS` (0x8ac81001); GetResultCount returns 0 | No Opus decode or PCM conversion runs. Audio never sounds. Needs an XAudio2 or WASAPI decode and voice path |
| chad.dll | XDspActivate, XDspConnectWithMaximumStreamLimit, XDspDeactivate, XDspDisconnect, XDspSubmitCommand | Connect and Activate hand out tracked handles; Submit returns S_OK, increments `lastSubmittedCommandSequence`, leaves `lastProcessedCommandSequence` at 0 (nothing is processed, per plan rule R-quiet) and zeroes the output block when it lies inside the registered base buffer | No convolution or FFT runs. A game that waits for `lastProcessed == lastSubmitted` will wait forever. Needs a CPU DSP implementation or an XAudio2 effect chain |
| AcpHal.dll | AcpHalAllocateShapeContexts, AcpHalCreate, AcpHalReleaseShapeContexts, ApuAlloc, ApuCreateHeap, ApuFree, ApuIsVirtualAddressValid, ApuMapApuAddress, ApuMapVirtualAddress | AcpHalCreate returns an `IAcpHal` with the 6 slots the header declares (Connect, Disconnect, SubmitCommand, PopMessage, GetNumMessages, Release; no IUnknown); Connect and SubmitCommand succeed without processing; PopMessage is always false. `ApuCreateHeap` reserves one contiguous region (cached then non-cached, at most `0xF0000000` bytes) and is process-global; `ApuAlloc` bump-allocates inside it (alignment above 64 KiB returns E_INVALIDARG); physical = `0x10000000 + offset`; both maps are lock-free O(1) and succeed only for offsets that were actually allocated | AcpHalAllocateShapeContexts returns E_NOTIMPL and AcpHalReleaseShapeContexts returns `ACP_E_NOT_ALLOCATED`. `ApuFree` logs and does not reuse the block. `SHAPE_CONTEXTS` layout is unknown (ShapeContexts.h is not in evidence/gdk), so its parameter is treated as opaque. The ACP audio graph never runs |
| XCRDAPI.dll | DStorageGetFactory | Real COM factory: QueryInterface/AddRef/Release work for IUnknown, IDStorageFactoryX, X1, X2; CreateQueue, OpenFile, CreateStatusArray, CreateQueue1, SetCpuAffinity, SetStagingBufferSize return E_NOTIMPL | No file reads. Needs PC DirectStorage on Windows; preadv or preadv plus worker threads on Linux |
| GameInput.dll | GameInputCreate (ordinal 1) | Returns E_NOINTERFACE and a NULL out pointer | No input at all. Needs the PC GameInput redist or a raw-input backend |
| xg_xs.dll | XGCreateTextureComputer, XGSuggestSwizzleMode | Built from TuxBox `runtime/xg` source in `xg_xs/` (b3873ec, Apache-2.0). Suggest returns the console 4 KiB standard swizzle (0x105) for 2D colour textures; Create returns a layout computer whose slots 0x08 Release, 0x10 GetResourceLayout, 0x40 CopyIntoSubresource, 0x48 CopyFromSubresource and 0x50 GetResourceTiling the title calls | 4KB_D (0x106) and 64KB_S (0x109) with more than one mip return E_NOTIMPL; GetResourceTiling returns E_FAIL for every layout but 64 KiB ones; 256B_S/256B_D with non-power-of-two mip chains disagree with AddrLib (below) |
| XboxBvhBuilder.dll | ??0XboxBvhBuilder@@QEAA@PEAUID3D12Device11@@_N@Z, ??1XboxBvhBuilder@@QEAA@XZ, ?BuildRaytracingAccelerationStructureBatched2X@..., ?CopyRaytracingAccelerationStructure@..., ?GetRaytracingAccelerationStructurePrebuildInfo@..., ?RehydrateRaytracingAccelerationStructureBatched2X@..., ?Set64BitMortonCodes@... | ctor allocates nothing beyond the 24-byte object, dtor does nothing; Set64BitMortonCodes stores the flag only, because the native DXR builder owns its sorting strategy; Rehydrate returns E_NOTIMPL; Build, Copy and GetPrebuildInfo log and return without work (GetPrebuildInfo zeroes the out struct) | No ray tracing acceleration structures exist. Needs the M2 d3d12_xs command-list bridge |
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

## xg_xs.dll measurements

TuxBox `runtime/xg` at `b3873ec` (source in `xg_xs/`, modifications listed in `xg_xs/NOTICE`) linked with `xg_xs.def`; `out/xg_xs.dll` sha256 `a7b09785209b63d1f3a492d9802713a9f8d032898c2f7e6ded18911534a81b0a`, the same bytes from two clean builds in a row (`.text` sha256 `7ffa9959d7de91162f9a8a94a7469299472686bd2f5c1bbd16d2569df61942d2` both times). It is measured against two independent references and against a first-party `xg_xs.dll` kept outside the repository.

**AddrLib differential** (`tools/xg_addrlib_diff.cpp`, Mesa `src/amd/addrlib` at `888fa7c0`, configured as the RX 6800 XT: family 143, revision 41, `GB_ADDR_CONFIG` 0x444). 280 descriptors: five formats (R8, R8G8, R8G8B8A8, R16G16B16A16_FLOAT, R32G32B32A32_FLOAT) by eight extents (256x128 and 3840x2160 from the title's log, 1x1, 100x60, 257x129 and 1024x1024 with full mip chains, 64x64x6 and 512x256x4 arrays) by seven layouts. Per placed descriptor it compares size, base alignment, slice size, per-mip padded pitch and height and per-mip offset outside the tail, then writes every element of every subresource through CopyIntoSubresource and checks it sits at the address `Addr2ComputeSurfaceAddrFromCoord` gives, then reads it back through CopyFromSubresource.

| Layout | Descriptors | Both place | Identical | Differ | XG returns E_NOTIMPL |
|---|---|---|---|---|---|
| 0x100 LINEAR | 40 | 40 | 40 | 0 | 0 |
| 0x101 256B_S | 40 | 40 | 40 | 0 | 0 |
| 0x102 256B_D | 40 | 40 | 40 | 0 | 0 |
| 0x105 4KB_S (the title's suggestion) | 40 | 40 | 40 | 0 | 0 |
| 0x106 4KB_D | 40 | 40 | 40 | 0 | 0 |
| 0x109 64KB_S | 40 | 40 | 40 | 0 | 0 |
| 0x10a 64KB_D | 40 | 40 | 40 | 0 | 0 |

361,703,335 elements compared; 0 sit elsewhere. AddrLib sizes each mip of a 256-byte chain from the ceiling of the base extent halved (mip 1 of the 257x129 R8 chain pads to 144x80 elements, not 128x64; the chain is 57,600 bytes), and the vendored calculator does the same. It also places the 4 KiB display layout and multi-mip 64 KiB standard chains, which the unmodified source returned E_NOTIMPL for. CopyFromSubresource returns the original data in 280 of 280 placed descriptors and Release returns 0 in 280 of 280.

**GPU readback** (`tools/xg_gpu_readback.c`, RADV 26.2.7 on the RX 6800 XT). The bytes CopyIntoSubresource wrote for the single-mip R8 and R8G8B8A8 descriptors at 1x1, 256x128 and 3840x2160 are uploaded into a Vulkan image created with the matching DRM modifier (`LINEAR` with XG's row pitch, `AMD GFX9 64K_S`, `AMD GFX9 64K_D`), and the GPU copies the image to a linear buffer. 15 of 18 records ran (the driver offers no `64K_D` modifier for R8G8B8A8): 41,635,845 elements, 0 mismatches, and Vulkan's image size equals XG's size in all 15. As a control the same bytes read through the other 64 KiB modifier mismatch 16,384 to 6,196,656 elements in each of the 6 multi-element records. No DRM modifier exists for 4KB_S or 256B modes, so those are covered by AddrLib only.

**First-party oracle.** A first-party `xg_xs.dll` (sha256 prefix `0fe518ba8db31340`, 27 exports) is kept in `system/first-party/`, which git ignores; it is never committed or installed. The same differential tool run on it places all 280 descriptors, and all 280 equal AddrLib in layout and in the address of all 361,703,335 elements. Against it, this build gives the same answer for every `XGSuggestSwizzleMode` call (0x105) and for all 280 descriptors, including the 256x128 R8 4KB_S texture the title creates before gate 12 and the `GetResourceTiling` answers (tile count consistent on the same 80 64 KiB descriptors), and its 18 GPU-readback records are byte-identical to the first-party ones. The full tool log of this build is byte-identical to the log of the first-party library. Both return E_FAIL from GetResourceTiling for LINEAR, 256B and 4 KiB layouts. A difference at a call site the title actually makes is a finding to fix in the TuxBox source, not a reason to install the first-party binary.

Reproduce from the repository root (`ADDRLIB` is `src/amd/addrlib` of a Mesa checkout; the first argument of the differential is the DLL to measure and the second a directory for the GPU records):

    make -C system out/xg_xs.dll xg-diff xg-gpu ADDRLIB=/path/to/mesa/src/amd/addrlib
    wine system/out/xg_addrlib_diff.exe 'Z:\path\to\xg_xs.dll' 'Z:\path\to\records'
    wine system/out/xg_addrlib_diff.exe 'Z:\path\to\system\first-party\xg_xs.dll' 'Z:\path\to\first-party-records'
    cmp records/<name>.bin first-party-records/<name>.bin
    system/out/xg_gpu_readback /path/to/records
