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
#define CHECK(cond) do { if (!(cond)) { printf("NV: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("NV: ok %s\n", #cond); } while (0)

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

struct sk_gpu
{
    sk_pc_object* device;
    sk_pc_object* heap;
    sk_pc_object* queue;
    sk_pc_object* pso;
    sk_pc_object* root_signature;
    sk_pc_object* fence;
    sk_pc_object* destination;
    sk_pc_object* readback;
    sk_pc_object* texture;
    sk_cpu_descriptor_handle rtv;
    bool promote;
    sk_gpu_descriptor_handle gpu_base;
    uint64_t signal;
    HANDLE event;
};

static uint32_t sk_dispatch(sk_gpu* g)
{
    sk_pc_object* allocator = nullptr;
    sk_pc_object* list = nullptr;
    if (FAILED(sk_api_pc->device_create_command_allocator(g->device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &allocator)))
        return 0xfffffff6u;
    if (FAILED(sk_api_pc->device_create_command_list(g->device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, &list)))
        return 0xfffffff5u;
    if (g->promote)
    {
        const float clear[4] = { 0.5f, 0.5f, 0.5f, 0.5f };
        sk_api_pc->list_clear_render_target_view(list, g->rtv, clear, 0, nullptr);
        D3D12_RESOURCE_BARRIER promote;
        memset(&promote, 0, sizeof(promote));
        promote.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        promote.Transition.pResource = reinterpret_cast<ID3D12Resource*>(g->texture);
        promote.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        promote.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        promote.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        sk_api_pc->list_resource_barrier(list, 1, &promote);
        g->promote = false;
    }
    sk_api_pc->list_set_descriptor_heaps(list, 1, &g->heap);
    sk_api_pc->list_set_compute_root_signature(list, g->root_signature);
    sk_api_pc->list_set_pipeline_state(list, g->pso);
    sk_api_pc->list_set_compute_root_descriptor_table(list, 0, g->gpu_base);
    sk_api_pc->list_dispatch(list, 1, 1, 1);
    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(g->destination);
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    sk_api_pc->list_resource_barrier(list, 1, &barrier);
    sk_api_pc->list_copy_buffer_region(list, g->readback, 0, g->destination, 0, 4);
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    sk_api_pc->list_resource_barrier(list, 1, &barrier);
    const sk_hresult close_hr = sk_api_pc->list_close(list);
    if (FAILED(close_hr))
    {
        printf("NV: list_close hr=0x%08x\n", (unsigned)close_hr);
        return 0xfffffffcu;
    }
    if (FAILED(sk_api_pc->queue_execute_command_lists(g->queue, 1, &list)))
        return 0xfffffffbu;
    if (FAILED(sk_api_pc->queue_signal(g->queue, g->fence, ++g->signal)))
        return 0xfffffffau;
    if (FAILED(sk_api_pc->fence_set_event_on_completion(g->fence, g->signal, g->event)))
        return 0xfffffff9u;
    if (WaitForSingleObject(g->event, 20000) != WAIT_OBJECT_0)
        return 0xfffffff8u;
    void* mapped = nullptr;
    const sk_hresult map_hr = sk_api_pc->resource_map(g->readback, &mapped, nullptr);
    if (FAILED(map_hr) || !mapped)
    {
        printf("NV: resource_map hr=0x%08x mapped=%p\n", (unsigned)map_hr, mapped);
        return 0xfffffff7u;
    }
    uint32_t value = 0;
    memcpy(&value, mapped, sizeof(value));
    sk_api_pc->resource_unmap(g->readback, nullptr);
    return value;
}

static sk_pc_object* sk_committed(ID3D12Device* device, D3D12_HEAP_TYPE heap_type, const D3D12_RESOURCE_DESC* desc, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = heap_type;
    props.CreationNodeMask = 1;
    props.VisibleNodeMask = 1;
    ID3D12Resource* resource = nullptr;
    const HRESULT hr = device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, desc, state, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr) || !resource)
    {
        printf("NV: CreateCommittedResource heap=%u hr=0x%08lx\n", (unsigned)heap_type, (unsigned long)hr);
        return nullptr;
    }
    return sk_pc_of_wrapper(resource);
}

static D3D12_RESOURCE_DESC sk_buffer_desc(uint64_t bytes)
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
    return desc;
}

int main()
{
    sk_api_pc = sk_pc_api_get();
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    if (!shim || !sk_api_pc)
    {
        printf("NV: FAIL load shim=%p api=%p\n", static_cast<void*>(shim), static_cast<void*>(sk_api_pc));
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    CHECK(create_device && vm_fn);
    if (!create_device || !vm_fn)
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
    printf("NV: D3D12XboxCreateDevice hr=0x%08lx device=%p\n", (unsigned long)device_hr, static_cast<void*>(device));
    CHECK(SUCCEEDED(device_hr) && device);
    if (!device)
        return 1;

    sk_gpu g;
    memset(&g, 0, sizeof(g));
    g.device = sk_pc_of_wrapper(device);
    g.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(g.device && g.event);

    sk_pc_descriptor_heap_desc heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap_desc.NumDescriptors = 8;
    heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    CHECK(SUCCEEDED(sk_api_pc->device_create_descriptor_heap(g.device, &heap_desc, &g.heap)));
    if (!g.heap)
        return 1;
    const UINT increment = sk_api_pc->device_get_descriptor_handle_increment_size(g.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const sk_cpu_descriptor_handle pc_base = sk_api_pc->heap_get_cpu_start(g.heap);
    g.gpu_base = sk_api_pc->heap_get_gpu_start(g.heap);
    CHECK(increment >= 32 && pc_base.ptr && g.gpu_base.ptr);
    printf("NV: heap pc_base=0x%llx gpu_base=0x%llx increment=%u\n",
        (unsigned long long)pc_base.ptr, (unsigned long long)g.gpu_base.ptr, increment);

    size_t dxil_bytes = 0;
    void* dxil = sk_load_file("null_view_cs.dxil", &dxil_bytes);
    printf("NV: null_view_cs.dxil bytes=%zu\n", dxil_bytes);
    if (!dxil || dxil_bytes < 4)
    {
        printf("NV: FAIL the compute shader is missing; run the script that compiles it\n");
        return 2;
    }

    D3D12_DESCRIPTOR_RANGE ranges[2];
    memset(ranges, 0, sizeof(ranges));
    ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    ranges[0].NumDescriptors = 2;
    ranges[0].BaseShaderRegister = 0;
    ranges[0].RegisterSpace = 0;
    ranges[0].OffsetInDescriptorsFromTableStart = 0;
    ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    ranges[1].NumDescriptors = 2;
    ranges[1].BaseShaderRegister = 0;
    ranges[1].RegisterSpace = 0;
    ranges[1].OffsetInDescriptorsFromTableStart = 2;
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
    versioned.Desc_1_0.NumStaticSamplers = 0;
    versioned.Desc_1_0.pStaticSamplers = nullptr;
    versioned.Desc_1_0.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    sk_pc_object* signature_blob = nullptr;
    sk_pc_object* signature_error = nullptr;
    const HRESULT serialize_hr = sk_api_pc->serialize_versioned_root_signature(&versioned, &signature_blob, &signature_error);
    printf("NV: serialize root signature hr=0x%08lx\n", (unsigned long)serialize_hr);
    CHECK(SUCCEEDED(serialize_hr) && signature_blob);
    if (!signature_blob)
        return 1;
    ID3D12RootSignature* root_signature = nullptr;
    CHECK(SUCCEEDED(device->CreateRootSignature(0, sk_api_pc->blob_get_buffer(signature_blob), sk_api_pc->blob_get_size(signature_blob),
        IID_ID3D12RootSignature, reinterpret_cast<void**>(&root_signature))));
    if (!root_signature)
        return 1;
    g.root_signature = sk_pc_of_wrapper(root_signature);

    D3D12_COMPUTE_PIPELINE_STATE_DESC pso_desc;
    memset(&pso_desc, 0, sizeof(pso_desc));
    pso_desc.pRootSignature = reinterpret_cast<ID3D12RootSignature*>(g.root_signature);
    pso_desc.CS.pShaderBytecode = dxil;
    pso_desc.CS.BytecodeLength = dxil_bytes;
    const HRESULT pso_hr = sk_api_pc->device_create_compute_pipeline_state(g.device, &pso_desc, &g.pso);
    printf("NV: pc CreateComputePipelineState hr=0x%08lx pso=%p\n", (unsigned long)pso_hr, static_cast<void*>(g.pso));
    CHECK(SUCCEEDED(pso_hr) && g.pso);
    if (!g.pso)
        return 1;

    sk_pc_command_queue_desc queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queue_desc.NodeMask = 1;
    CHECK(SUCCEEDED(sk_api_pc->device_create_command_queue(g.device, &queue_desc, &g.queue)));
    CHECK(SUCCEEDED(sk_api_pc->device_create_fence(g.device, 0, 0, &g.fence)));
    if (!g.queue || !g.fence)
        return 1;

    const D3D12_RESOURCE_DESC source_desc = sk_buffer_desc(16);
    const D3D12_RESOURCE_DESC destination_desc = sk_buffer_desc(16);
    const D3D12_RESOURCE_DESC readback_desc = sk_buffer_desc(16);
    sk_pc_object* source = sk_committed(device, D3D12_HEAP_TYPE_UPLOAD, &source_desc, D3D12_RESOURCE_STATE_GENERIC_READ);
    g.destination = sk_committed(device, D3D12_HEAP_TYPE_DEFAULT, &destination_desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    g.readback = sk_committed(device, D3D12_HEAP_TYPE_READBACK, &readback_desc, D3D12_RESOURCE_STATE_COPY_DEST);
    CHECK(source && g.destination && g.readback);
    if (!source || !g.destination || !g.readback)
        return 1;

    D3D12_RESOURCE_DESC texture_desc;
    memset(&texture_desc, 0, sizeof(texture_desc));
    texture_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texture_desc.Width = 1;
    texture_desc.Height = 1;
    texture_desc.DepthOrArraySize = 1;
    texture_desc.MipLevels = 1;
    texture_desc.Format = DXGI_FORMAT_R32_FLOAT;
    texture_desc.SampleDesc.Count = 1;
    texture_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    texture_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    g.texture = sk_committed(device, D3D12_HEAP_TYPE_DEFAULT, &texture_desc, D3D12_RESOURCE_STATE_RENDER_TARGET);
    CHECK(g.texture != nullptr);
    if (!g.texture)
        return 1;

    void* mapped = nullptr;
    CHECK(SUCCEEDED(sk_api_pc->resource_map(source, &mapped, nullptr)) && mapped != nullptr);
    if (mapped)
    {
        const uint32_t one = 1;
        memcpy(mapped, &one, sizeof(one));
        sk_api_pc->resource_unmap(source, nullptr);
    }
    sk_pc_rtv_desc rtv_desc;
    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.Format = DXGI_FORMAT_R32_FLOAT;
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    g.rtv = sk_slot(pc_base, increment, 4);
    sk_api_pc->device_create_render_target_view(g.device, g.texture, &rtv_desc, g.rtv);

    D3D12_SHADER_RESOURCE_VIEW_DESC real_srv;
    memset(&real_srv, 0, sizeof(real_srv));
    real_srv.Format = DXGI_FORMAT_R32_FLOAT;
    real_srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    real_srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    real_srv.Texture2D.MipLevels = 1;
    D3D12_SHADER_RESOURCE_VIEW_DESC source_srv;
    memset(&source_srv, 0, sizeof(source_srv));
    source_srv.Format = DXGI_FORMAT_R32_UINT;
    source_srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    source_srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    source_srv.Buffer.NumElements = 4;
    D3D12_UNORDERED_ACCESS_VIEW_DESC destination_uav;
    memset(&destination_uav, 0, sizeof(destination_uav));
    destination_uav.Format = DXGI_FORMAT_R32_UINT;
    destination_uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    destination_uav.Buffer.NumElements = 4;

    sk_api_pc->device_create_shader_resource_view(g.device, g.texture, &real_srv, sk_slot(pc_base, increment, 0));
    sk_api_pc->device_create_shader_resource_view(g.device, source, &source_srv, sk_slot(pc_base, increment, 1));
    sk_api_pc->device_create_unordered_access_view(g.device, g.destination, nullptr, &destination_uav, sk_slot(pc_base, increment, 3));

    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC null_srv;
    memset(&null_srv, 0, sizeof(null_srv));
    null_srv.Format = DXGI_FORMAT_R32_FLOAT;
    null_srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    null_srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    D3D12_RESOURCE_DESC guest_texture;
    memset(&guest_texture, 0, sizeof(guest_texture));
    guest_texture.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    guest_texture.Width = 128;
    guest_texture.Height = 72;
    guest_texture.DepthOrArraySize = 1;
    guest_texture.MipLevels = 7;
    guest_texture.Format = DXGI_FORMAT_R32_FLOAT;
    guest_texture.SampleDesc.Count = 1;

    g.promote = true;
    uint32_t value = sk_dispatch(&g);
    printf("NV: A real texture in t0 reads back %u (want 2)\n", value);
    CHECK(value == 2);

    device->CreatePlacedRawShaderResourceViewX(&guest_texture, &null_srv, sk_xbox_slot(pc_base, increment, 0));
    value = sk_dispatch(&g);
    printf("NV: B null R32_FLOAT TEXTURE2D SRV in t0 reads back %u (want 1)\n", value);
    CHECK(value == 1);

    sk_api_pc->device_create_shader_resource_view(g.device, g.texture, &real_srv, sk_slot(pc_base, increment, 0));
    value = sk_dispatch(&g);
    printf("NV: C the real texture back in t0 reads back %u (want 2)\n", value);
    CHECK(value == 2);

    null_srv.Format = DXGI_FORMAT_R9G9B9E5_SHAREDEXP;
    device->CreatePlacedRawShaderResourceViewX(nullptr, &null_srv, sk_xbox_slot(pc_base, increment, 0));
    value = sk_dispatch(&g);
    printf("NV: D null R9G9B9E5 TEXTURE2D SRV replaces it, reads back %u (want 1)\n", value);
    CHECK(value == 1);

    sk_api_pc->device_create_shader_resource_view(g.device, g.texture, &real_srv, sk_slot(pc_base, increment, 0));
    null_srv.ResourceLocation = 0x12345000ull;
    device->CreatePlacedRawShaderResourceViewX(&guest_texture, &null_srv, sk_xbox_slot(pc_base, increment, 0));
    value = sk_dispatch(&g);
    printf("NV: E unmapped location 0x12345000 leaves the real texture in t0, reads back %u (want 2)\n", value);
    CHECK(value == 2);

    D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC null_uav;
    memset(&null_uav, 0, sizeof(null_uav));
    null_uav.Format = DXGI_FORMAT_R32_UINT;
    null_uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    null_uav.Buffer.NumElements = 4;
    device->CreatePlacedRawUnorderedAccessViewX(nullptr, &null_uav, sk_xbox_slot(pc_base, increment, 2));
    value = sk_dispatch(&g);
    printf("NV: F null R32_UINT BUFFER UAV bound at u0 still runs, reads back %u (want 2)\n", value);
    CHECK(value == 2);

    const HRESULT removed = sk_api_pc->device_get_device_removed_reason(g.device);
    printf("NV: device removed reason hr=0x%08lx\n", (unsigned long)removed);
    CHECK(removed == 0);

    printf("NV: RESULT %s failures=%d\n", sk_failures ? "FAIL" : "PASS", sk_failures);
    return sk_failures ? 1 : 0;
}
