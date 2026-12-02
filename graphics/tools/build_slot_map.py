import json, sys

slots = json.load(open(sys.argv[1]))
pc = json.load(open(sys.argv[2]))
out = open(sys.argv[3], "w")

DEV_CHAIN = ["ID3D12Device", "ID3D12Device1", "ID3D12Device2", "ID3D12Device3", "ID3D12Device4", "ID3D12Device5",
            "ID3D12Device6", "ID3D12Device7", "ID3D12Device8", "ID3D12Device9", "ID3D12Device10", "ID3D12Device11"]
LIST_CHAIN = ["ID3D12GraphicsCommandList", "ID3D12GraphicsCommandList1", "ID3D12GraphicsCommandList2", "ID3D12GraphicsCommandList3",
             "ID3D12GraphicsCommandList4", "ID3D12GraphicsCommandList5", "ID3D12GraphicsCommandList6", "ID3D12GraphicsCommandList7",
             "ID3D12GraphicsCommandList8"]

pc_flat_dev = [(n, m) for n in DEV_CHAIN for m in pc[n]["methods"]]
pc_flat_list = [(n, m) for n in LIST_CHAIN for m in pc[n]["methods"]]

PC_DEV_BASE = 3 + 4
PC_LIST_BASE = 3 + 4 + 1 + 1

dev_idx = {}
for i, (n, m) in enumerate(pc_flat_dev):
    dev_idx.setdefault(m, (n, PC_DEV_BASE + i))
list_idx = {}
for i, (n, m) in enumerate(pc_flat_list):
    list_idx.setdefault(m, (n, PC_LIST_BASE + i))

XS_RENAMED = {
    "CreatePlacedResourceX": "CreatePlacedResource (PC ID3D12Device::CreatePlacedResource idx 23; XS heap+placement; perlu konversi desc)",
    "CreateComponentPlacedResourceX": "NO PC COUNTERPART (component layout console; proposal: CreatePlacedResource with a reconstructed desc)",
    "CreatePlacedShaderResourceViewX": "NO PC COUNTERPART (SRV on a placed resource; proposal: CreateShaderResourceView on the parent resource)",
    "CreatePlacedUnorderedAccessViewX": "NO PC COUNTERPART (UAV on a placed resource; proposal: CreateUnorderedAccessView on the parent resource)",
    "CreateCommandQueueX": "CreateCommandQueue (PC idx 1; XS: more than 1 queue per type is allowed, PC has no restriction)",
    "SetDriverHintX": "NO PC COUNTERPART (driver hint console; proposal: no-op S_OK)",
    "SetHangCallbacksX": "NO PC COUNTERPART (hang callback console; proposal: simpan callback, never called)",
    "ReportGpuHangX": "NO PC COUNTERPART (lapor hang; proposal: return S_FALSE)",
    "SetDebugFlagsX": "NO PC COUNTERPART (debug flags console; proposal: no-op S_OK)",
    "GetDebugFlagsX": "NO PC COUNTERPART (debug flags console; proposal: return 0)",
    "SetDebugCallbackX": "NO PC COUNTERPART (debug callback console; proposal: no-op S_OK)",
    "CreateDerivedGraphicsPipelineStateX": "NO PC COUNTERPART (PSO turunan console; proposal: fail hard with E_NOTIMPL)",
    "SerializeGraphicsPipelineStateX": "NO PC COUNTERPART (PSO serialization console; proposal: fail hard with E_NOTIMPL; the shader lifter decides later)",
    "DeserializeGraphicsPipelineStateX": "NO PC COUNTERPART (PSO deserialization console; proposal: fail hard with E_NOTIMPL)",
    "EnableManualGraphicsTLBInvalidationX": "NO PC COUNTERPART (TLB GPU console; proposal: no-op S_OK)",
    "GetDefaultMSAAParametersX": "NO PC COUNTERPART (MSAA terkompresi console; proposal: fail hard with E_NOTIMPL)",
    "CreateGraphicsPipelineStateX": "CreateGraphicsPipelineState (PC idx 3; XS: serialized bytecode, PC: desc + bytecode DXIL; the shader lifter provides the bytecode)",
    "CreateSamplerX": "CreateSampler (PC idx 15)",
    "CreateComputePipelineStateX": "CreateComputePipelineState (PC idx 4; XS: serialized bytecode; the shader lifter provides the bytecode)",
    "CreateDerivedComputePipelineStateX": "NO PC COUNTERPART (PSO turunan console; proposal: fail hard with E_NOTIMPL)",
    "RegisterCustomFenceLocationX": "NO PC COUNTERPART (custom fence GPU-address console; proposal: fail hard with E_NOTIMPL)",
    "UnregisterCustomFenceLocationX": "NO PC COUNTERPART (custom fence console; proposal: no-op S_OK)",
    "SerializeComputePipelineStateX": "NO PC COUNTERPART (PSO serialization console; proposal: fail hard with E_NOTIMPL)",
    "DeserializeComputePipelineStateX": "NO PC COUNTERPART (PSO deserialization console; proposal: fail hard with E_NOTIMPL)",
    "GetGpuHardwareConfigurationX": "NO PC COUNTERPART (konfigurasi hardware console; proposal: fill documented RDNA2 values)",
    "SetDebugErrorFilterX": "NO PC COUNTERPART (debug error filter console; proposal: no-op S_OK)",
    "CreatePlacedRawShaderResourceViewX": "NO PC COUNTERPART (raw SRV console; proposal: fail hard with E_NOTIMPL)",
    "CreatePlacedRawUnorderedAccessViewX": "NO PC COUNTERPART (raw UAV console; proposal: fail hard with E_NOTIMPL)",
    "SetGpuMemoryPriorityX": "NO PC COUNTERPART (prioritas memori GPU console; proposal: no-op S_OK)",
    "CreateCommandListX": "CreateCommandList (PC idx 5; XS: D3D12XBOX_COMMAND_LIST_DESC with Flags/ResourceBarrierBatchSize; this is the slot the game calls through the inline ID3D12Device::CreateCommandList)",
    "RegisterPagePoolX": "NO PC COUNTERPART (page pool console; proposal: fail hard with E_NOTIMPL)",
    "UnregisterPagePoolX": "NO PC COUNTERPART (page pool console; proposal: no-op S_OK)",
    "CreateCommittedResourceX": "CreateCommittedResource (PC idx 20; XS: + heap flags; proposal: pass through)",
    "CreateComponentPlacedResourceX1": "NO PC COUNTERPART (component layout console; proposal: fail hard with E_NOTIMPL)",
    "SetFrameIntervalX": "NO PC COUNTERPART (frame interval console; proposal: no-op S_OK)",
    "ScheduleFrameEventX": "NO PC COUNTERPART (frame event console; proposal: fail hard with E_NOTIMPL)",
    "WaitFrameEventX": "NO PC COUNTERPART (frame event console; proposal: fail hard with E_NOTIMPL)",
    "GetFrameStatisticsX": "NO PC COUNTERPART (frame statistics console; proposal: fail hard with E_NOTIMPL)",
    "CreateCounterSetX": "NO PC COUNTERPART (counter set console; proposal: fail hard with E_NOTIMPL)",
    "CopyMemoryToMemoryX": "NO PC COUNTERPART (raw GPU address copy; proposal: needs a resource wrapping the xmem address; coordinate with the xmem arena)",
    "FillMemoryWith32BitValueX": "NO PC COUNTERPART (raw GPU address fill; proposal: ClearUnorderedAccessViewUint on a wrapping resource)",
    "FillMemoryWith64BitValueX": "NO PC COUNTERPART (raw GPU address fill; proposal: ClearUnorderedAccessViewUint on a wrapping resource)",
    "FillMemoryWith128BitValueX": "NO PC COUNTERPART (raw GPU address fill; proposal: ClearUAV on a wrapping resource)",
    "SetOcclusionQueryControlX": "NO PC COUNTERPART (occlusion control console; proposal: no-op)",
    "SetPerfectOcclusionQueriesX": "NO PC COUNTERPART (perfect occlusion console; proposal: fail hard)",
    "SetHiStencilControlX": "NO PC COUNTERPART (HiStencil console; header: inline SetHiStencilControlX -> slot SetHiStencilStateX; proposal: fail hard with E_NOTIMPL)",
    "FlushPipelineX": "NO PC COUNTERPART (flush pipeline console; proposal: no-op)",
    "OMSetDepthBoundsX": "OMSetDepthBounds (PC ID3D12GraphicsCommandList1::OMSetDepthBounds)",
    "Write32BitValueBottomOfPipeX": "NO PC COUNTERPART (bottom-of-pipe write console; proposal: WriteBufferImmediate when available)",
    "Write64BitValueBottomOfPipeX": "NO PC COUNTERPART (bottom-of-pipe write console; proposal: fail hard with E_NOTIMPL)",
    "Wait32BitValueX": "NO PC COUNTERPART (wait-on-value console; proposal: fail hard with E_NOTIMPL)",
    "Wait64BitValueX": "NO PC COUNTERPART (wait-on-value console; proposal: fail hard with E_NOTIMPL)",
    "SetPixelShaderDepthForceZOrderX": "NO PC COUNTERPART (depth Z-order console; proposal: no-op)",
    "ExecuteIndirectBundleX": "NO PC COUNTERPART (indirect bundle console; proposal: fail hard with E_NOTIMPL)",
    "SetupOrderedAppendCounterX": "NO PC COUNTERPART (ordered append counter console; proposal: fail hard with E_NOTIMPL)",
    "WriteGDSX": "NO PC COUNTERPART (GDS console; proposal: fail hard with E_NOTIMPL)",
    "ReadGDSX": "NO PC COUNTERPART (GDS console; proposal: fail hard with E_NOTIMPL)",
    "DispatchX": "Dispatch (PC ID3D12GraphicsCommandList::Dispatch idx 6)",
    "SetHiStencilStateX": "NO PC COUNTERPART (HiStencil state console; proposal: fail hard with E_NOTIMPL)",
    "RSSetMSAAParametersX": "NO PC COUNTERPART (MSAA terkompresi console; proposal: fail hard with E_NOTIMPL)",
    "DrawIndexedX": "DrawIndexedInstanced (PC idx 4)",
    "NopX": "NO PC COUNTERPART (nop console; proposal: no-op)",
    "CopyTextureRegionX": "CopyTextureRegion (PC idx 7; XS: layout eksplisit; this is the slot the game calls through the inline ID3D12GraphicsCommandList::CopyTextureRegion)",
    "CopyResourceX": "CopyResource (PC idx 8; this is the slot the game calls through the inline ID3D12GraphicsCommandList::CopyResource)",
    "Deprecated_SetPredicationBufferX": "NO PC COUNTERPART (deprecated in the XS header; proposal: fail hard with E_NOTIMPL)",
    "Deprecated_AdvancePredicationX": "NO PC COUNTERPART (deprecated in the XS header; proposal: fail hard with E_NOTIMPL)",
    "ExecuteCommandListsX": "NO PC COUNTERPART (nested submit console; proposal: fail hard with E_NOTIMPL)",
    "Write32BitValueTopOfPipeX": "NO PC COUNTERPART (top-of-pipe write console; proposal: fail hard with E_NOTIMPL)",
    "Write64BitValueTopOfPipeX": "NO PC COUNTERPART (top-of-pipe write console; proposal: fail hard with E_NOTIMPL)",
    "Write32BitValueBottomOfShaderX": "NO PC COUNTERPART (bottom-of-shader write console; proposal: fail hard with E_NOTIMPL)",
    "GetExecutionCommandSizeX": "NO PC COUNTERPART (ukuran command console; proposal: return 0)",
    "CloseBundleX": "NO PC COUNTERPART (bundle console; proposal: fail hard with E_NOTIMPL)",
    "KickoffX": "NO PC COUNTERPART (kickoff console; proposal: no-op)",
    "RSSetDepthBiasX": "NO PC COUNTERPART (depth bias console; proposal: no-op, depth bias via RSSetDepthBias? does not exist on PC; needs the PSO rasterizer state)",
    "SetGraphicsShaderLimitsX": "NO PC COUNTERPART (shader limits console; proposal: fail hard with E_NOTIMPL)",
    "SetComputeShaderLimitsX": "NO PC COUNTERPART (shader limits console; proposal: fail hard with E_NOTIMPL)",
    "SetResourceCompressionStateX": "NO PC COUNTERPART (kompresi resource console; proposal: fail hard with E_NOTIMPL)",
    "DispatchMeshX": "DispatchMesh (PC ID3D12GraphicsCommandList6::DispatchMesh)",
    "DriverHintX": "NO PC COUNTERPART (driver hint console; proposal: no-op)",
    "StartCountersX": "NO PC COUNTERPART (counters console; proposal: no-op)",
    "SampleCountersX": "NO PC COUNTERPART (counters console; proposal: no-op)",
    "StopCountersX": "NO PC COUNTERPART (counters console; proposal: no-op)",
    "SetDeferredPrimitiveBatchBinningX": "NO PC COUNTERPART (binning console; proposal: no-op)",
    "DeferredPrimitiveBreakBatchX": "NO PC COUNTERPART (binning console; proposal: no-op)",
    "StoreDXRStateObjectDescX_DeprecatedUnused": "NO PC COUNTERPART (deprecated-unused in the XS header; proposal: no-op S_OK)",
    "CreateSamplerFeedbackUnorderedAccessViewX": "CreateSamplerFeedbackUnorderedAccessView (PC ID3D12Device8 idx 4; signature identik)",
    "CreateMinMipShaderResourceViewX": "NO PC COUNTERPART (SRV MinMip Xbox; proposal: CreateShaderResourceView on pTargetedResource, ignore pMinMipResource)",
    "SerializeStateObjectX": "NO PC COUNTERPART (PC: ID3D12Device5 has no serialize state object; proposal: fail hard with E_NOTIMPL)",
    "DeserializeStateObjectX": "NO PC COUNTERPART (PC: ID3D12Device5::CreateStateObject from the desc; proposal: fail hard with E_NOTIMPL)",
    "GetRaytracingAccelerationStructurePrebuildInfoX": "GetRaytracingAccelerationStructurePrebuildInfo (PC ID3D12Device5 idx 6; pExtraOptions Xbox ignored)",
    "GetShaderResourceViewPRTLODIndexX": "NO PC COUNTERPART (PRT LOD Xbox; proposal: return 0)",
    "SetShaderResourceViewPRTLODIndexX": "NO PC COUNTERPART (PRT LOD Xbox; proposal: no-op)",
    "AddBlobToGpuHangDumpX": "NO PC COUNTERPART (hang dump console; proposal: no-op)",
    "RegisterPagePool2X": "NO PC COUNTERPART (page pool console; proposal: fail hard with E_NOTIMPL)",
    "SetShaderRecompileCallbackX": "NO PC COUNTERPART (shader recompile console; proposal: simpan callback, never called)",
    "SetCompileTimeShaderPdbPathX": "NO PC COUNTERPART (PDB path console; proposal: no-op S_OK)",
    "XboxReserved1": "NO PC COUNTERPART (reserved slot; proposal: fail hard with E_NOTIMPL)",
    "EnableLiveDebuggingX": "NO PC COUNTERPART (live debugging console; proposal: return S_FALSE)",
    "ReportGpuHaltX": "NO PC COUNTERPART (halt console; proposal: no-op S_OK)",
    "CreatePlacedResourceX1": "CreatePlacedResource1 (PC ID3D12Device8 idx 2; perlu konversi desc)",
    "CreateComponentPlacedResourceX2": "NO PC COUNTERPART (component layout console; proposal: fail hard with E_NOTIMPL)",
    "IsLiveDebugServerActiveX": "NO PC COUNTERPART (live debug server console; proposal: return FALSE)",
    "RehydrateRaytracingAccelerationStructureX": "NO PC COUNTERPART (rehydrate BVH console; proposal: fail hard with E_NOTIMPL)",
    "ValidateAccelerationStructureBuildDescCrc32X": "NO PC COUNTERPART (CRC32 validasi BVH console; proposal: return TRUE)",
    "QueryBVHStatsCPUX": "NO PC COUNTERPART (BVH stats console; proposal: return 0)",
    "InsertGpuMarker": "NO PC COUNTERPART (GPU marker opcode console; proposal: no-op)",
    "InsertTimingMarker": "NO PC COUNTERPART (timing marker console; proposal: no-op)",
    "CpuValidateResultX": "NO PC COUNTERPART (CPU validate console; proposal: return S_OK)",
    "BuildRaytracingAccelerationStructureFromCanonicalBVH": "NO PC COUNTERPART (canonical BVH Xbox; proposal: fail hard with E_NOTIMPL)",
    "RSSetShadingRateX": "RSSetShadingRate + RSSetShadingRateImage (PC ID3D12GraphicsCommandList5 idx 0/1; perlu konversi D3D12XBOX_SHADING_RATE_SETTINGS)",
    "BuildRaytracingAccelerationStructureBatchedX": "BuildRaytracingAccelerationStructure (PC ID3D12GraphicsCommandList4 idx 4; loop atas NumBuildDescs; perlu konversi desc)",
    "SyncTopOfPipeX": "NO PC COUNTERPART (sync console; proposal: no-op - PC synchronizes via barrier/fence)",
    "SyncBottomOfPipeX": "NO PC COUNTERPART (sync console; proposal: no-op - PC synchronizes via barrier/fence)",
    "BuildRaytracingAccelerationStructureBatched2X": "BuildRaytracingAccelerationStructure (PC idx CL4:4; loop; perlu konversi desc)",
    "DispatchRaysX": "DispatchRays (PC ID3D12GraphicsCommandList4 idx 8; perlu konversi D3D12XBOX_DISPATCH_RAYS_DESC)",
    "PrefetchMemoryX": "NO PC COUNTERPART (prefetch memori console; proposal: no-op)",
    "PrefetchPipelineStateX": "NO PC COUNTERPART (prefetch PSO console; proposal: no-op)",
    "Write32BitValueBottomOfPipe2X": "WriteBufferImmediate (PC ID3D12GraphicsCommandList2 idx 0) when Count=1; otherwise fail hard",
    "Write64BitValueBottomOfPipe2X": "NO PC COUNTERPART (64-bit bottom-of-pipe; PC WriteBufferImmediate is 32-bit; proposal: fail hard with E_NOTIMPL)",
    "ResetX": "Reset (PC ID3D12GraphicsCommandList::Reset idx 1; XS + Flags ignored)",
    "ResourceBarrierX": "ResourceBarrier (PC ID3D12GraphicsCommandList::ResourceBarrier idx 17; Flags/pActions Xbox: BEGIN_ONLY/END_ONLY -> proposal: map to a plain ResourceBarrier, pActions filled with NONE)",
    "SetShaderScratchSpaceX": "NO PC COUNTERPART (shader scratch space console; proposal: no-op, scratch managed by the PC driver)",
    "OMSetSampleMaskX": "NO PC COUNTERPART (quad sample mask 64-bit console; PC OMSetBlendFactor is not equivalent; proposal: fail hard with E_NOTIMPL)",
    "WritePRTLODStatisticsX": "NO PC COUNTERPART (PRT LOD stats console; proposal: no-op)",
    "SetComputeShaderLaunchParametersX": "NO PC COUNTERPART (compute launch params console; proposal: no-op)",
    "AllocateFromCommandAllocatorX": "NO PC COUNTERPART (allocation from the command allocator console; PC: the allocator does not expose memory; proposal: fail hard, return NULL)",
    "RehydrateRaytracingAccelerationStructureBatchedX": "NO PC COUNTERPART (rehydrate BVH console; proposal: fail hard with E_NOTIMPL)",
}

INLINE_REDIRECT = {
    "CreateCommandList": "the inline ID3D12Device::CreateCommandList wraps D3D12XBOX_COMMAND_LIST_DESC then calls slot CreateCommandListX (official header); slot is for direct slot callers only. PC: ID3D12Device::CreateCommandList (vtable idx 12)",
    "CreateComputePipelineState": "the inline ID3D12Device::CreateComputePipelineState calls slot CreateComputePipelineStateX (official header); slot is for direct slot callers only. PC: ID3D12Device::CreateComputePipelineState (vtable idx 11)",
    "CopyTextureRegion": "the inline ID3D12GraphicsCommandList::CopyTextureRegion calls slot CopyTextureRegionX (official header); slot is for direct slot callers only. PC: ID3D12GraphicsCommandList::CopyTextureRegion (vtable idx 16)",
    "CopyResource": "the inline ID3D12GraphicsCommandList::CopyResource calls slot CopyResourceX (official header); slot is for direct slot callers only. PC: ID3D12GraphicsCommandList::CopyResource (vtable idx 17)",
}

def base_name(table):
    return table.replace("_Function_Table", "")

def pc_lookup(member, kind):
    if member in INLINE_REDIRECT:
        return INLINE_REDIRECT[member]
    if member in XS_RENAMED:
        return XS_RENAMED[member]
    idx = dev_idx if kind == "D" else list_idx
    if member in idx:
        n, i = idx[member]
        return "%s::%s (PC vtable idx %d)" % (n, member, i)
    return None

def is_base(table):
    return base_name(table) in ("GraphicsUnknown", "D3D12Object", "D3D12DeviceChild", "D3D12CommandList")

out.write("# Graphics slot map: D3D12X (d3d12_xs.h) -> D3D12 PC (d3d12.h 10.0.26100)\n\n")
out.write("Generated by `kit/graphics/tools/build_slot_map.py` from `evidence/gdk/d3d12_xs.h` and the PC header "
          "`Windows Kits/10/Include/10.0.26100/um/d3d12.h` (read-only copy under vendor/victory-xmem/deps/msvc). "
          "Slot order = declaration order in the XS header (documented, not guessed). "
          "PC vtable index = IUnknown(3) + ID3D12Object(4) [+ ID3D12DeviceChild(1) + ID3D12CommandList(1) for lists] + method ordinal.\n\n")
out.write("Correction to notes.md: the real counts are Device chain **139** flat slots "
          "(own: 76+3+1+3+6+9+1+2+16+3+3+9 = 132, + GraphicsUnknown 3 + D3D12Object 4) "
          "and CommandList chain **150** (own: 98+6+1+1+11+3+17+1+3 = 141, + base 9). "
          "notes.md said 129/133; the earlier count missed 3 Device slots, 5 List1 slots and 1 List8 slot. "
          "Evidence: `struct D3D12Device_Function_Table` spans lines 22040-22523 and contains exactly 76 `(D3DAPI* X)(` declarations; "
          "`sizeof(D3D12Device11_Function_Table)` = 1112 and `sizeof(D3D12GraphicsCommandList8_Function_Table)` = 1200 from compiling the header.\n\n")
out.write("Inline redirects in the official header (the game never calls these slots through the inline method): "
          "ID3D12Device::CreateCommandList -> CreateCommandListX; ID3D12Device::CreateComputePipelineState -> CreateComputePipelineStateX; "
          "ID3D12GraphicsCommandList::CopyTextureRegion -> CopyTextureRegionX; ID3D12GraphicsCommandList::CopyResource -> CopyResourceX; "
          "ID3D12GraphicsCommandList::SetHiStencilControlX -> SetHiStencilStateX.\n\n")

rows_dev = slots["device11_flat"]
rows_list = slots["list8_flat"]

def emit(rows, kind, title):
    out.write("## %s (%d slots)\n\n" % (title, len(rows)))
    out.write("| flat | table | own | XS member | PC counterpart |\n|---|---|---|---|---|\n")
    for r in rows:
        m = r["member"]
        t = base_name(r["table"])
        if is_base(r["table"]):
            pcname = "base (same on PC): " + m
        else:
            pcname = pc_lookup(m, kind) or "NO PC COUNTERPART"
        out.write("| %d | %s | %d | %s | %s |\n" % (r["flat_index"], t, r["own_index"], m, pcname))
    out.write("\n")

emit(rows_dev, "D", "Device chain (ID3D12Device .. ID3D12Device11)")
emit(rows_list, "L", "CommandList chain (ID3D12GraphicsCommandList .. List8)")

hard_dev = [r["member"] for r in rows_dev if not is_base(r["table"]) and (pc_lookup(r["member"], "D") or "").startswith("NO PC COUNTERPART")]
hard_list = [r["member"] for r in rows_list if not is_base(r["table"]) and (pc_lookup(r["member"], "L") or "").startswith("NO PC COUNTERPART")]
nomap_dev = [r["member"] for r in rows_dev if not is_base(r["table"]) and pc_lookup(r["member"], "D") is None]
nomap_list = [r["member"] for r in rows_list if not is_base(r["table"]) and pc_lookup(r["member"], "L") is None]
out.write("## Summary\n\n")
out.write("- Device chain: %d slots; %d with a PC name counterpart; %d with NO counterpart (console-only semantics).\n" % (len(rows_dev), len(rows_dev) - len(hard_dev), len(hard_dev)))
out.write("- CommandList chain: %d slots; %d with a PC name counterpart; %d with NO counterpart.\n" % (len(rows_list), len(rows_list) - len(hard_list), len(hard_list)))
out.write("- Unmapped by name (no entry in XS_RENAMED/INLINE_REDIRECT and no PC method): device %s; list %s\n" % (nomap_dev, nomap_list))
out.write("- Device NO-counterpart slots (%d): %s\n" % (len(hard_dev), ", ".join(hard_dev)))
out.write("- List NO-counterpart slots (%d): %s\n" % (len(hard_list), ", ".join(hard_list)))
out.close()
print("device", len(rows_dev), "hard", len(hard_dev), "nomap", len(nomap_dev))
print("list", len(rows_list), "hard", len(hard_list), "nomap", len(nomap_list))
