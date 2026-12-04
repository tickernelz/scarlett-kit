static IDXGIFactory4* sk_dxgi_factory(void)
{
    HMODULE dxgi = LoadLibraryA("dxgi.dll");
    if (!dxgi)
    {
        sk_pc_log("dxgi.dll not found");
        return nullptr;
    }
    sk_pfn_create_dxgi_factory2 create_factory = reinterpret_cast<sk_pfn_create_dxgi_factory2>(GetProcAddress(dxgi, "CreateDXGIFactory2"));
    if (!create_factory)
    {
        sk_pc_log("CreateDXGIFactory2 not exported by dxgi.dll");
        return nullptr;
    }
    IDXGIFactory4* factory = nullptr;
    HRESULT hr = create_factory(0, IID_IDXGIFactory4, reinterpret_cast<void**>(&factory));
    if (FAILED(hr) || !factory)
    {
        sk_pc_log("CreateDXGIFactory2 failed");
        return nullptr;
    }
    return factory;
}

static void sk_device_get_adapter_name(sk_pc_object* d, char* out_name, uint32_t out_bytes)
{
    if (!out_name || out_bytes == 0)
        return;
    out_name[0] = 0;
    IDXGIFactory4* factory = sk_dxgi_factory();
    if (!factory)
        return;
    LUID luid;
    memset(&luid, 0, sizeof(luid));
    reinterpret_cast<ID3D12Device*>(d)->GetAdapterLuid(&luid);
    IDXGIAdapter* adapter = nullptr;
    HRESULT hr = factory->EnumAdapterByLuid(luid, IID_IDXGIAdapter, reinterpret_cast<void**>(&adapter));
    if (SUCCEEDED(hr) && adapter)
    {
        DXGI_ADAPTER_DESC desc;
        memset(&desc, 0, sizeof(desc));
        if (SUCCEEDED(adapter->GetDesc(&desc)))
        {
            char name[256];
            int n = WideCharToMultiByte(CP_ACP, 0, desc.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
            name[(n > 0 ? n : 1) - 1] = 0;
            _snprintf_s(out_name, out_bytes, _TRUNCATE, "%s", name);
        }
        adapter->Release();
    }
    else
    {
        sk_pc_log("EnumAdapterByLuid failed; adapter name unavailable");
    }
    factory->Release();
}

static const uint32_t sk_present_buffer_count = 2;

struct sk_present_slot
{
    ID3D12CommandAllocator* allocator;
    ID3D12GraphicsCommandList* list;
    uint64_t copy_value;
};

static ID3D12CommandQueue* sk_present_queue;
static IDXGISwapChain3* sk_present_chain;
static ID3D12Fence* sk_present_title_fence;
static uint64_t sk_present_title_value;
static ID3D12Fence* sk_present_copy_fence;
static uint64_t sk_present_copy_value;
static sk_present_slot sk_present_slots[sk_present_buffer_count];
static uint32_t sk_present_next_slot;
static uint32_t sk_present_width;
static uint32_t sk_present_height;
static uint32_t sk_present_format;

static void sk_present_release(void)
{
    for (sk_present_slot& slot : sk_present_slots)
    {
        if (slot.list)
            slot.list->Release();
        if (slot.allocator)
            slot.allocator->Release();
        slot = sk_present_slot();
    }
    if (sk_present_copy_fence)
        sk_present_copy_fence->Release();
    if (sk_present_title_fence)
        sk_present_title_fence->Release();
    if (sk_present_chain)
        sk_present_chain->Release();
    if (sk_present_queue)
        sk_present_queue->Release();
    sk_present_copy_fence = nullptr;
    sk_present_title_fence = nullptr;
    sk_present_chain = nullptr;
    sk_present_queue = nullptr;
}

static HRESULT sk_present_wait_copy(uint64_t value)
{
    if (sk_present_copy_fence->GetCompletedValue() >= value)
        return S_OK;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event)
        return E_FAIL;
    HRESULT hr = sk_present_copy_fence->SetEventOnCompletion(value, event);
    if (SUCCEEDED(hr) && WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
        hr = E_FAIL;
    CloseHandle(event);
    return hr;
}

static HRESULT sk_present_create_objects(ID3D12Device* dev, HWND window, uint32_t width, uint32_t height, uint32_t format)
{
    D3D12_COMMAND_QUEUE_DESC queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    HRESULT hr = dev->CreateCommandQueue(&queue_desc, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&sk_present_queue));
    if (FAILED(hr))
        return hr;
    IDXGIFactory4* factory = sk_dxgi_factory();
    if (!factory)
        return SK_E_FAIL;
    DXGI_SWAP_CHAIN_DESC1 desc;
    memset(&desc, 0, sizeof(desc));
    desc.Width = width;
    desc.Height = height;
    desc.Format = static_cast<DXGI_FORMAT>(format);
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = sk_present_buffer_count;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* chain = nullptr;
    hr = factory->CreateSwapChainForHwnd(sk_present_queue, window, &desc, nullptr, nullptr, &chain);
    factory->Release();
    if (FAILED(hr) || !chain)
    {
        sk_pc_log("CreateSwapChainForHwnd failed");
        return FAILED(hr) ? hr : SK_E_FAIL;
    }
    hr = chain->QueryInterface(IID_IDXGISwapChain3, reinterpret_cast<void**>(&sk_present_chain));
    chain->Release();
    if (FAILED(hr))
        return hr;
    hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&sk_present_title_fence));
    if (FAILED(hr))
        return hr;
    hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&sk_present_copy_fence));
    if (FAILED(hr))
        return hr;
    for (sk_present_slot& slot : sk_present_slots)
    {
        hr = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&slot.allocator));
        if (FAILED(hr))
            return hr;
        hr = dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, slot.allocator, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&slot.list));
        if (FAILED(hr))
            return hr;
        slot.list->Close();
    }
    return S_OK;
}

static sk_hresult sk_present_create(sk_pc_object* device, void* window, uint32_t width, uint32_t height, uint32_t format)
{
    if (sk_present_chain)
    {
        if (sk_present_width == width && sk_present_height == height && sk_present_format == format)
            return SK_S_OK;
        HRESULT hr = sk_present_wait_copy(sk_present_copy_value);
        if (SUCCEEDED(hr))
            hr = sk_present_chain->ResizeBuffers(0, width, height, static_cast<DXGI_FORMAT>(format), 0);
        if (FAILED(hr))
        {
            sk_pc_log("present: ResizeBuffers failed");
            return hr;
        }
        sk_present_width = width;
        sk_present_height = height;
        sk_present_format = format;
        return SK_S_OK;
    }
    if (!window || !width || !height)
        return SK_E_INVALIDARG;
    HRESULT hr = sk_present_create_objects(reinterpret_cast<ID3D12Device*>(device), static_cast<HWND>(window), width, height, format);
    if (FAILED(hr))
    {
        sk_present_release();
        return hr;
    }
    sk_present_width = width;
    sk_present_height = height;
    sk_present_format = format;
    sk_pc_log("present: flip-model swap chain created");
    return SK_S_OK;
}

static sk_bool32 sk_present_ready(void)
{
    return sk_present_chain != nullptr;
}

static sk_hresult sk_present_copy_resource(sk_pc_object* source, sk_pc_object* title_queue)
{
    if (!sk_present_chain || !source || !title_queue)
        return SK_E_FAIL;
    ID3D12CommandQueue* title = reinterpret_cast<ID3D12CommandQueue*>(title_queue);
    sk_present_slot& slot = sk_present_slots[sk_present_next_slot];
    HRESULT hr = sk_present_wait_copy(slot.copy_value);
    if (FAILED(hr))
        return hr;
    hr = title->Signal(sk_present_title_fence, ++sk_present_title_value);
    if (FAILED(hr))
        return hr;
    hr = sk_present_queue->Wait(sk_present_title_fence, sk_present_title_value);
    if (FAILED(hr))
        return hr;
    ID3D12Resource* back_buffer = nullptr;
    hr = sk_present_chain->GetBuffer(sk_present_chain->GetCurrentBackBufferIndex(), IID_ID3D12Resource, reinterpret_cast<void**>(&back_buffer));
    if (FAILED(hr) || !back_buffer)
    {
        sk_pc_log("present: GetBuffer(GetCurrentBackBufferIndex()) failed");
        return FAILED(hr) ? hr : SK_E_FAIL;
    }
    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = back_buffer;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
    hr = slot.allocator->Reset();
    if (SUCCEEDED(hr))
        hr = slot.list->Reset(slot.allocator, nullptr);
    if (FAILED(hr))
    {
        back_buffer->Release();
        return hr;
    }
    slot.list->ResourceBarrier(1, &barrier);
    slot.list->CopyResource(back_buffer, reinterpret_cast<ID3D12Resource*>(source));
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    slot.list->ResourceBarrier(1, &barrier);
    hr = slot.list->Close();
    back_buffer->Release();
    if (FAILED(hr))
        return hr;
    ID3D12CommandList* lists[1] = { slot.list };
    sk_present_queue->ExecuteCommandLists(1, lists);
    slot.copy_value = ++sk_present_copy_value;
    hr = sk_present_queue->Signal(sk_present_copy_fence, slot.copy_value);
    if (FAILED(hr))
        return hr;
    sk_present_next_slot = (sk_present_next_slot + 1) % sk_present_buffer_count;
    return title->Wait(sk_present_copy_fence, sk_present_copy_value);
}

static sk_hresult sk_present_show(uint32_t sync_interval, uint32_t flags)
{
    if (!sk_present_chain)
        return SK_E_FAIL;
    return sk_present_chain->Present(sync_interval, flags);
}


struct sk_rt_once
{
    volatile LONG flag;
};

static sk_hresult sk_rt_nointerface(sk_rt_once* once, const char* what)
{
    if (InterlockedCompareExchange(&once->flag, 1, 0) == 0)
        sk_pc_log(what);
    return SK_E_NOINTERFACE;
}

static ID3D12Device5* sk_rt_device5(sk_pc_object* device)
{
    ID3D12Device5* device5 = nullptr;
    if (FAILED(reinterpret_cast<ID3D12Device*>(device)->QueryInterface(IID_ID3D12Device5, reinterpret_cast<void**>(&device5))))
        return nullptr;
    return device5;
}

static ID3D12GraphicsCommandList4* sk_rt_list4(sk_pc_object* list)
{
    ID3D12GraphicsCommandList4* list4 = nullptr;
    if (FAILED(reinterpret_cast<ID3D12GraphicsCommandList*>(list)->QueryInterface(IID_ID3D12GraphicsCommandList4, reinterpret_cast<void**>(&list4))))
        return nullptr;
    return list4;
}

static sk_hresult sk_device_rt_prebuild_info(sk_pc_object* device, const void* inputs, uint32_t instance_override, void* out_info)
{
    if (!device || !inputs || !out_info)
        return SK_E_POINTER;
    static sk_rt_once no_dxr;
    ID3D12Device5* device5 = sk_rt_device5(device);
    if (!device5)
        return sk_rt_nointerface(&no_dxr, "raytracing prebuild: the PC device has no ID3D12Device5, so DXR is unavailable");
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS in;
    memcpy(&in, inputs, sizeof(in));
    if (instance_override && in.Type == D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL && in.NumDescs < instance_override)
        in.NumDescs = instance_override;
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info;
    memset(&info, 0, sizeof(info));
    device5->GetRaytracingAccelerationStructurePrebuildInfo(&in, &info);
    memcpy(out_info, &info, sizeof(info));
    device5->Release();
    return SK_S_OK;
}

static sk_hresult sk_list_rt_build(sk_pc_object* list, const void* desc, uint32_t num_postbuild, const void* postbuild)
{
    if (!list || !desc)
        return SK_E_POINTER;
    static sk_rt_once no_list4_build;
    ID3D12GraphicsCommandList4* list4 = sk_rt_list4(list);
    if (!list4)
        return sk_rt_nointerface(&no_list4_build, "raytracing build: the PC command list has no ID3D12GraphicsCommandList4");
    list4->BuildRaytracingAccelerationStructure(static_cast<const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC*>(desc), num_postbuild,
        static_cast<const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC*>(postbuild));
    list4->Release();
    return SK_S_OK;
}

static sk_hresult sk_list_rt_emit_postbuild(sk_pc_object* list, const void* desc, uint32_t num_sources, const void* sources)
{
    if (!list || !desc || !num_sources || !sources)
        return SK_E_POINTER;
    static sk_rt_once no_list4_emit;
    ID3D12GraphicsCommandList4* list4 = sk_rt_list4(list);
    if (!list4)
        return sk_rt_nointerface(&no_list4_emit, "raytracing postbuild info: the PC command list has no ID3D12GraphicsCommandList4");
    list4->EmitRaytracingAccelerationStructurePostbuildInfo(static_cast<const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC*>(desc), num_sources,
        static_cast<const D3D12_GPU_VIRTUAL_ADDRESS*>(sources));
    list4->Release();
    return SK_S_OK;
}

static sk_hresult sk_list_rt_copy(sk_pc_object* list, uint64_t dst, uint64_t src, uint32_t mode)
{
    if (!list)
        return SK_E_POINTER;
    if (mode > D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_DESERIALIZE)
        return SK_E_INVALIDARG;
    static sk_rt_once no_list4_copy;
    ID3D12GraphicsCommandList4* list4 = sk_rt_list4(list);
    if (!list4)
        return sk_rt_nointerface(&no_list4_copy, "raytracing copy: the PC command list has no ID3D12GraphicsCommandList4");
    list4->CopyRaytracingAccelerationStructure(dst, src, static_cast<D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE>(mode));
    list4->Release();
    return SK_S_OK;
}

static sk_pc_api sk_api = {
    sk_create_device,
    sk_device_max_version,
    sk_device_get_node_count,
    sk_device_create_command_queue,
    sk_device_create_command_allocator,
    sk_device_create_command_list,
    sk_device_create_descriptor_heap,
    sk_device_get_descriptor_handle_increment_size,
    sk_device_get_resource_allocation_info,
    sk_device_create_committed_resource,
    sk_device_create_render_target_view,
    sk_device_copy_descriptors_simple,
    sk_device_check_feature_support,
    sk_device_get_device_removed_reason,
    sk_device_get_adapter_luid,
    sk_heap_get_cpu_start,
    sk_heap_get_gpu_start,
    sk_heap_get_desc,
    sk_list_close,
    sk_list_reset,
    sk_list_om_set_render_targets,
    sk_list_clear_render_target_view,
    sk_list_get_type,
    sk_queue_execute_command_lists,
    sk_resource_get_gpu_virtual_address,
    sk_resource_get_desc,
    sk_object_add_ref,
    sk_object_release,
    sk_object_get_private_data,
    sk_object_set_private_data,
    sk_object_set_private_data_interface_null,
    sk_object_set_name,
    sk_serialize_versioned_root_signature,
    sk_blob_get_buffer,
    sk_blob_get_size,
    sk_device_create_root_signature,
    sk_device_create_graphics_pipeline_state,
    sk_device_create_pipeline_state_stream,
    sk_device_create_compute_pipeline_state,
    sk_device_create_constant_buffer_view,
    sk_device_create_shader_resource_view,
    sk_device_create_unordered_access_view,
    sk_device_create_depth_stencil_view,
    sk_device_create_sampler,
    sk_device_copy_descriptors,
    sk_device_create_heap,
    sk_device_create_placed_resource,
    sk_device_create_committed_resource3,

    sk_device_create_placed_resource1,
    sk_resource_state_from_layout,
    sk_device_create_reserved_resource,
    sk_device_create_fence,
    sk_device_create_query_heap,
    sk_device_create_command_signature,
    sk_device_open_existing_heap_from_address,
    sk_device_get_copyable_footprints,
    sk_device_get_copyable_footprints_xs,
    sk_list_clear_state,
    sk_list_draw_instanced,
    sk_list_draw_indexed_instanced,
    sk_list_dispatch,
    sk_list_copy_buffer_region,
    sk_list_copy_texture_region,
    sk_list_copy_resource,
    sk_list_resolve_subresource,
    sk_list_ia_set_primitive_topology,
    sk_list_rs_set_viewports,
    sk_list_rs_set_scissor_rects,
    sk_list_om_set_blend_factor,
    sk_list_om_set_stencil_ref,
    sk_list_set_pipeline_state,
    sk_list_resource_barrier,
    sk_list_global_barrier,
    sk_list_begin_query,
    sk_list_end_query,
    sk_list_resolve_query_data,
    sk_list_set_predication,
    sk_list_set_descriptor_heaps,
    sk_list_set_compute_root_signature,
    sk_list_set_graphics_root_signature,
    sk_list_set_compute_root_descriptor_table,
    sk_list_set_graphics_root_descriptor_table,
    sk_list_set_compute_root_32bit_constant,
    sk_list_set_graphics_root_32bit_constant,
    sk_list_set_compute_root_32bit_constants,
    sk_list_set_graphics_root_32bit_constants,
    sk_list_set_compute_root_cbv,
    sk_list_set_graphics_root_cbv,
    sk_list_set_compute_root_srv,
    sk_list_set_graphics_root_srv,
    sk_list_set_compute_root_uav,
    sk_list_set_graphics_root_uav,
    sk_list_ia_set_index_buffer,
    sk_list_ia_set_vertex_buffers,
    sk_list_so_set_targets,
    sk_list_clear_depth_stencil_view,
    sk_list_clear_uav_uint,
    sk_list_clear_uav_float,
    sk_list_discard_resource,
    sk_list_execute_indirect,
    sk_list_execute_bundle,
    sk_list_set_marker,
    sk_list_begin_event,
    sk_list_end_event,
    sk_list_om_set_depth_bounds,
    sk_list_write_buffer_immediate,
    sk_list_dispatch_mesh,
    sk_d3d12_heap_get_desc,
    sk_resource_map,
    sk_resource_unmap,
    sk_fence_get_completed_value,
    sk_fence_set_event_on_completion,
    sk_fence_signal,
    sk_queue_signal,
    sk_queue_wait,
    sk_command_queue_wait_idle,
    sk_queue_get_timestamp_frequency,
    sk_allocator_reset,
    sk_resource_write_to_subresource,
    sk_resource_read_from_subresource,
    sk_device_get_custom_heap_properties,
    sk_device_get_adapter_name,
    sk_present_create,
    sk_present_ready,
    sk_present_copy_resource,
    sk_present_show,
    sk_list_barrier,
    sk_timestamp_ring_create,
    sk_list_write_timestamp,
    sk_list_draw_topology,
    sk_device_rt_prebuild_info,
    sk_list_rt_build,
    sk_list_rt_emit_postbuild,
    sk_list_rt_copy,
};

sk_pc_api* sk_pc_api_get(void)
{
    return &sk_api;
}
