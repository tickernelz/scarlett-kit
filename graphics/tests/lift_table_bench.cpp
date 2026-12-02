#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT (D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT (D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef HRESULT (D3DAPI* sk_pfn_serialize)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);

typedef PVOID(WINAPI* sk_hook_alloc_routine)(SIZE_T, ULONGLONG);
typedef VOID(WINAPI* sk_hook_free_routine)(PVOID, ULONGLONG);
struct sk_allocation_hooks
{
    sk_hook_alloc_routine alloc;
    sk_hook_free_routine free_fn;
};

enum { SK_HOOK_PAGES = 256, SK_REPS = 9, SK_THREADS = 4, SK_DRAWS = 200000, SK_BINDS = 50000 };
static PUCHAR sk_hook_region;
static LONG64 sk_hook_offset;
static LONG sk_hook_state;
static ULONG_PTR sk_hook_pfns[SK_HOOK_PAGES];

static bool sk_hook_ensure_region()
{
    if (InterlockedCompareExchange(&sk_hook_state, 1, 0) != 0)
        return sk_hook_region != nullptr;
    HMODULE xmem = GetModuleHandleA("xmem.dll");
    typedef PVOID(WINAPI* sk_pfn_hook_valloc)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
    typedef BOOL(WINAPI* sk_pfn_hook_alloc_pages)(ULONGLONG, PULONG_PTR, PULONG_PTR);
    typedef PVOID(WINAPI* sk_pfn_hook_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);
    sk_pfn_hook_valloc xvalloc = xmem ? reinterpret_cast<sk_pfn_hook_valloc>(GetProcAddress(xmem, "XMemVirtualAlloc")) : nullptr;
    sk_pfn_hook_alloc_pages xalloc_pages = xmem ? reinterpret_cast<sk_pfn_hook_alloc_pages>(GetProcAddress(xmem, "XMemAllocatePhysicalPages")) : nullptr;
    sk_pfn_hook_map_pages xmap_pages = xmem ? reinterpret_cast<sk_pfn_hook_map_pages>(GetProcAddress(xmem, "XMemMapPhysicalPages")) : nullptr;
    const SIZE_T bytes = (SIZE_T)SK_HOOK_PAGES * 0x10000;
    PVOID base = xvalloc ? xvalloc(nullptr, bytes, 0x42000, 0x4, 0x1) : nullptr;
    ULONG_PTR count = SK_HOOK_PAGES;
    const bool replaced = base && xvalloc(base, bytes, 0x20406000, 0x27, 0x4) == base;
    const bool allocated = replaced && xalloc_pages && xalloc_pages(0, &count, sk_hook_pfns);
    const bool mapped = allocated && count == SK_HOOK_PAGES && xmap_pages && xmap_pages(base, SK_HOOK_PAGES, sk_hook_pfns) == base;
    if (mapped)
        sk_hook_region = static_cast<PUCHAR>(base);
    return sk_hook_region != nullptr;
}

static PVOID WINAPI sk_hook_alloc(SIZE_T size, ULONGLONG attributes)
{
    if (!sk_hook_ensure_region())
        return nullptr;
    LONG64 bytes = (LONG64)((size + 0xFFFF) & ~(SIZE_T)0xFFFF);
    if (bytes == 0)
        bytes = 0x10000;
    const LONG64 offset = InterlockedExchangeAdd64(&sk_hook_offset, bytes);
    if (offset + bytes > (LONG64)SK_HOOK_PAGES * 0x10000)
        return nullptr;
    return sk_hook_region + offset;
}

static VOID WINAPI sk_hook_free(PVOID address, ULONGLONG attributes)
{
}

extern "C" __declspec(dllexport) sk_allocation_hooks __XMemAllocationHooks__ = { sk_hook_alloc, sk_hook_free };

static ID3D12Device11* sk_device;
static ID3D12DescriptorHeap* sk_heap;
static ID3D12RootSignature* sk_root_signature;
static double sk_tick_ns;
static HANDLE sk_start;

static double sk_now_ns()
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * sk_tick_ns;
}

static int sk_compare(const void* a, const void* b)
{
    const double x = *static_cast<const double*>(a);
    const double y = *static_cast<const double*>(b);
    return x < y ? -1 : (x > y ? 1 : 0);
}

static double sk_median(double* v, int n)
{
    qsort(v, (size_t)n, sizeof(double), sk_compare);
    return v[n / 2];
}

struct sk_list
{
    ID3D12CommandAllocator* allocator;
    ID3D12GraphicsCommandList* list;
};

static bool sk_make_list(sk_list* l)
{
    if (FAILED(sk_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&l->allocator))))
        return false;
    return SUCCEEDED(sk_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, l->allocator, nullptr, IID_ID3D12GraphicsCommandList,
        reinterpret_cast<void**>(&l->list)));
}

static void sk_prepare(sk_list* l)
{
    l->list->Close();
    l->list->Reset(l->allocator, nullptr);
    l->list->SetDescriptorHeaps(1, &sk_heap);
    l->list->SetGraphicsRootSignature(sk_root_signature);
}

static double sk_draws(sk_list* l)
{
    sk_prepare(l);
    const double t0 = sk_now_ns();
    for (int i = 0; i < SK_DRAWS; ++i)
        l->list->DrawInstanced(3, 1, 0, 0);
    return (sk_now_ns() - t0) / SK_DRAWS;
}

static double sk_binds(sk_list* l)
{
    sk_prepare(l);
    const double t0 = sk_now_ns();
    for (int i = 0; i < SK_BINDS; ++i)
    {
        l->list->SetDescriptorHeaps(1, &sk_heap);
        l->list->SetGraphicsRootSignature(sk_root_signature);
    }
    return (sk_now_ns() - t0) / SK_BINDS;
}

struct sk_worker
{
    sk_list l;
    double ns[SK_REPS];
};

static DWORD WINAPI sk_worker_main(void* arg)
{
    sk_worker* w = static_cast<sk_worker*>(arg);
    WaitForSingleObject(sk_start, INFINITE);
    for (int r = 0; r < SK_REPS; ++r)
        w->ns[r] = sk_draws(&w->l);
    return 0;
}

int main()
{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    sk_tick_ns = 1e9 / (double)f.QuadPart;
    HMODULE xmem = LoadLibraryA("xmem.dll");
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    sk_pfn_create_device create_device = shim ? reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice")) : nullptr;
    sk_pfn_vm vm_fn = shim ? reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX")) : nullptr;
    sk_pfn_serialize serialize = shim ? reinterpret_cast<sk_pfn_serialize>(GetProcAddress(shim, "D3D12SerializeVersionedRootSignature")) : nullptr;
    if (!xmem || !create_device || !vm_fn || !serialize)
    {
        printf("LB: FAIL load xmem=%p shim=%p\n", static_cast<void*>(xmem), static_cast<void*>(shim));
        return 1;
    }
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    vm_fn(&vm);
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    if (FAILED(create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&sk_device))) || !sk_device)
    {
        printf("LB: FAIL device\n");
        return 1;
    }
    D3D12_DESCRIPTOR_HEAP_DESC heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap_desc.NumDescriptors = 8;
    heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    D3D12_ROOT_PARAMETER1 constants;
    memset(&constants, 0, sizeof(constants));
    constants.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    constants.Constants.Num32BitValues = 4;
    constants.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC rs_desc;
    memset(&rs_desc, 0, sizeof(rs_desc));
    rs_desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    rs_desc.Desc_1_1.NumParameters = 1;
    rs_desc.Desc_1_1.pParameters = &constants;
    ID3DBlob* blob = nullptr;
    ID3DBlob* error = nullptr;
    if (FAILED(sk_device->CreateDescriptorHeap(&heap_desc, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&sk_heap))) || FAILED(serialize(&rs_desc, &blob, &error))
        || FAILED(sk_device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_ID3D12RootSignature, reinterpret_cast<void**>(&sk_root_signature))))
    {
        printf("LB: FAIL heap or root signature\n");
        return 1;
    }
    sk_list single;
    if (!sk_make_list(&single))
    {
        printf("LB: FAIL list\n");
        return 1;
    }
    sk_draws(&single);
    sk_binds(&single);
    double draws[SK_REPS];
    double binds[SK_REPS];
    for (int r = 0; r < SK_REPS; ++r)
    {
        draws[r] = sk_draws(&single);
        binds[r] = sk_binds(&single);
    }
    printf("LB: DrawInstanced 1 thread median_ns=%.1f (%d reps x %d)\n", sk_median(draws, SK_REPS), SK_REPS, SK_DRAWS);
    printf("LB: SetDescriptorHeaps+SetGraphicsRootSignature 1 thread median_ns=%.1f (%d reps x %d)\n", sk_median(binds, SK_REPS), SK_REPS, SK_BINDS);
    sk_worker workers[SK_THREADS];
    HANDLE threads[SK_THREADS];
    sk_start = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    for (int i = 0; i < SK_THREADS; ++i)
    {
        if (!sk_make_list(&workers[i].l))
        {
            printf("LB: FAIL worker list\n");
            return 1;
        }
        threads[i] = CreateThread(nullptr, 0, sk_worker_main, &workers[i], 0, nullptr);
    }
    SetEvent(sk_start);
    WaitForMultipleObjects(SK_THREADS, threads, TRUE, INFINITE);
    double all[SK_THREADS * SK_REPS];
    for (int i = 0; i < SK_THREADS; ++i)
        for (int r = 0; r < SK_REPS; ++r)
            all[i * SK_REPS + r] = workers[i].ns[r];
    printf("LB: DrawInstanced %d threads median_ns=%.1f (%d reps x %d per thread)\n", SK_THREADS, sk_median(all, SK_THREADS * SK_REPS), SK_REPS, SK_DRAWS);
    printf("LB: RESULT done\n");
    return 0;
}
