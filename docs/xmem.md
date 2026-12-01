# xmem

## What the game does (measured)

- Reserves a placeholder of 196 MiB below 4 GiB, then replaces five slices of it with `MEM_REPLACE_PLACEHOLDER` (now mappable), allocates 711 MiB of physical pages, and maps them into those slices.
- Reserves two 24 GiB regions (`0x200000000`, `0x800000000`) at boot; later reserves a 6.09 GiB mappable region outside the arena and maps 99,776 pages into it (gate 9).
- Uses a bump allocator per scope (`0x1456a2a60`): the first allocation in a scope calls the next hook once, later ones are slices of the same block.

## Design

- The arena lives below 4 GiB so vkd3d-proton can open heaps on it; every window in use is one `MEM_PRIVATE` allocation with `Base == AllocationBase`.
- `xmem_kit_window_of(address)`, `xmem_kit_window_at(index)`, `xmem_kit_window_count()` expose the windows; `xmem_kit_window_adopt(allocation_base, region_size)` adopts a reservation the game's own allocator made (heap opens at the allocation base, resources sit at their offset inside it).
- PFNs are ownership tokens (`Home[pfn]` = last VA), not `pfn-1 == slot`: the game allocates 11,361 pages before mapping selected VA ranges.
- Mapping into a reservation outside the arena (`kit_map_run_outside`) validates every PFN, stores the old contents, commits the run with the Wine-working placeholder pattern, and fills page by page. Invalid or already-mapped PFNs return NULL with a log line.
- Dual-VA aliasing is refused (`ERROR_NOT_SUPPORTED`): every `MEM_MAPPED` section form measured as `Substituted` on this box, so a real alias would only be reachable through memory the GPU cannot read.

## Numbers

- Arena probe: 3 runs x 3 reps, Aliased 9/9, negative control pass 9/9, dual-VA refused err 50 9/9, zero import-failure lines.
- CPU test suite: 38 checks including a replay of the game's own call pattern.
- A run that commits the 6 GiB region needs about 14 GB of memory for the test process; under an 8 GB cgroup it is OOM-killed (exit 143).

## Mirror: how a game write reaches the heap window

The GPU reads the heap window, the game writes the arena VM. A page the heap has not seen yet must be filled before the GPU reads it, and the two policies are measured, not chosen by taste. One map cycle of 6,720 pages x 64 KiB (`XMEM_KIT_ALIAS`):

| policy | pages copied at map | bytes copied at map | faults | map cost | fault cost |
|---|---|---|---|---|---|
| eager | 6,720 | 440,401,920 | 0 | 133-157 ms | - |
| lazy | 0 | 0 | 40 | 5.2-5.7 ms | +0.93 ms |

The game touched 40 of the 6,720 pages, so lazy copied **2,621,440 B** and left 437,780,480 B uncopied (0.6 % of eager); run of 2026-12-01 18:32, `xmem_kit_copy_bytes` in the same log as the run's gate. Eager's cost is paid at map for pages nobody reads; lazy's cost is one fault per touched page, paid only when the game actually writes. The window flips to eager only after a run shows more than 60 % of its pages touched in one map cycle; the threshold is not armed from a guess.

The submodule pinned here has the eager mirror and `xmem_kit_copy_bytes`; the lazy fill is measured on the xmem line and is not pinned in this kit yet.

## Budget guard

`xmem_kit_budget_interval(copied, frames)` fails a run when the copied bytes per frame exceed `XMEM_KIT_BUDGET_MB` for `XMEM_KIT_BUDGET_INTERVALS` consecutive intervals: exactly one `budget: EXCEEDED copied_per_frame=... limit=... intervals=...` line, then `TerminateProcess(..., 77)`. It is off by default. Verified with child processes: 2 MiB/frame against a 1 MiB limit exits 77 with one line, 256 KiB/frame exits 0 without a line, and alternating 2 MiB/256 KiB exits 0 because the streak resets instead of accumulating. Not in the pinned submodule.
