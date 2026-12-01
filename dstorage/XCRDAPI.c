#include "storage_dstorage_types.h"
#include "storage_dstorage_errors.h"
#include "zlib/zlib.h"

typedef struct DStorageFactory DStorageFactory;
typedef struct DStorageFile DStorageFile;
typedef struct DStorageStatusArray DStorageStatusArray;
typedef struct DStorageQueue DStorageQueue;
typedef struct QueueCommand QueueCommand;

struct DStorageFactory {
    const void* vtbl;
    volatile LONG refs;
    UINT32 stagingBufferSize;
    volatile LONG openFiles;
    volatile LONG maxOpenFiles;
    volatile LONG cumulativeOpenFiles;
    volatile LONG openQueues;
    volatile LONG maxOpenQueues;
    volatile LONG cumulativeQueues;
    volatile LONG requestTotal;
    volatile LONG requestBit21;
    volatile LONG requestBit22;
    volatile LONG requestZlib;
    volatile LONG requestBcpack;
    volatile LONG requestSwizzle;
    volatile LONG requestFailed;
    SRWLOCK stagingLock;
    BYTE* stagingBase;
    BYTE* staging;
    SIZE_T stagingCapacity;
    volatile LONG stagingWaits;
    volatile LONG stagingUnalignedReads;
    volatile LONG stagingDirectReads;
};

struct DStorageFile {
    const void* vtbl;
    volatile LONG refs;
    DStorageFactory* factory;
    HANDLE handle;
    WCHAR path[MAX_PATH];
};

struct DStorageStatusArray {
    const void* vtbl;
    volatile LONG refs;
    UINT32 capacity;
    volatile HRESULT* hresults;
};

struct QueueCommand {
    INT32 type;
    BOOL cancelled;
    DSTORAGE_REQUEST request;
    DStorageStatusArray* statusArray;
    UINT32 statusIndex;
    HANDLE event;
};

struct DStorageQueue {
    const void* vtbl;
    volatile LONG refs;
    DStorageFactory* factory;
    DSTORAGE_QUEUE_DESC1 desc;
    CRITICAL_SECTION lock;
    CONDITION_VARIABLE wake;
    CONDITION_VARIABLE slotFree;
    volatile LONG enqueueWaits;
    QueueCommand* commands;
    UINT16 capacity;
    UINT16 head;
    UINT16 count;
    volatile LONG closed;
    HANDLE thread;
    HANDLE ioEvent;
    z_stream* inflateStream;
    volatile LONG workerStarted;
    HANDLE errorEvent;
    BOOL failurePending;
    HRESULT firstFailureSincePrev;
    UINT32 failureCount;
    DSTORAGE_ERROR_RECORD errorRecord;
};

typedef struct DStorageFactoryVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageFactory* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageFactory* self);
    ULONG (WINAPI* Release)(DStorageFactory* self);
    HRESULT (WINAPI* CreateQueue)(DStorageFactory* self, const DSTORAGE_QUEUE_DESC* desc, REFIID riid, void** ppv);
    HRESULT (WINAPI* OpenFile)(DStorageFactory* self, const WCHAR* path, REFIID riid, void** ppv);
    HRESULT (WINAPI* CreateStatusArray)(DStorageFactory* self, UINT32 capacity, const CHAR* name, REFIID riid, void** ppv);
    HRESULT (WINAPI* SetCpuAffinity)(DStorageFactory* self, UINT64 affinity);
    void (WINAPI* SetDebugFlags)(DStorageFactory* self, UINT32 flags);
    HRESULT (WINAPI* SetStagingBufferSize)(DStorageFactory* self, UINT32 size);
    void (WINAPI* GetStats)(DStorageFactory* self, DSTORAGE_STATS* stats);
    HRESULT (WINAPI* CreateQueue1)(DStorageFactory* self, const DSTORAGE_QUEUE_DESC1* desc, REFIID riid, void** ppv);
} DStorageFactoryVtbl;

typedef struct DStorageFileVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageFile* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageFile* self);
    ULONG (WINAPI* Release)(DStorageFile* self);
    void (WINAPI* Close)(DStorageFile* self);
    HANDLE (WINAPI* GetHandle)(DStorageFile* self);
} DStorageFileVtbl;

typedef struct DStorageStatusArrayVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageStatusArray* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageStatusArray* self);
    ULONG (WINAPI* Release)(DStorageStatusArray* self);
    BOOL (WINAPI* IsComplete)(DStorageStatusArray* self, UINT32 index);
    HRESULT (WINAPI* GetHResult)(DStorageStatusArray* self, UINT32 index);
} DStorageStatusArrayVtbl;

typedef struct DStorageQueueVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageQueue* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageQueue* self);
    ULONG (WINAPI* Release)(DStorageQueue* self);
    void (WINAPI* EnqueueRequest)(DStorageQueue* self, const DSTORAGE_REQUEST* request);
    void (WINAPI* EnqueueStatus)(DStorageQueue* self, DStorageStatusArray* statusArray, UINT32 index);
    void (WINAPI* EnqueueSignal)(DStorageQueue* self, void* fence, UINT64 value);
    void (WINAPI* Submit)(DStorageQueue* self);
    void (WINAPI* CancelRequestsWithTag)(DStorageQueue* self, UINT64 mask, UINT64 value);
    void (WINAPI* Close)(DStorageQueue* self);
    HANDLE (WINAPI* GetErrorEvent)(DStorageQueue* self);
    void (WINAPI* RetrieveErrorRecord)(DStorageQueue* self, DSTORAGE_ERROR_RECORD* record);
    void (WINAPI* Query)(DStorageQueue* self, DSTORAGE_QUEUE_INFO* info);
    void (WINAPI* EnqueueSetEvent)(DStorageQueue* self, HANDLE handle);
    void (WINAPI* Query1)(DStorageQueue* self, DSTORAGE_QUEUE_INFO1* info);
} DStorageQueueVtbl;

static const DStorageFileVtbl gFileVtbl;
static const DStorageStatusArrayVtbl gStatusArrayVtbl;
static const DStorageQueueVtbl gQueueVtbl;
static const DStorageFactoryVtbl gFactoryVtbl;

static const IID gIidIUnknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID gIidFactoryX = {0xfb3b54ac, 0xbf82, 0x463a, {0xb7, 0x77, 0x73, 0x19, 0x58, 0x37, 0x86, 0x4d}};
static const IID gIidFactoryX1 = {0xc74c2a5b, 0x1e43, 0x46a5, {0xa2, 0x24, 0x91, 0x16, 0x35, 0x8e, 0x11, 0x18}};
static const IID gIidFactoryX2 = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
static const IID gIidFileX = {0x43704f9f, 0x27c6, 0x4a9f, {0x88, 0x15, 0xd1, 0x65, 0x27, 0x89, 0x4d, 0xf4}};
static const IID gIidStatusArrayX = {0xcd66d752, 0x2786, 0x44f7, {0x90, 0x70, 0xe2, 0xa6, 0xfd, 0xad, 0x3f, 0x1b}};
static const IID gIidQueueX = {0xa3f6649a, 0x8c2c, 0x4b3a, {0x8b, 0x6e, 0x10, 0x18, 0x6a, 0x04, 0xb9, 0xbc}};
static const IID gIidQueueX1 = {0x3c02cb0c, 0xc050, 0x4195, {0x99, 0xa1, 0xa1, 0xce, 0x94, 0xba, 0x33, 0xc5}};
static const IID gIidQueueX2 = {0x3af5c948, 0x6297, 0x426c, {0xbf, 0xfc, 0x8f, 0x18, 0x95, 0x9f, 0xb8, 0x7b}};

static void DebugLine(const char* text)
{
    char line[2048];
    int n = wsprintfA(line, "scarlett-kit: %s\n", text);
    (void)n;
    OutputDebugStringA(line);
}

static void DebugLineHex(const char* text, HRESULT hr)
{
    char line[256];
    int n = wsprintfA(line, "scarlett-kit: %s hr=0x%08lX\n", text, (unsigned long)hr);
    (void)n;
    OutputDebugStringA(line);
}

static void UnsignedToDecimal(char* dst, DWORD capacity, ULONGLONG value)
{
    char digits[24];
    DWORD n = 0, i;
    do {
        digits[n++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value && n < sizeof(digits));
    if (n >= capacity) n = capacity - 1;
    for (i = 0; i < n; i++) dst[i] = digits[n - 1 - i];
    dst[n] = 0;
}

static void DebugLineNum(const char* text, ULONGLONG value)
{
    char line[2048];
    char number[24];
    int i, n = 0;
    UnsignedToDecimal(number, sizeof(number), value);
    {
        const char* prefix = "scarlett-kit: ";
        while (*prefix && n < 64) line[n++] = *prefix++;
    }
    while (*text && n < 1500) line[n++] = *text++;
    line[n++] = ' ';
    for (i = 0; number[i] && n < 2000; i++) line[n++] = number[i];
    line[n++] = '\n';
    line[n] = 0;
    OutputDebugStringA(line);
}

static void DebugPathLine(const char* text, const WCHAR* path, HRESULT hr)
{
    char line[1600];
    int i, n;
    if (FAILED(hr)) n = wsprintfA(line, "scarlett-kit: %s hr=0x%08lX path=\"", text, (unsigned long)hr);
    else n = wsprintfA(line, "scarlett-kit: %s path=\"", text);
    for (i = 0; path && path[i] && n < 1400; i++) {
        WCHAR c = path[i];
        line[n++] = (c >= 0x20 && c < 0x7f) ? (char)c : '?';
    }
    line[n++] = '"';
    line[n++] = '\n';
    line[n] = 0;
    OutputDebugStringA(line);
}

static void CopyAnsi(CHAR* dst, UINT32 capacity, const CHAR* src)
{
    UINT32 i;
    for (i = 0; src && src[i] && i + 1 < capacity; i++) dst[i] = src[i];
    dst[i] = 0;
}

static void CopyWide(WCHAR* dst, UINT32 capacity, const WCHAR* src)
{
    UINT32 i;
    for (i = 0; src && src[i] && i + 1 < capacity; i++) dst[i] = src[i];
    dst[i] = 0;
}

static LONG AtomicRead(volatile LONG* value)
{
    return InterlockedCompareExchange(value, 0, 0);
}

static void AtomicMax(volatile LONG* target, LONG value)
{
    LONG best = AtomicRead(target);
    while (value > best) {
        LONG seen = InterlockedCompareExchange(target, value, best);
        if (seen == best) return;
        best = seen;
    }
}

static DStorageFactory* gFactory;
static INIT_ONCE gFactoryOnce = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK FactoryInit(PINIT_ONCE once, PVOID param, PVOID* context)
{
    (void)once; (void)param; (void)context;
    gFactory = (DStorageFactory*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageFactory));
    if (gFactory) {
        gFactory->vtbl = &gFactoryVtbl;
        gFactory->refs = 1;
        InitializeSRWLock(&gFactory->stagingLock);
    }
    return TRUE;
}

static void WINAPI QueueClose(DStorageQueue* self);

static HRESULT WINAPI FileQueryInterface(DStorageFile* self, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidFileX)) return E_NOINTERFACE;
    *ppv = self;
    InterlockedIncrement(&self->refs);
    return S_OK;
}

static ULONG WINAPI FileAddRef(DStorageFile* self)
{
    return (ULONG)InterlockedIncrement(&self->refs);
}

static ULONG WINAPI FileRelease(DStorageFile* self)
{
    ULONG refs = (ULONG)InterlockedDecrement(&self->refs);
    if (refs == 0) {
        if (self->handle) CloseHandle(self->handle);
        InterlockedDecrement(&self->factory->openFiles);
        HeapFree(GetProcessHeap(), 0, self);
    }
    return refs;
}

static void WINAPI FileClose(DStorageFile* self)
{
    HANDLE handle = self->handle;
    if (handle && InterlockedCompareExchangePointer((void* volatile*)&self->handle, NULL, handle) == handle)
        CloseHandle(handle);
}

static HANDLE WINAPI FileGetHandle(DStorageFile* self)
{
    return self->handle;
}

static const DStorageFileVtbl gFileVtbl = {
    FileQueryInterface, FileAddRef, FileRelease, FileClose, FileGetHandle
};

static HRESULT WINAPI StatusQueryInterface(DStorageStatusArray* self, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidStatusArrayX)) return E_NOINTERFACE;
    *ppv = self;
    InterlockedIncrement(&self->refs);
    return S_OK;
}

static ULONG WINAPI StatusAddRef(DStorageStatusArray* self)
{
    return (ULONG)InterlockedIncrement(&self->refs);
}

static ULONG WINAPI StatusRelease(DStorageStatusArray* self)
{
    ULONG refs = (ULONG)InterlockedDecrement(&self->refs);
    if (refs == 0) {
        if (self->hresults) HeapFree(GetProcessHeap(), 0, (void*)self->hresults);
        HeapFree(GetProcessHeap(), 0, self);
    }
    return refs;
}

static BOOL WINAPI StatusIsComplete(DStorageStatusArray* self, UINT32 index)
{
    if (index >= self->capacity) return TRUE;
    return (HRESULT)InterlockedCompareExchange((volatile LONG*)&self->hresults[index], 0, 0) != E_PENDING;
}

static HRESULT WINAPI StatusGetHResult(DStorageStatusArray* self, UINT32 index)
{
    if (index >= self->capacity) return E_DSTORAGE_INDEX_BOUND;
    return (HRESULT)InterlockedCompareExchange((volatile LONG*)&self->hresults[index], 0, 0);
}

static const DStorageStatusArrayVtbl gStatusArrayVtbl = {
    StatusQueryInterface, StatusAddRef, StatusRelease, StatusIsComplete, StatusGetHResult
};

static BOOL StatusIsOurs(DStorageStatusArray* sa)
{
    return sa && sa->vtbl == &gStatusArrayVtbl;
}

static void StatusSet(DStorageStatusArray* sa, UINT32 index, HRESULT hr)
{
    if (StatusIsOurs(sa) && index < sa->capacity)
        InterlockedExchange((volatile LONG*)&sa->hresults[index], hr);
}

static BOOL PointerReadable(const void* ptr, SIZE_T bytes)
{
    MEMORY_BASIC_INFORMATION mbi;
    if (!ptr) return FALSE;
    if (!VirtualQuery(ptr, &mbi, sizeof(mbi))) return FALSE;
    if (mbi.State != MEM_COMMIT) return FALSE;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return FALSE;
    return (SIZE_T)((const BYTE*)ptr - (const BYTE*)mbi.BaseAddress) + bytes <= mbi.RegionSize;
}

static DStorageFile* FileFromRequest(void* ptr)
{
    DStorageFile* file = (DStorageFile*)ptr;
    if (!PointerReadable(ptr, sizeof(DStorageFile))) return NULL;
    if (file->vtbl != &gFileVtbl) return NULL;
    return file;
}

enum { SECTOR = 512, STAGING_ALIGN = 4096 };

static HRESULT FileReadAt(DStorageFile* f, HANDLE event, ULONGLONG offset, void* dest, DWORD bytes, DWORD* gotOut)
{
    OVERLAPPED ov;
    DWORD got = 0;
    if (!f->handle) return E_DSTORAGE_FILE_NOT_OPEN;
    ZeroMemory(&ov, sizeof(ov));
    ov.Offset = (DWORD)(offset & 0xFFFFFFFFULL);
    ov.OffsetHigh = (DWORD)(offset >> 32);
    ov.hEvent = event;
    if (event) ResetEvent(event);
    if (!ReadFile(f->handle, dest, bytes, &got, &ov)) {
        if (GetLastError() != ERROR_IO_PENDING) {
            if (GetLastError() == ERROR_HANDLE_EOF) { if (gotOut) *gotOut = 0; return S_OK; }
            return HRESULT_FROM_WIN32(GetLastError());
        }
        if (!GetOverlappedResult(f->handle, &ov, &got, TRUE)) {
            if (GetLastError() == ERROR_HANDLE_EOF) { got = 0; } else return HRESULT_FROM_WIN32(GetLastError());
        }
    }
    if (gotOut) *gotOut = got;
    return S_OK;
}

static HRESULT ReadChunks(DStorageFile* f, HANDLE event, ULONGLONG offset, BYTE* dest, DWORD span, DWORD needed)
{
    DWORD done = 0;
    while (done < span) {
        DWORD chunk = span - done;
        DWORD got = 0;
        HRESULT hr;
        if (chunk > 0x400000) chunk = 0x400000;
        hr = FileReadAt(f, event, offset + done, dest + done, chunk, &got);
        if (FAILED(hr)) return hr;
        if (got == 0) break;
        done += got;
    }
    if (done < needed) return E_DSTORAGE_END_OF_FILE;
    return S_OK;
}

static BOOL SectorAligned(ULONGLONG offset, DWORD bytes, const void* buffer)
{
    return (offset % SECTOR) == 0 && (bytes % SECTOR) == 0 && (((ULONG_PTR)buffer) % SECTOR) == 0;
}

static ULONGLONG AlignDown(ULONGLONG value, DWORD unit)
{
    return value - (value % unit);
}

static ULONGLONG AlignUp(ULONGLONG value, DWORD unit)
{
    return value + ((unit - (value % unit)) % unit);
}

static HRESULT FactoryRead(DStorageFactory* f, HANDLE event, DStorageFile* file, ULONGLONG offset, void* dest, DWORD bytes)
{
    ULONGLONG begin;
    DWORD span;
    HRESULT hr;

    if (bytes == 0) return S_OK;
    if (SectorAligned(offset, bytes, dest)) {
        InterlockedIncrement(&f->stagingDirectReads);
        return ReadChunks(file, event, offset, (BYTE*)dest, bytes, bytes);
    }
    begin = AlignDown(offset, SECTOR);
    span = (DWORD)(AlignUp(offset + bytes, SECTOR) - begin);
    if ((SIZE_T)span > f->stagingCapacity) return E_DSTORAGE_STAGING_BUFFER_TOO_SMALL;
    AcquireSRWLockExclusive(&f->stagingLock);
    InterlockedIncrement(&f->stagingUnalignedReads);
    hr = ReadChunks(file, event, begin, f->staging, span, (DWORD)(offset + bytes - begin));
    if (SUCCEEDED(hr)) CopyMemory(dest, f->staging + (offset - begin), bytes);
    ReleaseSRWLockExclusive(&f->stagingLock);
    return hr;
}

static HRESULT FactoryReadCompressed(DStorageFactory* f, HANDLE event, DStorageFile* file, ULONGLONG offset, DWORD bytes, const BYTE** source)
{
    ULONGLONG begin;
    DWORD span;
    HRESULT hr;

    if ((SIZE_T)bytes > f->stagingCapacity) return E_DSTORAGE_STAGING_BUFFER_TOO_SMALL;
    begin = AlignDown(offset, SECTOR);
    span = (DWORD)(AlignUp(offset + bytes, SECTOR) - begin);
    if ((SIZE_T)span > f->stagingCapacity) return E_DSTORAGE_STAGING_BUFFER_TOO_SMALL;
    AcquireSRWLockExclusive(&f->stagingLock);
    hr = ReadChunks(file, event, begin, f->staging, span, (DWORD)(offset + bytes - begin));
    if (SUCCEEDED(hr)) *source = f->staging + (offset - begin);
    if (FAILED(hr)) ReleaseSRWLockExclusive(&f->stagingLock);
    return hr;
}

static void QueueRecordFailure(DStorageQueue* q, HRESULT hr, const QueueCommand* cmd)
{
    EnterCriticalSection(&q->lock);
    if (q->failureCount == 0) {
        DSTORAGE_ERROR_RECORD_FIRST_FAILURE* ff = &q->errorRecord.FirstFailure;
        ZeroMemory(ff, sizeof(*ff));
        ff->HResult = hr;
        ff->CommandType = cmd ? cmd->type : DSTORAGE_COMMAND_TYPE_NONE;
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_REQUEST) {
            DStorageFile* f = FileFromRequest(cmd->request.File);
            ff->Request.Options = cmd->request.Options;
            ff->Request.Destination = cmd->request.Destination;
            ff->Request.DestinationSize = cmd->request.DestinationSize;
            ff->Request.FileOffset = cmd->request.FileOffset;
            ff->Request.Source = cmd->request.Source;
            ff->Request.SourceSize = cmd->request.SourceSize;
            ff->Request.CancellationTag = cmd->request.CancellationTag;
            CopyAnsi(ff->Request.Name, DSTORAGE_REQUEST_MAX_NAME, cmd->request.Name);
            if (f) CopyWide(ff->Request.Filename, MAX_PATH, f->path);
        }
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_STATUS) {
            ff->Status.StatusArray = cmd->statusArray;
            ff->Status.Index = cmd->statusIndex;
        }
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_EVENT) ff->Event.Handle = cmd->event;
    }
    q->failureCount++;
    q->errorRecord.FailureCount = q->failureCount;
    if (!q->failurePending) {
        q->failurePending = TRUE;
        q->firstFailureSincePrev = hr;
    }
    SetEvent(q->errorEvent);
    LeaveCriticalSection(&q->lock);
}

static HRESULT QueueTakeStatusError(DStorageQueue* q)
{
    HRESULT status;
    EnterCriticalSection(&q->lock);
    status = q->failurePending ? q->firstFailureSincePrev : S_OK;
    q->failurePending = FALSE;
    q->firstFailureSincePrev = S_OK;
    LeaveCriticalSection(&q->lock);
    return status;
}

static void* ZlibAlloc(void* opaque, UINT items, UINT size)
{
    (void)opaque;
    return HeapAlloc(GetProcessHeap(), 0, (SIZE_T)items * (SIZE_T)size);
}

static void ZlibFree(void* opaque, void* address)
{
    (void)opaque;
    if (address) HeapFree(GetProcessHeap(), 0, address);
}

static HRESULT QueueInflate(z_stream* stream, const BYTE* source, DWORD sourceBytes, void* dest, DWORD destBytes)
{
    int rc;
    if (sourceBytes < 2) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if ((source[0] & 0x0F) != 8 || (((UINT32)source[0] << 8) | source[1]) % 31 != 0) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if (source[1] & 0x20) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if (inflateReset(stream) != Z_OK) return E_DSTORAGE_DECOMPRESSION_ERROR;
    stream->next_in = (Bytef*)source;
    stream->avail_in = (uInt)sourceBytes;
    stream->next_out = (Bytef*)dest;
    stream->avail_out = (uInt)destBytes;
    rc = inflate(stream, Z_FINISH);
    if (rc != Z_STREAM_END) {
        const char* msg = stream->msg;
        if (rc == Z_DATA_ERROR && msg && (lstrcmpA(msg, "incorrect data check") == 0 || lstrcmpA(msg, "incorrect length check") == 0))
            return E_DSTORAGE_ZLIB_PARITY_FAIL;
        if (rc == Z_DATA_ERROR || rc == Z_BUF_ERROR || rc == Z_NEED_DICT) return E_DSTORAGE_ZLIB_BAD_DATA;
        return E_DSTORAGE_DECOMPRESSION_ERROR;
    }
    if (stream->total_out != destBytes || stream->total_in != sourceBytes) return E_DSTORAGE_ZLIB_PARITY_FAIL;
    return S_OK;
}

static HRESULT QueueProcessRequest(DStorageQueue* q, const DSTORAGE_REQUEST* request)
{
    DStorageFactory* f = q->factory;
    HANDLE event = q->ioEvent;
    HRESULT hr;
    DStorageFile* file;
    LARGE_INTEGER fileSize;
    const BYTE* source;

    if (request->Options.Reserved) return E_DSTORAGE_RESERVED_FIELDS;
    if (request->Options.DestinationIsPhysicalPages) {
        DebugLine("IDStorageQueueX: request has DestinationIsPhysicalPages (bit 21); no physical-page bridge exists, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SourceIsPhysicalPages) {
        DebugLine("IDStorageQueueX: request has SourceIsPhysicalPages; no physical-page bridge exists, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SwizzleMode != DSTORAGE_SWIZZLE_MODE_NONE) {
        if (request->Options.SwizzleMode >= DSTORAGE_SWIZZLE_MODE_MAX) return E_DSTORAGE_INVALID_SWIZZLE_MODE;
        DebugLine("IDStorageQueueX: swizzle request; swizzle is not implemented on PC, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.BcpackMode != DSTORAGE_BCPACK_MODE_NONE) {
        if (request->Options.BcpackMode > DSTORAGE_BCPACK_MODE_BC7) return E_DSTORAGE_INVALID_BCPACK_MODE;
        DebugLine("IDStorageQueueX: BCPack request; the BCPack decoder is not implemented on PC, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SourceType != DSTORAGE_REQUEST_SOURCE_FILE && request->Options.SourceType != DSTORAGE_REQUEST_SOURCE_MEMORY)
        return E_DSTORAGE_INVALID_SOURCE_TYPE;
    if (request->DestinationSize > DSTORAGE_MAX_DESTINATION_SIZE) return E_DSTORAGE_REQUEST_TOO_LARGE;
    if (!request->Destination && request->DestinationSize) return E_DSTORAGE_ACCESS_VIOLATION;
    if (request->DestinationSize && !PointerReadable(request->Destination, 1)) return E_DSTORAGE_ACCESS_VIOLATION;
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY && request->SourceSize && !PointerReadable(request->Source, 1)) return E_DSTORAGE_ACCESS_VIOLATION;

    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE) {
        file = FileFromRequest(request->File);
        if (!file) return E_DSTORAGE_INVALID_FILE_HANDLE;
        if (!file->handle) return E_DSTORAGE_FILE_NOT_OPEN;
        if (!GetFileSizeEx(file->handle, &fileSize)) return HRESULT_FROM_WIN32(GetLastError());
        if (request->FileOffset > (ULONGLONG)fileSize.QuadPart) return E_DSTORAGE_END_OF_FILE;
        if ((ULONGLONG)request->SourceSize > (ULONGLONG)fileSize.QuadPart - request->FileOffset) return E_DSTORAGE_END_OF_FILE;
    } else {
        file = NULL;
        if (!request->Source && request->SourceSize) return E_DSTORAGE_ACCESS_VIOLATION;
    }

    if (request->Options.ZlibDecompress) {
        if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE) {
            hr = FactoryReadCompressed(f, event, file, request->FileOffset, request->SourceSize, &source);
            if (FAILED(hr)) return hr;
            hr = QueueInflate(q->inflateStream, source, request->SourceSize, request->Destination, request->DestinationSize);
            ReleaseSRWLockExclusive(&f->stagingLock);
            return hr;
        }
        return QueueInflate(q->inflateStream, (const BYTE*)request->Source, request->SourceSize, request->Destination, request->DestinationSize);
    }

    if (request->DestinationSize != request->SourceSize) return E_DSTORAGE_INVALID_DESTINATION_SIZE;
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE)
        return FactoryRead(f, event, file, request->FileOffset, request->Destination, request->DestinationSize);
    CopyMemory(request->Destination, request->Source, request->DestinationSize);
    return S_OK;
}

static DWORD WINAPI QueueThread(LPVOID param)
{
    DStorageQueue* q = (DStorageQueue*)param;
    z_stream stream;
    ZeroMemory(&stream, sizeof(stream));
    stream.zalloc = ZlibAlloc;
    stream.zfree = ZlibFree;
    if (inflateInit(&stream) != Z_OK) {
        DebugLine("IDStorageQueueX: inflateInit failed; zlib requests on this queue will fail with E_DSTORAGE_DECOMPRESSION_ERROR");
        ZeroMemory(&stream, sizeof(stream));
    }
    q->inflateStream = &stream;
    for (;;) {
        QueueCommand cmd;
        HRESULT hr;
        EnterCriticalSection(&q->lock);
        while (q->count == 0 && !q->closed)
            SleepConditionVariableCS(&q->wake, &q->lock, INFINITE);
        if (q->count == 0) {
            LeaveCriticalSection(&q->lock);
            break;
        }
        cmd = q->commands[q->head];
        q->head = (UINT16)((q->head + 1) % q->capacity);
        q->count = (UINT16)(q->count - 1);
        WakeConditionVariable(&q->slotFree);
        LeaveCriticalSection(&q->lock);

        if (cmd.cancelled) {
            if (cmd.type == DSTORAGE_COMMAND_TYPE_STATUS && cmd.statusArray) StatusRelease(cmd.statusArray);
            continue;
        }
        if (cmd.type == DSTORAGE_COMMAND_TYPE_REQUEST) {
            hr = QueueProcessRequest(q, &cmd.request);
            if (FAILED(hr)) {
                DebugLineHex("IDStorageQueueX: request failed", hr);
                QueueRecordFailure(q, hr, &cmd);
                InterlockedIncrement(&q->factory->requestFailed);
            }
        } else if (cmd.type == DSTORAGE_COMMAND_TYPE_STATUS) {
            if (cmd.statusArray) {
                StatusSet(cmd.statusArray, cmd.statusIndex, QueueTakeStatusError(q));
                StatusRelease(cmd.statusArray);
            }
        } else if (cmd.type == DSTORAGE_COMMAND_TYPE_EVENT) {
            if (cmd.event) SetEvent(cmd.event);
        }
    }
    if (stream.state) inflateEnd(&stream);
    return 0;
}

static void QueueStartWorker(DStorageQueue* q)
{
    HANDLE thread;
    if (InterlockedCompareExchange(&q->workerStarted, 1, 0) != 0) return;
    if (!q->ioEvent) q->ioEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    thread = CreateThread(NULL, 0, QueueThread, q, 0, NULL);
    q->thread = thread;
    if (!thread) {
        q->workerStarted = 0;
        DebugLine("IDStorageQueueX: CreateThread failed; requests on this queue will never run");
    }
}

static BOOL QueueEnqueue(DStorageQueue* q, const QueueCommand* cmd)
{
    BOOL ok;
    EnterCriticalSection(&q->lock);
    while (!q->closed && q->count >= q->capacity) {
        InterlockedIncrement(&q->enqueueWaits);
        SleepConditionVariableCS(&q->slotFree, &q->lock, INFINITE);
    }
    ok = !q->closed;
    if (ok) {
        q->commands[(q->head + q->count) % q->capacity] = *cmd;
        q->count = (UINT16)(q->count + 1);
    }
    LeaveCriticalSection(&q->lock);
    return ok;
}

static void QueueReleaseRunner(DStorageQueue* q)
{
    QueueStartWorker(q);
    EnterCriticalSection(&q->lock);
    WakeConditionVariable(&q->wake);
    LeaveCriticalSection(&q->lock);
}

static void QueueCountRequest(DStorageFactory* f, const DSTORAGE_REQUEST* request)
{
    LONG total;
    if (request->Options.DestinationIsPhysicalPages) InterlockedIncrement(&f->requestBit21);
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY) InterlockedIncrement(&f->requestBit22);
    if (request->Options.ZlibDecompress) InterlockedIncrement(&f->requestZlib);
    if (request->Options.BcpackMode != DSTORAGE_BCPACK_MODE_NONE) InterlockedIncrement(&f->requestBcpack);
    if (request->Options.SwizzleMode != DSTORAGE_SWIZZLE_MODE_NONE) InterlockedIncrement(&f->requestSwizzle);
    total = InterlockedIncrement(&f->requestTotal);
    if (total <= 8 || total == 16 || total == 32 || total == 64 || total == 128 || total == 256 || total == 512 || total == 1024 || total == 2048 || total == 4096 || total == 8192 || total == 16384) {
        DebugLineNum("IDStorageQueueX: requests enqueued so far =", total);
        DebugLineNum("IDStorageQueueX:   with bit 21 DestinationIsPhysicalPages =", AtomicRead(&f->requestBit21));
        DebugLineNum("IDStorageQueueX:   with bit 22 memory source =", AtomicRead(&f->requestBit22));
        DebugLineNum("IDStorageQueueX:   with zlib =", AtomicRead(&f->requestZlib));
        DebugLineNum("IDStorageQueueX:   with BCPack =", AtomicRead(&f->requestBcpack));
        DebugLineNum("IDStorageQueueX:   with swizzle =", AtomicRead(&f->requestSwizzle));
        DebugLineNum("IDStorageQueueX:   failed so far =", AtomicRead(&f->requestFailed));
        DebugLineNum("IDStorageQueueX:   file reads straight to the destination (sector aligned) =", AtomicRead(&f->stagingDirectReads));
        DebugLineNum("IDStorageQueueX:   file reads through the factory staging buffer (unaligned) =", AtomicRead(&f->stagingUnalignedReads));
    }
}

static HRESULT WINAPI QueueQueryInterface(DStorageQueue* self, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidQueueX) &&
        !IsEqualGUID(riid, &gIidQueueX1) && !IsEqualGUID(riid, &gIidQueueX2)) return E_NOINTERFACE;
    *ppv = self;
    InterlockedIncrement(&self->refs);
    return S_OK;
}

static ULONG WINAPI QueueAddRef(DStorageQueue* self)
{
    return (ULONG)InterlockedIncrement(&self->refs);
}

static void QueueDrainWithoutWorker(DStorageQueue* self)
{
    UINT16 total;
    UINT16 start;
    UINT16 i;
    EnterCriticalSection(&self->lock);
    if (self->thread) {
        LeaveCriticalSection(&self->lock);
        return;
    }
    total = self->count;
    start = self->head;
    self->head = 0;
    self->count = 0;
    LeaveCriticalSection(&self->lock);
    for (i = 0; i < total; i++) {
        QueueCommand* c = &self->commands[(start + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_STATUS && c->statusArray) {
            StatusRelease(c->statusArray);
            c->statusArray = NULL;
        }
    }
}

static ULONG WINAPI QueueRelease(DStorageQueue* self)
{
    ULONG refs = (ULONG)InterlockedDecrement(&self->refs);
    if (refs == 0) {
        HANDLE thread;
        QueueClose(self);
        QueueDrainWithoutWorker(self);
        EnterCriticalSection(&self->lock);
        thread = self->thread;
        LeaveCriticalSection(&self->lock);
        if (thread) {
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
            self->thread = NULL;
        }
        if (self->errorEvent) CloseHandle(self->errorEvent);
        if (self->ioEvent) CloseHandle(self->ioEvent);
        if (self->commands) HeapFree(GetProcessHeap(), 0, self->commands);
        DeleteCriticalSection(&self->lock);
        InterlockedDecrement(&self->factory->openQueues);
        HeapFree(GetProcessHeap(), 0, self);
    }
    return refs;
}

static void WINAPI QueueEnqueueRequest(DStorageQueue* self, const DSTORAGE_REQUEST* request)
{
    QueueCommand cmd;
    if (!request) return;
    QueueCountRequest(self->factory, request);
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) return;
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_REQUEST;
    cmd.request = *request;
    QueueEnqueue(self, &cmd);
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
}

static void WINAPI QueueEnqueueStatus(DStorageQueue* self, DStorageStatusArray* statusArray, UINT32 index)
{
    QueueCommand cmd;
    if (!StatusIsOurs(statusArray) || index >= statusArray->capacity) {
        DebugLineHex("IDStorageQueueX::EnqueueStatus rejected", E_DSTORAGE_INVALID_STATUS_ARRAY);
        return;
    }
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) {
        StatusSet(statusArray, index, E_DSTORAGE_QUEUE_CLOSED);
        return;
    }
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_STATUS;
    cmd.statusArray = statusArray;
    cmd.statusIndex = index;
    StatusAddRef(statusArray);
    InterlockedExchange((volatile LONG*)&statusArray->hresults[index], E_PENDING);
    if (!QueueEnqueue(self, &cmd)) {
        StatusSet(statusArray, index, E_DSTORAGE_QUEUE_CLOSED);
        StatusRelease(statusArray);
        return;
    }
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
}

static void WINAPI QueueEnqueueSignal(DStorageQueue* self, void* fence, UINT64 value)
{
    (void)self; (void)fence; (void)value;
    DebugLineHex("IDStorageQueueX::EnqueueSignal is not implemented on PC (no D3D12X fence exists yet)", E_DSTORAGE_INVALID_FENCE);
}

static void WINAPI QueueSubmit(DStorageQueue* self)
{
    QueueReleaseRunner(self);
}

static void WINAPI QueueCancelRequestsWithTag(DStorageQueue* self, UINT64 mask, UINT64 value)
{
    UINT16 i;
    EnterCriticalSection(&self->lock);
    for (i = 0; i < self->count; i++) {
        QueueCommand* c = &self->commands[(self->head + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_REQUEST && (c->request.CancellationTag & mask) == value) c->cancelled = TRUE;
    }
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueClose(DStorageQueue* self)
{
    UINT16 i;
    EnterCriticalSection(&self->lock);
    if (self->closed) {
        LeaveCriticalSection(&self->lock);
        return;
    }
    self->closed = 1;
    for (i = 0; i < self->count; i++) {
        QueueCommand* c = &self->commands[(self->head + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_STATUS && c->statusArray)
            StatusSet(c->statusArray, c->statusIndex, E_DSTORAGE_QUEUE_CLOSED);
        c->cancelled = TRUE;
    }
    WakeConditionVariable(&self->wake);
    WakeAllConditionVariable(&self->slotFree);
    LeaveCriticalSection(&self->lock);
}

static HANDLE WINAPI QueueGetErrorEvent(DStorageQueue* self)
{
    return self->errorEvent;
}

static void WINAPI QueueRetrieveErrorRecord(DStorageQueue* self, DSTORAGE_ERROR_RECORD* record)
{
    if (!record) return;
    EnterCriticalSection(&self->lock);
    *record = self->errorRecord;
    ZeroMemory(&self->errorRecord, sizeof(self->errorRecord));
    self->failureCount = 0;
    ResetEvent(self->errorEvent);
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueQuery(DStorageQueue* self, DSTORAGE_QUEUE_INFO* info)
{
    if (!info) return;
    ZeroMemory(info, sizeof(*info));
    info->Desc.SourceType = self->desc.SourceType;
    info->Desc.Capacity = self->desc.Capacity;
    info->Desc.Priority = self->desc.Priority;
    info->Desc.Name = self->desc.Name;
    EnterCriticalSection(&self->lock);
    info->EmptySlotCount = (UINT16)(self->capacity > self->count ? (self->capacity - self->count - 1) : 0);
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueEnqueueSetEvent(DStorageQueue* self, HANDLE handle)
{
    QueueCommand cmd;
    if (!handle) return;
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) return;
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_EVENT;
    cmd.event = handle;
    QueueEnqueue(self, &cmd);
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
}

static void WINAPI QueueQuery1(DStorageQueue* self, DSTORAGE_QUEUE_INFO1* info)
{
    if (!info) return;
    ZeroMemory(info, sizeof(*info));
    info->Desc = self->desc;
    EnterCriticalSection(&self->lock);
    info->EmptySlotCount = (UINT16)(self->capacity > self->count ? (self->capacity - self->count - 1) : 0);
    LeaveCriticalSection(&self->lock);
}

static const DStorageQueueVtbl gQueueVtbl = {
    QueueQueryInterface, QueueAddRef, QueueRelease,
    QueueEnqueueRequest, QueueEnqueueStatus, QueueEnqueueSignal, QueueSubmit,
    QueueCancelRequestsWithTag, QueueClose, QueueGetErrorEvent, QueueRetrieveErrorRecord,
    QueueQuery, QueueEnqueueSetEvent, QueueQuery1
};

static HRESULT WINAPI FactoryQueryInterface(DStorageFactory* self, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidFactoryX) &&
        !IsEqualGUID(riid, &gIidFactoryX1) && !IsEqualGUID(riid, &gIidFactoryX2)) return E_NOINTERFACE;
    *ppv = self;
    InterlockedIncrement(&self->refs);
    return S_OK;
}

static ULONG WINAPI FactoryAddRef(DStorageFactory* self)
{
    return (ULONG)InterlockedIncrement(&self->refs);
}

static ULONG WINAPI FactoryRelease(DStorageFactory* self)
{
    return (ULONG)InterlockedDecrement(&self->refs);
}

static HRESULT WINAPI FactoryCreateQueue1(DStorageFactory* self, const DSTORAGE_QUEUE_DESC1* desc, REFIID riid, void** ppv);

static HRESULT WINAPI FactoryCreateQueue(DStorageFactory* self, const DSTORAGE_QUEUE_DESC* desc, REFIID riid, void** ppv)
{
    DSTORAGE_QUEUE_DESC1 desc1;
    if (!desc) {
        if (ppv) *ppv = NULL;
        return E_POINTER;
    }
    ZeroMemory(&desc1, sizeof(desc1));
    desc1.SourceType = desc->SourceType;
    desc1.Capacity = desc->Capacity;
    desc1.Priority = desc->Priority;
    desc1.Name = desc->Name;
    return FactoryCreateQueue1(self, &desc1, riid, ppv);
}

static BOOL PathHasDrive(const WCHAR* path)
{
    WCHAR c;
    if (!path) return FALSE;
    c = path[0];
    return ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z')) && path[1] == L':';
}

static DWORD JoinPath(WCHAR* out, DWORD capacity, const WCHAR* dir, const WCHAR* relative)
{
    DWORD n = 0, i;
    for (i = 0; dir && dir[i] && n + 1 < capacity; i++) out[n++] = dir[i];
    if (n && out[n - 1] != L'\\' && out[n - 1] != L'/' && n + 1 < capacity) out[n++] = L'\\';
    for (i = 0; relative && relative[i] && n + 1 < capacity; i++) out[n++] = relative[i];
    if (n < capacity) out[n] = 0;
    else if (capacity) out[capacity - 1] = 0;
    return n;
}

static void ExeDirectory(WCHAR* out, DWORD capacity)
{
    DWORD got = GetModuleFileNameW(NULL, out, capacity);
    DWORD i;
    if (got == 0 || got >= capacity) {
        if (capacity) out[0] = 0;
        return;
    }
    i = got;
    while (i > 0 && out[i - 1] != L'\\' && out[i - 1] != L'/') i--;
    if (i < capacity) out[i] = 0;
}

static HRESULT OpenWithDriveMap(HANDLE* out, const WCHAR* path, WCHAR* used, DWORD usedCapacity)
{
    static const DWORD flags = FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED;
    static const DWORD share = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    WCHAR mapped[1024];
    WCHAR dir[1024];
    const WCHAR* envName = NULL;
    const WCHAR* rest;
    HANDLE handle;
    DWORD err, got;
    WCHAR upper = 0;

    handle = CreateFileW(path, GENERIC_READ, share, NULL, OPEN_EXISTING, flags, NULL);
    if (handle != INVALID_HANDLE_VALUE) {
        *out = handle;
        CopyWide(used, usedCapacity, path);
        return S_OK;
    }
    err = GetLastError();
    if (!PathHasDrive(path)) return HRESULT_FROM_WIN32(err);

    rest = path + 2;
    while (*rest == L'\\' || *rest == L'/') rest++;
    upper = (path[0] >= L'a' && path[0] <= L'z') ? (WCHAR)(path[0] - 32) : path[0];
    if (upper == L'G') envName = L"SCARLETT_DRIVE_G";
    else if (upper == L'T') envName = L"SCARLETT_DRIVE_T";
    else if (upper == L'D') envName = L"SCARLETT_DRIVE_D";
    else DebugPathLine("IDStorageFactoryX::OpenFile unknown drive, executable directory fallback", path, S_OK);

    if (envName) {
        got = GetEnvironmentVariableW(envName, dir, 1024);
        if (got > 0 && got < 1024) {
            JoinPath(mapped, 1024, dir, rest);
            handle = CreateFileW(mapped, GENERIC_READ, share, NULL, OPEN_EXISTING, flags, NULL);
            if (handle != INVALID_HANDLE_VALUE) {
                *out = handle;
                CopyWide(used, usedCapacity, mapped);
                return S_OK;
            }
            err = GetLastError();
            return HRESULT_FROM_WIN32(err);
        }
    }
    ExeDirectory(dir, 1024);
    JoinPath(mapped, 1024, dir, rest);
    handle = CreateFileW(mapped, GENERIC_READ, share, NULL, OPEN_EXISTING, flags, NULL);
    if (handle != INVALID_HANDLE_VALUE) {
        *out = handle;
        CopyWide(used, usedCapacity, mapped);
        return S_OK;
    }
    return HRESULT_FROM_WIN32(GetLastError());
}

static HRESULT WINAPI FactoryOpenFile(DStorageFactory* self, const WCHAR* path, REFIID riid, void** ppv)
{
    DStorageFile* file;
    HANDLE handle = NULL;
    WCHAR used[MAX_PATH];
    HRESULT hr;

    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!path) return E_POINTER;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidFileX)) return E_NOINTERFACE;
    hr = OpenWithDriveMap(&handle, path, used, MAX_PATH);
    if (FAILED(hr) || !handle) {
        DebugPathLine("IDStorageFactoryX::OpenFile failed", path, FAILED(hr) ? hr : E_HANDLE);
        return FAILED(hr) ? hr : E_HANDLE;
    }

    file = (DStorageFile*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageFile));
    if (!file) {
        CloseHandle(handle);
        return E_OUTOFMEMORY;
    }
    file->vtbl = &gFileVtbl;
    file->refs = 1;
    file->factory = self;
    file->handle = handle;
    CopyWide(file->path, MAX_PATH, used);
    AtomicMax(&self->maxOpenFiles, InterlockedIncrement(&self->openFiles));
    {
        LONG opened = InterlockedIncrement(&self->cumulativeOpenFiles);
        if (opened == 1) DebugPathLine("IDStorageFactoryX::OpenFile first file opened (success lines are printed once, not per file)", used, S_OK);
    }
    *ppv = file;
    return S_OK;
}

static HRESULT WINAPI FactoryCreateStatusArray(DStorageFactory* self, UINT32 capacity, const CHAR* name, REFIID riid, void** ppv)
{
    DStorageStatusArray* sa;
    HRESULT* slots;
    UINT32 i;

    (void)self; (void)name;
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (capacity == 0) return E_INVALIDARG;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidStatusArrayX)) return E_NOINTERFACE;
    sa = (DStorageStatusArray*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageStatusArray));
    if (!sa) return E_OUTOFMEMORY;
    sa->vtbl = &gStatusArrayVtbl;
    sa->refs = 1;
    sa->capacity = capacity;
    slots = (HRESULT*)HeapAlloc(GetProcessHeap(), 0, sizeof(HRESULT) * capacity);
    if (!slots) {
        HeapFree(GetProcessHeap(), 0, sa);
        return E_OUTOFMEMORY;
    }
    for (i = 0; i < capacity; i++) slots[i] = S_OK;
    sa->hresults = (volatile HRESULT*)slots;
    DebugLineNum("IDStorageFactoryX::CreateStatusArray capacity", capacity);
    *ppv = sa;
    return S_OK;
}

static HRESULT WINAPI FactorySetCpuAffinity(DStorageFactory* self, UINT64 affinity)
{
    (void)self; (void)affinity;
    DebugLine("IDStorageFactoryX::SetCpuAffinity is not implemented on PC");
    return E_NOTIMPL;
}

static void WINAPI FactorySetDebugFlags(DStorageFactory* self, UINT32 flags)
{
    (void)self; (void)flags;
}

static HRESULT QueueValidateDesc(const DSTORAGE_QUEUE_DESC1* desc)
{
    if (desc->Capacity == 0 || desc->Capacity > DSTORAGE_MAX_QUEUE_CAPACITY) return E_DSTORAGE_INVALID_QUEUE_CAPACITY;
    if (desc->Priority < DSTORAGE_PRIORITY_LOW || desc->Priority > DSTORAGE_PRIORITY_REALTIME) return E_DSTORAGE_INVALID_QUEUE_PRIORITY;
    if (desc->SourceType != DSTORAGE_REQUEST_SOURCE_FILE && desc->SourceType != DSTORAGE_REQUEST_SOURCE_MEMORY) return E_DSTORAGE_INVALID_SOURCE_TYPE;
    if (desc->SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY && desc->Priority != DSTORAGE_PRIORITY_REALTIME) return E_DSTORAGE_INVALID_MEMORY_QUEUE_PRIORITY;
    return S_OK;
}

static HRESULT WINAPI FactoryCreateQueue1(DStorageFactory* self, const DSTORAGE_QUEUE_DESC1* desc, REFIID riid, void** ppv)
{
    DStorageQueue* q;
    HRESULT hr;

    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!desc) return E_POINTER;
    hr = QueueValidateDesc(desc);
    if (FAILED(hr)) {
        DebugLineHex("IDStorageFactoryX::CreateQueue1 rejected", hr);
        return hr;
    }
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidQueueX) &&
        !IsEqualGUID(riid, &gIidQueueX1) && !IsEqualGUID(riid, &gIidQueueX2)) return E_NOINTERFACE;
    q = (DStorageQueue*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageQueue));
    if (!q) return E_OUTOFMEMORY;
    q->vtbl = &gQueueVtbl;
    q->refs = 1;
    q->factory = self;
    q->desc = *desc;
    q->capacity = desc->Capacity;
    if (desc->Capacity < DSTORAGE_MIN_QUEUE_CAPACITY) {
        char line[192];
        int n = wsprintfA(line, "scarlett-kit: IDStorageFactoryX::CreateQueue1 capacity %u is below DSTORAGE_MIN_QUEUE_CAPACITY (0x80); accepted because the title's own capacity value is not measured yet\n", (unsigned)desc->Capacity);
        (void)n;
        OutputDebugStringA(line);
    }
    InitializeCriticalSection(&q->lock);
    InitializeConditionVariable(&q->wake);
    InitializeConditionVariable(&q->slotFree);
    q->commands = (QueueCommand*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(QueueCommand) * q->capacity);
    q->errorEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!q->commands || !q->errorEvent) {
        if (q->commands) HeapFree(GetProcessHeap(), 0, q->commands);
        if (q->errorEvent) CloseHandle(q->errorEvent);
        DeleteCriticalSection(&q->lock);
        HeapFree(GetProcessHeap(), 0, q);
        return E_OUTOFMEMORY;
    }
    InterlockedIncrement(&self->openQueues);
    AtomicMax(&self->maxOpenQueues, AtomicRead(&self->openQueues));
    {
        LONG queues = InterlockedIncrement(&self->cumulativeQueues);
        char line[256];
        int n = wsprintfA(line, "scarlett-kit: IDStorageFactoryX::CreateQueue1 #%ld source=%s capacity=%u priority=%d options=%s name=\"%s\"\n",
                          queues, desc->SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY ? "memory" : "file",
                          (unsigned)desc->Capacity, (int)desc->Priority,
                          (desc->Options.AsUINT64 & 1ULL) ? "AutoSubmitDisabled" : "auto-submit",
                          desc->Name ? desc->Name : "");
        (void)n;
        OutputDebugStringA(line);
    }
    *ppv = q;
    return S_OK;
}

static HRESULT WINAPI FactorySetStagingBufferSize(DStorageFactory* self, UINT32 size)
{
    BYTE* base;
    switch (size) {
        case DSTORAGE_STAGING_BUFFER_SIZE_0:
        case DSTORAGE_STAGING_BUFFER_SIZE_16MB:
        case DSTORAGE_STAGING_BUFFER_SIZE_20MB:
        case DSTORAGE_STAGING_BUFFER_SIZE_24MB:
        case DSTORAGE_STAGING_BUFFER_SIZE_28MB:
        case DSTORAGE_STAGING_BUFFER_SIZE_32MB:
            break;
        default:
            DebugLineHex("IDStorageFactoryX::SetStagingBufferSize rejected size", E_DSTORAGE_INVALID_STAGING_BUFFER_SIZE);
            return E_DSTORAGE_INVALID_STAGING_BUFFER_SIZE;
    }
    if (AtomicRead(&self->openQueues) != 0 || AtomicRead(&self->openFiles) != 0) {
        DebugLineHex("IDStorageFactoryX::SetStagingBufferSize rejected (a queue is created or a file is open)", E_DSTORAGE_STAGING_BUFFER_LOCKED);
        return E_DSTORAGE_STAGING_BUFFER_LOCKED;
    }
    if (size == 0) {
        self->stagingCapacity = 0;
        self->stagingBufferSize = 0;
        DebugLine("IDStorageFactoryX::SetStagingBufferSize accepted size 0 (no staging buffer: unaligned and compressed file requests will fail with E_DSTORAGE_STAGING_BUFFER_TOO_SMALL)");
        return S_OK;
    }
    base = (BYTE*)VirtualAlloc(NULL, (SIZE_T)size + STAGING_ALIGN, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!base) return E_OUTOFMEMORY;
    AcquireSRWLockExclusive(&self->stagingLock);
    if (self->stagingBase) VirtualFree(self->stagingBase, 0, MEM_RELEASE);
    self->stagingBase = base;
    self->staging = base + ((STAGING_ALIGN - ((ULONG_PTR)base % STAGING_ALIGN)) % STAGING_ALIGN);
    self->stagingCapacity = size;
    self->stagingBufferSize = size;
    ReleaseSRWLockExclusive(&self->stagingLock);
    DebugLineNum("IDStorageFactoryX::SetStagingBufferSize accepted size (one factory staging buffer, sector aligned, allocated now)", size);
    return S_OK;
}

static void WINAPI FactoryGetStats(DStorageFactory* self, DSTORAGE_STATS* stats)
{
    if (!stats) return;
    ZeroMemory(stats, sizeof(*stats));
    stats->CurrentOpenFileCount = (UINT32)AtomicRead(&self->openFiles);
    stats->MaxOpenFileCount = (UINT32)AtomicRead(&self->maxOpenFiles);
    stats->CumulativeOpenFileCount = (UINT32)AtomicRead(&self->cumulativeOpenFiles);
    stats->ErrorCount = (UINT32)AtomicRead(&self->requestFailed);
}

static const DStorageFactoryVtbl gFactoryVtbl = {
    FactoryQueryInterface, FactoryAddRef, FactoryRelease, FactoryCreateQueue, FactoryOpenFile,
    FactoryCreateStatusArray, FactorySetCpuAffinity, FactorySetDebugFlags, FactorySetStagingBufferSize,
    FactoryGetStats, FactoryCreateQueue1
};

HRESULT WINAPI DStorageGetFactory(REFIID riid, void** ppv)
{
    DStorageFactory* factory;
    void* probed;
    HRESULT hr;

    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!InitOnceExecuteOnce(&gFactoryOnce, FactoryInit, NULL, NULL)) return E_FAIL;
    factory = gFactory;
    if (!factory) return E_OUTOFMEMORY;
    hr = FactoryQueryInterface(factory, riid, &probed);
    if (FAILED(hr)) {
        DebugLine("DStorageGetFactory asked for an interface this kit does not expose");
        return hr;
    }
    *ppv = probed;
    return S_OK;
}
