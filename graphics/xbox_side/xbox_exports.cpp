#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <tlhelp32.h>
#include <stddef.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"
#include "../neutral/neutral.h"
#include "../neutral/neutral_api.h"
#include "xbox_objects.h"
#include "sk_fast_wait.h"
#include "../pc_side/sk_dxil.h"

#include "generated/sk_device11_table.inc"

extern void sk_xbox_api_set(sk_pc_api* api);
extern void* sk_alloc_device(size_t object_bytes, sk_pc_object* pc);
extern void sk_xbox_log(const char* message);
extern "C" void sk_ring_install(void);

#define SK_DEVICE_FORCE_OUT_OF_LINE 1

struct sk_blob_object
{
    ID3D10Blob base;
    sk_pc_object* pc;
    volatile LONG refs;
};

typedef ULONGLONG(*sk_pfn_arena_base)(void);
typedef ULONGLONG(*sk_pfn_arena_size)(void);

static sk_pc_api* sk_api;

extern "C" {

static HRESULT D3DAPI sk_blob_QueryInterface(IGraphicsUnknown* self, REFIID riid, void** out)
{
    if (!out)
        return E_POINTER;
    (*out) = nullptr;
    if (!IsEqualGUID(riid, IID_ID3D10Blob) && !IsEqualGUID(riid, IID_IGraphicsUnknown))
        return E_NOINTERFACE;
    InterlockedIncrement(&CONTAINING_RECORD(self, sk_blob_object, base)->refs);
    (*out) = CONTAINING_RECORD(self, sk_blob_object, base);
    return S_OK;
}

static ULONG D3DAPI sk_blob_AddRef(IGraphicsUnknown* self)
{
    return (ULONG)InterlockedIncrement(&CONTAINING_RECORD(self, sk_blob_object, base)->refs);
}

static ULONG D3DAPI sk_blob_Release(IGraphicsUnknown* self)
{
    sk_blob_object* b = CONTAINING_RECORD(self, sk_blob_object, base);
    ULONG r = (ULONG)InterlockedDecrement(&b->refs);
    if (r == 0)
    {
        if (b->pc)
            sk_api->object_release(b->pc);
        HeapFree(GetProcessHeap(), 0, b);
    }
    return r;
}

static LPVOID D3DAPI sk_blob_GetBufferPointer(ID3D10Blob* self)
{
    return self->m_pBuffer;
}

static SIZE_T D3DAPI sk_blob_GetBufferSize(ID3D10Blob* self)
{
    return self->m_SizeInBytes;
}

}

static const D3D10Blob_Function_Table sk_blob_table = {
    { sk_blob_QueryInterface, sk_blob_AddRef, sk_blob_Release },
    sk_blob_GetBufferPointer,
    sk_blob_GetBufferSize,
};

static ID3D10Blob* sk_wrap_pc_blob(sk_pc_object* pc_blob)
{
    if (!pc_blob)
        return nullptr;
    sk_blob_object* b = static_cast<sk_blob_object*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(sk_blob_object)));
    if (!b)
    {
        sk_api->object_release(pc_blob);
        return nullptr;
    }
    b->refs = 1;
    b->pc = pc_blob;
    b->base.m_pFunction = reinterpret_cast<GraphicsUnknown_Function_Table*>(const_cast<D3D10Blob_Function_Table*>(&sk_blob_table));
    b->base.m_pBuffer = sk_api->blob_get_buffer(pc_blob);
    b->base.m_SizeInBytes = sk_api->blob_get_size(pc_blob);
    return &b->base;
}

extern "C" {

__declspec(dllexport) HRESULT D3DAPI D3D12XboxCreateDevice(IGraphicsUnknown* pAdapter, const D3D12XBOX_CREATE_DEVICE_PARAMETERS* pParameters, REFIID riid, void** ppDevice)
{
    if (!ppDevice)
        return E_POINTER;
    (*ppDevice) = nullptr;
    if (pAdapter)
    {
        sk_xbox_log("D3D12XboxCreateDevice: a non-null adapter is not supported");
        return E_NOTIMPL;
    }
    if (!pParameters)
        return E_INVALIDARG;
    if (!IsEqualGUID(riid, IID_ID3D12Device) && !IsEqualGUID(riid, IID_ID3D12Device11))
    {
        sk_xbox_log("D3D12XboxCreateDevice: requested interface is not ID3D12Device/ID3D12Device11");
        return E_NOINTERFACE;
    }
    sk_api = sk_pc_api_get();
    sk_xbox_api_set(sk_api);
    sk_pc_object* device = nullptr;
    HRESULT hr = sk_api->create_device(&device);
    if (FAILED(hr))
    {
        sk_xbox_log("D3D12XboxCreateDevice: PC device creation failed");
        return hr;
    }
    ID3D12Device11* self = static_cast<ID3D12Device11*>(sk_alloc_device(sizeof(ID3D12Device11), device));
    if (!self)
    {
        sk_api->object_release(device);
        return E_OUTOFMEMORY;
    }
    self->m_pFunction = reinterpret_cast<GraphicsUnknown_Function_Table*>(const_cast<D3D12Device11_Function_Table*>(&sk_device11_table));
    self->m_OutOfLineFlags = SK_DEVICE_FORCE_OUT_OF_LINE;
    (*ppDevice) = self;
    sk_arena_open(device);
    sk_ring_install();
    sk_dxil_init();
    return S_OK;
}

__declspec(dllexport) HRESULT WINAPI D3D12ConfigureVirtualMemoryX(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION* pVMConfiguration)
{
    if (!pVMConfiguration)
        return E_INVALIDARG;
    HMODULE xmem = GetModuleHandleA("xmem.dll");
    if (!xmem)
        xmem = LoadLibraryA("xmem.dll");
    if (!xmem)
    {
        sk_xbox_log("D3D12ConfigureVirtualMemoryX: xmem.dll not loaded, refusing to invent a graphics address range");
        return E_FAIL;
    }
    sk_pfn_arena_base base_fn = reinterpret_cast<sk_pfn_arena_base>(GetProcAddress(xmem, "xmem_kit_arena_base"));
    sk_pfn_arena_size size_fn = reinterpret_cast<sk_pfn_arena_size>(GetProcAddress(xmem, "xmem_kit_arena_size"));
    if (!base_fn || !size_fn)
    {
        sk_xbox_log("D3D12ConfigureVirtualMemoryX: xmem.dll does not export xmem_kit_arena_base/size");
        return E_FAIL;
    }
    ULONGLONG base = base_fn();
    ULONGLONG size = size_fn();
    if (!base || !size)
    {
        sk_xbox_log("D3D12ConfigureVirtualMemoryX: xmem arena is empty");
        return E_FAIL;
    }
    pVMConfiguration->MinimumValidGraphicsAddress = base;
    pVMConfiguration->MaximumValidGraphicsAddress = base + size - 1;
    return S_OK;
}

__declspec(dllexport) HRESULT D3DAPI D3D12SerializeVersionedRootSignature(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* pRootSignature, ID3DBlob** ppBlob, ID3DBlob** ppErrorBlob)
{
    if (!ppBlob || !pRootSignature)
        return E_INVALIDARG;
    (*ppBlob) = nullptr;
    if (ppErrorBlob)
        (*ppErrorBlob) = nullptr;
    if (pRootSignature->Version != D3D_ROOT_SIGNATURE_VERSION_1_0 && pRootSignature->Version != D3D_ROOT_SIGNATURE_VERSION_1_1)
    {
        sk_xbox_log("D3D12SerializeVersionedRootSignature: unsupported root signature version");
        return E_NOTIMPL;
    }
    if (!sk_api)
    {
        sk_api = sk_pc_api_get();
        sk_xbox_api_set(sk_api);
    }
    sk_pc_object* blob = nullptr;
    sk_pc_object* err = nullptr;
    HRESULT hr = sk_api->serialize_versioned_root_signature(pRootSignature, &blob, &err);
    if (ppErrorBlob)
        (*ppErrorBlob) = sk_wrap_pc_blob(err);
    else if (err)
        sk_api->object_release(err);
    if (FAILED(hr))
    {
        sk_xbox_log("D3D12SerializeVersionedRootSignature: PC serialization failed");
        return hr;
    }
    ID3D10Blob* wrapped = sk_wrap_pc_blob(blob);
    if (!wrapped)
        return E_OUTOFMEMORY;
    (*ppBlob) = wrapped;
    return S_OK;
}

}

static bool sk_cpu_site_readable(const unsigned char* address)
{
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info))
        return false;
    if (info.State != MEM_COMMIT || !(info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
        return false;
    const unsigned char* end = static_cast<const unsigned char*>(info.BaseAddress) + info.RegionSize;
    return address + SK_FAST_WAIT_EXPECT <= end;
}

static unsigned char* sk_cpu_near_stub(unsigned char* site)
{
    const uintptr_t target = reinterpret_cast<uintptr_t>(site);
    for (uintptr_t step = 0x100000; step <= 0x40000000ull; step += 0x100000)
    {
        void* below = VirtualAlloc(reinterpret_cast<void*>(target - step), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (below)
            return static_cast<unsigned char*>(below);
        void* above = VirtualAlloc(reinterpret_cast<void*>(target + step), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (above)
            return static_cast<unsigned char*>(above);
    }
    return nullptr;
}

static DWORD WINAPI sk_cpu_fast_wait_thread(LPVOID)
{
    char delay[32] = {};
    unsigned long wait_ms = 0;
    if (GetEnvironmentVariableA("SK_FAST_WAIT_DELAY", delay, sizeof(delay)) > 0)
        for (const char* p = delay; *p >= '0' && *p <= '9'; ++p)
            wait_ms = wait_ms * 10 + static_cast<unsigned long>(*p - '0');
    if (wait_ms)
        Sleep(wait_ms);
    char off[8] = {};
    if (GetEnvironmentVariableA("SK_CPU_FAST_WAIT", off, sizeof(off)) > 0 && off[0] == '0')
    {
        sk_xbox_log("cpu shim: fast wait disabled by SK_CPU_FAST_WAIT=0");
        return 0;
    }
    char ticks[32] = {};
    if (GetEnvironmentVariableA("SK_FAST_WAIT_TICKS", ticks, sizeof(ticks)) > 0)
    {
        unsigned long long value = 0;
        for (const char* p = ticks; *p >= '0' && *p <= '9'; ++p)
            value = value * 10 + static_cast<unsigned long long>(*p - '0');
        if (value >= 1000 && value <= 0xffffffffull)
            sk_fast_wait_cap = value;
    }
    unsigned char* image = reinterpret_cast<unsigned char*>(GetModuleHandleA(nullptr));
    if (!image)
    {
        sk_xbox_log("cpu shim: fast wait skipped, no main module");
        return 0;
    }
    unsigned char* monitor = image + SK_FAST_WAIT_MONITOR_RVA;
    unsigned char* mwait = image + SK_FAST_WAIT_MWAIT_RVA;
    if (!sk_cpu_site_readable(monitor) || !sk_cpu_site_readable(mwait)
        || !sk_fast_wait_signature(monitor, 0) || !sk_fast_wait_signature(mwait, 1))
    {
        sk_xbox_log("cpu shim: fast wait sites do not match this image, monitorx/mwaitx stay trapped");
        return 0;
    }
    unsigned char* entry = reinterpret_cast<unsigned char*>(&sk_fast_wait_site);
    const long long distance = static_cast<long long>(reinterpret_cast<intptr_t>(entry) - reinterpret_cast<intptr_t>(mwait + 5));
    if (distance > 0x7ffffff0ll || distance < -0x7ffffff0ll)
    {
        unsigned char* blob = sk_cpu_near_stub(mwait);
        if (!blob)
        {
            sk_xbox_log("cpu shim: fast wait skipped, no stub page within reach");
            return 0;
        }
        sk_fast_wait_blob(blob, reinterpret_cast<unsigned long long>(entry));
        DWORD old = 0;
        VirtualProtect(blob, 0x1000, PAGE_EXECUTE_READ, &old);
        entry = blob;
    }
    HANDLE threads[512];
    const int count = sk_fast_wait_suspend(threads, monitor, mwait);
    if (sk_fast_wait_suspend_failed)
    {
        sk_fast_wait_resume(threads, count);
        char line[192];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: fast wait skipped, %ld threads could not be stopped, monitorx/mwaitx stay trapped", static_cast<long>(sk_fast_wait_suspend_failed));
        if (n > 0)
            sk_xbox_log(line);
        return 0;
    }
    const int rc = sk_fast_wait_patch_sites(monitor, mwait, entry);
    sk_fast_wait_resume(threads, count);
    char line[288];
    const char* note = "installed";
    if (rc == SK_FAST_WAIT_NO_SITE)
        note = "sites do not match this image, monitorx/mwaitx stay trapped";
    else if (rc == SK_FAST_WAIT_NO_PAGE)
        note = "no stub page within reach, monitorx/mwaitx stay trapped";
    else if (rc == SK_FAST_WAIT_NO_WRITE)
        note = "patch write failed, monitorx/mwaitx stay trapped";
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: fast wait %s monitorx=0x%llx mwaitx=0x%llx entry=0x%llx back=0x%llx cap=%llu threads=%d",
        note, reinterpret_cast<unsigned long long>(monitor), reinterpret_cast<unsigned long long>(mwait), reinterpret_cast<unsigned long long>(entry), sk_fast_wait_back, sk_fast_wait_cap, count);
    if (n > 0)
        sk_xbox_log(line);
    return 0;
}

static DWORD WINAPI sk_cpu_stats_thread(LPVOID)
{
    unsigned long long last[6] = {};
    for (;;)
    {
        Sleep(2000);
        const unsigned long long now[6] = {
            static_cast<unsigned long long>(sk_cpu_monitorx_emulated), static_cast<unsigned long long>(sk_cpu_mwaitx_emulated),
            static_cast<unsigned long long>(sk_cpu_clzero_emulated), sk_fast_wait_calls, sk_fast_wait_changed, sk_fast_wait_timeouts};
        if (memcmp(now, last, sizeof(now)) == 0)
            continue;
        char line[256];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim stats: tick=%llu traps monitorx=%llu mwaitx=%llu clzero=%llu fast wait=%llu changed=%llu timeout=%llu",
            static_cast<unsigned long long>(GetTickCount64()), now[0], now[1], now[2], now[3], now[4], now[5]);
        if (n > 0)
            sk_xbox_log(line);
        memcpy(last, now, sizeof(now));
    }
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        sk_api = sk_pc_api_get();
        sk_xbox_api_set(sk_api);
        char mode[8] = {};
        if (GetEnvironmentVariableA("SK_CPU_SHIM", mode, sizeof(mode)) == 0 || mode[0] != '0')
            AddVectoredExceptionHandler(1, sk_cpu_illegal_instruction);
        CreateThread(nullptr, 0, sk_cpu_fast_wait_thread, nullptr, 0, nullptr);
        CreateThread(nullptr, 0, sk_cpu_stats_thread, nullptr, 0, nullptr);
    }
    return TRUE;
}
