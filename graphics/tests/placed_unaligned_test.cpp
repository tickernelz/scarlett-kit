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

#define CHECK(cond) do { if (!(cond)) { printf("PU: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PU: ok %s\n", #cond); } while (0)

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("PU: FAIL load shim=%p xmem=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem));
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
    printf("PU: graphics range 0x%llx..0x%llx\n", (unsigned long long)vm.MinimumValidGraphicsAddress, (unsigned long long)vm.MaximumValidGraphicsAddress);

    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    ID3D12Device11* dev = nullptr;
    const HRESULT dev_hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    printf("PU: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(dev));
    CHECK(SUCCEEDED(dev_hr) && dev);
    if (!dev)
        return 1;

    const ULONGLONG pg = page_size();
    CHECK(pg == 0x10000);
    PVOID mapped = xvalloc(nullptr, static_cast<SIZE_T>(pg), 0x42000, 0x4, 0x1);
    printf("PU: XMemVirtualAlloc(place) mapped=%p\n", mapped);
    CHECK(mapped != nullptr);
    if (!mapped)
        return 1;
    CHECK(xvalloc(mapped, static_cast<SIZE_T>(pg), 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = 1;
    ULONG_PTR pfn[1] = { 0 };
    CHECK(xalloc_pages(0, &count, pfn) && count == 1);
    CHECK(xmap_pages(mapped, 1, pfn) == mapped);

    const UINT64 page_base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped));
    const UINT64 addr_a = page_base + 0x6fc0;
    const UINT64 addr_b = page_base + 0x7f00;

    D3D12_RESOURCE_DESC1 desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = 16;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    ID3D12Resource* a = nullptr;
    ID3D12Resource* b = nullptr;
    HRESULT hr = dev->CreatePlacedResourceX1(addr_a, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&a));
    printf("PU: A location=0x%llx hr=0x%08lx resource=%p gpu_va=0x%llx width=0x%llx\n", (unsigned long long)addr_a, (unsigned long)hr, static_cast<void*>(a),
        (unsigned long long)(a ? a->GetGPUVirtualAddress() : 0), (unsigned long long)(a ? a->GetDesc().Width : 0));
    CHECK(SUCCEEDED(hr) && a != nullptr);
    hr = dev->CreatePlacedResourceX1(addr_b, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&b));
    printf("PU: B location=0x%llx hr=0x%08lx resource=%p gpu_va=0x%llx width=0x%llx\n", (unsigned long long)addr_b, (unsigned long)hr, static_cast<void*>(b),
        (unsigned long long)(b ? b->GetGPUVirtualAddress() : 0), (unsigned long long)(b ? b->GetDesc().Width : 0));
    CHECK(SUCCEEDED(hr) && b != nullptr);
    if (!a || !b)
        return 1;
    CHECK(a->GetGPUVirtualAddress() == addr_a);
    CHECK(b->GetGPUVirtualAddress() == addr_b);
    CHECK(a->GetDesc().Width == 16 && b->GetDesc().Width == 16);

    for (UINT i = 0; i < 16; ++i)
    {
        reinterpret_cast<volatile UINT8*>(static_cast<uintptr_t>(addr_a))[i] = static_cast<UINT8>(0xa0 + i);
        reinterpret_cast<volatile UINT8*>(static_cast<uintptr_t>(addr_b))[i] = static_cast<UINT8>(0xb0 + i);
    }

    D3D12_HEAP_PROPERTIES rbh;
    memset(&rbh, 0, sizeof(rbh));
    rbh.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rbd;
    memset(&rbd, 0, sizeof(rbd));
    rbd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rbd.Width = 32;
    rbd.Height = 1;
    rbd.DepthOrArraySize = 1;
    rbd.MipLevels = 1;
    rbd.SampleDesc.Count = 1;
    rbd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* rb = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommittedResource(&rbh, D3D12_HEAP_FLAG_NONE, &rbd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&rb))));
    ID3D12CommandQueue* queue = nullptr;
    const D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    CHECK(SUCCEEDED(dev->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue))));
    ID3D12CommandAllocator* alloc = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc))));
    D3D12XBOX_COMMAND_LIST_DESC ld = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    ID3D12GraphicsCommandList6* list = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommandListX(&ld, alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list))));
    if (!rb || !queue || !alloc || !list)
        return 1;
    list->CopyBufferRegion(rb, 0, a, 0, 16);
    list->CopyBufferRegion(rb, 16, b, 0, 16);
    CHECK(SUCCEEDED(list->Close()));
    ID3D12CommandList* lists[1] = { list };
    queue->ExecuteCommandLists(1, lists);
    ID3D12Fence* fence = nullptr;
    CHECK(SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence))));
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(SUCCEEDED(queue->Signal(fence, 1)));
    CHECK(SUCCEEDED(fence->SetEventOnCompletion(1, ev)));
    CHECK(WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0);
    CloseHandle(ev);

    UINT8 got[32];
    memset(got, 0, sizeof(got));
    void* data = nullptr;
    D3D12_RANGE range = { 0, 32 };
    CHECK(SUCCEEDED(rb->Map(0, &range, &data)) && data != nullptr);
    if (data)
    {
        memcpy(got, data, sizeof(got));
        D3D12_RANGE written = { 0, 0 };
        rb->Unmap(0, &written);
    }
    UINT ok_a = 0;
    UINT ok_b = 0;
    for (UINT i = 0; i < 16; ++i)
    {
        ok_a += got[i] == static_cast<UINT8>(0xa0 + i);
        ok_b += got[16 + i] == static_cast<UINT8>(0xb0 + i);
    }
    printf("PU: readback A %u/16 B %u/16 (patterns written after creation, so a copied resource reads stale bytes)\n", ok_a, ok_b);
    CHECK(ok_a == 16 && ok_b == 16);

    {
        D3D12_DESCRIPTOR_HEAP_DESC hd;
        memset(&hd, 0, sizeof(hd));
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        hd.NumDescriptors = 4;
        ID3D12DescriptorHeap* views = nullptr;
        CHECK(SUCCEEDED(dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&views))));
        if (views)
        {
            const UINT increment = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            const D3D12_CPU_DESCRIPTOR_HANDLE cpu = views->GetCPUDescriptorHandleForHeapStart();
            D3D12XBOX_SHADER_RESOURCE_VIEW_DESC raw;
            memset(&raw, 0, sizeof(raw));
            raw.Format = DXGI_FORMAT_R32_TYPELESS;
            raw.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
            raw.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            raw.Buffer.NumElements = 4;
            raw.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
            raw.ResourceLocation = addr_a;
            dev->CreatePlacedRawShaderResourceViewX(nullptr, &raw, cpu);
            D3D12XBOX_SHADER_RESOURCE_VIEW_DESC typed = raw;
            typed.Format = DXGI_FORMAT_R32_FLOAT;
            typed.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
            D3D12_CPU_DESCRIPTOR_HANDLE typed_cpu;
            typed_cpu.ptr = cpu.ptr + increment;
            dev->CreatePlacedRawShaderResourceViewX(nullptr, &typed, typed_cpu);
            printf("PU: raw and typed views at skew 0x6fc0 written\n");
            views->Release();
        }
    }

    ID3D12Resource* c = nullptr;
    ID3D12Resource* e = nullptr;
    ID3D12Resource* f = nullptr;
    hr = dev->CreatePlacedResourceX1(page_base, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&c));
    printf("PU: C aligned at page base=0x%llx hr=0x%08lx resource=%p gpu_va=0x%llx\n", (unsigned long long)page_base, (unsigned long)hr, static_cast<void*>(c),
        (unsigned long long)(c ? c->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && c != nullptr && c->GetGPUVirtualAddress() == page_base && c->GetDesc().Width == 16);
    if (c)
        a->Release();
    if (b)
        b->Release();
    hr = dev->CreatePlacedResourceX1(page_base + 0x100, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&e));
    printf("PU: E at page+0x100 after A and B were released hr=0x%08lx resource=%p gpu_va=0x%llx\n", (unsigned long)hr, static_cast<void*>(e),
        (unsigned long long)(e ? e->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && e != nullptr && e->GetGPUVirtualAddress() == page_base + 0x100 && e->GetDesc().Width == 16);
    if (c)
        c->Release();
    if (e)
        e->Release();
    hr = dev->CreatePlacedResourceX1(page_base + 0x200, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&f));
    printf("PU: F at page+0x200 after the cover was released hr=0x%08lx resource=%p gpu_va=0x%llx\n", (unsigned long)hr, static_cast<void*>(f),
        (unsigned long long)(f ? f->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && f != nullptr && f->GetGPUVirtualAddress() == page_base + 0x200 && f->GetDesc().Width == 16);
    if (f)
        f->Release();

    {
        const SIZE_T big_span = static_cast<SIZE_T>(pg) * 4;
        PVOID big = xvalloc(nullptr, big_span, 0x42000, 0x4, 0x1);
        CHECK(big != nullptr && xvalloc(big, big_span, 0x20406000, 0x27, 0x4) == big);
        ULONG_PTR big_count = 4;
        ULONG_PTR big_pfn[4] = { 0, 0, 0, 0 };
        CHECK(xalloc_pages(0, &big_count, big_pfn) && big_count == 4);
        CHECK(xmap_pages(big, 4, big_pfn) == big);
        const UINT64 big_base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(big));
        D3D12_RESOURCE_DESC1 big_desc = desc;
        big_desc.Width = 0x30000;
        ID3D12Resource* nest_x = nullptr;
        ID3D12Resource* nest_y = nullptr;
        hr = dev->CreatePlacedResourceX1(big_base + pg, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&nest_x));
        CHECK(SUCCEEDED(hr) && nest_x != nullptr);
        hr = dev->CreatePlacedResourceX1(big_base + 2 * pg, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&nest_y));
        CHECK(SUCCEEDED(hr) && nest_y != nullptr);
        printf("PU: nest X=0x%llx Y=0x%llx placed\n", (unsigned long long)(big_base + pg), (unsigned long long)(big_base + 2 * pg));
        ID3D12Resource* bigbuf = nullptr;
        hr = dev->CreatePlacedResourceX1(big_base + pg, &big_desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&bigbuf));
        printf("PU: big cover location=0x%llx width=0x30000 hr=0x%08lx resource=%p gpu_va=0x%llx\n", (unsigned long long)(big_base + pg), (unsigned long)hr,
            static_cast<void*>(bigbuf), (unsigned long long)(bigbuf ? bigbuf->GetGPUVirtualAddress() : 0));
        CHECK(SUCCEEDED(hr) && bigbuf != nullptr && bigbuf->GetGPUVirtualAddress() == big_base + pg);
        if (bigbuf)
        {
            const UINT64 va = bigbuf->GetGPUVirtualAddress();
            const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER params[2] = { { va + 0x100, 0x11111111u }, { va + 0x20100, 0x22222222u } };
            const D3D12_WRITEBUFFERIMMEDIATE_MODE modes[2] = { D3D12_WRITEBUFFERIMMEDIATE_MODE_DEFAULT, D3D12_WRITEBUFFERIMMEDIATE_MODE_DEFAULT };
            ID3D12CommandAllocator* big_alloc = nullptr;
            ID3D12GraphicsCommandList6* big_list = nullptr;
            CHECK(SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&big_alloc))));
            CHECK(SUCCEEDED(dev->CreateCommandListX(&ld, big_alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&big_list))));
            if (big_list)
            {
                big_list->WriteBufferImmediate(2, params, modes);
                CHECK(SUCCEEDED(big_list->Close()));
                ID3D12CommandList* big_lists[1] = { big_list };
                queue->ExecuteCommandLists(1, big_lists);
                HANDLE big_ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
                CHECK(SUCCEEDED(queue->Signal(fence, 2)));
                CHECK(SUCCEEDED(fence->SetEventOnCompletion(2, big_ev)));
                CHECK(WaitForSingleObject(big_ev, 30000) == WAIT_OBJECT_0);
                CloseHandle(big_ev);
                const UINT32 lo = *reinterpret_cast<volatile UINT32*>(static_cast<uintptr_t>(big_base + pg + 0x100));
                const UINT32 hi = *reinterpret_cast<volatile UINT32*>(static_cast<uintptr_t>(big_base + pg + 0x20100));
                printf("PU: big cover writes lo(+0x100)=0x%08x hi(+0x20100)=0x%08x\n", lo, hi);
                CHECK(lo == 0x11111111u && hi == 0x22222222u);
            }
            if (big_list)
                big_list->Release();
            if (big_alloc)
                big_alloc->Release();
            bigbuf->Release();
            if (nest_x)
                nest_x->Release();
            if (nest_y)
                nest_y->Release();
        }
    }
    printf("PU: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
