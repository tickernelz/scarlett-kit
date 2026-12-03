# Design decisions

Each decision names what was chosen, why, and where the measurement that forced it lives. Decisions are recorded after the measurement, never before. The per-module `DESIGN.md` files (graphics, shaders) and `README.md` files (xmem, dstorage, xgameruntime) hold the raw numbers and the round-by-round history; this page is the index.

## Project rules (owner, binding)

| Rule | Meaning |
|---|---|
| Architecture correctness first | Order of priority: architecture > performance > memory allocation quality > render fidelity (console match or better) > schedule. Scope is never cut for speed. |
| No versioning | One source, one build, one README and one DESIGN per module. Round logs are evidence on disk, never files in the repo. |
| No fake success | A slot that cannot do what the console does returns `E_NOTIMPL` or `E_FAIL` and logs one line. There is no path that returns `S_OK` without the PC-side object existing. |
| Build it ourselves first, then measure candidates | External code is a source of facts. A candidate is embedded only when it is measured better on this box and is MIT, Apache or BSD. GPL and AGPL sources (xcl, mandy, OpenScarlett CE) are read, never copied. |
| Reference material stays outside the kit | Forks, maps and upstream sources live under `~/re/<subject>/`, never inside the kit tree. |

## Memory (xmem)

| # | Decision | Why | Evidence |
|---|---|---|---|
| M-A' | One large virtual reservation at the address the game asks for, split into windows of 4094 MiB; each window in use is its own `MEM_PRIVATE` allocation and therefore one heap; PFNs are global across windows; `d3d12_xs` opens heaps lazily per window. | vkd3d-proton opens `OpenExistingHeapFromAddress` only when `addr == AllocationBase`, one committed region, at most 4 GiB - 4 KiB. One 4 GiB heap cannot hold the game's 24 GiB mappable reservation; sparse (option B) is impossible because vkd3d needs committed regions. | `xmem/README.md`, design note e2cfacb2 in the parent issue |
| M-arena | The arena lives below 4 GiB so heaps can be opened on it; every window in use has `Base == AllocationBase`. | Same vkd3d constraint; measured on the game's own scope allocation (`window adopted base=e1d0000 ... open hr=0 gpu_alias=1`). | `docs/xmem.md`, `xmem/README.md` |
| M-pfn | Physical page numbers are ownership tokens (`Home[pfn]` = last VA), not `pfn-1 == slot`. | The game allocates 11,361 pages before mapping selected VA ranges; a positional scheme misattributes them. | `xmem/README.md` "Physical pages = tokens" |
| M-dualva | Dual-VA aliasing is refused with `ERROR_NOT_SUPPORTED`. | Every `MEM_MAPPED` section form measured as `Substituted` on this box (9/9 runs), so a real alias would only be reachable through memory the GPU cannot read. | `docs/xmem.md`, dual-VA probe |
| M-outside | Mapping into a reservation outside the arena validates every PFN, stores old contents, commits the run with the Wine-working placeholder pattern (release whole placeholder, `VirtualAlloc2(RESERVE|COMMIT)`, then head/tail placeholders) and fills page by page. | Wine 11.21 fails `MEM_REPLACE_PLACEHOLDER` on a placeholder produced by a split (err 487). Gate 9 (`int3 0x141E6C29F`, a 6.09 GiB mappable reservation at `0x889800000`, 99,776 pages) passes with this pattern. | `docs/gates.md`, `docs/graphics.md` E14 step 6 |

## Graphics (d3d12_xs)

| # | Decision | Why | Evidence |
|---|---|---|---|
| G-table | The shim replaces a non-COM function table: `m_pFunction` at offset 0, every interface casts to its own `*_Function_Table`, slot order = declaration order in the GDK header. | Measured in the binary at `0x14247870d` (`mov rax,[rdx]` then `call qword [rax+0xd0]`). | `docs/architecture.md` |
| G-twosided | `xbox_side/` compiles against GDKX headers, `pc_side/` against PC D3D12 headers; the two meet in `neutral/neutral_api.h`. Nothing on the Xbox side names a PC type. | Three interface IIDs and two descriptor structs differ between GDKX and PC; keeping the sides apart makes every difference explicit. | `docs/graphics.md` E2, D2 |
| G-layout | Object sizes come from the header and are pinned with `static_assert` (`IGraphicsUnknown` 16 B, `ID3D12Device11` 88 B). | A header change must fail the build instead of corrupting a call. | `docs/architecture.md` |
| G-D1 | Shader-visible descriptor heaps are forwarded to the PC, not emulated. | The GPU reads descriptors from the heap; emulating them would need a copy per bind. | `docs/graphics.md` D1 |
| G-D3 | Barrier states and XS flags that do not exist on PC are masked, not rejected. | `SyncTopOfPipeX`/`SyncBottomOfPipeX` bits decode to cache invalidate and partial flush only; rejecting them stops the game for nothing. | `docs/graphics.md` D3, E4 |
| G-D4 | PSO with RDNA2 bytecode returns `E_NOTIMPL` with a log line. | RDNA2 bytecode cannot become a PC PSO until the lifter produces DXIL. | `docs/graphics.md` D4 |
| G-D7 | Arena aliases are reported only after a GPU readback proves them (the arena readback probe). | RADV refuses shared-memory host pointers; an alias that was never read by the GPU is a lie. | `docs/graphics.md` D7 |
| G-E13 | Two-sided descriptor heap: the game-visible heap lives at the arena address, a PC heap mirrors it, and the shim translates at record time. | The game's descriptor handle must equal the arena base it prepared (`int3 0x141CF336C`); the PC needs its own heap for the GPU. Proven in the real game. | `docs/graphics.md` E13 |
| G-placealign | Every placed buffer goes to `offset & ~0xffff` with its width rounded up to the page (clamped to the window), and any placement whose range a live page cover already holds reuses that cover. Covers live in a sorted array keyed by base with a cached PC VA, so `sk_guest_to_pc` resolves any address inside a cover (page hint first, binary search beyond) and returns an address outside the cover bounds unchanged without taking a lock; a cover owns one reference to its PC resource and is released when its last wrapper dies; a placement at a base with a smaller cover grows it and swaps the reference. `GetGPUVirtualAddress` returns the guest (arena) address; `GetDesc` reports the guest width; buffer views, constant-buffer views, `CopyResource`, `Map` and the list consumers carry the offset. | PC D3D12 refuses a non-64-KiB placement with `E_INVALIDARG` (the game places a 16 B UAV buffer at `0xe5c6fc0`). One placement per page keeps two buffers in one page from becoming two aliasing PC resources, the identity address keeps the game's arithmetic in console space, and the owned reference is what makes a cover safe to reuse after its creator is released. | host test `tests/placed_unaligned_test.cpp` (readback A 16/16, B 16/16; `reused=1`; aligned-then-release; `WriteBufferImmediate` at `+0x100`/`+0x20100` of a 0x30000 cover; raw R32_TYPELESS and typed R32_FLOAT views at skew 0x6fc0 with zero refused views; the same test crashes at commit 5e3b563); bench `tests/guest_va_bench.cpp` (5.3 -> 7.8 ns per bind at 1 thread, 6.4 -> 10.0 ns at 8 threads, 7.8 ns inside a 0x30000 cover, 7.4/8.8 ns for an address that is not a placement); the game run `... skew=0x6fc0 ... hr=0x00000000`
| G-nullview | `ResourceLocation == 0` on a placed raw SRV/UAV becomes a real PC null descriptor (NULL resource, caller format and dimension); a non-zero location outside the arena map still writes nothing and keeps the unfilled alarm. | The game sends 8 such views; leaving the slot unwritten bound PC heap garbage, and on D3D12 a null descriptor is the legal console equivalent (reads return 0). | `docs/graphics.md` D10, `graphics/tests/null_view_run.sh`, run `20261202-104202` (unfilled 5 -> 0) |
| G-liftbind | The table the PC root signature appends for the lift's `g_mem` t0 / `g_out` u0 points at two kit-owned null raw views placed after the ring mirror window of every shader-visible CBV/SRV/UAV heap, bound by the kit whenever a list sets an augmented root signature or a heap. | The cached DXIL seeds user SGPRs with constants, so its addresses are not guest addresses: an arena SRV adds nothing and an arena UAV would write title memory; an unbound table reads the first descriptors of the heap (host control `0x0bad0bad`). The compute binding plan path needs plan root signatures at create and dispatch and covers 42 shaders only. | `docs/graphics.md` (appended table), `tests/lift_table_run.sh` |
| G-display | Display planes live in a PC texture; the console block is an identity address in the arena map. | vkd3d opens cross-adapter heaps as buffers only (`flags 0xe1`); a `TEX2D` is `E_INVALIDARG` at every offset and format. Write-watch measured 0/512 pages, so no copy is needed. | `docs/gates.md`, `docs/graphics.md` E14 |
| G-heaptype | GDKX and PC heap-type enums are identical (DEFAULT 1, UPLOAD 2, READBACK 3, CUSTOM 4): no remapping in `CreateCommittedResource`. | Read side by side from `d3d12_xs.h:14694-14700` and mingw `d3d12.h:1634-1637`. | checkpoint 9009e9be in the parent issue |
| G-cpu | The vectored handler emulates clzero, and the game's two fence-wait sites are patched once to a bounded `pause` wait (`sk_fast_wait_site`) instead of trapping every iteration; the installer suspends every thread and moves any `Rip` found inside the rewritten bytes, the handler recognises the sites by address, and any other monitorx/mwaitx still advances `Rip` by 3 and never sleeps. | The host is an Intel i5-12600K; 89,912 monitorx traps per second in the loading phase cost a signal round trip each, and the patched loop keeps the same value-changed-or-timeout semantics while the trap counters stay frozen. | `docs/graphics.md` D9, log `run-20261203-054259.log` (traps 1,804,859 before the patch, 0 after) |
| G-fencewatch | A queue `Signal` puts the fence on the label worker's watch list and registers the worker's wake event with the PC fence; the worker raises the `GetGpuAddressX` cell to the PC completed value when it wakes. | The game's fence wait reads only the cell, so a cell that moved only on fence calls stalled Game Init whenever no other thread touched that fence (2 of 4 runs on main, 0 of 7 with the watch). | `docs/graphics.md` D5, `tests/fence1_slot_test.cpp`, runs 20261202-200318 (stall) and 194545 (`PresentX #4096`) |
| G-repro | The `system`, `xgameruntime` and `xmem` DLLs are reproducible (`--no-insert-timestamp`, `/timestamp:0`), checked by building twice and comparing sha256. | A shim whose hash changes without a code change cannot be matched to a run log. | `docs/graphics.md` "Deterministic build", `.github/workflows/ci.yml` |

## DirectStorage (dstorage)

| # | Decision | Why | Evidence |
|---|---|---|---|
| S-real | Real `OpenFile`, status windows and a workerless drain; never a fake `S_OK`. | The game's first `OpenFile("G:\appdata0.rpf")` was the first boot barrier; a fake success crashed at System Init. | `dstorage/README.md` |
| S-status | A request that fails before `EnqueueStatus` is reported with a real failure status, never left in a success-shaped slot. | Review round 2/3 found a second instance of the false-status class; both closed. | `dstorage/README.md` "Contract per method" |

## Runtime and input

| # | Decision | Why | Evidence |
|---|---|---|---|
| R-init | `xgameruntime.dll` exports exactly the 7 gateway names the game imports and lets init succeed honestly (state 0) without implementing any API. | The game refuses to continue past init otherwise; the DLL is loaded dynamically and nothing calls further yet. | `xgameruntime/README.md`, `xgameruntime/CONTRACT.md` |
| R-input | `GameInputCreate` returns an honest failure until a backend exists. | A fake device would make the game wait for input that never arrives. | `gameinput/README.md` |

## Shaders

| # | Decision | Why | Evidence |
|---|---|---|---|
| H-own | Own decoder and lifter, measured against LLVM at every step; TuxBox (Apache-2.0) is the comparison baseline, not the implementation. | The two most mature RDNA2 lifters (xcl, mandy) are GPL; our own baseline is 23/100 vs TuxBox 53/100 on the same 100 records. | `shaders/DESIGN.md` sections 2-4 |
| H-readback | GPU readback is the parity gate, not a supplement. | The CPU evaluator is blind to decoder defects because the decoder and the evaluator read the operand the same wrong way; only name and operand parity against `llvm-mc` catches them. | `docs/shaders.md` |

## Survey mode

| # | Decision | Why | Evidence |
|---|---|---|---|
| S-veh | One mode in the kit, off unless `SK_SURVEY=1`: a vectored exception handler steps past the game's own `int3` asserts and a report lists every unique stop of the run. | A normal run dies at the first assert, so a CERT run buys one gate; 12 gates in 24 h measured 2 Dec 13:33 to 3 Dec 13:36. | `survey/DESIGN.md`, `make -C host survey` |
| S-noinject | The recorder is compiled into `xapu.dll` (in the executable's import table) and `d3d12_xs.dll`, not injected by a debugger. | The title stays byte-identical; no ptrace, no debugger, and the same DLLs load on Windows. | `system/Makefile`, `graphics/build.sh` |
| S-candidate | Findings after the first skipped assert are candidates, not facts, and survey output never proves a fix. | The state the game keeps after a failed assert is not the state a passing run would have; every fix is proved by a CERT run with no survey environment. | `survey/README.md` |

## Open decisions (not decided yet)

- Windows-native path: the three upstream runtime DLLs load `winevulkan` dynamically and do not run on native Windows. Options (vkd3d-proton's Windows target, Dozen, PC side against native D3D12) are decided after the first frame on Linux.
- Frame source for presentation: the game does not hand frames to `PresentX` (`docs/graphics.md` E3).
