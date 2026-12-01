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

## Memory (xmem, M1b)

| # | Decision | Why | Evidence |
|---|---|---|---|
| M-A' | One large virtual reservation at the address the game asks for, split into windows of 4094 MiB; each window in use is its own `MEM_PRIVATE` allocation and therefore one heap; PFNs are global across windows; `d3d12_xs` opens heaps lazily per window. | vkd3d-proton opens `OpenExistingHeapFromAddress` only when `addr == AllocationBase`, one committed region, at most 4 GiB - 4 KiB. One 4 GiB heap cannot hold the game's 24 GiB mappable reservation; sparse (option B) is impossible because vkd3d needs committed regions. | `xmem/README.md`, design note e2cfacb2 in the parent issue |
| M-arena | The arena lives below 4 GiB so heaps can be opened on it; every window in use has `Base == AllocationBase`. | Same vkd3d constraint; measured on the game's own scope allocation (`window adopted base=e1d0000 ... open hr=0 gpu_alias=1`). | `docs/xmem.md`, `xmem/README.md` |
| M-pfn | Physical page numbers are ownership tokens (`Home[pfn]` = last VA), not `pfn-1 == slot`. | The game allocates 11,361 pages before mapping selected VA ranges; a positional scheme misattributes them. | `xmem/README.md` "Physical pages = tokens" |
| M-dualva | Dual-VA aliasing is refused with `ERROR_NOT_SUPPORTED`. | Every `MEM_MAPPED` section form measured as `Substituted` on this box (9/9 runs), so a real alias would only be reachable through memory the GPU cannot read. | `docs/xmem.md`, probe M9 |
| M-outside | Mapping into a reservation outside the arena validates every PFN, stores old contents, commits the run with the Wine-working placeholder pattern (release whole placeholder, `VirtualAlloc2(RESERVE|COMMIT)`, then head/tail placeholders) and fills page by page. | Wine 11.21 fails `MEM_REPLACE_PLACEHOLDER` on a placeholder produced by a split (err 487). Gate 9 (`int3 0x141E6C29F`, a 6.09 GiB mappable reservation at `0x889800000`, 99,776 pages) passes with this pattern. | `docs/gates.md`, `docs/graphics.md` E14 step 6 |
| M-mirror | A page the game writes through the arena VM is filled into the heap window; the pinned build fills eagerly at map, the working line fills lazily and copies only the pages the game touches. | Eager copies 6,720 x 64 KiB = 440,401,920 B at map for pages nobody reads; the game touched 40 pages, so lazy copies 2,621,440 B (0.6 %) and pays the fill on the fault. | `docs/xmem.md` |
| M-budget | A run fails itself (exit 77) when copied bytes per frame exceed the configured budget for consecutive intervals, instead of a human reading a memstats line afterwards. | The 30 fps target needs a byte budget per frame; an unenforced number is a hope. Default off, armed by `XMEM_KIT_BUDGET_MB`. | `docs/xmem.md` |

## Graphics (d3d12_xs, M2)

| # | Decision | Why | Evidence |
|---|---|---|---|
| G-table | The shim replaces a non-COM function table: `m_pFunction` at offset 0, every interface casts to its own `*_Function_Table`, slot order = declaration order in the GDK header. | Measured in the binary at `0x14247870d` (`mov rax,[rdx]` then `call qword [rax+0xd0]`). | `docs/architecture.md` |
| G-twosided | `xbox_side/` compiles against GDKX headers, `pc_side/` against PC D3D12 headers; the two meet in `neutral/neutral_api.h`. Nothing on the Xbox side names a PC type. | Three interface IIDs and two descriptor structs differ between GDKX and PC; keeping the sides apart makes every difference explicit. | `docs/graphics.md` E2, D2 |
| G-layout | Object sizes come from the header and are pinned with `static_assert` (`IGraphicsUnknown` 16 B, `ID3D12Device11` 88 B). | A header change must fail the build instead of corrupting a call. | `docs/architecture.md` |
| G-D1 | Shader-visible descriptor heaps are forwarded to the PC, not emulated. | The GPU reads descriptors from the heap; emulating them would need a copy per bind. | `docs/graphics.md` D1 |
| G-D3 | Barrier states and XS flags that do not exist on PC are masked, not rejected. | `SyncTopOfPipeX`/`SyncBottomOfPipeX` bits decode to cache invalidate and partial flush only; rejecting them stops the game for nothing. | `docs/graphics.md` D3, E4 |
| G-D4 | PSO with RDNA2 bytecode returns `E_NOTIMPL` with a log line. | RDNA2 bytecode cannot become a PC PSO until the lifter (M8) produces DXIL. | `docs/graphics.md` D4 |
| G-place | Buffers are placed zero-copy on the heap opened on the adopted arena window; textures are copied into a device-owned resource. | vkd3d-proton opens the arena heap as a cross-adapter heap that accepts buffers only, and a silent alias for a texture is forbidden; the copy is explicit and counted per call. | `docs/graphics.md` "Resource placement" |
| G-D7 | Arena aliases are reported only after a GPU readback proves them (`M0-UMA`). | RADV refuses shared-memory host pointers; an alias that was never read by the GPU is a lie. | `docs/graphics.md` D7, M0-UMA |
| G-E13 | Two-sided descriptor heap: the game-visible heap lives at the arena address, a PC heap mirrors it, and the shim translates at record time. | The game's descriptor handle must equal the arena base it prepared (`int3 0x141CF336C`); the PC needs its own heap for the GPU. Proven in the real game. | `docs/graphics.md` E13 |
| G-display | Display planes live in a PC texture; the console block is an identity address in the arena map. | vkd3d opens cross-adapter heaps as buffers only (`flags 0xe1`); a `TEX2D` is `E_INVALIDARG` at every offset and format. Write-watch measured 0/512 pages, so no copy is needed. | `docs/gates.md`, `docs/graphics.md` E14 |
| G-heaptype | GDKX and PC heap-type enums are identical (DEFAULT 1, UPLOAD 2, READBACK 3, CUSTOM 4): no remapping in `CreateCommittedResource`. | Read side by side from `d3d12_xs.h:14694-14700` and mingw `d3d12.h:1634-1637`. | checkpoint 9009e9be in the parent issue |
| G-repro | The `system`, `xgameruntime` and `xmem` DLLs are reproducible (`--no-insert-timestamp`, `/timestamp:0`), checked by building twice and comparing sha256. | A shim whose hash changes without a code change cannot be matched to a run log. | `docs/graphics.md` "Deterministic build", `.github/workflows/ci.yml` |

## DirectStorage (dstorage, M7)

| # | Decision | Why | Evidence |
|---|---|---|---|
| S-real | Real `OpenFile`, status windows and a workerless drain; never a fake `S_OK`. | The game's first `OpenFile("G:\appdata0.rpf")` was the M0 holder; a fake success crashed at System Init. | `dstorage/README.md` |
| S-status | A request that fails before `EnqueueStatus` is reported with a real failure status, never left in a success-shaped slot. | Review round 2/3 found a second instance of the false-status class; both closed. | `dstorage/README.md` "Contract per method" |

## Runtime and input

| # | Decision | Why | Evidence |
|---|---|---|---|
| R-init | `xgameruntime.dll` exports exactly the 7 gateway names the game imports and lets init succeed honestly (state 0) without implementing any API. | The game refuses to continue past init otherwise; the DLL is loaded dynamically and nothing calls further yet. | `xgameruntime/README.md`, `xgameruntime/CONTRACT.md` |
| R-input | `GameInputCreate` returns an honest failure until a backend exists. | A fake device would make the game wait for input that never arrives. | `gameinput/README.md` |

## Shaders (M8)

| # | Decision | Why | Evidence |
|---|---|---|---|
| H-own | Own decoder and lifter, measured against LLVM at every step; TuxBox (Apache-2.0) is the comparison baseline, not the implementation. | The two most mature RDNA2 lifters (xcl, mandy) are GPL; our own baseline is 23/100 vs TuxBox 53/100 on the same 100 records. | `shaders/DESIGN.md` sections 2-4 |
| H-readback | GPU readback is the parity gate, not a supplement. | The CPU evaluator is blind to decoder defects because the decoder and the evaluator read the operand the same wrong way; only name and operand parity against `llvm-mc` catches them. | `docs/shaders.md` |

## Open decisions (not decided yet)

- Windows-native path: the three upstream runtime DLLs load `winevulkan` dynamically and do not run on native Windows. Options (vkd3d-proton's Windows target, Dozen, PC side against native D3D12) are decided after M0 renders on Linux.
- Frame source for presentation: the game does not hand frames to `PresentX` (`docs/graphics.md` E3).
