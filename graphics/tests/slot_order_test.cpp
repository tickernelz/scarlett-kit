#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"
#include "../xbox_side/xbox_objects.h"
#include "../xbox_side/sk_compute_pso.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

typedef PVOID(WINAPI* sk_hook_alloc_routine)(SIZE_T, ULONGLONG);
typedef VOID(WINAPI* sk_hook_free_routine)(PVOID, ULONGLONG);
struct sk_allocation_hooks
{
    sk_hook_alloc_routine alloc;
    sk_hook_free_routine free_fn;
};

enum { SK_HOOK_PAGES = 256 };
static PUCHAR sk_hook_region;
static LONG64 sk_hook_offset;
static LONG sk_hook_state;
static ULONG_PTR sk_hook_pfns[SK_HOOK_PAGES];

static bool sk_hook_ensure_region()
{
    if (sk_hook_state == 2)
        return sk_hook_region != nullptr;
    if (InterlockedCompareExchange(&sk_hook_state, 1, 0) != 0)
    {
        while (sk_hook_state == 1)
            SwitchToThread();
        return sk_hook_region != nullptr;
    }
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
    printf("xmem hook region: base=%p replaced=%d allocated=%d count=%llu mapped=%d\n", base, replaced ? 1 : 0, allocated ? 1 : 0, (unsigned long long)count, mapped ? 1 : 0);
    if (mapped)
        sk_hook_region = static_cast<PUCHAR>(base);
    InterlockedExchange(&sk_hook_state, 2);
    return sk_hook_region != nullptr;
}

static PVOID WINAPI sk_hook_alloc(SIZE_T size, ULONGLONG attributes)
{
    if (!sk_hook_ensure_region())
        return nullptr;
    LONG64 bytes = (LONG64)((size + 0xFFFF) & ~(SIZE_T)0xFFFF);
    if (bytes == 0)
        bytes = 0x10000;
    LONG64 offset = InterlockedExchangeAdd64(&sk_hook_offset, bytes);
    if (offset + bytes > (LONG64)SK_HOOK_PAGES * 0x10000)
        return nullptr;
    printf("xmem hook alloc: size=%llu attributes=0x%llx block=%p\n", (unsigned long long)size, (unsigned long long)attributes, sk_hook_region + offset);
    return sk_hook_region + offset;
}

static VOID WINAPI sk_hook_free(PVOID address, ULONGLONG attributes)
{
    (void)address;
    (void)attributes;
}

extern "C" __declspec(dllexport) sk_allocation_hooks __XMemAllocationHooks__ = { sk_hook_alloc, sk_hook_free };

static const D3D12_COMMAND_QUEUE_DESC sk_direct_queue = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
static D3D12_HEAP_PROPERTIES sk_default_hp;
static D3D12_RESOURCE_DESC sk_buffer_desc_4096;

static void sk_init_static_descs()
{
    memset(&sk_default_hp, 0, sizeof(sk_default_hp));
    sk_default_hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    memset(&sk_buffer_desc_4096, 0, sizeof(sk_buffer_desc_4096));
    sk_buffer_desc_4096.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    sk_buffer_desc_4096.Width = 4096;
    sk_buffer_desc_4096.Height = 1;
    sk_buffer_desc_4096.DepthOrArraySize = 1;
    sk_buffer_desc_4096.MipLevels = 1;
    sk_buffer_desc_4096.SampleDesc.Count = 1;
    sk_buffer_desc_4096.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
}

static unsigned char* sk_read_file(const char* path, size_t* size)
{
    *size = 0;
    FILE* f = fopen(path, "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0)
    {
        fclose(f);
        return nullptr;
    }
    unsigned char* data = static_cast<unsigned char*>(malloc((size_t)n));
    const size_t got = data ? fread(data, 1, (size_t)n, f) : 0;
    fclose(f);
    if (!data || got != (size_t)n)
    {
        free(data);
        return nullptr;
    }
    *size = (size_t)n;
    return data;
}

struct sk_chain
{
    ID3D12Device11* dev;
    ID3D12CommandQueue* queue;
    ID3D12CommandAllocator* alloc;
    ID3D12GraphicsCommandList* list;
    ID3D12DescriptorHeap* rtv_heap;
    ID3D12Resource* rt;
    ID3D12Resource* buf;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv0;
    UINT rtv_inc;
};

static bool sk_build_chain(sk_pfn_create_device create_device, sk_chain* c)
{
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = D3D12_SDK_VERSION;
    c->dev = nullptr;
    HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&c->dev));
    printf("D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)hr, c->dev);
    CHECK(SUCCEEDED(hr));
    CHECK(c->dev != nullptr);
    if (!c->dev)
        return false;
    CHECK(c->dev->DeviceFunction() == reinterpret_cast<D3D12Device_Function_Table*>(c->dev->m_pFunction));
    CHECK(c->dev->Device11Function() == reinterpret_cast<D3D12Device11_Function_Table*>(c->dev->m_pFunction));
    CHECK(c->dev->GetNodeCount() == 1);
    D3D12_FEATURE_DATA_D3D12_OPTIONS opt;
    memset(&opt, 0xcc, sizeof(opt));
    CHECK(SUCCEEDED(c->dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &opt, sizeof(opt))));
    printf("CheckFeatureSupport OPTIONS: ASTCProfile=%u ResourceHeapTier=%u TiledResourcesTier=%u CrossNode=%u\n", opt.ASTCProfile, opt.ResourceHeapTier, opt.TiledResourcesTier, opt.CrossNodeSharingTier);
    CHECK(opt.ASTCProfile == D3D12_ASTC_PROFILE_NOT_SUPPORTED);
    CHECK(opt.ResourceHeapTier == D3D12_RESOURCE_HEAP_TIER_1 || opt.ResourceHeapTier == D3D12_RESOURCE_HEAP_TIER_2);
    CHECK(opt.TiledResourcesTier != 0);
    D3D12_FEATURE_DATA_SHADER_MODEL sm;
    memset(&sm, 0xcc, sizeof(sm));
    CHECK(SUCCEEDED(c->dev->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &sm, sizeof(sm))));
    printf("CheckFeatureSupport SHADER_MODEL: %u\n", sm.HighestShaderModel);
    CHECK(sm.HighestShaderModel >= D3D_SHADER_MODEL_6_0);
    D3D12_FEATURE_DATA_D3D12_OPTIONS junk;
    memset(&junk, 0xcc, sizeof(junk));
    CHECK(c->dev->CheckFeatureSupport(D3D12_FEATURE_SHADER_CACHE, &junk, sizeof(junk)) == E_NOTIMPL);
    c->rtv_inc = c->dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    printf("increment RTV=%u CBV=%u\n", c->rtv_inc, c->dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV));
    CHECK(c->rtv_inc > 0);
    c->queue = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateCommandQueue(&sk_direct_queue, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&c->queue))));
    c->alloc = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&c->alloc))));
    c->list = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, c->alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&c->list))));
    D3D12_DESCRIPTOR_HEAP_DESC hd;
    memset(&hd, 0, sizeof(hd));
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    hd.NumDescriptors = 2;
    c->rtv_heap = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&c->rtv_heap))));
    c->rtv0 = c->rtv_heap->GetCPUDescriptorHandleForHeapStart();
    D3D12_DESCRIPTOR_HEAP_DESC back = c->rtv_heap->GetDesc();
    printf("heap GetDesc type=%u num=%u flags=%u node=%u\n", back.Type, back.NumDescriptors, back.Flags, back.NodeMask);
    CHECK(back.Type == D3D12_DESCRIPTOR_HEAP_TYPE_RTV && back.NumDescriptors == 2 && back.Flags == 0 && back.NodeMask == 0);
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rd;
    memset(&rd, 0, sizeof(rd));
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    rd.Width = 64;
    rd.Height = 64;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    c->rt = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&c->rt))));
    D3D12_RESOURCE_DESC rt_desc = c->rt->GetDesc();
    printf("resource GetDesc dim=%u w=%llu h=%u fmt=%u flags=%u\n", rt_desc.Dimension, (unsigned long long)rt_desc.Width, rt_desc.Height, rt_desc.Format, rt_desc.Flags);
    CHECK(rt_desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D && rt_desc.Width == 64 && rt_desc.Height == 64 && rt_desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM && rt_desc.Flags == D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    {
        D3D12_RESOURCE_DESC fd;
        memset(&fd, 0, sizeof(fd));
        fd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        fd.Width = 256;
        fd.Height = 1;
        fd.DepthOrArraySize = 1;
        fd.MipLevels = 1;
        fd.SampleDesc.Count = 1;
        fd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        fd.Flags = static_cast<D3D12_RESOURCE_FLAGS>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE | D3D12XBOX_RESOURCE_FLAG_PREFER_INDEX_BUFFER);
        ID3D12Resource* flagged = nullptr;
        HRESULT fhr = c->dev->CreateCommittedResource(&sk_default_hp, D3D12_HEAP_FLAG_NONE, &fd, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&flagged));
        uint32_t back = (SUCCEEDED(fhr) && flagged) ? static_cast<uint32_t>(flagged->GetDesc().Flags) : 0xDEADu;
        printf("XS flags 0x%08x come back from GetDesc as 0x%08x hr=0x%08lx\n", (unsigned)fd.Flags, back, (unsigned long)fhr);
        CHECK(SUCCEEDED(fhr) && back == static_cast<uint32_t>(fd.Flags));
        if (flagged)
            flagged->Release();
    }
    D3D12_RESOURCE_DESC buf_desc;
    memset(&buf_desc, 0, sizeof(buf_desc));
    buf_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buf_desc.Width = 4096;
    buf_desc.Height = 1;
    buf_desc.DepthOrArraySize = 1;
    buf_desc.MipLevels = 1;
    buf_desc.SampleDesc.Count = 1;
    buf_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    c->buf = nullptr;
    CHECK(SUCCEEDED(c->dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &buf_desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&c->buf))));
    CHECK(c->buf->GetGPUVirtualAddress() != 0);
    return sk_failures == 0;
}

static void sk_release_chain(sk_chain* c)
{
    CHECK(c->list->Release() == 0);
    CHECK(c->queue->Release() == 0);
    CHECK(c->rtv_heap->Release() == 0);
    CHECK(c->rt->Release() == 0);
    CHECK(c->buf->Release() == 0);
    CHECK(c->alloc->Release() == 0);
    CHECK(c->dev->Release() == 0);
}


static void sk_barrier_bench(sk_pfn_create_device create_device, const char* label)
{
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = D3D12_SDK_VERSION;
    ID3D12Device11* dev = nullptr;
    HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    if (FAILED(hr) || !dev)
    {
        printf("barrier bench %s: device creation failed hr=0x%08lx\n", label, (unsigned long)hr);
        return;
    }
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* queue = nullptr;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    ID3D12Resource* res[2] = { nullptr, nullptr };
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    hr = dev->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue));
    if (SUCCEEDED(hr))
        hr = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc));
    if (SUCCEEDED(hr))
        hr = dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&list));
    if (SUCCEEDED(hr))
        hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence));
    for (int r = 0; r < 2 && SUCCEEDED(hr); ++r)
    {
        D3D12_HEAP_PROPERTIES hp;
        memset(&hp, 0, sizeof(hp));
        hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC rd;
        memset(&rd, 0, sizeof(rd));
        rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        rd.Width = 65536;
        rd.Height = 1;
        rd.DepthOrArraySize = 1;
        rd.MipLevels = 1;
        rd.SampleDesc.Count = 1;
        rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&res[r]));
    }
    if (FAILED(hr) || !ev)
    {
        printf("barrier bench %s: chain creation failed hr=0x%08lx\n", label, (unsigned long)hr);
    }
    else
    {
        hr = list->Close();
        const UINT counts[3] = { 1, 16, 256 };
        const int reps = 5;
        for (int ci = 0; ci < 3; ++ci)
        {
            const UINT n = counts[ci];
            double record[5], submit[5];
            for (int rep = 0; rep < reps; ++rep)
            {
                D3D12_RESOURCE_BARRIER barriers[256];
                memset(barriers, 0, sizeof(barriers));
                for (UINT i = 0; i < n; ++i)
                {
                    barriers[i].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
                    barriers[i].Transition.pResource = res[rep & 1];
                    barriers[i].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
                    barriers[i].Transition.StateBefore = D3D12_RESOURCE_STATE_COMMON;
                    barriers[i].Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
                }
                hr = list->Reset(alloc, nullptr);
                LARGE_INTEGER t0, t1, t2, freq;
                QueryPerformanceCounter(&t0);
                reinterpret_cast<D3D12GraphicsCommandList_Function_Table*>(list->m_pFunction)->ResourceBarrier(list, n, barriers);
                QueryPerformanceCounter(&t1);
                if (SUCCEEDED(list->Close()))
                {
                    ID3D12CommandList* lists[1] = { list };
                    queue->ExecuteCommandLists(1, lists);
                    const UINT64 value = UINT64(1000 + ci * 10 + rep);
                    queue->Signal(fence, value);
                    fence->SetEventOnCompletion(value, ev);
                    WaitForSingleObject(ev, 30000);
                }
                QueryPerformanceCounter(&t2);
                QueryPerformanceFrequency(&freq);
                record[rep] = double(t1.QuadPart - t0.QuadPart) * 1e6 / double(freq.QuadPart);
                submit[rep] = double(t2.QuadPart - t1.QuadPart) * 1e6 / double(freq.QuadPart);
            }
            for (int a = 1; a < reps; ++a)
            {
                double key = record[a];
                int b = a - 1;
                while (b >= 0 && record[b] > key)
                {
                    record[b + 1] = record[b];
                    --b;
                }
                record[b + 1] = key;
            }
            for (int a = 1; a < reps; ++a)
            {
                double key = submit[a];
                int b = a - 1;
                while (b >= 0 && submit[b] > key)
                {
                    submit[b + 1] = submit[b];
                    --b;
                }
                submit[b + 1] = key;
            }
            printf("barrier bench %s n=%u record median=%.1f us (min %.1f, max %.1f) submit+observe median=%.1f us (min %.1f, max %.1f)\n", label, n, record[2], record[0], record[4], submit[2], submit[0], submit[4]);
        }
    }
    if (ev)
        CloseHandle(ev);
    if (fence)
        fence->Release();
    for (int r = 0; r < 2; ++r)
        if (res[r])
            res[r]->Release();
    if (list)
        list->Release();
    if (alloc)
        alloc->Release();
    if (queue)
        queue->Release();
    dev->Release();
}

static void sk_prime_display_cache(void)
{
    DISPLAY_DEVICEW dd;
    memset(&dd, 0, sizeof(dd));
    dd.cb = sizeof(dd);
    EnumDisplayDevicesW(nullptr, 0, &dd, 0);
}

int main()
{
    HMODULE mod = LoadLibraryA("d3d12_xs.dll");
    CHECK(mod != nullptr);
    if (!mod)
    {
        printf("d3d12_xs.dll not loadable: %lu\n", GetLastError());
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(mod, "D3D12XboxCreateDevice"));
    CHECK(create_device != nullptr);
    sk_prime_display_cache();
    if (create_device)
        sk_barrier_bench(create_device, "build-under-test");
    CHECK(GetProcAddress(mod, "D3D12ConfigureVirtualMemoryX") != nullptr);
    CHECK(GetProcAddress(mod, "D3D12SerializeVersionedRootSignature") != nullptr);

    sk_init_static_descs();
    sk_chain c;
    memset(&c, 0, sizeof(c));
    if (!sk_build_chain(create_device, &c))
    {
        printf("slot_order_test: chain build failed (%d failure(s))\n", sk_failures);
        return 1;
    }

    D3D12_RENDER_TARGET_VIEW_DESC rtvd;
    memset(&rtvd, 0, sizeof(rtvd));
    rtvd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    rtvd.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    rtvd.Texture2D.MipSlice = 0;
    c.dev->CreateRenderTargetView(c.rt, &rtvd, c.rtv0);
    D3D12_CPU_DESCRIPTOR_HANDLE rtv1;
    rtv1.ptr = c.rtv0.ptr + c.rtv_inc;
    c.dev->CopyDescriptorsSimple(1, rtv1, c.rtv0, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    c.list->OMSetRenderTargets(1, &rtv1, FALSE, nullptr);
    const FLOAT color[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
    c.list->ClearRenderTargetView(rtv1, color, 0, nullptr);
    CHECK(c.list->GetType() == D3D12_COMMAND_LIST_TYPE_DIRECT);
    CHECK(c.queue->m_Type == D3D12_COMMAND_LIST_TYPE_DIRECT);
    ID3D12Device* owner = nullptr;
    c.list->GetDevice(IID_ID3D12Device, reinterpret_cast<void**>(&owner));
    CHECK(owner == reinterpret_cast<ID3D12Device*>(c.dev));
    CHECK(SUCCEEDED(c.list->Close()));
    ID3D12CommandList* lists[1] = { c.list };
    c.queue->ExecuteCommandLists(1, lists);
    CHECK(c.dev->GetDeviceRemovedReason() == S_OK);
    CHECK(owner->Release() == 7);
    sk_release_chain(&c);

    sk_chain d;
    memset(&d, 0, sizeof(d));
    if (sk_build_chain(create_device, &d))
    {
        D3D12_RENDER_TARGET_VIEW_DESC rtvd;
        memset(&rtvd, 0, sizeof(rtvd));
        rtvd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        rtvd.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        d.dev->CreateRenderTargetView(d.rt, &rtvd, d.rtv0);
        D3D12_VIEWPORT vp = { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f };
        D3D12_RECT scissor = { 0, 0, 64, 64 };
        d.list->RSSetViewports(1, &vp);
        d.list->RSSetScissorRects(1, &scissor);
        d.list->OMSetRenderTargets(1, &d.rtv0, FALSE, nullptr);
        d.list->ClearRenderTargetView(d.rtv0, color, 0, nullptr);
        CHECK(d.list->m_Putter.m_pCurrent == nullptr && d.list->m_Putter.m_pLimit_Draw == nullptr);
        d.list->DrawInstanced(3, 1, 0, 0);
        d.list->Dispatch(1, 1, 1);
        printf("after inline DrawInstanced+Dispatch: m_pFunction=%p m_pCurrent=%p m_pLimit_Draw=%p\n", d.list->m_pFunction, d.list->m_Putter.m_pCurrent, d.list->m_Putter.m_pLimit_Draw);
        CHECK(d.list->m_pFunction != nullptr);
        CHECK(d.list->m_Putter.m_pCurrent == nullptr && d.list->m_Putter.m_pLimit_Draw == nullptr);
        HRESULT hr = d.list->Close();
        printf("Close after DrawInstanced hr=0x%08lx\n", (unsigned long)hr);
        CHECK(hr == S_OK);
        CHECK(d.dev->GetDeviceRemovedReason() == S_OK);
        sk_release_chain(&d);
    }

    sk_chain e;
    memset(&e, 0, sizeof(e));
    if (sk_build_chain(create_device, &e))
    {
        D3D12_GRAPHICS_PIPELINE_STATE_DESC gpsd;
        memset(&gpsd, 0, sizeof(gpsd));
        ID3D12PipelineState* pso = reinterpret_cast<ID3D12PipelineState*>(0x1);
        CHECK(e.dev->CreateGraphicsPipelineState(&gpsd, IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso)) == E_NOTIMPL);
        ID3D12CommandList* bundle = reinterpret_cast<ID3D12CommandList*>(0x1);
        ID3D12CommandAllocator* alloc2 = nullptr;
        CHECK(SUCCEEDED(e.dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_BUNDLE, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc2))));
        HRESULT bundle_hr = e.dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_BUNDLE, alloc2, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&bundle));
        printf("CreateCommandList(BUNDLE) hr=0x%08lx bundle=%p\n", (unsigned long)bundle_hr, bundle);
        CHECK(SUCCEEDED(bundle_hr) && bundle != nullptr && bundle != reinterpret_cast<ID3D12CommandList*>(0x1));
        if (SUCCEEDED(bundle_hr) && bundle && bundle != reinterpret_cast<ID3D12CommandList*>(0x1))
            CHECK(bundle->Release() == 0);
        void* foreign = reinterpret_cast<void*>(0x1);
        CHECK(e.dev->QueryInterface(IID_IDXGIFactory, &foreign) == E_NOINTERFACE);
        CHECK(foreign == nullptr);
        CHECK(e.dev->CreateCommandQueue(&sk_direct_queue, IID_ID3D12CommandQueue, nullptr) == E_POINTER);
        CHECK(e.dev->CreateDescriptorHeap(nullptr, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&foreign)) == E_INVALIDARG);
        CHECK(e.list->Reset(nullptr, nullptr) == E_INVALIDARG);
        D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
        memset(&vm, 0, sizeof(vm));
        typedef HRESULT(WINAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
        sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(mod, "D3D12ConfigureVirtualMemoryX"));
        CHECK(vm_fn(nullptr) == E_INVALIDARG);
        CHECK(alloc2->Release() == 0);
        sk_release_chain(&e);
    }

    sk_chain g;
    memset(&g, 0, sizeof(g));
    int failures_before_g = sk_failures;
    if (sk_build_chain(create_device, &g), sk_failures == failures_before_g)
    {
        D3D12_DESCRIPTOR_RANGE range;
        memset(&range, 0, sizeof(range));
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        range.NumDescriptors = 1;
        range.BaseShaderRegister = 0;
        range.RegisterSpace = 0;
        range.OffsetInDescriptorsFromTableStart = 0;
        D3D12_ROOT_PARAMETER param;
        memset(&param, 0, sizeof(param));
        param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        param.DescriptorTable.NumDescriptorRanges = 1;
        param.DescriptorTable.pDescriptorRanges = &range;
        param.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC rsd;
        memset(&rsd, 0, sizeof(rsd));
        rsd.NumParameters = 1;
        rsd.pParameters = &param;
        D3D12_VERSIONED_ROOT_SIGNATURE_DESC vrsd;
        memset(&vrsd, 0, sizeof(vrsd));
        vrsd.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
        vrsd.Desc_1_0 = rsd;
        ID3DBlob* blob = nullptr;
        ID3DBlob* err = nullptr;
        typedef HRESULT(D3DAPI* sk_pfn_ser)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);
        sk_pfn_ser serialize = reinterpret_cast<sk_pfn_ser>(GetProcAddress(mod, "D3D12SerializeVersionedRootSignature"));
        HRESULT hr = serialize(&vrsd, &blob, &err);
        printf("SerializeVersionedRootSignature hr=0x%08lx blob=%p size=%llu err=%p\n", (unsigned long)hr, blob, blob ? (unsigned long long)blob->GetBufferSize() : 0ull, err);
        CHECK(SUCCEEDED(hr) && blob != nullptr && err == nullptr);
        ID3D12RootSignature* rootsig = nullptr;
        hr = g.dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_ID3D12RootSignature, reinterpret_cast<void**>(&rootsig));
        printf("CreateRootSignature hr=0x%08lx rootsig=%p\n", (unsigned long)hr, rootsig);
        CHECK(SUCCEEDED(hr) && rootsig != nullptr);
        if (rootsig)
        {
            g.list->SetGraphicsRootSignature(rootsig);
            g.list->SetComputeRootSignature(rootsig);
        }
        if (blob)
            blob->Release();
        if (err)
            err->Release();

        D3D12_DESCRIPTOR_HEAP_DESC cbv_heap_desc;
        memset(&cbv_heap_desc, 0, sizeof(cbv_heap_desc));
        cbv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        cbv_heap_desc.NumDescriptors = 4;
        cbv_heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        ID3D12DescriptorHeap* cbv_heap = nullptr;
        hr = g.dev->CreateDescriptorHeap(&cbv_heap_desc, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&cbv_heap));
        printf("CreateDescriptorHeap(SHADER_VISIBLE) hr=0x%08lx heap=%p\n", (unsigned long)hr, cbv_heap); fflush(stdout);
        CHECK(SUCCEEDED(hr) && cbv_heap != nullptr);
        if (cbv_heap)
        {
            UINT inc = g.dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            D3D12_CPU_DESCRIPTOR_HANDLE cpu = cbv_heap->GetCPUDescriptorHandleForHeapStart();
            D3D12_GPU_DESCRIPTOR_HANDLE gpu = cbv_heap->GetGPUDescriptorHandleForHeapStart();
            printf("shader-visible heap inc=%u cpu=0x%llx gpu=0x%llx\n", inc, (unsigned long long)cpu.ptr, (unsigned long long)gpu.ptr);
            CHECK(inc > 0 && cpu.ptr != 0 && gpu.ptr != 0);
            D3D12_DESCRIPTOR_HEAP_DESC back = cbv_heap->GetDesc();
            CHECK(back.Type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV && back.NumDescriptors == 4 && back.Flags == D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
            D3D12_SHADER_RESOURCE_VIEW_DESC srvd;
            memset(&srvd, 0, sizeof(srvd));
            srvd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            srvd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
            srvd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            srvd.Texture2D.MipLevels = 1;
            g.dev->CreateShaderResourceView(g.rt, &srvd, cpu);
            D3D12_CONSTANT_BUFFER_VIEW_DESC cbvd;
            memset(&cbvd, 0, sizeof(cbvd));
            cbvd.BufferLocation = g.buf->GetGPUVirtualAddress();
            cbvd.SizeInBytes = 256;
            D3D12_CPU_DESCRIPTOR_HANDLE cpu1;
            cpu1.ptr = cpu.ptr + inc;
            g.dev->CreateConstantBufferView(&cbvd, cpu1);
            D3D12_CPU_DESCRIPTOR_HANDLE cpu3;
            cpu3.ptr = cpu.ptr + 3 * inc;
            g.dev->CopyDescriptorsSimple(1, cpu3, cpu, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            ID3D12DescriptorHeap* heaps[1] = { cbv_heap };
            g.list->SetDescriptorHeaps(1, heaps);
            D3D12_GPU_DESCRIPTOR_HANDLE gpu0;
            gpu0.ptr = gpu.ptr;
            g.list->SetGraphicsRootDescriptorTable(0, gpu0);
            g.list->SetComputeRootDescriptorTable(0, gpu0);
            g.list->SetGraphicsRoot32BitConstant(0, 0x1234u, 0);
            UINT constants[2] = { 7u, 9u };
            g.list->SetComputeRoot32BitConstants(0, 2, constants, 0);
            g.list->SetGraphicsRootConstantBufferView(0, cbvd.BufferLocation);
            g.list->SetComputeRootShaderResourceView(0, cbvd.BufferLocation);
            g.list->SetGraphicsRootUnorderedAccessView(0, cbvd.BufferLocation);
            D3D12_VIEWPORT vp = { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f };
            D3D12_RECT scissor = { 0, 0, 64, 64 };
            g.list->RSSetViewports(1, &vp);
            g.list->RSSetScissorRects(1, &scissor);
            g.list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            FLOAT blend[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
            g.list->OMSetBlendFactor(blend);
            g.list->OMSetStencilRef(0);
            CHECK(SUCCEEDED(g.list->Close()));
            g.list->Release();
            g.list = nullptr;
            if (rootsig)
                CHECK(rootsig->Release() == 0);
            CHECK(SUCCEEDED(g.alloc->Reset()));
            CHECK(SUCCEEDED(g.dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g.alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&g.list))));
            g.list->SetDescriptorHeaps(1, heaps);
        }

        D3D12_RESOURCE_BARRIER barrier;
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Flags = static_cast<D3D12_RESOURCE_BARRIER_FLAGS>(D3D12_RESOURCE_BARRIER_FLAG_BEGIN_ONLY | D3D12XBOX_RESOURCE_BARRIER_FLAG_PREVENT_PIPELINE_FLUSH);
        barrier.Transition.pResource = g.rt;
        barrier.Transition.Subresource = 0;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        D3D12XBOX_RESOURCE_BARRIER_ACTIONS actions = reinterpret_cast<D3D12GraphicsCommandList_Function_Table*>(g.list->m_pFunction)->ResourceBarrier(g.list, 1, &barrier);
        printf("ResourceBarrier slot actions=0x%llx (ACTION_NONE expected)\n", (unsigned long long)actions);
        CHECK(actions == D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE);
        D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS summary;
        memset(&summary, 0xcc, sizeof(summary));
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_END_ONLY;
        static_cast<ID3D12GraphicsCommandList6*>(g.list)->ResourceBarrierX(1, &barrier, D3D12XBOX_RESOURCE_BARRIER_SHARED_FLAG_PREVENT_PIPELINE_SYNC, &summary);
        CHECK(summary.SyncBottomOfPipe.SyncFlags == 0 && summary.SyncTopOfPipe.SyncFlags == 0 && summary.Supplemental == 0);
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        g.list->ResourceBarrier(1, &barrier);

        ID3D12Fence* fence = nullptr;
        hr = g.dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence));
        printf("CreateFence hr=0x%08lx fence=%p completed=%llu (before any submit)\n", (unsigned long)hr, fence, fence ? (unsigned long long)fence->GetCompletedValue() : 999ull);
        CHECK(SUCCEEDED(hr) && fence != nullptr && fence->GetCompletedValue() == 0);
        ID3D12Fence* rejected = nullptr;
        CHECK(g.dev->CreateFence(0, static_cast<D3D12_FENCE_FLAGS>(D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE), IID_ID3D12Fence, reinterpret_cast<void**>(&rejected)) == E_INVALIDARG);
        CHECK(rejected == nullptr);
        CHECK(SUCCEEDED(fence->Signal(5)));
        CHECK(fence->GetCompletedValue() == 5);

        D3D12_HEAP_PROPERTIES upload_hp;
        memset(&upload_hp, 0, sizeof(upload_hp));
        upload_hp.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC up_desc;
        memset(&up_desc, 0, sizeof(up_desc));
        up_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        up_desc.Width = 4096;
        up_desc.Height = 1;
        up_desc.DepthOrArraySize = 1;
        up_desc.MipLevels = 1;
        up_desc.SampleDesc.Count = 1;
        up_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ID3D12Resource* upload = nullptr;
        CHECK(SUCCEEDED(g.dev->CreateCommittedResource(&upload_hp, D3D12_HEAP_FLAG_NONE, &up_desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&upload))));
        D3D12_HEAP_PROPERTIES readback_hp;
        memset(&readback_hp, 0, sizeof(readback_hp));
        readback_hp.Type = D3D12_HEAP_TYPE_READBACK;
        ID3D12Resource* readback = nullptr;
        CHECK(SUCCEEDED(g.dev->CreateCommittedResource(&readback_hp, D3D12_HEAP_FLAG_NONE, &up_desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&readback))));
        ID3D12Resource* dstbuf = nullptr;
        CHECK(SUCCEEDED(g.dev->CreateCommittedResource(&sk_default_hp, D3D12_HEAP_FLAG_NONE, &sk_buffer_desc_4096, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&dstbuf))));
        UINT pattern[1024];
        for (UINT i = 0; i < 1024; ++i)
            pattern[i] = 0xA5000000u | i;
        void* mapped = nullptr;
        CHECK(SUCCEEDED(upload->Map(0, nullptr, &mapped)));
        CHECK(mapped != nullptr);
        if (mapped)
            memcpy(mapped, pattern, sizeof(pattern));
        upload->Unmap(0, nullptr);
        ID3D12CommandAllocator* copy_alloc = nullptr;
        CHECK(SUCCEEDED(g.dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&copy_alloc))));
        ID3D12GraphicsCommandList* copy_list = nullptr;
        CHECK(SUCCEEDED(g.dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, copy_alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&copy_list))));
        copy_list->CopyBufferRegion(dstbuf, 0, upload, 0, sizeof(pattern));
        {
            D3D12_RESOURCE_BARRIER hop;
            memset(&hop, 0, sizeof(hop));
            hop.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            hop.Transition.pResource = dstbuf;
            hop.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            hop.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            hop.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
            copy_list->ResourceBarrier(1, &hop);
        }
        copy_list->CopyBufferRegion(readback, 0, dstbuf, 0, sizeof(pattern));
        CHECK(SUCCEEDED(copy_list->Close()));
        {
            ID3D12CommandList* copy_lists[1] = { copy_list };
            g.queue->ExecuteCommandLists(1, copy_lists);
            CHECK(SUCCEEDED(g.queue->Signal(fence, 7)));
            HANDLE copy_ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            CHECK(copy_ev != nullptr);
            CHECK(SUCCEEDED(fence->SetEventOnCompletion(7, copy_ev)));
            DWORD copy_wait = WaitForSingleObject(copy_ev, 30000);
            CloseHandle(copy_ev);
            CHECK(copy_wait == WAIT_OBJECT_0);
            printf("copy-only list: fence completed=%llu\n", (unsigned long long)fence->GetCompletedValue());
            void* early = nullptr;
            CHECK(SUCCEEDED(readback->Map(0, nullptr, &early)));
            int early_same = early && memcmp(early, pattern, sizeof(pattern)) == 0;
            printf("readback after copy-only list (two hops + COPY_DEST->COPY_SOURCE barrier in one list): identical=%d first=0x%08x\n", early_same, early ? ((UINT*)early)[0] : 0u);
            CHECK(early_same);
            if (early)
                readback->Unmap(0, nullptr);
            copy_list->Release();
        }
        copy_alloc->Release();
        g.list->CopyBufferRegion(readback, 0, dstbuf, 0, sizeof(pattern));
        g.list->SetMarker(1, nullptr, 0);
        g.list->BeginEvent(2, nullptr, 0);
        g.list->EndEvent();
        g.list->SetPredication(nullptr, 0, D3D12_PREDICATION_OP_EQUAL_ZERO);
        D3D12_INDEX_BUFFER_VIEW ibv;
        memset(&ibv, 0, sizeof(ibv));
        ibv.BufferLocation = g.buf->GetGPUVirtualAddress();
        ibv.SizeInBytes = 256;
        ibv.Format = DXGI_FORMAT_R16_UINT;
        g.list->IASetIndexBuffer(&ibv);
        g.list->IASetVertexBuffers(0, 0, nullptr);
        g.list->SOSetTargets(0, 0, nullptr);
        g.list->DrawIndexedInstanced(3, 1, 0, 0, 0);
        g.list->DispatchX(1, 1, 1, D3D12XBOX_DISPATCH_FLAG_NONE);
        g.list->DispatchMeshX(1, 0, 0, 0);
        g.list->OMSetDepthBoundsX(0.0f, 1.0f);
        CHECK(SUCCEEDED(g.list->Close()));
        ID3D12CommandList* lists2[1] = { g.list };
        g.queue->ExecuteCommandLists(1, lists2);
        CHECK(SUCCEEDED(g.queue->Signal(fence, 8)));
        printf("fence completed immediately after queue Signal (no observation yet): %llu\n", (unsigned long long)fence->GetCompletedValue());
        HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        CHECK(ev != nullptr);
        CHECK(SUCCEEDED(fence->SetEventOnCompletion(8, ev)));
        DWORD wait = WaitForSingleObject(ev, 30000);
        CHECK(wait == WAIT_OBJECT_0);
        CloseHandle(ev);
        UINT64 completed_after = fence->GetCompletedValue();
        printf("fence completed after GPU submission: %llu (wait=%lu)\n", (unsigned long long)completed_after, (unsigned long)wait);
        CHECK(completed_after == 8);
        void* out = nullptr;
        CHECK(SUCCEEDED(readback->Map(0, nullptr, &out)));
        CHECK(out != nullptr);
        int same = out && memcmp(out, pattern, sizeof(pattern)) == 0;
        printf("CPU->GPU copy readback bytes identical: %d (first=0x%08x expected=0x%08x)\n", same, out ? ((UINT*)out)[0] : 0u, pattern[0]);
        CHECK(same);
        readback->Unmap(0, nullptr);
        CHECK(g.dev->GetDeviceRemovedReason() == S_OK);
        UINT64 freq = 0;
        CHECK(SUCCEEDED(g.queue->GetTimestampFrequency(&freq)));
        printf("GetTimestampFrequency=%llu\n", (unsigned long long)freq);
        D3D12_COMMAND_QUEUE_DESC qd = g.queue->GetDesc();
        CHECK(qd.Type == D3D12_COMMAND_LIST_TYPE_DIRECT);
        D3D12_GRAPHICS_PIPELINE_STATE_DESC gpsd;
        memset(&gpsd, 0, sizeof(gpsd));
        D3D12_SHADER_BYTECODE code;
        memset(&code, 0, sizeof(code));
        static const UINT8 fake[16] = { 1 };
        code.pShaderBytecode = fake;
        code.BytecodeLength = sizeof(fake);
        gpsd.VS = code;
        gpsd.PS = code;
        ID3D12PipelineState* pso = reinterpret_cast<ID3D12PipelineState*>(0x1);
        CHECK(g.dev->CreateGraphicsPipelineStateX(&gpsd, 0, nullptr, IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso)) == E_NOTIMPL);
        CHECK(pso == nullptr);
        D3D12_COMPUTE_PIPELINE_STATE_DESC cpsd;
        memset(&cpsd, 0, sizeof(cpsd));
        cpsd.CS = code;
        CHECK(g.dev->CreateComputePipelineStateX(&cpsd, 0, nullptr, IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso)) == E_NOTIMPL);
        CHECK(pso == nullptr);
        {
            char source_path[MAX_PATH] = {};
            const DWORD source_path_len = GetEnvironmentVariableA("SK_COMPUTE_SOURCE", source_path, sizeof(source_path));
            if (source_path_len > 0 && source_path_len < sizeof(source_path))
            {
                size_t source_size = 0;
                unsigned char* source = sk_read_file(source_path, &source_size);
                printf("compute PSO fixture: source=%s bytes=%zu\n", source_path, source_size);
                CHECK(source != nullptr);
                uint32_t threads[3] = {};
                CHECK(source && sk_compute_numthreads(source, source_size, threads));
                CHECK(threads[0] == 8 && threads[1] == 8 && threads[2] == 1);
                D3D12_VERSIONED_ROOT_SIGNATURE_DESC empty_vrsd;
                memset(&empty_vrsd, 0, sizeof(empty_vrsd));
                empty_vrsd.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
                ID3DBlob* cs_blob = nullptr;
                ID3DBlob* cs_err = nullptr;
                HRESULT cs_hr = serialize(&empty_vrsd, &cs_blob, &cs_err);
                printf("compute PSO empty root signature serialize hr=0x%08lx blob=%p err=%p\n", (unsigned long)cs_hr, cs_blob, cs_err);
                CHECK(SUCCEEDED(cs_hr) && cs_blob != nullptr && cs_err == nullptr);
                ID3D12RootSignature* cs_root = nullptr;
                if (cs_blob)
                {
                    cs_hr = g.dev->CreateRootSignature(0, cs_blob->GetBufferPointer(), cs_blob->GetBufferSize(), IID_ID3D12RootSignature, reinterpret_cast<void**>(&cs_root));
                    printf("compute PSO empty root signature create hr=0x%08lx root=%p\n", (unsigned long)cs_hr, cs_root);
                    CHECK(SUCCEEDED(cs_hr) && cs_root != nullptr);
                }
                D3D12_COMPUTE_PIPELINE_STATE_DESC cs_desc;
                memset(&cs_desc, 0, sizeof(cs_desc));
                cs_desc.pRootSignature = cs_root;
                cs_desc.Flags = D3D12_PIPELINE_STATE_FLAG_TOOL_DEBUG;
                CHECK(sk_compute_pc_flags(static_cast<uint32_t>(cs_desc.Flags)) == 1u);
                cs_desc.CS.pShaderBytecode = source;
                cs_desc.CS.BytecodeLength = source_size;
                D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_DESC cs_ext;
                memset(&cs_ext, 0, sizeof(cs_ext));
                cs_ext.Type = D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_SHADER_LIMITS;
                D3D12XboxInitializeDefaultComputeShaderLimits(&cs_ext.ShaderLimitsDesc);
                ID3D12PipelineState* cs_pso = reinterpret_cast<ID3D12PipelineState*>(0x1);
                cs_hr = g.dev->CreateComputePipelineStateX(&cs_desc, 1, &cs_ext, IID_ID3D12PipelineState, reinterpret_cast<void**>(&cs_pso));
                printf("CreateComputePipelineStateX cache hit hr=0x%08lx pso=%p\n", (unsigned long)cs_hr, cs_pso);
                CHECK(cs_hr == S_OK && cs_pso != nullptr);
                if (cs_pso)
                {
                    const sk_wrap* wrap = reinterpret_cast<const sk_wrap*>(reinterpret_cast<const char*>(cs_pso) - sizeof(sk_wrap));
                    CHECK(wrap->compute_threads_x == 8 && wrap->compute_threads_y == 8 && wrap->compute_threads_z == 1);
                    cs_pso->Release();
                }
                if (cs_root)
                    cs_root->Release();
                if (cs_err)
                    cs_err->Release();
                if (cs_blob)
                    cs_blob->Release();
                free(source);
            }
            else
            {
                printf("compute PSO fixture: SK_COMPUTE_SOURCE unset, positive CreateComputePipelineStateX check skipped\n");
            }
        }
        ID3D12QueryHeap* qh = nullptr;
        D3D12_QUERY_HEAP_DESC qhd;
        memset(&qhd, 0, sizeof(qhd));
        qhd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        qhd.Count = 4;
        CHECK(SUCCEEDED(g.dev->CreateQueryHeap(&qhd, IID_ID3D12QueryHeap, reinterpret_cast<void**>(&qh))));
        CHECK(qh != nullptr);
        if (qh)
        {
            g.list->Release();
            g.list = nullptr;
            g.alloc->Reset();
            CHECK(SUCCEEDED(g.dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g.alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&g.list))));
            g.list->EndQuery(qh, D3D12_QUERY_TYPE_TIMESTAMP, 0);
            g.list->ResolveQueryData(qh, D3D12_QUERY_TYPE_TIMESTAMP, 0, 1, readback, 0);
            CHECK(SUCCEEDED(g.list->Close()));
            g.list->Release();
            g.alloc->Reset();
            CHECK(SUCCEEDED(g.dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g.alloc, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&g.list))));
            qh->Release();
        }
        D3D12_HEAP_DESC hd;
        memset(&hd, 0, sizeof(hd));
        hd.SizeInBytes = 1024 * 1024;
        hd.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
        hd.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
        ID3D12Heap* d3dheap = nullptr;
        hr = g.dev->CreateHeap(&hd, IID_ID3D12Heap, reinterpret_cast<void**>(&d3dheap));
        printf("CreateHeap hr=0x%08lx heap=%p\n", (unsigned long)hr, d3dheap);
        if (SUCCEEDED(hr))
        {
            ID3D12Resource* placed = nullptr;
            hr = g.dev->CreatePlacedResource(d3dheap, 0, &sk_buffer_desc_4096, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&placed));
            printf("CreatePlacedResource hr=0x%08lx placed=%p\n", (unsigned long)hr, placed);
            CHECK(SUCCEEDED(hr) && placed != nullptr && placed->GetGPUVirtualAddress() != 0);
            if (placed)
                placed->Release();
            d3dheap->Release();
        }
        CHECK(fence->Release() == 0);
        upload->Release();
        readback->Release();
        dstbuf->Release();
        CHECK(g.dev->GetDeviceRemovedReason() == S_OK);
        CHECK(cbv_heap && cbv_heap->Release() == 0);
        sk_release_chain(&g);
    }

    HMODULE xmem = LoadLibraryA("xmem.dll");
    printf("xmem.dll load: %s\n", xmem ? "ok" : "failed");
    CHECK(xmem != nullptr);
    if (xmem)
    {
        typedef ULONGLONG(WINAPI* sk_pfn_u64)(void);
        typedef PVOID(WINAPI* sk_pfn_resolve)(ULONG_PTR);
        typedef ULONG_PTR(WINAPI* sk_pfn_page_of)(PVOID);
        sk_pfn_u64 arena_base = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_base"));
        sk_pfn_u64 arena_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_size"));
        sk_pfn_u64 page_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_page_size"));
        sk_pfn_resolve resolve = reinterpret_cast<sk_pfn_resolve>(GetProcAddress(xmem, "xmem_kit_resolve"));
        sk_pfn_page_of page_of = reinterpret_cast<sk_pfn_page_of>(GetProcAddress(xmem, "xmem_kit_page_of_address"));
        typedef PVOID(WINAPI* sk_pfn_valloc)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
        typedef BOOL(WINAPI* sk_pfn_alloc_pages)(ULONGLONG, PULONG_PTR, PULONG_PTR);
        typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);
        typedef BOOL(WINAPI* sk_pfn_free_pages)(ULONG_PTR, PULONG_PTR);
        sk_pfn_valloc xvalloc = reinterpret_cast<sk_pfn_valloc>(GetProcAddress(xmem, "XMemVirtualAlloc"));
        sk_pfn_alloc_pages xalloc_pages = reinterpret_cast<sk_pfn_alloc_pages>(GetProcAddress(xmem, "XMemAllocatePhysicalPages"));
        sk_pfn_map_pages xmap_pages = reinterpret_cast<sk_pfn_map_pages>(GetProcAddress(xmem, "XMemMapPhysicalPages"));
        sk_pfn_free_pages xfree_pages = reinterpret_cast<sk_pfn_free_pages>(GetProcAddress(xmem, "XMemFreePhysicalPages"));
        CHECK(arena_base && arena_size && page_size && resolve && page_of && xvalloc && xalloc_pages && xmap_pages && xfree_pages);
        if (arena_base && arena_size && page_size && resolve && page_of && xvalloc && xalloc_pages && xmap_pages && xfree_pages)
        {
            ULONGLONG base = arena_base();
            ULONGLONG size = arena_size();
            ULONGLONG pg = page_size();
            printf("xmem arena base=0x%llx size=%llu page=%llu\n", (unsigned long long)base, (unsigned long long)size, (unsigned long long)pg);
            CHECK(base != 0 && size >= (64ull << 20) && pg == 0x10000);
            typedef HRESULT(WINAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
            sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(mod, "D3D12ConfigureVirtualMemoryX"));
            D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
            memset(&vm, 0, sizeof(vm));
            CHECK(SUCCEEDED(vm_fn(&vm)));
            printf("ConfigureVirtualMemoryX graphics range: 0x%llx..0x%llx (matches arena: %d)\n", (unsigned long long)vm.MinimumValidGraphicsAddress, (unsigned long long)vm.MaximumValidGraphicsAddress,
                vm.MinimumValidGraphicsAddress == base && vm.MaximumValidGraphicsAddress == base + size - 1);
            CHECK(vm.MinimumValidGraphicsAddress == base && vm.MaximumValidGraphicsAddress == base + size - 1);

            sk_chain u;
            memset(&u, 0, sizeof(u));
            int failures_before_u = sk_failures;
            PVOID mapped = xvalloc(nullptr, (SIZE_T)pg, 0x42000, 0x4, 0x1);
            printf("XMemVirtualAlloc(one page, 32-bit placeholder) mapped=%p\n", mapped);
            CHECK(mapped != nullptr && xvalloc(mapped, (SIZE_T)pg, 0x20406000, 0x27, 0x4) == mapped);
            ULONG_PTR page_count = 1;
            ULONG_PTR pfn[1] = {0};
            CHECK(xalloc_pages(0, &page_count, pfn) && page_count == 1);
            CHECK(mapped != nullptr && xmap_pages(mapped, 1, pfn) == mapped && resolve(pfn[0]) == mapped);
            sk_build_chain(create_device, &u);
            if (sk_failures == failures_before_u)
            {
                const ULONGLONG arena_va = (ULONGLONG)(ULONG_PTR)mapped;
                const UINT arena_bytes = 64 * 1024;
                D3D12_RESOURCE_DESC arena_desc;
                memset(&arena_desc, 0, sizeof(arena_desc));
                arena_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
                arena_desc.Width = arena_bytes;
                arena_desc.Height = 1;
                arena_desc.DepthOrArraySize = 1;
                arena_desc.MipLevels = 1;
                arena_desc.SampleDesc.Count = 1;
                arena_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                ID3D12Resource* arena_res = nullptr;
                HRESULT hr = u.dev->CreatePlacedResourceX(arena_va, &arena_desc, D3D12_RESOURCE_STATE_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&arena_res));
                printf("CreatePlacedResourceX(mapped arena page 0x%llx) hr=0x%08lx resource=%p\n", (unsigned long long)arena_va, (unsigned long)hr, arena_res);
                ID3D12Heap* arena_heap_obj = nullptr;
                HRESULT hhr = u.dev->OpenExistingHeapFromAddress(reinterpret_cast<const void*>(arena_va), IID_ID3D12Heap, reinterpret_cast<void**>(&arena_heap_obj));
                printf("OpenExistingHeapFromAddress(arena) hr=0x%08lx heap=%p\n", (unsigned long)hhr, arena_heap_obj);
                if (SUCCEEDED(hhr) && arena_heap_obj)
                {
                    D3D12_HEAP_DESC hd = arena_heap_obj->GetDesc();
                    printf("arena heap GetDesc size=%llu type=%d cpuPage=%d pool=%d alignment=%llu flags=0x%x\n", (unsigned long long)hd.SizeInBytes, (int)hd.Properties.Type, (int)hd.Properties.CPUPageProperty, (int)hd.Properties.MemoryPoolPreference, (unsigned long long)hd.Alignment, (unsigned)hd.Flags);
                    arena_heap_obj->Release();
                }
                UINT arena_pattern[arena_bytes / 4];
                for (UINT i = 0; i < arena_bytes / 4; ++i)
                    arena_pattern[i] = 0x5A000000u | (i * 2654435761u);
                volatile UINT* cpu_view = reinterpret_cast<volatile UINT*>(arena_va);
                for (UINT i = 0; i < arena_bytes / 4; ++i)
                    cpu_view[i] = arena_pattern[i];
                int cpu_readback_ok = 1;
                for (UINT i = 0; i < arena_bytes / 4; ++i)
                    cpu_readback_ok = cpu_readback_ok && cpu_view[i] == arena_pattern[i];
                printf("CPU wrote %u bytes at arena address 0x%llx and read them back identical: %d\n", arena_bytes, (unsigned long long)arena_va, cpu_readback_ok);
                CHECK(cpu_readback_ok);
                if (SUCCEEDED(hr) && arena_res)
                {
                    printf("arena resource GetGPUVirtualAddress=0x%llx (mapped arena address 0x%llx)\n", (unsigned long long)arena_res->GetGPUVirtualAddress(), (unsigned long long)arena_va);
                    D3D12_HEAP_PROPERTIES readback_hp;
                    memset(&readback_hp, 0, sizeof(readback_hp));
                    readback_hp.Type = D3D12_HEAP_TYPE_READBACK;
                    D3D12_RESOURCE_DESC rb_desc = arena_desc;
                    ID3D12Resource* arena_readback = nullptr;
                    CHECK(SUCCEEDED(u.dev->CreateCommittedResource(&readback_hp, D3D12_HEAP_FLAG_NONE, &rb_desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&arena_readback))));
                    ID3D12Fence* arena_fence = nullptr;
                    CHECK(SUCCEEDED(u.dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&arena_fence))));
                    u.list->CopyBufferRegion(arena_readback, 0, arena_res, 0, arena_bytes);
                    CHECK(SUCCEEDED(u.list->Close()));
                    ID3D12CommandList* arena_lists[1] = { u.list };
                    u.queue->ExecuteCommandLists(1, arena_lists);
                    CHECK(SUCCEEDED(u.queue->Signal(arena_fence, 1)));
                    HANDLE arena_ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
                    CHECK(arena_ev != nullptr);
                    CHECK(SUCCEEDED(arena_fence->SetEventOnCompletion(1, arena_ev)));
                    DWORD arena_wait = WaitForSingleObject(arena_ev, 30000);
                    CloseHandle(arena_ev);
                    CHECK(arena_wait == WAIT_OBJECT_0);
                    printf("arena readback probe: GPU fence completed=%llu after reading the arena resource\n", (unsigned long long)arena_fence->GetCompletedValue());
                    void* arena_out = nullptr;
                    CHECK(SUCCEEDED(arena_readback->Map(0, nullptr, &arena_out)));
                    CHECK(arena_out != nullptr);
                    size_t first_diff = arena_bytes;
                    if (arena_out)
                    {
                        const UINT* got = static_cast<const UINT*>(arena_out);
                        for (UINT i = 0; i < arena_bytes / 4; ++i)
                        {
                            if (got[i] != arena_pattern[i])
                            {
                                first_diff = i;
                                break;
                            }
                        }
                    }
                    int uma_identical = arena_out && first_diff == arena_bytes;
                    printf("arena readback probe PROOF: GPU read of the arena resource equals the CPU-written pattern: %d (bytes=%u first_mismatch_index=%zu got=0x%08x expected=0x%08x)\n",
                        uma_identical, arena_bytes, first_diff, arena_out ? static_cast<UINT*>(arena_out)[first_diff == arena_bytes ? 0 : first_diff] : 0u, arena_pattern[first_diff == arena_bytes ? 0 : first_diff]);
                    CHECK(uma_identical);
                    if (arena_out)
                        arena_readback->Unmap(0, nullptr);
                    CHECK(u.dev->GetDeviceRemovedReason() == S_OK);
                    arena_readback->Release();
                    arena_res->Release();
                    CHECK(arena_fence->Release() == 0);
                }
                else
                {
                    CHECK(hr == E_FAIL && arena_res == nullptr);
                    printf("arena readback probe STATUS: arena is NOT GPU-visible on this platform; shim returned E_FAIL for CreatePlacedResourceX instead of a silent copy (see scarlett-kit log)\n");
                }
                CHECK(xmap_pages(mapped, 1, nullptr) == mapped);
                CHECK(xfree_pages(1, pfn));
                sk_release_chain(&u);
            }
            else
            {
                printf("arena readback probe chain build failed, proof not attempted\n");
            }
        }
    }

    printf("slot_order_test: %d failure(s)\n", sk_failures);
    return sk_failures == 0 ? 0 : 1;
}
