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
typedef HRESULT(D3DAPI* sk_pfn_serialize_rs)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);

enum { SK_BENCH_ENTRIES = 128, SK_BENCH_BATCH = 2000, SK_BENCH_REPS = 7, SK_BENCH_THREADS = 8 };

struct sk_bench_ctx
{
    ID3D12Device11* dev;
    ID3D12RootSignature* rootsig;
    ID3D12GraphicsCommandList6* list;
    const UINT64* addresses;
    UINT entries;
    UINT thread;
    double ns_per_call;
};

static LARGE_INTEGER sk_freq;

static double sk_bench_list(sk_bench_ctx* ctx)
{
    double best = 0.0;
    for (int rep = 0; rep < SK_BENCH_REPS; ++rep)
    {
        LARGE_INTEGER a;
        LARGE_INTEGER b;
        QueryPerformanceCounter(&a);
        for (UINT i = 0; i < SK_BENCH_BATCH; ++i)
        {
            const UINT64 address = ctx->addresses ? ctx->addresses[(i + ctx->thread) % ctx->entries] : 0x1000;
            ctx->list->SetGraphicsRootConstantBufferView(i % 4, address);
        }
        QueryPerformanceCounter(&b);
        const double ns = (double)(b.QuadPart - a.QuadPart) * 1e9 / (double)sk_freq.QuadPart / (double)SK_BENCH_BATCH;
        if (rep == 0 || ns < best)
            best = ns;
    }
    return best;
}

static DWORD WINAPI sk_bench_thread(LPVOID param)
{
    sk_bench_ctx* ctx = static_cast<sk_bench_ctx*>(param);
    ID3D12CommandAllocator* alloc = nullptr;
    D3D12XBOX_COMMAND_LIST_DESC ld = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    if (FAILED(ctx->dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc))))
        return 1;
    if (FAILED(ctx->dev->CreateCommandListX(&ld, alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&ctx->list))))
    {
        alloc->Release();
        return 1;
    }
    ctx->list->SetGraphicsRootSignature(ctx->rootsig);
    ctx->ns_per_call = sk_bench_list(ctx);
    ctx->list->Release();
    alloc->Release();
    return 0;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("BV: FAIL load shim=%p xmem=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem));
        return 1;
    }
    QueryPerformanceFrequency(&sk_freq);
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    sk_pfn_u64 page_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_page_size"));
    sk_pfn_valloc xvalloc = reinterpret_cast<sk_pfn_valloc>(GetProcAddress(xmem, "XMemVirtualAlloc"));
    sk_pfn_alloc_pages xalloc_pages = reinterpret_cast<sk_pfn_alloc_pages>(GetProcAddress(xmem, "XMemAllocatePhysicalPages"));
    sk_pfn_map_pages xmap_pages = reinterpret_cast<sk_pfn_map_pages>(GetProcAddress(xmem, "XMemMapPhysicalPages"));
    sk_pfn_serialize_rs serialize_rs = reinterpret_cast<sk_pfn_serialize_rs>(GetProcAddress(shim, "D3D12SerializeVersionedRootSignature"));
    if (!create_device || !vm_fn || !page_size || !xvalloc || !xalloc_pages || !xmap_pages || !serialize_rs)
        return 1;
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    vm_fn(&vm);
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    ID3D12Device11* dev = nullptr;
    if (FAILED(create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev))) || !dev)
        return 1;

    D3D12_ROOT_PARAMETER root_param;
    memset(&root_param, 0, sizeof(root_param));
    root_param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    root_param.Descriptor.ShaderRegister = 0;
    root_param.Descriptor.RegisterSpace = 0;
    root_param.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC rs_desc;
    memset(&rs_desc, 0, sizeof(rs_desc));
    rs_desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
    rs_desc.Desc_1_0.NumParameters = 1;
    rs_desc.Desc_1_0.pParameters = &root_param;
    rs_desc.Desc_1_0.NumStaticSamplers = 0;
    rs_desc.Desc_1_0.pStaticSamplers = nullptr;
    rs_desc.Desc_1_0.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ID3DBlob* rs_blob = nullptr;
    ID3DBlob* rs_error = nullptr;
    ID3D12RootSignature* rootsig = nullptr;
    if (FAILED(serialize_rs(&rs_desc, &rs_blob, &rs_error)) || !rs_blob)
    {
        printf("BV: FAIL root signature serialization\n");
        return 1;
    }
    if (FAILED(dev->CreateRootSignature(1, rs_blob->GetBufferPointer(), rs_blob->GetBufferSize(), IID_ID3D12RootSignature, reinterpret_cast<void**>(&rootsig))))
    {
        printf("BV: FAIL CreateRootSignature\n");
        return 1;
    }
    enum { SK_BENCH_PAGES = SK_BENCH_ENTRIES + 4 };
    const ULONGLONG pg = page_size();
    const SIZE_T span = static_cast<SIZE_T>(pg) * SK_BENCH_PAGES;
    PVOID mapped = xvalloc(nullptr, span, 0x42000, 0x4, 0x1);
    if (!mapped || xvalloc(mapped, span, 0x20406000, 0x27, 0x4) != mapped)
    {
        printf("BV: FAIL could not reserve/commit %u arena pages\n", (unsigned)SK_BENCH_PAGES);
        return 1;
    }
    ULONG_PTR count = SK_BENCH_PAGES;
    ULONG_PTR pfn[SK_BENCH_PAGES];
    memset(pfn, 0, sizeof(pfn));
    if (!xalloc_pages(0, &count, pfn) || count != SK_BENCH_PAGES)
    {
        printf("BV: FAIL physical pages %llu/%u\n", (unsigned long long)count, (unsigned)SK_BENCH_PAGES);
        return 1;
    }
    if (xmap_pages(mapped, SK_BENCH_PAGES, pfn) != mapped)
        return 1;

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

    const UINT64 page_base = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped));
    UINT64 addresses[SK_BENCH_ENTRIES];
    ID3D12Resource* resources[SK_BENCH_ENTRIES];
    UINT placed = 0;
    memset(resources, 0, sizeof(resources));
    D3D12_HEAP_PROPERTIES committed_props;
    memset(&committed_props, 0, sizeof(committed_props));
    committed_props.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC committed_desc;
    memset(&committed_desc, 0, sizeof(committed_desc));
    committed_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    committed_desc.Width = 65536;
    committed_desc.Height = 1;
    committed_desc.DepthOrArraySize = 1;
    committed_desc.MipLevels = 1;
    committed_desc.SampleDesc.Count = 1;
    committed_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* committed = nullptr;
    UINT64 committed_va = 0;
    if (SUCCEEDED(dev->CreateCommittedResource(&committed_props, D3D12_HEAP_FLAG_NONE, &committed_desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&committed))))
        committed_va = committed->GetGPUVirtualAddress();
    for (UINT i = 0; i < SK_BENCH_ENTRIES; ++i)
    {
        const UINT64 location = page_base + (UINT64)i * pg + 0x40;
        if (SUCCEEDED(dev->CreatePlacedResourceX1(location, &desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&resources[i]))))
        {
            addresses[i] = resources[i]->GetGPUVirtualAddress();
            ++placed;
        }
        else
        {
            resources[i] = nullptr;
            addresses[i] = committed_va;
        }
    }
    printf("BV: placed %u/%u unaligned buffers (one page cover each when the shim serves them)\n", placed, (unsigned)SK_BENCH_ENTRIES);
    if (!committed_va && !placed)
    {
        printf("BV: FAIL no bindable address on this build\n");
        return 1;
    }

    UINT64 guest_addresses[SK_BENCH_ENTRIES];
    for (UINT i = 0; i < SK_BENCH_ENTRIES; ++i)
        guest_addresses[i] = page_base + (UINT64)i * pg + 0x40;
    sk_bench_ctx guest;
    memset(&guest, 0, sizeof(guest));
    guest.dev = dev;
    guest.rootsig = rootsig;
    guest.addresses = guest_addresses;
    guest.entries = SK_BENCH_ENTRIES;
    guest.thread = 0;
    if (sk_bench_thread(&guest) == 0)
        printf("BV: guest threads=1 ns_per_call=%.1f (arena addresses, one cover per page)\n", guest.ns_per_call);

    sk_bench_ctx one;
    memset(&one, 0, sizeof(one));
    one.dev = dev;
    one.rootsig = rootsig;
    one.addresses = addresses;
    one.entries = SK_BENCH_ENTRIES;
    one.thread = 0;
    if (sk_bench_thread(&one) != 0)
        return 1;
    printf("BV: threads=1 ns_per_call=%.1f\n", one.ns_per_call);

    sk_bench_ctx threads[SK_BENCH_THREADS];
    HANDLE handles[SK_BENCH_THREADS];
    memset(threads, 0, sizeof(threads));
    memset(handles, 0, sizeof(handles));
    for (UINT i = 0; i < SK_BENCH_THREADS; ++i)
    {
        threads[i].dev = dev;
        threads[i].rootsig = rootsig;
        threads[i].addresses = addresses;
        threads[i].entries = SK_BENCH_ENTRIES;
        threads[i].thread = i;
        handles[i] = CreateThread(nullptr, 0, sk_bench_thread, &threads[i], 0, nullptr);
    }
    double sum = 0.0;
    UINT ok = 0;
    for (UINT i = 0; i < SK_BENCH_THREADS; ++i)
    {
        if (!handles[i])
            continue;
        WaitForSingleObject(handles[i], 120000);
        CloseHandle(handles[i]);
        if (threads[i].ns_per_call > 0.0)
        {
            sum += threads[i].ns_per_call;
            ++ok;
        }
    }
    printf("BV: threads=%u listed=%u mean_ns_per_call=%.1f\n", ok, (unsigned)SK_BENCH_THREADS, ok ? sum / ok : 0.0);

    {
        UINT64 big_addresses[2] = { committed_va, committed_va };
        ID3D12Resource* bigres = nullptr;
        D3D12_RESOURCE_DESC1 big_desc = desc;
        big_desc.Width = 0x30000;
        const UINT64 big_base = page_base + static_cast<UINT64>(SK_BENCH_ENTRIES + 1) * pg;
        if (SUCCEEDED(dev->CreatePlacedResourceX1(big_base, &big_desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&bigres))) && bigres)
        {
            big_addresses[0] = bigres->GetGPUVirtualAddress() + 0x100;
            big_addresses[1] = bigres->GetGPUVirtualAddress() + 0x20100;
        }
        printf("BV: big_cover placed=%d\n", bigres != nullptr ? 1 : 0);
        sk_bench_ctx big_one;
        memset(&big_one, 0, sizeof(big_one));
        big_one.dev = dev;
        big_one.rootsig = rootsig;
        big_one.addresses = big_addresses;
        big_one.entries = 2;
        if (sk_bench_thread(&big_one) == 0)
            printf("BV: big_cover threads=1 ns_per_call=%.1f (offsets +0x100 and +0x20100)\n", big_one.ns_per_call);
        if (bigres)
            bigres->Release();
    }

    if (committed_va)
    {
        UINT64 miss_address = committed_va;
        sk_bench_ctx miss;
        memset(&miss, 0, sizeof(miss));
        miss.dev = dev;
        miss.rootsig = rootsig;
        miss.addresses = &miss_address;
        miss.entries = 1;
        if (sk_bench_thread(&miss) == 0)
            printf("BV: miss threads=1 ns_per_call=%.1f (committed address, 128 covers alive)\n", miss.ns_per_call);
        sk_bench_ctx miss_threads[SK_BENCH_THREADS];
        HANDLE miss_handles[SK_BENCH_THREADS];
        memset(miss_threads, 0, sizeof(miss_threads));
        memset(miss_handles, 0, sizeof(miss_handles));
        for (UINT i = 0; i < SK_BENCH_THREADS; ++i)
        {
            miss_threads[i].dev = dev;
            miss_threads[i].rootsig = rootsig;
            miss_threads[i].addresses = &miss_address;
            miss_threads[i].entries = 1;
            miss_threads[i].thread = i;
            miss_handles[i] = CreateThread(nullptr, 0, sk_bench_thread, &miss_threads[i], 0, nullptr);
        }
        double miss_sum = 0.0;
        UINT miss_ok = 0;
        for (UINT i = 0; i < SK_BENCH_THREADS; ++i)
        {
            if (!miss_handles[i])
                continue;
            WaitForSingleObject(miss_handles[i], 120000);
            CloseHandle(miss_handles[i]);
            if (miss_threads[i].ns_per_call > 0.0)
            {
                miss_sum += miss_threads[i].ns_per_call;
                ++miss_ok;
            }
        }
        printf("BV: miss threads=%u mean_ns_per_call=%.1f\n", miss_ok, miss_ok ? miss_sum / miss_ok : 0.0);
    }
    return 0;
}
