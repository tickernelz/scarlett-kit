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
#include "xbox_objects.h"
#include "../neutral/neutral_api.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef ULONGLONG(WINAPI* sk_pfn_u64)(void);
typedef PVOID(WINAPI* sk_pfn_valloc)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
typedef BOOL(WINAPI* sk_pfn_alloc_pages)(ULONGLONG, PULONG_PTR, PULONG_PTR);
typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);

static int sk_failures;
#define CHECK(cond) do { if (!(cond)) { printf("PS: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PS: ok %s\n", #cond); } while (0)

static sk_pc_api* sk_api_pc;

static sk_pc_object* sk_pc_of_wrapper(void* wrapper)
{
    return (reinterpret_cast<sk_wrap*>(wrapper) - 1)->pc;
}

static sk_cpu_descriptor_handle sk_slot(sk_cpu_descriptor_handle base, UINT increment, UINT index)
{
    sk_cpu_descriptor_handle h = base;
    h.ptr = base.ptr + (uint64_t)increment * index;
    return h;
}

static D3D12_CPU_DESCRIPTOR_HANDLE sk_xbox_slot(sk_cpu_descriptor_handle base, UINT increment, UINT index)
{
    D3D12_CPU_DESCRIPTOR_HANDLE h;
    h.ptr = base.ptr + (uint64_t)increment * index;
    return h;
}

static void* sk_load_file(const char* path, size_t* size)
{
    *size = 0;
    FILE* f = fopen(path, "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long bytes = ftell(f);
    fseek(f, 0, SEEK_SET);
    void* data = malloc(bytes > 0 ? (size_t)bytes : 1);
    if (data && bytes > 0 && fread(data, 1, (size_t)bytes, f) != (size_t)bytes)
    {
        free(data);
        data = nullptr;
    }
    fclose(f);
    if (data)
        *size = (size_t)bytes;
    return data;
}

static D3D12_RESOURCE_DESC sk_buffer_desc(uint64_t bytes, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = flags;
    return desc;
}

static ID3D12Resource* sk_committed(ID3D12Device* device, D3D12_HEAP_TYPE heap_type, const D3D12_RESOURCE_DESC* desc, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = heap_type;
    props.CreationNodeMask = 1;
    props.VisibleNodeMask = 1;
    ID3D12Resource* resource = nullptr;
    const HRESULT hr = device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, desc, state, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr) || !resource)
        printf("PS: CreateCommittedResource heap=%u hr=0x%08lx\n", (unsigned)heap_type, (unsigned long)hr);
    return resource;
}

struct sk_gpu
{
    sk_pc_object* device;
    sk_pc_object* heap;
    sk_pc_object* queue;
    sk_pc_object* fence;
    sk_pc_object* pso;
    sk_pc_object* root_signature;
    sk_pc_object* destination;
    sk_pc_object* readback;
    HANDLE event;
    uint64_t signal;
};

static bool sk_dispatch(sk_gpu* g, sk_gpu_descriptor_handle table, unsigned char* out)
{
    sk_pc_object* allocator = nullptr;
    sk_pc_object* list = nullptr;
    if (FAILED(sk_api_pc->device_create_command_allocator(g->device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &allocator)))
        return false;
    if (FAILED(sk_api_pc->device_create_command_list(g->device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, &list)))
        return false;
    D3D12_RESOURCE_BARRIER to_uav;
    memset(&to_uav, 0, sizeof(to_uav));
    to_uav.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    to_uav.Transition.pResource = reinterpret_cast<ID3D12Resource*>(g->destination);
    to_uav.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    to_uav.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    to_uav.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    sk_api_pc->list_resource_barrier(list, 1, &to_uav);
    sk_api_pc->list_set_descriptor_heaps(list, 1, &g->heap);
    sk_api_pc->list_set_compute_root_signature(list, g->root_signature);
    sk_api_pc->list_set_pipeline_state(list, g->pso);
    sk_api_pc->list_set_compute_root_descriptor_table(list, 0, table);
    sk_api_pc->list_dispatch(list, 1, 1, 1);
    D3D12_RESOURCE_BARRIER to_copy = to_uav;
    to_copy.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    to_copy.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    sk_api_pc->list_resource_barrier(list, 1, &to_copy);
    sk_api_pc->list_copy_buffer_region(list, g->readback, 0, g->destination, 0, 64);
    if (FAILED(sk_api_pc->list_close(list)))
    {
        printf("PS: list_close failed\n");
        return false;
    }
    if (FAILED(sk_api_pc->queue_execute_command_lists(g->queue, 1, &list)))
        return false;
    if (FAILED(sk_api_pc->queue_signal(g->queue, g->fence, ++g->signal)))
        return false;
    if (FAILED(sk_api_pc->fence_set_event_on_completion(g->fence, g->signal, g->event)))
        return false;
    if (WaitForSingleObject(g->event, 20000) != WAIT_OBJECT_0)
    {
        printf("PS: the GPU did not reach the fence\n");
        return false;
    }
    void* mapped = nullptr;
    if (FAILED(sk_api_pc->resource_map(g->readback, &mapped, nullptr)) || !mapped)
        return false;
    memcpy(out, mapped, 64);
    sk_api_pc->resource_unmap(g->readback, nullptr);
    return true;
}

int main()
{
    sk_api_pc = sk_pc_api_get();
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem || !sk_api_pc)
    {
        printf("PS: FAIL load shim=%p xmem=%p api=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem), static_cast<void*>(sk_api_pc));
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
    ID3D12Device11* device = nullptr;
    const HRESULT device_hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&device));
    printf("PS: D3D12XboxCreateDevice hr=0x%08lx device=%p\n", (unsigned long)device_hr, static_cast<void*>(device));
    CHECK(SUCCEEDED(device_hr) && device);
    if (!device)
        return 1;

    const ULONGLONG pg = page_size();
    CHECK(pg == 0x10000);
    PVOID mapped = xvalloc(nullptr, static_cast<SIZE_T>(pg), 0x42000, 0x4, 0x1);
    CHECK(mapped != nullptr && xvalloc(mapped, static_cast<SIZE_T>(pg), 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = 1;
    ULONG_PTR pfn[1] = { 0 };
    CHECK(xalloc_pages(0, &count, pfn) && count == 1);
    CHECK(xmap_pages(mapped, 1, pfn) == mapped);
    if (!mapped)
        return 1;

    const uint64_t base = static_cast<uint64_t>(reinterpret_cast<ULONG_PTR>(mapped));
    D3D12_RESOURCE_DESC1 buffer;
    memset(&buffer, 0, sizeof(buffer));
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer.Width = 0x1000;
    buffer.Height = 1;
    buffer.DepthOrArraySize = 1;
    buffer.MipLevels = 1;
    buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* placed = nullptr;
    HRESULT hr = device->CreatePlacedResourceX1(base, &buffer, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&placed));
    printf("PS: CreatePlacedResourceX1 base=0x%llx hr=0x%08lx resource=%p gpu_va=0x%llx\n", (unsigned long long)base, (unsigned long)hr,
        static_cast<void*>(placed), (unsigned long long)(placed ? placed->GetGPUVirtualAddress() : 0));
    CHECK(SUCCEEDED(hr) && placed && placed->GetGPUVirtualAddress() == base);
    if (!placed)
        return 1;

    unsigned char ramp[0x100];
    for (size_t i = 0; i < sizeof(ramp); ++i)
        ramp[i] = static_cast<unsigned char>(0x80 + i);
    memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(base)), ramp, sizeof(ramp));

    sk_pc_object* pc_device = sk_pc_of_wrapper(device);
    sk_pc_object* heap = nullptr;
    sk_pc_descriptor_heap_desc heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap_desc.NumDescriptors = 16;
    heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    CHECK(SUCCEEDED(sk_api_pc->device_create_descriptor_heap(pc_device, &heap_desc, &heap)) && heap);
    if (!heap)
        return 1;
    const UINT increment = sk_api_pc->device_get_descriptor_handle_increment_size(pc_device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const sk_cpu_descriptor_handle cpu0 = sk_api_pc->heap_get_cpu_start(heap);
    const sk_gpu_descriptor_handle gpu0 = sk_api_pc->heap_get_gpu_start(heap);

    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC srv;
    memset(&srv, 0, sizeof(srv));
    srv.Format = DXGI_FORMAT_UNKNOWN;
    srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Buffer.NumElements = 4;
    srv.Buffer.StructureByteStride = 16;
    srv.Buffer.FirstElement = 0;
    srv.ResourceLocation = base + 0x18;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &srv, sk_xbox_slot(cpu0, increment, 0));
    srv.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &srv, sk_xbox_slot(cpu0, increment, 2));
    srv.Buffer.FirstElement = 1;
    srv.ResourceLocation = base + 0x18;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &srv, sk_xbox_slot(cpu0, increment, 4));
    srv.Buffer.FirstElement = 0;
    srv.ResourceLocation = base + 0x1a;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &srv, sk_xbox_slot(cpu0, increment, 6));
    D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC countered;
    memset(&countered, 0, sizeof(countered));
    countered.Format = DXGI_FORMAT_UNKNOWN;
    countered.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    countered.Buffer.NumElements = 4;
    countered.Buffer.StructureByteStride = 16;
    countered.ResourceLocation = base + 0x18;
    countered.CounterResourceLocation = base;
    device->CreatePlacedRawUnorderedAccessViewX(nullptr, &countered, sk_xbox_slot(cpu0, increment, 7));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC sentinel = srv;
    sentinel.Buffer.FirstElement = 1;
    sentinel.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &sentinel, sk_xbox_slot(cpu0, increment, 8));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC garbage = srv;
    garbage.Buffer.FirstElement = 0xFFFFFFFFFFFFFFFFull;
    garbage.ResourceLocation = base + 0x28;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &garbage, sk_xbox_slot(cpu0, increment, 8));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC add_sentinel = srv;
    add_sentinel.Buffer.FirstElement = 1;
    add_sentinel.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &add_sentinel, sk_xbox_slot(cpu0, increment, 10));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC add_garbage = srv;
    add_garbage.Buffer.FirstElement = 0xFFFFFFFFFFFFFFFEull;
    add_garbage.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &add_garbage, sk_xbox_slot(cpu0, increment, 10));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC byte_sentinel = srv;
    byte_sentinel.Buffer.FirstElement = 2;
    byte_sentinel.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &byte_sentinel, sk_xbox_slot(cpu0, increment, 12));
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC byte_wrap = srv;
    byte_wrap.Buffer.StructureByteStride = 0;
    byte_wrap.Buffer.FirstElement = 0xFFFFFFFFFFFFFFF0ull;
    byte_wrap.ResourceLocation = base + 0x20;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &byte_wrap, sk_xbox_slot(cpu0, increment, 12));

    const D3D12_RESOURCE_DESC destination_desc = sk_buffer_desc(64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    const D3D12_RESOURCE_DESC readback_desc = sk_buffer_desc(64, D3D12_RESOURCE_FLAG_NONE);
    ID3D12Resource* destination = sk_committed(device, D3D12_HEAP_TYPE_DEFAULT, &destination_desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12Resource* readback = sk_committed(device, D3D12_HEAP_TYPE_READBACK, &readback_desc, D3D12_RESOURCE_STATE_COPY_DEST);
    CHECK(destination && readback);
    if (!destination || !readback)
        return 1;
    sk_pc_object* pc_destination = sk_pc_of_wrapper(destination);
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav;
    memset(&uav, 0, sizeof(uav));
    uav.Format = DXGI_FORMAT_R32_TYPELESS;
    uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uav.Buffer.NumElements = 16;
    uav.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 1));
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 3));
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 5));
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 9));
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 11));
    sk_api_pc->device_create_unordered_access_view(pc_device, pc_destination, nullptr, &uav, sk_slot(cpu0, increment, 13));

    size_t dxil_bytes = 0;
    void* dxil = sk_load_file("placed_structured_cs.dxil", &dxil_bytes);
    printf("PS: placed_structured_cs.dxil bytes=%zu\n", dxil_bytes);
    if (!dxil || dxil_bytes < 4)
        return 2;

    D3D12_DESCRIPTOR_RANGE ranges[2];
    memset(ranges, 0, sizeof(ranges));
    ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    ranges[0].NumDescriptors = 1;
    ranges[0].BaseShaderRegister = 0;
    ranges[0].RegisterSpace = 0;
    ranges[0].OffsetInDescriptorsFromTableStart = 0;
    ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    ranges[1].NumDescriptors = 1;
    ranges[1].BaseShaderRegister = 0;
    ranges[1].RegisterSpace = 0;
    ranges[1].OffsetInDescriptorsFromTableStart = 1;
    D3D12_ROOT_PARAMETER parameter;
    memset(&parameter, 0, sizeof(parameter));
    parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameter.DescriptorTable.NumDescriptorRanges = 2;
    parameter.DescriptorTable.pDescriptorRanges = ranges;
    parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC versioned;
    memset(&versioned, 0, sizeof(versioned));
    versioned.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
    versioned.Desc_1_0.NumParameters = 1;
    versioned.Desc_1_0.pParameters = &parameter;
    sk_pc_object* signature_blob = nullptr;
    sk_pc_object* signature_error = nullptr;
    CHECK(SUCCEEDED(sk_api_pc->serialize_versioned_root_signature(&versioned, &signature_blob, &signature_error)) && signature_blob);
    if (!signature_blob)
        return 1;
    ID3D12RootSignature* root_signature = nullptr;
    CHECK(SUCCEEDED(device->CreateRootSignature(0, sk_api_pc->blob_get_buffer(signature_blob), sk_api_pc->blob_get_size(signature_blob),
        IID_ID3D12RootSignature, reinterpret_cast<void**>(&root_signature))));
    if (!root_signature)
        return 1;

    D3D12_COMPUTE_PIPELINE_STATE_DESC pso_desc;
    memset(&pso_desc, 0, sizeof(pso_desc));
    pso_desc.pRootSignature = reinterpret_cast<ID3D12RootSignature*>(sk_pc_of_wrapper(root_signature));
    pso_desc.CS.pShaderBytecode = dxil;
    pso_desc.CS.BytecodeLength = dxil_bytes;
    sk_pc_object* pso = nullptr;
    const HRESULT pso_hr = sk_api_pc->device_create_compute_pipeline_state(pc_device, &pso_desc, &pso);
    printf("PS: CreateComputePipelineState hr=0x%08lx pso=%p\n", (unsigned long)pso_hr, static_cast<void*>(pso));
    CHECK(SUCCEEDED(pso_hr) && pso);
    if (!pso)
        return 1;

    sk_pc_command_queue_desc queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = SK_PC_COMMAND_LIST_TYPE_DIRECT;
    queue_desc.NodeMask = 1;
    sk_pc_object* queue = nullptr;
    sk_pc_object* fence = nullptr;
    CHECK(SUCCEEDED(sk_api_pc->device_create_command_queue(pc_device, &queue_desc, &queue)) && queue);
    CHECK(SUCCEEDED(sk_api_pc->device_create_fence(pc_device, 0, 0, &fence)) && fence);
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(queue && fence && event);
    if (!queue || !fence || !event)
        return 1;

    sk_gpu g;
    memset(&g, 0, sizeof(g));
    g.device = pc_device;
    g.heap = heap;
    g.queue = queue;
    g.fence = fence;
    g.pso = pso;
    g.root_signature = sk_pc_of_wrapper(root_signature);
    g.destination = pc_destination;
    g.readback = sk_pc_of_wrapper(readback);
    g.event = event;

    unsigned char got[64];
    sk_gpu_descriptor_handle table = gpu0;
    const bool first = sk_dispatch(&g, table, got);
    UINT fit = 0;
    for (UINT i = 0; i < 32; ++i)
        fit += got[i] == ramp[0x18 + i];
    printf("PS: fallback readback %u/32\n", fit);
    CHECK(first && fit == 32);

    table.ptr = gpu0.ptr + (uint64_t)increment * 2;
    const bool second = sk_dispatch(&g, table, got);
    UINT sit = 0;
    for (UINT i = 0; i < 32; ++i)
        sit += got[i] == ramp[0x20 + i];
    printf("PS: aligned structured readback %u/32\n", sit);
    CHECK(second && sit == 32);

    table.ptr = gpu0.ptr + (uint64_t)increment * 4;
    const bool third = sk_dispatch(&g, table, got);
    UINT fit1 = 0;
    for (UINT i = 0; i < 32; ++i)
        fit1 += got[i] == ramp[0x28 + i];
    printf("PS: FirstElement=1 readback %u/32\n", fit1);
    CHECK(third && fit1 == 32);

    table.ptr = gpu0.ptr + (uint64_t)increment * 8;
    const bool fourth = sk_dispatch(&g, table, got);
    UINT kept = 0;
    for (UINT i = 0; i < 32; ++i)
        kept += got[i] == ramp[0x30 + i];
    printf("PS: garbage FirstElement kept the sentinel view %u/32\n", kept);
    CHECK(fourth && kept == 32);

    table.ptr = gpu0.ptr + (uint64_t)increment * 10;
    const bool fifth = sk_dispatch(&g, table, got);
    UINT kept_add = 0;
    for (UINT i = 0; i < 32; ++i)
        kept_add += got[i] == ramp[0x30 + i];
    printf("PS: wrapping FirstElement add kept the sentinel view %u/32\n", kept_add);
    CHECK(fifth && kept_add == 32);

    table.ptr = gpu0.ptr + (uint64_t)increment * 12;
    const bool sixth = sk_dispatch(&g, table, got);
    UINT kept_bytes = 0;
    for (UINT i = 0; i < 32; ++i)
        kept_bytes += got[i] == ramp[0x40 + i];
    printf("PS: wrapping byte-offset add kept the structured sentinel view %u/32\n", kept_bytes);
    CHECK(sixth && kept_bytes == 32);

    printf("PS: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
