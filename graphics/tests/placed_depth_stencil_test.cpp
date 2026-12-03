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

    D3D12_RESOURCE_DESC msaa;
    memset(&msaa, 0, sizeof(msaa));
    msaa.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    msaa.Width = 1;
    msaa.Height = 1;
    msaa.DepthOrArraySize = 1;
    msaa.MipLevels = 1;
    msaa.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    msaa.SampleDesc.Count = 4;
    msaa.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    msaa.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    const D3D12_RESOURCE_ALLOCATION_INFO rt = g_dev->GetResourceAllocationInfo(0, 1, &msaa);
    printf("P4: GetResourceAllocationInfo rt 1x1 4xMSAA size=0x%llx alignment=0x%llx\n",
        (unsigned long long)rt.SizeInBytes, (unsigned long long)rt.Alignment);
    CHECK(rt.Alignment == 0x400000);
    CHECK(rt.SizeInBytes != 0xffffffffffffffffull);

    const UINT64 max_alignment = rt.Alignment > info.Alignment ? rt.Alignment : info.Alignment;
    const UINT64 rt_end = rt.SizeInBytes;
    const UINT64 depth_offset = ((rt_end + info.Alignment - 1) / info.Alignment) * info.Alignment;
    const UINT64 rt_first_total = ((depth_offset + info.SizeInBytes + max_alignment - 1) / max_alignment) * max_alignment;

    D3D12_RESOURCE_DESC batch[2] = { msaa, depth_desc };
    const D3D12_RESOURCE_ALLOCATION_INFO batch_info = g_dev->GetResourceAllocationInfo(0, 2, batch);
    printf("P4: GetResourceAllocationInfo batch[rt,118] size=0x%llx alignment=0x%llx expected size=0x%llx\n",
        (unsigned long long)batch_info.SizeInBytes, (unsigned long long)batch_info.Alignment, (unsigned long long)rt_first_total);
    CHECK(batch_info.SizeInBytes == rt_first_total);
    CHECK(batch_info.Alignment == max_alignment);

    D3D12_RESOURCE_DESC reversed[2] = { depth_desc, msaa };
    const D3D12_RESOURCE_ALLOCATION_INFO reversed_info = g_dev->GetResourceAllocationInfo(0, 2, reversed);
    const UINT64 rt_offset_reversed = ((info.SizeInBytes + rt.Alignment - 1) / rt.Alignment) * rt.Alignment;
    const UINT64 reversed_total = ((rt_offset_reversed + rt.SizeInBytes + max_alignment - 1) / max_alignment) * max_alignment;
    printf("P4: GetResourceAllocationInfo batch[118,rt] size=0x%llx alignment=0x%llx expected size=0x%llx\n",
        (unsigned long long)reversed_info.SizeInBytes, (unsigned long long)reversed_info.Alignment, (unsigned long long)reversed_total);
    CHECK(reversed_info.SizeInBytes == reversed_total);
    CHECK(reversed_info.Alignment == max_alignment);

    D3D12_RESOURCE_DESC invalid = depth_desc;
    invalid.Format = DXGI_FORMAT_UNKNOWN;
    D3D12_RESOURCE_DESC failed_batch[2] = { depth_desc, invalid };
    const D3D12_RESOURCE_ALLOCATION_INFO failed_info = g_dev->GetResourceAllocationInfo(0, 2, failed_batch);
    printf("P4: GetResourceAllocationInfo batch[118,invalid] size=0x%llx alignment=0x%llx\n",
        (unsigned long long)failed_info.SizeInBytes, (unsigned long long)failed_info.Alignment);
    CHECK(failed_info.SizeInBytes == 0xffffffffffffffffull);
    CHECK(failed_info.Alignment == 0);

    D3D12_FEATURE_DATA_FORMAT_SUPPORT support_118;
    memset(&support_118, 0, sizeof(support_118));
    support_118.Format = static_cast<DXGI_FORMAT>(SK_FMT_GDKX_D16_UNORM_S8_UINT);
    const HRESULT support_118_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &support_118, sizeof(support_118));
    D3D12_FEATURE_DATA_FORMAT_SUPPORT support_20;
    memset(&support_20, 0, sizeof(support_20));
    support_20.Format = static_cast<DXGI_FORMAT>(SK_FMT_PC_D32_FLOAT_S8X24_UINT);
    const HRESULT support_20_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &support_20, sizeof(support_20));
    printf("P4: CheckFeatureSupport FORMAT_SUPPORT 118 hr=0x%08lx support1=0x%x support2=0x%x format=%u; 20 hr=0x%08lx support1=0x%x support2=0x%x\n",
        (unsigned long)support_118_hr, (unsigned)support_118.Support1, (unsigned)support_118.Support2, (unsigned)support_118.Format,
        (unsigned long)support_20_hr, (unsigned)support_20.Support1, (unsigned)support_20.Support2);
    CHECK(SUCCEEDED(support_118_hr) && SUCCEEDED(support_20_hr));
    CHECK(static_cast<UINT>(support_118.Format) == SK_FMT_GDKX_D16_UNORM_S8_UINT);
    CHECK(support_118.Support1 == support_20.Support1 && support_118.Support2 == support_20.Support2);

    for (UINT i = 0; i < 3; ++i)
    {
        const UINT guest = 118 + i;
        const UINT pc = 20 + i;
        D3D12_FEATURE_DATA_FORMAT_SUPPORT guest_support;
        memset(&guest_support, 0, sizeof(guest_support));
        guest_support.Format = static_cast<DXGI_FORMAT>(guest);
        D3D12_FEATURE_DATA_FORMAT_SUPPORT pc_support;
        memset(&pc_support, 0, sizeof(pc_support));
        pc_support.Format = static_cast<DXGI_FORMAT>(pc);
        const HRESULT guest_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &guest_support, sizeof(guest_support));
        const HRESULT pc_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &pc_support, sizeof(pc_support));
        printf("P4: CheckFeatureSupport FORMAT_SUPPORT %u -> %u hr=0x%08lx/0x%08lx support1=0x%x/0x%x format=%u\n",
            guest, pc, (unsigned long)guest_hr, (unsigned long)pc_hr, (unsigned)guest_support.Support1, (unsigned)pc_support.Support1, (unsigned)guest_support.Format);
        CHECK(SUCCEEDED(guest_hr) && SUCCEEDED(pc_hr));
        CHECK(static_cast<UINT>(guest_support.Format) == guest);
        CHECK(guest_support.Support1 == pc_support.Support1 && guest_support.Support2 == pc_support.Support2);
    }

    D3D12_FEATURE_DATA_FORMAT_SUPPORT support_116;
    memset(&support_116, 0, sizeof(support_116));
    support_116.Format = static_cast<DXGI_FORMAT>(116);
    const HRESULT support_116_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &support_116, sizeof(support_116));
    printf("P4: CheckFeatureSupport FORMAT_SUPPORT 116 hr=0x%08lx support1=0x%x support2=0x%x format=%u\n",
        (unsigned long)support_116_hr, (unsigned)support_116.Support1, (unsigned)support_116.Support2, (unsigned)support_116.Format);
    CHECK(SUCCEEDED(support_116_hr));
    CHECK(static_cast<UINT>(support_116.Format) == 116);
    CHECK(support_116.Support1 == static_cast<D3D12_FORMAT_SUPPORT1>(0) && support_116.Support2 == static_cast<D3D12_FORMAT_SUPPORT2>(0));

    D3D12_FEATURE_DATA_FORMAT_INFO info_118;
    memset(&info_118, 0, sizeof(info_118));
    info_118.Format = static_cast<DXGI_FORMAT>(SK_FMT_GDKX_D16_UNORM_S8_UINT);
    const HRESULT info_118_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_INFO, &info_118, sizeof(info_118));
    D3D12_FEATURE_DATA_FORMAT_INFO info_20;
    memset(&info_20, 0, sizeof(info_20));
    info_20.Format = static_cast<DXGI_FORMAT>(SK_FMT_PC_D32_FLOAT_S8X24_UINT);
    const HRESULT info_20_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_INFO, &info_20, sizeof(info_20));
    D3D12_FEATURE_DATA_FORMAT_INFO info_116;
    memset(&info_116, 0, sizeof(info_116));
    info_116.Format = static_cast<DXGI_FORMAT>(116);
    const HRESULT info_116_hr = g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_INFO, &info_116, sizeof(info_116));
    printf("P4: CheckFeatureSupport FORMAT_INFO 118 hr=0x%08lx planes=%u format=%u; 20 planes=%u; 116 hr=0x%08lx planes=%u format=%u\n",
        (unsigned long)info_118_hr, (unsigned)info_118.PlaneCount, (unsigned)info_118.Format, (unsigned)info_20.PlaneCount,
        (unsigned long)info_116_hr, (unsigned)info_116.PlaneCount, (unsigned)info_116.Format);
    CHECK(SUCCEEDED(info_118_hr) && SUCCEEDED(info_20_hr) && SUCCEEDED(info_116_hr));
    CHECK(static_cast<UINT>(info_118.Format) == SK_FMT_GDKX_D16_UNORM_S8_UINT);
    CHECK(info_118.PlaneCount == info_20.PlaneCount);
    CHECK(static_cast<UINT>(info_116.Format) == 116 && info_116.PlaneCount == 0);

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

    D3D12_RESOURCE_DESC1 msaa1;
    memset(&msaa1, 0, sizeof(msaa1));
    msaa1.Dimension = msaa.Dimension;
    msaa1.Width = msaa.Width;
    msaa1.Height = msaa.Height;
    msaa1.DepthOrArraySize = msaa.DepthOrArraySize;
    msaa1.MipLevels = msaa.MipLevels;
    msaa1.Format = msaa.Format;
    msaa1.SampleDesc = msaa.SampleDesc;
    msaa1.Layout = msaa.Layout;
    msaa1.Flags = msaa.Flags;
    D3D12_RESOURCE_DESC1 batch1[2] = { msaa1, d1 };
    D3D12_RESOURCE_ALLOCATION_INFO1 per[2];
    memset(per, 0, sizeof(per));
    const D3D12_RESOURCE_ALLOCATION_INFO batch2 = g_dev->GetResourceAllocationInfo2(0, 2, batch1, per);
    printf("P4: GetResourceAllocationInfo2 batch[rt,118] size=0x%llx alignment=0x%llx per0(off=0x%llx size=0x%llx align=0x%llx) per1(off=0x%llx size=0x%llx align=0x%llx)\n",
        (unsigned long long)batch2.SizeInBytes, (unsigned long long)batch2.Alignment,
        (unsigned long long)per[0].Offset, (unsigned long long)per[0].SizeInBytes, (unsigned long long)per[0].Alignment,
        (unsigned long long)per[1].Offset, (unsigned long long)per[1].SizeInBytes, (unsigned long long)per[1].Alignment);
    CHECK(batch2.SizeInBytes == rt_first_total);
    CHECK(batch2.Alignment == max_alignment);
    CHECK(per[0].Offset == 0 && per[0].SizeInBytes == rt.SizeInBytes && per[0].Alignment == rt.Alignment);
    CHECK(per[1].Offset == depth_offset && per[1].SizeInBytes == info.SizeInBytes && per[1].Alignment == info.Alignment);

    D3D12_RESOURCE_DESC1 invalid1 = d1;
    invalid1.Format = DXGI_FORMAT_UNKNOWN;
    D3D12_RESOURCE_DESC1 failed1[2] = { d1, invalid1 };
    D3D12_RESOURCE_ALLOCATION_INFO1 failed_per[2];
    memset(failed_per, 0, sizeof(failed_per));
    const D3D12_RESOURCE_ALLOCATION_INFO failed2 = g_dev->GetResourceAllocationInfo2(0, 2, failed1, failed_per);
    printf("P4: GetResourceAllocationInfo2 batch[118,invalid] size=0x%llx alignment=0x%llx per0 size=0x%llx per1 size=0x%llx\n",
        (unsigned long long)failed2.SizeInBytes, (unsigned long long)failed2.Alignment,
        (unsigned long long)failed_per[0].SizeInBytes, (unsigned long long)failed_per[1].SizeInBytes);
    CHECK(failed2.SizeInBytes == 0xffffffffffffffffull);
    CHECK(failed2.Alignment == 0);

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
