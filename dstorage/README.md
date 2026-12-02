# dstorage: XCRDAPI.dll replacement (stage 1; stage 2 adds the queue)

Round 1 of review asked for changes on the first stage-2 build; rounds 2 and 3 asked for more on the
results. This is the build after all three. Round 1: the file-tail read, Close with pending statuses, the failure
window on EnqueueStatus, one z_stream per worker, one event per worker for overlapped reads, the drive map's
fallback rule. Round 2: a failure recorded before EnqueueStatus now reaches the status entry, Close without a
worker no longer leaks the status array. Round 3: that workerless drain released the title's event handles
(entries of EnqueueSetEvent) as if they were status arrays; it now releases status entries only. Details below.

Replaces the title's XCRDAPI.dll with the kit's own DirectStorage factory. Stage 2 adds the slots the title calls:
OpenFile, CreateStatusArray, CreateQueue1 and the queue behind them (EnqueueRequest / EnqueueStatus / Submit / Close,
none + zlib decompression). Everything the title does not call stays E_NOTIMPL.

Build identity: dstorage/out/XCRDAPI.dll sha256 b6be88752b824f5b4f9075f48124f2947f907267d51dc0ca75cfe71138d79ba4
(reproducible: `make reproducible` builds twice from the same source and both files are byte-identical, because
LDFLAGS has -Wl,--no-insert-timestamp; .text sha256 aa38fcee809744c4fe75342995425ba50da1c0c5c69a6520de0cec19ba185903;
`make reproducible` prints both sha256).
Dependencies: KERNEL32.dll, msvcrt.dll, USER32.dll only. zlib 1.3.1 is vendored under zlib/ (zlib licence, inflate
side only: adler32 crc32 inflate inffast inftrees zutil; tarball sha256 17e88863f3600672ab49182f217281b6fc4d3c762bde361935e436a95214d05c
from github.com/madler/zlib v1.3.1) and linked statically with -DZ_SOLO, so the DLL passes its own HeapAlloc
allocator to inflateInit. Nothing is loaded at run time.

## How the launcher picks this DLL over kit/system

the launcher (`tools/launcher.sh`) installs candidates in this order, a later module replacing an earlier one for the same file name:
    system  <  graphics  <  xmem  <  xgameruntime  <  gameinput  <  dstorage
Both the system module's stub and this module's DLL are candidates; dstorage runs last and wins. Measured
2026-11-30 22:1x UTC: "replacement DLLs installed from kit/: 13; rejected: 0", the overlay's `XCRDAPI.dll` sha256
32cd96b69a61136c (this module). After `make clean` here the launcher silently installs the system module's E_NOTIMPL stub and prints
"installed: 12": check the sha above after every launcher build.

## Build, verify, test

    make -C kit/dstorage all verify
    make -C kit/dstorage reproducible
    make -C kit/dstorage test

make test builds test/factory_test.c, puts it beside the DLL with the two data files from test/data/ and runs it
under Wine (host test, no title), then builds and runs test/probe.c in its five modes (status, close4, close40,
tail, submit), test/probe2.c and test/probe3.c in its two modes (event, mixed): the reviewer's negative controls
from review rounds 1 to 3, kept as regression tests (`make -C test probe`).
Every wait has a 5 s time-out, so a hang shows as FAIL, not as a stuck run; the probe run disables winedbg so a
fault exits instead of sitting in the debugger.

## Contract per method (stage 2)

Factory (IDStorageFactoryX / X1 / X2, IID 62959d11-d45f-4884-a0a3-f7862ea243ae is what the title asks for):
one object per process (DStorageGetFactory returns the same pointer every call and holds one reference of its own,
so the title's final Release leaves the count at 1 and the object alive, as the header's "static factory" implies).

| Factory method | slot | Behaviour |
|---|---|---|
| QueryInterface / AddRef / Release | 0 / 1 / 2 | IUnknown, FactoryX, X1, X2 -> same object; other IID -> E_NOINTERFACE, *ppv NULL |
| CreateQueue | 3 | E_POINTER for a NULL desc, otherwise forwarded to CreateQueue1 with Options = 0 |
| OpenFile | 4 | real file object (below); no debug line on the success path except the first file |
| CreateStatusArray | 5 | real status array (below) |
| SetCpuAffinity | 6 | E_NOTIMPL, debug line |
| SetDebugFlags | 7 | accepted, nothing behind it |
| SetStagingBufferSize | 8 | enum value -> ONE staging buffer owned by the factory, allocated now with VirtualAlloc, 4 KiB aligned, capacity = the value in bytes (0 = no buffer); while a queue is open or a file is open -> E_DSTORAGE_STAGING_BUFFER_LOCKED (dstorageerr.h); other value -> E_DSTORAGE_INVALID_STAGING_BUFFER_SIZE |
| GetStats | 9 | zero-filled, then CurrentOpenFileCount / MaxOpenFileCount / CumulativeOpenFileCount / ErrorCount from real counters |
| CreateQueue1 | 10 | real queue (below) |

OpenFile(path, riid, ppv), the drive map (director decision A):
- Resolution follows the director's decision A exactly: the path is first tried exactly as given (this is what the
  launcher's Wine prefix resolves: dosdevices g: t: d: are symlinks, so G:\appdata0.rpf opens the game file). If
  that fails and the drive is G:, T: or D: (letter compared case-insensitively: g: and G: are the same drive) and
  SCARLETT_DRIVE_G / _T / _D is set, that directory with the rest of the path appended is the ONLY other attempt:
  a set env var whose file is missing returns the error, it never falls through to another directory. The
  executable's directory is used only when the env var is empty, and for any other drive letter (which also prints
  one "unknown drive" debug line). Without the env vars every drive therefore falls back to the executable
  directory; the launcher needs no env var because its prefix already maps the drives.
- File opened with GENERIC_READ, FILE_SHARE_READ|WRITE|DELETE, FILE_FLAG_NO_BUFFERING|FILE_FLAG_OVERLAPPED, as the
  DirectStorage contract says (reads bypass the OS page cache, so a 76 GB archive is not pulled into host memory).
  Measured on this host with O_DIRECT (the flag Wine maps NO_BUFFERING to): neither ntfs3 (<win-drive>, the game volume)
  nor tmpfs enforces sector alignment (offset 1, length 100 and a misaligned buffer all succeed), so under Wine the
  flag only switches caching off; on native Windows the alignment rules apply and the staging path below is what
  keeps such requests working.
- riid must be IID_IDStorageFileX (43704f9f-27c6-4a9f-8815-d16527894df4) or IUnknown, else E_NOINTERFACE.
- Missing file -> HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) = 0x80070002 with *ppv NULL; any other failure returns
  that Win32 error as HRESULT. NULL path or ppv -> E_POINTER. Only the failure path prints a debug line (with hr
  and path); the success path prints one line for the first file only, because OpenFile is called in a loop
  (0x1428C9D54).
- IDStorageFileX: QueryInterface / AddRef / Release (frees at 0 and closes the handle), Close (idempotent; the
  handle becomes NULL), GetHandle (NULL after Close). Slots past GetHandle are not in the header and
  are not provided: the vtable ends at slot 4.
- GetHandle opens a new handle on every call: the same path, GENERIC_READ, FILE_SHARE_READ, synchronous and buffered,
  owned by the caller (dstorage_xs.h:356-364: "should be closed with CloseHandle()"). The object's own handle is
  FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING, so handing it out made a positional ReadFile return 997
  (ERROR_IO_PENDING) and let the caller's CloseHandle break every later request on that file; the host test shows both
  on the old code (7 checks fail) and neither now. A DuplicateHandle would share the overlapped file object.

CreateStatusArray(capacity, name, riid, ppv): capacity >= 1, riid = IID_IDStorageStatusArrayX
(cd66d752-2786-44f7-9070-e2a6fdad3f1b) or IUnknown. Every slot starts as S_OK, so IsComplete(i) is TRUE for a slot
nothing was enqueued into (xcl's observed semantics; the title polls IsComplete(0) in a Sleep(1) loop and a slot
that starts pending would hang it). EnqueueStatus sets the slot to E_PENDING and the worker writes the final HRESULT
when every command enqueued before that status entry on the same queue has finished. GetHResult(i) for i >= capacity
-> E_DSTORAGE_INDEX_BOUND; IsComplete(i) for i >= capacity -> TRUE (the poll loop of a title that asks for an index
it never enqueued must end, not spin). The HRESULT a status entry receives is the first failure the worker recorded
since the previous status entry of the same queue was taken, whatever the order of enqueue relative to that failure
(on an auto-submit queue, or an AutoSubmitDisabled queue whose worker is still awake, a request can fail before the
title calls EnqueueStatus for it). The queue keeps one flag and one HRESULT for that window; taking a status entry
clears both. An earlier design compared a failure sequence number captured at enqueue time and reported S_OK in
exactly that case (review rounds 1 and 2, blocker 3 / blocker 1); it is gone.

CreateQueue1(desc, riid, ppv), desc = DSTORAGE_QUEUE_DESC1 (32 bytes: SourceType @0, Capacity u16 @8, Priority i8
@0xA, Name @0x10, Options u64 @0x18; static asserts against the header):
- Capacity 1..0x2000 -> else E_DSTORAGE_INVALID_QUEUE_CAPACITY (a capacity below DSTORAGE_MIN_QUEUE_CAPACITY
  0x80 is accepted and reported in one debug line, see limits); Priority -1..2 -> else
  E_DSTORAGE_INVALID_QUEUE_PRIORITY; SourceType 0 (file) or 1 (memory) -> else E_DSTORAGE_INVALID_SOURCE_TYPE;
  a memory queue must have priority REALTIME -> else E_DSTORAGE_INVALID_MEMORY_QUEUE_PRIORITY; reserved option
  bits -> E_INVALIDARG. riid = IID_IDStorageQueueX (a3f6649a-...), X1 (3c02cb0c-..., what the title asks for) or
  X2 (3af5c948-...), one object answers all three. One debug line per queue created.
- DSTORAGE_MIN_QUEUE_CAPACITY (0x80) is NOT enforced. dstorage_xs.h defines it and E_DSTORAGE_INVALID_QUEUE_CAPACITY
  is "Invalid queue capacity parameter", so the header wants capacities in 0x80..0x2000; but the title's own desc
  stores its argument + 0x3F (0x1428C95A3 add $0x3f,%edi) and that argument's value has never been measured (the
  title has not reached CreateQueue1). Rejecting a small capacity would be an int3 at 0x1428C95CE on a guess, so
  capacities of 1..0x7F are accepted and reported in one debug line; the host test's queue uses 0x40. To be decided
  with the first title run that reaches the queue.

Queue (IDStorageQueueX1 = X slots + EnqueueSetEvent; X2's Query1 is slot 13):
| Queue method | slot | Behaviour |
|---|---|---|
| EnqueueRequest | 0x18 | copies the 0x48-byte request into the ring; counts it (bit 21, bit 22, zlib, BCPack, swizzle); with AutoSubmitDisabled (desc Options bit 0 = 1, the title's value) nothing runs until Submit |
| EnqueueStatus | 0x20 | slot -> E_PENDING, completed in queue order (see above); invalid array or index -> debug line, nothing enqueued |
| EnqueueSignal | 0x28 | E_DSTORAGE_INVALID_FENCE path: debug line, nothing enqueued (the title never calls it; no D3D12X fence exists yet) |
| Submit | 0x30 | starts the worker on the first call and releases the enqueued commands to it |
| CancelRequestsWithTag | 0x38 | marks not-yet-started requests whose (tag & mask) == value as cancelled; a cancelled request is not a failure and leaves its destination untouched |
| Close | 0x40 | idempotent; every status entry still in the ring is set to E_DSTORAGE_QUEUE_CLOSED under the queue lock (so a title polling it stops); the worker releases the entries it then skips; if no worker ever ran (AutoSubmitDisabled and no Submit) the queue itself drains the ring and releases every status entry's reference before the object is freed (it looks at the command type, so EnqueueSetEvent entries and the title's event handles in them are left alone); later enqueues are dropped |
| GetErrorEvent / RetrieveErrorRecord | 0x48 / 0x50 | manual-reset event + DSTORAGE_ERROR_RECORD (0x290 bytes) of the first failure since the last retrieval |
| Query / Query1 | 0x58 / 13 | real EmptySlotCount (capacity - count - 1, 0 when the ring is full); RequestCountUntilAutoSubmit = 0 |
| EnqueueSetEvent | 0x60 | SetEvent when every command before it finished |

EnqueueRequest validation, in this order, each a real dstorageerr.h code written into the status entry that follows
and into the error record: Reserved bits -> E_DSTORAGE_RESERVED_FIELDS; DestinationIsPhysicalPages (bit 21) or
SourceIsPhysicalPages -> E_NOTIMPL plus one debug line per request (see below); SwizzleMode != 0 -> E_NOTIMPL
(>= DSTORAGE_SWIZZLE_MODE_MAX -> E_DSTORAGE_INVALID_SWIZZLE_MODE); BcpackMode != 0 -> E_NOTIMPL (> BC7 ->
E_DSTORAGE_INVALID_BCPACK_MODE); SourceType not 0/1 -> E_DSTORAGE_INVALID_SOURCE_TYPE; DestinationSize > 32 MiB ->
E_DSTORAGE_REQUEST_TOO_LARGE; NULL or unreadable Source, or a Destination that IsBadWritePtr rejects over its whole size ->
E_DSTORAGE_ACCESS_VIOLATION (the write probe runs vectored handlers first, so an xmem mirror page that is PAGE_NOACCESS or
PAGE_READONLY until a fault opens it is opened before ReadFile writes into it from the kernel, which no handler sees); File not an
object of this factory -> E_DSTORAGE_INVALID_FILE_HANDLE (the pointer is probed with VirtualQuery first, so a
foreign pointer is an error, not a fault); file closed -> E_DSTORAGE_FILE_NOT_OPEN; FileOffset + SourceSize past
the end -> E_DSTORAGE_END_OF_FILE; DestinationSize != SourceSize without decompression ->
E_DSTORAGE_INVALID_DESTINATION_SIZE.

Reads and the staging buffer (director notes of 2026-11-30 14:50 UTC): every file read goes through one function.
A request whose offset, length and destination address are all sector (512) aligned is read straight into the
destination with unbuffered overlapped ReadFile in 4 MiB chunks. Any other request is read into the factory's
staging buffer (the 32 MiB the title asked for; aligned down to the sector at the start and up at the end), then
memcpy'd to the destination. The sector-rounded span may run past the end of the file: every RPF has a size that
is not a multiple of 512, so the reader distinguishes the span it asks for from the bytes it needs (offset +
length - aligned start); a short read or ERROR_HANDLE_EOF after the needed bytes is success, only a read that
ends before them is E_DSTORAGE_END_OF_FILE (round-1 bug 1). Each worker thread owns one manual-reset event that it
puts in OVERLAPPED.hEvent for every read, so several workers reading the same file never wait on each other's
completion (round-1 major 5; not reproducible under Wine, real on native Windows). The buffer is shared by every queue through the factory's SRWLOCK taken exclusive for
the duration of one read: two queues asking at the same time are serialised (they queue, they never fail) and the
wait is counted. A request whose sector-rounded span exceeds the staging size, and every compressed or unaligned
file request while the staging size is 0, fails with E_DSTORAGE_STAGING_BUFFER_TOO_SMALL (dstorageerr.h). There is
no HeapAlloc on the per-request path. Each worker thread owns one z_stream for its whole life (inflateInit when
it starts, inflateReset per request, inflateEnd when it exits), so zlib's inflate_state is allocated once per
worker, not once per request (round-1 major 4). Measured the reviewer's way, by hooking the DLL's HeapAlloc and
HeapFree imports and counting calls: 2 before and 2 after 1536 streaming requests (768 zlib + 768 unaligned file),
delta 0 for both. The earlier HeapWalk block count (113 -> 113) could not show paired alloc/free calls and is no
longer the evidence.

Decompression: none = the read above with DestinationSize == SourceSize. ZlibDecompress (bit 0) = RFC 1950 through
the worker's z_stream: for a file source the compressed bytes are read into the staging buffer (lock held) or
taken from the request (memory source), the 2-byte header is checked (CM = 8, FCHECK, no FDICT), then
inflateReset + inflate(Z_FINISH); the staging lock is released after inflate. If inflateInit failed when the
worker started, every zlib request on that queue fails with E_DSTORAGE_DECOMPRESSION_ERROR.
zlib's "incorrect data check" / "incorrect length check" -> E_DSTORAGE_ZLIB_PARITY_FAIL, other Z_DATA_ERROR /
Z_BUF_ERROR / Z_NEED_DICT -> E_DSTORAGE_ZLIB_BAD_DATA, bad header -> E_DSTORAGE_ZLIB_BAD_HEADER, anything else
-> E_DSTORAGE_DECOMPRESSION_ERROR. The destination is written by inflate directly; on a parity or data error the
destination holds the bytes inflated so far (that is what a failed inflate leaves behind) and the status entry
carries the error, never S_OK. Every other mode (BCPACK, GDeflate through custom formats) fails with the code
above; no mode ever returns S_OK with a zero-filled destination.

Worker: one thread per queue, created by the first Submit (or by the first enqueue on a queue without
AutoSubmitDisabled); it runs the ring in order and exits when Close has drained it. A status entry is written only
after the bytes of every request before it are in the destination. EnqueueRequest / EnqueueStatus / EnqueueSetEvent
block (condition variable) while the ring is full, as dstorage_xs.h:997 says for EnqueueSetEvent, and wake when the
worker takes a slot; a closed queue rejects them. With AutoSubmitDisabled the title must therefore Submit before
the ring holds `capacity` entries, which is what the header's "the queue can accept capacity requests" means.

Bit 21 / bit 22 census (director decision C): the factory counts every enqueued request by DestinationIsPhysicalPages,
memory source, zlib, BCPack and swizzle, and prints the six numbers as one block for the 1st..8th request and then
at 16, 32, ..., 16384 requests ("IDStorageQueueX: requests enqueued so far = N"). A bit-21 request fails with
E_NOTIMPL and its own debug line; nothing is written to a page array.

Progress line: at most once per second, from an enqueue, a Submit or the worker, and once each time a queue's worker
empties its ring (`progress drained`), the factory prints
"IDStorageQueueX: progress t_ms= enqueued= unsubmitted= done= failed= submits= status_done= events_set= enqueue_waits=
source_kb= destination_kb=". t_ms counts from the first progress event; done counts requests whose bytes are in the
destination; unsubmitted counts requests on AutoSubmitDisabled queues that no Submit has released. IsComplete is polled
about 2.2 million times per boot, so it counts nothing and prints nothing: it only compares its return address with the
sites already seen. The first call of EnqueueRequest, EnqueueStatus, Submit, IsComplete and IDStorageFileX::GetHandle
from each title rva prints one "first called from rva" line; VirtualQuery runs only for an address not seen before.
The title's first boot (kit main 8ccc89e) reads 4,200 zlib requests, 134 MB compressed to 268 MB, before 10.4 s and
then idles; its assets come through its own ReadFile calls, not DStorage.

Destination probe cost: IsBadWritePtr touches one byte per 4 KiB page of each destination. Over a boot's 394,161 KiB of
destinations in 64 KiB requests (6,158 calls, resident pages) it took 1.09-1.25 ms in total, against 14.8-15.0 ms for the
VirtualQuery that PointerReadable made per request (`ibwp.exe` micro-benchmark under Wine 11.21, three runs). In the boot
itself the first 4,199 requests drained at `t_ms=1208` with IsBadWritePtr and at `t_ms=1310` with PointerReadable (one
run each on the same profile, `run-20261203-055303` and `run-20261203-055435`).

## Host test (test/factory_test.c; `make test` prints the raw output)

checks=170 failures=0, make test exit=0 (2026-12-03; 164 after review rounds 1 to 3 on 2026-12-01; raw output
the round-3 host-test log kept with the review record). What it proves, in order: the factory is one object per
process; SetStagingBufferSize enum + E_DSTORAGE_STAGING_BUFFER_LOCKED while a file is open; OpenFile on a real
file (handle valid, size read back), missing file -> 0x80070002 + NULL, wrong IID -> E_NOINTERFACE, NULL path ->
E_POINTER; the drive map through SCARLETT_DRIVE_G, a lower-case drive letter, the T: and unknown-drive fallbacks;
CreateStatusArray (fresh slot IsComplete TRUE / S_OK, E_DSTORAGE_INDEX_BOUND); CreateQueue1 + the five validation
codes + wrong IID; a 64 KiB read at the unaligned offset 0x12345 of a 1 MiB pattern file -> byte-exact, destination
untouched before Submit, IsComplete FALSE until the bytes are there; a zlib memory chunk; the real record-0 XBCH
chunk from shaders.rpf (test/data/zlib_record0_xbch.z, 1521 bytes -> 6722, Adler-32 22fcb3d9) byte-exact, the same
chunk with a flipped Adler trailer -> E_DSTORAGE_ZLIB_PARITY_FAIL, with corrupted deflate data ->
E_DSTORAGE_ZLIB_BAD_DATA, a non-zlib file source -> E_DSTORAGE_ZLIB_BAD_HEADER; BCPack BC1 / BCPack 9 / swizzle 1
-> E_NOTIMPL / E_DSTORAGE_INVALID_BCPACK_MODE / E_NOTIMPL with the destination untouched; bit 21 -> E_NOTIMPL;
EnqueueSignal returns; a status entry enqueued before a request does not wait for it; end of file ->
E_DSTORAGE_END_OF_FILE, a foreign file pointer -> E_DSTORAGE_INVALID_FILE_HANDLE, an unreadable destination ->
E_DSTORAGE_ACCESS_VIOLATION; the error record (FailureCount, HResult, CommandType, Filename, FileOffset, Name) and
its reset; Close semantics (E_DSTORAGE_QUEUE_CLOSED, a closed queue ignores enqueues, GetHandle NULL after Close,
Close twice); GetStats file counts.

The unbuffered/staging part (added on the director's request): a 48-case matrix of offsets {0, 1, 511, 512, 0x12345,
0x20001} x lengths {1, 100, 511, 512, 513, 4096, 1000, 0x1234} on a 1 MiB pattern file, every case byte-exact
(48 of 48), including offset+1 and length+1; DestinationSize > 32 MiB -> E_DSTORAGE_REQUEST_TOO_LARGE; and the
allocation/throughput measurement (`make test` prints these numbers):
    32 batches x (24 zlib memory inflates of 1521 -> 6722 bytes + 24 unaligned file reads of 1521 bytes) = 1536 requests in 0.035 s
    zlib inflate: 33.5 MB/s compressed in, 148.2 MB/s decompressed out; unaligned file read: 33.5 MB/s
    process heap busy blocks: 113 before, 113 after 1536 requests
These are per-request numbers for a 6.7 KB chunk (one real shaders.rpf record), so request overhead dominates
and they are a floor, not the codec's throughput; the inflate itself is zlib 1.3.1 unchanged. Batches are 48
requests because the test queue's capacity is 64 and an enqueue blocks when the ring is full (next section).
The HeapWalk number above predates round 1 and is kept only as history; the allocation proof is the import hook
(2 -> 2 HeapAlloc calls over 1536 requests).

Added in round 1: the file tail. A 1000-byte file (mod 512 = 464, like every RPF: appdata0.rpf is 8880 mod 512 =
176, shaders.rpf mod 512 = 496) read at offset 990 len 10, offset 0 len 1000 into an unaligned destination,
offset 600 len 400 (crossing the last sector) and offset 512 len 488: all S_OK and byte-exact; the same with a
1521-byte file holding a zlib chunk read through the file-source zlib path: S_OK. Before round 1 each of these
returned HRESULT_FROM_WIN32(ERROR_HANDLE_EOF) = 0x80070026.

Regression probes from the review (test/probe.c, run by make test):
  status   : failing request, 24 slow copies, status S1, Submit, 30 ms, a good request, S2 -> S1 =
             E_DSTORAGE_INVALID_DESTINATION_SIZE, S2 = S_OK (before: S1 = S_OK)
  close4 / close40 : Close with 4 / 40 status entries pending while the worker is busy -> Close returns,
             Release -> 0, every slot E_DSTORAGE_QUEUE_CLOSED (before: page fault in the worker / stack overflow)
  tail     : 1000-byte file, offset 990 len 10 and the whole file into an unaligned destination -> S_OK,
             bytes match (before: 0x80070026)
  submit   : AutoSubmitDisabled, a second batch without Submit does not run after 200 ms
  probe2   : auto-submit queue, a failing request runs before EnqueueStatus -> status hr =
             E_DSTORAGE_INVALID_DESTINATION_SIZE, the next window S_OK (before round 2: S_OK);
             AutoSubmitDisabled queue, request + status, Close without Submit -> slot
             E_DSTORAGE_QUEUE_CLOSED, queue Release -> 0, status array final Release -> 0
             (before round 2: 1, a leak)
  probe3   : AutoSubmitDisabled queue, EnqueueSetEvent(title handle), no Submit, Close + Release -> queue
             Release -> 0, the title's handle still valid; status, EnqueueSetEvent, status -> Release -> 0,
             status array final Release -> 0 (before round 3: page fault on the handle in both)

Bugs the test caught before any title run: inflateInit returned Z_STREAM_ERROR (Z_SOLO without an allocator), a
page fault reading the vtable of a foreign File pointer, and a status entry carrying the previous batch's error
(now bound to the failure sequence number at enqueue time).

## Boot result (stage 2, 2026-11-30 22:0x-22:5x UTC; the summary is `evidence/stage2_m0_summary.txt`)

Run through the launcher with the round-1 build in the launcher's overlay (sha 32cd96b69a61136c; the raw log and the summary are kept with the review record), game exe byte-identical
(e95020b2fa4a721d...). Kit lines in order, then the end:
    IDStorageFactoryX::SetStagingBufferSize accepted size (one factory staging buffer, sector aligned, allocated now) 33554432
    IDStorageFactoryX::OpenFile first file opened path="G:\\appdata0.rpf"
    scarlett-kit d3d12_xs: the GPU does not read the xmem arena (host memory import refused by the driver); CreatePlacedResourceX returns E_FAIL, no silent staging copy
    scarlett-kit d3d12_xs: unimplemented command slot ignored: D3D12GraphicsCommandList6.SyncBottomOfPipeX / SyncTopOfPipeX
    scarlett-kit d3d12_xs: unimplemented slot: D3D12Device11.CreatePlacedResourceX1 (slot 133) -> E_NOTIMPL
    exit=3, the title's own crash report on T: (Game State: System Init / Streaming Requests: 0 / TileHeap: 0Mb)
The stage-2 goal is reached: the line "OpenFile is not implemented" is gone, appdata0.rpf opens through the launcher's g:
mapping with FILE_FLAG_NO_BUFFERING, and no dstorage line reports a failure. Four runs with stage-2 DLLs
(aa2eb7e8, 65d1d19b, 1c579a22, 139667bd) all show the same order: factory, staging buffer, first OpenFile, then
d3d12_xs. The two kit-graphics lines differ between runs because kit/graphics is being changed by its own task
(the arena E_FAIL in one run, CreatePlacedResourceX1 E_NOTIMPL in another); that is not this module's doing.
Next stop, measured: NOT DirectStorage. After the first OpenFile the title creates its D3D12X device before the
streamer (0x1428C9460, which calls CreateStatusArray + CreateQueue1) runs, and kit/graphics cannot place a
resource on the xmem arena yet, so the title ends in its crash handler before CreateStatusArray / CreateQueue1 /
EnqueueRequest are ever called. CreateStatusArray, CreateQueue1, the queue and the staging path therefore have no
title run yet; their proof is the host test. The bit-21 / bit-22 census is empty for the same reason (no request
was ever enqueued by the title). Director's decision on this (comment 2026-11-30 15:18 UTC): stage 2 passes, the
boot is now held by the xmem arena rework, and requests whose destination is the arena must wait for the new arena.

The round-2 and round-3 builds have NOT reached DirectStorage in a boot run. Two runs on 2026-11-30 23:40-23:47
UTC with the round-2 build stopped before any dstorage line because the xmem arena could not be allocated (raw
output and summary kept with the review record):
    err:virtual:map_anon_area anon mmap error Cannot allocate memory, size 0x3ffffff0000   (xmem_kit, first run)
    err:virtual:map_anon_area anon mmap error Cannot allocate memory, size 0x40000000000    (xmem_kit_v2, second run)
    scarlett-kit d3d12_xs: D3D12ConfigureVirtualMemoryX: xmem arena is empty
    Unhandled exception 0x80000003 at 0x141E1CFE9 -> exit=3, no crash report on T:
the overlay's `game/xmem.dll` changed between the two runs (ce265092f94436a8 -> 3613d3e2b2fdbc02) because the xmem submodule
is being rebuilt at the same time; that is the module the title stops in. The
DirectStorage lines of the run above are therefore still the round-1 evidence; this module's proof for the
later builds is the host test and the probes.
The round-3 build (sha b6be88752b824f5b) could not be run at all on 2026-12-01 00:10 UTC: the box had just
rebooted (uptime 9 min) and the game volume was not mounted, so the game executable was a dangling
symlink and the launcher could not copy the shipped GDK DLLs. Mounting that volume needs root
and is outside this module; the run has to be repeated once <win-drive> is back.

Two environment facts for whoever repeats the run:
- This run's session had no DISPLAY and no XAUTHORITY. Wine then has no display driver, CreateWindowExA
  (sgaWindowClass, IAT 0x146793c48, called from 0x142478440) returns NULL and the title stops at int3 0x1419F4F58
  (exit=3, a 98 KB minidump on T:, no kit line after SetStagingBufferSize). With DISPLAY=:0 and
  XAUTHORITY=<kwin's --xwayland-xauthority file> the same DLL reaches the result above. The launcher's
  DISPLAY default (:0) is not enough on its own.
- WINEDEBUG=+loaddll,+debugstr prints every OutputDebugStringA as a DBG_PRINTEXCEPTION_C line; that is noise.

## Limits, stated honestly

- One staging buffer for the whole factory means one unbuffered unaligned read at a time across all queues
  (reads are serialised, not parallel). With the title's 17 queues that is a throughput ceiling, not a
  correctness problem; a per-priority set of buffers or a pool is the next step once the R2 numbers below exist.
- One thread per queue (the issue's spec). The title creates 17 queues (ScarlettCompat's boot log), so that is
  up to 17 threads. A shared worker pool with a global compressed-bytes budget is the R2 proposal
  (the R2 reimplementation map kept with the review record, VIctory dstorage.rs:7-16). The R2 baseline (thread per queue, this DLL)
  measured here on the host test, chunk 1521 -> 6722 bytes: 33.5 MB/s compressed in / 148.2 MB/s out, one thread
  per queue, 0 heap allocations per request, staging memory bounded by SetStagingBufferSize (32 MiB), IsComplete
  latency = one batch of 48 requests per 0.035 s. Not measured on the real RPFs: the title has not reached
  EnqueueRequest (next section). Peak RSS of the title run: not measured.
- EnqueueSignal (fence), EnqueueSetEvent's ordering guarantee under concurrent Submit, CancelRequestsWithTag
  after Submit, BCPACK, GDeflate, swizzle, physical-page destinations: not implemented, each fails with the
  code above.
- SetStagingBufferSize rejects a change while any file is open (dstorageerr.h: "only be changed when no queue
  is created and no file is open"). If the title ever re-calls it after opening files, that call will return
  E_DSTORAGE_STAGING_BUFFER_LOCKED; it has not done so in any run so far.
- DSTORAGE_ERROR_RECORD and the request layout are asserted against the sizes the open-source projects compiled
  (TuxBox abi.rs:117-131: Request 72 bytes, tag @56, ErrorRecord 0x290) and against the title's own stores at
  0x1428C99F3..0x1428C9A04 (Destination @+0x8, DestinationSize @+0x18, SourceSize @+0x30, IntermediateSize @+0x34
  stored as 0).
