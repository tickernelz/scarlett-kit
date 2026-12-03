#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef ULONGLONG(WINAPI* sk_pfn_u64)(void);
typedef PVOID(WINAPI* sk_pfn_valloc)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
typedef BOOL(WINAPI* sk_pfn_alloc_pages)(ULONGLONG, PULONG_PTR, PULONG_PTR);
typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("PA: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PA: ok %s\n", #cond); } while (0)

static ID3D12Device11* g_dev;
static ID3D12CommandQueue* g_queue;
static ID3D12Fence* g_fence;
static ID3D12CommandAllocator* g_alloc;
static ID3D12GraphicsCommandList6* g_list;
static UINT64 g_fence_value;
static D3D12XBOX_COMMAND_LIST_DESC g_ld = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };

static bool sk_submit()
{
    if (FAILED(g_list->Close()))
        return false;
    ID3D12CommandList* lists[1] = { g_list };
    g_queue->ExecuteCommandLists(1, lists);
    ++g_fence_value;
    if (FAILED(g_queue->Signal(g_fence, g_fence_value)))
        return false;
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    const bool armed = ev && SUCCEEDED(g_fence->SetEventOnCompletion(g_fence_value, ev));
    const bool done = armed && WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0;
    if (ev)
        CloseHandle(ev);
    g_alloc->Reset();
    g_dev->CreateCommandListX(&g_ld, g_alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&g_list));
    return done;
}

static bool sk_readback(ID3D12Resource* rb, UINT offset, void* out, UINT bytes)
{
    D3D12_RANGE range = { offset, offset + bytes };
    void* data = nullptr;
    if (FAILED(rb->Map(0, &range, &data)) || !data)
        return false;
    memcpy(out, static_cast<uint8_t*>(data) + offset, bytes);
    D3D12_RANGE written = { 0, 0 };
    rb->Unmap(0, &written);
    return true;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("PA: FAIL load shim=%p xmem=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem));
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    sk_pfn_u64 page_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_page_size"));
    sk_pfn_valloc xvalloc = reinterpret_cast<sk_pfn_valloc>(GetProcAddress(xmem, "XMemVirtualAlloc"));
    sk_pfn_alloc_pages xalloc_pages = reinterpret_cast<sk_pfn_alloc_pages>(GetProcAddress(xmem, "XMemAllocatePhysicalPages"));
    sk_pfn_map_pages xmap_pages = reinterpret_cast<sk_pfn_map_pages>(GetProcAddress(xmem, "XMemMapPhysicalPages"));
    CHECK(create_device && vm_fn && page_size && xvalloc && xalloc_pages && xmap_pages);
    if (!create_device || !vm_fn || !page_size || !xvalloc || !xalloc_pages || !xmap_pages)
        return 1;

    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    CHECK(SUCCEEDED(vm_fn(&vm)));

    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    g_dev = nullptr;
    const HRESULT dev_hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&g_dev));
    printf("PA: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(g_dev));
    CHECK(SUCCEEDED(dev_hr) && g_dev);
    if (!g_dev)
        return 1;

    const ULONGLONG pg = page_size();
    CHECK(pg == 0x10000);
    const SIZE_T span = 0x240000;
    PVOID mapped = xvalloc(nullptr, span, 0x42000, 0x4, 0x1);
    CHECK(mapped != nullptr);
    if (!mapped)
        return 1;
    CHECK(xvalloc(mapped, span, 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = span / pg;
    ULONG_PTR pfn[0x24] = { 0 };
    CHECK(xalloc_pages(0, &count, pfn) && count == span / pg);
    CHECK(xmap_pages(mapped, count, pfn) == mapped);

    const UINT64 page_base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped));
    const UINT64 a_location = page_base + 0x8000;
    const UINT64 b_location = page_base + 0x28000;
    printf("PA: window=0x%llx A=0x%llx B=0x%llx\n", (unsigned long long)page_base, (unsigned long long)a_location, (unsigned long long)b_location);

    D3D12_RESOURCE_DESC1 small;
    memset(&small, 0, sizeof(small));
    small.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    small.Width = 0x20000;
    small.Height = 1;
    small.DepthOrArraySize = 1;
    small.MipLevels = 1;
    small.SampleDesc.Count = 1;
    small.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    small.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    D3D12_RESOURCE_DESC1 big = small;
    big.Width = 0x200000;

    ID3D12Resource* a = nullptr;
    ID3D12Resource* b = nullptr;
    HRESULT hr = g_dev->CreatePlacedResourceX1(a_location, &small, D3D12_BARRIER_LAYOUT_UNDEFINED, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&a));
    printf("PA: A location=0x%llx width=0x20000 hr=0x%08lx gpu_va=0x%llx\n", (unsigned long long)a_location, (unsigned long)hr,
        static_cast<void*>(a), (unsigned long long)(a ? a->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && a != nullptr);
    hr = g_dev->CreatePlacedResourceX1(b_location, &big, D3D12_BARRIER_LAYOUT_UNDEFINED, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&b));
    printf("PA: B location=0x%llx width=0x200000 hr=0x%08lx gpu_va=0x%llx\n", (unsigned long long)b_location, (unsigned long)hr,
        static_cast<void*>(b), (unsigned long long)(b ? b->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && b != nullptr);
    if (!a || !b)
    {
        printf("PA: overlap refused, failures=%d\n", sk_failures);
        return 1;
    }
    CHECK(a->GetGPUVirtualAddress() == a_location);
    CHECK(b->GetGPUVirtualAddress() == b_location);
    CHECK(a->GetDesc().Width == 0x20000 && b->GetDesc().Width == 0x200000);

    D3D12_HEAP_PROPERTIES rbh;
    memset(&rbh, 0, sizeof(rbh));
    rbh.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rbd;
    memset(&rbd, 0, sizeof(rbd));
    rbd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rbd.Width = 64;
    rbd.Height = 1;
    rbd.DepthOrArraySize = 1;
    rbd.MipLevels = 1;
    rbd.SampleDesc.Count = 1;
    rbd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* rb = nullptr;
    CHECK(SUCCEEDED(g_dev->CreateCommittedResource(&rbh, D3D12_HEAP_FLAG_NONE, &rbd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&rb))));
    const D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    CHECK(SUCCEEDED(g_dev->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&g_queue))));
    CHECK(SUCCEEDED(g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&g_alloc))));
    CHECK(SUCCEEDED(g_dev->CreateCommandListX(&g_ld, g_alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&g_list))));
    CHECK(SUCCEEDED(g_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&g_fence))));
    if (!rb || !g_queue || !g_alloc || !g_list || !g_fence)
        return 1;

    const UINT overlap_a_offset = (UINT)(b_location - a_location);
    const UINT overlap_b_offset = 0;
    printf("PA: overlap A offset=0x%x B offset=0x%x\n", overlap_a_offset, overlap_b_offset);

    for (UINT i = 0; i < 16; ++i)
        reinterpret_cast<volatile UINT8*>(static_cast<uintptr_t>(b_location))[i] = static_cast<UINT8>(0xc0 + i);
    g_list->CopyBufferRegion(rb, 0, b, overlap_b_offset, 16);
    g_list->CopyBufferRegion(rb, 16, a, overlap_a_offset, 16);
    CHECK(sk_submit());
    UINT8 got[32];
    memset(got, 0, sizeof(got));
    CHECK(sk_readback(rb, 0, got, 32));
    UINT ok_b = 0;
    UINT ok_a = 0;
    for (UINT i = 0; i < 16; ++i)
    {
        ok_b += got[i] == static_cast<UINT8>(0xc0 + i);
        ok_a += got[16 + i] == static_cast<UINT8>(0xc0 + i);
    }
    printf("PA: cpu write at B start read through B %u/16 through A %u/16\n", ok_b, ok_a);
    CHECK(ok_b == 16 && ok_a == 16);

    const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER wb_params[1] = { { b_location + 0x100, 0xdeadbeefu } };
    const D3D12_WRITEBUFFERIMMEDIATE_MODE wb_modes[1] = { D3D12_WRITEBUFFERIMMEDIATE_MODE_DEFAULT };
    g_list->WriteBufferImmediate(1, wb_params, wb_modes);
    CHECK(sk_submit());
    g_list->CopyBufferRegion(rb, 32, a, overlap_a_offset + 0x100, 4);
    CHECK(sk_submit());
    UINT32 via_a = 0;
    CHECK(sk_readback(rb, 32, &via_a, 4));
    const UINT32 via_cpu = *reinterpret_cast<volatile UINT32*>(static_cast<uintptr_t>(b_location + 0x100));
    printf("PA: gpu write through B -> A read 0x%08x, title memory 0x%08x\n", via_a, via_cpu);
    CHECK(via_a == 0xdeadbeefu && via_cpu == 0xdeadbeefu);

    a->Release();
    a = nullptr;
    for (UINT i = 0; i < 16; ++i)
        reinterpret_cast<volatile UINT8*>(static_cast<uintptr_t>(b_location))[i] = static_cast<UINT8>(0xd0 + i);
    g_list->CopyBufferRegion(rb, 0, b, 0, 16);
    CHECK(sk_submit());
    memset(got, 0, sizeof(got));
    CHECK(sk_readback(rb, 0, got, 16));
    UINT ok_after = 0;
    for (UINT i = 0; i < 16; ++i)
        ok_after += got[i] == static_cast<UINT8>(0xd0 + i);
    printf("PA: after releasing A, B read %u/16\n", ok_after);
    CHECK(ok_after == 16);

    const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER wb_shared[1] = { { b_location, 0x5a5a5a5au } };
    const D3D12_WRITEBUFFERIMMEDIATE_MODE wb_shared_modes[1] = { D3D12_WRITEBUFFERIMMEDIATE_MODE_DEFAULT };
    g_list->WriteBufferImmediate(1, wb_shared, wb_shared_modes);
    CHECK(sk_submit());
    g_list->CopyBufferRegion(rb, 48, b, 0, 4);
    CHECK(sk_submit());
    UINT32 shared_after = 0;
    CHECK(sk_readback(rb, 48, &shared_after, 4));
    const UINT32 shared_cpu = *reinterpret_cast<volatile UINT32*>(static_cast<uintptr_t>(b_location));
    printf("PA: gpu write through B at the granule A shared, after releasing A -> B read 0x%08x, title memory 0x%08x\n", shared_after, shared_cpu);
    CHECK(shared_after == 0x5a5a5a5au && shared_cpu == 0x5a5a5a5au);

    b->Release();
    printf("PA: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
