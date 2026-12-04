static bool sk_xg_guest_allocation(const D3D12_RESOURCE_DESC* desc, uint64_t* size, uint64_t* alignment);
static int sk_gdkx_guest_only_format(uint32_t format) { return format == 118; }

static bool sk_xg_guest_desc(const D3D12_RESOURCE_DESC* desc)
{
    if (!desc || desc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D)
        return false;
    const uint32_t format = static_cast<uint32_t>(desc->Format);
    if (sk_gdkx_guest_only_format(format))
        return true;
    return format == 53 && static_cast<uint32_t>(desc->Flags) == 0x80300006u;
}

#include "../depth_formats.inc"

void D3DAPI sk_child_GetDevice(ID3D12DeviceChild* pDeviceChild, REFIID riid, void** ppDevice)
{
    if (!ppDevice)
        return;
    (*ppDevice) = nullptr;
    IGraphicsUnknown* owner = static_cast<IGraphicsUnknown*>(sk_wrap_of(pDeviceChild)->owner);
    if (!owner)
        return;
    owner->QueryInterface(riid, ppDevice);
}

HRESULT D3DAPI sk_object_GetPrivateData(ID3D12Object* pObject, REFGUID guid, UINT* pDataSize, void* pData)
{
    if (!pDataSize)
        return E_INVALIDARG;
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    return sk_api->object_get_private_data(sk_pc_of(pObject), &g, pDataSize, pData);
}

HRESULT D3DAPI sk_object_SetPrivateData(ID3D12Object* pObject, REFGUID guid, UINT DataSize, const void* pData)
{
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    return sk_api->object_set_private_data(sk_pc_of(pObject), &g, DataSize, pData);
}

HRESULT D3DAPI sk_object_SetPrivateDataInterface(ID3D12Object* pObject, REFGUID guid, const IUnknown* pData)
{
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    if (!pData)
        return sk_api->object_set_private_data_interface_null(sk_pc_of(pObject), &g);
    SK_LOG_ONCE("SetPrivateDataInterface with a non-null interface is not wired");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_object_SetName(ID3D12Object* pObject, LPCWSTR pName)
{
    return sk_api->object_set_name(sk_pc_of(pObject), pName);
}

UINT D3DAPI sk_device_GetNodeCount(ID3D12Device* pDevice)
{
    return sk_api->device_get_node_count(sk_pc_of(pDevice));
}

HRESULT D3DAPI sk_device_CreateCommandQueue(ID3D12Device* pDevice, const D3D12_COMMAND_QUEUE_DESC* pDesc, REFIID riid, void** ppCommandQueue)
{
    if (!ppCommandQueue)
        return E_POINTER;
    (*ppCommandQueue) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_queue(riid))
        return E_NOINTERFACE;
    if (pDesc->NodeMask != 0 && pDesc->NodeMask != 1)
        return E_INVALIDARG;
    sk_pc_object* queue = nullptr;
    HRESULT hr = sk_api->device_create_command_queue(sk_pc_of(pDevice), reinterpret_cast<const sk_pc_command_queue_desc*>(pDesc), &queue);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_COMMAND_QUEUE, sizeof(ID3D12CommandQueue), &sk_queue_table, queue, ppCommandQueue);
    if (SUCCEEDED(hr))
        static_cast<ID3D12CommandQueue*>(*ppCommandQueue)->m_Type = pDesc->Type;
    return hr;
}

HRESULT D3DAPI sk_device_CreateCommandAllocator(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type, REFIID riid, void** ppCommandAllocator)
{
    if (!ppCommandAllocator)
        return E_POINTER;
    (*ppCommandAllocator) = nullptr;
    if (!sk_iid_is_allocator(riid))
        return E_NOINTERFACE;
    sk_pc_object* allocator = nullptr;
    HRESULT hr = sk_api->device_create_command_allocator(sk_pc_of(pDevice), static_cast<sk_pc_command_list_type>(type), &allocator);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_COMMAND_ALLOCATOR, sizeof(ID3D12CommandAllocator), &sk_allocator_table, allocator, ppCommandAllocator);
}

static HRESULT sk_create_command_list(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (!ppCommandList)
        return E_POINTER;
    (*ppCommandList) = nullptr;
    if (!sk_iid_is_list(riid))
        return E_NOINTERFACE;
    if (type != D3D12_COMMAND_LIST_TYPE_DIRECT && type != D3D12_COMMAND_LIST_TYPE_COMPUTE && type != D3D12_COMMAND_LIST_TYPE_COPY && type != D3D12_COMMAND_LIST_TYPE_BUNDLE)
        return E_INVALIDARG;
    if (pInitialState)
    {
        SK_LOG_ONCE("CreateCommandList: initial pipeline state is not wired (no PSO exists on the PC side)");
        return E_NOTIMPL;
    }
    if (!pCommandAllocator || sk_wrap_of(pCommandAllocator)->kind != SK_KIND_COMMAND_ALLOCATOR)
        return E_INVALIDARG;
    sk_pc_object* list = nullptr;
    HRESULT hr = sk_api->device_create_command_list(sk_pc_of(pDevice), 0, static_cast<sk_pc_command_list_type>(type), sk_pc_of(pCommandAllocator), nullptr, &list);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_COMMAND_LIST, sizeof(ID3D12GraphicsCommandList8), &sk_list8_table, list, ppCommandList);
    if (SUCCEEDED(hr))
        static_cast<ID3D12GraphicsCommandList8*>(*ppCommandList)->m_Type = type;
    return hr;
}

HRESULT D3DAPI sk_device_CreateCommandList(ID3D12Device* pDevice, UINT nodeMask, D3D12_COMMAND_LIST_TYPE type, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (nodeMask != 0 && nodeMask != 1)
        return E_INVALIDARG;
    return sk_create_command_list(pDevice, type, pCommandAllocator, pInitialState, riid, ppCommandList);
}

HRESULT D3DAPI sk_device_CreateCommandListX(ID3D12Device* pDevice, const D3D12XBOX_COMMAND_LIST_DESC* pDesc, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (!ppCommandList)
        return E_POINTER;
    (*ppCommandList) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    const UINT known = static_cast<UINT>(D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS) | static_cast<UINT>(D3D12XBOX_COMMAND_LIST_FLAG_ENABLE_IB_CHAINING);
    if ((UINT(pDesc->Flags) & ~known) != 0)
    {
        SK_LOG_ONCE("CreateCommandListX: unknown command list flags, E_NOTIMPL");
        return E_NOTIMPL;
    }
    if (pDesc->ResourceBarrierBatchSize != 0)
    {
        SK_LOG_ONCE("CreateCommandListX: non-zero resource barrier batch size has no PC equivalent, E_NOTIMPL");
        return E_NOTIMPL;
    }
    if (pDesc->NodeMask != 0 && pDesc->NodeMask != 1)
        return E_INVALIDARG;
    return sk_create_command_list(pDevice, pDesc->Type, pCommandAllocator, pInitialState, riid, ppCommandList);
}

static HRESULT sk_register_two_sided_heap(sk_wrap* w, sk_pc_object* heap, uint32_t count, void** ppv_heap);
sk_cpu_descriptor_handle sk_translate_cpu_handle(sk_cpu_descriptor_handle handle);
HRESULT D3DAPI sk_device_CreateDescriptorHeap(ID3D12Device* pDevice, const D3D12_DESCRIPTOR_HEAP_DESC* pDescriptorHeapDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDescriptorHeapDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_heap(riid))
        return E_NOINTERFACE;
    if ((pDescriptorHeapDesc->Flags & ~D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0)
    {
        SK_LOG_ONCE("CreateDescriptorHeap: unknown heap flags, E_NOTIMPL");
        return E_NOTIMPL;
    }
    D3D12_DESCRIPTOR_HEAP_DESC pc_desc = *pDescriptorHeapDesc;
    if (pDescriptorHeapDesc->Type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
        && (pDescriptorHeapDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0)
        pc_desc.NumDescriptors += SK_RING_MIRROR_RESERVE_DESCRIPTORS + SK_PC_LIFT_TABLE_DESCRIPTORS;
    if (pDescriptorHeapDesc->Type == D3D12XBOX_DESCRIPTOR_HEAP_TYPE_SAMPLER_UNBOUNDED)
    {
        pc_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
        if ((pDescriptorHeapDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0 && pc_desc.NumDescriptors > 2048)
        {
            SK_LOG_ONCE("CreateDescriptorHeap: Xbox sampler-unbounded heap clamped to the PC shader-visible sampler limit (2048)");
            pc_desc.NumDescriptors = 2048;
        }
    }
    if (InterlockedCompareExchange(&sk_ring_pc_device_set, 1, 0) == 0)
    {
        sk_ring_pc_device = sk_pc_of(pDevice);
        sk_api->object_add_ref(sk_ring_pc_device);
    }
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_descriptor_heap(sk_pc_of(pDevice), reinterpret_cast<const sk_pc_descriptor_heap_desc*>(&pc_desc), &heap);
    {
        char line[220];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateDescriptorHeap: type=%d num=%u flags=0x%x node=%u xs_type=%d -> hr=0x%08lx", (int)pc_desc.Type, pc_desc.NumDescriptors,
            (unsigned)pc_desc.Flags, pc_desc.NodeMask, (int)pDescriptorHeapDesc->Type, (unsigned long)hr);
        if (n > 0)
            sk_stub_log(line, __builtin_return_address(0));
    }
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_DESCRIPTOR_HEAP, sizeof(ID3D12DescriptorHeap), &sk_heap_table, heap, ppvHeap);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvHeap);
        w->xs_flags = (UINT)pDescriptorHeapDesc->Type;
        const bool shader_visible_cbv = pDescriptorHeapDesc->Type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
            && (pDescriptorHeapDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0;
        if (shader_visible_cbv)
        {
            sk_lift_table_write(pDevice, w, heap, pDescriptorHeapDesc->NumDescriptors + SK_RING_MIRROR_RESERVE_DESCRIPTORS);
            return sk_register_two_sided_heap(w, heap, pDescriptorHeapDesc->NumDescriptors, ppvHeap);
        }
    }
    return hr;
}

D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_device_GetResourceAllocationInfo(ID3D12Device* pDevice, UINT VisibleMask, UINT NumResourceDescs, const D3D12_RESOURCE_DESC* pRDescs)
{
    D3D12_RESOURCE_ALLOCATION_INFO info;
    memset(&info, 0, sizeof(info));
    if (!NumResourceDescs || !pRDescs)
        return info;
    uint64_t out[2] = {};
    bool guest_only = false;
    for (UINT i = 0; i < NumResourceDescs; ++i)
        guest_only = guest_only || sk_xg_guest_desc(&pRDescs[i]);
    if (guest_only)
    {
        uint64_t offset = 0;
        uint64_t max_alignment = 0;
        bool failed = false;
        for (UINT i = 0; i < NumResourceDescs; ++i)
        {
            uint64_t one[2] = {};
            const bool guest = sk_xg_guest_allocation(&pRDescs[i], &one[0], &one[1]);
            if (!guest)
            {
                sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, 1, &pRDescs[i], one);
                if (sk_xg_guest_desc(&pRDescs[i]))
                {
                    char xline[300];
                    int xn = _snprintf_s(xline, sizeof(xline), _TRUNCATE,
                        "GetResourceAllocationInfo: desc[%u/%u] fmt=%u flags=0x%x needs the xg_xs guest layout but xg_xs refused it, falling back to the PC size",
                        i, NumResourceDescs, (unsigned)pRDescs[i].Format, (unsigned)pRDescs[i].Flags);
                    if (xn > 0)
                        sk_xbox_log(xline);
                }
            }
            const uint64_t alignment = one[1] ? one[1] : 1;
            offset = ((offset + alignment - 1) / alignment) * alignment;
            if (one[0] == UINT64_MAX)
                failed = true;
            else
                offset += one[0];
            if (one[1] > max_alignment)
                max_alignment = one[1];
            if (guest)
            {
                char xline[300];
                int xn = _snprintf_s(xline, sizeof(xline), _TRUNCATE,
                    "GetResourceAllocationInfo: desc[%u/%u] fmt=%u flags=0x%x sized by the xg_xs guest layout: size=0x%llx alignment=0x%llx",
                    i, NumResourceDescs, (unsigned)pRDescs[i].Format, (unsigned)pRDescs[i].Flags, (unsigned long long)one[0], (unsigned long long)one[1]);
                if (xn > 0)
                    sk_xbox_log(xline);
            }
        }
        if (failed)
        {
            info.SizeInBytes = UINT64_MAX;
            info.Alignment = 0;
        }
        else
        {
            if (max_alignment)
                offset = ((offset + max_alignment - 1) / max_alignment) * max_alignment;
            info.SizeInBytes = offset;
            info.Alignment = max_alignment;
        }
        char xline[240];
        int xn = _snprintf_s(xline, sizeof(xline), _TRUNCATE, "GetResourceAllocationInfo: batch of %u descs -> size=0x%llx alignment=0x%llx%s",
            NumResourceDescs, (unsigned long long)info.SizeInBytes, (unsigned long long)info.Alignment, failed ? " (a desc failed)" : "");
        if (xn > 0)
            sk_xbox_log(xline);
        return info;
    }
    sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, NumResourceDescs, pRDescs, out);
    info.SizeInBytes = out[0];
    info.Alignment = out[1];
    for (UINT i = 0; i < NumResourceDescs && i < 4; ++i)
    {
        const D3D12_RESOURCE_DESC& d = pRDescs[i];
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "GetResourceAllocationInfo: desc[%u/%u] dim=%d fmt=%u w=%llu h=%u d=%u mips=%u layout=%d flags=0x%x align=0x%llx -> size=0x%llx alignment=0x%llx%s [caller rva 0x%llx]",
            i, NumResourceDescs, (int)d.Dimension, (unsigned)d.Format, (unsigned long long)d.Width, (unsigned)d.Height, (unsigned)d.DepthOrArraySize, (unsigned)d.MipLevels, (int)d.Layout,
            (unsigned)d.Flags, (unsigned long long)d.Alignment, (unsigned long long)out[0], (unsigned long long)out[1], out[0] == 0xffffffffffffffffull ? " (UINT64_MAX = vkd3d refuses this desc)" : "",
            (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (n > 0)
            sk_xbox_log(line);
    }
    if (info.SizeInBytes == UINT64_MAX)
        sk_survey_note(SK_SURVEY_REFUSE, "GetResourceAllocationInfo answered UINT64_MAX for the desc logged above",
            (uint64_t)sk_caller_rva(__builtin_return_address(0)), info.SizeInBytes);
    return info;
}

D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_device_GetResourceAllocationInfo2(ID3D12Device8* pDevice, UINT VisibleMask, UINT NumResourceDescs, const D3D12_RESOURCE_DESC1* pResourceDescs, D3D12_RESOURCE_ALLOCATION_INFO1* pResourceAllocationInfo1)
{
    D3D12_RESOURCE_ALLOCATION_INFO info;
    memset(&info, 0, sizeof(info));
    if (!NumResourceDescs || !pResourceDescs)
        return info;
    D3D12_RESOURCE_DESC fallback[64];
    D3D12_RESOURCE_DESC* translated = fallback;
    if (NumResourceDescs > 64)
        translated = static_cast<D3D12_RESOURCE_DESC*>(HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(NumResourceDescs) * sizeof(D3D12_RESOURCE_DESC)));
    if (translated && NumResourceDescs > 64)
        sk_alloc_counter_add(&sk_gfx_alloc, static_cast<size_t>(NumResourceDescs) * sizeof(D3D12_RESOURCE_DESC));
    if (!translated)
    {
        info.SizeInBytes = UINT64_MAX;
        info.Alignment = 0;
        return info;
    }
    for (UINT i = 0; i < NumResourceDescs; ++i)
    {
        const D3D12_RESOURCE_DESC1& src = pResourceDescs[i];
        D3D12_RESOURCE_DESC& dst = translated[i];
        memset(&dst, 0, sizeof(dst));
        dst.Dimension = src.Dimension;
        dst.Alignment = src.Alignment;
        dst.Width = src.Width;
        dst.Height = src.Height;
        dst.DepthOrArraySize = src.DepthOrArraySize;
        dst.MipLevels = src.MipLevels;
        dst.Format = src.Format;
        dst.SampleDesc = src.SampleDesc;
        dst.Layout = src.Layout;
        dst.Flags = src.Flags;
    }
    uint64_t total[2] = {};
    bool guest_only = false;
    for (UINT i = 0; i < NumResourceDescs; ++i)
        guest_only = guest_only || sk_xg_guest_desc(reinterpret_cast<const D3D12_RESOURCE_DESC*>(&pResourceDescs[i]));
    if (!guest_only)
        sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, NumResourceDescs, translated, total);
    info.SizeInBytes = total[0];
    info.Alignment = total[1];
    uint64_t offset = 0;
    uint64_t max_alignment = 0;
    bool failed = false;
    for (UINT i = 0; i < NumResourceDescs; ++i)
    {
        uint64_t one[2] = {};
        D3D12_RESOURCE_DESC one_desc;
        memset(&one_desc, 0, sizeof(one_desc));
        one_desc.Dimension = pResourceDescs[i].Dimension;
        one_desc.Width = pResourceDescs[i].Width;
        one_desc.Height = pResourceDescs[i].Height;
        one_desc.Alignment = pResourceDescs[i].Alignment;
        one_desc.DepthOrArraySize = pResourceDescs[i].DepthOrArraySize;
        one_desc.MipLevels = pResourceDescs[i].MipLevels;
        one_desc.Format = pResourceDescs[i].Format;
        one_desc.SampleDesc = pResourceDescs[i].SampleDesc;
        one_desc.Layout = pResourceDescs[i].Layout;
        one_desc.Flags = pResourceDescs[i].Flags;
        if (!sk_xg_guest_allocation(&one_desc, &one[0], &one[1]))
        {
            sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, 1, &translated[i], one);
            if (sk_xg_guest_desc(&one_desc))
            {
                char line[300];
                int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                    "GetResourceAllocationInfo2: desc[%u/%u] fmt=%u flags=0x%x needs the xg_xs guest layout but xg_xs refused it, falling back to the PC size",
                    i, NumResourceDescs, (unsigned)one_desc.Format, (unsigned)one_desc.Flags);
                if (n > 0)
                    sk_xbox_log(line);
            }
        }
        const uint64_t alignment = one[1] ? one[1] : 1;
        offset = alignment ? ((offset + alignment - 1) / alignment) * alignment : offset;
        if (pResourceAllocationInfo1)
        {
            pResourceAllocationInfo1[i].Offset = offset;
            pResourceAllocationInfo1[i].Alignment = one[1];
            pResourceAllocationInfo1[i].SizeInBytes = one[0];
        }
        if (i < 4)
        {
            const D3D12_RESOURCE_DESC1& d = pResourceDescs[i];
            char line[420];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "GetResourceAllocationInfo2: desc[%u/%u] dim=%d fmt=%u w=%llu h=%u d=%u mips=%u layout=%d flags=0x%x align=0x%llx sampler=%ux%ux%u -> offset=0x%llx size=0x%llx alignment=0x%llx total=0x%llx total_alignment=0x%llx [caller rva 0x%llx]",
                i, NumResourceDescs, (int)d.Dimension, (unsigned)d.Format, (unsigned long long)d.Width, (unsigned)d.Height, (unsigned)d.DepthOrArraySize, (unsigned)d.MipLevels, (int)d.Layout,
                (unsigned)d.Flags, (unsigned long long)d.Alignment, (unsigned)d.SamplerFeedbackMipRegion.Width, (unsigned)d.SamplerFeedbackMipRegion.Height, (unsigned)d.SamplerFeedbackMipRegion.Depth,
                (unsigned long long)offset, (unsigned long long)one[0], (unsigned long long)one[1], (unsigned long long)info.SizeInBytes, (unsigned long long)info.Alignment,
                (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
            if (n > 0)
                sk_xbox_log(line);
        }
        if (one[1] > max_alignment)
            max_alignment = one[1];
        if (one[0] == UINT64_MAX)
        {
            failed = true;
            info.SizeInBytes = UINT64_MAX;
        }
        offset += one[0] == UINT64_MAX ? 0 : one[0];
    }
    if (failed)
    {
        info.SizeInBytes = UINT64_MAX;
        info.Alignment = 0;
    }
    else if (guest_only)
    {
        if (max_alignment)
            offset = ((offset + max_alignment - 1) / max_alignment) * max_alignment;
        info.SizeInBytes = offset;
        info.Alignment = max_alignment;
    }
    if (translated != fallback)
        HeapFree(GetProcessHeap(), 0, translated);
    return info;
}

UINT D3DAPI sk_device_GetDescriptorHandleIncrementSize(ID3D12Device* pDevice, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapType)
{
    if (DescriptorHeapType == D3D12XBOX_DESCRIPTOR_HEAP_TYPE_SAMPLER_UNBOUNDED)
        return sk_api->device_get_descriptor_handle_increment_size(sk_pc_of(pDevice), (UINT)D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    return sk_api->device_get_descriptor_handle_increment_size(sk_pc_of(pDevice), (UINT)DescriptorHeapType);
}

HRESULT D3DAPI sk_device_CreateCommittedResource(ID3D12Device* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC* pResourceDesc,
    D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riidResource, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!pHeapProperties || !pResourceDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_resource(riidResource))
        return E_NOINTERFACE;
    const D3D12_HEAP_FLAGS xs_only_heap_flags = static_cast<D3D12_HEAP_FLAGS>(D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS | D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS);
    if ((HeapFlags & ~static_cast<D3D12_HEAP_FLAGS>(D3D12_HEAP_FLAG_DENY_BUFFERS | D3D12_HEAP_FLAG_ALLOW_DISPLAY | D3D12_HEAP_FLAG_DENY_RT_DS_TEXTURES | D3D12_HEAP_FLAG_DENY_NON_RT_DS_TEXTURES | xs_only_heap_flags)) != 0)
    {
        SK_LOG_ONCE("CreateCommittedResource: a heap flag has no PC equivalent (shared / cross-adapter / protected / write-watch), E_NOTIMPL");
        return E_NOTIMPL;
    }
    HeapFlags = static_cast<D3D12_HEAP_FLAGS>(HeapFlags & ~xs_only_heap_flags);
    if (pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE1D
        && pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D && pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE3D)
    {
        SK_LOG_ONCE("CreateCommittedResource: resource dimension is not wired (BUFFER, TEXTURE1D, TEXTURE2D, TEXTURE3D)");
        return E_NOTIMPL;
    }
    if (pResourceDesc->SampleDesc.Count > 1)
    {
        SK_LOG_ONCE("CreateCommittedResource: MSAA resource passed through to the PC device, the device decides");
    }
    sk_pc_object* resource = nullptr;
    HRESULT hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), pHeapProperties, pResourceDesc, (UINT)pResourceDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap_of(*ppvResource)->xs_flags = (UINT)pResourceDesc->Flags;
        sk_wrap_of(*ppvResource)->guest_format = (uint32_t)pResourceDesc->Format;
    }
    return hr;
}

void D3DAPI sk_device_CreateRenderTargetView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_RENDER_TARGET_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_RTV, __builtin_return_address(0));
    sk_log_view_slot("CreateRenderTargetView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    sk_api->device_create_render_target_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, reinterpret_cast<const sk_pc_rtv_desc*>(pDesc), sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

static void sk_arena_map_report_unfilled_copy(uint64_t dest, uint32_t count, uint32_t increment, const char* when);

void D3DAPI sk_device_CopyDescriptorsSimple(ID3D12Device* pDevice, UINT NumDescriptors, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptorRangeStart, D3D12_CPU_DESCRIPTOR_HANDLE SrcDescriptorRangeStart, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapsType)
{
    sk_perf_view_call(SK_PERF_VIEW_COPY, __builtin_return_address(0));
    sk_arena_map_report_unfilled_copy(DestDescriptorRangeStart.ptr, NumDescriptors, sk_device_GetDescriptorHandleIncrementSize(pDevice, DescriptorHeapsType), "CopyDescriptorsSimple");
    sk_cpu_descriptor_handle d = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptorRangeStart.ptr });
    sk_cpu_descriptor_handle s = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ SrcDescriptorRangeStart.ptr });
    sk_api->device_copy_descriptors_simple(sk_pc_of(pDevice), NumDescriptors, d, s, (UINT)DescriptorHeapsType);
}

static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS) == 64 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, StandardSwizzle64KBSupported) == 40
    && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, ASTCProfile) == 44 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, CrossNodeSharingTier) == 48
    && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, ResourceHeapTier) == 60, "D3D12_FEATURE_DATA_D3D12_OPTIONS XS layout");
static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS1) == 24 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS2) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3) == 20
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS4) == 12 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS5) == 12 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS6) == 20
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS7) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS8) == 4 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS9) == 24
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS10) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS11) == 4 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS12) == 12
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS13) == 24 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS14) == 12, "D3D12_FEATURE_DATA_OPTIONS1..14 XS sizes");
static_assert(sizeof(D3D12_FEATURE_DATA_ARCHITECTURE) == 16 && sizeof(D3D12_FEATURE_DATA_ARCHITECTURE1) == 20 && sizeof(D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY) == 12
    && sizeof(D3D12_FEATURE_DATA_CROSS_NODE) == 8 && sizeof(D3D12_FEATURE_DATA_DISPLAYABLE) == 8 && sizeof(D3D12_FEATURE_DATA_EXISTING_HEAPS) == 4
    && sizeof(D3D12_FEATURE_DATA_FEATURE_LEVELS) == 24 && sizeof(D3D12_FEATURE_DATA_FORMAT_INFO) == 8 && sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT) == 12
    && sizeof(D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT) == 8 && sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS) == 16
    && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_SUPPORT) == 8 && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPES) == 16
    && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPE_COUNT) == 8 && sizeof(D3D12_FEATURE_DATA_QUERY_META_COMMAND) == 56
    && sizeof(D3D12_FEATURE_DATA_ROOT_SIGNATURE) == 4 && sizeof(D3D12_FEATURE_DATA_SERIALIZATION) == 8 && sizeof(D3D12_FEATURE_DATA_SHADER_CACHE) == 4
    && sizeof(D3D12_FEATURE_DATA_SHADER_MODEL) == 4, "D3D12_FEATURE_DATA non-OPTIONS XS sizes");
static_assert(D3D12_FEATURE_D3D12_OPTIONS == 0 && D3D12_FEATURE_ARCHITECTURE == 1 && D3D12_FEATURE_FEATURE_LEVELS == 2 && D3D12_FEATURE_FORMAT_SUPPORT == 3
    && D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS == 4 && D3D12_FEATURE_FORMAT_INFO == 5 && D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT == 6
    && D3D12_FEATURE_SHADER_MODEL == 7 && D3D12_FEATURE_D3D12_OPTIONS1 == 8 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_SUPPORT == 10
    && D3D12_FEATURE_ROOT_SIGNATURE == 12 && D3D12_FEATURE_ARCHITECTURE1 == 16 && D3D12_FEATURE_D3D12_OPTIONS2 == 18 && D3D12_FEATURE_SHADER_CACHE == 19
    && D3D12_FEATURE_COMMAND_QUEUE_PRIORITY == 20 && D3D12_FEATURE_D3D12_OPTIONS3 == 21 && D3D12_FEATURE_EXISTING_HEAPS == 22
    && D3D12_FEATURE_D3D12_OPTIONS4 == 23 && D3D12_FEATURE_SERIALIZATION == 24 && D3D12_FEATURE_CROSS_NODE == 25 && D3D12_FEATURE_D3D12_OPTIONS5 == 27
    && D3D12_FEATURE_DISPLAYABLE == 28 && D3D12_FEATURE_D3D12_OPTIONS6 == 30 && D3D12_FEATURE_QUERY_META_COMMAND == 31
    && D3D12_FEATURE_D3D12_OPTIONS7 == 32 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPE_COUNT == 33 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPES == 34
    && D3D12_FEATURE_D3D12_OPTIONS8 == 36 && D3D12_FEATURE_D3D12_OPTIONS9 == 37 && D3D12_FEATURE_D3D12_OPTIONS10 == 39 && D3D12_FEATURE_D3D12_OPTIONS11 == 40
    && D3D12_FEATURE_D3D12_OPTIONS12 == 41 && D3D12_FEATURE_D3D12_OPTIONS13 == 42 && D3D12_FEATURE_D3D12_OPTIONS14 == 43, "D3D12_FEATURE XS values");
struct sk_pc_options_60
{
    BOOL DoublePrecisionFloatShaderOps;
    BOOL OutputMergerLogicOp;
    UINT MinPrecisionSupport;
    UINT TiledResourcesTier;
    UINT ResourceBindingTier;
    BOOL PSSpecifiedStencilRefSupported;
    BOOL TypedUAVLoadAdditionalFormats;
    BOOL ROVsSupported;
    UINT ConservativeRasterizationTier;
    UINT MaxGPUVirtualAddressBitsPerResource;
    BOOL StandardSwizzle64KBSupported;
    UINT CrossNodeSharingTier;
    BOOL CrossAdapterRowMajorTextureSupported;
    BOOL VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation;
    UINT ResourceHeapTier;
};
static_assert(sizeof(sk_pc_options_60) == 60 && offsetof(sk_pc_options_60, StandardSwizzle64KBSupported) == 40 && offsetof(sk_pc_options_60, CrossNodeSharingTier) == 44
    && offsetof(sk_pc_options_60, ResourceHeapTier) == 56, "PC D3D12_FEATURE_DATA_D3D12_OPTIONS 60-byte layout");

static UINT sk_feature_data_size(D3D12_FEATURE feature)
{
    switch (feature)
    {
    case D3D12_FEATURE_ARCHITECTURE: return sizeof(D3D12_FEATURE_DATA_ARCHITECTURE);
    case D3D12_FEATURE_ARCHITECTURE1: return sizeof(D3D12_FEATURE_DATA_ARCHITECTURE1);
    case D3D12_FEATURE_COMMAND_QUEUE_PRIORITY: return sizeof(D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY);
    case D3D12_FEATURE_CROSS_NODE: return sizeof(D3D12_FEATURE_DATA_CROSS_NODE);
    case D3D12_FEATURE_D3D12_OPTIONS1: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS1);
    case D3D12_FEATURE_D3D12_OPTIONS2: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS2);
    case D3D12_FEATURE_D3D12_OPTIONS3: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3);
    case D3D12_FEATURE_D3D12_OPTIONS4: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS4);
    case D3D12_FEATURE_D3D12_OPTIONS5: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS5);
    case D3D12_FEATURE_D3D12_OPTIONS6: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS6);
    case D3D12_FEATURE_D3D12_OPTIONS7: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS7);
    case D3D12_FEATURE_D3D12_OPTIONS8: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS8);
    case D3D12_FEATURE_D3D12_OPTIONS9: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS9);
    case D3D12_FEATURE_D3D12_OPTIONS10: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS10);
    case D3D12_FEATURE_D3D12_OPTIONS11: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS11);
    case D3D12_FEATURE_D3D12_OPTIONS12: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS12);
    case D3D12_FEATURE_D3D12_OPTIONS13: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS13);
    case D3D12_FEATURE_D3D12_OPTIONS14: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS14);
    case D3D12_FEATURE_DISPLAYABLE: return sizeof(D3D12_FEATURE_DATA_DISPLAYABLE);
    case D3D12_FEATURE_EXISTING_HEAPS: return sizeof(D3D12_FEATURE_DATA_EXISTING_HEAPS);
    case D3D12_FEATURE_FEATURE_LEVELS: return sizeof(D3D12_FEATURE_DATA_FEATURE_LEVELS);
    case D3D12_FEATURE_FORMAT_INFO: return sizeof(D3D12_FEATURE_DATA_FORMAT_INFO);
    case D3D12_FEATURE_FORMAT_SUPPORT: return sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT);
    case D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT: return sizeof(D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT);
    case D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS: return sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_SUPPORT: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_SUPPORT);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPES: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPES);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPE_COUNT: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPE_COUNT);
    case D3D12_FEATURE_QUERY_META_COMMAND: return sizeof(D3D12_FEATURE_DATA_QUERY_META_COMMAND);
    case D3D12_FEATURE_ROOT_SIGNATURE: return sizeof(D3D12_FEATURE_DATA_ROOT_SIGNATURE);
    case D3D12_FEATURE_SERIALIZATION: return sizeof(D3D12_FEATURE_DATA_SERIALIZATION);
    case D3D12_FEATURE_SHADER_CACHE: return sizeof(D3D12_FEATURE_DATA_SHADER_CACHE);
    case D3D12_FEATURE_SHADER_MODEL: return sizeof(D3D12_FEATURE_DATA_SHADER_MODEL);
    default: return 0;
    }
}

HRESULT D3DAPI sk_device_CheckFeatureSupport(ID3D12Device* pDevice, D3D12_FEATURE Feature, void* pFeatureSupportData, UINT FeatureSupportDataSize)
{
    if (!pFeatureSupportData)
        return E_INVALIDARG;
    if (Feature == D3D12_FEATURE_D3D12_OPTIONS)
    {
        if (FeatureSupportDataSize != sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS))
            return E_INVALIDARG;
        sk_pc_options_60 pc;
        memset(&pc, 0, sizeof(pc));
        HRESULT hr = sk_api->device_check_feature_support(sk_pc_of(pDevice), (UINT)Feature, &pc, sizeof(pc));
        if (FAILED(hr))
        {
            SK_LOG_ONCE("CheckFeatureSupport(D3D12_OPTIONS): PC query failed");
            return hr;
        }
        D3D12_FEATURE_DATA_D3D12_OPTIONS* xs = static_cast<D3D12_FEATURE_DATA_D3D12_OPTIONS*>(pFeatureSupportData);
        xs->DoublePrecisionFloatShaderOps = pc.DoublePrecisionFloatShaderOps;
        xs->OutputMergerLogicOp = pc.OutputMergerLogicOp;
        xs->MinPrecisionSupport = static_cast<D3D12_SHADER_MIN_PRECISION_SUPPORT>(pc.MinPrecisionSupport);
        xs->TiledResourcesTier = static_cast<D3D12_TILED_RESOURCES_TIER>(pc.TiledResourcesTier);
        xs->ResourceBindingTier = static_cast<D3D12_RESOURCE_BINDING_TIER>(pc.ResourceBindingTier);
        xs->PSSpecifiedStencilRefSupported = pc.PSSpecifiedStencilRefSupported;
        xs->TypedUAVLoadAdditionalFormats = pc.TypedUAVLoadAdditionalFormats;
        xs->ROVsSupported = pc.ROVsSupported;
        xs->ConservativeRasterizationTier = static_cast<D3D12_CONSERVATIVE_RASTERIZATION_TIER>(pc.ConservativeRasterizationTier);
        xs->MaxGPUVirtualAddressBitsPerResource = pc.MaxGPUVirtualAddressBitsPerResource;
        xs->StandardSwizzle64KBSupported = pc.StandardSwizzle64KBSupported;
        xs->ASTCProfile = D3D12_ASTC_PROFILE_NOT_SUPPORTED;
        xs->CrossNodeSharingTier = static_cast<D3D12_CROSS_NODE_SHARING_TIER>(pc.CrossNodeSharingTier);
        xs->CrossAdapterRowMajorTextureSupported = pc.CrossAdapterRowMajorTextureSupported;
        xs->VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation = pc.VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation;
        xs->ResourceHeapTier = static_cast<D3D12_RESOURCE_HEAP_TIER>(pc.ResourceHeapTier);
        return S_OK;
    }
    UINT expected = sk_feature_data_size(Feature);
    if (expected == 0 || FeatureSupportDataSize != expected)
    {
        SK_LOG_ONCE("CheckFeatureSupport: feature not in the verified identical layout whitelist, E_NOTIMPL");
        return E_NOTIMPL;
    }
    return sk_api->device_check_feature_support(sk_pc_of(pDevice), (UINT)Feature, pFeatureSupportData, FeatureSupportDataSize);
}

HRESULT D3DAPI sk_device_GetDeviceRemovedReason(ID3D12Device* pDevice)
{
    return sk_api->device_get_device_removed_reason(sk_pc_of(pDevice));
}

D3D12_COMMAND_LIST_TYPE D3DAPI sk_list_GetType(ID3D12CommandList* pCommandList)
{
    return static_cast<ID3D12GraphicsCommandList8*>(pCommandList)->m_Type;
}

HRESULT D3DAPI sk_list_Close(ID3D12GraphicsCommandList* pCommandList)
{
    return sk_api->list_close(sk_pc_of(pCommandList));
}

HRESULT D3DAPI sk_list_Reset(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandAllocator* pAllocator, ID3D12PipelineState* pInitialState)
{
    if (!pAllocator)
        return E_INVALIDARG;
    if (pInitialState)
    {
        SK_LOG_ONCE("Reset: initial pipeline state is not wired (no PSO exists on the PC side)");
        return E_NOTIMPL;
    }
    if (sk_wrap_of(pAllocator)->kind != SK_KIND_COMMAND_ALLOCATOR)
        return E_INVALIDARG;
    sk_labels_reset(pCommandList);
    sk_list_input_state_reset(sk_wrap_of(pCommandList));
    sk_lift_table_forget(pCommandList);
    return sk_api->list_reset(sk_pc_of(pCommandList), sk_pc_of(pAllocator), nullptr);
}

void D3DAPI sk_list_OMSetRenderTargets(ID3D12GraphicsCommandList* pCommandList, UINT NumRenderTargetDescriptors, const D3D12_CPU_DESCRIPTOR_HANDLE* pRenderTargetDescriptors, BOOL RTsSingleHandleToDescriptorRange, const D3D12_CPU_DESCRIPTOR_HANDLE* pDepthStencilDescriptor)
{
    sk_api->list_om_set_render_targets(sk_pc_of(pCommandList), NumRenderTargetDescriptors, reinterpret_cast<const sk_cpu_descriptor_handle*>(pRenderTargetDescriptors),
        RTsSingleHandleToDescriptorRange ? 1 : 0, reinterpret_cast<const sk_cpu_descriptor_handle*>(pDepthStencilDescriptor));
}

void D3DAPI sk_list_ClearRenderTargetView(ID3D12GraphicsCommandList* pCommandList, D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView, const FLOAT ColorRGBA[4], UINT NumRects, const D3D12_RECT* pRects)
{
    sk_cpu_descriptor_handle h{ RenderTargetView.ptr };
    sk_api->list_clear_render_target_view(sk_pc_of(pCommandList), h, ColorRGBA, NumRects, pRects);
}

void D3DAPI sk_queue_ExecuteCommandLists(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists)
{
    if (Count == 0)
        return;
    if (!ppCommandLists)
        return;
    sk_pc_object** raw = static_cast<sk_pc_object**>(_malloca(sizeof(sk_pc_object*) * Count));
    if (!raw)
        return;
    for (UINT i = 0; i < Count; ++i)
    {
        if (!ppCommandLists[i] || sk_wrap_of(ppCommandLists[i])->kind != SK_KIND_COMMAND_LIST)
        {
            sk_xbox_log("ExecuteCommandLists: null or foreign command list, nothing submitted");
            _freea(raw);
            return;
        }
        raw[i] = sk_pc_of(ppCommandLists[i]);
    }
    sk_labels_execute(pQueue, Count, ppCommandLists, raw, __builtin_return_address(0));
    _freea(raw);
    sk_ft_hook(0, 0);
}

D3D12_CPU_DESCRIPTOR_HANDLE D3DAPI sk_heap_GetCPUDescriptorHandleForHeapStart(ID3D12DescriptorHeap* pHeap)
{
    sk_cpu_descriptor_handle h = sk_api->heap_get_cpu_start(sk_pc_of(pHeap));
    D3D12_CPU_DESCRIPTOR_HANDLE r;
    r.ptr = sk_wrap_of(pHeap)->arena_base ? sk_wrap_of(pHeap)->arena_base : h.ptr;
    if (InterlockedCompareExchange(&sk_wrap_of(pHeap)->cpu_start_logged, 1, 0) == 0)
    {
        char line[220];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "GetCPUDescriptorHandleForHeapStart: ptr=0x%llx", (unsigned long long)r.ptr);
        if (n > 0)
            sk_stub_log(line, __builtin_return_address(0));
    }
    return r;
}

D3D12_GPU_DESCRIPTOR_HANDLE D3DAPI sk_heap_GetGPUDescriptorHandleForHeapStart(ID3D12DescriptorHeap* pHeap)
{
    D3D12_GPU_DESCRIPTOR_HANDLE r;
    r.ptr = sk_api->heap_get_gpu_start(sk_pc_of(pHeap)).ptr;
    const sk_wrap* w = sk_wrap_of(pHeap);
    if (w->arena_base)
    {
        static volatile LONG logged;
        if (!logged && InterlockedCompareExchange(&logged, 1, 0) == 0)
        {
            char line[240];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "GetGPUDescriptorHandleForHeapStart: ptr=0x%llx arena_base=0x%llx count=%llu (arena index 0 is the PC heap index 0; the game adds the arena delta to this handle)",
                (unsigned long long)r.ptr, (unsigned long long)w->arena_base, (unsigned long long)w->arena_count);
            if (n > 0)
                sk_stub_log(line, __builtin_return_address(0));
        }
    }
    return r;
}

void D3DAPI sk_heap_GetDesc(ID3D12DescriptorHeap* pHeap, D3D12_DESCRIPTOR_HEAP_DESC* pDesc)
{
    if (!pDesc)
        return;
    sk_api->heap_get_desc(sk_pc_of(pHeap), reinterpret_cast<sk_pc_descriptor_heap_desc*>(pDesc));
    const sk_wrap* w = sk_wrap_of(pHeap);
    pDesc->Type = static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(w->xs_flags);
    if (w->arena_count)
        pDesc->NumDescriptors = static_cast<UINT>(w->arena_count);
}

void D3DAPI sk_resource_GetDesc(ID3D12Resource* pResource, D3D12_RESOURCE_DESC* pDesc)
{
    if (!pDesc)
        return;
    sk_api->resource_get_desc(sk_pc_of(pResource), pDesc);
    const sk_wrap* w = sk_wrap_of(pResource);
    pDesc->Flags = static_cast<D3D12_RESOURCE_FLAGS>(w->xs_flags);
    if (w->guest_format)
        pDesc->Format = static_cast<DXGI_FORMAT>(w->guest_format);
    if (w->guest_placed)
        pDesc->Width = w->guest_bytes;
}

D3D12_GPU_VIRTUAL_ADDRESS D3DAPI sk_resource_GetGPUVirtualAddress(ID3D12Resource* pResource)
{
    const sk_wrap* w = sk_wrap_of(pResource);
    if (w->arena_address)
        return w->arena_address;
    return sk_api->resource_get_gpu_virtual_address(sk_pc_of(pResource));
}


static uint32_t sk_format_element_bytes(uint32_t format)
{
    if (format >= 1 && format <= 4)
        return 16;
    if (format >= 5 && format <= 8)
        return 12;
    if (format >= 9 && format <= 22)
        return 8;
    if (format >= 23 && format <= 47)
        return 4;
    if (format >= 48 && format <= 59)
        return 2;
    if (format >= 60 && format <= 65)
        return 1;
    return 0;
}

typedef struct
{
    DXGI_FORMAT format;
    UINT flags;
    uint64_t first_element;
    UINT num_elements;
    UINT structure_byte_stride;
} sk_buffer_view_fields;

static bool sk_buffer_view_shift(sk_buffer_view_fields* v, uint64_t skew, UINT raw_flag, UINT refused_flags, bool has_counter, const char* where, void* caller)
{
    const UINT stride = v->structure_byte_stride;
    const bool byte_offsets = stride == 0 && v->format == DXGI_FORMAT_UNKNOWN;
    const bool raw = stride == 0 && v->format == DXGI_FORMAT_R32_TYPELESS && (v->flags & raw_flag) != 0;
    const UINT element = stride ? stride : (raw ? 4 : sk_format_element_bytes(static_cast<uint32_t>(v->format)));
    char line[288];
    const uint64_t dwords = static_cast<uint64_t>(v->num_elements) * static_cast<uint64_t>(stride / 4);
    const bool first_element_fits = v->first_element <= 0xFFFFFFFFull;
    const uint64_t first = first_element_fits ? v->first_element * static_cast<uint64_t>(stride / 4) + skew / 4 : 0;
    if (stride && stride % 4 == 0 && skew % 4 == 0 && v->num_elements && first_element_fits && skew % stride && !(v->flags & refused_flags) && !has_counter
        && dwords <= 0xFFFFFFFFull && first <= 0xFFFFFFFFull && first + dwords <= 0xFFFFFFFFull)
    {
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "%s: a structured view at skew=0x%llx stride=%u elements=%u is rewritten as a raw view (first=%llu count=%llu dwords) [caller rva 0x%llx]",
            where, (unsigned long long)skew, stride, v->num_elements, (unsigned long long)first, (unsigned long long)dwords, (unsigned long long)sk_caller_rva(caller));
        if (n > 0)
            sk_xbox_log(line);
        v->format = DXGI_FORMAT_R32_TYPELESS;
        v->flags |= raw_flag;
        v->first_element = first;
        v->num_elements = static_cast<UINT>(dwords);
        v->structure_byte_stride = 0;
        return true;
    }
    const bool offset_fits = byte_offsets || (element != 0 && skew % element == 0);
    const uint64_t add = byte_offsets ? skew : (offset_fits ? static_cast<uint64_t>(skew / element) : 0);
    if (!offset_fits || add > UINT64_MAX - v->first_element)
    {
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "%s: the view starts inside a placed page and its format cannot carry that offset (fmt=%u stride=%u skew=0x%llx) [caller rva 0x%llx], not written",
            where, static_cast<unsigned>(v->format), stride, (unsigned long long)skew, (unsigned long long)sk_caller_rva(caller));
        if (n > 0)
            sk_xbox_log(line);
        return false;
    }
    v->first_element += add;
    return true;
}

static bool sk_iid_is_rootsig(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12RootSignature) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_fence(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Fence) || IsEqualGUID(riid, IID_ID3D12Fence1) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_d3d12heap(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Heap) || IsEqualGUID(riid, IID_ID3D12Heap1) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_queryheap(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12QueryHeap) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_cmdsig(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12CommandSignature) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_pso(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12PipelineState) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

HRESULT D3DAPI sk_rootsig_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("rootsig", pUnknown, sk_iid_is_rootsig, riid, ppObject, __builtin_return_address(0), true);
}

ULONG D3DAPI sk_rootsig_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_rootsig_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_fence_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("fence", pUnknown, sk_iid_is_fence, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_fence_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_fence_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_d3d12heap_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("d3d12heap", pUnknown, sk_iid_is_d3d12heap, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_d3d12heap_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_d3d12heap_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_queryheap_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("queryheap", pUnknown, sk_iid_is_queryheap, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_queryheap_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_queryheap_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_cmdsig_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("cmdsig", pUnknown, sk_iid_is_cmdsig, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_cmdsig_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_cmdsig_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_pso_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("pso", pUnknown, sk_iid_is_pso, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_pso_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_pso_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

#include "pso_probe.inc"

HRESULT D3DAPI sk_device_CreateRootSignature(ID3D12Device* pDevice, UINT nodeMask, const void* pBlobWithRootSignature, SIZE_T BlobLengthInBytes, REFIID riid, void** ppvRootSignature)
{
    if (!ppvRootSignature)
        return E_POINTER;
    (*ppvRootSignature) = nullptr;
    if (!pBlobWithRootSignature)
        return E_INVALIDARG;
    if (!sk_iid_is_rootsig(riid))
        return E_NOINTERFACE;
    if (nodeMask != 0 && nodeMask != 1)
        return E_INVALIDARG;
    sk_pc_object* rs = nullptr;
    uint32_t lift_params = 0;
    HRESULT hr = sk_api->device_create_root_signature(sk_pc_of(pDevice), nodeMask, pBlobWithRootSignature, BlobLengthInBytes, &rs, &lift_params);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_ROOT_SIGNATURE, sizeof(ID3D12RootSignature), &sk_rootsig_table, rs, ppvRootSignature);
    if (SUCCEEDED(hr))
    {
        sk_wrap_of(*ppvRootSignature)->lift_params = lift_params;
        sk_pso_probe_root_signature(*ppvRootSignature, pBlobWithRootSignature, BlobLengthInBytes);
    }
    return hr;
}
