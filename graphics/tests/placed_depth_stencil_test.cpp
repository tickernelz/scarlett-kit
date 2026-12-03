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

enum
{
    SK_FMT_GDKX_D16_UNORM_S8_UINT = 118,
    SK_FMT_PC_D32_FLOAT_S8X24_UINT = 20
};

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("P4: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("P4: ok %s\n", #cond); } while (0)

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

static ID3D12Resource* sk_readback_buffer(UINT64 bytes)
{
    D3D12_HEAP_PROPERTIES h;
    memset(&h, 0, sizeof(h));
    h.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC d;
    memset(&d, 0, sizeof(d));
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = (bytes + 511) & ~(UINT64)511;
    d.Height = 1;
    d.DepthOrArraySize = 1;
    d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* rb = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&h, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&rb))))
        return nullptr;
    return rb;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    HMODULE xg = LoadLibraryA("xg_xs.dll");
    if (!shim || !xmem || !xg)
    {
        printf("P4: FAIL load shim=%p xmem=%p xg=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem), static_cast<void*>(xg));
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
    printf("P4: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(g_dev));
    CHECK(SUCCEEDED(dev_hr) && g_dev);
    if (!g_dev)
        return 1;

    const D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    CHECK(SUCCEEDED(g_dev->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&g_queue))));
    CHECK(SUCCEEDED(g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&g_alloc))));
    CHECK(SUCCEEDED(g_dev->CreateCommandListX(&g_ld, g_alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&g_list))));
    CHECK(SUCCEEDED(g_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&g_fence))));
    if (!g_queue || !g_alloc || !g_list || !g_fence)
        return 1;

    const ULONGLONG pg = page_size();
    CHECK(pg == 0x10000);
    const SIZE_T span = 0x1000000;
    PVOID mapped = xvalloc(nullptr, span, 0x42000, 0x4, 0x1);
    CHECK(mapped != nullptr);
    if (!mapped)
        return 1;
    CHECK(xvalloc(mapped, span, 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = span / pg;
    static ULONG_PTR pfn[0x400];
    memset(pfn, 0, sizeof(pfn));
    CHECK(xalloc_pages(0, &count, pfn) && count == span / pg);
    CHECK(xmap_pages(mapped, count, pfn) == mapped);
    const UINT64 base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped));
    const UINT64 loc = base + 0x10000;
    printf("P4: window=0x%llx depth=0x%llx\n", (unsigned long long)base, (unsigned long long)loc);

    D3D12_RESOURCE_DESC depth_desc;
    memset(&depth_desc, 0, sizeof(depth_desc));
    depth_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    depth_desc.Width = 2560;
    depth_desc.Height = 1440;
    depth_desc.DepthOrArraySize = 1;
    depth_desc.MipLevels = 1;
    depth_desc.Format = static_cast<DXGI_FORMAT>(SK_FMT_GDKX_D16_UNORM_S8_UINT);
    depth_desc.SampleDesc.Count = 1;
    depth_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    depth_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(0x80300006);

    const D3D12_RESOURCE_ALLOCATION_INFO info = g_dev->GetResourceAllocationInfo(0, 1, &depth_desc);
    printf("P4: GetResourceAllocationInfo fmt=118 size=0x%llx alignment=0x%llx\n",
        (unsigned long long)info.SizeInBytes, (unsigned long long)info.Alignment);
    CHECK(info.SizeInBytes != 0xffffffffffffffffull);
    CHECK(info.SizeInBytes == 0xb40000);
    CHECK(info.Alignment == 0x10000);

    D3D12_RESOURCE_DESC1 d1;
    memset(&d1, 0, sizeof(d1));
    d1.Dimension = depth_desc.Dimension;
    d1.Width = depth_desc.Width;
    d1.Height = depth_desc.Height;
    d1.DepthOrArraySize = depth_desc.DepthOrArraySize;
    d1.MipLevels = depth_desc.MipLevels;
    d1.Format = depth_desc.Format;
    d1.SampleDesc = depth_desc.SampleDesc;
    d1.Layout = depth_desc.Layout;
    d1.Flags = depth_desc.Flags;

    ID3D12Resource* depth = nullptr;
    HRESULT hr = g_dev->CreatePlacedResourceX1(loc, &d1, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&depth));
    printf("P4: CreatePlacedResourceX1 fmt=118 2560x1440 flags=0x80300006 hr=0x%08lx depth=%p\n", (unsigned long)hr, static_cast<void*>(depth));
    CHECK(SUCCEEDED(hr) && depth != nullptr);
    if (!depth)
    {
        printf("P4: failures=%d\n", sk_failures);
        return 1;
    }
    const D3D12_RESOURCE_DESC seen = depth->GetDesc();
    printf("P4: GetDesc fmt=%u %llux%u dim=%d flags=0x%x\n", (unsigned)seen.Format, (unsigned long long)seen.Width, (unsigned)seen.Height,
        (int)seen.Dimension, (unsigned)seen.Flags);
    CHECK(static_cast<UINT>(seen.Format) == SK_FMT_GDKX_D16_UNORM_S8_UINT);
    CHECK(seen.Width == 2560 && seen.Height == 1440);

    D3D12_DESCRIPTOR_HEAP_DESC hd;
    memset(&hd, 0, sizeof(hd));
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    hd.NumDescriptors = 1;
    ID3D12DescriptorHeap* dsv_heap = nullptr;
    CHECK(SUCCEEDED(g_dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&dsv_heap))));
    if (!dsv_heap)
        return 1;
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsv_heap->GetCPUDescriptorHandleForHeapStart();
    D3D12_DEPTH_STENCIL_VIEW_DESC dsv_desc;
    memset(&dsv_desc, 0, sizeof(dsv_desc));
    dsv_desc.Format = static_cast<DXGI_FORMAT>(SK_FMT_GDKX_D16_UNORM_S8_UINT);
    dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    dsv_desc.Texture2D.MipSlice = 0;
    g_dev->CreateDepthStencilView(depth, &dsv_desc, dsv);
    printf("P4: CreateDepthStencilView fmt=118 ok\n");

    const UINT box = 8;
    D3D12_RESOURCE_DESC small = depth_desc;
    small.Width = box;
    small.Height = box;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout;
    UINT rows = 0;
    UINT64 row_bytes = 0;
    UINT64 total = 0;
    memset(&layout, 0, sizeof(layout));
    g_dev->GetCopyableFootprints(&small, 0, 1, 0, &layout, &rows, &row_bytes, &total);
    printf("P4: footprint 8x8 rows=%u row=%llu total=0x%llx rowpitch=%u\n", rows, (unsigned long long)row_bytes, (unsigned long long)total, layout.Footprint.RowPitch);
    CHECK(total != 0 && total != 0xffffffffffffffffull && total <= (1u << 20));
    if (!total || total == 0xffffffffffffffffull || total > (1u << 20))
        return 1;

    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = depth;
    barrier.Transition.Subresource = 0;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COMMON;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    g_list->ResourceBarrier(1, &barrier);
    g_list->ClearDepthStencilView(dsv, static_cast<D3D12_CLEAR_FLAGS>(D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL), 0.5f, 3, 0, nullptr);
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    g_list->ResourceBarrier(1, &barrier);

    ID3D12Resource* rb = sk_readback_buffer(total);
    CHECK(rb != nullptr);
    if (!rb)
        return 1;
    D3D12_TEXTURE_COPY_LOCATION dst;
    memset(&dst, 0, sizeof(dst));
    dst.pResource = rb;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint.Offset = 0;
    dst.PlacedFootprint.Footprint.Format = static_cast<DXGI_FORMAT>(SK_FMT_GDKX_D16_UNORM_S8_UINT);
    dst.PlacedFootprint.Footprint.Width = box;
    dst.PlacedFootprint.Footprint.Height = box;
    dst.PlacedFootprint.Footprint.Depth = 1;
    dst.PlacedFootprint.Footprint.RowPitch = layout.Footprint.RowPitch;
    D3D12_TEXTURE_COPY_LOCATION src;
    memset(&src, 0, sizeof(src));
    src.pResource = depth;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    src.SubresourceIndex = 0;
    const D3D12_BOX src_box = { 0, 0, 0, box, box, 1 };
    g_list->CopyTextureRegion(&dst, 0, 0, 0, &src, &src_box);
    CHECK(sk_submit());

    void* data = nullptr;
    D3D12_RANGE range = { 0, (SIZE_T)total };
    CHECK(SUCCEEDED(rb->Map(0, &range, &data)) && data != nullptr);
    if (data)
    {
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        UINT depth_ok = 0;
        UINT first[3] = { 0, 0, 0 };
        for (UINT64 i = 0; i + 3 < total; ++i)
            if (bytes[i] == 0 && bytes[i + 1] == 0 && bytes[i + 2] == 0 && bytes[i + 3] == 0x3f)
            {
                if (depth_ok < 3)
                    first[depth_ok] = static_cast<UINT>(i);
                ++depth_ok;
            }
        printf("P4: roundtrip depth 0.5 -> %u/%u texels in %llu readback bytes (footprint rowpitch=%u rows=%u; first row starts %u %u %u)\n",
            depth_ok, box * box, (unsigned long long)total, layout.Footprint.RowPitch, rows, first[0], first[1], first[2]);
        CHECK(depth_ok == box * box);
        CHECK(bytes[0] == 0 && bytes[3] == 0x3f && bytes[28] == 0 && bytes[31] == 0x3f);
        D3D12_RANGE written = { 0, 0 };
        rb->Unmap(0, &written);
    }

    printf("P4: stencil 3 cleared through the fmt=118 DSV; vkd3d exposes no stencil-plane buffer copy (an X32 footprint returns the depth plane), so the stencil byte is not read back here\n");
    printf("P4: guest D16 plane is 0xb40000 at 2560x1440 (16-bit depth plane plus 8-bit stencil plane); the PC resource is D32_FLOAT_S8X24_UINT and is not copied back\n");
    printf("P4: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
