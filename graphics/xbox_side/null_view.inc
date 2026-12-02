static volatile LONG sk_null_srv_written;
static volatile LONG sk_null_srv_refused;
static volatile LONG sk_null_uav_written;
static volatile LONG sk_null_uav_refused;

static_assert(offsetof(D3D12XBOX_SHADER_RESOURCE_VIEW_DESC, Format) == 0
    && offsetof(D3D12XBOX_SHADER_RESOURCE_VIEW_DESC, ViewDimension) == offsetof(D3D12_SHADER_RESOURCE_VIEW_DESC, ViewDimension)
    && offsetof(D3D12XBOX_SHADER_RESOURCE_VIEW_DESC, Shader4ComponentMapping) == offsetof(D3D12_SHADER_RESOURCE_VIEW_DESC, Shader4ComponentMapping)
    && offsetof(D3D12XBOX_SHADER_RESOURCE_VIEW_DESC, Buffer) == offsetof(D3D12_SHADER_RESOURCE_VIEW_DESC, Buffer)
    && offsetof(D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC, Format) == 0
    && offsetof(D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC, ViewDimension) == offsetof(D3D12_UNORDERED_ACCESS_VIEW_DESC, ViewDimension)
    && offsetof(D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC, Buffer) == offsetof(D3D12_UNORDERED_ACCESS_VIEW_DESC, Buffer),
    "the first 40 bytes of the Xbox view descs are the PC desc");

static bool sk_null_srv_desc_usable(uint32_t format, uint32_t dimension, uint32_t stride)
{
    if (dimension == D3D12_SRV_DIMENSION_BUFFER && stride)
        return true;
    return format != DXGI_FORMAT_UNKNOWN && dimension >= D3D12_SRV_DIMENSION_BUFFER && dimension <= D3D12_SRV_DIMENSION_RAYTRACING_ACCELERATION_STRUCTURE;
}

static bool sk_null_uav_desc_usable(uint32_t format, uint32_t dimension, uint32_t stride)
{
    if (dimension == D3D12_UAV_DIMENSION_BUFFER && stride)
        return true;
    if (format == DXGI_FORMAT_UNKNOWN)
        return false;
    switch (dimension)
    {
    case D3D12_UAV_DIMENSION_BUFFER:
    case D3D12_UAV_DIMENSION_TEXTURE1D:
    case D3D12_UAV_DIMENSION_TEXTURE1DARRAY:
    case D3D12_UAV_DIMENSION_TEXTURE2D:
    case D3D12_UAV_DIMENSION_TEXTURE2DARRAY:
    case D3D12_UAV_DIMENSION_TEXTURE3D:
        return true;
    default:
        return false;
    }
}

static void sk_null_view_log(const char* slot, const char* fate, LONG count, uint32_t format, uint32_t dimension)
{
    if (count != 1 && count % 64)
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "null view: %s location 0 fmt=%u dim=%u %s count=%ld", slot, format, dimension, fate, count);
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_null_view_refused(uint64_t dest, const char* slot, LONG count, uint32_t format, uint32_t dimension)
{
    sk_null_view_log(slot, "refused, no usable PC null descriptor", count, format, dimension);
    sk_arena_map_observe_external(0, 1, nullptr);
    sk_arena_map_mark_unfilled(0, dest);
}

static void sk_null_shader_resource_view(ID3D12Device* pDevice, const D3D12XBOX_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE dest)
{
    const uint32_t format = (uint32_t)pDesc->Format;
    const uint32_t dimension = (uint32_t)pDesc->ViewDimension;
    if (!sk_null_srv_desc_usable(format, dimension, (uint32_t)pDesc->Buffer.StructureByteStride))
    {
        sk_null_view_refused(dest.ptr, "CreatePlacedRawShaderResourceViewX", InterlockedIncrement(&sk_null_srv_refused), format, dimension);
        return;
    }
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), nullptr, &pDesc->Format, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ dest.ptr }));
    sk_arena_map_mark_unfilled(0, 0);
    sk_null_view_log("CreatePlacedRawShaderResourceViewX", "wrote a null descriptor", InterlockedIncrement(&sk_null_srv_written), format, dimension);
}

static void sk_null_unordered_access_view(ID3D12Device* pDevice, const D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE dest)
{
    const uint32_t format = (uint32_t)pDesc->Format;
    const uint32_t dimension = (uint32_t)pDesc->ViewDimension;
    if (pDesc->CounterResourceLocation || !sk_null_uav_desc_usable(format, dimension, (uint32_t)pDesc->Buffer.StructureByteStride))
    {
        sk_null_view_refused(dest.ptr, "CreatePlacedRawUnorderedAccessViewX", InterlockedIncrement(&sk_null_uav_refused), format, dimension);
        return;
    }
    sk_api->device_create_unordered_access_view(sk_pc_of(pDevice), nullptr, nullptr, &pDesc->Format, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ dest.ptr }));
    sk_arena_map_mark_unfilled(0, 0);
    sk_null_view_log("CreatePlacedRawUnorderedAccessViewX", "wrote a null descriptor", InterlockedIncrement(&sk_null_uav_written), format, dimension);
}
