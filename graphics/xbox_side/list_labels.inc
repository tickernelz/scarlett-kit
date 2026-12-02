void D3DAPI sk_list_ClearState(ID3D12GraphicsCommandList* pCommandList, ID3D12PipelineState* pPipelineState)
{
    SK_PERF_LIST_SLOT(11, 0, pCommandList);
    if (pPipelineState)
    {
        SK_LOG_ONCE("ClearState: a non-null pipeline state is not wired (no PSO exists on the PC side), state not cleared");
        return;
    }
    sk_list_input_state_reset(sk_wrap_of(pCommandList));
    sk_lift_table_forget(pCommandList);
    sk_api->list_clear_state(sk_pc_of(pCommandList), nullptr);
}

static void sk_topology_log_once(volatile LONG64* seen, const char* slot, uint32_t xs_topology, const char* what)
{
    const LONG64 bit = (LONG64)1 << (xs_topology & 63u);
    if (InterlockedOr64(seen, bit) & bit)
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%s: console primitive topology %u (%s) %s", slot, xs_topology, sk_topology_xs_name(xs_topology), what);
    if (n > 0)
        sk_xbox_log(line);
}

static bool sk_topology_draw_refused(ID3D12GraphicsCommandList* list, const char* slot, volatile LONG64* emulated_seen, const char* emulated_reason)
{
    static volatile LONG64 rejected_seen;
    const uint32_t xs_topology = sk_wrap_of(list)->xs_topology;
    const sk_topology_map m = sk_topology_map_xs(xs_topology);
    if (m.kind == SK_TOPOLOGY_REJECTED)
    {
        sk_topology_log_once(&rejected_seen, slot, xs_topology, "has no PC equivalent, draw skipped");
        return true;
    }
    if (emulated_reason && sk_topology_needs_indices(m.kind))
    {
        sk_topology_log_once(emulated_seen, slot, xs_topology, emulated_reason);
        return true;
    }
    return false;
}

void D3DAPI sk_list_DrawInstanced(ID3D12GraphicsCommandList* pCommandList, UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
    SK_PERF_LIST_SLOT(12, 0, pCommandList);
    static volatile LONG64 failed_seen;
    sk_arena_map_report_unfilled_bind("DrawInstanced");
    if (sk_topology_draw_refused(pCommandList, "DrawInstanced", nullptr, nullptr))
        return;
    sk_lift_table_check(pCommandList, false);
    sk_wrap* w = sk_wrap_of(pCommandList);
    const sk_topology_map m = sk_topology_map_xs(w->xs_topology);
    if (!sk_topology_needs_indices(m.kind))
    {
        sk_api->list_draw_instanced(sk_pc_of(pCommandList), VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
        return;
    }
    const sk_hresult hr = sk_api->list_draw_topology(sk_pc_of(pCommandList), m.kind, VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
    sk_api->list_ia_set_index_buffer(sk_pc_of(pCommandList), w->index_buffer_bound ? w->index_buffer_view : nullptr);
    if (hr < 0)
    {
        char what[160];
        _snprintf_s(what, sizeof(what), _TRUNCATE, "emulation failed hr=0x%08lx for %u vertices, draw skipped", (unsigned long)hr, VertexCountPerInstance);
        sk_topology_log_once(&failed_seen, "DrawInstanced", w->xs_topology, what);
    }
}

void D3DAPI sk_list_DrawIndexedInstanced(ID3D12GraphicsCommandList* pCommandList, UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
    SK_PERF_LIST_SLOT(13, 0, pCommandList);
    static volatile LONG64 indexed_seen;
    sk_arena_map_report_unfilled_bind("DrawIndexedInstanced");
    if (sk_topology_draw_refused(pCommandList, "DrawIndexedInstanced", &indexed_seen, "needs the title's own indices expanded, which is not implemented, draw skipped"))
        return;
    sk_lift_table_check(pCommandList, false);
    sk_api->list_draw_indexed_instanced(sk_pc_of(pCommandList), IndexCountPerInstance, InstanceCount, StartIndexLocation, BaseVertexLocation, StartInstanceLocation);
}

void D3DAPI sk_list_Dispatch(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ)
{
    SK_PERF_LIST_SLOT(14, 0, pCommandList);
    sk_arena_map_report_unfilled_bind("Dispatch");
    sk_lift_table_check(pCommandList, true);
    sk_api->list_dispatch(sk_pc_of(pCommandList), ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
}

void D3DAPI sk_list_CopyBufferRegion(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstBuffer, UINT64 DstOffset, ID3D12Resource* pSrcBuffer, UINT64 SrcOffset, UINT64 NumBytes)
{
    SK_PERF_LIST_SLOT(15, 0, pCommandList);
    const uint64_t dst_skew = pDstBuffer ? sk_wrap_of(pDstBuffer)->arena_skew : 0;
    const uint64_t src_skew = pSrcBuffer ? sk_wrap_of(pSrcBuffer)->arena_skew : 0;
    sk_api->list_copy_buffer_region(sk_pc_of(pCommandList), sk_pc_of(pDstBuffer), DstOffset + dst_skew, sk_pc_of(pSrcBuffer), SrcOffset + src_skew, NumBytes);
}

static void sk_list_copy_texture_region_common(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox)
{
    D3D12_TEXTURE_COPY_LOCATION dst;
    D3D12_TEXTURE_COPY_LOCATION src;
    if (!pDst || !pSrc)
        return;
    dst = *pDst;
    src = *pSrc;
    dst.pResource = reinterpret_cast<ID3D12Resource*>(pDst->pResource ? sk_pc_of(pDst->pResource) : nullptr);
    src.pResource = reinterpret_cast<ID3D12Resource*>(pSrc->pResource ? sk_pc_of(pSrc->pResource) : nullptr);
    if (pDst->pResource && pDst->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT)
        dst.PlacedFootprint.Offset += sk_wrap_of(pDst->pResource)->arena_skew;
    if (pSrc->pResource && pSrc->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT)
        src.PlacedFootprint.Offset += sk_wrap_of(pSrc->pResource)->arena_skew;
    sk_api->list_copy_texture_region(sk_pc_of(pCommandList), &dst, DstX, DstY, DstZ, &src, pSrcBox);
}

void D3DAPI sk_list_CopyTextureRegion(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox)
{
    SK_PERF_LIST_SLOT(16, 0, pCommandList);
    sk_list_copy_texture_region_common(pCommandList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
}

void D3DAPI sk_list_CopyTextureRegionX(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox, D3D12XBOX_COPY_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(85, 0, pCommandList);
    const UINT unsupported = D3D12XBOX_COPY_FLAG_FORCE_DECOMPRESS | D3D12XBOX_COPY_FLAG_FORCE_PROPAGATE_COLOR_CLEAR | D3D12XBOX_COPY_FLAG_FORCE_GATHER_COLOR_FMASK
        | D3D12XBOX_COPY_FLAG_FORCE_ELIMINATE_DCC | D3D12XBOX_COPY_FLAG_COPY_DEPTH_SAMPLE_TO_RED | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_RED
        | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_GREEN | D3D12XBOX_COPY_FLAG_COPY_DEPTH_STENCIL_SAMPLES_TO_RED_GREEN | D3D12XBOX_COPY_FLAG_RESUMMARIZE_HTILE | D3D12XBOX_COPY_FLAG_INVALIDATE_HTILE;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("CopyTextureRegionX: Xbox-only copy flags (decompress / sample-to-RGB / htile) have no PC equivalent, nothing copied");
        return;
    }
    sk_list_copy_texture_region_common(pCommandList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
}

static void sk_list_copy_resource_common(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource)
{
    const sk_wrap* dst = pDstResource ? sk_wrap_of(pDstResource) : nullptr;
    const sk_wrap* src = pSrcResource ? sk_wrap_of(pSrcResource) : nullptr;
    if (dst && src && (dst->guest_placed || src->guest_placed))
    {
        uint64_t bytes = dst->guest_bytes ? dst->guest_bytes : src->guest_bytes;
        if (src->guest_bytes && src->guest_bytes < bytes)
            bytes = src->guest_bytes;
        sk_api->list_copy_buffer_region(sk_pc_of(pCommandList), sk_pc_of(pDstResource), dst->arena_skew, sk_pc_of(pSrcResource), src->arena_skew, bytes);
        return;
    }
    sk_api->list_copy_resource(sk_pc_of(pCommandList), sk_pc_of(pDstResource), sk_pc_of(pSrcResource));
}

void D3DAPI sk_list_CopyResource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource)
{
    SK_PERF_LIST_SLOT(17, 0, pCommandList);
    sk_list_copy_resource_common(pCommandList, pDstResource, pSrcResource);
}

void D3DAPI sk_list_CopyResourceX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource, D3D12XBOX_COPY_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(86, 0, pCommandList);
    const UINT unsupported = D3D12XBOX_COPY_FLAG_FORCE_DECOMPRESS | D3D12XBOX_COPY_FLAG_FORCE_PROPAGATE_COLOR_CLEAR | D3D12XBOX_COPY_FLAG_FORCE_GATHER_COLOR_FMASK
        | D3D12XBOX_COPY_FLAG_FORCE_ELIMINATE_DCC | D3D12XBOX_COPY_FLAG_COPY_DEPTH_SAMPLE_TO_RED | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_RED
        | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_GREEN | D3D12XBOX_COPY_FLAG_COPY_DEPTH_STENCIL_SAMPLES_TO_RED_GREEN | D3D12XBOX_COPY_FLAG_RESUMMARIZE_HTILE | D3D12XBOX_COPY_FLAG_INVALIDATE_HTILE;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("CopyResourceX: Xbox-only copy flags have no PC equivalent, nothing copied");
        return;
    }
    sk_list_copy_resource_common(pCommandList, pDstResource, pSrcResource);
}

void D3DAPI sk_list_ResolveSubresource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, UINT DstSubresource, ID3D12Resource* pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format)
{
    SK_PERF_LIST_SLOT(19, 0, pCommandList);
    sk_api->list_resolve_subresource(sk_pc_of(pCommandList), sk_pc_of(pDstResource), DstSubresource, sk_pc_of(pSrcResource), SrcSubresource, (UINT)Format);
}

void D3DAPI sk_list_IASetPrimitiveTopology(ID3D12GraphicsCommandList* pCommandList, D3D12_PRIMITIVE_TOPOLOGY PrimitiveTopology)
{
    SK_PERF_LIST_SLOT(20, 0, pCommandList);
    static volatile LONG64 mapped_seen;
    static volatile LONG64 rejected_seen;
    const uint32_t xs_topology = (uint32_t)PrimitiveTopology;
    sk_wrap_of(pCommandList)->xs_topology = xs_topology;
    const sk_topology_map m = sk_topology_map_xs(xs_topology);
    if (m.kind == SK_TOPOLOGY_REJECTED)
    {
        sk_topology_log_once(&rejected_seen, "IASetPrimitiveTopology", xs_topology, "has no PC equivalent, not forwarded; draws under it are skipped");
        return;
    }
    if (m.kind != SK_TOPOLOGY_NATIVE)
    {
        char what[160];
        _snprintf_s(what, sizeof(what), _TRUNCATE, "mapped to PC topology %u via %s", m.pc_topology,
            m.kind == SK_TOPOLOGY_RECT ? "the pipeline's rect geometry shader" : "a generated index pattern for DrawInstanced");
        sk_topology_log_once(&mapped_seen, "IASetPrimitiveTopology", xs_topology, what);
    }
    sk_api->list_ia_set_primitive_topology(sk_pc_of(pCommandList), m.pc_topology);
}

void D3DAPI sk_list_RSSetViewports(ID3D12GraphicsCommandList* pCommandList, UINT Count, const D3D12_VIEWPORT* pViewports)
{
    SK_PERF_LIST_SLOT(21, 0, pCommandList);
    sk_api->list_rs_set_viewports(sk_pc_of(pCommandList), Count, pViewports);
}

void D3DAPI sk_list_RSSetScissorRects(ID3D12GraphicsCommandList* pCommandList, UINT Count, const D3D12_RECT* pRects)
{
    SK_PERF_LIST_SLOT(22, 0, pCommandList);
    sk_api->list_rs_set_scissor_rects(sk_pc_of(pCommandList), Count, pRects);
}

void D3DAPI sk_list_OMSetBlendFactor(ID3D12GraphicsCommandList* pCommandList, const FLOAT BlendFactor[4])
{
    SK_PERF_LIST_SLOT(23, 0, pCommandList);
    sk_api->list_om_set_blend_factor(sk_pc_of(pCommandList), BlendFactor);
}

void D3DAPI sk_list_OMSetStencilRef(ID3D12GraphicsCommandList* pCommandList, UINT StencilRef)
{
    SK_PERF_LIST_SLOT(24, 0, pCommandList);
    sk_api->list_om_set_stencil_ref(sk_pc_of(pCommandList), StencilRef);
}

void D3DAPI sk_list_SetPipelineState(ID3D12GraphicsCommandList* pCommandList, ID3D12PipelineState* pPipelineState)
{
    SK_PERF_LIST_SLOT(25, 0, pCommandList);
    if (pPipelineState && sk_wrap_of(pPipelineState)->kind != SK_KIND_PIPELINE_STATE)
        return;
    sk_api->list_set_pipeline_state(sk_pc_of(pCommandList), pPipelineState ? sk_pc_of(pPipelineState) : nullptr);
}


static_assert(D3D12_BARRIER_LAYOUT_COMMON == 0 && D3D12_BARRIER_LAYOUT_GENERIC_READ == 1 && D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == SK_PC_BARRIER_LAYOUT_LAST_SHARED
    && D3D12_BARRIER_LAYOUT_PRESENT == 31 && D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE == 32
    && static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_UNDEFINED) == SK_PC_BARRIER_LAYOUT_UNDEFINED, "XS barrier layout values");
static_assert(D3D12_BARRIER_TYPE_GLOBAL == 0 && D3D12_BARRIER_TYPE_TEXTURE == 1 && D3D12_BARRIER_TYPE_BUFFER == 2 && D3D12_BARRIER_SYNC_SPLIT == SK_PC_BARRIER_SYNC_SPLIT
    && static_cast<uint32_t>(D3D12_BARRIER_ACCESS_NO_ACCESS) == SK_PC_BARRIER_ACCESS_NO_ACCESS, "XS barrier type, sync and access values");
static_assert(sizeof(D3D12_BARRIER_GROUP) == SK_PC_BARRIER_GROUP_BYTES && sizeof(D3D12_GLOBAL_BARRIER) == SK_PC_GLOBAL_BARRIER_BYTES && sizeof(D3D12_BUFFER_BARRIER) == SK_PC_BUFFER_BARRIER_BYTES
    && sizeof(D3D12_TEXTURE_BARRIER) == SK_PC_TEXTURE_BARRIER_BYTES && offsetof(D3D12_BUFFER_BARRIER, pResource) == 16 && offsetof(D3D12_TEXTURE_BARRIER, pResource) == 24, "XS barrier layout");
static_assert(D3D12_COMPARISON_FUNC_NEVER == 1 && D3D12_COMPARISON_FUNC_ALWAYS == 8, "XS comparison values");

static bool sk_report_occurrence(volatile LONG* counter)
{
    const LONG n = InterlockedIncrement(counter);
    return n <= 64 || (n & (n - 1)) == 0;
}

static bool sk_pc_barrier_layout(D3D12_BARRIER_LAYOUT xs, D3D12_BARRIER_LAYOUT* pc)
{
    const uint32_t v = static_cast<uint32_t>(xs);
    if (v == SK_PC_BARRIER_LAYOUT_UNDEFINED || v <= SK_PC_BARRIER_LAYOUT_LAST_SHARED)
        (*pc) = xs;
    else if (xs == D3D12_BARRIER_LAYOUT_PRESENT)
        (*pc) = static_cast<D3D12_BARRIER_LAYOUT>(SK_PC_BARRIER_LAYOUT_PRESENT);
    else if (xs == D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE)
        (*pc) = static_cast<D3D12_BARRIER_LAYOUT>(SK_PC_BARRIER_LAYOUT_GENERIC_READ);
    else
        return false;
    return true;
}

static void sk_barrier_reject(const char* what, uint64_t a, uint64_t b, void* return_address)
{
    static volatile LONG count;
    if (!sk_report_occurrence(&count))
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "Barrier: %s (0x%llx, 0x%llx), barrier not issued, rejection %ld", what, (unsigned long long)a, (unsigned long long)b, count);
    if (n > 0)
        sk_stub_log(line, return_address);
}

void D3DAPI sk_list_Barrier(ID3D12GraphicsCommandList7* pCommandList, UINT32 NumBarrierGroups, const D3D12_BARRIER_GROUP* pBarrierGroups)
{
    SK_PERF_LIST_SLOT(146, 0, pCommandList);
    void* const ra = __builtin_return_address(0);
    if (!NumBarrierGroups)
        return;
    if (!pBarrierGroups)
    {
        sk_barrier_reject("null group array", NumBarrierGroups, 0, ra);
        return;
    }
    size_t bytes = NumBarrierGroups * sizeof(D3D12_BARRIER_GROUP);
    for (UINT32 g = 0; g < NumBarrierGroups; ++g)
        bytes += pBarrierGroups[g].NumBarriers * sizeof(D3D12_TEXTURE_BARRIER);
    alignas(16) uint8_t local[2048];
    uint8_t* storage = bytes <= sizeof(local) ? local : static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, bytes));
    if (!storage)
    {
        sk_barrier_reject("out of memory", NumBarrierGroups, bytes, ra);
        return;
    }
    D3D12_BARRIER_GROUP* groups = reinterpret_cast<D3D12_BARRIER_GROUP*>(storage);
    uint8_t* items = storage + NumBarrierGroups * sizeof(D3D12_BARRIER_GROUP);
    UINT32 kept = 0;
    for (UINT32 g = 0; g < NumBarrierGroups; ++g)
    {
        const D3D12_BARRIER_GROUP& in = pBarrierGroups[g];
        if (!in.NumBarriers)
            continue;
        if (!in.pGlobalBarriers)
        {
            sk_barrier_reject("null barrier array", g, static_cast<uint32_t>(in.Type), ra);
            continue;
        }
        D3D12_BARRIER_GROUP& out = groups[kept];
        out.Type = in.Type;
        out.NumBarriers = 0;
        if (in.Type == D3D12_BARRIER_TYPE_GLOBAL)
        {
            D3D12_GLOBAL_BARRIER* dst = reinterpret_cast<D3D12_GLOBAL_BARRIER*>(items);
            memcpy(dst, in.pGlobalBarriers, in.NumBarriers * sizeof(*dst));
            out.NumBarriers = in.NumBarriers;
            out.pGlobalBarriers = dst;
            items += in.NumBarriers * sizeof(*dst);
        }
        else if (in.Type == D3D12_BARRIER_TYPE_BUFFER)
        {
            D3D12_BUFFER_BARRIER* dst = reinterpret_cast<D3D12_BUFFER_BARRIER*>(items);
            for (UINT32 i = 0; i < in.NumBarriers; ++i)
            {
                const D3D12_BUFFER_BARRIER& b = in.pBufferBarriers[i];
                if (!b.pResource)
                {
                    sk_barrier_reject("buffer barrier without a resource", g, i, ra);
                    continue;
                }
                dst[out.NumBarriers] = b;
                dst[out.NumBarriers].pResource = reinterpret_cast<ID3D12Resource*>(sk_pc_of(b.pResource));
                ++out.NumBarriers;
            }
            out.pBufferBarriers = dst;
            items += out.NumBarriers * sizeof(*dst);
        }
        else if (in.Type == D3D12_BARRIER_TYPE_TEXTURE)
        {
            D3D12_TEXTURE_BARRIER* dst = reinterpret_cast<D3D12_TEXTURE_BARRIER*>(items);
            for (UINT32 i = 0; i < in.NumBarriers; ++i)
            {
                const D3D12_TEXTURE_BARRIER& t = in.pTextureBarriers[i];
                D3D12_BARRIER_LAYOUT before, after;
                if (!t.pResource)
                {
                    sk_barrier_reject("texture barrier without a resource", g, i, ra);
                    continue;
                }
                if (!sk_pc_barrier_layout(t.LayoutBefore, &before) || !sk_pc_barrier_layout(t.LayoutAfter, &after))
                {
                    sk_barrier_reject("unknown texture layout before/after", static_cast<uint32_t>(t.LayoutBefore), static_cast<uint32_t>(t.LayoutAfter), ra);
                    continue;
                }
                dst[out.NumBarriers] = t;
                dst[out.NumBarriers].pResource = reinterpret_cast<ID3D12Resource*>(sk_pc_of(t.pResource));
                dst[out.NumBarriers].LayoutBefore = before;
                dst[out.NumBarriers].LayoutAfter = after;
                ++out.NumBarriers;
            }
            out.pTextureBarriers = dst;
            items += out.NumBarriers * sizeof(*dst);
        }
        else
            sk_barrier_reject("unknown barrier group type", static_cast<uint32_t>(in.Type), g, ra);
        if (out.NumBarriers)
            ++kept;
    }
    if (kept)
    {
        const sk_hresult hr = sk_api->list_barrier(sk_pc_of(pCommandList), kept, groups);
        if (FAILED(hr))
            sk_barrier_reject("the PC list refused the enhanced barrier groups", static_cast<uint32_t>(hr), kept, ra);
    }
    if (storage != local)
        HeapFree(GetProcessHeap(), 0, storage);
}

enum sk_label_kind : uint32_t
{
    SK_LABEL_WRITE32,
    SK_LABEL_WRITE64,
    SK_LABEL_GPU_TIMESTAMP,
    SK_LABEL_SYSTEM_TIMESTAMP,
    SK_LABEL_WAIT
};

struct sk_label_op
{
    sk_label_kind kind;
    D3D12_COMPARISON_FUNC comparison;
    uint64_t address;
    uint64_t value;
};

struct sk_label_list
{
    uint32_t count;
    uint32_t capacity;
    uint32_t waits;
    uint32_t writes;
    sk_label_op ops[1];
};

struct sk_label_job
{
    sk_label_job* next;
    bool wait;
    uint64_t gate_value;
    uint64_t complete_value;
    void* return_address;
    uint32_t count;
    sk_label_op ops[1];
};

struct sk_label_queue
{
    sk_pc_object* queue;
    sk_pc_object* complete_fence;
    sk_pc_object* gate_fence;
    uint64_t complete_value;
    uint64_t gate_value;
    sk_label_job* head;
    sk_label_job* tail;
    uint64_t head_since;
    bool head_reported;
};

enum { SK_LABEL_QUEUES = 32, SK_TIMESTAMP_RING = 4096, SK_LABEL_STALL_MS = 2000 };
static sk_label_queue sk_label_queues[SK_LABEL_QUEUES];
static SRWLOCK sk_label_lock = SRWLOCK_INIT;
static HANDLE sk_label_wake;
static bool sk_label_worker_started;
static ID3D12Fence* sk_fence_watch_head;
static sk_pc_object* sk_timestamp_heap;
static sk_pc_object* sk_timestamp_readback;
static const volatile uint64_t* sk_timestamp_values;
static sk_pc_object* sk_timestamp_device;
static volatile LONG sk_timestamp_next;

static void sk_labels_free(void* labels)
{
    if (labels)
        HeapFree(GetProcessHeap(), 0, labels);
}

static void sk_labels_reset(void* list)
{
    sk_label_list* l = static_cast<sk_label_list*>(sk_wrap_of(list)->labels);
    if (l)
        l->count = l->waits = l->writes = 0;
}

static void sk_label_reject(const char* what, uint64_t a, uint64_t b, void* return_address)
{
    static volatile LONG count;
    if (!sk_report_occurrence(&count))
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "label: %s (0x%llx, 0x%llx), operation dropped, rejection %ld", what, (unsigned long long)a, (unsigned long long)b, count);
    if (n > 0)
        sk_stub_log(line, return_address);
}

static bool sk_label_memory_ok(uint64_t address, uint32_t bytes, bool write)
{
    MEMORY_BASIC_INFORMATION info;
    if (!address || (address & (bytes - 1)) || !VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) || info.State != MEM_COMMIT)
        return false;
    const DWORD writable = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    const DWORD readable = writable | PAGE_READONLY | PAGE_EXECUTE_READ;
    return (info.Protect & (write ? writable : readable)) != 0 && !(info.Protect & PAGE_GUARD);
}

static void sk_label_push(void* list, const sk_label_op& op)
{
    sk_wrap* w = sk_wrap_of(list);
    sk_label_list* l = static_cast<sk_label_list*>(w->labels);
    if (!l || l->count == l->capacity)
    {
        const uint32_t capacity = l ? l->capacity * 2 : 16;
        sk_label_list* grown = static_cast<sk_label_list*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_list) + (capacity - 1) * sizeof(sk_label_op)));
        if (!grown)
        {
            sk_label_reject("out of memory", op.address, op.value, __builtin_return_address(0));
            return;
        }
        if (l)
            memcpy(grown, l, sizeof(sk_label_list) + (l->count - 1) * sizeof(sk_label_op));
        else
            grown->count = grown->waits = grown->writes = 0;
        grown->capacity = capacity;
        sk_labels_free(l);
        w->labels = grown;
        l = grown;
    }
    l->ops[l->count++] = op;
    if (op.kind == SK_LABEL_WAIT)
        ++l->waits;
    else
        ++l->writes;
}

static bool sk_label_compare(D3D12_COMPARISON_FUNC comparison, uint64_t current, uint64_t reference)
{
    switch (comparison)
    {
    case D3D12_COMPARISON_FUNC_NEVER: return false;
    case D3D12_COMPARISON_FUNC_LESS: return current < reference;
    case D3D12_COMPARISON_FUNC_EQUAL: return current == reference;
    case D3D12_COMPARISON_FUNC_LESS_EQUAL: return current <= reference;
    case D3D12_COMPARISON_FUNC_GREATER: return current > reference;
    case D3D12_COMPARISON_FUNC_NOT_EQUAL: return current != reference;
    case D3D12_COMPARISON_FUNC_GREATER_EQUAL: return current >= reference;
    default: return true;
    }
}

static void sk_label_store(const sk_label_op& op)
{
    if (op.kind == SK_LABEL_WRITE32)
    {
        InterlockedExchange(reinterpret_cast<volatile LONG*>(op.address), static_cast<LONG>(op.value));
        return;
    }
    uint64_t value = op.value;
    if (op.kind == SK_LABEL_GPU_TIMESTAMP)
        value = sk_timestamp_values[op.value];
    else if (op.kind == SK_LABEL_SYSTEM_TIMESTAMP)
    {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        value = static_cast<uint64_t>(now.QuadPart);
    }
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(op.address), static_cast<LONG64>(value));
}

static bool sk_label_job_ready(sk_label_queue& q, uint64_t now)
{
    sk_label_job* job = q.head;
    if (!job->wait)
    {
        const uint64_t done = sk_api->fence_get_completed_value(q.complete_fence);
        if (done == UINT64_MAX)
        {
            sk_label_reject("device removed while label writes were pending", job->complete_value, job->count, job->return_address);
            return true;
        }
        if (done < job->complete_value)
            return false;
        for (uint32_t i = 0; i < job->count; ++i)
            sk_label_store(job->ops[i]);
        return true;
    }
    const sk_label_op& op = job->ops[0];
    const uint64_t current = static_cast<uint64_t>(*reinterpret_cast<const volatile LONG64*>(op.address));
    if (sk_label_compare(op.comparison, current, op.value))
        return true;
    if (now - q.head_since < SK_LABEL_STALL_MS)
        return false;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "Wait64BitValueX: released after %u ms without the condition: address=0x%llx comparison=%u reference=0x%llx current=0x%llx",
        (unsigned)SK_LABEL_STALL_MS, (unsigned long long)op.address, (unsigned)op.comparison, (unsigned long long)op.value, (unsigned long long)current);
    if (n > 0)
        sk_stub_log(line, job->return_address);
    return true;
}

static bool sk_fence_watch_sweep_locked()
{
    bool poll = false;
    ID3D12Fence** link = &sk_fence_watch_head;
    while (*link)
    {
        ID3D12Fence* fence = *link;
        sk_fence_tail* tail = sk_fence_tail_of(fence);
        const uint64_t done = sk_api->fence_get_completed_value(sk_pc_of(fence));
        sk_fence_cell_raise(&tail->cell, done);
        if (done != UINT64_MAX && done < tail->watch_target)
        {
            poll |= tail->watch_poll;
            link = &tail->watch_next;
            continue;
        }
        if (done == UINT64_MAX)
            sk_label_reject("device removed while a queue-signalled fence cell was pending", tail->watch_target, tail->cell, nullptr);
        (*link) = tail->watch_next;
        tail->watch_next = nullptr;
        tail->watched = false;
        sk_release(fence);
    }
    return poll;
}

static DWORD WINAPI sk_label_worker(void*)
{
    for (;;)
    {
        bool pending = false;
        const uint64_t now = GetTickCount64();
        AcquireSRWLockExclusive(&sk_label_lock);
        pending |= sk_fence_watch_sweep_locked();
        for (int i = 0; i < SK_LABEL_QUEUES; ++i)
        {
            sk_label_queue& q = sk_label_queues[i];
            while (q.head && sk_label_job_ready(q, now))
            {
                sk_label_job* done = q.head;
                sk_api->fence_signal(q.gate_fence, done->gate_value);
                q.head = done->next;
                if (!q.head)
                    q.tail = nullptr;
                q.head_since = now;
                HeapFree(GetProcessHeap(), 0, done);
            }
            pending |= q.head != nullptr;
        }
        ReleaseSRWLockExclusive(&sk_label_lock);
        WaitForSingleObject(sk_label_wake, pending ? 1 : INFINITE);
    }
}

static bool sk_label_worker_start_locked()
{
    if (sk_label_worker_started)
        return sk_label_wake != nullptr;
    sk_label_worker_started = true;
    sk_label_wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (!sk_label_wake)
        return false;
    HANDLE thread = CreateThread(nullptr, 0, sk_label_worker, nullptr, 0, nullptr);
    if (!thread)
    {
        CloseHandle(sk_label_wake);
        sk_label_wake = nullptr;
        return false;
    }
    CloseHandle(thread);
    return true;
}

static void sk_fence_watch(ID3D12Fence* pFence, uint64_t value)
{
    sk_fence_tail* tail = sk_fence_tail_of(pFence);
    if (static_cast<uint64_t>(*reinterpret_cast<const volatile LONG64*>(&tail->cell)) >= value)
        return;
    AcquireSRWLockExclusive(&sk_label_lock);
    if (!sk_label_worker_start_locked())
    {
        ReleaseSRWLockExclusive(&sk_label_lock);
        sk_label_reject("no label worker, a queue-signalled fence cell only moves on fence calls", reinterpret_cast<uint64_t>(pFence), value, __builtin_return_address(0));
        return;
    }
    if (!tail->watched)
    {
        sk_add_ref(pFence);
        tail->watched = true;
        tail->watch_poll = false;
        tail->watch_target = value;
        tail->watch_next = sk_fence_watch_head;
        sk_fence_watch_head = pFence;
    }
    else if (value > tail->watch_target)
        tail->watch_target = value;
    const bool evented = SUCCEEDED(sk_api->fence_set_event_on_completion(sk_pc_of(pFence), value, sk_label_wake));
    if (!evented)
        tail->watch_poll = true;
    ReleaseSRWLockExclusive(&sk_label_lock);
    if (!evented)
    {
        static volatile LONG refused;
        if (sk_report_occurrence(&refused))
        {
            char line[192];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "fence watch: SetEventOnCompletion refused (fence 0x%llx, value 0x%llx), the cell is polled every 1 ms, refusal %ld",
                (unsigned long long)reinterpret_cast<uint64_t>(pFence), (unsigned long long)value, refused);
            if (n > 0)
                sk_stub_log(line, __builtin_return_address(0));
        }
        SetEvent(sk_label_wake);
    }
}

static sk_label_queue* sk_label_queue_of(ID3D12CommandQueue* pQueue)
{
    sk_pc_object* pc = sk_pc_of(pQueue);
    sk_pc_object* device = sk_pc_of(static_cast<IGraphicsUnknown*>(sk_wrap_of(pQueue)->owner));
    for (int i = 0; i < SK_LABEL_QUEUES; ++i)
    {
        sk_label_queue& q = sk_label_queues[i];
        if (q.queue == pc)
            return &q;
        if (q.queue)
            continue;
        if (FAILED(sk_api->device_create_fence(device, 0, 0, &q.complete_fence)) || FAILED(sk_api->device_create_fence(device, 0, 0, &q.gate_fence)))
            return nullptr;
        q.queue = pc;
        sk_label_worker_start_locked();
        return &q;
    }
    return nullptr;
}

static void sk_label_enqueue_locked(sk_label_queue& q, sk_label_job* job)
{
    job->next = nullptr;
    job->gate_value = ++q.gate_value;
    if (q.tail)
        q.tail->next = job;
    else
    {
        q.head = job;
        q.head_since = GetTickCount64();
    }
    q.tail = job;
    sk_api->queue_wait(q.queue, q.gate_fence, job->gate_value);
}

static bool sk_label_write_pending_locked(uint64_t address)
{
    for (int i = 0; i < SK_LABEL_QUEUES; ++i)
        for (const sk_label_job* job = sk_label_queues[i].head; job; job = job->next)
            for (uint32_t k = 0; !job->wait && k < job->count; ++k)
                if (job->ops[k].address >> 3 == address >> 3)
                    return true;
    return false;
}

static void sk_labels_execute(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, sk_pc_object** raw, void* return_address)
{
    UINT start = 0;
    sk_label_queue* q = nullptr;
    for (UINT i = 0; i < Count; ++i)
    {
        const sk_label_list* l = static_cast<const sk_label_list*>(sk_wrap_of(ppCommandLists[i])->labels);
        if (!l || !l->count)
            continue;
        if (!q)
        {
            AcquireSRWLockExclusive(&sk_label_lock);
            q = sk_label_queue_of(pQueue);
            ReleaseSRWLockExclusive(&sk_label_lock);
        }
        if (!q)
        {
            sk_label_reject("no label fences for this queue, labels of the batch ignored", reinterpret_cast<uint64_t>(pQueue), Count, return_address);
            break;
        }
        if (l->waits)
        {
            if (i > start)
                sk_api->queue_execute_command_lists(sk_pc_of(pQueue), i - start, raw + start);
            start = i;
            AcquireSRWLockExclusive(&sk_label_lock);
            for (uint32_t k = 0; k < l->count; ++k)
            {
                const sk_label_op& op = l->ops[k];
                if (op.kind != SK_LABEL_WAIT)
                    continue;
                const uint64_t current = static_cast<uint64_t>(*reinterpret_cast<const volatile LONG64*>(op.address));
                if (sk_label_compare(op.comparison, current, op.value) && !sk_label_write_pending_locked(op.address))
                    continue;
                sk_label_job* job = static_cast<sk_label_job*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_job)));
                if (!job)
                {
                    sk_label_reject("out of memory for a wait", op.address, op.value, return_address);
                    continue;
                }
                job->wait = true;
                job->return_address = return_address;
                job->count = 1;
                job->ops[0] = op;
                sk_label_enqueue_locked(*q, job);
            }
            ReleaseSRWLockExclusive(&sk_label_lock);
            SetEvent(sk_label_wake);
        }
        if (l->writes)
        {
            sk_api->queue_execute_command_lists(sk_pc_of(pQueue), i + 1 - start, raw + start);
            start = i + 1;
            sk_label_job* job = static_cast<sk_label_job*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_job) + l->writes * sizeof(sk_label_op)));
            if (!job)
            {
                sk_label_reject("out of memory for label writes", l->writes, 0, return_address);
                continue;
            }
            job->wait = false;
            job->return_address = return_address;
            job->count = 0;
            for (uint32_t k = 0; k < l->count; ++k)
                if (l->ops[k].kind != SK_LABEL_WAIT)
                    job->ops[job->count++] = l->ops[k];
            AcquireSRWLockExclusive(&sk_label_lock);
            job->complete_value = ++q->complete_value;
            sk_api->queue_signal(q->queue, q->complete_fence, job->complete_value);
            sk_label_enqueue_locked(*q, job);
            ReleaseSRWLockExclusive(&sk_label_lock);
            SetEvent(sk_label_wake);
        }
    }
    if (start < Count)
        sk_api->queue_execute_command_lists(sk_pc_of(pQueue), Count - start, raw + start);
}

void D3DAPI sk_queue_ExecuteCommandLists2X(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, D3D12XBOX_FRAME_PIPELINE_TOKEN Token, D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS Flags)
{
    const UINT known = static_cast<UINT>(D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS_NO_SWITCH_BUFFER) | static_cast<UINT>(D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS_CHAIN_SEGMENTS);
    if (static_cast<UINT>(Flags) & ~known)
    {
        static volatile LONG count;
        if (sk_report_occurrence(&count))
        {
            char line[192];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ExecuteCommandLists2X: unknown flags 0x%x (token 0x%llx), lists executed without them", (unsigned)Flags, (unsigned long long)Token);
            if (n > 0)
                sk_stub_log(line, __builtin_return_address(0));
        }
    }
    sk_queue_ExecuteCommandLists(pQueue, Count, ppCommandLists);
}

static bool sk_timestamp_ring_for(ID3D12GraphicsCommandList* pCommandList)
{
    sk_pc_object* device = sk_pc_of(static_cast<IGraphicsUnknown*>(sk_wrap_of(pCommandList)->owner));
    AcquireSRWLockExclusive(&sk_label_lock);
    if (!sk_timestamp_device && SUCCEEDED(sk_api->timestamp_ring_create(device, SK_TIMESTAMP_RING, &sk_timestamp_heap, &sk_timestamp_readback, &sk_timestamp_values)))
        sk_timestamp_device = device;
    const bool ok = sk_timestamp_device == device;
    ReleaseSRWLockExclusive(&sk_label_lock);
    return ok;
}

static void sk_label_write(ID3D12GraphicsCommandList* pCommandList, sk_label_kind kind, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, UINT32 Flags, void* ra)
{
    const uint32_t bytes = kind == SK_LABEL_WRITE32 ? 4u : 8u;
    const UINT32 known = static_cast<UINT32>(D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP) | static_cast<UINT32>(D3D12XBOX_WRITE_VALUE_BOP_FLAG_SYSTEM_TIMESTAMP);
    if ((Flags & ~known) || (Flags && kind == SK_LABEL_WRITE32) || Flags == known)
    {
        sk_label_reject("bottom-of-pipe write with unsupported flags", Destination, Flags, ra);
        return;
    }
    if (!sk_label_memory_ok(Destination, bytes, true))
    {
        sk_label_reject("bottom-of-pipe write to memory that is not writable CPU memory", Destination, bytes, ra);
        return;
    }
    sk_label_op op = { kind, D3D12_COMPARISON_FUNC_ALWAYS, Destination, Value };
    if (Flags == D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP)
    {
        if (!sk_timestamp_ring_for(pCommandList))
        {
            sk_label_reject("no timestamp query ring for this device", Destination, Flags, ra);
            return;
        }
        op.kind = SK_LABEL_GPU_TIMESTAMP;
        op.value = static_cast<uint32_t>(InterlockedIncrement(&sk_timestamp_next)) % SK_TIMESTAMP_RING;
        sk_api->list_write_timestamp(sk_pc_of(pCommandList), sk_timestamp_heap, sk_timestamp_readback, static_cast<uint32_t>(op.value));
    }
    else if (Flags == D3D12XBOX_WRITE_VALUE_BOP_FLAG_SYSTEM_TIMESTAMP)
    {
        op.kind = SK_LABEL_SYSTEM_TIMESTAMP;
        SK_LOG_ONCE("Write64BitValueBottomOfPipeX: SYSTEM_TIMESTAMP is the CPU counter read when the list has completed");
    }
    sk_label_push(pCommandList, op);
}
