static sk_hresult sk_list_clear_state(sk_pc_object* l, sk_pc_object* pso)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearState(reinterpret_cast<ID3D12PipelineState*>(pso));
    return SK_S_OK;
}

static void sk_list_draw_instanced(sk_pc_object* l, uint32_t vc, uint32_t ic, uint32_t sv, uint32_t si)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DrawInstanced(vc, ic, sv, si);
}

static void sk_list_draw_indexed_instanced(sk_pc_object* l, uint32_t ic, uint32_t inst, uint32_t sidx, int32_t base, uint32_t si)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DrawIndexedInstanced(ic, inst, sidx, base, si);
}

static SRWLOCK sk_topology_lock = SRWLOCK_INIT;
static ID3D12Resource* sk_topology_pattern;
static ID3D12Device* sk_topology_pattern_device;

static ID3D12Resource* sk_topology_pattern_of(ID3D12GraphicsCommandList* list)
{
    ID3D12Device* device = nullptr;
    if (FAILED(list->GetDevice(IID_ID3D12Device, reinterpret_cast<void**>(&device))))
        return nullptr;
    AcquireSRWLockExclusive(&sk_topology_lock);
    if (!sk_topology_pattern)
    {
        const UINT64 bytes = static_cast<UINT64>(sk_topology_pattern_indices()) * sizeof(uint32_t);
        D3D12_HEAP_PROPERTIES hp;
        memset(&hp, 0, sizeof(hp));
        hp.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC rd;
        memset(&rd, 0, sizeof(rd));
        rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        rd.Width = bytes;
        rd.Height = 1;
        rd.DepthOrArraySize = 1;
        rd.MipLevels = 1;
        rd.SampleDesc.Count = 1;
        rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ID3D12Resource* pattern = nullptr;
        void* mapped = nullptr;
        const D3D12_RANGE none = { 0, 0 };
        HRESULT hr = device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&pattern));
        if (SUCCEEDED(hr))
            hr = pattern->Map(0, &none, &mapped);
        if (SUCCEEDED(hr))
        {
            sk_topology_fill_pattern(static_cast<uint32_t*>(mapped));
            const D3D12_RANGE written = { 0, static_cast<SIZE_T>(bytes) };
            pattern->Unmap(0, &written);
            sk_topology_pattern = pattern;
            sk_topology_pattern_device = device;
            sk_pc_log("primitive topology: console quad and line-loop index pattern buffer created");
        }
        else if (pattern)
        {
            pattern->Release();
        }
    }
    ID3D12Resource* out = sk_topology_pattern_device == device ? sk_topology_pattern : nullptr;
    ReleaseSRWLockExclusive(&sk_topology_lock);
    device->Release();
    return out;
}

static sk_hresult sk_list_draw_topology(sk_pc_object* l, uint32_t kind, uint32_t vc, uint32_t ic, uint32_t sv, uint32_t si)
{
    sk_topology_draw draws[SK_TOPOLOGY_MAX_DRAWS];
    const int n = sk_topology_plan_draws(kind, vc, draws, SK_TOPOLOGY_MAX_DRAWS);
    if (n < 0)
        return SK_E_INVALIDARG;
    if (n == 0)
        return SK_S_OK;
    ID3D12GraphicsCommandList* list = reinterpret_cast<ID3D12GraphicsCommandList*>(l);
    ID3D12Resource* pattern = sk_topology_pattern_of(list);
    if (!pattern)
        return SK_E_FAIL;
    D3D12_INDEX_BUFFER_VIEW view;
    view.BufferLocation = pattern->GetGPUVirtualAddress();
    view.SizeInBytes = sk_topology_pattern_indices() * static_cast<UINT>(sizeof(uint32_t));
    view.Format = DXGI_FORMAT_R32_UINT;
    list->IASetIndexBuffer(&view);
    for (int i = 0; i < n; ++i)
        list->DrawIndexedInstanced(draws[i].index_count, ic, draws[i].start_index, static_cast<INT>(sv + draws[i].vertex_offset), si);
    return SK_S_OK;
}

static void sk_list_dispatch(sk_pc_object* l, uint32_t x, uint32_t y, uint32_t z)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->Dispatch(x, y, z);
}

static void sk_list_copy_buffer_region(sk_pc_object* l, sk_pc_object* dst, uint64_t doff, sk_pc_object* src, uint64_t soff, uint64_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyBufferRegion(reinterpret_cast<ID3D12Resource*>(dst), doff, reinterpret_cast<ID3D12Resource*>(src), soff, n);
}

static D3D12_TEXTURE_COPY_LOCATION sk_pc_copy_location(const D3D12_TEXTURE_COPY_LOCATION* in, D3D12_TEXTURE_COPY_LOCATION* storage)
{
    *storage = *in;
    if (storage->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT)
        storage->PlacedFootprint.Footprint.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(storage->PlacedFootprint.Footprint.Format)));
    return *storage;
}

static void sk_list_copy_texture_region(sk_pc_object* l, const void* dst, uint32_t x, uint32_t y, uint32_t z, const void* src, const void* box)
{
    D3D12_TEXTURE_COPY_LOCATION dst_local;
    D3D12_TEXTURE_COPY_LOCATION src_local;
    const D3D12_TEXTURE_COPY_LOCATION* dst_in = reinterpret_cast<const D3D12_TEXTURE_COPY_LOCATION*>(dst);
    const D3D12_TEXTURE_COPY_LOCATION* src_in = reinterpret_cast<const D3D12_TEXTURE_COPY_LOCATION*>(src);
    if (dst_in)
        sk_pc_copy_location(dst_in, &dst_local);
    if (src_in)
        sk_pc_copy_location(src_in, &src_local);
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyTextureRegion(dst_in ? &dst_local : nullptr, x, y, z, src_in ? &src_local : nullptr, reinterpret_cast<const D3D12_BOX*>(box));
}

static void sk_list_copy_resource(sk_pc_object* l, sk_pc_object* dst, sk_pc_object* src)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyResource(reinterpret_cast<ID3D12Resource*>(dst), reinterpret_cast<ID3D12Resource*>(src));
}

static volatile LONG sk_pc_logged_console_only_resolve;

static void sk_list_resolve_subresource(sk_pc_object* l, sk_pc_object* dst, uint32_t dsub, sk_pc_object* src, uint32_t ssub, uint32_t fmt)
{
    if (sk_pc_format_console_only(fmt))
    {
        if (InterlockedCompareExchange(&sk_pc_logged_console_only_resolve, 1, 0) == 0)
        {
            char line[200];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ResolveSubresource: console-only format %u has no PC DXGI value, the resolve is not sent", fmt);
            if (n > 0)
                sk_pc_log(line);
        }
        return;
    }
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResolveSubresource(reinterpret_cast<ID3D12Resource*>(dst), dsub, reinterpret_cast<ID3D12Resource*>(src), ssub,
        static_cast<DXGI_FORMAT>(sk_pc_format(fmt)));
}

static void sk_list_ia_set_primitive_topology(sk_pc_object* l, uint32_t t)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetPrimitiveTopology(static_cast<D3D12_PRIMITIVE_TOPOLOGY>(t));
}

static void sk_list_rs_set_viewports(sk_pc_object* l, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->RSSetViewports(n, reinterpret_cast<const D3D12_VIEWPORT*>(v));
}

static void sk_list_rs_set_scissor_rects(sk_pc_object* l, uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->RSSetScissorRects(n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_om_set_blend_factor(sk_pc_object* l, const float f[4])
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->OMSetBlendFactor(f);
}

static void sk_list_om_set_stencil_ref(sk_pc_object* l, uint32_t r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->OMSetStencilRef(r);
}

static void sk_list_set_pipeline_state(sk_pc_object* l, sk_pc_object* p)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetPipelineState(reinterpret_cast<ID3D12PipelineState*>(p));
}

static void sk_list_resource_barrier(sk_pc_object* l, uint32_t n, const void* b)
{
    D3D12_RESOURCE_BARRIER pc[64];
    uint32_t kept = 0;
    const D3D12_RESOURCE_BARRIER* xs = reinterpret_cast<const D3D12_RESOURCE_BARRIER*>(b);
    for (uint32_t i = 0; i < n; ++i)
    {
        pc[kept] = xs[i];
        if (xs[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION)
        {
            D3D12_RESOURCE_STATES before = sk_pc_resource_state(static_cast<uint32_t>(xs[i].Transition.StateBefore));
            D3D12_RESOURCE_STATES after = sk_pc_resource_state(static_cast<uint32_t>(xs[i].Transition.StateAfter));
            if (before == after)
                continue;
            pc[kept].Transition.StateBefore = before;
            pc[kept].Transition.StateAfter = after;
        }
        ++kept;
        if (kept == 64)
        {
            reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(kept, pc);
            kept = 0;
        }
    }
    if (kept)
        reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(kept, pc);
}

static void sk_list_global_barrier(sk_pc_object* l, sk_bool32 wait_shader, sk_bool32 flush_memory)
{
    D3D12_RESOURCE_BARRIER barriers[2];
    uint32_t count = 0;
    memset(barriers, 0, sizeof(barriers));
    if (wait_shader)
    {
        barriers[count].Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barriers[count].UAV.pResource = nullptr;
        ++count;
    }
    if (flush_memory)
    {
        barriers[count].Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
        barriers[count].Aliasing.pResourceBefore = nullptr;
        barriers[count].Aliasing.pResourceAfter = nullptr;
        ++count;
    }
    if (count)
        reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(count, barriers);
}

static void sk_list_begin_query(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t i)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->BeginQuery(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), i);
}

static void sk_list_end_query(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t i)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->EndQuery(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), i);
}

static void sk_list_resolve_query_data(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t s, uint32_t n, sk_pc_object* dst, uint64_t off)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResolveQueryData(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), s, n, reinterpret_cast<ID3D12Resource*>(dst), off);
}

static void sk_list_set_predication(sk_pc_object* l, sk_pc_object* buf, uint64_t off, uint32_t op)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetPredication(reinterpret_cast<ID3D12Resource*>(buf), off, static_cast<D3D12_PREDICATION_OP>(op));
}

static void sk_list_set_descriptor_heaps(sk_pc_object* l, uint32_t n, sk_pc_object* const* heaps)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetDescriptorHeaps(n, reinterpret_cast<ID3D12DescriptorHeap* const*>(heaps));
}

static void sk_list_set_compute_root_signature(sk_pc_object* l, sk_pc_object* rs)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootSignature(reinterpret_cast<ID3D12RootSignature*>(rs));
}

static void sk_list_set_graphics_root_signature(sk_pc_object* l, sk_pc_object* rs)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootSignature(reinterpret_cast<ID3D12RootSignature*>(rs));
}

static void sk_list_set_compute_root_descriptor_table(sk_pc_object* l, uint32_t i, sk_gpu_descriptor_handle h)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootDescriptorTable(i, sk_pc_gd(h));
}

static void sk_list_set_graphics_root_descriptor_table(sk_pc_object* l, uint32_t i, sk_gpu_descriptor_handle h)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootDescriptorTable(i, sk_pc_gd(h));
}

static void sk_list_set_compute_root_32bit_constant(sk_pc_object* l, uint32_t i, uint32_t v, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRoot32BitConstant(i, v, o);
}

static void sk_list_set_graphics_root_32bit_constant(sk_pc_object* l, uint32_t i, uint32_t v, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRoot32BitConstant(i, v, o);
}

static void sk_list_set_compute_root_32bit_constants(sk_pc_object* l, uint32_t i, uint32_t n, const void* p, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRoot32BitConstants(i, n, p, o);
}

static void sk_list_set_graphics_root_32bit_constants(sk_pc_object* l, uint32_t i, uint32_t n, const void* p, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRoot32BitConstants(i, n, p, o);
}

static void sk_list_set_compute_root_cbv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootConstantBufferView(i, a);
}

static void sk_list_set_graphics_root_cbv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootConstantBufferView(i, a);
}

static void sk_list_set_compute_root_srv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootShaderResourceView(i, a);
}

static void sk_list_set_graphics_root_srv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootShaderResourceView(i, a);
}

static void sk_list_set_compute_root_uav(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootUnorderedAccessView(i, a);
}

static void sk_list_set_graphics_root_uav(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootUnorderedAccessView(i, a);
}

static void sk_list_ia_set_index_buffer(sk_pc_object* l, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetIndexBuffer(reinterpret_cast<const D3D12_INDEX_BUFFER_VIEW*>(v));
}

static void sk_list_ia_set_vertex_buffers(sk_pc_object* l, uint32_t s, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetVertexBuffers(s, n, reinterpret_cast<const D3D12_VERTEX_BUFFER_VIEW*>(v));
}

static void sk_list_so_set_targets(sk_pc_object* l, uint32_t s, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SOSetTargets(s, n, reinterpret_cast<const D3D12_STREAM_OUTPUT_BUFFER_VIEW*>(v));
}

static void sk_list_clear_depth_stencil_view(sk_pc_object* l, sk_cpu_descriptor_handle h, uint32_t f, float depth, uint8_t stencil, uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearDepthStencilView(sk_pc_cd(h), static_cast<D3D12_CLEAR_FLAGS>(f), depth, stencil, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_clear_uav_uint(sk_pc_object* l, sk_gpu_descriptor_handle g, sk_cpu_descriptor_handle c, sk_pc_object* res, const uint32_t v[4], uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearUnorderedAccessViewUint(sk_pc_gd(g), sk_pc_cd(c), reinterpret_cast<ID3D12Resource*>(res), v, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_clear_uav_float(sk_pc_object* l, sk_gpu_descriptor_handle g, sk_cpu_descriptor_handle c, sk_pc_object* res, const float v[4], uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearUnorderedAccessViewFloat(sk_pc_gd(g), sk_pc_cd(c), reinterpret_cast<ID3D12Resource*>(res), v, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_discard_resource(sk_pc_object* l, sk_pc_object* res, const void* region)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DiscardResource(reinterpret_cast<ID3D12Resource*>(res), reinterpret_cast<const D3D12_DISCARD_REGION*>(region));
}

static void sk_list_execute_indirect(sk_pc_object* l, sk_pc_object* sig, uint32_t max, sk_pc_object* args, uint64_t aoff, sk_pc_object* count, uint64_t coff)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ExecuteIndirect(reinterpret_cast<ID3D12CommandSignature*>(sig), max, reinterpret_cast<ID3D12Resource*>(args), aoff, reinterpret_cast<ID3D12Resource*>(count), coff);
}

static void sk_list_execute_bundle(sk_pc_object* l, sk_pc_object* b)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ExecuteBundle(reinterpret_cast<ID3D12GraphicsCommandList*>(b));
}

static void sk_list_set_marker(sk_pc_object* l, uint32_t m, const void* p, uint32_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetMarker(m, p, n);
}

static void sk_list_begin_event(sk_pc_object* l, uint32_t m, const void* p, uint32_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->BeginEvent(m, p, n);
}

static void sk_list_end_event(sk_pc_object* l)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->EndEvent();
}

static void sk_list_om_set_depth_bounds(sk_pc_object* l, float lo, float hi)
{
    reinterpret_cast<ID3D12GraphicsCommandList1*>(l)->OMSetDepthBounds(lo, hi);
}

static void sk_list_write_buffer_immediate(sk_pc_object* l, uint32_t n, const void* p, const void* m)
{
    reinterpret_cast<ID3D12GraphicsCommandList2*>(l)->WriteBufferImmediate(n, reinterpret_cast<const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER*>(p), reinterpret_cast<const D3D12_WRITEBUFFERIMMEDIATE_MODE*>(m));
}

static_assert(D3D12_BARRIER_LAYOUT_PRESENT == SK_PC_BARRIER_LAYOUT_PRESENT && D3D12_BARRIER_LAYOUT_GENERIC_READ == SK_PC_BARRIER_LAYOUT_GENERIC_READ
    && D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == SK_PC_BARRIER_LAYOUT_LAST_SHARED && static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_UNDEFINED) == SK_PC_BARRIER_LAYOUT_UNDEFINED
    && D3D12_BARRIER_SYNC_SPLIT == SK_PC_BARRIER_SYNC_SPLIT && static_cast<uint32_t>(D3D12_BARRIER_ACCESS_NO_ACCESS) == SK_PC_BARRIER_ACCESS_NO_ACCESS, "PC barrier values");
static_assert(sizeof(D3D12_BARRIER_GROUP) == SK_PC_BARRIER_GROUP_BYTES && sizeof(D3D12_GLOBAL_BARRIER) == SK_PC_GLOBAL_BARRIER_BYTES && sizeof(D3D12_BUFFER_BARRIER) == SK_PC_BUFFER_BARRIER_BYTES
    && sizeof(D3D12_TEXTURE_BARRIER) == SK_PC_TEXTURE_BARRIER_BYTES, "PC barrier layout");

static sk_hresult sk_list_barrier(sk_pc_object* l, uint32_t n, const void* groups)
{
    static volatile LONG supported = -1;
    LONG s = supported;
    if (s < 0)
    {
        s = 0;
        ID3D12Device* device = nullptr;
        if (SUCCEEDED(reinterpret_cast<ID3D12GraphicsCommandList*>(l)->GetDevice(IID_ID3D12Device, reinterpret_cast<void**>(&device))))
        {
            D3D12_FEATURE_DATA_D3D12_OPTIONS12 options;
            memset(&options, 0, sizeof(options));
            s = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &options, sizeof(options))) && options.EnhancedBarriersSupported ? 1 : 0;
            device->Release();
        }
        InterlockedExchange(&supported, s);
        sk_pc_log(s ? "enhanced barriers: supported by the PC device" : "enhanced barriers: NOT supported by the PC device, Barrier groups are refused");
    }
    if (!s)
        return E_NOTIMPL;
    reinterpret_cast<ID3D12GraphicsCommandList7*>(l)->Barrier(n, reinterpret_cast<const D3D12_BARRIER_GROUP*>(groups));
    return SK_S_OK;
}

static sk_hresult sk_timestamp_ring_create(sk_pc_object* d, uint32_t count, sk_pc_object** out_heap, sk_pc_object** out_readback, const volatile uint64_t** out_values)
{
    if (!out_heap || !out_readback || !out_values)
        return SK_E_POINTER;
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(d);
    D3D12_QUERY_HEAP_DESC qd = { D3D12_QUERY_HEAP_TYPE_TIMESTAMP, count, 0 };
    ID3D12QueryHeap* heap = nullptr;
    HRESULT hr = device->CreateQueryHeap(&qd, IID_ID3D12QueryHeap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd;
    memset(&rd, 0, sizeof(rd));
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = static_cast<UINT64>(count) * sizeof(uint64_t);
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* readback = nullptr;
    hr = device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&readback));
    void* mapped = nullptr;
    if (SUCCEEDED(hr))
        hr = readback->Map(0, nullptr, &mapped);
    if (FAILED(hr))
    {
        if (readback)
            readback->Release();
        heap->Release();
        return hr;
    }
    memset(mapped, 0, static_cast<size_t>(rd.Width));
    (*out_heap) = sk_obj(heap);
    (*out_readback) = sk_obj(readback);
    (*out_values) = static_cast<const volatile uint64_t*>(mapped);
    return SK_S_OK;
}

static void sk_list_write_timestamp(sk_pc_object* l, sk_pc_object* heap, sk_pc_object* readback, uint32_t index)
{
    ID3D12GraphicsCommandList* list = reinterpret_cast<ID3D12GraphicsCommandList*>(l);
    list->EndQuery(reinterpret_cast<ID3D12QueryHeap*>(heap), D3D12_QUERY_TYPE_TIMESTAMP, index);
    list->ResolveQueryData(reinterpret_cast<ID3D12QueryHeap*>(heap), D3D12_QUERY_TYPE_TIMESTAMP, index, 1, reinterpret_cast<ID3D12Resource*>(readback), static_cast<UINT64>(index) * sizeof(uint64_t));
}

static void sk_list_dispatch_mesh(sk_pc_object* l, uint32_t x, uint32_t y, uint32_t z)
{
    reinterpret_cast<ID3D12GraphicsCommandList6*>(l)->DispatchMesh(x, y, z);
}

static void sk_d3d12_heap_get_desc(sk_pc_object* h, void* out)
{
    if (!out)
        return;
    D3D12_HEAP_DESC d;
    memset(&d, 0, sizeof(d));
    reinterpret_cast<ID3D12Heap*>(h)->GetDesc(&d);
    memcpy(out, &d, sizeof(d));
}

static sk_hresult sk_resource_map(sk_pc_object* r, void** out, const void* range)
{
    if (!out)
        return SK_E_POINTER;
    return reinterpret_cast<ID3D12Resource*>(r)->Map(0, reinterpret_cast<const D3D12_RANGE*>(range), out);
}

static void sk_resource_unmap(sk_pc_object* r, const void* range)
{
    reinterpret_cast<ID3D12Resource*>(r)->Unmap(0, reinterpret_cast<const D3D12_RANGE*>(range));
}

static uint64_t sk_fence_get_completed_value(sk_pc_object* f)
{
    return reinterpret_cast<ID3D12Fence*>(f)->GetCompletedValue();
}

static sk_hresult sk_fence_set_event_on_completion(sk_pc_object* f, uint64_t v, void* e)
{
    return reinterpret_cast<ID3D12Fence*>(f)->SetEventOnCompletion(v, e);
}

static sk_hresult sk_fence_signal(sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12Fence*>(f)->Signal(v);
}

static sk_hresult sk_queue_signal(sk_pc_object* q, sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12CommandQueue*>(q)->Signal(reinterpret_cast<ID3D12Fence*>(f), v);
}

static sk_hresult sk_queue_wait(sk_pc_object* q, sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12CommandQueue*>(q)->Wait(reinterpret_cast<ID3D12Fence*>(f), v);
}

static sk_hresult sk_resource_write_to_subresource(sk_pc_object* r, uint32_t dst_sub, const void* box, const void* src, uint32_t row_pitch, uint32_t depth_pitch)
{
    return reinterpret_cast<ID3D12Resource*>(r)->WriteToSubresource(dst_sub, reinterpret_cast<const D3D12_BOX*>(box), src, row_pitch, depth_pitch);
}

static sk_hresult sk_resource_read_from_subresource(sk_pc_object* r, void* dst, uint32_t row_pitch, uint32_t depth_pitch, uint32_t src_sub, const void* box)
{
    return reinterpret_cast<ID3D12Resource*>(r)->ReadFromSubresource(dst, row_pitch, depth_pitch, src_sub, reinterpret_cast<const D3D12_BOX*>(box));
}

static sk_hresult sk_allocator_reset(sk_pc_object* a)
{
    return reinterpret_cast<ID3D12CommandAllocator*>(a)->Reset();
}

static sk_hresult sk_queue_get_timestamp_frequency(sk_pc_object* q, uint64_t* out)
{
    if (!out)
        return SK_E_POINTER;
    return reinterpret_cast<ID3D12CommandQueue*>(q)->GetTimestampFrequency(out);
}

static sk_hresult sk_command_queue_wait_idle(sk_pc_object* q, sk_pc_object* d)
{
    sk_pc_object* fence = nullptr;
    HRESULT hr = sk_device_create_fence(d, 0, 0, &fence);
    if (FAILED(hr))
        return hr;
    ID3D12Fence* f = reinterpret_cast<ID3D12Fence*>(fence);
    hr = reinterpret_cast<ID3D12CommandQueue*>(q)->Signal(f, 1);
    HANDLE ev = nullptr;
    if (SUCCEEDED(hr))
    {
        ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!ev)
            hr = E_HANDLE;
    }
    if (SUCCEEDED(hr))
        hr = f->SetEventOnCompletion(1, ev);
    if (SUCCEEDED(hr))
    {
        if (WaitForSingleObject(ev, 30000) != WAIT_OBJECT_0)
            hr = E_FAIL;
    }
    if (ev)
        CloseHandle(ev);
    f->Release();
    return hr;
}

static void sk_device_get_custom_heap_properties(sk_pc_object* d, uint32_t node_mask, uint32_t heap_type, void* out_20_bytes)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    reinterpret_cast<ID3D12Device*>(d)->GetCustomHeapProperties(&props, node_mask, static_cast<D3D12_HEAP_TYPE>(heap_type));
    memcpy(out_20_bytes, &props, 20);
}

typedef HRESULT (WINAPI* sk_pfn_create_dxgi_factory2)(UINT flags, REFIID riid, void** out_factory);
