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

    (void)name;
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (capacity == 0) return E_INVALIDARG;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidStatusArrayX)) return E_NOINTERFACE;
    sa = (DStorageStatusArray*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageStatusArray));
    if (!sa) return E_OUTOFMEMORY;
    sa->vtbl = &gStatusArrayVtbl;
    sa->refs = 1;
    sa->factory = self;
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
