void D3DAPI sk_list_Write32BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(71, 1, pCommandList);
    sk_label_write(pCommandList, SK_LABEL_WRITE32, Destination, Value, static_cast<UINT32>(Flags), __builtin_return_address(0));
}

void D3DAPI sk_list_Write64BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(72, 1, pCommandList);
    sk_label_write(pCommandList, SK_LABEL_WRITE64, Destination, Value, static_cast<UINT32>(Flags), __builtin_return_address(0));
}

void D3DAPI sk_list_Wait64BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Address, D3D12_COMPARISON_FUNC ComparisonFunction, UINT64 ReferenceValue, D3D12XBOX_WAIT_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(74, 1, pCommandList);
    void* const ra = __builtin_return_address(0);
    if (ComparisonFunction < D3D12_COMPARISON_FUNC_NEVER || ComparisonFunction > D3D12_COMPARISON_FUNC_ALWAYS)
    {
        sk_label_reject("wait with an unknown comparison", Address, static_cast<uint32_t>(ComparisonFunction), ra);
        return;
    }
    if (static_cast<UINT32>(Flags) & ~(static_cast<UINT32>(D3D12XBOX_WAIT_FLAG_SELECT_ENGINE_PFP) | static_cast<UINT32>(D3D12XBOX_WAIT_FLAG_SELECT_ENGINE_CE)))
        sk_label_reject("wait flags beyond the engine selection are not known; the wait is kept", Address, static_cast<uint32_t>(Flags), ra);
    if (!sk_label_memory_ok(Address, 8, false))
    {
        sk_label_reject("wait on memory that is not readable CPU memory", Address, ReferenceValue, ra);
        return;
    }
    if (ComparisonFunction == D3D12_COMPARISON_FUNC_ALWAYS)
        return;
    const sk_label_op op = { SK_LABEL_WAIT, ComparisonFunction, Address, ReferenceValue };
    sk_label_push(pCommandList, op);
}

D3D12XBOX_RESOURCE_BARRIER_ACTIONS D3DAPI sk_list_ResourceBarrier(ID3D12GraphicsCommandList* pCommandList, UINT NumBarriers, const D3D12_RESOURCE_BARRIER* pBarriers)
{
    SK_PERF_LIST_SLOT(26, 0, pCommandList);
    if (!NumBarriers || !pBarriers)
        return D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE;
    const UINT xs_prevent_flush = 0x10000u;
    D3D12_RESOURCE_BARRIER chunk[64];
    UINT kept = 0;
    for (UINT i = 0; i < NumBarriers; ++i)
    {
        chunk[kept] = pBarriers[i];
        chunk[kept].Flags = static_cast<D3D12_RESOURCE_BARRIER_FLAGS>(chunk[kept].Flags & ~static_cast<D3D12_RESOURCE_BARRIER_FLAGS>(xs_prevent_flush));
        if (chunk[kept].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION)
            chunk[kept].Transition.pResource = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Transition.pResource ? sk_pc_of(pBarriers[i].Transition.pResource) : nullptr);
        else if (chunk[kept].Type == D3D12_RESOURCE_BARRIER_TYPE_ALIASING)
        {
            chunk[kept].Aliasing.pResourceBefore = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Aliasing.pResourceBefore ? sk_pc_of(pBarriers[i].Aliasing.pResourceBefore) : nullptr);
            chunk[kept].Aliasing.pResourceAfter = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Aliasing.pResourceAfter ? sk_pc_of(pBarriers[i].Aliasing.pResourceAfter) : nullptr);
        }
        else
            chunk[kept].UAV.pResource = reinterpret_cast<ID3D12Resource*>(pBarriers[i].UAV.pResource ? sk_pc_of(pBarriers[i].UAV.pResource) : nullptr);
        ++kept;
        if (kept == 64)
        {
            sk_api->list_resource_barrier(sk_pc_of(pCommandList), kept, chunk);
            kept = 0;
        }
    }
    if (kept)
        sk_api->list_resource_barrier(sk_pc_of(pCommandList), kept, chunk);
    return D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE;
}

void D3DAPI sk_list_ResourceBarrierX(ID3D12GraphicsCommandList6* pCommandList, UINT NumBarriers, const D3D12_RESOURCE_BARRIER* pBarriers, D3D12XBOX_RESOURCE_BARRIER_SHARED_FLAGS Flags, D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS* pActions)
{
    SK_PERF_LIST_SLOT(140, 1, pCommandList);
    if (pActions)
        memset(pActions, 0, sizeof(*pActions));
    if (Flags & ~D3D12XBOX_RESOURCE_BARRIER_SHARED_FLAG_PREVENT_PIPELINE_SYNC)
    {
        SK_LOG_ONCE("ResourceBarrierX: unknown shared flags, no barrier issued");
        return;
    }
    sk_list_ResourceBarrier(pCommandList, NumBarriers, pBarriers);
}

void D3DAPI sk_list_BeginQuery(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT Index)
{
    SK_PERF_LIST_SLOT(28, 0, pCommandList);
    sk_api->list_begin_query(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, Index);
}

void D3DAPI sk_list_EndQuery(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT Index)
{
    SK_PERF_LIST_SLOT(29, 0, pCommandList);
    sk_api->list_end_query(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, Index);
}

void D3DAPI sk_list_ResolveQueryData(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT StartIndex, UINT NumQueries, ID3D12Resource* pDestinationBuffer, UINT64 AlignedDestinationBufferOffset)
{
    SK_PERF_LIST_SLOT(30, 0, pCommandList);
    const uint64_t skew = pDestinationBuffer ? sk_wrap_of(pDestinationBuffer)->arena_skew : 0;
    sk_api->list_resolve_query_data(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, StartIndex, NumQueries, sk_pc_of(pDestinationBuffer), AlignedDestinationBufferOffset + skew);
}

void D3DAPI sk_list_SetPredication(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pBuffer, UINT64 AlignedBufferOffset, D3D12_PREDICATION_OP Operation)
{
    SK_PERF_LIST_SLOT(31, 0, pCommandList);
    const uint64_t skew = pBuffer ? sk_wrap_of(pBuffer)->arena_skew : 0;
    sk_api->list_set_predication(sk_pc_of(pCommandList), pBuffer ? sk_pc_of(pBuffer) : nullptr, AlignedBufferOffset + skew, (UINT)Operation);
}

void D3DAPI sk_list_SetDescriptorHeaps(ID3D12GraphicsCommandList* pCommandList, UINT NumDescriptorHeaps, ID3D12DescriptorHeap* const* pDescriptorHeaps)
{
    SK_PERF_LIST_SLOT(32, 0, pCommandList);
    sk_pc_object* heaps[16];
    if (!NumDescriptorHeaps)
        return;
    if (!pDescriptorHeaps)
    {
        SK_LOG_ONCE("SetDescriptorHeaps: null heap array with a non-zero count, nothing set");
        return;
    }
    if (NumDescriptorHeaps > 16)
    {
        SK_LOG_ONCE("SetDescriptorHeaps: more than 16 heaps in one call has no valid D3D12 meaning, nothing set");
        return;
    }
    for (UINT i = 0; i < NumDescriptorHeaps; ++i)
    {
        if (!pDescriptorHeaps[i] || sk_wrap_of(pDescriptorHeaps[i])->kind != SK_KIND_DESCRIPTOR_HEAP)
        {
            SK_LOG_ONCE("SetDescriptorHeaps: null or foreign heap, nothing set");
            return;
        }
        heaps[i] = sk_pc_of(pDescriptorHeaps[i]);
    }
    sk_arena_map_report_unfilled_bind("SetDescriptorHeaps");
    sk_api->list_set_descriptor_heaps(sk_pc_of(pCommandList), NumDescriptorHeaps, heaps);
    sk_lift_table_heaps_set(pCommandList, NumDescriptorHeaps, pDescriptorHeaps);
}

void D3DAPI sk_list_SetComputeRootSignature(ID3D12GraphicsCommandList* pCommandList, ID3D12RootSignature* pRootSignature)
{
    SK_PERF_LIST_SLOT(33, 0, pCommandList);
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return;
    sk_api->list_set_compute_root_signature(sk_pc_of(pCommandList), pRootSignature ? sk_pc_of(pRootSignature) : nullptr);
    sk_wrap_of(pCommandList)->lift_compute_params = pRootSignature ? sk_wrap_of(pRootSignature)->lift_params : 0;
    sk_lift_table_bind(pCommandList, true);
}

void D3DAPI sk_list_SetGraphicsRootSignature(ID3D12GraphicsCommandList* pCommandList, ID3D12RootSignature* pRootSignature)
{
    SK_PERF_LIST_SLOT(34, 0, pCommandList);
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return;
    sk_api->list_set_graphics_root_signature(sk_pc_of(pCommandList), pRootSignature ? sk_pc_of(pRootSignature) : nullptr);
    sk_wrap_of(pCommandList)->lift_graphics_params = pRootSignature ? sk_wrap_of(pRootSignature)->lift_params : 0;
    sk_lift_table_bind(pCommandList, false);
}

void D3DAPI sk_list_SetComputeRootDescriptorTable(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE BaseDescriptor)
{
    SK_PERF_LIST_SLOT(35, 0, pCommandList);
    uint64_t translated = 0;
    if (sk_ring_table_handle(BaseDescriptor.ptr, &translated))
        BaseDescriptor.ptr = translated;
    sk_api->list_set_compute_root_descriptor_table(sk_pc_of(pCommandList), RootParameterIndex, sk_gpu_descriptor_handle{ BaseDescriptor.ptr });
}

void D3DAPI sk_list_SetGraphicsRootDescriptorTable(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE BaseDescriptor)
{
    SK_PERF_LIST_SLOT(36, 0, pCommandList);
    uint64_t translated = 0;
    if (sk_ring_table_handle(BaseDescriptor.ptr, &translated))
        BaseDescriptor.ptr = translated;
    sk_api->list_set_graphics_root_descriptor_table(sk_pc_of(pCommandList), RootParameterIndex, sk_gpu_descriptor_handle{ BaseDescriptor.ptr });
}

void D3DAPI sk_list_SetComputeRoot32BitConstant(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT SrcData, UINT DestOffsetIn32BitValues)
{
    SK_PERF_LIST_SLOT(37, 0, pCommandList);
    sk_api->list_set_compute_root_32bit_constant(sk_pc_of(pCommandList), RootParameterIndex, SrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetGraphicsRoot32BitConstant(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT SrcData, UINT DestOffsetIn32BitValues)
{
    SK_PERF_LIST_SLOT(38, 0, pCommandList);
    sk_api->list_set_graphics_root_32bit_constant(sk_pc_of(pCommandList), RootParameterIndex, SrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetComputeRoot32BitConstants(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT Num32BitValuesToSet, const void* pSrcData, UINT DestOffsetIn32BitValues)
{
    SK_PERF_LIST_SLOT(39, 0, pCommandList);
    sk_api->list_set_compute_root_32bit_constants(sk_pc_of(pCommandList), RootParameterIndex, Num32BitValuesToSet, pSrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetGraphicsRoot32BitConstants(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT Num32BitValuesToSet, const void* pSrcData, UINT DestOffsetIn32BitValues)
{
    SK_PERF_LIST_SLOT(40, 0, pCommandList);
    sk_api->list_set_graphics_root_32bit_constants(sk_pc_of(pCommandList), RootParameterIndex, Num32BitValuesToSet, pSrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetComputeRootConstantBufferView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(41, 0, pCommandList);
    sk_api->list_set_compute_root_cbv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootConstantBufferView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(42, 0, pCommandList);
    sk_api->list_set_graphics_root_cbv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetComputeRootShaderResourceView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(43, 0, pCommandList);
    sk_api->list_set_compute_root_srv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootShaderResourceView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(44, 0, pCommandList);
    sk_api->list_set_graphics_root_srv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetComputeRootUnorderedAccessView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(45, 0, pCommandList);
    sk_api->list_set_compute_root_uav(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootUnorderedAccessView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    SK_PERF_LIST_SLOT(46, 0, pCommandList);
    sk_api->list_set_graphics_root_uav(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_IASetIndexBuffer(ID3D12GraphicsCommandList* pCommandList, const D3D12_INDEX_BUFFER_VIEW* pView)
{
    sk_wrap* w = sk_wrap_of(pCommandList);
    if (!pView)
    {
        w->index_buffer_bound = 0;
        sk_api->list_ia_set_index_buffer(sk_pc_of(pCommandList), nullptr);
        return;
    }
    D3D12_INDEX_BUFFER_VIEW view = *pView;
    view.BufferLocation = sk_guest_to_pc(view.BufferLocation);
    static_assert(sizeof(view) == sizeof(w->index_buffer_view), "index buffer view size");
    memcpy(w->index_buffer_view, &view, sizeof(view));
    w->index_buffer_bound = 1;
    sk_api->list_ia_set_index_buffer(sk_pc_of(pCommandList), &view);
}

void D3DAPI sk_list_IASetVertexBuffers(ID3D12GraphicsCommandList* pCommandList, UINT StartSlot, UINT NumViews, const D3D12_VERTEX_BUFFER_VIEW* pViews)
{
    SK_PERF_LIST_SLOT(48, 0, pCommandList);
    if (!pViews || !NumViews)
    {
        sk_api->list_ia_set_vertex_buffers(sk_pc_of(pCommandList), StartSlot, NumViews, pViews);
        return;
    }
    D3D12_VERTEX_BUFFER_VIEW views[32];
    const UINT count = NumViews < 32 ? NumViews : 32;
    for (UINT i = 0; i < count; ++i)
    {
        views[i] = pViews[i];
        views[i].BufferLocation = sk_guest_to_pc(views[i].BufferLocation);
    }
    sk_api->list_ia_set_vertex_buffers(sk_pc_of(pCommandList), StartSlot, count, views);
}

void D3DAPI sk_list_SOSetTargets(ID3D12GraphicsCommandList* pCommandList, UINT StartSlot, UINT NumViews, const D3D12_STREAM_OUTPUT_BUFFER_VIEW* pViews)
{
    SK_PERF_LIST_SLOT(49, 0, pCommandList);
    if (!pViews || !NumViews)
    {
        sk_api->list_so_set_targets(sk_pc_of(pCommandList), StartSlot, NumViews, pViews);
        return;
    }
    D3D12_STREAM_OUTPUT_BUFFER_VIEW views[4];
    const UINT count = NumViews < 4 ? NumViews : 4;
    for (UINT i = 0; i < count; ++i)
    {
        views[i] = pViews[i];
        views[i].BufferLocation = sk_guest_to_pc(views[i].BufferLocation);
        views[i].BufferFilledSizeLocation = sk_guest_to_pc(views[i].BufferFilledSizeLocation);
    }
    sk_api->list_so_set_targets(sk_pc_of(pCommandList), StartSlot, count, views);
}

void D3DAPI sk_list_ClearDepthStencilView(ID3D12GraphicsCommandList* pCommandList, D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView, D3D12_CLEAR_FLAGS ClearFlags, FLOAT Depth, UINT8 Stencil, UINT NumRects, const D3D12_RECT* pRect)
{
    SK_PERF_LIST_SLOT(51, 0, pCommandList);
    sk_api->list_clear_depth_stencil_view(sk_pc_of(pCommandList), sk_cpu_descriptor_handle{ DepthStencilView.ptr }, (UINT)ClearFlags, Depth, Stencil, NumRects, pRect);
}

void D3DAPI sk_list_ClearUnorderedAccessViewUint(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_DESCRIPTOR_HANDLE ViewGPUHandleInCurrentHeap, D3D12_CPU_DESCRIPTOR_HANDLE ViewCPUHandle, ID3D12Resource* pResource, const UINT Values[4], UINT NumRects, const D3D12_RECT* pRects)
{
    SK_PERF_LIST_SLOT(53, 0, pCommandList);
    sk_api->list_clear_uav_uint(sk_pc_of(pCommandList), sk_gpu_descriptor_handle{ ViewGPUHandleInCurrentHeap.ptr }, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ ViewCPUHandle.ptr }), sk_pc_of(pResource), Values, NumRects, pRects);
}

void D3DAPI sk_list_ClearUnorderedAccessViewFloat(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_DESCRIPTOR_HANDLE ViewGPUHandleInCurrentHeap, D3D12_CPU_DESCRIPTOR_HANDLE ViewCPUHandle, ID3D12Resource* pResource, const FLOAT Values[4], UINT NumRects, const D3D12_RECT* pRects)
{
    SK_PERF_LIST_SLOT(54, 0, pCommandList);
    sk_api->list_clear_uav_float(sk_pc_of(pCommandList), sk_gpu_descriptor_handle{ ViewGPUHandleInCurrentHeap.ptr }, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ ViewCPUHandle.ptr }), sk_pc_of(pResource), Values, NumRects, pRects);
}

void D3DAPI sk_list_DiscardResource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pResource, const D3D12_DISCARD_REGION* pDesc)
{
    SK_PERF_LIST_SLOT(55, 0, pCommandList);
    sk_api->list_discard_resource(sk_pc_of(pCommandList), sk_pc_of(pResource), pDesc);
}

void D3DAPI sk_list_ExecuteIndirect(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandSignature* pCommandSignature, UINT MaxCommandCount, ID3D12Resource* pArgumentBuffer, UINT64 ArgumentBufferOffset, ID3D12Resource* pCountBuffer, UINT64 CountBufferOffset)
{
    SK_PERF_LIST_SLOT(61, 0, pCommandList);
    uint64_t perf_start = 0;
    sk_perf_thread* perf_thread = sk_perf_indirect_begin(MaxCommandCount, &perf_start);
    if (!pCommandSignature || sk_wrap_of(pCommandSignature)->kind != SK_KIND_COMMAND_SIGNATURE)
    {
        sk_perf_indirect_end(perf_thread, perf_start);
        return;
    }
    static volatile LONG64 indirect_seen;
    if (sk_wrap_of(pCommandSignature)->xs_flags
        && sk_topology_draw_refused(pCommandList, "ExecuteIndirect", &indirect_seen, "draws from GPU-written arguments that the index pattern cannot follow, ExecuteIndirect skipped"))
    {
        sk_perf_indirect_end(perf_thread, perf_start);
        return;
    }
    const uint64_t argument_skew = pArgumentBuffer ? sk_wrap_of(pArgumentBuffer)->arena_skew : 0;
    const uint64_t count_skew = pCountBuffer ? sk_wrap_of(pCountBuffer)->arena_skew : 0;
    sk_api->list_execute_indirect(sk_pc_of(pCommandList), sk_pc_of(pCommandSignature), MaxCommandCount, sk_pc_of(pArgumentBuffer), ArgumentBufferOffset + argument_skew, pCountBuffer ? sk_pc_of(pCountBuffer) : nullptr, CountBufferOffset + count_skew);
    sk_perf_indirect_end(perf_thread, perf_start);
}

void D3DAPI sk_list_ExecuteBundle(ID3D12GraphicsCommandList* pCommandList, ID3D12GraphicsCommandList* pBundle)
{
    SK_PERF_LIST_SLOT(27, 0, pCommandList);
    if (!pBundle || sk_wrap_of(pBundle)->kind != SK_KIND_COMMAND_LIST)
        return;
    sk_api->list_execute_bundle(sk_pc_of(pCommandList), sk_pc_of(pBundle));
}

void D3DAPI sk_list_SetMarker(ID3D12GraphicsCommandList* pCommandList, UINT Metadata, const void* pData, UINT Size)
{
    SK_PERF_LIST_SLOT(56, 0, pCommandList);
    sk_api->list_set_marker(sk_pc_of(pCommandList), Metadata, pData, Size);
}

void D3DAPI sk_list_BeginEvent(ID3D12GraphicsCommandList* pCommandList, UINT Metadata, const void* pData, UINT Size)
{
    SK_PERF_LIST_SLOT(57, 0, pCommandList);
    sk_api->list_begin_event(sk_pc_of(pCommandList), Metadata, pData, Size);
}

void D3DAPI sk_list_EndEvent(ID3D12GraphicsCommandList* pCommandList)
{
    SK_PERF_LIST_SLOT(58, 0, pCommandList);
    sk_api->list_end_event(sk_pc_of(pCommandList));
}

void D3DAPI sk_list_WriteBufferImmediate(ID3D12GraphicsCommandList2* pCommandList, UINT Count, const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER* pParams, const D3D12_WRITEBUFFERIMMEDIATE_MODE* pModes)
{
    SK_PERF_LIST_SLOT(113, 0, pCommandList);
    if (!Count)
        return;
    if (!pParams)
        return;
    for (UINT done = 0; done < Count;)
    {
        const UINT chunk = (Count - done) < 64 ? (Count - done) : 64;
        D3D12_WRITEBUFFERIMMEDIATE_PARAMETER params[64];
        for (UINT i = 0; i < chunk; ++i)
        {
            params[i] = pParams[done + i];
            params[i].Dest = sk_guest_to_pc(params[i].Dest);
        }
        sk_api->list_write_buffer_immediate(sk_pc_of(pCommandList), chunk, params, pModes ? pModes + done : nullptr);
        done += chunk;
    }
}

void D3DAPI sk_list_DispatchX(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ, D3D12XBOX_DISPATCH_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(80, 1, pCommandList);
    const UINT unsupported = D3D12XBOX_DISPATCH_FLAG_USE_THREAD_DIMENSIONS | D3D12XBOX_DISPATCH_FLAG_ENABLE_ORDERED_APPEND;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("DispatchX: USE_THREAD_DIMENSIONS / ENABLE_ORDERED_APPEND need the shader thread dimensions, nothing dispatched");
        return;
    }
    sk_lift_table_check(pCommandList, true);
    sk_api->list_dispatch(sk_pc_of(pCommandList), ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
}

void D3DAPI sk_list_DispatchMeshX(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT64 Flags, UINT64 IndirectArgsPointer, UINT64 PayloadPointer)
{
    SK_PERF_LIST_SLOT(100, 1, pCommandList);
    if (Flags || IndirectArgsPointer || PayloadPointer)
    {
        SK_LOG_ONCE("DispatchMeshX: indirect args / payload / flags have no PC equivalent, nothing dispatched");
        return;
    }
    sk_lift_table_check(pCommandList, false);
    sk_api->list_dispatch_mesh(sk_pc_of(pCommandList), ThreadGroupCountX, 1, 1);
}

void D3DAPI sk_list_OMSetDepthBoundsX(ID3D12GraphicsCommandList* pCommandList, FLOAT Min, FLOAT Max)
{
    SK_PERF_LIST_SLOT(70, 1, pCommandList);
    sk_api->list_om_set_depth_bounds(sk_pc_of(pCommandList), Min, Max);
}

HRESULT D3DAPI sk_list_ResetX(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandAllocator* pAllocator, ID3D12PipelineState* pInitialState, D3D12XBOX_COMMAND_LIST_RESET_FLAGS Flags)
{
    SK_PERF_LIST_SLOT(139, 1, pCommandList);
    if (Flags)
    {
        SK_LOG_ONCE("ResetX: non-zero reset flags have no PC equivalent, E_NOTIMPL");
        return E_NOTIMPL;
    }
    return sk_list_Reset(pCommandList, pAllocator, pInitialState);
}

D3D12_HEAP_PROPERTIES D3DAPI sk_device_GetCustomHeapProperties(ID3D12Device* pDevice, UINT nodeMask, D3D12_HEAP_TYPE HeapType)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    sk_api->device_get_custom_heap_properties(sk_pc_of(pDevice), nodeMask, (uint32_t)HeapType, &props);
    return props;
}

static_assert(D3D12XBOX_FRAME_EVENT_ORIGIN == 0 && D3D12XBOX_FRAME_EVENT_DISPLAY_VBLANK == 1 && D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP == 2, "frame event types index the per-type grid");

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
