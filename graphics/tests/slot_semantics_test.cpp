#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm_config)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("SS: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("SS: ok %s\n", #cond); } while (0)

struct sk_ctx
{
    ID3D12Device11* dev;
    ID3D12CommandQueue* queue;
    ID3D12Fence* fence;
    HANDLE event;
    UINT64 fence_value;
};

static ID3D12GraphicsCommandList6* sk_new_list(sk_ctx& c)
{
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList6* list = nullptr;
    if (FAILED(c.dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc))))
        return nullptr;
    D3D12XBOX_COMMAND_LIST_DESC desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    if (FAILED(c.dev->CreateCommandListX(&desc, alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list))))
        return nullptr;
    return list;
}

static UINT64 sk_submit(sk_ctx& c, ID3D12GraphicsCommandList6* list, bool extended)
{
    ID3D12CommandList* lists[1] = { list };
    if (extended)
        c.queue->ExecuteCommandLists2X(1, lists, 1, D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS_NONE);
    else
        c.queue->ExecuteCommandLists(1, lists);
    c.queue->Signal(c.fence, ++c.fence_value);
    return c.fence_value;
}

static bool sk_wait(sk_ctx& c, UINT64 value, DWORD ms)
{
    if (c.fence->GetCompletedValue() >= value)
        return true;
    c.fence->SetEventOnCompletion(value, c.event);
    return WaitForSingleObject(c.event, ms) == WAIT_OBJECT_0;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("SS: FAIL load shim=%p xmem=%p\n", shim, xmem);
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm_config vm_config = reinterpret_cast<sk_pfn_vm_config>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    if (vm_config)
        vm_config(&vm);
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    sk_ctx c;
    memset(&c, 0, sizeof(c));
    HRESULT hr = create_device ? create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&c.dev)) : E_FAIL;
    printf("SS: D3D12XboxCreateDevice hr=0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr) || !c.dev)
        return 1;
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    CHECK(SUCCEEDED(c.dev->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&c.queue))));
    CHECK(SUCCEEDED(c.dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&c.fence))));
    c.event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (!c.queue || !c.fence)
        return 1;

    volatile uint8_t* mem = static_cast<volatile uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    const D3D12_GPU_VIRTUAL_ADDRESS base = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(mem);
    auto u32 = [&](size_t off) { return *reinterpret_cast<volatile uint32_t*>(mem + off); };
    auto u64 = [&](size_t off) { return *reinterpret_cast<volatile uint64_t*>(mem + off); };

    D3D12_DESCRIPTOR_HEAP_DESC hd;
    memset(&hd, 0, sizeof(hd));
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    hd.NumDescriptors = 1;
    ID3D12DescriptorHeap* rtv_heap = nullptr;
    CHECK(SUCCEEDED(c.dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&rtv_heap))));
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td;
    memset(&td, 0, sizeof(td));
    td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = 256;
    td.Height = 256;
    td.DepthOrArraySize = 1;
    td.MipLevels = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    ID3D12Resource* target = nullptr;
    CHECK(SUCCEEDED(c.dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&target))));
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_heap->GetCPUDescriptorHandleForHeapStart();
    c.dev->CreateRenderTargetView(target, nullptr, rtv);
    const float color[4] = { 0.25f, 0.5f, 0.75f, 1.0f };

    ID3D12GraphicsCommandList6* a = sk_new_list(c);
    CHECK(a != nullptr);
    a->Write32BitValueBottomOfPipeX(base + 8, 0x11u, D3D12XBOX_FLUSH_NONE, D3D12XBOX_WRITE_VALUE_BOP_FLAG_NONE);
    a->Write64BitValueBottomOfPipeX(base + 16, 0x2222333344445555ull, D3D12XBOX_FLUSH_NONE, D3D12XBOX_WRITE_VALUE_BOP_FLAG_NONE);
    a->Write64BitValueBottomOfPipeX(base + 24, 0, D3D12XBOX_FLUSH_NONE, D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP);
    a->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    a->ClearRenderTargetView(rtv, color, 0, nullptr);
    a->Write64BitValueBottomOfPipeX(base + 32, 0, D3D12XBOX_FLUSH_NONE, D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP);
    CHECK(SUCCEEDED(a->Close()));
    const UINT64 va = sk_submit(c, a, true);
    CHECK(sk_wait(c, va, 10000));
    printf("SS: labels w32=0x%x w64=0x%llx ts0=0x%llx ts1=0x%llx\n", u32(8), (unsigned long long)u64(16), (unsigned long long)u64(24), (unsigned long long)u64(32));
    CHECK(u32(8) == 0x11u);
    CHECK(u64(16) == 0x2222333344445555ull);
    CHECK(u64(24) != 0 && u64(32) >= u64(24));

    (*reinterpret_cast<volatile uint64_t*>(mem)) = 0;
    ID3D12GraphicsCommandList6* b = sk_new_list(c);
    b->Wait64BitValueX(base, D3D12_COMPARISON_FUNC_GREATER_EQUAL, 5, D3D12XBOX_WAIT_FLAG_SELECT_ENGINE_PFP);
    b->Write32BitValueBottomOfPipeX(base + 40, 0x77u, D3D12XBOX_FLUSH_NONE, D3D12XBOX_WRITE_VALUE_BOP_FLAG_NONE);
    CHECK(SUCCEEDED(b->Close()));
    const UINT64 vb = sk_submit(c, b, true);
    Sleep(400);
    printf("SS: wait held marker=0x%x fence=%llu want=%llu\n", u32(40), (unsigned long long)c.fence->GetCompletedValue(), (unsigned long long)vb);
    CHECK(u32(40) == 0 && c.fence->GetCompletedValue() < vb);
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(mem), 5);
    CHECK(sk_wait(c, vb, 1500));
    CHECK(u32(40) == 0x77u);

    ID3D12GraphicsCommandList7* t = static_cast<ID3D12GraphicsCommandList7*>(sk_new_list(c));
    D3D12_TEXTURE_BARRIER tb[2];
    memset(tb, 0, sizeof(tb));
    tb[0].SyncBefore = D3D12_BARRIER_SYNC_RENDER_TARGET;
    tb[0].SyncAfter = D3D12_BARRIER_SYNC_NONE;
    tb[0].AccessBefore = D3D12_BARRIER_ACCESS_RENDER_TARGET;
    tb[0].AccessAfter = D3D12_BARRIER_ACCESS_NO_ACCESS;
    tb[0].LayoutBefore = D3D12_BARRIER_LAYOUT_RENDER_TARGET;
    tb[0].LayoutAfter = D3D12_BARRIER_LAYOUT_PRESENT;
    tb[0].pResource = target;
    tb[0].Subresources.IndexOrFirstMipLevel = 0xffffffffu;
    tb[1] = tb[0];
    tb[1].SyncBefore = D3D12_BARRIER_SYNC_NONE;
    tb[1].SyncAfter = D3D12_BARRIER_SYNC_RENDER_TARGET;
    tb[1].AccessBefore = D3D12_BARRIER_ACCESS_NO_ACCESS;
    tb[1].AccessAfter = D3D12_BARRIER_ACCESS_RENDER_TARGET;
    tb[1].LayoutBefore = D3D12_BARRIER_LAYOUT_PRESENT;
    tb[1].LayoutAfter = D3D12_BARRIER_LAYOUT_RENDER_TARGET;
    D3D12_GLOBAL_BARRIER gb = { D3D12_BARRIER_SYNC_ALL, D3D12_BARRIER_SYNC_ALL, D3D12_BARRIER_ACCESS_RENDER_TARGET, D3D12_BARRIER_ACCESS_RENDER_TARGET };
    D3D12_BARRIER_GROUP groups[3];
    groups[0].Type = D3D12_BARRIER_TYPE_TEXTURE;
    groups[0].NumBarriers = 1;
    groups[0].pTextureBarriers = &tb[0];
    groups[1].Type = D3D12_BARRIER_TYPE_TEXTURE;
    groups[1].NumBarriers = 1;
    groups[1].pTextureBarriers = &tb[1];
    groups[2].Type = D3D12_BARRIER_TYPE_GLOBAL;
    groups[2].NumBarriers = 1;
    groups[2].pGlobalBarriers = &gb;
    t->Barrier(2, groups);
    t->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    t->ClearRenderTargetView(rtv, color, 0, nullptr);
    t->Barrier(1, &groups[2]);
    D3D12_TEXTURE_BARRIER bad = tb[1];
    bad.LayoutBefore = static_cast<D3D12_BARRIER_LAYOUT>(40);
    D3D12_BARRIER_GROUP bad_group = { D3D12_BARRIER_TYPE_TEXTURE, 1, { nullptr } };
    bad_group.pTextureBarriers = &bad;
    t->Barrier(1, &bad_group);
    CHECK(SUCCEEDED(t->Close()));
    const UINT64 vt = sk_submit(c, static_cast<ID3D12GraphicsCommandList6*>(t), false);
    CHECK(sk_wait(c, vt, 10000));
    CHECK(c.fence->GetCompletedValue() != UINT64_MAX);
    CHECK(c.dev->GetDeviceRemovedReason() == S_OK);

    printf("SS: result failures=%d\n", sk_failures);
    return sk_failures ? 2 : 0;
}
