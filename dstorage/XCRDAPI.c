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
    volatile LONG requestDone;
    volatile LONG submits;
    volatile LONG statusDone;
    volatile LONG eventsSet;
    volatile LONG enqueueWaits;
    volatile LONG statusPolls;
    volatile LONG statusPollsPending;
    volatile LONG64 sourceBytes;
    volatile LONG64 destinationBytes;
    volatile LONG64 progressTick;
    volatile LONG unsubmitted;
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
    DStorageFactory* factory;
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
    volatile LONG unsubmitted;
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

static void DebugCallSite(volatile LONG64* sites, LONG capacity, const char* what, void* returnAddress)
{
    MEMORY_BASIC_INFORMATION mbi;
    LONG64 rva;
    LONG i;
    char line[160];
    if (!VirtualQuery(returnAddress, &mbi, sizeof(mbi)) || mbi.Type != MEM_IMAGE) return;
    rva = (LONG64)((ULONG_PTR)returnAddress - (ULONG_PTR)mbi.AllocationBase);
    for (i = 0; i < capacity; i++) {
        LONG64 seen = InterlockedCompareExchange64(&sites[i], rva, 0);
        if (seen == rva) return;
        if (seen == 0) {
            wsprintfA(line, "scarlett-kit: IDStorageQueueX: %s first called from rva 0x%lx\n", what, (unsigned long)rva);
            OutputDebugStringA(line);
            return;
        }
    }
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

static void FactoryReportProgress(DStorageFactory* f)
{
    char line[512];
    const LONG64 now = (LONG64)GetTickCount64();
    const LONG64 last = InterlockedCompareExchange64(&f->progressTick, 0, 0);
    if (last && now - last < 1000) return;
    if (InterlockedCompareExchange64(&f->progressTick, now, last) != last) return;
    wsprintfA(line, "scarlett-kit: IDStorageQueueX: progress enqueued=%ld unsubmitted=%ld done=%ld failed=%ld submits=%ld status_done=%ld events_set=%ld status_polls=%ld status_polls_pending=%ld enqueue_waits=%ld source_kb=%lu destination_kb=%lu\n",
        AtomicRead(&f->requestTotal), AtomicRead(&f->unsubmitted), AtomicRead(&f->requestDone), AtomicRead(&f->requestFailed), AtomicRead(&f->submits),
        AtomicRead(&f->statusDone), AtomicRead(&f->eventsSet), AtomicRead(&f->statusPolls), AtomicRead(&f->statusPollsPending),
        AtomicRead(&f->enqueueWaits), (unsigned long)(InterlockedCompareExchange64(&f->sourceBytes, 0, 0) >> 10),
        (unsigned long)(InterlockedCompareExchange64(&f->destinationBytes, 0, 0) >> 10));
    OutputDebugStringA(line);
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
    static volatile LONG64 sites[8];
    HANDLE handle;
    DebugCallSite(sites, 8, "IDStorageFileX::GetHandle", __builtin_return_address(0));
    if (!self->handle) return NULL;
    handle = CreateFileW(self->path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        DebugPathLine("IDStorageFileX::GetHandle could not open a caller-owned handle", self->path, HRESULT_FROM_WIN32(GetLastError()));
        return NULL;
    }
    return handle;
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
    BOOL complete;
    if (index >= self->capacity) return TRUE;
    complete = (HRESULT)InterlockedCompareExchange((volatile LONG*)&self->hresults[index], 0, 0) != E_PENDING;
    {
        static volatile LONG64 sites[8];
        DebugCallSite(sites, 8, "IsComplete", __builtin_return_address(0));
    }
    InterlockedIncrement(&self->factory->statusPolls);
    if (!complete) InterlockedIncrement(&self->factory->statusPollsPending);
    FactoryReportProgress(self->factory);
    return complete;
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

#include "xcrdapi_queue.inc"
#include "xcrdapi_factory.inc"
