typedef struct DStorageFactory DStorageFactory;
typedef struct DStorageFile DStorageFile;
typedef struct DStorageStatusArray DStorageStatusArray;
typedef struct DStorageQueue DStorageQueue;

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

struct DStorageFactory { const DStorageFactoryVtbl* vtbl; };
struct DStorageFile { const DStorageFileVtbl* vtbl; };
struct DStorageStatusArray { const DStorageStatusArrayVtbl* vtbl; };
struct DStorageQueue { const DStorageQueueVtbl* vtbl; };

static const IID gIidIUnknown __attribute__((unused)) = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID gIidFactoryX = {0xfb3b54ac, 0xbf82, 0x463a, {0xb7, 0x77, 0x73, 0x19, 0x58, 0x37, 0x86, 0x4d}};
static const IID gIidFactoryX1 __attribute__((unused)) = {0xc74c2a5b, 0x1e43, 0x46a5, {0xa2, 0x24, 0x91, 0x16, 0x35, 0x8e, 0x11, 0x18}};
static const IID gIidFactoryX2 = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
static const IID gIidFileX = {0x43704f9f, 0x27c6, 0x4a9f, {0x88, 0x15, 0xd1, 0x65, 0x27, 0x89, 0x4d, 0xf4}};
static const IID gIidStatusArrayX = {0xcd66d752, 0x2786, 0x44f7, {0x90, 0x70, 0xe2, 0xa6, 0xfd, 0xad, 0x3f, 0x1b}};
static const IID gIidQueueX = {0xa3f6649a, 0x8c2c, 0x4b3a, {0x8b, 0x6e, 0x10, 0x18, 0x6a, 0x04, 0xb9, 0xbc}};
static const IID gIidQueueX1 = {0x3c02cb0c, 0xc050, 0x4195, {0x99, 0xa1, 0xa1, 0xce, 0x94, 0xba, 0x33, 0xc5}};
static const IID gIidQueueX2 __attribute__((unused)) = {0x3af5c948, 0x6297, 0x426c, {0xbf, 0xfc, 0x8f, 0x18, 0x95, 0x9f, 0xb8, 0x7b}};
static const IID gIidBogus = {0x11223344, 0x5566, 0x7788, {0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00}};

typedef HRESULT (WINAPI* FnGetFactory)(REFIID riid, void** ppv);


static volatile LONG gHeapAllocCalls;
static volatile LONG gHeapFreeCalls;

static void* (WINAPI* gRealHeapAlloc)(HANDLE, DWORD, SIZE_T);
static BOOL (WINAPI* gRealHeapFree)(HANDLE, DWORD, LPVOID);

static void* WINAPI CountingHeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    InterlockedIncrement(&gHeapAllocCalls);
    return gRealHeapAlloc(heap, flags, bytes);
}

static BOOL WINAPI CountingHeapFree(HANDLE heap, DWORD flags, LPVOID memory)
{
    InterlockedIncrement(&gHeapFreeCalls);
    return gRealHeapFree(heap, flags, memory);
}

static int HookDllHeapImports(void)
{
    HMODULE mod = GetModuleHandleA("XCRDAPI.dll");
    BYTE* base = (BYTE*)mod;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    IMAGE_DATA_DIRECTORY* dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR* imp;
    DWORD oldProtect;
    int hooked = 0;
    if (!mod) return 0;
    for (imp = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir->VirtualAddress); imp->Name; imp++) {
        IMAGE_THUNK_DATA* names = (IMAGE_THUNK_DATA*)(base + imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA* thunks = (IMAGE_THUNK_DATA*)(base + imp->FirstThunk);
        for (; names && names->u1.AddressOfData; names++, thunks++) {
            const char* name = (const char*)(base + names->u1.AddressOfData) + 2;
            void** slot = (void**)&thunks->u1.Function;
            if (strcmp(name, "HeapAlloc") == 0) {
                gRealHeapAlloc = (void* (WINAPI*)(HANDLE, DWORD, SIZE_T))*slot;
                VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &oldProtect);
                *slot = (void*)CountingHeapAlloc;
                VirtualProtect(slot, sizeof(void*), oldProtect, &oldProtect);
                hooked++;
            } else if (strcmp(name, "HeapFree") == 0) {
                gRealHeapFree = (BOOL (WINAPI*)(HANDLE, DWORD, LPVOID))*slot;
                VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &oldProtect);
                *slot = (void*)CountingHeapFree;
                VirtualProtect(slot, sizeof(void*), oldProtect, &oldProtect);
                hooked++;
            }
        }
    }
    return hooked;
}

static int failures = 0;
static int checks = 0;

static void check(const char* name, int ok)
{
    printf("%-64s %s\n", name, ok ? "PASS" : "FAIL");
    checks++;
    if (!ok) failures++;
}

static void hex(const char* label, const BYTE* data, DWORD count)
{
    DWORD i;
    printf("%s", label);
    for (i = 0; i < count; i++) printf(" %02x", data[i]);
    printf("\n");
}

static void FillPattern(BYTE* data, DWORD count, DWORD seed)
{
    DWORD i;
    for (i = 0; i < count; i++) data[i] = (BYTE)((i * 2654435761u + seed * 97u) >> 13);
}

static BOOL WaitComplete(DStorageStatusArray* sa, UINT32 index, DWORD ms, DWORD* waited)
{
    DWORD start = GetTickCount();
    while (!sa->vtbl->IsComplete(sa, index)) {
        if (GetTickCount() - start > ms) { if (waited) *waited = GetTickCount() - start; return FALSE; }
        Sleep(1);
    }
    if (waited) *waited = GetTickCount() - start;
    return TRUE;
}

static BOOL WriteTempFile(const WCHAR* name, const BYTE* data, DWORD count, WCHAR* out, DWORD outCap)
{
    HANDLE h = CreateFileW(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD wrote = 0;
    (void)data;
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    if (!WriteFile(h, data, count ? count : 0, &wrote, NULL) || wrote != count) { CloseHandle(h); return FALSE; }
    CloseHandle(h);
    GetFullPathNameW(name, outCap, out, NULL);
    return TRUE;
}

static const unsigned char kZlibChunk[] = {
    0x78, 0x9c, 0xcb, 0x48, 0xcd, 0xc9, 0xc9, 0x57, 0xc8, 0xce, 0x2c, 0x89, 0x4f, 0x29, 0x56, 0xa8, 0xca, 0xc9, 0x4c, 0x52, 0xc8, 0xcc, 0x4b, 0xcb, 0x49, 0x2c, 0x49, 0x55, 0x28, 0xc9, 0x28, 0xca, 0x2f, 0x4d, 0xcf, 0x50, 0x88, 0x70, 0x0e, 0x72, 0x71, 0x0c, 0xf0, 0x04, 0x00, 0x43, 0x84, 0x0e, 0xd3
};
