static volatile LONG sk_lift_unbound[2];
static volatile LONG sk_lift_bound_seen[2];
static volatile LONG sk_lift_first_bind[2];

static void sk_lift_table_log_once(volatile LONG* flag, const char* what, bool compute, uint32_t param)
{
    if (*flag || InterlockedCompareExchange(flag, 1, 0) != 0)
        return;
    char line[160];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "lift table: first %s %s, root parameter %u", compute ? "compute" : "graphics", what, param);
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_lift_table_write(ID3D12Device* pDevice, sk_wrap* heap_wrap, sk_pc_object* heap, uint32_t first)
{
    const uint64_t increment = sk_api->device_get_descriptor_handle_increment_size(sk_pc_of(pDevice), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const size_t cpu0 = sk_api->heap_get_cpu_start(heap).ptr;
    D3D12_SHADER_RESOURCE_VIEW_DESC srv;
    memset(&srv, 0, sizeof(srv));
    srv.Format = DXGI_FORMAT_R32_TYPELESS;
    srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Buffer.NumElements = 1;
    srv.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), nullptr, &srv,
        sk_cpu_descriptor_handle{ cpu0 + (size_t)((first + SK_PC_LIFT_TABLE_MEM_SRV) * increment) });
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav;
    memset(&uav, 0, sizeof(uav));
    uav.Format = DXGI_FORMAT_R32_TYPELESS;
    uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uav.Buffer.NumElements = 1;
    uav.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    sk_api->device_create_unordered_access_view(sk_pc_of(pDevice), nullptr, nullptr, &uav,
        sk_cpu_descriptor_handle{ cpu0 + (size_t)((first + SK_PC_LIFT_TABLE_OUT_UAV) * increment) });
    heap_wrap->lift_table_gpu = sk_api->heap_get_gpu_start(heap).ptr + first * increment;
    char line[200];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "lift table: null raw SRV t0 and UAV u0 written at heap index %u, gpu=0x%llx",
        first, (unsigned long long)heap_wrap->lift_table_gpu);
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_lift_table_bind(ID3D12GraphicsCommandList* pCommandList, bool compute)
{
    const sk_wrap* w = sk_wrap_of(pCommandList);
    const uint32_t params = compute ? w->lift_compute_params : w->lift_graphics_params;
    if (!params || !w->lift_table_gpu)
        return;
    if (compute)
        sk_api->list_set_compute_root_descriptor_table(sk_pc_of(pCommandList), params - 1, sk_gpu_descriptor_handle{ w->lift_table_gpu });
    else
        sk_api->list_set_graphics_root_descriptor_table(sk_pc_of(pCommandList), params - 1, sk_gpu_descriptor_handle{ w->lift_table_gpu });
    sk_lift_table_log_once(&sk_lift_first_bind[compute], "bind", compute, params - 1);
}

static void sk_lift_table_heaps_set(ID3D12GraphicsCommandList* pCommandList, UINT count, ID3D12DescriptorHeap* const* heaps)
{
    uint64_t gpu = 0;
    for (UINT i = 0; i < count; ++i)
        if (sk_wrap_of(heaps[i])->xs_flags == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV)
            gpu = sk_wrap_of(heaps[i])->lift_table_gpu;
    sk_wrap_of(pCommandList)->lift_table_gpu = gpu;
    sk_lift_table_bind(pCommandList, false);
    sk_lift_table_bind(pCommandList, true);
}

static void sk_lift_table_forget(ID3D12GraphicsCommandList* pCommandList)
{
    sk_wrap* w = sk_wrap_of(pCommandList);
    w->lift_table_gpu = 0;
    w->lift_graphics_params = 0;
    w->lift_compute_params = 0;
}

static void sk_lift_table_check(ID3D12GraphicsCommandList* pCommandList, bool compute)
{
    const sk_wrap* w = sk_wrap_of(pCommandList);
    const uint32_t params = compute ? w->lift_compute_params : w->lift_graphics_params;
    if (!params)
        return;
    if (w->lift_table_gpu)
    {
        sk_lift_table_log_once(&sk_lift_bound_seen[compute], compute ? "dispatch with the table bound" : "draw with the table bound", compute, params - 1);
        return;
    }
    const LONG n = InterlockedIncrement(&sk_lift_unbound[compute]);
    if (n != 1 && n % 4096)
        return;
    char line[200];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE, "lift table: %s on an augmented root signature with no table bound, count=%ld",
        compute ? "dispatch" : "draw", (long)n);
    if (len > 0)
        sk_xbox_log(line);
}
