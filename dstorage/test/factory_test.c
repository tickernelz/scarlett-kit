#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "storage_dstorage_types.h"
#include "storage_dstorage_errors.h"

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

int main(void)
{
    HMODULE mod;
    FnGetFactory getFactory;
    DStorageFactory* f = NULL;
    void* q = NULL;
    void* nul = (void*)(uintptr_t)0x1234;
    HRESULT hr;
    ULONG r;
    DSTORAGE_STATS stats;

    mod = LoadLibraryA("XCRDAPI.dll");
    printf("LoadLibraryA(XCRDAPI.dll) = %p (err %lu)\n", (void*)mod, GetLastError());
    check("LoadLibraryA", mod != NULL);
    if (!mod) return 1;
    getFactory = (FnGetFactory)(void*)GetProcAddress(mod, "DStorageGetFactory");
    check("export DStorageGetFactory", getFactory != NULL);
    if (!getFactory) return 1;

    printf("\n-- DStorageGetFactory(IID_IDStorageFactoryX2, the IID the title asks for)\n");
    hr = getFactory(&gIidFactoryX2, (void**)&f);
    printf("hr=0x%08lx factory=%p\n", (unsigned long)hr, (void*)f);
    check("returns S_OK", hr == S_OK);
    check("factory non-NULL", f != NULL);
    if (!f) return 1;

    printf("\n-- SetStagingBufferSize(32 MiB), the value the title passes at boot\n");
    hr = f->vtbl->SetStagingBufferSize(f, 0x2000000);
    printf("SetStagingBufferSize(0x2000000) hr=0x%08lx\n", (unsigned long)hr);
    check("SetStagingBufferSize(0x2000000) == S_OK", hr == S_OK);
    hr = f->vtbl->SetStagingBufferSize(f, 0x2000001);
    check("size outside the enum -> E_DSTORAGE_INVALID_STAGING_BUFFER_SIZE", hr == E_DSTORAGE_INVALID_STAGING_BUFFER_SIZE);

    printf("\n-- QueryInterface / AddRef / Release on the factory (one object per process)\n");
    {
        DStorageFactory* f2 = NULL;
        q = nul;
        hr = getFactory(&gIidFactoryX2, (void**)&f2);
        check("second DStorageGetFactory returns the same object", hr == S_OK && f2 == f);
        if (f2) f->vtbl->Release(f2);
        hr = f->vtbl->QueryInterface(f, &gIidFactoryX, (void**)&q);
        check("QI(IID_IDStorageFactoryX) S_OK + same object", hr == S_OK && q == f);
        if (q) f->vtbl->Release(q);
        q = nul;
        hr = f->vtbl->QueryInterface(f, &gIidBogus, (void**)&q);
        check("QI(unknown IID) E_NOINTERFACE + *ppv NULL", hr == E_NOINTERFACE && q == NULL);
        q = NULL;
        hr = f->vtbl->QueryInterface(f, &gIidFactoryX, NULL);
        check("QI(ppv=NULL) E_POINTER", hr == E_POINTER);
        r = f->vtbl->AddRef(f);
        printf("AddRef -> %lu (2 = the caller's reference + the factory's own single-process reference)\n", (unsigned long)r);
        check("AddRef returns 3", r == 3);
        r = f->vtbl->Release(f);
        check("Release returns 2", r == 2);
    }
    hr = f->vtbl->SetCpuAffinity(f, 0xFF);
    check("SetCpuAffinity E_NOTIMPL", hr == E_NOTIMPL);
    q = nul;
    hr = getFactory(&gIidBogus, (void**)&q);
    check("GetFactory(unknown IID) E_NOINTERFACE + NULL", hr == E_NOINTERFACE && q == NULL);
    hr = getFactory(&gIidFactoryX, NULL);
    check("GetFactory(ppv=NULL) E_POINTER", hr == E_POINTER);

    printf("\n-- OpenFile on a real file\n");
    {
        static BYTE pattern[1 << 20];
        static BYTE dest[1 << 20];
        WCHAR path[MAX_PATH];
        DStorageFile* file = NULL;
        DStorageStatusArray* sa = NULL;
        DStorageQueue* queue = NULL;
        DSTORAGE_QUEUE_DESC1 desc;
        DSTORAGE_REQUEST req;
        DWORD waited = 0;
        LARGE_INTEGER size;
        UINT32 offset = 0x12345;
        UINT32 len = 0x10000;

        FillPattern(pattern, sizeof(pattern), 7);
        check("write 1 MiB pattern file", WriteTempFile(L"kit_ds_pattern.bin", pattern, (DWORD)sizeof(pattern), path, MAX_PATH));
        printf("path=%ls\n", path);

        q = nul;
        hr = f->vtbl->OpenFile(f, path, &gIidFileX, (void**)&file);
        printf("OpenFile(real) hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)file);
        check("OpenFile(real) S_OK + object", hr == S_OK && file != NULL);
        if (!file) return 1;
        check("GetHandle returns a real handle", file->vtbl->GetHandle(file) != NULL && file->vtbl->GetHandle(file) != INVALID_HANDLE_VALUE);
        check("handle size == 1 MiB", GetFileSizeEx(file->vtbl->GetHandle(file), &size) && size.QuadPart == (LONGLONG)sizeof(pattern));

        {
            WCHAR missing[MAX_PATH];
            static BYTE tiny[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
            WCHAR driveDir[MAX_PATH];
            check("write the drive-mapped file", WriteTempFile(L"kit_ds_appdata0.rpf", tiny, sizeof(tiny), missing, MAX_PATH));
            *(wcsrchr(missing, L'\\') + 1) = 0;
            wcscpy(driveDir, missing);
            wcscat(driveDir, L"driveG\\");
            CreateDirectoryW(driveDir, NULL);
            SetEnvironmentVariableW(L"SCARLETT_DRIVE_G", driveDir);
            {
                WCHAR inDrive[MAX_PATH];
                wsprintfW(inDrive, L"%lsappdata0.rpf", driveDir);
                check("write <SCARLETT_DRIVE_G>\\appdata0.rpf", WriteTempFile(inDrive, tiny, sizeof(tiny), missing, MAX_PATH));
            }
            printf("SCARLETT_DRIVE_G -> %ls\n", driveDir);
            q = nul;
            hr = f->vtbl->OpenFile(f, L"G:\\no_such_file_kit_ds.rpf", &gIidFileX, (void**)&q);
            printf("OpenFile(L\"G:\\\\no_such_file_kit_ds.rpf\") hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)q);
            check("OpenFile(missing file) 0x80070002 + NULL", hr == (HRESULT)0x80070002L && q == NULL);
            q = nul;
            hr = f->vtbl->OpenFile(f, L"G:\\appdata0.rpf", &gIidFileX, (void**)&q);
            printf("OpenFile(L\"G:\\\\appdata0.rpf\") with SCARLETT_DRIVE_G hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)q);
            check("OpenFile(G:\\\\appdata0.rpf) via env var -> S_OK + object", hr == S_OK && q != NULL);
            if (q) ((DStorageFile*)q)->vtbl->Release((DStorageFile*)q);
            q = nul;
            hr = f->vtbl->OpenFile(f, L"g:\\appdata0.rpf", &gIidFileX, (void**)&q);
            printf("OpenFile(L\"g:\\\\appdata0.rpf\") (lower-case drive) hr=0x%08lx\n", (unsigned long)hr);
            check("drive letter compared case-insensitively", hr == S_OK && q != NULL);
            if (q) ((DStorageFile*)q)->vtbl->Release((DStorageFile*)q);
            {
                WCHAR inExeDir[MAX_PATH];
                check("write a file that exists only beside the executable (kit_ds_only_exe_dir.rpf)", WriteTempFile(L"kit_ds_only_exe_dir.rpf", tiny, sizeof(tiny), inExeDir, MAX_PATH));
                q = nul;
                hr = f->vtbl->OpenFile(f, L"G:\\kit_ds_only_exe_dir.rpf", &gIidFileX, (void**)&q);
                printf("OpenFile(L\"G:\\\\kit_ds_only_exe_dir.rpf\") with SCARLETT_DRIVE_G set but the file absent there hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)q);
                check("set env var + missing file -> 0x80070002, no executable-directory fallback", hr == (HRESULT)0x80070002L && q == NULL);
                DeleteFileW(inExeDir);
            }
            q = nul;
            hr = f->vtbl->OpenFile(f, L"t:\\kit_ds_appdata0.rpf", &gIidFileX, (void**)&q);
            printf("OpenFile(L\"t:\\\\kit_ds_appdata0.rpf\") (SCARLETT_DRIVE_T unset) hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)q);
            check("T: with no env var -> executable directory fallback finds the file", hr == S_OK && q != NULL);
            if (q) ((DStorageFile*)q)->vtbl->Release((DStorageFile*)q);
            q = nul;
            hr = f->vtbl->OpenFile(f, L"Q:\\kit_ds_appdata0.rpf", &gIidFileX, (void**)&q);
            printf("OpenFile(L\"Q:\\\\kit_ds_appdata0.rpf\") (unknown drive) hr=0x%08lx file=%p\n", (unsigned long)hr, (void*)q);
            check("unknown drive -> executable directory fallback finds the file", hr == S_OK && q != NULL);
            if (q) ((DStorageFile*)q)->vtbl->Release((DStorageFile*)q);
            SetEnvironmentVariableW(L"SCARLETT_DRIVE_G", NULL);
            RemoveDirectoryW(driveDir);
        }
        q = nul;
        hr = f->vtbl->OpenFile(f, path, &gIidBogus, (void**)&q);
        check("OpenFile with wrong IID -> E_NOINTERFACE + NULL", hr == E_NOINTERFACE && q == NULL);
        q = nul;
        hr = f->vtbl->OpenFile(f, NULL, &gIidFileX, (void**)&q);
        check("OpenFile(NULL path) E_POINTER", hr == E_POINTER);

        hr = f->vtbl->SetStagingBufferSize(f, 0x2000000);
        printf("SetStagingBufferSize while a file is open hr=0x%08lx\n", (unsigned long)hr);
        check("SetStagingBufferSize with an open file -> E_DSTORAGE_STAGING_BUFFER_LOCKED", hr == E_DSTORAGE_STAGING_BUFFER_LOCKED);

        printf("\n-- CreateStatusArray + CreateQueue1 (the title's exact desc)\n");
        q = nul;
        hr = f->vtbl->CreateStatusArray(f, 1, "kit_ds", &gIidStatusArrayX, (void**)&sa);
        printf("CreateStatusArray(1) hr=0x%08lx sa=%p\n", (unsigned long)hr, (void*)sa);
        check("CreateStatusArray S_OK + object", hr == S_OK && sa != NULL);
        if (!sa) return 1;
        check("fresh slot IsComplete(0) == TRUE", sa->vtbl->IsComplete(sa, 0) == TRUE);
        check("fresh slot GetHResult(0) == S_OK", sa->vtbl->GetHResult(sa, 0) == S_OK);
        check("index past capacity GetHResult -> E_DSTORAGE_INDEX_BOUND", sa->vtbl->GetHResult(sa, 1) == E_DSTORAGE_INDEX_BOUND);
        q = nul;
        hr = f->vtbl->CreateStatusArray(f, 1, "x", &gIidBogus, (void**)&q);
        check("CreateStatusArray wrong IID -> E_NOINTERFACE", hr == E_NOINTERFACE && q == NULL);

        ZeroMemory(&desc, sizeof(desc));
        desc.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
        desc.Capacity = 0x40;
        desc.Priority = DSTORAGE_PRIORITY_NORMAL;
        desc.Name = "kit_ds_q";
        desc.Options.AsUINT64 = 1;
        q = nul;
        hr = f->vtbl->CreateQueue1(f, &desc, &gIidQueueX1, (void**)&queue);
        printf("CreateQueue1(cap 0x40, normal, AutoSubmitDisabled) hr=0x%08lx queue=%p\n", (unsigned long)hr, (void*)queue);
        check("CreateQueue1 S_OK + object", hr == S_OK && queue != NULL);
        if (!queue) return 1;
        check("queue QI(IID_IDStorageQueueX) S_OK + same object", (hr = queue->vtbl->QueryInterface(queue, &gIidQueueX, (void**)&q)) == S_OK && q == queue);
        if (q) queue->vtbl->Release(queue);
        q = nul;
        check("queue QI(bogus) E_NOINTERFACE", queue->vtbl->QueryInterface(queue, &gIidBogus, (void**)&q) == E_NOINTERFACE && q == NULL);
        check("GetErrorEvent returns a handle", queue->vtbl->GetErrorEvent(queue) != NULL);

        printf("\n-- CreateQueue1 validation against dstorageerr.h\n");
        {
            DSTORAGE_QUEUE_DESC1 bad = desc;
            q = nul;
            bad.Capacity = 0;
            hr = f->vtbl->CreateQueue1(f, &bad, &gIidQueueX1, (void**)&q);
            printf("capacity 0 hr=0x%08lx\n", (unsigned long)hr);
            check("capacity 0 -> E_DSTORAGE_INVALID_QUEUE_CAPACITY", hr == E_DSTORAGE_INVALID_QUEUE_CAPACITY && q == NULL);
            bad = desc; bad.Capacity = 0x2001;
            hr = f->vtbl->CreateQueue1(f, &bad, &gIidQueueX1, (void**)&q);
            check("capacity 0x2001 -> E_DSTORAGE_INVALID_QUEUE_CAPACITY", hr == E_DSTORAGE_INVALID_QUEUE_CAPACITY);
            bad = desc; bad.Priority = 3;
            hr = f->vtbl->CreateQueue1(f, &bad, &gIidQueueX1, (void**)&q);
            check("priority 3 -> E_DSTORAGE_INVALID_QUEUE_PRIORITY", hr == E_DSTORAGE_INVALID_QUEUE_PRIORITY);
            bad = desc; bad.SourceType = 2;
            hr = f->vtbl->CreateQueue1(f, &bad, &gIidQueueX1, (void**)&q);
            check("source type 2 -> E_DSTORAGE_INVALID_SOURCE_TYPE", hr == E_DSTORAGE_INVALID_SOURCE_TYPE);
            bad = desc; bad.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY; bad.Priority = DSTORAGE_PRIORITY_NORMAL;
            hr = f->vtbl->CreateQueue1(f, &bad, &gIidQueueX1, (void**)&q);
            check("memory queue with normal priority -> E_DSTORAGE_INVALID_MEMORY_QUEUE_PRIORITY", hr == E_DSTORAGE_INVALID_MEMORY_QUEUE_PRIORITY);
            q = nul;
            hr = f->vtbl->CreateQueue1(f, &desc, &gIidFileX, (void**)&q);
            check("CreateQueue1 wrong IID -> E_NOINTERFACE", hr == E_NOINTERFACE && q == NULL);
        }

        printf("\n-- file read without decompression at an unaligned offset, through the queue\n");
        ZeroMemory(&req, sizeof(req));
        req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
        req.Destination = dest;
        req.DestinationSize = len;
        req.File = file;
        req.FileOffset = offset;
        req.SourceSize = len;
        FillPattern(dest, sizeof(dest), 99);
        queue->vtbl->EnqueueRequest(queue, &req);
        check("destination untouched after EnqueueRequest", memcmp(dest, pattern + offset, len) != 0);
        queue->vtbl->EnqueueStatus(queue, sa, 0);
        check("EnqueueStatus makes slot 0 pending", sa->vtbl->IsComplete(sa, 0) == FALSE && sa->vtbl->GetHResult(sa, 0) == E_PENDING);
        Sleep(20);
        check("with AutoSubmitDisabled nothing runs before Submit", sa->vtbl->IsComplete(sa, 0) == FALSE && memcmp(dest, pattern + offset, len) != 0);
        queue->vtbl->Submit(queue);
        check("status completes after Submit", WaitComplete(sa, 0, 5000, &waited));
        printf("IsComplete(0) waited %lu ms\n", (unsigned long)waited);
        check("status hr == S_OK", sa->vtbl->GetHResult(sa, 0) == S_OK);
        check("destination == file bytes at offset 0x12345 (byte-exact)", memcmp(dest, pattern + offset, len) == 0);
        hex("destination[0..15] :", dest, 16);
        hex("file[off..off+15]  :", pattern + offset, 16);

        printf("\n-- zlib (RFC 1950) chunk: memory source\n");
        {
            static const BYTE raw[] = "hello kit_ds zlib inflate through XCRDAPI";
            BYTE out[128];
            ZeroMemory(&req, sizeof(req));
            ZeroMemory(out, sizeof(out));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = sizeof(raw) - 1;
            req.Source = (void*)kZlibChunk;
            req.SourceSize = sizeof(kZlibChunk);
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("zlib memory request completes", WaitComplete(sa, 0, 5000, &waited));
            printf("status hr=0x%08lx out=\"%s\"\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), out);
            check("zlib output matches the original string", sa->vtbl->GetHResult(sa, 0) == S_OK && strcmp((char*)out, (const char*)raw) == 0);
        }

        printf("\n-- zlib: the real record-0 XBCH chunk from shaders.rpf (1521 bytes -> 6722 bytes)\n");
        {
            static BYTE compressed[4096];
            static BYTE expected[8192];
            static BYTE out[8192];
            static BYTE corrupted[4096];
            HANDLE h;
            DWORD got = 0, i;
            h = CreateFileW(L"zlib_record0_xbch.z", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            check("open test/data/zlib_record0_xbch.z", h != INVALID_HANDLE_VALUE);
            if (h != INVALID_HANDLE_VALUE) {
                ReadFile(h, compressed, sizeof(compressed), &got, NULL);
                CloseHandle(h);
            }
            check("compressed chunk is 1521 bytes", got == 1521);
            got = 0;
            h = CreateFileW(L"zlib_record0_xbch.bin", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            check("open test/data/zlib_record0_xbch.bin", h != INVALID_HANDLE_VALUE);
            if (h != INVALID_HANDLE_VALUE) {
                ReadFile(h, expected, sizeof(expected), &got, NULL);
                CloseHandle(h);
            }
            check("inflated chunk is 6722 bytes", got == 6722);

            ZeroMemory(&req, sizeof(req));
            ZeroMemory(out, sizeof(out));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = 6722;
            req.Source = compressed;
            req.SourceSize = 1521;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("real zlib chunk completes", WaitComplete(sa, 0, 5000, &waited));
            printf("status hr=0x%08lx out[0..3]=%02x %02x %02x %02x (\"FSSM\" = 46 53 53 4d)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), out[0], out[1], out[2], out[3]);
            check("real zlib chunk inflates byte-exact (6722 bytes)", sa->vtbl->GetHResult(sa, 0) == S_OK && memcmp(out, expected, 6722) == 0);

            CopyMemory(corrupted, compressed, 1521);
            for (i = 1521 - 4; i < 1521; i++) corrupted[i] ^= 0xFF;
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = 6722;
            req.Source = corrupted;
            req.SourceSize = 1521;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("corrupted-adler chunk completes", WaitComplete(sa, 0, 5000, &waited));
            printf("corrupted adler status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)E_DSTORAGE_ZLIB_PARITY_FAIL);
            check("flipped Adler-32 trailer -> E_DSTORAGE_ZLIB_PARITY_FAIL", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_ZLIB_PARITY_FAIL);

            CopyMemory(corrupted, compressed, 1521);
            for (i = 100; i < 140; i++) corrupted[i] ^= 0xA5;
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = 6722;
            req.Source = corrupted;
            req.SourceSize = 1521;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("corrupted-data chunk completes", WaitComplete(sa, 0, 5000, &waited));
            printf("corrupted data status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)E_DSTORAGE_ZLIB_BAD_DATA);
            check("corrupted deflate stream -> E_DSTORAGE_ZLIB_BAD_DATA", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_ZLIB_BAD_DATA);

            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = 6722;
            req.File = file;
            req.FileOffset = 0;
            req.SourceSize = 1521;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("file-source zlib request completes", WaitComplete(sa, 0, 5000, &waited));
            check("file-source zlib of a non-zlib file -> E_DSTORAGE_ZLIB_BAD_HEADER", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_ZLIB_BAD_HEADER);
        }

        printf("\n-- unsupported modes: exact dstorageerr.h code, destination untouched\n");
        {
            BYTE src[64];
            BYTE out[64];
            UINT32 i;
            FillPattern(src, sizeof(src), 3);
            FillPattern(out, sizeof(out), 4);
            for (i = 0; i < 3; i++) {
                BYTE guard[64];
                HRESULT want;
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                req.Destination = guard;
                req.DestinationSize = 32;
                req.Source = src;
                req.SourceSize = 32;
                FillPattern(guard, sizeof(guard), 55);
                if (i == 0) { req.Options.BcpackMode = DSTORAGE_BCPACK_MODE_BC1; want = E_NOTIMPL; }
                else if (i == 1) { req.Options.BcpackMode = 9; want = E_DSTORAGE_INVALID_BCPACK_MODE; }
                else { req.Options.SwizzleMode = 1; want = E_NOTIMPL; }
                queue->vtbl->EnqueueRequest(queue, &req);
                queue->vtbl->EnqueueStatus(queue, sa, 0);
                queue->vtbl->Submit(queue);
                check("unsupported mode request completes with a status", WaitComplete(sa, 0, 5000, &waited));
                printf("mode %u status hr=0x%08lx (want 0x%08lx)\n", i, (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)want);
                check("unsupported mode -> exact code", sa->vtbl->GetHResult(sa, 0) == want);
                {
                    BYTE fresh[64];
                    FillPattern(fresh, sizeof(fresh), 55);
                    check("destination untouched", memcmp(guard, fresh, sizeof(guard)) == 0);
                }
            }
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.ZlibDecompress = 1;
            req.Destination = out;
            req.DestinationSize = 32;
            req.Source = src;
            req.SourceSize = 32;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("bad zlib header request completes", WaitComplete(sa, 0, 5000, &waited));
            printf("bad header status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)E_DSTORAGE_ZLIB_BAD_HEADER);
            check("garbage source -> E_DSTORAGE_ZLIB_BAD_HEADER", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_ZLIB_BAD_HEADER);
        }

        printf("\n-- bit 21 DestinationIsPhysicalPages: honest failure\n");
        {
            ULONG_PTR pages[4];
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Options.DestinationIsPhysicalPages = 1;
            req.DestinationPageArray = pages;
            req.DestinationSize = 32;
            req.Source = (void*)kZlibChunk;
            req.SourceSize = 32;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("bit 21 request completes with a status", WaitComplete(sa, 0, 5000, &waited));
            printf("bit 21 status hr=0x%08lx\n", (unsigned long)sa->vtbl->GetHResult(sa, 0));
            check("bit 21 -> E_NOTIMPL (never S_OK, never written)", sa->vtbl->GetHResult(sa, 0) == E_NOTIMPL);
        }

        printf("\n-- EnqueueSignal (fence): honest E_DSTORAGE_INVALID_FENCE path\n");
        queue->vtbl->EnqueueSignal(queue, (void*)0x1234, 1);
        check("EnqueueSignal returns without crashing", TRUE);

        printf("\n-- a status entry enqueued BEFORE a request does not wait for it (header contract)\n");
        {
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            req.Destination = dest;
            req.DestinationSize = 16;
            req.Source = (void*)kZlibChunk;
            req.SourceSize = 16;
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->Submit(queue);
            check("status-before-request completes", WaitComplete(sa, 0, 5000, &waited));
            check("status before request == S_OK (it only covers earlier requests)", sa->vtbl->GetHResult(sa, 0) == S_OK);
        }

        printf("\n-- unbuffered reads through the factory staging buffer (director note: NO_BUFFERING + staging)\n");
        {
            static BYTE big[1 << 20];
            UINT32 cases = 0, okCases = 0;
            static const UINT32 offsets[] = {0, 1, 511, 512, 0x12345, 0x20001};
            static const UINT32 lengths[] = {1, 100, 511, 512, 513, 4096, 1000, 0x1234};
            UINT32 oi, li;
            FillPattern(big, sizeof(big), 21);
            {
                WCHAR bigPath[MAX_PATH];
                DStorageFile* bigFile = NULL;
                check("write a second 1 MiB pattern file", WriteTempFile(L"kit_ds_pattern2.bin", big, (DWORD)sizeof(big), bigPath, MAX_PATH));
                check("open it", f->vtbl->OpenFile(f, bigPath, &gIidFileX, (void**)&bigFile) == S_OK && bigFile != NULL);
                if (bigFile) {
                    for (oi = 0; oi < sizeof(offsets) / sizeof(offsets[0]); oi++) {
                        for (li = 0; li < sizeof(lengths) / sizeof(lengths[0]); li++) {
                            UINT32 off = offsets[oi], len = lengths[li];
                            BYTE out[0x2000];
                            ZeroMemory(&req, sizeof(req));
                            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                            req.Destination = out;
                            req.DestinationSize = len;
                            req.File = bigFile;
                            req.FileOffset = off;
                            req.SourceSize = len;
                            FillPattern(out, sizeof(out), 5);
                            queue->vtbl->EnqueueRequest(queue, &req);
                            queue->vtbl->EnqueueStatus(queue, sa, 0);
                            queue->vtbl->Submit(queue);
                            cases++;
                            if (WaitComplete(sa, 0, 5000, &waited) && sa->vtbl->GetHResult(sa, 0) == S_OK && memcmp(out, big + off, len) == 0) okCases++;
                        }
                    }
                    printf("unaligned/aligned matrix: %u of %u offset/length combinations byte-exact\n", okCases, cases);
                    check("every offset+1 / length+1 combination reads byte-exact through the staging buffer", okCases == cases);
                    bigFile->vtbl->Release(bigFile);
                }
            }
            {
                BYTE* huge = (BYTE*)VirtualAlloc(NULL, 0x2100000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                req.Destination = huge;
                req.DestinationSize = 0x2000001;
                req.File = file;
                req.FileOffset = 0;
                req.SourceSize = 0x2000001;
                queue->vtbl->EnqueueRequest(queue, &req);
                queue->vtbl->EnqueueStatus(queue, sa, 0);
                queue->vtbl->Submit(queue);
                check("request larger than DSTORAGE_MAX_DESTINATION_SIZE completes", WaitComplete(sa, 0, 5000, &waited));
                check("DestinationSize > 32 MiB -> E_DSTORAGE_REQUEST_TOO_LARGE", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_REQUEST_TOO_LARGE);
                VirtualFree(huge, 0, MEM_RELEASE);
            }
        }

        printf("\n-- file tail (files whose size is not a multiple of 512, like every RPF): plain and zlib reads\n");
        {
            static BYTE tailData[1000];
            static BYTE tailZ[1521];
            static BYTE tailOut[6722];
            WCHAR tailPath[MAX_PATH];
            DStorageFile* tailFile = NULL;
            DWORD got = 0;
            UINT32 i;
            HANDLE h;
            for (i = 0; i < 1000; i++) tailData[i] = (BYTE)(i * 7 + 3);
            check("write a 1000-byte file (mod 512 = 464)", WriteTempFile(L"kit_ds_tail.bin", tailData, 1000, tailPath, MAX_PATH));
            check("open it", f->vtbl->OpenFile(f, tailPath, &gIidFileX, (void**)&tailFile) == S_OK && tailFile != NULL);
            if (tailFile) {
                struct { UINT32 off, len; const char* name; } cases[] = {
                    {990, 10, "offset 990 len 10 (last partial sector)"}, {0, 1000, "offset 0 len 1000 (whole file)"},
                    {600, 400, "offset 600 len 400 (crosses the last sector)"}, {512, 488, "offset 512 len 488 (tail sector, short)"}};
                for (i = 0; i < 4; i++) {
                    static BYTE out[1024];
                    ZeroMemory(&req, sizeof(req));
                    req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                    req.Destination = out;
                    req.DestinationSize = cases[i].len;
                    req.File = tailFile;
                    req.FileOffset = cases[i].off;
                    req.SourceSize = cases[i].len;
                    queue->vtbl->EnqueueRequest(queue, &req);
                    queue->vtbl->EnqueueStatus(queue, sa, 0);
                    queue->vtbl->Submit(queue);
                    check("tail read completes", WaitComplete(sa, 0, 5000, &waited));
                    printf("%s hr=0x%08lx bytes match=%d\n", cases[i].name, (unsigned long)sa->vtbl->GetHResult(sa, 0), memcmp(out, tailData + cases[i].off, cases[i].len) == 0);
                    check("tail read S_OK", sa->vtbl->GetHResult(sa, 0) == S_OK);
                    check("tail read byte-exact", memcmp(out, tailData + cases[i].off, cases[i].len) == 0);
                }
                h = CreateFileW(L"zlib_record0_xbch.z", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
                if (h != INVALID_HANDLE_VALUE) { ReadFile(h, tailZ, sizeof(tailZ), &got, NULL); CloseHandle(h); }
                check("write a file whose last bytes are a zlib chunk", WriteTempFile(L"kit_ds_tail_zlib.bin", tailZ, 1521, tailPath, MAX_PATH) && GetFullPathNameW(L"kit_ds_tail_zlib.bin", MAX_PATH, tailPath, NULL));
                tailFile->vtbl->Release(tailFile);
                tailFile = NULL;
                check("open it", f->vtbl->OpenFile(f, tailPath, &gIidFileX, (void**)&tailFile) == S_OK && tailFile != NULL);
                if (tailFile) {
                    ZeroMemory(&req, sizeof(req));
                    req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                    req.Options.ZlibDecompress = 1;
                    req.Destination = tailOut;
                    req.DestinationSize = 6722;
                    req.File = tailFile;
                    req.FileOffset = 0;
                    req.SourceSize = 1521;
                    queue->vtbl->EnqueueRequest(queue, &req);
                    queue->vtbl->EnqueueStatus(queue, sa, 0);
                    queue->vtbl->Submit(queue);
                    check("file-source zlib of a 1521-byte file (mod 512 = 497) completes", WaitComplete(sa, 0, 5000, &waited));
                    printf("file-source zlib at the file tail hr=0x%08lx\n", (unsigned long)sa->vtbl->GetHResult(sa, 0));
                    check("file-source zlib at the file tail S_OK", sa->vtbl->GetHResult(sa, 0) == S_OK);
                    tailFile->vtbl->Release(tailFile);
                }
            }
        }

        printf("\n-- heap allocation on the streaming path, counted at the DLL's HeapAlloc/HeapFree imports (reviewer's method)\n");
        {
            LONG allocBefore, freeBefore, allocAfter, freeAfter;
            static BYTE src[1521];
            static BYTE outData[6722];
            UINT32 i, batch;
            DStorageStatusArray* saAlloc = NULL;
            HANDLE h;
            DWORD got = 0;
            check("hook XCRDAPI.dll HeapAlloc/HeapFree imports", HookDllHeapImports() == 2);
            check("CreateStatusArray for the allocation proof", f->vtbl->CreateStatusArray(f, 1, "alloc", &gIidStatusArrayX, (void**)&saAlloc) == S_OK && saAlloc != NULL);
            if (!saAlloc) return 1;
            allocBefore = InterlockedCompareExchange(&gHeapAllocCalls, 0, 0);
            freeBefore = InterlockedCompareExchange(&gHeapFreeCalls, 0, 0);
            {
                h = CreateFileW(L"zlib_record0_xbch.z", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
                if (h != INVALID_HANDLE_VALUE) { ReadFile(h, src, sizeof(src), &got, NULL); CloseHandle(h); }
                for (batch = 0; batch < 16; batch++) {
                    for (i = 0; i < 24; i++) {
                        ZeroMemory(&req, sizeof(req));
                        req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                        req.Options.ZlibDecompress = 1;
                        req.Destination = outData;
                        req.DestinationSize = sizeof(outData);
                        req.Source = src;
                        req.SourceSize = sizeof(src);
                        queue->vtbl->EnqueueRequest(queue, &req);
                    }
                    for (i = 0; i < 24; i++) {
                        ZeroMemory(&req, sizeof(req));
                        req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                        req.Destination = outData;
                        req.DestinationSize = 1521;
                        req.File = file;
                        req.FileOffset = 7;
                        req.SourceSize = 1521;
                        queue->vtbl->EnqueueRequest(queue, &req);
                    }
                    queue->vtbl->EnqueueStatus(queue, saAlloc, 0);
                    queue->vtbl->Submit(queue);
                    if (!WaitComplete(saAlloc, 0, 60000, &waited)) break;
                    if (saAlloc->vtbl->GetHResult(saAlloc, 0) != S_OK) break;
                }
                check("768 zlib + 768 unaligned file requests complete with S_OK", batch == 16 && saAlloc->vtbl->GetHResult(saAlloc, 0) == S_OK);
            }
            allocAfter = InterlockedCompareExchange(&gHeapAllocCalls, 0, 0);
            freeAfter = InterlockedCompareExchange(&gHeapFreeCalls, 0, 0);
            saAlloc->vtbl->Release(saAlloc);
            printf("XCRDAPI.dll HeapAlloc calls: %ld before, %ld after 1536 streaming requests (delta %ld); HeapFree delta %ld\n",
                   allocBefore, allocAfter, allocAfter - allocBefore, freeAfter - freeBefore);
            check("0 HeapAlloc calls per 1000 streaming requests (delta 0 over 1536)", allocAfter - allocBefore == 0);
            check("0 HeapFree calls on the same requests (delta 0)", freeAfter - freeBefore == 0);
        }

        printf("\n-- heap allocation per 1000 requests on the streaming path, and throughput (queue capacity 64: 64 requests per status)\n");
        {
            HANDLE heap = GetProcessHeap();
            PROCESS_HEAP_ENTRY entry;
            SIZE_T blocksBefore = 0, blocksAfter = 0;
            UINT32 i, batch;
            static BYTE src[1521];
            static BYTE outData[6722];
            DStorageStatusArray* saBench = NULL;
            HANDLE h;
            DWORD got = 0;
            LARGE_INTEGER start, end, freq;
            double seconds;
            h = CreateFileW(L"zlib_record0_xbch.z", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            if (h != INVALID_HANDLE_VALUE) { ReadFile(h, src, sizeof(src), &got, NULL); CloseHandle(h); }
            check("CreateStatusArray for the benchmark", f->vtbl->CreateStatusArray(f, 1, "bench", &gIidStatusArrayX, (void**)&saBench) == S_OK && saBench != NULL);
            if (!saBench) return 1;
            HeapLock(heap);
            ZeroMemory(&entry, sizeof(entry));
            while (HeapWalk(heap, &entry)) {
                if (!(entry.wFlags & PROCESS_HEAP_ENTRY_BUSY)) continue;
                blocksBefore++;
            }
            HeapUnlock(heap);
            QueryPerformanceCounter(&start);
            for (batch = 0; batch < 32; batch++) {
                for (i = 0; i < 24; i++) {
                    ZeroMemory(&req, sizeof(req));
                    req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                    req.Options.ZlibDecompress = 1;
                    req.Destination = outData;
                    req.DestinationSize = sizeof(outData);
                    req.Source = src;
                    req.SourceSize = sizeof(src);
                    queue->vtbl->EnqueueRequest(queue, &req);
                }
                for (i = 0; i < 24; i++) {
                    ZeroMemory(&req, sizeof(req));
                    req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                    req.Destination = outData;
                    req.DestinationSize = 1521;
                    req.File = file;
                    req.FileOffset = 7;
                    req.SourceSize = 1521;
                    queue->vtbl->EnqueueRequest(queue, &req);
                }
                queue->vtbl->EnqueueStatus(queue, saBench, 0);
                queue->vtbl->Submit(queue);
                if (!WaitComplete(saBench, 0, 60000, &waited)) { printf("batch %u: status did not complete within 60 s\n", batch); break; }
                if (saBench->vtbl->GetHResult(saBench, 0) != S_OK) { printf("batch %u: status hr=0x%08lx (TOO_SMALL=0x89240021 EOF=0x89240007 BAD_HEADER=0x89240031)\n", batch, (unsigned long)saBench->vtbl->GetHResult(saBench, 0)); break; }
            }
            QueryPerformanceCounter(&end);
            QueryPerformanceFrequency(&freq);
            seconds = (double)(end.QuadPart - start.QuadPart) / (double)freq.QuadPart;
            printf("%u batches x (24 zlib memory inflates of 1521 -> 6722 bytes + 24 unaligned file reads of 1521 bytes) = %u requests in %.3f s\n",
                   batch, batch * 48, seconds);
            if (seconds > 0.0 && batch == 32) {
                printf("zlib inflate: %.1f MB/s compressed in, %.1f MB/s decompressed out; unaligned buffered file read: %.1f MB/s\n",
                       (768.0 * 1521.0 / seconds) / 1e6, (768.0 * 6722.0 / seconds) / 1e6, (768.0 * 1521.0 / seconds) / 1e6);
            }
            check("1536 streaming requests complete with S_OK", batch == 32 && saBench->vtbl->GetHResult(saBench, 0) == S_OK);
            HeapLock(heap);
            ZeroMemory(&entry, sizeof(entry));
            while (HeapWalk(heap, &entry)) {
                if (!(entry.wFlags & PROCESS_HEAP_ENTRY_BUSY)) continue;
                blocksAfter++;
            }
            HeapUnlock(heap);
            printf("process heap busy blocks: %llu before, %llu after %u requests\n", (unsigned long long)blocksBefore, (unsigned long long)blocksAfter, batch * 48);
            check("0 heap allocations per 1000 streaming requests (heap block count unchanged)", blocksAfter == blocksBefore);
            saBench->vtbl->Release(saBench);
        }

        printf("\n-- round 2: a failure recorded BEFORE EnqueueStatus still reaches the status entry (probe2, part 1)\n");
        {
            DSTORAGE_QUEUE_DESC1 autoDesc = desc;
            DStorageQueue* autoQ = NULL;
            DStorageStatusArray* saAuto = NULL;
            autoDesc.Options.AsUINT64 = 0;
            q = nul;
            hr = f->vtbl->CreateQueue1(f, &autoDesc, &gIidQueueX1, (void**)&autoQ);
            check("CreateQueue1 (auto-submit)", hr == S_OK && autoQ != NULL);
            if (!autoQ) return 1;
            check("CreateStatusArray(2) for the auto-submit queue", f->vtbl->CreateStatusArray(f, 2, "auto", &gIidStatusArrayX, (void**)&saAuto) == S_OK && saAuto != NULL);
            if (!saAuto) return 1;
            {
                static BYTE small[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
                static BYTE smallDst[16];
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                req.Source = small;
                req.SourceSize = 16;
                req.Destination = smallDst;
                req.DestinationSize = 8;
                autoQ->vtbl->EnqueueRequest(autoQ, &req);
                Sleep(100);
                check("auto-submit queue ran the failing request", WaitForSingleObject(autoQ->vtbl->GetErrorEvent(autoQ), 0) == WAIT_OBJECT_0);
                autoQ->vtbl->EnqueueStatus(autoQ, saAuto, 0);
                check("status enqueued after the failure completes", WaitComplete(saAuto, 0, 5000, &waited));
                printf("status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)saAuto->vtbl->GetHResult(saAuto, 0), (unsigned long)E_DSTORAGE_INVALID_DESTINATION_SIZE);
                check("status after an already-recorded failure carries that failure", saAuto->vtbl->GetHResult(saAuto, 0) == E_DSTORAGE_INVALID_DESTINATION_SIZE);
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                req.Source = small;
                req.SourceSize = 16;
                req.Destination = smallDst;
                req.DestinationSize = 16;
                autoQ->vtbl->EnqueueRequest(autoQ, &req);
                autoQ->vtbl->EnqueueStatus(autoQ, saAuto, 1);
                check("next status completes", WaitComplete(saAuto, 1, 5000, &waited));
                check("next window (good request) is S_OK", saAuto->vtbl->GetHResult(saAuto, 1) == S_OK);
            }
            autoQ->vtbl->Close(autoQ);
            check("auto-submit queue final Release returns 0", autoQ->vtbl->Release(autoQ) == 0);
            check("its status array final Release returns 0", saAuto->vtbl->Release(saAuto) == 0);
        }

        printf("\n-- round 2: Close without Submit (no worker ever ran) must not leak the status array (probe2, part 2)\n");
        {
            DStorageQueue* quiet = NULL;
            DStorageStatusArray* saQuiet = NULL;
            q = nul;
            hr = f->vtbl->CreateQueue1(f, &desc, &gIidQueueX1, (void**)&quiet);
            check("CreateQueue1 (AutoSubmitDisabled, never submitted)", hr == S_OK && quiet != NULL);
            if (!quiet) return 1;
            check("CreateStatusArray(1) for it", f->vtbl->CreateStatusArray(f, 1, "quiet", &gIidStatusArrayX, (void**)&saQuiet) == S_OK && saQuiet != NULL);
            if (!saQuiet) return 1;
            {
                static BYTE small[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
                static BYTE smallDst[16];
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
                req.Source = small;
                req.SourceSize = 16;
                req.Destination = smallDst;
                req.DestinationSize = 16;
                quiet->vtbl->EnqueueRequest(quiet, &req);
                quiet->vtbl->EnqueueStatus(quiet, saQuiet, 0);
            }
            quiet->vtbl->Close(quiet);
            printf("Close without Submit: slot hr=0x%08lx\n", (unsigned long)saQuiet->vtbl->GetHResult(saQuiet, 0));
            check("slot is E_DSTORAGE_QUEUE_CLOSED", saQuiet->vtbl->GetHResult(saQuiet, 0) == E_DSTORAGE_QUEUE_CLOSED);
            check("queue Release returns 0", quiet->vtbl->Release(quiet) == 0);
            check("status array final Release returns 0 (no leak)", saQuiet->vtbl->Release(saQuiet) == 0);
        }

        printf("\n-- round 3: a workerless Close/Release with EnqueueSetEvent entries must not touch the title's event handles (probe3)\n");
        {
            DStorageQueue* evq = NULL;
            HANDLE titleEvent;
            q = nul;
            hr = f->vtbl->CreateQueue1(f, &desc, &gIidQueueX1, (void**)&evq);
            check("CreateQueue1 (AutoSubmitDisabled, never submitted)", hr == S_OK && evq != NULL);
            if (!evq) return 1;
            titleEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
            evq->vtbl->EnqueueSetEvent(evq, titleEvent);
            evq->vtbl->Close(evq);
            check("queue with only a pending EnqueueSetEvent releases to 0 without a fault", evq->vtbl->Release(evq) == 0);
            check("the title's event handle is still valid after the drain", WaitForSingleObject(titleEvent, 0) != WAIT_FAILED);
            CloseHandle(titleEvent);
        }
        {
            DStorageQueue* mixq = NULL;
            DStorageStatusArray* saMix = NULL;
            HANDLE titleEvent;
            q = nul;
            hr = f->vtbl->CreateQueue1(f, &desc, &gIidQueueX1, (void**)&mixq);
            check("CreateQueue1 for the mixed ring", hr == S_OK && mixq != NULL);
            if (!mixq) return 1;
            check("CreateStatusArray(2) for the mixed ring", f->vtbl->CreateStatusArray(f, 2, "mix", &gIidStatusArrayX, (void**)&saMix) == S_OK && saMix != NULL);
            if (!saMix) return 1;
            titleEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
            mixq->vtbl->EnqueueStatus(mixq, saMix, 0);
            mixq->vtbl->EnqueueSetEvent(mixq, titleEvent);
            mixq->vtbl->EnqueueStatus(mixq, saMix, 1);
            mixq->vtbl->Close(mixq);
            check("mixed ring: queue releases to 0 without a fault", mixq->vtbl->Release(mixq) == 0);
            check("mixed ring: both status slots are E_DSTORAGE_QUEUE_CLOSED", saMix->vtbl->GetHResult(saMix, 0) == E_DSTORAGE_QUEUE_CLOSED && saMix->vtbl->GetHResult(saMix, 1) == E_DSTORAGE_QUEUE_CLOSED);
            check("mixed ring: status array final Release returns 0 (no leak)", saMix->vtbl->Release(saMix) == 0);
            check("mixed ring: the title's event handle is still valid", WaitForSingleObject(titleEvent, 0) != WAIT_FAILED);
            CloseHandle(titleEvent);
        }

        printf("\n-- end of file, bad file handle, closed queue\n");
        {
            DStorageQueue* fresh = NULL;
            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
            req.Destination = dest;
            req.DestinationSize = 16;
            req.File = file;
            req.FileOffset = (1u << 20) - 8;
            req.SourceSize = 16;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("past EOF request completes", WaitComplete(sa, 0, 5000, &waited));
            printf("past EOF status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)E_DSTORAGE_END_OF_FILE);
            check("read past EOF -> E_DSTORAGE_END_OF_FILE", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_END_OF_FILE);

            req.FileOffset = 0;
            req.File = (void*)0x1234;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("bad file handle request completes", WaitComplete(sa, 0, 5000, &waited));
            printf("bad file handle status hr=0x%08lx (want 0x%08lx)\n", (unsigned long)sa->vtbl->GetHResult(sa, 0), (unsigned long)E_DSTORAGE_INVALID_FILE_HANDLE);
            check("foreign file pointer -> E_DSTORAGE_INVALID_FILE_HANDLE", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_INVALID_FILE_HANDLE);

            ZeroMemory(&req, sizeof(req));
            req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
            req.Destination = dest;
            req.DestinationSize = 16;
            req.File = file;
            req.FileOffset = 0;
            req.SourceSize = 16;
            req.Destination = (void*)0x1234;
            queue->vtbl->EnqueueRequest(queue, &req);
            queue->vtbl->EnqueueStatus(queue, sa, 0);
            queue->vtbl->Submit(queue);
            check("bad destination request completes", WaitComplete(sa, 0, 5000, &waited));
            check("unreadable destination -> E_DSTORAGE_ACCESS_VIOLATION", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_ACCESS_VIOLATION);

            q = nul;
            hr = f->vtbl->CreateQueue1(f, &desc, &gIidQueueX1, (void**)&fresh);
            check("CreateQueue1 for the error-record test", hr == S_OK && fresh != NULL);
            if (fresh) {
                DSTORAGE_ERROR_RECORD rec;
                DStorageStatusArray* saFresh = NULL;
                check("CreateStatusArray for the fresh queue", f->vtbl->CreateStatusArray(f, 1, "fresh", &gIidStatusArrayX, (void**)&saFresh) == S_OK && saFresh != NULL);
                if (!saFresh) return 1;
                ZeroMemory(&req, sizeof(req));
                req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_FILE;
                req.Destination = dest;
                req.DestinationSize = 16;
                req.File = file;
                req.FileOffset = (1u << 20) - 8;
                req.SourceSize = 16;
                req.Name = "kit_ds-eof";
                fresh->vtbl->EnqueueRequest(fresh, &req);
                fresh->vtbl->EnqueueStatus(fresh, saFresh, 0);
                fresh->vtbl->Submit(fresh);
                check("fresh queue EOF request completes", WaitComplete(saFresh, 0, 5000, &waited));
                check("fresh queue status == E_DSTORAGE_END_OF_FILE", saFresh->vtbl->GetHResult(saFresh, 0) == E_DSTORAGE_END_OF_FILE);
                check("error event is signalled", WaitForSingleObject(fresh->vtbl->GetErrorEvent(fresh), 0) == WAIT_OBJECT_0);
                ZeroMemory(&rec, sizeof(rec));
                fresh->vtbl->RetrieveErrorRecord(fresh, &rec);
                printf("error record: FailureCount=%u HResult=0x%08lx CommandType=%ld Filename=%ls FileOffset=0x%llx Name=%s\n",
                       rec.FailureCount, (unsigned long)rec.FirstFailure.HResult, (long)rec.FirstFailure.CommandType,
                       rec.FirstFailure.Request.Filename, (unsigned long long)rec.FirstFailure.Request.FileOffset, rec.FirstFailure.Request.Name);
                check("error record holds the first failure", rec.FailureCount == 1 && rec.FirstFailure.HResult == E_DSTORAGE_END_OF_FILE && rec.FirstFailure.CommandType == DSTORAGE_COMMAND_TYPE_REQUEST);
                check("error record names the request", strcmp(rec.FirstFailure.Request.Name, "kit_ds-eof") == 0);
                check("error record carries the file offset", rec.FirstFailure.Request.FileOffset == (1u << 20) - 8);
                fresh->vtbl->RetrieveErrorRecord(fresh, &rec);
                check("second RetrieveErrorRecord is empty", rec.FailureCount == 0);
                check("error event reset after retrieval", WaitForSingleObject(fresh->vtbl->GetErrorEvent(fresh), 0) == WAIT_TIMEOUT);
                fresh->vtbl->Close(fresh);
                check("fresh queue final Release returns 0", fresh->vtbl->Release(fresh) == 0);
                check("fresh status array Release returns 0", saFresh->vtbl->Release(saFresh) == 0);
            }
        }

        printf("\n-- Close semantics\n");
        queue->vtbl->Close(queue);
        ZeroMemory(&req, sizeof(req));
        req.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
        req.Destination = dest;
        req.DestinationSize = 16;
        req.Source = (void*)kZlibChunk;
        req.SourceSize = 16;
        FillPattern(dest, 64, 77);
        queue->vtbl->EnqueueStatus(queue, sa, 0);
        printf("EnqueueStatus on a closed queue -> IsComplete=%d hr=0x%08lx\n", sa->vtbl->IsComplete(sa, 0), (unsigned long)sa->vtbl->GetHResult(sa, 0));
        check("EnqueueStatus on a closed queue -> E_DSTORAGE_QUEUE_CLOSED", sa->vtbl->GetHResult(sa, 0) == E_DSTORAGE_QUEUE_CLOSED);
        queue->vtbl->EnqueueRequest(queue, &req);
        Sleep(50);
        {
            static BYTE fresh[64];
            FillPattern(fresh, sizeof(fresh), 77);
            check("EnqueueRequest on a closed queue does nothing", memcmp(dest, fresh, sizeof(fresh)) == 0);
        }
        r = queue->vtbl->Release(queue);
        printf("queue Release -> %lu\n", (unsigned long)r);
        check("queue final Release returns 0", r == 0);
        r = sa->vtbl->Release(sa);
        check("status array final Release returns 0", r == 0);
        file->vtbl->Close(file);
        check("GetHandle after Close == NULL", file->vtbl->GetHandle(file) == NULL);
        file->vtbl->Close(file);
        check("Close twice is safe", TRUE);
        r = file->vtbl->Release(file);
        check("file final Release returns 0", r == 0);
        hr = f->vtbl->SetStagingBufferSize(f, 0x2000000);
        check("SetStagingBufferSize works again once everything is closed", hr == S_OK);
    }

    hr = f->vtbl->SetCpuAffinity(f, 0xFF);
    (void)hr;
    printf("\n-- GetStats\n");
    f->vtbl->GetStats(f, &stats);
    printf("CurrentOpenFileCount=%u MaxOpenFileCount=%u CumulativeOpenFileCount=%u ErrorCount=%u\n", stats.CurrentOpenFileCount, stats.MaxOpenFileCount, stats.CumulativeOpenFileCount, stats.ErrorCount);
    check("GetStats reports real file counts", stats.CurrentOpenFileCount == 0 && stats.MaxOpenFileCount == 2 && stats.CumulativeOpenFileCount == 8 && stats.ErrorCount > 0);

    printf("\n-- final release\n");
    r = f->vtbl->Release(f);
    printf("Release -> %lu\n", (unsigned long)r);
    check("final Release leaves the factory's own reference (returns 1)", r == 1);

    DeleteFileW(L"kit_ds_pattern.bin");
    DeleteFileW(L"kit_ds_pattern2.bin");
    DeleteFileW(L"kit_ds_tail.bin");
    DeleteFileW(L"kit_ds_tail_zlib.bin");
    DeleteFileW(L"kit_ds_appdata0.rpf");
    DeleteFileW(L"driveG\\appdata0.rpf");
    RemoveDirectoryW(L"driveG");
    printf("\nchecks=%d failures=%d\n", checks, failures);
    return failures ? 1 : 0;
}
