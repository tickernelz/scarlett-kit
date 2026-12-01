# M0 gates

The game boots through a fixed sequence of asserts. Each is an `int3` that fires when the shim answers wrongly; the run log (`+seh`) names the address. A gate is passed when the next one appears.

| # | Gate | Address | What proved it |
|---|---|---|---|
| 1 | xmem arena | - | CPU pattern == GPU readback (`M0-UMA`) |
| 2 | runtime DLLs (xgameruntime, GameInput, DirectStorage) | - | `SetStagingBufferSize`, first `OpenFile` |
| 3 | `D3D12ConfigureVirtualMemoryX` | `0x141E1CFE9` | import at `0x06793C08` |
| 4 | M0-UMA | - | `window heap 0 open hr=0 gpu_alias=1` |
| 5 | `XMemMapPhysicalPages` | - | 5/5 maps `err=0` (was: map refused) |
| 6 | descriptor heap | `0x141CF336C` | `GetCPUDescriptorHandleForHeapStart == 0x7fff0000`; increment 64 B measured from `r12` |
| 7 | display plane (scope 64 MiB) | `0x14247AF2D`, `0x140CC2834` | `CreateCommittedResource3 hr=0` x2, write-watch 0/512 |
| 8 | `CreateCommandSignature` | `0x1419F4F58` | `DISPATCH_L2(105)` stride 12 → PC `DISPATCH` |
| 9 | `XMemVirtualAlloc` outside the arena | `0x141E6C29F` | run e14s9: reservation 6.09 GiB at `0x889800000` err=0, 99,776 pages mapped (`kit/xmem` 2572e1e, 7f52ffd) |
| 10 | `RegisterPagePoolX` (device slot 74) | `0x141E6C2C5` | run e14s11: page pool registered `va=0x889800000 pages=99776 cookie=0`; the int3 is gone |
| 11 | `SizeInBytes` high dword must be 0 | `0x140344196` | next |

After gate 11: pipeline state, root signature, first draw, presentation.

## Facts the gates taught

- vkd3d-proton opens `OpenExistingHeapFromAddress` as a cross-adapter heap (`flags 0xe1`): buffers only, a `TEX2D` is `E_INVALIDARG` at every offset and format. Display planes therefore live in a PC texture and the console block is an identity address in a map.
- The GPU reads a committed `MEM_PRIVATE` reservation whoever owns it, as long as the heap is opened at the allocation base (proved on the game's own scope allocation).
- Wine 11.21 fails `MEM_REPLACE_PLACEHOLDER` on a placeholder produced by a split (`VirtualAlloc2` err 487). The working pattern is release the whole placeholder, `VirtualAlloc2(RESERVE|COMMIT)` on the run, then head/tail placeholders.
