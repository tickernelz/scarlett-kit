# xmem

## What the game does (measured)

- Reserves a placeholder of 196 MiB below 4 GiB, then replaces five slices of it with `MEM_REPLACE_PLACEHOLDER` (now mappable), allocates 711 MiB of physical pages, and maps them into those slices.
- Reserves two 24 GiB regions (`0x200000000`, `0x800000000`) at boot; later reserves a 6.09 GiB mappable region outside the arena and maps 99,776 pages into it (gate 9).
- Uses a bump allocator per scope (`0x1456a2a60`): the first allocation in a scope calls the next hook once, later ones are slices of the same block.

## Design

- The arena lives below 4 GiB so vkd3d-proton can open heaps on it; every window in use is one `MEM_PRIVATE` allocation with `Base == AllocationBase`.
- `xmem_kit_window_of(address)`, `xmem_kit_window_at(index)`, `xmem_kit_window_count()` expose the windows; `xmem_kit_window_adopt(allocation_base, region_size)` adopts a reservation the game's own allocator made (heap opens at the allocation base, resources sit at their offset inside it).
- PFNs are ownership tokens (`Home[pfn]` = last VA), not `pfn-1 == slot`: the game allocates 11,361 pages before mapping selected VA ranges. For an alias mirror slot `xmem_kit_resolve` returns the canonical VA, not the alias VA: `resolve(page_of_address(alias_va))` answers with the page's home address (`docs/physical-pages.md` on the xmem side).
- Mapping into a reservation outside the arena (`kit_map_run_outside`) validates every PFN, stores the old contents, commits the run with the Wine-working placeholder pattern, and fills page by page. Invalid or already-mapped PFNs return NULL with a log line.
- Dual-VA aliasing is refused (`ERROR_NOT_SUPPORTED`): every `MEM_MAPPED` section form measured as `Substituted` on this box, so a real alias would only be reachable through memory the GPU cannot read.

## Numbers

- Arena probe: 3 runs x 3 reps, Aliased 9/9, negative control pass 9/9, dual-VA refused err 50 9/9, zero import-failure lines.
- Identity arena probe (`vendor/radv/`): with `RADV_VUM_ARENA_IDENTITY=1` the driver window sits at the title addresses (gpu == base for 3/3 chunks spanning the 4 GiB split, a CPU-written canary read back by the GPU at the same address, zero kernel faults); without it the same probe reports high `0xffff8...` addresses and fails.
- CPU test suite: 38 checks including a replay of the game's own call pattern.
- A run that commits the 6 GiB region needs about 14 GB of memory for the test process; under an 8 GB cgroup it is OOM-killed (exit 143).

## Work in progress

The mirror policy (an eager fill per page at map versus a lazy fill that copies only the pages the game touched) and a per-frame copy budget are being worked on in the xmem lane and are not in any scarlett-xmem commit yet. The submodule pinned here has the eager mirror, `xmem_kit_copy_bytes`, and no budget guard. No number from that work is recorded on this page until it is committed and pinned.
