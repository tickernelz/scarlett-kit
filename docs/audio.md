# audio: the APU heap, AcpHal and XApu (system/)

## What the game does (measured)

The title's audio start-up (`0x1443ad8b0`) runs three checks in a row and stops on an `int3` at `0x1443ad94e` when any of them fails:

1. `ApuCreateHeap((0x1c7 or 0xff) << 20, 0x226e00)`.
2. `0x1443aec40`: `AcpHalAllocateShapeContexts` with `numXmaContexts = 350` and the other five counts 0, then `memset` of the returned XMA array (350 x 64 bytes), `AcpHalCreate`, `Connect(0x1000, 0x1000)` and one `SubmitCommand(2, ...)`. Right after the shape contexts it takes `ApuAlloc(0x222e00, alignment 0x800, APU_ALLOC_NONCACHED)` and writes into the block without checking the result.
3. `0x1443aee50`: `XApuConnect` with the parameters at `.rdata 0x14617c360`: `DecodeOpus`, 256 streams, 2 queued commands per stream, `baseDataLength 0x104000`, `maxFrameCountPerOutput 0`, options `DisableFifoOrdering`.

## APU heap (`apu.c`)

- One heap per process, as `apu.h` documents: a reserved region split into a cached and a non-cached span, both rounded up to 64 KiB. APU addresses are `0x10000000` plus the offset into the region.
- An `ApuAlloc` or `AcpHalAllocateShapeContexts` before `ApuCreateHeap` creates the default heap (64 MiB cached, 0x120000 non-cached), and a later `ApuCreateHeap` fails with `APU_E_HEAP_ALREADY_ALLOCATED`. A zero non-cached size also takes the default. `apu.h` calls the default "~1MB" and `acphal.h` says it holds every context maximum; the maxima need 0x114000 bytes, so the default is that rounded up to 64 KiB.
- Blocks are kept in a sorted list per span and placed first-fit, so `ApuFree` gives the room back and a freed address no longer maps. Pages are committed up to a watermark and stay committed after a free.
- `ApuAlloc` follows the header's argument rules: a null output, a zero size, an alignment below 4 or not a power of two, or a flag other than `APU_ALLOC_CACHED`/`APU_ALLOC_NONCACHED` is `E_INVALIDARG`. Alignments above 64 KiB are refused and logged.
- The game asks for 0x226e00 non-cached bytes and then uses 0x5780 for XMA contexts plus 0x222e00 at 0x800 alignment, 0x1780 bytes more than it asked for. The 64 KiB rounding (0x230000) holds both; the host test replays that sequence.

## Shape contexts (`acphal.c`)

- `SHAPE_CONTEXTS` is the 0x60-byte record of `acphal.h`: six counts, six CPU pointers, six APU addresses (static asserts on the offsets).
- Counts above the header maxima (SRC, EQ/Comp, Filt/Vol, DMA 4096; XMA 512; PCM 3584) are `E_INVALIDARG`. When the SRC or PCM count is non-zero, SRC must equal XMA plus PCM; the game's request (XMA only) is valid under that rule.
- Each requested array comes from the non-cached heap at 64-byte alignment and is zeroed; a type with count 0 gets a null pointer and APU address 0. If one array does not fit, the ones already taken are freed and the call returns `E_OUTOFMEMORY` with no arrays.
- A second allocation returns `ACP_E_ALREADY_ALLOCATED`. `AcpHalReleaseShapeContexts` returns `ACP_E_NOT_ALLOCATED` when nothing is allocated and `ACP_E_STILL_CONNECTED` while any `IAcpHal` is connected; otherwise it frees every array.

## XApu (`xapu.c`)

`XApuConnect` checks the parameters `xapu.h` documents and returns `E_INVALIDARG` otherwise: process type 1-3, 1-500 streams, 1-16 queued commands per stream, a non-zero `baseDataLength`, `maxFrameCountPerOutput` 0 for `DecodeOpus` and one of 256, 480, 512, 960, 1024 for the other types, and no option bits above `EnableResultReadyEvent`. The base data is page-aligned system memory (the header asks for 16 bytes).

## Known limits

- `apu.h` says any ACP HAL or APU call before `ApuCreateHeap` creates the default heap. The kit creates it only from `ApuAlloc` and `AcpHalAllocateShapeContexts`; `AcpHalCreate`, `ApuMapVirtualAddress`, `ApuMapApuAddress` and `ApuIsVirtualAddressValid` do not, so an `ApuCreateHeap` after only those calls succeeds where the console returns `APU_E_HEAP_ALREADY_ALLOCATED`. The game calls `ApuCreateHeap` first.
- `ApuAlloc` scans the gaps of its span from the start (first fit). Host bench, -O2, 4 KiB cached blocks at 16-byte alignment: 209 ns per call with 64 live blocks, 1.1 us with 1,024, 9.2 us with 8,192; `ApuMapVirtualAddress` 23-63 ns; `ApuFree` in FIFO order 2.3 us with 8,192. The game makes two non-cached allocations at init, so this is not a hot path yet.

## Not implemented yet

- The ACP command queue: `SubmitCommand` accepts a command and does nothing with it, and no message is ever queued.
- XApu processing: `XApuEnqueueCommand` counts commands, no Opus decode runs, and `XApuDequeueResult` always answers `XAPU_E_PENDING_RESULTS`.

## Tests

`make -C host system && host/out/system_host_test`. The shape-context cases that need a process without a heap run in forked children (`isolated: ...` lines): the game's heap sequence, the default heap, the default non-cached size and the rollback of a failed request.
