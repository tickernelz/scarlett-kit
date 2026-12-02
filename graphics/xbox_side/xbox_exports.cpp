#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"
#include "../neutral/neutral.h"
#include "../neutral/neutral_api.h"
#include "xbox_objects.h"
#include "../pc_side/sk_dxil.h"

#include "generated/sk_device11_table.inc"

extern void sk_xbox_api_set(sk_pc_api* api);
extern void* sk_alloc_device(size_t object_bytes, sk_pc_object* pc);
extern void sk_xbox_log(const char* message);
extern "C" void sk_fence_wait_seen(uint64_t cell_address, uint64_t target);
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

static volatile LONG sk_cpu_clzero_emulated;
static volatile LONG sk_cpu_monitorx_emulated;
static volatile LONG sk_cpu_mwaitx_emulated;

static DWORDLONG sk_cpu_image_rva(const void* address)
{
    if (!address)
        return 0;
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT || info.Type != MEM_IMAGE)
        return 0;
    return reinterpret_cast<DWORDLONG>(address) - reinterpret_cast<DWORDLONG>(info.AllocationBase);
}

static int sk_cpu_caller_chain(const CONTEXT* context, DWORDLONG* rvas, int max)
{
    if (!context)
        return 0;
    CONTEXT frame = *context;
    int n = 0;
    while (n < max)
    {
        DWORD64 image_base = 0;
        const PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry(frame.Rip, &image_base, nullptr);
        if (!entry)
            break;
        PVOID handler_data = nullptr;
        DWORD64 establisher_frame = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, frame.Rip, entry, &frame, &handler_data, &establisher_frame, nullptr);
        if (!frame.Rip)
            break;
        rvas[n++] = sk_cpu_image_rva(reinterpret_cast<const void*>(static_cast<uintptr_t>(frame.Rip)));
    }
    return n;
}

static DWORDLONG sk_cpu_caller_rva(const CONTEXT* context)
{
    DWORDLONG rva = 0;
    sk_cpu_caller_chain(context, &rva, 1);
    return rva;
}

static bool sk_cpu_peek_u64(unsigned long long address, unsigned long long* value)
{
    MEMORY_BASIC_INFORMATION info;
    if (!address || VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof(info)) != sizeof(info))
        return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    if (address + sizeof(unsigned long long) > reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize)
        return false;
    (*value) = *reinterpret_cast<volatile const unsigned long long*>(static_cast<uintptr_t>(address));
    return true;
}

static bool sk_cpu_should_log(LONG seen)
{
    if (seen <= 3)
        return true;
    for (LONG mark = 10; mark <= 1000000; mark *= 10)
    {
        if (seen == mark)
            return true;
    }
    return false;
}

static void sk_cpu_report_fence_wait(const CONTEXT* context, LONG spins)
{
    static volatile LONG64 last_ms;
    static volatile LONG last_spins;
    const LONG64 now = static_cast<LONG64>(GetTickCount64());
    const LONG64 last = InterlockedCompareExchange64(&last_ms, 0, 0);
    if (last && now - last < 1000)
        return;
    if (InterlockedCompareExchange64(&last_ms, now, last) != last)
        return;
    const LONG spun = spins - InterlockedExchange(&last_spins, spins);
    const unsigned long long target = static_cast<unsigned long long>(context->Rax);
    unsigned long long cell = 0;
    char cell_text[32] = "unreadable";
    if (sk_cpu_peek_u64(target, &cell))
        _snprintf_s(cell_text, sizeof(cell_text), _TRUNCATE, "0x%llx", cell);
    DWORDLONG chain[4] = {};
    sk_cpu_caller_chain(context, chain, 4);
    char line[320];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: monitorx wait target=0x%llx cell=%s rsi=0x%llx spins=%ld rva=0x%llx callers 0x%llx<-0x%llx<-0x%llx<-0x%llx",
        target, cell_text, static_cast<unsigned long long>(context->Rsi), spun, sk_cpu_image_rva(reinterpret_cast<const void*>(static_cast<uintptr_t>(context->Rip))),
        chain[0], chain[1], chain[2], chain[3]);
    if (n > 0)
        sk_xbox_log(line);
}

static LONG CALLBACK sk_cpu_illegal_instruction(EXCEPTION_POINTERS* info)
{
    if (!info || !info->ExceptionRecord || !info->ContextRecord)
        return EXCEPTION_CONTINUE_SEARCH;
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;
    const unsigned char* ip = reinterpret_cast<const unsigned char*>(info->ContextRecord->Rip);
    if (!ip)
        return EXCEPTION_CONTINUE_SEARCH;
    if (ip[0] != 0x0f || ip[1] != 0x01)
        return EXCEPTION_CONTINUE_SEARCH;
    if (ip[2] == 0xfa || ip[2] == 0xfb)
    {
        const bool is_mwaitx = ip[2] == 0xfb;
        const LONG seen = InterlockedIncrement(is_mwaitx ? &sk_cpu_mwaitx_emulated : &sk_cpu_monitorx_emulated);
        if (!is_mwaitx)
        {
            sk_fence_wait_seen(static_cast<uint64_t>(info->ContextRecord->Rax), static_cast<uint64_t>(info->ContextRecord->Rsi));
            sk_cpu_report_fence_wait(info->ContextRecord, seen);
        }
        if (sk_cpu_should_log(seen))
        {
            const DWORDLONG fault_rva = sk_cpu_image_rva(ip);
            const DWORDLONG caller_rva = sk_cpu_caller_rva(info->ContextRecord);
            char line[288];
            int n;
            if (is_mwaitx)
            {
                const unsigned long long hint = static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rax));
                const unsigned long long ecx = static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rcx));
                const unsigned long long ebx = static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rbx));
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: mwaitx emulated hint=0x%llx ecx=0x%llx ebx=0x%llx rva=0x%llx [caller rva 0x%llx] count=%ld",
                    hint, ecx, ebx, fault_rva, caller_rva, seen);
            }
            else
            {
                const unsigned long long target = static_cast<unsigned long long>(info->ContextRecord->Rax);
                unsigned long long cell = 0;
                char cell_text[32] = "unreadable";
                if (sk_cpu_peek_u64(target, &cell))
                    _snprintf_s(cell_text, sizeof(cell_text), _TRUNCATE, "0x%llx", cell);
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: monitorx emulated target=0x%llx cell=%s rva=0x%llx [caller rva 0x%llx] count=%ld",
                    target, cell_text, fault_rva, caller_rva, seen);
            }
            if (n > 0)
                sk_xbox_log(line);
        }
        info->ContextRecord->Rip += 3;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (ip[2] != 0xfc)
        return EXCEPTION_CONTINUE_SEARCH;
    const unsigned long long target = static_cast<unsigned long long>(info->ContextRecord->Rax);
    bool writable = false;
    if (target)
    {
        MEMORY_BASIC_INFORMATION mbi;
        memset(&mbi, 0, sizeof(mbi));
        if (VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(target)), &mbi, sizeof(mbi)) == sizeof(mbi)
            && mbi.State == MEM_COMMIT
            && (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))
            && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))
            && static_cast<uintptr_t>(target) + 64 <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize)
            writable = true;
    }
    if (writable)
        memset(reinterpret_cast<void*>(static_cast<uintptr_t>(target)), 0, 64);
    else
    {
        static volatile LONG sk_cpu_clzero_unmapped;
        const LONG bad = InterlockedIncrement(&sk_cpu_clzero_unmapped);
        if (bad <= 3)
        {
            char wline[224];
            const int wn = _snprintf_s(wline, sizeof(wline), _TRUNCATE, "cpu shim: clzero at unmapped address 0x%llx skipped (not committed writable), count=%ld", target, bad);
            if (wn > 0)
                sk_xbox_log(wline);
        }
    }
    info->ContextRecord->Rip += 3;
    const LONG seen = InterlockedIncrement(&sk_cpu_clzero_emulated);
    if (seen <= 3)
    {
        char line[192];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: clzero emulated (zeroed 64 bytes at 0x%llx, count=%ld)", target, seen);
        if (n > 0)
            sk_xbox_log(line);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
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
    }
    return TRUE;
}
