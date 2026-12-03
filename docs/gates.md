# Boot gates

The game boots through a fixed sequence of asserts. Each is an `int3` that fires when the shim answers wrongly; the run log (`+seh`) names the address, and a gate is passed when the next one appears.

Provenance: each row names the run that proved it. A run builds the tree at its own commit, so a row proves that build and not a later edit. The summary, the two-build sha256 and the raw `+seh` log of a run are kept on the build box; the raw logs are not published. Nothing measured on an unpushed build is written here (see "Work in progress").

| # | Gate | Address | What proved it |
|---|---|---|---|
| 1 | xmem arena | - | CPU pattern == GPU readback (arena readback probe) |
| 2 | runtime DLLs (xgameruntime, GameInput, DirectStorage) | - | `SetStagingBufferSize`, first `OpenFile` |
| 3 | `D3D12ConfigureVirtualMemoryX` | `0x141E1CFE9` | import at `0x06793C08` |
| 4 | arena readback | - | `window heap 0 open hr=0 gpu_alias=1` |
| 5 | `XMemMapPhysicalPages` | - | 5/5 maps `err=0` (was: map refused) |
| 6 | descriptor heap | `0x141CF336C` | `GetCPUDescriptorHandleForHeapStart == 0x7fff0000`; increment 64 B measured from `r12` |
| 7 | display plane (scope 64 MiB) | `0x14247AF2D`, `0x140CC2834` | `CreateCommittedResource3 hr=0` x2, write-watch 0/512 |
| 8 | `CreateCommandSignature` | `0x1419F4F58` | `DISPATCH_L2(105)` stride 12 → PC `DISPATCH` |
| 9 | `XMemVirtualAlloc` outside the arena | `0x141E6C29F` | run e14s9: reservation 6.09 GiB at `0x889800000` err=0, 99,776 pages mapped |
| 10 | `RegisterPagePoolX` (device slot 74) | `0x141E6C2C5` | run e14s11: page pool registered `va=0x889800000 pages=99776 cookie=0`; the int3 is gone |
| 11 | `SizeInBytes` high dword must be 0 | `0x140344196` | active: run e14s27 (base `11635d3` plus the RTV/DSV change, uncommitted at the time) fires this int3; the shim answers the desc (still carrying the console layout and flags) through `GetResourceAllocationInfo` at caller rva `0x344188` |
| 12 | console-only depth format `D16_UNORM_S8_UINT` (118) | `0x144E9B54A` (read of `0xFFFFFFFFFFFFFFFF`) | active: after TEXTURE3D/TEXTURE1D are wired, `GetResourceAllocationInfo` for 2560x1440 `dim=3 fmt=118 layout=0 flags=0x80300006` returns `UINT64_MAX` from vkd3d (no PC DXGI value for that format) in 3/3 clean runs; two stop at `Unhandled page fault on read access to 0xFFFFFFFFFFFFFFFF at 0x144E9B54A` (exit 5) and one exits 3 at Game Init (`run-20261203-131047.log`, `131219`, `131345`). The `SizeInBytes` int3 `0x140344196` belongs to the dirty-tree run before the clean rebuild (`125916`) only |

Gate 11 is where the merged tree (origin/main plus the local graphics lineage plus the X1 adopt work, d3d12_xs `caa0526d`) stops in both the control and the landing run measured for this page: Game State `Game Init`, Frame 0, exit=3, last kit lines inside the `CreatePipelineState` subobject walk. The landing run completes more X1 work than the control (device-committed textures `hr=0` where the control still reports `window heap ... failed hr=0x80070057`), but neither run reaches a `ResourceLocation` outside every window, so the X1 adopt line only appears in the pre-merge evidence. The next measurement is a run that survives the pipeline-state walk.

After gate 11: pipeline state, root signature, first draw, presentation.

## Open gate 12 (format translation)

The desc whose dimension is now fine still has a format PC D3D12 does not have: the title wants a 2560x1440
render-target/depth texture in `D16_UNORM_S8_UINT`, a GDKX-only format (`d3d12_xs.h:330`) that PC `dxgiformat.h` does
not define, so vkd3d answers `UINT64_MAX`. Two of the three clean runs then fault reading `0xFFFFFFFFFFFFFFFF` at
`0x144E9B54A`, the third exits 3 at Game Init; the `SizeInBytes` int3 `0x140344196` was measured only on the dirty-tree
build before the clean rebuild. The fix is a console-to-PC format translation (for example `D24_UNORM_S8_UINT` 45 or
`D32_FLOAT_S8X24_UINT` 20) plus the matching DSV/readback handling in `sk_pc_format_is_depth` and the flags path; it is
not part of the TEXTURE3D change and is recorded here for its own issue.

## What the active gate means

The desc now passes the dimension gate but its format has no PC DXGI value, so `GetResourceAllocationInfo` answers
`UINT64_MAX` and the title stops on that sentinel: two clean runs fault reading `0xFFFFFFFFFFFFFFFF` at `0x144E9B54A`,
the third exits 3 at Game Init. Until the format is translated the boot does not continue past this desc.

## Work in progress

Boot-gate and pipeline-state work continues on builds that are not pushed to `main` yet: pipeline-state translation for the slot 86 stream, and further placement of resources the PC heap cannot hold. No address, counter or status from those builds is recorded on this page until the commits are pushed; the rows above are the published record.

## Facts the gates taught

- vkd3d-proton opens `OpenExistingHeapFromAddress` as a cross-adapter heap (`flags 0xe1`): buffers only, a `TEX2D` is `E_INVALIDARG` at every offset and format. Display planes therefore live in a PC texture and the console block is an identity address in a map.
- The GPU reads a committed `MEM_PRIVATE` reservation whoever owns it, as long as the heap is opened at the allocation base (proved on the game's own scope allocation).
- Wine 11.21 fails `MEM_REPLACE_PLACEHOLDER` on a placeholder produced by a split (`VirtualAlloc2` err 487). The working pattern is release the whole placeholder, `VirtualAlloc2(RESERVE|COMMIT)` on the run, then head/tail placeholders.
