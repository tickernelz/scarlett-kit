#include "storage_dstorage_types.h"

typedef struct DStorageFactory DStorageFactory;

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

struct DStorageFactory {
    const DStorageFactoryVtbl* vtbl;
    volatile LONG refs;
};

static const IID gIidIUnknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID gIidFactoryX = {0xfb3b54ac, 0xbf82, 0x463a, {0xb7, 0x77, 0x73, 0x19, 0x58, 0x37, 0x86, 0x4d}};
static const IID gIidFactoryX1 = {0xc74c2a5b, 0x1e43, 0x46a5, {0xa2, 0x24, 0x91, 0x16, 0x35, 0x8e, 0x11, 0x18}};
static const IID gIidFactoryX2 = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};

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
    ULONG refs = (ULONG)InterlockedDecrement(&self->refs);
    if (refs == 0) HeapFree(GetProcessHeap(), 0, self);
    return refs;
}

static void FactoryNotSupported(const char* method)
{
    char line[128];
    int n = wsprintfA(line, "scarlett-kit: IDStorageFactoryX::%s is not implemented on PC\n", method);
    OutputDebugStringA(line);
    (void)n;
}

static HRESULT WINAPI FactoryCreateQueue(DStorageFactory* self, const DSTORAGE_QUEUE_DESC* desc, REFIID riid, void** ppv)
{
    (void)self; (void)desc; (void)riid;
    if (ppv) *ppv = NULL;
    FactoryNotSupported("CreateQueue");
    return E_NOTIMPL;
}

static HRESULT WINAPI FactoryOpenFile(DStorageFactory* self, const WCHAR* path, REFIID riid, void** ppv)
{
    (void)self; (void)path; (void)riid;
    if (ppv) *ppv = NULL;
    FactoryNotSupported("OpenFile");
    return E_NOTIMPL;
}

static HRESULT WINAPI FactoryCreateStatusArray(DStorageFactory* self, UINT32 capacity, const CHAR* name, REFIID riid, void** ppv)
{
    (void)self; (void)capacity; (void)name; (void)riid;
    if (ppv) *ppv = NULL;
    FactoryNotSupported("CreateStatusArray");
    return E_NOTIMPL;
}

static HRESULT WINAPI FactorySetCpuAffinity(DStorageFactory* self, UINT64 affinity)
{
    (void)self; (void)affinity;
    FactoryNotSupported("SetCpuAffinity");
    return E_NOTIMPL;
}

static void WINAPI FactorySetDebugFlags(DStorageFactory* self, UINT32 flags)
{
    (void)self; (void)flags;
}

static HRESULT WINAPI FactorySetStagingBufferSize(DStorageFactory* self, UINT32 size)
{
    (void)self; (void)size;
    FactoryNotSupported("SetStagingBufferSize");
    return E_NOTIMPL;
}

static void WINAPI FactoryGetStats(DStorageFactory* self, DSTORAGE_STATS* stats)
{
    (void)self;
    if (stats) ZeroMemory(stats, sizeof(DSTORAGE_STATS));
}

static HRESULT WINAPI FactoryCreateQueue1(DStorageFactory* self, const DSTORAGE_QUEUE_DESC1* desc, REFIID riid, void** ppv)
{
    (void)self; (void)desc; (void)riid;
    if (ppv) *ppv = NULL;
    FactoryNotSupported("CreateQueue1");
    return E_NOTIMPL;
}

static const DStorageFactoryVtbl gFactoryVtbl = {
    FactoryQueryInterface, FactoryAddRef, FactoryRelease,
    FactoryCreateQueue, FactoryOpenFile, FactoryCreateStatusArray, FactorySetCpuAffinity,
    FactorySetDebugFlags, FactorySetStagingBufferSize, FactoryGetStats, FactoryCreateQueue1
};

HRESULT WINAPI DStorageGetFactory(REFIID riid, void** ppv)
{
    DStorageFactory* factory;
    void* probed;
    HRESULT hr;

    if (!ppv) return E_POINTER;
    *ppv = NULL;

    factory = (DStorageFactory*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DStorageFactory));
    if (!factory) return E_OUTOFMEMORY;
    factory->vtbl = &gFactoryVtbl;
    factory->refs = 1;

    hr = FactoryQueryInterface(factory, riid, &probed);
    if (FAILED(hr)) {
        FactoryRelease(factory);
        OutputDebugStringA("scarlett-kit: DStorageGetFactory asked for an interface this kit does not expose\n");
        return hr;
    }
    FactoryRelease(factory);
    *ppv = probed;
    return S_OK;
}
