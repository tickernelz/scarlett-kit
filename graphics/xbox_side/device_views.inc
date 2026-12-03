void D3DAPI sk_device_CreateConstantBufferView(ID3D12Device* pDevice, const D3D12_CONSTANT_BUFFER_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_CBV, __builtin_return_address(0));
    if (!pDesc)
    {
        sk_api->device_create_constant_buffer_view(sk_pc_of(pDevice), nullptr, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
        return;
    }
    D3D12_CONSTANT_BUFFER_VIEW_DESC local = *pDesc;
    local.BufferLocation = sk_guest_to_pc(local.BufferLocation);
    sk_api->device_create_constant_buffer_view(sk_pc_of(pDevice), &local, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateShaderResourceView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_SRV, __builtin_return_address(0));
    sk_log_view_slot("CreateShaderResourceView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    D3D12_SHADER_RESOURCE_VIEW_DESC local;
    const D3D12_SHADER_RESOURCE_VIEW_DESC* use = pDesc;
    const uint64_t skew = pResource ? sk_wrap_of(pResource)->arena_skew : 0;
    if (pDesc && skew && pDesc->ViewDimension != D3D12_SRV_DIMENSION_BUFFER)
        SK_LOG_ONCE("CreateShaderResourceView: a texture-dimension view at an offset inside the block keeps the block base, as main did");
    if (pDesc && skew && pDesc->ViewDimension == D3D12_SRV_DIMENSION_BUFFER)
    {
        local = *pDesc;
        sk_buffer_view_fields fields = { local.Format, local.Buffer.Flags, local.Buffer.FirstElement, local.Buffer.NumElements, local.Buffer.StructureByteStride };
        if (!sk_buffer_view_shift(&fields, skew, D3D12_BUFFER_SRV_FLAG_RAW, D3D12XBOX_BUFFER_SRV_FLAG_STRIDED_TYPED, false, "CreateShaderResourceView", __builtin_return_address(0)))
            return;
        local.Format = fields.format;
        local.Buffer.Flags = static_cast<D3D12_BUFFER_SRV_FLAGS>(fields.flags);
        local.Buffer.FirstElement = fields.first_element;
        local.Buffer.NumElements = fields.num_elements;
        local.Buffer.StructureByteStride = fields.structure_byte_stride;
        use = &local;
    }
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, use, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateUnorderedAccessView(ID3D12Device* pDevice, ID3D12Resource* pResource, ID3D12Resource* pCounterResource, const D3D12_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_UAV, __builtin_return_address(0));
    sk_log_view_slot("CreateUnorderedAccessView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    const sk_wrap* resource_wrap = pResource ? sk_wrap_of(pResource) : nullptr;
    if (resource_wrap && (resource_wrap->xs_flags & 0x6u) == 0x6u && sk_guest_format_is_depth(resource_wrap->guest_format))
        SK_LOG_ONCE("CreateUnorderedAccessView on a depth resource: the PC image was created without a storage view (DEPTH_STENCIL and UNORDERED_ACCESS cannot share a PC image)");
    D3D12_UNORDERED_ACCESS_VIEW_DESC local;
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* use = pDesc;
    const uint64_t skew = pResource ? sk_wrap_of(pResource)->arena_skew : 0;
    const uint64_t counter_skew = pCounterResource ? sk_wrap_of(pCounterResource)->arena_skew : 0;
    if (pDesc && (skew || counter_skew) && pDesc->ViewDimension != D3D12_UAV_DIMENSION_BUFFER)
        SK_LOG_ONCE("CreateUnorderedAccessView: a texture-dimension view at an offset inside the block keeps the block base, as main did");
    if (pDesc && (skew || counter_skew) && pDesc->ViewDimension == D3D12_UAV_DIMENSION_BUFFER)
    {
        local = *pDesc;
        if (skew)
        {
            sk_buffer_view_fields fields = { local.Format, local.Buffer.Flags, local.Buffer.FirstElement, local.Buffer.NumElements, local.Buffer.StructureByteStride };
            if (!sk_buffer_view_shift(&fields, skew, D3D12_BUFFER_UAV_FLAG_RAW, D3D12XBOX_BUFFER_UAV_FLAG_STRIDED_TYPED, pCounterResource != nullptr, "CreateUnorderedAccessView", __builtin_return_address(0)))
                return;
            local.Format = fields.format;
            local.Buffer.Flags = static_cast<D3D12_BUFFER_UAV_FLAGS>(fields.flags);
            local.Buffer.FirstElement = fields.first_element;
            local.Buffer.NumElements = fields.num_elements;
            local.Buffer.StructureByteStride = fields.structure_byte_stride;
        }
        if (counter_skew)
            local.Buffer.CounterOffsetInBytes += counter_skew;
        use = &local;
    }
    sk_api->device_create_unordered_access_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, pCounterResource ? sk_pc_of(pCounterResource) : nullptr, use, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateDepthStencilView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_DEPTH_STENCIL_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_DSV, __builtin_return_address(0));
    sk_log_view_slot("CreateDepthStencilView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    sk_api->device_create_depth_stencil_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, pDesc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

static_assert(offsetof(D3D12XBOX_SAMPLER_DESC, FilterMag) == 4 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMin) == 8 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMip) == 12
    && offsetof(D3D12XBOX_SAMPLER_DESC, FilterZ) == 16 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMode) == 20 && offsetof(D3D12XBOX_SAMPLER_DESC, AddressU) == 24
    && offsetof(D3D12XBOX_SAMPLER_DESC, AddressV) == 28 && offsetof(D3D12XBOX_SAMPLER_DESC, AddressW) == 32 && offsetof(D3D12XBOX_SAMPLER_DESC, MinLOD) == 36
    && offsetof(D3D12XBOX_SAMPLER_DESC, MaxLOD) == 40 && offsetof(D3D12XBOX_SAMPLER_DESC, MipLODBias) == 44 && offsetof(D3D12XBOX_SAMPLER_DESC, MaxAnisotropy) == 52
    && offsetof(D3D12XBOX_SAMPLER_DESC, ComparisonFunc) == 64 && offsetof(D3D12XBOX_SAMPLER_DESC, BorderColor) == 68 && sizeof(D3D12XBOX_SAMPLER_DESC) == 108
    && sizeof(D3D12_SAMPLER_DESC) == 52, "sampler desc layouts");
static_assert(D3D12XBOX_TEXTURE_FILTER_MODE_LERP == 0 && D3D12XBOX_TEXTURE_FILTER_MODE_MIN == 1 && D3D12XBOX_TEXTURE_FILTER_MODE_MAX == 2
    && D3D12XBOX_TEXTURE_XY_FILTER_POINT == 0 && D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR == 1 && D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT == 2
    && D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR == 3 && D3D12XBOX_TEXTURE_MIP_FILTER_NONE == 0 && D3D12XBOX_TEXTURE_MIP_FILTER_POINT == 1
    && D3D12XBOX_TEXTURE_MIP_FILTER_LINEAR == 2 && D3D12_FILTER_TYPE_POINT == 0 && D3D12_FILTER_TYPE_LINEAR == 1
    && D3D12_FILTER_REDUCTION_TYPE_STANDARD == 0 && D3D12_FILTER_REDUCTION_TYPE_MINIMUM == 2 && D3D12_FILTER_REDUCTION_TYPE_MAXIMUM == 3
    && D3D12_MIN_FILTER_SHIFT == 4 && D3D12_MAG_FILTER_SHIFT == 2 && D3D12_MIP_FILTER_SHIFT == 0 && D3D12_ANISOTROPIC_FILTERING_BIT == 0x40
    && D3D12_FILTER_REDUCTION_TYPE_SHIFT == 7, "sampler filter encodings");

static D3D12_FILTER sk_pc_sampler_filter(const D3D12XBOX_SAMPLER_DESC* xs)
{
    const bool anisotropic = xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT || xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR
        || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR;
    const D3D12_FILTER_TYPE mag = (xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR || xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR)
        ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    const D3D12_FILTER_TYPE min = (xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR)
        ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    const D3D12_FILTER_TYPE mip = xs->FilterMip == D3D12XBOX_TEXTURE_MIP_FILTER_LINEAR ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    D3D12_FILTER_REDUCTION_TYPE reduction = D3D12_FILTER_REDUCTION_TYPE_STANDARD;
    if (xs->FilterMode == D3D12XBOX_TEXTURE_FILTER_MODE_MIN)
        reduction = D3D12_FILTER_REDUCTION_TYPE_MINIMUM;
    else if (xs->FilterMode == D3D12XBOX_TEXTURE_FILTER_MODE_MAX)
        reduction = D3D12_FILTER_REDUCTION_TYPE_MAXIMUM;
    const UINT bits = anisotropic ? D3D12_ANISOTROPIC_FILTERING_BIT : 0;
    return static_cast<D3D12_FILTER>(bits | ((min & D3D12_FILTER_TYPE_MASK) << D3D12_MIN_FILTER_SHIFT) | ((mag & D3D12_FILTER_TYPE_MASK) << D3D12_MAG_FILTER_SHIFT)
        | ((mip & D3D12_FILTER_TYPE_MASK) << D3D12_MIP_FILTER_SHIFT) | ((reduction & D3D12_FILTER_REDUCTION_TYPE_MASK) << D3D12_FILTER_REDUCTION_TYPE_SHIFT));
}

void D3DAPI sk_device_CreateSamplerX(ID3D12Device* pDevice, const D3D12XBOX_SAMPLER_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    if (!pDesc)
        return;
    D3D12_SAMPLER_DESC pc;
    memset(&pc, 0, sizeof(pc));
    pc.Filter = sk_pc_sampler_filter(pDesc);
    pc.AddressU = pDesc->AddressU;
    pc.AddressV = pDesc->AddressV;
    pc.AddressW = pDesc->AddressW;
    pc.MipLODBias = pDesc->MipLODBias;
    pc.MaxAnisotropy = pDesc->MaxAnisotropy;
    pc.ComparisonFunc = pDesc->ComparisonFunc;
    memcpy(pc.BorderColor, pDesc->BorderColor, sizeof(pc.BorderColor));
    pc.MinLOD = pDesc->MinLOD;
    pc.MaxLOD = pDesc->MaxLOD;
    sk_api->device_create_sampler(sk_pc_of(pDevice), &pc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateSampler(ID3D12Device* pDevice, const D3D12_SAMPLER_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_api->device_create_sampler(sk_pc_of(pDevice), pDesc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CopyDescriptors(ID3D12Device* pDevice, UINT NumDestDescriptorRanges, const D3D12_CPU_DESCRIPTOR_HANDLE* pDestDescriptorRangeStarts, const UINT* pDestDescriptorRangeSizes,
    UINT NumSrcDescriptorRanges, const D3D12_CPU_DESCRIPTOR_HANDLE* pSrcDescriptorRangeStarts, const UINT* pSrcDescriptorRangeSizes, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapsType)
{
    if (!NumDestDescriptorRanges || !NumSrcDescriptorRanges)
        return;
    if (!pDestDescriptorRangeStarts || !pSrcDescriptorRangeStarts)
        return;
    sk_cpu_descriptor_handle dest_ranges[64];
    sk_cpu_descriptor_handle src_ranges[64];
    for (UINT pass = 0; pass < 2; ++pass)
    {
        const UINT count = pass == 0 ? NumDestDescriptorRanges : NumSrcDescriptorRanges;
        const D3D12_CPU_DESCRIPTOR_HANDLE* src = pass == 0 ? pDestDescriptorRangeStarts : pSrcDescriptorRangeStarts;
        sk_cpu_descriptor_handle* dst = pass == 0 ? dest_ranges : src_ranges;
        for (UINT i = 0; i < count && i < 64; ++i)
            dst[i] = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ src[i].ptr });
    }
    const UINT increment = sk_device_GetDescriptorHandleIncrementSize(pDevice, DescriptorHeapsType);
    for (UINT i = 0; i < NumDestDescriptorRanges; ++i)
        sk_arena_map_report_unfilled_copy(pDestDescriptorRangeStarts[i].ptr, pDestDescriptorRangeSizes ? pDestDescriptorRangeSizes[i] : 1, increment, "CopyDescriptors");
    sk_api->device_copy_descriptors(sk_pc_of(pDevice), NumDestDescriptorRanges, dest_ranges, pDestDescriptorRangeSizes,
        NumSrcDescriptorRanges, src_ranges, pSrcDescriptorRangeSizes, (UINT)DescriptorHeapsType);
}

static HRESULT sk_check_resource_desc_for_copy(const D3D12_RESOURCE_DESC* pDesc)
{
    if (!pDesc)
        return E_INVALIDARG;
    if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE1D
        && pDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D && pDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE3D)
    {
        SK_LOG_ONCE("CreateCommitted/Placed/ReservedResource: resource dimension is not wired (BUFFER, TEXTURE1D, TEXTURE2D, TEXTURE3D)");
        return E_NOTIMPL;
    }
    if (pDesc->SampleDesc.Count > 1)
    {
        SK_LOG_ONCE("CreateCommitted/Placed/ReservedResource: MSAA resource passed through to the PC device, the device decides");
    }
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateHeap(ID3D12Device* pDevice, const D3D12_HEAP_DESC* pDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_d3d12heap(riid))
        return E_NOINTERFACE;
    if ((pDesc->Flags & D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS) != 0 || (pDesc->Flags & D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS) != 0)
    {
        SK_LOG_ONCE("CreateHeap: Xbox-only heap flags (ALLOW_INDIRECT_BUFFERS / ALLOW_SHADER_ATOMICS) are not representable on PC");
        return E_NOTIMPL;
    }
    D3D12_HEAP_DESC pc = *pDesc;
    pc.Flags &= ~(D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS | D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS);
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_heap(sk_pc_of(pDevice), &pc, &heap);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_HEAP, sizeof(ID3D12Heap), &sk_d3d12_heap_table, heap, ppvHeap);
}

HRESULT D3DAPI sk_device_CreatePlacedResource(ID3D12Device* pDevice, ID3D12Heap* pHeap, UINT64 HeapOffset, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!pHeap || sk_wrap_of(pHeap)->kind != SK_KIND_HEAP)
        return E_INVALIDARG;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_pc_object* resource = nullptr;
    bool placed_on_heap = true;
    hr = sk_api->device_create_placed_resource(sk_pc_of(pDevice), sk_pc_of(pHeap), HeapOffset, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, 0, pOptimizedClearValue, &resource);
    if (FAILED(hr) && pDesc->SampleDesc.Count > 1)
    {
        char msaa_line[224];
        int msaa_n = _snprintf_s(msaa_line, sizeof(msaa_line), _TRUNCATE, "CreatePlacedResource: the heap refused hr=0x%08lx (samples=%u), the MSAA resource goes to a device heap",
            (unsigned long)hr, (unsigned)pDesc->SampleDesc.Count);
        if (msaa_n > 0)
            sk_xbox_log(msaa_line);
        D3D12_HEAP_PROPERTIES msaa_props;
        memset(&msaa_props, 0, sizeof(msaa_props));
        msaa_props.Type = D3D12_HEAP_TYPE_DEFAULT;
        placed_on_heap = false;
        hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &msaa_props, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    }
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvResource);
        if (placed_on_heap)
        {
            w->heap = pHeap;
            InterlockedIncrement(&sk_wrap_of(pHeap)->refs);
        }
        w->xs_flags = (UINT)pDesc->Flags;
        w->guest_format = (uint32_t)pDesc->Format;
    }
    return hr;
}

HRESULT D3DAPI sk_device_CreateReservedResource(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_pc_object* resource = nullptr;
    hr = sk_api->device_create_reserved_resource(sk_pc_of(pDevice), pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    if (SUCCEEDED(hr))
    {
        sk_wrap_of(*ppvResource)->xs_flags = (UINT)pDesc->Flags;
        sk_wrap_of(*ppvResource)->guest_format = (uint32_t)pDesc->Format;
    }
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
}

HRESULT D3DAPI sk_device_CreateFence(ID3D12Device* pDevice, UINT64 InitialValue, D3D12_FENCE_FLAGS Flags, REFIID riid, void** ppFence)
{
    if (!ppFence)
        return E_POINTER;
    (*ppFence) = nullptr;
    if (!sk_iid_is_fence(riid))
        return E_NOINTERFACE;
    if ((Flags & D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE) != 0)
    {
        SK_LOG_ONCE("CreateFence: D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE is a console debug flag, E_INVALIDARG");
        return E_INVALIDARG;
    }
    sk_pc_object* fence = nullptr;
    HRESULT hr = sk_api->device_create_fence(sk_pc_of(pDevice), InitialValue, (UINT)Flags, &fence);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_FENCE, sizeof(ID3D12Fence1) + sizeof(sk_fence_tail), &sk_fence1_table, fence, ppFence);
    if (FAILED(hr))
        return hr;
    ID3D12Fence* created = static_cast<ID3D12Fence*>(*ppFence);
    sk_wrap_of(created)->xs_flags = static_cast<uint32_t>(Flags);
    (*sk_fence_cell(created)) = InitialValue;
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateQueryHeap(ID3D12Device* pDevice, const D3D12_QUERY_HEAP_DESC* pDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_queryheap(riid))
        return E_NOINTERFACE;
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_query_heap(sk_pc_of(pDevice), pDesc, &heap);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_QUERY_HEAP, sizeof(ID3D12QueryHeap), &sk_queryheap_table, heap, ppvHeap);
}

static bool sk_indirect_args_pc_representable(const D3D12_COMMAND_SIGNATURE_DESC* pDesc)
{
    if (!pDesc->pArgumentDescs && pDesc->NumArgumentDescs)
        return false;
    for (UINT i = 0; i < pDesc->NumArgumentDescs; ++i)
    {
        switch (pDesc->pArgumentDescs[i].Type)
        {
        case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH:
        case D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT:
        case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_SHADER_RESOURCE_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH:
        case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX:
        case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2:
            break;
        default:
            return false;
        }
    }
    return true;
}

static_assert(sizeof(D3D12_COMMAND_SIGNATURE_DESC) == 24 && sizeof(D3D12_INDIRECT_ARGUMENT_DESC) == 16, "the GDKX command signature desc is passed through byte-for-byte; DISPATCHX/DISPATCH_L2 only rename the Type");
static_assert(offsetof(D3D12_INDIRECT_ARGUMENT_DESC, Type) == 0, "the argument Type leads the desc in both ABIs");

static const char* sk_indirect_arg_type_name(UINT type)
{
    switch (type)
    {
    case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW: return "DRAW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED: return "DRAW_INDEXED";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH: return "DISPATCH";
    case D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW: return "VERTEX_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW: return "INDEX_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT: return "CONSTANT";
    case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT_BUFFER_VIEW: return "CONSTANT_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_SHADER_RESOURCE_VIEW: return "SHADER_RESOURCE_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW: return "UNORDERED_ACCESS_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS: return "DISPATCH_RAYS";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH: return "DISPATCH_MESH";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PADDING: return "XBOX_PADDING";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PRIMITIVE_TOPOLOGY: return "XBOX_PRIMITIVE_TOPOLOGY";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DESCRIPTOR_TABLE: return "XBOX_DESCRIPTOR_TABLE";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PIPELINE_STATE: return "XBOX_PIPELINE_STATE";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX: return "XBOX_DISPATCHX";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2: return "XBOX_DISPATCH_L2";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DPBB_BREAK_BATCH: return "XBOX_DPBB_BREAK_BATCH";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH_X: return "XBOX_DISPATCH_MESH_X";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_FLUSH_PIPELINEX: return "XBOX_FLUSH_PIPELINEX";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_COMPUTE_SHADER_LAUNCH_PARAMETERSX: return "XBOX_COMPUTE_SHADER_LAUNCH_PARAMETERSX";
    default: return "UNKNOWN";
    }
}

static void sk_log_command_signature(const D3D12_COMMAND_SIGNATURE_DESC* pDesc, bool representable, void* return_address)
{
    char line[400];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateCommandSignature: byte_stride=%u num_args=%u node=%u representable=%d args=", pDesc->ByteStride, pDesc->NumArgumentDescs,
        pDesc->NodeMask, representable ? 1 : 0);
    int len = n > 0 ? n : 0;
    for (UINT i = 0; i < pDesc->NumArgumentDescs && len < 300; ++i)
    {
        const D3D12_INDIRECT_ARGUMENT_DESC& a = pDesc->pArgumentDescs[i];
        int m = _snprintf_s(line + len, sizeof(line) - len, _TRUNCATE, "%s%s(%u)", i ? "," : "", sk_indirect_arg_type_name(a.Type), (unsigned)a.Type);
        if (m <= 0)
            break;
        len += m;
    }
    _snprintf_s(line + len, sizeof(line) - len, _TRUNCATE, " [caller rva 0x%llx]", (unsigned long long)sk_caller_rva(return_address));
    sk_xbox_log(line);
}

HRESULT D3DAPI sk_device_CreateCommandSignature(ID3D12Device* pDevice, const D3D12_COMMAND_SIGNATURE_DESC* pDesc, ID3D12RootSignature* pRootSignature, REFIID riid, void** ppvCommandSignature)
{
    if (!ppvCommandSignature)
        return E_POINTER;
    (*ppvCommandSignature) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_cmdsig(riid))
        return E_NOINTERFACE;
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return E_INVALIDARG;
    const bool representable = sk_indirect_args_pc_representable(pDesc);
    sk_log_command_signature(pDesc, representable, __builtin_return_address(0));
    if (!representable)
        return E_NOTIMPL;
    D3D12_INDIRECT_ARGUMENT_DESC pc_args[32];
    D3D12_COMMAND_SIGNATURE_DESC pc = *pDesc;
    pc.NodeMask = 0;
    if (pDesc->NumArgumentDescs <= 32)
    {
        for (UINT i = 0; i < pDesc->NumArgumentDescs; ++i)
        {
            pc_args[i] = pDesc->pArgumentDescs[i];
            if (pc_args[i].Type == D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX || pc_args[i].Type == D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2)
            {
                memset(&pc_args[i], 0, sizeof(pc_args[i]));
                pc_args[i].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
            }
        }
        pc.pArgumentDescs = pc_args;
    }
    sk_pc_object* sig = nullptr;
    HRESULT hr = sk_api->device_create_command_signature(sk_pc_of(pDevice), &pc, pRootSignature ? sk_pc_of(pRootSignature) : nullptr, &sig);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_COMMAND_SIGNATURE, sizeof(ID3D12CommandSignature), &sk_cmdsig_table, sig, ppvCommandSignature);
    if (SUCCEEDED(hr))
    {
        uint32_t draws = 0;
        for (UINT i = 0; i < pDesc->NumArgumentDescs; ++i)
            if (pDesc->pArgumentDescs[i].Type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW || pDesc->pArgumentDescs[i].Type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED)
                draws = 1;
        sk_wrap_of(*ppvCommandSignature)->xs_flags = draws;
    }
    return hr;
}

void D3DAPI sk_device_GetCopyableFootprints(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pResourceDesc, UINT FirstSubresource, UINT NumSubresources, UINT64 BaseOffset, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* pLayouts, UINT* pNumRows, UINT64* pRowSizeInBytes, UINT64* pTotalBytes)
{
    if (!pResourceDesc)
        return;
    sk_api->device_get_copyable_footprints(sk_pc_of(pDevice), pResourceDesc, FirstSubresource, NumSubresources, BaseOffset, pLayouts, pNumRows, pRowSizeInBytes, pTotalBytes);
}

LUID D3DAPI sk_device_GetAdapterLuid(ID3D12Device* pDevice)
{
    LUID l;
    memset(&l, 0, sizeof(l));
    sk_api->device_get_adapter_luid(sk_pc_of(pDevice), reinterpret_cast<uint8_t*>(&l));
    return l;
}
