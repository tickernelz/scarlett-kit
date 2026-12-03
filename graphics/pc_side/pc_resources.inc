static sk_hresult sk_device_create_heap(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Heap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateHeap(reinterpret_cast<const D3D12_HEAP_DESC*>(desc), IID_ID3D12Heap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static sk_hresult sk_device_create_placed_resource(sk_pc_object* d, sk_pc_object* heap, uint64_t offset, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, sk_bool32 on_arena_heap, const void* clear, sk_pc_object** out)
{
    if (!out || !heap || !desc_56_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Resource* resource = nullptr;
    D3D12_RESOURCE_DESC desc = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    if (sk_pc_format_refuse(static_cast<uint32_t>(desc.Format), "CreatePlacedResource"))
        return E_NOTIMPL;
    desc.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(desc.Format)));
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, on_arena_heap != 0, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    desc.Layout = sk_pc_texture_layout(desc.Dimension, desc.Layout);
    D3D12_CLEAR_VALUE translated_clear;
    const D3D12_CLEAR_VALUE* clear_value = sk_pc_clear_value_translate(clear, &translated_clear);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreatePlacedResource(reinterpret_cast<ID3D12Heap*>(heap), offset, &desc, sk_pc_resource_state(xs_initial_state), clear_value, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

enum
{
    SK_XS_BARRIER_LAYOUT_UNDEFINED = 0xffffffffu,
    SK_XS_BARRIER_LAYOUT_COMMON = 0,
    SK_XS_BARRIER_LAYOUT_GENERIC_READ = 1,
    SK_XS_BARRIER_LAYOUT_RENDER_TARGET = 2,
    SK_XS_BARRIER_LAYOUT_UNORDERED_ACCESS = 3,
    SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE = 4,
    SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_READ = 5,
    SK_XS_BARRIER_LAYOUT_SHADER_RESOURCE = 6,
    SK_XS_BARRIER_LAYOUT_COPY_SOURCE = 7,
    SK_XS_BARRIER_LAYOUT_COPY_DEST = 8,
    SK_XS_BARRIER_LAYOUT_RESOLVE_SOURCE = 9,
    SK_XS_BARRIER_LAYOUT_RESOLVE_DEST = 10,
    SK_XS_BARRIER_LAYOUT_SHADING_RATE_SOURCE = 11,
    SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_READ = 12,
    SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_WRITE = 13,
    SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_READ = 14,
    SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_WRITE = 15,
    SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_READ = 16,
    SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_WRITE = 17,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COMMON = 18,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ = 19,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS = 20,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_SHADER_RESOURCE = 21,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_SOURCE = 22,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_DEST = 23,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COMMON = 24,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_GENERIC_READ = 25,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS = 26,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_SHADER_RESOURCE = 27,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_SOURCE = 28,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_DEST = 29,
    SK_XS_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON = 30,
    SK_XS_BARRIER_LAYOUT_PRESENT = 31,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE = 32
};

static D3D12_RESOURCE_STATES sk_pc_resource_state_from_layout(uint32_t layout)
{
    switch (layout)
    {
    case SK_XS_BARRIER_LAYOUT_UNDEFINED:
    case SK_XS_BARRIER_LAYOUT_COMMON:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COMMON:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COMMON:
    case SK_XS_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON:
        return D3D12_RESOURCE_STATE_COMMON;
    case SK_XS_BARRIER_LAYOUT_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE:
        return D3D12_RESOURCE_STATE_GENERIC_READ;
    case SK_XS_BARRIER_LAYOUT_RENDER_TARGET:
        return D3D12_RESOURCE_STATE_RENDER_TARGET;
    case SK_XS_BARRIER_LAYOUT_UNORDERED_ACCESS:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS:
        return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    case SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE:
        return D3D12_RESOURCE_STATE_DEPTH_WRITE;
    case SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_READ:
        return D3D12_RESOURCE_STATE_DEPTH_READ;
    case SK_XS_BARRIER_LAYOUT_SHADER_RESOURCE:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_SHADER_RESOURCE:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_SHADER_RESOURCE:
        return static_cast<D3D12_RESOURCE_STATES>(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    case SK_XS_BARRIER_LAYOUT_COPY_SOURCE:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_SOURCE:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_SOURCE:
        return D3D12_RESOURCE_STATE_COPY_SOURCE;
    case SK_XS_BARRIER_LAYOUT_COPY_DEST:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_DEST:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_DEST:
        return D3D12_RESOURCE_STATE_COPY_DEST;
    case SK_XS_BARRIER_LAYOUT_RESOLVE_SOURCE:
        return D3D12_RESOURCE_STATE_RESOLVE_SOURCE;
    case SK_XS_BARRIER_LAYOUT_RESOLVE_DEST:
        return D3D12_RESOURCE_STATE_RESOLVE_DEST;
    case SK_XS_BARRIER_LAYOUT_SHADING_RATE_SOURCE:
        return D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_READ:
        return D3D12_RESOURCE_STATE_VIDEO_DECODE_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_READ:
        return D3D12_RESOURCE_STATE_VIDEO_PROCESS_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_PROCESS_WRITE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_READ:
        return D3D12_RESOURCE_STATE_VIDEO_ENCODE_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_ENCODE_WRITE;
    case SK_XS_BARRIER_LAYOUT_PRESENT:
        return D3D12_RESOURCE_STATE_PRESENT;
    default:
        break;
    }
    if (InterlockedCompareExchange(&sk_pc_logged_unknown_resource_state, 1, 0) == 0)
    {
        char line[128];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "barrier layout 0x%x has no classic resource state; COMMON used", layout);
        if (n > 0)
            sk_pc_log(line);
    }
    return D3D12_RESOURCE_STATE_COMMON;
}

static void sk_device_get_resource_allocation_info(sk_pc_object* d, uint32_t visible_mask, uint32_t num_descs, const void* descs_56_bytes, uint64_t out_16_bytes[2])
{
    D3D12_RESOURCE_ALLOCATION_INFO info = {};
    if (!num_descs || !descs_56_bytes)
    {
        out_16_bytes[0] = 0;
        out_16_bytes[1] = 0;
        return;
    }
    D3D12_RESOURCE_DESC descs[64];
    D3D12_RESOURCE_DESC* translated = descs;
    if (num_descs > 64)
        translated = static_cast<D3D12_RESOURCE_DESC*>(HeapAlloc(GetProcessHeap(), 0, num_descs * sizeof(D3D12_RESOURCE_DESC)));
    if (translated && num_descs > 64)
        sk_alloc_counter_add(&sk_gfx_alloc, num_descs * sizeof(D3D12_RESOURCE_DESC));
    if (!translated)
    {
        out_16_bytes[0] = 0;
        out_16_bytes[1] = 0;
        return;
    }
    const D3D12_RESOURCE_DESC* src = static_cast<const D3D12_RESOURCE_DESC*>(descs_56_bytes);
    for (uint32_t i = 0; i < num_descs; ++i)
    {
        translated[i] = src[i];
        translated[i].Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(src[i].Format)));
        translated[i].Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(src[i].Flags, false, static_cast<uint32_t>(translated[i].Format)), static_cast<uint32_t>(translated[i].Format));
        translated[i].Layout = sk_pc_texture_layout(src[i].Dimension, src[i].Layout);
    }
    ID3D12Device* grai_device = reinterpret_cast<ID3D12Device*>(d);
    grai_device->GetResourceAllocationInfo(&info, visible_mask, num_descs, translated);
    const uint32_t grai_depth_uav = static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) | static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    for (uint32_t i = 0; i < num_descs; ++i)
    {
        if (translated[i].Dimension == D3D12_RESOURCE_DIMENSION_BUFFER || (src[i].Flags & grai_depth_uav) != grai_depth_uav
                || !sk_pc_format_is_depth(static_cast<uint32_t>(src[i].Format)) || info.SizeInBytes == ~0ull)
            continue;
        const uint64_t primary = info.SizeInBytes;
        const uint64_t twin = sk_pc_depth_uav_twin_bytes(grai_device, &translated[i]);
        info.SizeInBytes = primary + twin;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "GetResourceAllocationInfo: depth format %u with UNORDERED_ACCESS -> PC is asked fmt=%u flags=0x%x layout=%d primary=0x%llx twin_fmt=%u twin=0x%llx total=0x%llx",
            (unsigned)src[i].Format, (unsigned)translated[i].Format, (unsigned)translated[i].Flags, (int)translated[i].Layout,
            (unsigned long long)primary, (unsigned)DXGI_FORMAT_R32_TYPELESS, (unsigned long long)twin, (unsigned long long)info.SizeInBytes);
        if (n > 0)
            sk_pc_log(line);
    }
    if (translated != descs)
        HeapFree(GetProcessHeap(), 0, translated);
    out_16_bytes[0] = info.SizeInBytes;
    out_16_bytes[1] = info.Alignment;
}
static_assert(sizeof(D3D12_RESOURCE_DESC) == 56, "GetResourceAllocationInfo translates the desc array per element");

static uint32_t sk_resource_state_from_layout(uint32_t layout)
{
    return static_cast<uint32_t>(sk_pc_resource_state_from_layout(layout));
}
static sk_hresult sk_device_create_committed_resource3(sk_pc_object* d, const void* heap_properties_20_bytes, uint32_t heap_flags, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout,
    const void* clear_value_20_bytes_or_null, sk_pc_object** out)
{
    static_assert(static_cast<uint32_t>(SK_XS_BARRIER_LAYOUT_PRESENT) != static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_PRESENT), "the GDKX barrier layout numbers are not the PC ones; translate by name");
    if (!out || !heap_properties_20_bytes || !desc1_64_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    const D3D12_RESOURCE_DESC1* desc1 = static_cast<const D3D12_RESOURCE_DESC1*>(desc1_64_bytes);
    if (sk_pc_format_refuse(static_cast<uint32_t>(desc1->Format), "CreateCommittedResource3"))
        return E_NOTIMPL;
    if (desc1->SamplerFeedbackMipRegion.Width != 0 || desc1->SamplerFeedbackMipRegion.Height != 0 || desc1->SamplerFeedbackMipRegion.Depth != 0)
    {
        sk_pc_log("CreateCommittedResource3: sampler feedback mip region is not wired, E_NOTIMPL");
        return E_NOTIMPL;
    }
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = desc1->Dimension;
    desc.Alignment = desc1->Alignment;
    desc.Width = desc1->Width;
    desc.Height = desc1->Height;
    desc.DepthOrArraySize = desc1->DepthOrArraySize;
    desc.MipLevels = desc1->MipLevels;
    desc.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(desc1->Format)));
    desc.SampleDesc = desc1->SampleDesc;
    desc.Layout = sk_pc_texture_layout(desc1->Dimension, desc1->Layout);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    ID3D12Resource* resource = nullptr;
    D3D12_CLEAR_VALUE translated_clear;
    const D3D12_CLEAR_VALUE* clear_value = sk_pc_clear_value_translate(clear_value_20_bytes_or_null, &translated_clear);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommittedResource(reinterpret_cast<const D3D12_HEAP_PROPERTIES*>(heap_properties_20_bytes),
        static_cast<D3D12_HEAP_FLAGS>(heap_flags), &desc, sk_pc_resource_state_from_layout(xs_layout), clear_value,
        IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}
static sk_hresult sk_device_create_placed_resource1(sk_pc_object* d, sk_pc_object* heap, uint64_t offset, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout, const void* clear, sk_pc_object** out)
{
    if (!out || !heap || !desc1_64_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    const D3D12_RESOURCE_DESC1* desc1 = reinterpret_cast<const D3D12_RESOURCE_DESC1*>(desc1_64_bytes);
    if (sk_pc_format_refuse(static_cast<uint32_t>(desc1->Format), "CreatePlacedResource1"))
        return E_NOTIMPL;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = desc1->Dimension;
    desc.Alignment = desc1->Alignment;
    desc.Width = desc1->Width;
    desc.Height = desc1->Height;
    desc.DepthOrArraySize = desc1->DepthOrArraySize;
    desc.MipLevels = desc1->MipLevels;
    desc.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(desc1->Format)));
    desc.SampleDesc = desc1->SampleDesc;
    desc.Layout = sk_pc_texture_layout(desc1->Dimension, desc1->Layout);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, true, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    ID3D12Resource* resource = nullptr;
    D3D12_CLEAR_VALUE translated_clear;
    const D3D12_CLEAR_VALUE* clear_value = sk_pc_clear_value_translate(clear, &translated_clear);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreatePlacedResource(reinterpret_cast<ID3D12Heap*>(heap), offset, &desc, sk_pc_resource_state_from_layout(xs_layout),
        clear_value, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

static sk_hresult sk_device_create_reserved_resource(sk_pc_object* d, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, const void* clear, sk_pc_object** out)
{
    if (!out || !desc_56_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Resource* resource = nullptr;
    D3D12_RESOURCE_DESC desc = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    if (sk_pc_format_refuse(static_cast<uint32_t>(desc.Format), "CreateReservedResource"))
        return E_NOTIMPL;
    desc.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(desc.Format)));
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    D3D12_CLEAR_VALUE translated_clear;
    const D3D12_CLEAR_VALUE* clear_value = sk_pc_clear_value_translate(clear, &translated_clear);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateReservedResource(&desc, sk_pc_resource_state(xs_initial_state), clear_value, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

static sk_hresult sk_device_create_fence(sk_pc_object* d, uint64_t initial, uint32_t flags, sk_pc_object** out)
{
    if (!out)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Fence* fence = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateFence(initial, static_cast<D3D12_FENCE_FLAGS>(flags), IID_ID3D12Fence, reinterpret_cast<void**>(&fence));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(fence);
    return SK_S_OK;
}

static sk_hresult sk_device_create_query_heap(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12QueryHeap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateQueryHeap(reinterpret_cast<const D3D12_QUERY_HEAP_DESC*>(desc), IID_ID3D12QueryHeap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static sk_hresult sk_device_create_command_signature(sk_pc_object* d, const void* desc, sk_pc_object* root_signature, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12CommandSignature* sig = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommandSignature(reinterpret_cast<const D3D12_COMMAND_SIGNATURE_DESC*>(desc), reinterpret_cast<ID3D12RootSignature*>(root_signature), IID_ID3D12CommandSignature, reinterpret_cast<void**>(&sig));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(sig);
    return SK_S_OK;
}

static sk_hresult sk_device_open_existing_heap_from_address(sk_pc_object* d, const void* address, sk_pc_object** out)
{
    if (!out || !address)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Heap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device3*>(d)->OpenExistingHeapFromAddress(address, IID_ID3D12Heap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static void sk_device_get_copyable_footprints(sk_pc_object* d, const void* desc, uint32_t first, uint32_t count, uint64_t base, void* layouts, uint32_t* rows, uint64_t* row_sizes, uint64_t* total)
{
    D3D12_RESOURCE_DESC translated = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc);
    translated.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(translated.Format)));
    translated.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(static_cast<uint32_t>(translated.Flags), false, static_cast<uint32_t>(translated.Format)), static_cast<uint32_t>(translated.Format));
    translated.Layout = sk_pc_texture_layout(translated.Dimension, translated.Layout);
    reinterpret_cast<ID3D12Device*>(d)->GetCopyableFootprints(&translated, first, count, base, reinterpret_cast<D3D12_PLACED_SUBRESOURCE_FOOTPRINT*>(layouts), rows, row_sizes, total);
}

static void sk_device_get_copyable_footprints_xs(sk_pc_object* d, const void* desc_56_bytes, uint32_t xs_flags, uint32_t first, uint32_t count, uint64_t base,
    void* layouts, uint32_t* rows, uint64_t* row_sizes, uint64_t* total)
{
    if (!desc_56_bytes)
        return;
    D3D12_RESOURCE_DESC translated = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    translated.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(translated.Format)));
    translated.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(translated.Format)), static_cast<uint32_t>(translated.Format));
    translated.Layout = sk_pc_texture_layout(translated.Dimension, translated.Layout);
    reinterpret_cast<ID3D12Device*>(d)->GetCopyableFootprints(&translated, first, count, base, reinterpret_cast<D3D12_PLACED_SUBRESOURCE_FOOTPRINT*>(layouts), rows, row_sizes, total);
}
