# kit/dstorage stage 2 design (proposal, 2026-11-30)

Status: APPROVED by the director with mandatory changes, then IMPLEMENTED as stage 2
(2026-11-30). This document keeps the proposal text for history; where it and the code disagree, README.md
is the contract. Differences, all decided by the director during implementation:
  - Staging: one buffer owned by the factory, allocated in SetStagingBufferSize, shared by all queues through an
    SRWLOCK (serialised, never fails while it fits); no per-request heap allocation (replaces "the queue's staging
    buffer" and the per-queue HeapAlloc of the compressed source).
  - Files open with FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED; sector-aligned requests read straight to the
    destination, everything else through the staging buffer + memcpy (replaces "flags are an open question C").
  - Queue capacity 1..0x2000 (DSTORAGE_MIN_QUEUE_CAPACITY not enforced; the title's own desc stores arg + 0x3F).
  - Round 1 of review: file-tail reads distinguish the sector span from the bytes needed; Close sets
    every pending status entry to E_DSTORAGE_QUEUE_CLOSED and leaves the reference to the worker; EnqueueStatus no
    longer resets the failure sequence; one z_stream and one overlapped I/O event per worker thread; the drive map
    uses the executable directory only when the env var is empty (decision A as written); IsComplete outside the
    array is TRUE; EmptySlotCount does not underflow.
  - Round 2 of review: the status window is the worker's first failure since the previous status entry was taken,
    with no sequence number captured at enqueue (a failure recorded before EnqueueStatus used to be reported as
    S_OK); a queue that never ran a worker drains and releases its pending status references itself.
  - Round 3 of review: that drain releases only entries of type status; the round-2 version had parked the status
    pointer in the entry's event field and so released the title's event handles (EnqueueSetEvent entries) too.
  - EnqueueStatus initial slot state S_OK (open question A, answered by xcl's observed semantics and the title's
    poll loop); who calls Submit (open question B) is still unmeasured because the title never reached the queue.
  - zlib is real (vendored 1.3.1), not E_NOTIMPL: E_DSTORAGE_ZLIB_* codes come from a decoder that ran.
  - EnqueueSignal: E_DSTORAGE_INVALID_FENCE path per the issue (not E_NOTIMPL), still nothing enqueued.
  - Factory: one object per process holding one reference of its own.
  - IDStorageFileX vtable ends at GetHandle (slots 5..7 not provided; nothing calls them).
External projects are cited as facts observed in them (D8: reference only); no code is taken from them.

## What the title needs next, in boot order (measured)

1. OpenFile(L"G:\appdata0.rpf", IID_IDStorageFileX) at 0x1428C8C1E -> an IDStorageFileX object.
   Today: E_NOTIMPL -> the call site returns NULL -> the title's crash path (int3 0x142237178).
2. CreateStatusArray(capacity 1, name, IID_IDStorageStatusArrayX) at 0x1428C9522; the array is kept at [rsi+0x70].
3. CreateQueue1(desc, IID_IDStorageQueueX1) at 0x1428C95C7; a negative HRESULT is an int3 at 0x1428C95CE.
   desc built at 0x1428C95A6..0x1428C95BC (32 bytes): capacity u16 at +8, priority u8 at +0xA, name at +0x10,
   options u64 at +0x18 = 1. Per dstorage_xs.h:98 options bit 0 is AutoSubmitDisabled: the queue runs nothing
   until Submit() is called. (system/storage_dstorage_types.h names that bit DisableAutomaticRequests;
   same bit; that is the system module's file, not changed here.)
4. EnqueueRequest(queue at [rsi+0x18], request on the stack) at 0x1428C9A0B; Close on the same queue at
   0x1428C9637 (in the streamer's release function).
5. OpenFile in a loop at 0x1428C9D54 over a list; the RPF archives are the game's data (levels.rpf 76 GB, ...).
On that queue no call through Submit (0x30), EnqueueStatus (0x20), EnqueueSignal (0x28) or EnqueueSetEvent (0x60)
exists inside the title's DirectStorage cluster 0x1428C8800..0x1428CB2B0. R2 reports the same for EnqueueSignal
from VIctory's mapping (and Submit at 0x30 from elsewhere).

## Principles (plan D1, D8, R-quiet)

- The title binary is never patched; only this DLL changes.
- S_OK only for work that really happened. A request completes only after its bytes are in the destination.
- Something this DLL cannot do yet reports E_NOTIMPL; it never reports a DStorage error that describes a
  different cause, and never success.
- No comments in code; build through heavy; verification = raw output in the issue comment.

## Error-code rules (from the GDK header dstorageerr.h messages)

| Situation | Code | Why |
|---|---|---|
| decoder for a valid, supported compression mode does not exist yet in this DLL | E_NOTIMPL in the status entry / error record | nothing was decompressed and the mode is not invalid |
| compression mode value is not a valid DSTORAGE_COMPRESSION_FORMAT | E_DSTORAGE_INVALID_BCPACK_MODE only for an invalid BCPack mode value; otherwise the Win32 error from the request validation that dstorage_xs.h names for it | header-defined meaning |
| a real zlib decoder ran and the header / data / parity is bad | E_DSTORAGE_ZLIB_BAD_HEADER / _BAD_DATA / _PARITY_FAIL | only after a decoder ran |
| a real BCPack decoder ran and failed | E_DSTORAGE_BCPACK_BAD_HEADER / _BAD_DATA, else E_DSTORAGE_DECOMPRESSION_ERROR | only after a decoder ran |
| fence signalling not possible yet | E_NOTIMPL | the fence is valid; E_DSTORAGE_INVALID_FENCE would blame it |
| staging buffer size changed while a queue exists or a file is open | E_DSTORAGE_STAGING_BUFFER_LOCKED | dstorageerr.h: "only be changed when no queue is created and no file is open" |

## Factory object: singleton

DStorageGetFactory returns one factory object per process from stage 2 on (created on first call, AddRef per
reference), not one per call. Reasons: the header calls it "the static DStorage factory object"
(dstorage_xs.h:777-780); the staging buffer, the open-queue and open-file counts that SetStagingBufferSize must
check, and GetStats are process-wide state. Stage 1's per-call object worked only because nothing is shared yet.

## Components

### 1. File object (IDStorageFileX, IID 43704f9f-27c6-4a9f-8815-d16527894df4)

    vtbl: QueryInterface 0, AddRef 1, Release 2, Close 3, GetHandle 4        (dstorage_xs.h 346-370)

OpenFile(path, riid, ppv):
- Path rule: the title passes Xbox drive paths ("G:\appdata0.rpf"). The launcher maps g: to the game folder and
  t: to a scratch folder in the Wine prefix (dosdevices), so on Wine the path is passed to CreateFileW unchanged.
  On native Windows the launcher (not this DLL) provides the same drive mapping; the DLL does no rewriting.
- CreateFileW with FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED | FILE_FLAG_SEQUENTIAL_SCAN is NOT assumed:
  which flags the title's reads need is an open question below. Until then: plain CreateFileW(READ, share all).
- Missing file -> HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) = 0x80070002 with *ppv NULL; other failures likewise.
- riid must be IID_IDStorageFileX or IUnknown; anything else E_NOINTERFACE.
- Close() closes the handle once (idempotent) and marks the object closed; GetHandle() returns the HANDLE, or
  NULL after Close.
- Slots 5..7 are not in the header's IDStorageFileX. R2 reports xcl observing a wider file vtable on another
  title (Close, GetHandle, two unknown, GetId). If the title calls past slot 4 here it is a new measurement;
  the vtable will be 8 slots with 5..7 = E_NOTIMPL and a debug line, so such a call is seen, not crashed.
- The factory keeps an open-file count for the LOCKED rule above.

### 2. Status array (IDStorageStatusArrayX, IID cd66d752-2786-44f7-9070-e2a6fdad3f1b)

    vtbl: QueryInterface 0, AddRef 1, Release 2, IsComplete(index) 3, GetHResult(index) 4   (dstorage_xs.h 889-921)

CreateStatusArray(capacity 1, name, riid, ppv): capacity entries, each with state (pending | complete | error)
and an HRESULT. The header defines no GetCount and no error return on the two methods, so an index >= capacity
must not read past the array (returns false / E_DSTORAGE_INDEX_BOUND).
Entry state per dstorage_xs.h:897-913: GetHResult is E_PENDING until every request before the entry completed,
then S_OK or the first failure; IsComplete(index) is defined as GetHResult(index) != E_PENDING. So an entry that
was never enqueued is pending and IsComplete is false. The title creates the array with capacity 1 and no
EnqueueStatus call was found in its DirectStorage cluster; R2 reports the title polls IsComplete(0) in a Sleep(1)
loop. If nothing ever completes entry 0, the title hangs instead of crashing.
OPEN QUESTION A (blocking for implementation): which code path is supposed to complete entry 0 for the title's
first request. Decide from the title's poll site and from the first boot run that reaches EnqueueRequest, before
implementing the status array; host tests carry a time-out so a hang shows as a failure.

### 3. Queue (IDStorageQueueX1: X slots 0..9, X1 adds EnqueueSetEvent at 10)

    X:  QI 0, AddRef 1, Release 2, EnqueueRequest 3, EnqueueStatus 4, EnqueueSignal 5, Submit 6,
        CancelRequestsWithTag 7, Close 8, GetErrorEvent 9, RetrieveErrorRecord 10, Query 11
    X1: EnqueueSetEvent 0x60
(dstorage_xs.h 927-1025.) The title's two observed calls on the queue match this order: EnqueueRequest at 0x18
and Close at 0x40. There is no evidence of a different order.

CreateQueue1(desc, riid, ppv):
- Validate: capacity 1..DSTORAGE_MAX_QUEUE_CAPACITY (0x2000) -> else E_DSTORAGE_INVALID_QUEUE_CAPACITY;
  priority in range -> else E_DSTORAGE_INVALID_QUEUE_PRIORITY; SourceType File or Memory -> else
  E_DSTORAGE_INVALID_SOURCE_TYPE; memory queue with a priority other than REALTIME ->
  E_DSTORAGE_INVALID_MEMORY_QUEUE_PRIORITY.
- riid must be IDStorageQueueX, X1 or X2 (one object answers all three).
- The queue owns: a ring of capacity request slots, one worker thread started on the first Submit, a list of
  pending notifications (status array + index, fence + value, event handle), an error event (manual reset) and
  an error record queue. With DisableAutomaticRequests set the worker runs only after Submit().

EnqueueRequest(request) (void per header; failures go to the queue's error path):
- File source: request->Source.File.File must be an IDStorageFileX of this factory (else
  E_DSTORAGE_INVALID_FILE_HANDLE); Offset + Length <= file size (else E_DSTORAGE_END_OF_FILE);
  Destination accessible and large enough for the mode (E_DSTORAGE_ACCESS_VIOLATION / E_DSTORAGE_INVALID_DESTINATION_SIZE).
- Decompression: none -> straight read. Every other mode at first -> E_NOTIMPL (table above). Decoders are
  added one mode at a time, each proven bit-exact on real data before it is switched on.

Worker (one thread per queue):
- ReadFile(handle, dest, len, NULL, &ov) with the request offset, GetOverlappedResult. On Wine this is pread
  underneath; no POSIX code in the DLL, so the same DLL runs on native Windows.
- If unbuffered reads are required later (open question C), requests whose destination / offset / length are
  not sector aligned go through the queue's staging buffer, then memcpy to Destination; a request that does not
  fit -> E_DSTORAGE_STAGING_BUFFER_TOO_SMALL.
- Completion: the real HRESULT into the status entry, SetEvent for EnqueueSetEvent, the fence only once the graphics shim
  offers it (until then E_NOTIMPL per the table above). Exactly once per enqueued notification.

CancelRequestsWithTag(mask, value) removes not-yet-started requests whose tag matches. Query fills
DSTORAGE_QUEUE_INFO from real counters. GetErrorEvent / RetrieveErrorRecord report real failures only.

### 4. Requests that target physical pages (R2 finding, to be measured here)

dstorage_xs.h request flag bit 21 (DestinationIsPhysicalPages, "numbers start at 0x10_0000" in R2's reading of
xcl) means Destination is an XMem physical page list, not a virtual address. XCRDAPI then needs a way to turn
page numbers from xmem.dll into addresses, which is a new xmem<->storage interface. R2 also reports the page list
being written after enqueue. Plan: count such requests in the first boot run that reaches EnqueueRequest, before
any bridge to xmem.dll is designed; if there are any, the director decides the interface.

### 5. Decompression order (each its own change, each proven before the next)

none -> zlib -> BCPack -> GDeflate. For zlib the candidates to measure against each other on a real XBCH chunk
(6,722 bytes for the record-0 chunk) are miniz (MIT) and zlib (zlib licence): MB/s and bit-exact output. Nothing is embedded
until those numbers are measured here (D8).

## Host tests (test/), before any boot run

- OpenFile on a real temp file: handle valid, size read back, Close twice safe, bad path -> 0x80070002, *ppv NULL.
- Queue file read without decompression: a 1 MiB pattern file, request at an unaligned offset, destination
  compared byte-for-byte; the status entry completes only after the bytes are there. Every wait has a time-out.
- Unsupported compression -> E_NOTIMPL, destination untouched, status entry error.
- SetStagingBufferSize after CreateQueue1 / OpenFile -> E_DSTORAGE_STAGING_BUFFER_LOCKED.
- SetEvent notification fires exactly once.

## Boot milestones

B1: OpenFile real -> int3 0x142237178 is gone; next stop recorded (with the launcher's crash-report print).
B2: CreateStatusArray + CreateQueue1 real, no requests -> next stop recorded; count bit-21 requests.
B3: first EnqueueRequest (file, no decompression) completes with correct bytes.

## Open questions for the director

A. Initial state of a status entry that is never enqueued (hang risk) - from the title's poll site.
B. Who calls Submit on the queue (not in the DirectStorage cluster; AutoSubmitDisabled is 1, so without a
   Submit nothing would ever run) - find the site before implementing the worker.
C. Which CreateFileW flags the title's reads need (unbuffered / overlapped) - from the first real request.
D. The xmem<->storage page interface, only if bit-21 requests occur at boot.
