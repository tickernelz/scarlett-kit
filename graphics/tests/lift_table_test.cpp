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

typedef HRESULT (D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT (D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);

static int sk_failures;
#define CHECK(cond) do { if (!(cond)) { printf("LT: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("LT: ok %s\n", #cond); } while (0)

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
    printf("LT: xmem hook region base=%p mapped=%d\n", base, mapped ? 1 : 0);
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

static const uint32_t sk_pattern_kit = 0xC0FFEE11u;
static const uint32_t sk_pattern_foreign = 0x0BAD0BADu;
static const uint32_t sk_pattern_game = 0x6A6E0001u;

static sk_pc_api* sk_api_pc;
static ID3D12Device11* sk_device;
static sk_pc_object* sk_pc_device;
static sk_pc_object* sk_queue;
static sk_pc_object* sk_fence;
static uint64_t sk_signal;
static HANDLE sk_event;
static sk_pc_object* sk_destination;
static sk_pc_object* sk_readback;
static sk_pc_object* sk_pc_heap;
static UINT sk_increment;

static sk_wrap* sk_wrapper(void* object)
{
    return reinterpret_cast<sk_wrap*>(object) - 1;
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

static sk_pc_object* sk_buffer(D3D12_HEAP_TYPE heap_type, D3D12_RESOURCE_STATES state, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = heap_type;
    props.CreationNodeMask = 1;
    props.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = 256;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = flags;
    ID3D12Resource* resource = nullptr;
    const HRESULT hr = sk_device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr) || !resource)
    {
        printf("LT: CreateCommittedResource heap=%u hr=0x%08lx\n", (unsigned)heap_type, (unsigned long)hr);
        return nullptr;
    }
    return sk_wrapper(resource)->pc;
}

static sk_pc_object* sk_source(uint32_t pattern)
{
    sk_pc_object* buffer = sk_buffer(D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_RESOURCE_FLAG_NONE);
    void* mapped = nullptr;
    if (!buffer || FAILED(sk_api_pc->resource_map(buffer, &mapped, nullptr)) || !mapped)
        return nullptr;
    uint32_t words[64];
    for (uint32_t i = 0; i < 64; ++i)
        words[i] = pattern;
    memcpy(mapped, words, sizeof(words));
    sk_api_pc->resource_unmap(buffer, nullptr);
    return buffer;
}

static sk_cpu_descriptor_handle sk_slot(uint64_t index)
{
    sk_cpu_descriptor_handle h = sk_api_pc->heap_get_cpu_start(sk_pc_heap);
    h.ptr += (size_t)(index * sk_increment);
    return h;
}

static void sk_raw_srv(sk_pc_object* buffer, uint64_t index)
{
    D3D12_SHADER_RESOURCE_VIEW_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Format = DXGI_FORMAT_R32_TYPELESS;
    desc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    desc.Buffer.NumElements = 64;
    desc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
    sk_api_pc->device_create_shader_resource_view(sk_pc_device, buffer, &desc, sk_slot(index));
}

static void sk_raw_uav(sk_pc_object* buffer, uint64_t index)
{
    D3D12_UNORDERED_ACCESS_VIEW_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Format = DXGI_FORMAT_R32_TYPELESS;
    desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    desc.Buffer.NumElements = 64;
    desc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    sk_api_pc->device_create_unordered_access_view(sk_pc_device, buffer, nullptr, &desc, sk_slot(index));
}

static sk_pc_object* sk_pso(ID3D12RootSignature* root_signature, const void* dxil, size_t dxil_bytes)
{
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.pRootSignature = reinterpret_cast<ID3D12RootSignature*>(sk_wrapper(root_signature)->pc);
    desc.CS.pShaderBytecode = dxil;
    desc.CS.BytecodeLength = dxil_bytes;
    sk_pc_object* pso = nullptr;
    const HRESULT hr = sk_api_pc->device_create_compute_pipeline_state(sk_pc_device, &desc, &pso);
    printf("LT: pc CreateComputePipelineState hr=0x%08lx\n", (unsigned long)hr);
    return SUCCEEDED(hr) ? pso : nullptr;
}

static ID3D12RootSignature* sk_root_signature(const D3D12_ROOT_PARAMETER1* params, UINT count)
{
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    desc.Desc_1_1.NumParameters = count;
    desc.Desc_1_1.pParameters = params;
    sk_pc_object* blob = nullptr;
    sk_pc_object* error = nullptr;
    if (FAILED(sk_api_pc->serialize_versioned_root_signature(&desc, &blob, &error)) || !blob)
        return nullptr;
    if (error)
        sk_api_pc->object_release(error);
    ID3D12RootSignature* root_signature = nullptr;
    const HRESULT hr = sk_device->CreateRootSignature(0, sk_api_pc->blob_get_buffer(blob), sk_api_pc->blob_get_size(blob), IID_ID3D12RootSignature,
        reinterpret_cast<void**>(&root_signature));
    sk_api_pc->object_release(blob);
    return SUCCEEDED(hr) ? root_signature : nullptr;
}

static ID3D12GraphicsCommandList* sk_kit_list(void)
{
    ID3D12CommandAllocator* allocator = nullptr;
    if (FAILED(sk_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&allocator))))
        return nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    if (FAILED(sk_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&list))))
        return nullptr;
    return list;
}

static uint32_t sk_submit(sk_pc_object* list, sk_pc_object* pso)
{
    sk_api_pc->list_set_pipeline_state(list, pso);
    sk_api_pc->list_dispatch(list, 1, 1, 1);
    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(sk_destination);
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    sk_api_pc->list_resource_barrier(list, 1, &barrier);
    sk_api_pc->list_copy_buffer_region(list, sk_readback, 0, sk_destination, 0, 4);
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    sk_api_pc->list_resource_barrier(list, 1, &barrier);
    if (FAILED(sk_api_pc->list_close(list)) || FAILED(sk_api_pc->queue_execute_command_lists(sk_queue, 1, &list))
        || FAILED(sk_api_pc->queue_signal(sk_queue, sk_fence, ++sk_signal)) || FAILED(sk_api_pc->fence_set_event_on_completion(sk_fence, sk_signal, sk_event))
        || WaitForSingleObject(sk_event, 20000) != WAIT_OBJECT_0)
        return 0xfffffff0u;
    void* mapped = nullptr;
    if (FAILED(sk_api_pc->resource_map(sk_readback, &mapped, nullptr)) || !mapped)
        return 0xfffffff1u;
    uint32_t value = 0;
    memcpy(&value, mapped, sizeof(value));
    sk_api_pc->resource_unmap(sk_readback, nullptr);
    return value;
}

int main()
{
    sk_api_pc = sk_pc_api_get();
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    CHECK(LoadLibraryA("xmem.dll") != nullptr);
    sk_pfn_create_device create_device = shim ? reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice")) : nullptr;
    sk_pfn_vm vm_fn = shim ? reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX")) : nullptr;
    CHECK(sk_api_pc && create_device && vm_fn);
    if (!sk_api_pc || !create_device || !vm_fn)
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
    CHECK(SUCCEEDED(create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&sk_device))) && sk_device);
    if (!sk_device)
        return 1;
    sk_pc_device = sk_wrapper(sk_device)->pc;
    sk_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    size_t dxil_bytes = 0;
    void* dxil = sk_load_file("rs_lift_bindings_cs.dxil", &dxil_bytes);
    if (!dxil || dxil_bytes < 4)
    {
        printf("LT: FAIL rs_lift_bindings_cs.dxil is missing; run the script that compiles it\n");
        return 2;
    }

    D3D12_DESCRIPTOR_HEAP_DESC heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap_desc.NumDescriptors = 8;
    heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    ID3D12DescriptorHeap* heap = nullptr;
    CHECK(SUCCEEDED(sk_device->CreateDescriptorHeap(&heap_desc, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&heap))) && heap);
    if (!heap)
        return 1;
    sk_pc_heap = sk_wrapper(heap)->pc;
    sk_increment = sk_api_pc->device_get_descriptor_handle_increment_size(sk_pc_device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const uint64_t gpu0 = sk_api_pc->heap_get_gpu_start(sk_pc_heap).ptr;
    const uint64_t kit_table = sk_wrapper(heap)->lift_table_gpu;
    const uint64_t kit_index = kit_table > gpu0 ? (kit_table - gpu0) / sk_increment : 0;
    printf("LT: heap gpu0=0x%llx kit table gpu=0x%llx index=%llu increment=%u\n", (unsigned long long)gpu0, (unsigned long long)kit_table,
        (unsigned long long)kit_index, sk_increment);
    CHECK(kit_table > gpu0 && (kit_table - gpu0) % sk_increment == 0 && kit_index >= heap_desc.NumDescriptors);

    sk_pc_command_queue_desc queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queue_desc.NodeMask = 1;
    CHECK(SUCCEEDED(sk_api_pc->device_create_command_queue(sk_pc_device, &queue_desc, &sk_queue)));
    CHECK(SUCCEEDED(sk_api_pc->device_create_fence(sk_pc_device, 0, 0, &sk_fence)));
    sk_destination = sk_buffer(D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    sk_readback = sk_buffer(D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_FLAG_NONE);
    sk_pc_object* kit_source = sk_source(sk_pattern_kit);
    sk_pc_object* foreign_source = sk_source(sk_pattern_foreign);
    sk_pc_object* game_source = sk_source(sk_pattern_game);
    sk_pc_object* spare = sk_buffer(D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    CHECK(sk_queue && sk_fence && sk_destination && sk_readback && kit_source && foreign_source && game_source && spare);
    if (!sk_queue || !sk_fence || !sk_destination || !sk_readback || !kit_source || !foreign_source || !game_source || !spare)
        return 1;

    D3D12_ROOT_PARAMETER1 constants;
    memset(&constants, 0, sizeof(constants));
    constants.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    constants.Constants.Num32BitValues = 4;
    constants.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    static const D3D12_DESCRIPTOR_RANGE1 srv_t0 = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE, 0};
    D3D12_ROOT_PARAMETER1 srv_table;
    memset(&srv_table, 0, sizeof(srv_table));
    srv_table.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    srv_table.DescriptorTable.NumDescriptorRanges = 1;
    srv_table.DescriptorTable.pDescriptorRanges = &srv_t0;
    srv_table.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    ID3D12RootSignature* no_lift = sk_root_signature(&constants, 1);
    ID3D12RootSignature* game_t0 = sk_root_signature(&srv_table, 1);
    CHECK(no_lift && game_t0);
    if (!no_lift || !game_t0)
        return 1;
    printf("LT: lift_params no_lift=%u game_t0=%u (want 2 and 2)\n", sk_wrapper(no_lift)->lift_params, sk_wrapper(game_t0)->lift_params);
    CHECK(sk_wrapper(no_lift)->lift_params == 2 && sk_wrapper(game_t0)->lift_params == 2);
    sk_pc_object* pso_no_lift = sk_pso(no_lift, dxil, dxil_bytes);
    sk_pc_object* pso_game_t0 = sk_pso(game_t0, dxil, dxil_bytes);
    CHECK(pso_no_lift && pso_game_t0);
    if (!pso_no_lift || !pso_game_t0)
        return 1;

    ID3D12GraphicsCommandList* list = sk_kit_list();
    CHECK(list != nullptr);
    if (!list)
        return 1;
    list->SetDescriptorHeaps(1, &heap);
    list->SetComputeRootSignature(no_lift);
    uint32_t value = sk_submit(sk_wrapper(list)->pc, pso_no_lift);
    HRESULT removed = sk_api_pc->device_get_device_removed_reason(sk_pc_device);
    printf("LT: A kit null table: dispatch completed value=0x%08x removed=0x%08lx (want completion, removed 0)\n", value, (unsigned long)removed);
    CHECK(value < 0xfffffff0u && removed == 0);

    sk_raw_srv(foreign_source, 0);
    sk_raw_uav(sk_destination, 1);
    sk_pc_object* raw_allocator = nullptr;
    sk_pc_object* raw_list = nullptr;
    CHECK(SUCCEEDED(sk_api_pc->device_create_command_allocator(sk_pc_device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &raw_allocator)));
    CHECK(SUCCEEDED(sk_api_pc->device_create_command_list(sk_pc_device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, raw_allocator, nullptr, &raw_list)));
    sk_api_pc->list_set_descriptor_heaps(raw_list, 1, &sk_pc_heap);
    sk_api_pc->list_set_compute_root_signature(raw_list, sk_wrapper(no_lift)->pc);
    value = sk_submit(raw_list, pso_no_lift);
    printf("LT: B control, root signature set without the kit: value=0x%08x (want anything but 0x%08x)\n", value, sk_pattern_kit);
    CHECK(value != sk_pattern_kit);

    sk_raw_srv(kit_source, kit_index + SK_PC_LIFT_TABLE_MEM_SRV);
    sk_raw_uav(sk_destination, kit_index + SK_PC_LIFT_TABLE_OUT_UAV);
    list = sk_kit_list();
    CHECK(list != nullptr);
    if (!list)
        return 1;
    list->SetDescriptorHeaps(1, &heap);
    list->SetComputeRootSignature(no_lift);
    value = sk_submit(sk_wrapper(list)->pc, pso_no_lift);
    printf("LT: C kit binds its table after SetComputeRootSignature: value=0x%08x (want 0x%08x)\n", value, sk_pattern_kit);
    CHECK(value == sk_pattern_kit);

    list = sk_kit_list();
    CHECK(list != nullptr);
    if (!list)
        return 1;
    list->SetComputeRootSignature(no_lift);
    list->SetDescriptorHeaps(1, &heap);
    value = sk_submit(sk_wrapper(list)->pc, pso_no_lift);
    printf("LT: D heaps set after the root signature: value=0x%08x (want 0x%08x)\n", value, sk_pattern_kit);
    CHECK(value == sk_pattern_kit);

    sk_raw_srv(game_source, 2);
    sk_raw_uav(spare, 1);
    list = sk_kit_list();
    CHECK(list != nullptr);
    if (!list)
        return 1;
    list->SetDescriptorHeaps(1, &heap);
    list->SetComputeRootSignature(game_t0);
    sk_api_pc->list_set_compute_root_descriptor_table(sk_wrapper(list)->pc, 0, sk_gpu_descriptor_handle{ gpu0 + 2ull * sk_increment });
    value = sk_submit(sk_wrapper(list)->pc, pso_game_t0);
    printf("LT: E game owns t0, the kit table supplies only u0: value=0x%08x (want 0x%08x)\n", value, sk_pattern_game);
    CHECK(value == sk_pattern_game);

    removed = sk_api_pc->device_get_device_removed_reason(sk_pc_device);
    printf("LT: device removed reason hr=0x%08lx\n", (unsigned long)removed);
    CHECK(removed == 0);
    printf("LT: RESULT %s failures=%d\n", sk_failures ? "FAIL" : "PASS", sk_failures);
    free(dxil);
    return sk_failures ? 1 : 0;
}
