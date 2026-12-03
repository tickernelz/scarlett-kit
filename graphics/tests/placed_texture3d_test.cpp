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

#define CHECK(cond) do { if (!(cond)) { printf("P3: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("P3: ok %s\n", #cond); } while (0)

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

static bool sk_copy_texture_out(ID3D12Resource* tex, ID3D12Resource* rb, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT* layout)
{
    D3D12_TEXTURE_COPY_LOCATION dst;
    memset(&dst, 0, sizeof(dst));
    dst.pResource = rb;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint = *layout;
    D3D12_TEXTURE_COPY_LOCATION src;
    memset(&src, 0, sizeof(src));
    src.pResource = tex;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    src.SubresourceIndex = 0;
    g_list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    return sk_submit();
}

static UINT sk_compare_rows(const uint8_t* got, const uint8_t* guest, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT* layout, UINT rows, UINT64 total, UINT* checked)
{
    const UINT bytes = layout->Footprint.Width * (layout->Footprint.Format == DXGI_FORMAT_R8G8B8A8_UNORM ? 4u : 8u);
    const UINT64 slice = (UINT64)layout->Footprint.RowPitch * layout->Footprint.Height;
    const UINT depth = layout->Footprint.Depth ? layout->Footprint.Depth : 1;
    UINT bad = 0;
    UINT n = 0;
    for (UINT z = 0; z < depth; ++z)
        for (UINT r = 0; r < rows; ++r)
        {
            const UINT64 offset = (UINT64)z * slice + (UINT64)r * layout->Footprint.RowPitch;
            if (offset + bytes > total)
                continue;
            ++n;
            if (memcmp(got + offset, guest + offset, bytes) != 0)
                ++bad;
        }
    if (checked)
        *checked = n;
    return bad;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("P3: FAIL load shim=%p xmem=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem));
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
    printf("P3: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(g_dev));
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
    const SIZE_T span = 0x400000;
    PVOID mapped = xvalloc(nullptr, span, 0x42000, 0x4, 0x1);
    CHECK(mapped != nullptr);
    if (!mapped)
        return 1;
    CHECK(xvalloc(mapped, span, 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = span / pg;
    ULONG_PTR pfn[0x100] = { 0 };
    CHECK(xalloc_pages(0, &count, pfn) && count == span / pg);
    CHECK(xmap_pages(mapped, count, pfn) == mapped);
    const UINT64 base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped));
    const UINT64 loc3d = base + 0x10000;
    const UINT64 loc1d = base + 0x200000;
    printf("P3: window=0x%llx tex3d=0x%llx tex1d=0x%llx\n", (unsigned long long)base, (unsigned long long)loc3d, (unsigned long long)loc1d);

    D3D12_RESOURCE_DESC1 d3;
    memset(&d3, 0, sizeof(d3));
    d3.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D;
    d3.Width = 33;
    d3.Height = 33;
    d3.DepthOrArraySize = 33;
    d3.MipLevels = 1;
    d3.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    d3.SampleDesc.Count = 1;
    d3.Layout = static_cast<D3D12_TEXTURE_LAYOUT>(0x105);
    d3.Flags = static_cast<D3D12_RESOURCE_FLAGS>(0x300004);

    D3D12_RESOURCE_DESC fp3;
    memset(&fp3, 0, sizeof(fp3));
    fp3.Dimension = d3.Dimension;
    fp3.Width = d3.Width;
    fp3.Height = d3.Height;
    fp3.DepthOrArraySize = d3.DepthOrArraySize;
    fp3.MipLevels = d3.MipLevels;
    fp3.Format = d3.Format;
    fp3.SampleDesc = d3.SampleDesc;
    fp3.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT l3;
    memset(&l3, 0, sizeof(l3));
    UINT rows3 = 0;
    UINT64 row3 = 0;
    UINT64 total3 = 0;
    g_dev->GetCopyableFootprints(&fp3, 0, 1, 0, &l3, &rows3, &row3, &total3);
    printf("P3: footprint3d rows=%u row=%llu total=0x%llx depth=%u rowpitch=%u\n", rows3, (unsigned long long)row3, (unsigned long long)total3,
        l3.Footprint.Depth, l3.Footprint.RowPitch);
    CHECK(total3 > 0 && total3 <= span - 0x10000);
    if (!total3 || total3 > span - 0x10000)
        return 1;

    uint8_t* guest3 = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(loc3d));
    memset(guest3, 0, (size_t)total3);
    const UINT texel3 = 8;
    const UINT64 slice3 = (UINT64)l3.Footprint.RowPitch * l3.Footprint.Height;
    for (UINT z = 0; z < l3.Footprint.Depth; ++z)
        for (UINT y = 0; y < l3.Footprint.Height; ++y)
            for (UINT x = 0; x < l3.Footprint.Width; ++x)
            {
                uint8_t* p = guest3 + (UINT64)z * slice3 + (UINT64)y * l3.Footprint.RowPitch + (UINT64)x * texel3;
                const UINT32 a = z * 1000u + y * 33u + x;
                const UINT32 b = 0x3d000000u + z * 33u + y;
                memcpy(p, &a, 4);
                memcpy(p + 4, &b, 4);
            }

    ID3D12Resource* tex3 = nullptr;
    HRESULT hr = g_dev->CreatePlacedResourceX1(loc3d, &d3, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&tex3));
    printf("P3: CreatePlacedResourceX1 3D location=0x%llx dim=4 fmt=10 33x33x33 layout=0x105 hr=0x%08lx tex=%p\n",
        (unsigned long long)loc3d, (unsigned long)hr, static_cast<void*>(tex3));
    CHECK(SUCCEEDED(hr) && tex3 != nullptr);
    if (!tex3)
    {
        printf("P3: failures=%d\n", sk_failures);
        return 1;
    }
    CHECK(tex3->GetDesc().Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D && tex3->GetDesc().DepthOrArraySize == 33);

    ID3D12Resource* rb3 = sk_readback_buffer(total3);
    CHECK(rb3 != nullptr);
    if (!rb3)
        return 1;
    l3.Offset = 0;
    CHECK(sk_copy_texture_out(tex3, rb3, &l3));
    void* data3 = nullptr;
    D3D12_RANGE range3 = { 0, (SIZE_T)total3 };
    CHECK(SUCCEEDED(rb3->Map(0, &range3, &data3)) && data3 != nullptr);
    const uint8_t* got3 = static_cast<const uint8_t*>(data3);
    UINT rows3_checked = 0;
    const UINT bad_rows3 = got3 ? sk_compare_rows(got3, guest3, &l3, rows3, total3, &rows3_checked) : rows3;
    printf("P3: readback3d rows=%u slices=%u checked=%u bad_rows=%u\n", rows3, l3.Footprint.Depth, rows3_checked, bad_rows3);
    CHECK(bad_rows3 == 0);
    CHECK(rows3_checked == rows3 * l3.Footprint.Depth);
    UINT slice_ok = 0;
    if (got3)
        for (UINT z = 0; z < l3.Footprint.Depth; ++z)
        {
            const UINT32* p = reinterpret_cast<const UINT32*>(got3 + (UINT64)z * slice3 + (UINT64)(z % l3.Footprint.Height) * l3.Footprint.RowPitch + (UINT64)(z % l3.Footprint.Width) * texel3);
            if (p[0] == z * 1000u + (z % l3.Footprint.Height) * 33u + (z % l3.Footprint.Width))
                ++slice_ok;
        }
    printf("P3: slice identity %u/%u\n", slice_ok, l3.Footprint.Depth);
    CHECK(slice_ok == l3.Footprint.Depth);
    D3D12_RANGE written3 = { 0, 0 };
    rb3->Unmap(0, &written3);

    D3D12_RESOURCE_DESC1 d1;
    memset(&d1, 0, sizeof(d1));
    d1.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE1D;
    d1.Width = 64;
    d1.Height = 1;
    d1.DepthOrArraySize = 1;
    d1.MipLevels = 1;
    d1.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d1.SampleDesc.Count = 1;
    d1.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_RESOURCE_DESC fp1;
    memset(&fp1, 0, sizeof(fp1));
    fp1.Dimension = d1.Dimension;
    fp1.Width = d1.Width;
    fp1.Height = d1.Height;
    fp1.DepthOrArraySize = d1.DepthOrArraySize;
    fp1.MipLevels = d1.MipLevels;
    fp1.Format = d1.Format;
    fp1.SampleDesc = d1.SampleDesc;
    fp1.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT l1;
    memset(&l1, 0, sizeof(l1));
    UINT rows1 = 0;
    UINT64 row1 = 0;
    UINT64 total1 = 0;
    g_dev->GetCopyableFootprints(&fp1, 0, 1, 0, &l1, &rows1, &row1, &total1);
    printf("P3: footprint1d rows=%u row=%llu total=0x%llx\n", rows1, (unsigned long long)row1, (unsigned long long)total1);
    CHECK(total1 > 0 && total1 <= 0x10000);
    uint8_t* guest1 = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(loc1d));
    for (UINT i = 0; i < (UINT)total1; ++i)
        guest1[i] = static_cast<uint8_t>(0xa0 + (i & 0x3f));
    ID3D12Resource* tex1 = nullptr;
    hr = g_dev->CreatePlacedResourceX1(loc1d, &d1, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&tex1));
    printf("P3: CreatePlacedResourceX1 1D location=0x%llx dim=2 fmt=28 w=64 hr=0x%08lx tex=%p\n",
        (unsigned long long)loc1d, (unsigned long)hr, static_cast<void*>(tex1));
    CHECK(SUCCEEDED(hr) && tex1 != nullptr);
    if (tex1)
    {
        ID3D12Resource* rb1 = sk_readback_buffer(total1);
        CHECK(rb1 != nullptr);
        if (rb1)
        {
            l1.Offset = 0;
            CHECK(sk_copy_texture_out(tex1, rb1, &l1));
            void* data1 = nullptr;
            D3D12_RANGE range1 = { 0, (SIZE_T)total1 };
            CHECK(SUCCEEDED(rb1->Map(0, &range1, &data1)) && data1 != nullptr);
            UINT rows1_checked = 0;
            const UINT bad1 = data1 ? sk_compare_rows(static_cast<const uint8_t*>(data1), guest1, &l1, rows1, total1, &rows1_checked) : rows1;
            printf("P3: readback1d rows=%u checked=%u bad_rows=%u\n", rows1, rows1_checked, bad1);
            CHECK(bad1 == 0);
            CHECK(rows1_checked == rows1);
            D3D12_RANGE w1 = { 0, 0 };
            rb1->Unmap(0, &w1);
            rb1->Release();
        }
    }

    printf("P3: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
