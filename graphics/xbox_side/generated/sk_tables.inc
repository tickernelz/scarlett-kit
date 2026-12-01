#include <type_traits>
#include <string.h>
namespace {
static volatile LONG sk_stub_logged_D3D12CommandAllocator_SetAllocatorCallbackX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_BeginEvent = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_ClearPageMappingsX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_CopyPageMappingsBatchX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_CopyPageMappingsX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_CopyTileMappings = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_EnableLiveDebuggingX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_EndEvent = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_ExecuteCommandLists2X = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_GetClockCalibration = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_InsertGpuMarker = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_InsertTimingMarker = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_InvalidateGraphicsTLBX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_KickoffX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_PIXGpuBeginCapture = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_PIXGpuCaptureNextFrame = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_PIXGpuEndCapture = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_SetHDRToneMapperX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_SetMarker = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_Signal2X = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_SignalX = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_UpdateTileMappings = 0;
static volatile LONG sk_stub_logged_D3D12CommandQueue_WaitX = 0;
static volatile LONG sk_stub_logged_D3D12DescriptorHeap_GetSamplerBorderColorTableX = 0;
static volatile LONG sk_stub_logged_D3D12Device10_CreatePlacedResource2 = 0;
static volatile LONG sk_stub_logged_D3D12Device10_CreateReservedResource2 = 0;
static volatile LONG sk_stub_logged_D3D12Device11_CreateComponentPlacedResourceX2 = 0;
static volatile LONG sk_stub_logged_D3D12Device11_CreateSampler2 = 0;
static volatile LONG sk_stub_logged_D3D12Device11_EnableLiveDebuggingX = 0;
static volatile LONG sk_stub_logged_D3D12Device11_IsLiveDebugServerActiveX = 0;
static volatile LONG sk_stub_logged_D3D12Device11_QueryBVHStatsCPUX = 0;
static volatile LONG sk_stub_logged_D3D12Device11_RehydrateRaytracingAccelerationStructureX = 0;
static volatile LONG sk_stub_logged_D3D12Device11_ReportGpuHaltX = 0;
static volatile LONG sk_stub_logged_D3D12Device11_ValidateAccelerationStructureBuildDescCrc32X = 0;
static volatile LONG sk_stub_logged_D3D12Device1_CreatePipelineLibrary = 0;
static volatile LONG sk_stub_logged_D3D12Device1_SetEventOnMultipleFenceCompletion = 0;
static volatile LONG sk_stub_logged_D3D12Device1_SetResidencyPriority = 0;
static volatile LONG sk_stub_logged_D3D12Device2_CreatePipelineState = 0;
static volatile LONG sk_stub_logged_D3D12Device3_EnqueueMakeResident = 0;
static volatile LONG sk_stub_logged_D3D12Device3_OpenExistingHeapFromFileMapping = 0;
static volatile LONG sk_stub_logged_D3D12Device4_CreateCommandList1 = 0;
static volatile LONG sk_stub_logged_D3D12Device4_CreateCommittedResource1 = 0;
static volatile LONG sk_stub_logged_D3D12Device4_CreateHeap1 = 0;
static volatile LONG sk_stub_logged_D3D12Device4_CreateProtectedResourceSession = 0;
static volatile LONG sk_stub_logged_D3D12Device4_CreateReservedResource1 = 0;
static volatile LONG sk_stub_logged_D3D12Device4_GetResourceAllocationInfo1 = 0;
static volatile LONG sk_stub_logged_D3D12Device5_CheckDriverMatchingIdentifier = 0;
static volatile LONG sk_stub_logged_D3D12Device5_CreateLifetimeTracker = 0;
static volatile LONG sk_stub_logged_D3D12Device5_CreateMetaCommand = 0;
static volatile LONG sk_stub_logged_D3D12Device5_CreateStateObject = 0;
static volatile LONG sk_stub_logged_D3D12Device5_EnumerateMetaCommandParameters = 0;
static volatile LONG sk_stub_logged_D3D12Device5_EnumerateMetaCommands = 0;
static volatile LONG sk_stub_logged_D3D12Device5_GetRaytracingAccelerationStructurePrebuildInfo = 0;
static volatile LONG sk_stub_logged_D3D12Device5_RemoveDevice = 0;
static volatile LONG sk_stub_logged_D3D12Device5_StoreDXRStateObjectDescX_DeprecatedUnused = 0;
static volatile LONG sk_stub_logged_D3D12Device6_SetBackgroundProcessingMode = 0;
static volatile LONG sk_stub_logged_D3D12Device7_AddToStateObject = 0;
static volatile LONG sk_stub_logged_D3D12Device7_CreateProtectedResourceSession1 = 0;
static volatile LONG sk_stub_logged_D3D12Device8_AddBlobToGpuHangDumpX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_CreateCommittedResource2 = 0;
static volatile LONG sk_stub_logged_D3D12Device8_CreateMinMipShaderResourceViewX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_CreatePlacedResource1 = 0;
static volatile LONG sk_stub_logged_D3D12Device8_CreateSamplerFeedbackUnorderedAccessViewX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_DeserializeStateObjectX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_GetCopyableFootprints1 = 0;
static volatile LONG sk_stub_logged_D3D12Device8_GetRaytracingAccelerationStructurePrebuildInfoX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_GetResourceAllocationInfo2 = 0;
static volatile LONG sk_stub_logged_D3D12Device8_GetShaderResourceViewPRTLODIndexX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_RegisterPagePool2X = 0;
static volatile LONG sk_stub_logged_D3D12Device8_SerializeStateObjectX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_SetCompileTimeShaderPdbPathX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_SetShaderRecompileCallbackX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_SetShaderResourceViewPRTLODIndexX = 0;
static volatile LONG sk_stub_logged_D3D12Device8_XboxReserved1 = 0;
static volatile LONG sk_stub_logged_D3D12Device9_CreateCommandQueue1 = 0;
static volatile LONG sk_stub_logged_D3D12Device9_CreateShaderCacheSession = 0;
static volatile LONG sk_stub_logged_D3D12Device9_ShaderCacheControl = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateComponentPlacedResourceX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateComponentPlacedResourceX1 = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateCounterSetX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateDerivedComputePipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateDerivedGraphicsPipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreatePlacedShaderResourceViewX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreatePlacedUnorderedAccessViewX = 0;
static volatile LONG sk_stub_logged_D3D12Device_CreateSharedHandle = 0;
static volatile LONG sk_stub_logged_D3D12Device_DeserializeComputePipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_DeserializeGraphicsPipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_EnableManualGraphicsTLBInvalidationX = 0;
static volatile LONG sk_stub_logged_D3D12Device_Evict = 0;
static volatile LONG sk_stub_logged_D3D12Device_GetDebugFlagsX = 0;
static volatile LONG sk_stub_logged_D3D12Device_GetDefaultMSAAParametersX = 0;
static volatile LONG sk_stub_logged_D3D12Device_GetGpuHardwareConfigurationX = 0;
static volatile LONG sk_stub_logged_D3D12Device_GetResourceTiling = 0;
static volatile LONG sk_stub_logged_D3D12Device_MakeResident = 0;
static volatile LONG sk_stub_logged_D3D12Device_OpenSharedHandle = 0;
static volatile LONG sk_stub_logged_D3D12Device_OpenSharedHandleByName = 0;
static volatile LONG sk_stub_logged_D3D12Device_RegisterCustomFenceLocationX = 0;
static volatile LONG sk_stub_logged_D3D12Device_ReportGpuHangX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SerializeComputePipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SerializeGraphicsPipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetDebugCallbackX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetDebugErrorFilterX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetDebugFlagsX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetDriverHintX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetGpuMemoryPriorityX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetHangCallbacksX = 0;
static volatile LONG sk_stub_logged_D3D12Device_SetStablePowerState = 0;
static volatile LONG sk_stub_logged_D3D12Device_UnregisterCustomFenceLocationX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_AtomicCopyBufferUINT = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_AtomicCopyBufferUINT64 = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_OMSetDepthBounds = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_ResolveSubresourceRegion = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_SetSamplePositions = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList1_SetViewInstanceMask = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList3_SetProtectedResourceSession = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_BeginRenderPass = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructureFromCanonicalBVH = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_CopyRaytracingAccelerationStructure = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_CpuValidateResultX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_DispatchRays = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_EmitRaytracingAccelerationStructurePostbuildInfo = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_EndRenderPass = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_ExecuteMetaCommand = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_InitializeMetaCommand = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList4_SetPipelineState1 = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRate = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRateImage = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRateX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatched2X = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatchedX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_DispatchMesh = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_DispatchRaysX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_EnableLiveDebuggingX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_OMSetSampleMaskX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_PrefetchMemoryX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_PrefetchPipelineStateX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_SetComputeShaderLaunchParametersX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_SetShaderScratchSpaceX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_Write32BitValueBottomOfPipe2X = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_Write64BitValueBottomOfPipe2X = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList6_WritePRTLODStatisticsX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList7_Barrier = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList8_AllocateFromCommandAllocatorX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList8_OMSetFrontAndBackStencilRef = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList8_RehydrateRaytracingAccelerationStructureBatchedX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_CloseBundleX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_CopyMemoryToMemoryX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_CopyTiles = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_DeferredPrimitiveBreakBatchX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Deprecated_AdvancePredicationX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Deprecated_SetPredicationBufferX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_DrawIndexedX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_DriverHintX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_ExecuteCommandListsX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_ExecuteIndirectBundleX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith128BitValueX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith32BitValueX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith64BitValueX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_FlushPipelineX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_GetExecutionCommandSizeX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_InsertGpuMarker = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_InsertTimingMarker = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_KickoffX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_NopX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_RSSetDepthBiasX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_RSSetMSAAParametersX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_ReadGDSX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SampleCountersX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetComputeShaderLimitsX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetDeferredPrimitiveBatchBinningX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetGraphicsShaderLimitsX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetHiStencilControlX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetHiStencilStateX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetOcclusionQueryControlX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetPerfectOcclusionQueriesX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetPixelShaderDepthForceZOrderX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetResourceCompressionStateX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_SetupOrderedAppendCounterX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_StartCountersX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_StopCountersX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Wait32BitValueX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Wait64BitValueX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueBottomOfPipeX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueBottomOfShaderX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueTopOfPipeX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Write64BitValueBottomOfPipeX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_Write64BitValueTopOfPipeX = 0;
static volatile LONG sk_stub_logged_D3D12GraphicsCommandList_WriteGDSX = 0;
static volatile LONG sk_stub_logged_D3D12PipelineState_GetComputeDesc = 0;
static volatile LONG sk_stub_logged_D3D12PipelineState_GetGraphicsDesc = 0;
static volatile LONG sk_stub_logged_D3D12PipelineState_GetInformationX = 0;
static volatile LONG sk_stub_logged_D3D12PipelineState_PatchShadersX = 0;
static volatile LONG sk_stub_logged_D3D12PipelineState_SetOptionX = 0;
static volatile LONG sk_stub_logged_D3D12Resource_GetHeapProperties = 0;
static volatile LONG sk_stub_logged_D3D12Resource_GetPlacementDescX = 0;
static volatile LONG sk_stub_logged_D3D12Resource_GetValidationFlagsX = 0;
static volatile LONG sk_stub_logged_D3D12Resource_SetValidationFlagsX = 0;
static void D3DAPI sk_stub_D3D12CommandAllocator_SetAllocatorCallbackX(ID3D12CommandAllocator* pAllocator, D3D12XBOX_COMMAND_ALLOCATOR_CALLBACK pCallback, UINT64 Context) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandAllocator_SetAllocatorCallbackX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandAllocator.SetAllocatorCallbackX (slot 9, offset 0x48)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12CommandQueue_BeginEvent(ID3D12CommandQueue* pQueue, UINT Metadata, const void* pData, UINT Size) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_BeginEvent, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.BeginEvent (slot 12, offset 0x60)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_ClearPageMappingsX(ID3D12CommandQueue* pQueue, D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT PageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_ClearPageMappingsX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.ClearPageMappingsX (slot 30, offset 0xf0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_CopyPageMappingsBatchX(ID3D12CommandQueue* pQueue, UINT BatchCount, const D3D12XBOX_PAGE_MAPPING_BATCH* pBatches, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress, UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_CopyPageMappingsBatchX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.CopyPageMappingsBatchX (slot 31, offset 0xf8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_CopyPageMappingsX(ID3D12CommandQueue* pQueue, D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT RangeCount, const D3D12XBOX_PAGE_MAPPING_RANGE* pRanges, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress, UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_CopyPageMappingsX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.CopyPageMappingsX (slot 29, offset 0xe8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12CommandQueue_CopyTileMappings(ID3D12CommandQueue* pQueue, ID3D12Resource* pDstResource, const D3D12_TILED_RESOURCE_COORDINATE* pDstRegionStartCoordinate, ID3D12Resource* pSrcResource, const D3D12_TILED_RESOURCE_COORDINATE* pSrcRegionStartCoordinate, const D3D12_TILE_REGION_SIZE* pRegionSize, D3D12_TILE_MAPPING_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_CopyTileMappings, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.CopyTileMappings (slot 9, offset 0x48)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_EnableLiveDebuggingX(ID3D12CommandQueue* pQueue, D3D12XBOX_LIVE_DEBUGGING_PARAMETERS* pDebugParams) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_EnableLiveDebuggingX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.EnableLiveDebuggingX (slot 36, offset 0x120) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12CommandQueue_EndEvent(ID3D12CommandQueue* pQueue) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_EndEvent, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.EndEvent (slot 13, offset 0x68)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12CommandQueue_ExecuteCommandLists2X(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, D3D12XBOX_FRAME_PIPELINE_TOKEN Token, D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_ExecuteCommandLists2X, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.ExecuteCommandLists2X (slot 35, offset 0x118)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_GetClockCalibration(ID3D12CommandQueue* pQueue, UINT64* pGpuTimestamp, UINT64* pCpuTimestamp) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_GetClockCalibration, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.GetClockCalibration (slot 19, offset 0x98) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12CommandQueue_InsertGpuMarker(ID3D12CommandQueue* pQueue, UINT8 opcode, const void* pData, UINT Size) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_InsertGpuMarker, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.InsertGpuMarker (slot 14, offset 0x70)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12CommandQueue_InsertTimingMarker(ID3D12CommandQueue* pQueue, UINT8 opcode) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_InsertTimingMarker, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.InsertTimingMarker (slot 15, offset 0x78)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12CommandQueue_InvalidateGraphicsTLBX(ID3D12CommandQueue* pQueue) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_InvalidateGraphicsTLBX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.InvalidateGraphicsTLBX (slot 26, offset 0xd0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12CommandQueue_KickoffX(ID3D12CommandQueue* pQueue) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_KickoffX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.KickoffX (slot 27, offset 0xd8)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_PIXGpuBeginCapture(ID3D12CommandQueue* pQueue, UINT Flags, LPCWSTR lpOutputFileName) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_PIXGpuBeginCapture, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.PIXGpuBeginCapture (slot 21, offset 0xa8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_PIXGpuCaptureNextFrame(ID3D12CommandQueue* pQueue, UINT Flags, LPCWSTR lpOutputFileName) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_PIXGpuCaptureNextFrame, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.PIXGpuCaptureNextFrame (slot 20, offset 0xa0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_PIXGpuEndCapture(ID3D12CommandQueue* pQueue) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_PIXGpuEndCapture, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.PIXGpuEndCapture (slot 22, offset 0xb0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_SetHDRToneMapperX(ID3D12CommandQueue* pQueue, ID3D12Resource* pHDRToneMapper) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_SetHDRToneMapperX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.SetHDRToneMapperX (slot 33, offset 0x108) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12CommandQueue_SetMarker(ID3D12CommandQueue* pQueue, UINT Metadata, const void* pData, UINT Size) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_SetMarker, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.SetMarker (slot 11, offset 0x58)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_Signal2X(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value, D3D12XBOX_SYNC_PARAMS* pSyncBottomOfPipeParams, D3D12XBOX_SYNC_PARAMS* pSyncTopOfPipeParams) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_Signal2X, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.Signal2X (slot 34, offset 0x110) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_SignalX(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value, D3D12XBOX_FLUSH FlushFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_SignalX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.SignalX (slot 25, offset 0xc8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12CommandQueue_UpdateTileMappings(ID3D12CommandQueue* pQueue, ID3D12Resource* pResource, UINT NumResourceRegions, const D3D12_TILED_RESOURCE_COORDINATE* pResourceRegionStartCoordinates, const D3D12_TILE_REGION_SIZE* pResourceRegionSizes, ID3D12Heap* pHeap, UINT NumRanges, const D3D12_TILE_RANGE_FLAGS* pRangeFlags, const UINT* pHeapRangeStartOffsets, const UINT* pRangeTileCounts, D3D12_TILE_MAPPING_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_UpdateTileMappings, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12CommandQueue.UpdateTileMappings (slot 8, offset 0x40)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12CommandQueue_WaitX(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value, D3D12XBOX_SYNC_PARAMS* pSyncTopOfPipeParams) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12CommandQueue_WaitX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12CommandQueue.WaitX (slot 37, offset 0x128) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static D3D12XBOX_SAMPLER_DESCRIPTOR_HEAP_BCT_HANDLE D3DAPI sk_stub_D3D12DescriptorHeap_GetSamplerBorderColorTableX(ID3D12DescriptorHeap* pHeap) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12DescriptorHeap_GetSamplerBorderColorTableX, 1, 0) == 0)
        sk_stub_enter("D3D12DescriptorHeap.GetSamplerBorderColorTableX (slot 11, offset 0x58)", sizeof(D3D12XBOX_SAMPLER_DESCRIPTOR_HEAP_BCT_HANDLE) <= 8 && std::is_trivially_copyable<D3D12XBOX_SAMPLER_DESCRIPTOR_HEAP_BCT_HANDLE>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12XBOX_SAMPLER_DESCRIPTOR_HEAP_BCT_HANDLE>();
}

static HRESULT D3DAPI sk_stub_D3D12Device10_CreatePlacedResource2(ID3D12Device10* pDevice, ID3D12Heap* pHeap, UINT64 HeapOffset, const D3D12_RESOURCE_DESC1* pDesc, D3D12_BARRIER_LAYOUT InitialLayout, const D3D12_CLEAR_VALUE* pOptimizedClearValue, UINT32 NumCastableFormats, DXGI_FORMAT* pCastableFormats, const IID& riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device10_CreatePlacedResource2, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device10.CreatePlacedResource2 (slot 128, offset 0x400) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device10_CreateReservedResource2(ID3D12Device10* pDevice, const D3D12_RESOURCE_DESC* pDesc, D3D12_BARRIER_LAYOUT InitialLayout, const D3D12_CLEAR_VALUE* pOptimizedClearValue, ID3D12ProtectedResourceSession* pProtectedSession, UINT32 NumCastableFormats, DXGI_FORMAT* pCastableFormats, const IID& riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device10_CreateReservedResource2, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device10.CreateReservedResource2 (slot 129, offset 0x408) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device11_CreateComponentPlacedResourceX2(ID3D12Device11* pDevice, const D3D12XBOX_COMPONENT_PLACED_ADDRESSES* pComponentLocations, const D3D12_RESOURCE_DESC1* pDesc, D3D12_BARRIER_LAYOUT InitialLayout, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_CreateComponentPlacedResourceX2, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device11.CreateComponentPlacedResourceX2 (slot 134, offset 0x430) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device11_CreateSampler2(ID3D12Device11* pDevice, const D3D12_SAMPLER_DESC2* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_CreateSampler2, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device11.CreateSampler2 (slot 130, offset 0x410)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device11_EnableLiveDebuggingX(ID3D12Device11* pDevice, D3D12XBOX_LIVE_DEBUGGING_GLOBAL_PARAMETERS* pDebugParams) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_EnableLiveDebuggingX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device11.EnableLiveDebuggingX (slot 131, offset 0x418) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static BOOL D3DAPI sk_stub_D3D12Device11_IsLiveDebugServerActiveX(ID3D12Device11* pDevice) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_IsLiveDebugServerActiveX, 1, 0) == 0)
        sk_stub_enter("D3D12Device11.IsLiveDebugServerActiveX (slot 135, offset 0x438)", sizeof(BOOL) <= 8 && std::is_trivially_copyable<BOOL>::value, __builtin_return_address(0));
    return sk_stub_value<BOOL>();
}

static HRESULT D3DAPI sk_stub_D3D12Device11_QueryBVHStatsCPUX(ID3D12Device11* pDevice, const void* pBlasHeaderAddressCPU, D3D12XBOX_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_OFFLINE_STATISTICS_DESC* pResultStatisticsDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_QueryBVHStatsCPUX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device11.QueryBVHStatsCPUX (slot 138, offset 0x450) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device11_RehydrateRaytracingAccelerationStructureX(ID3D12Device11* pDevice, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_RehydrateRaytracingAccelerationStructureX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device11.RehydrateRaytracingAccelerationStructureX (slot 136, offset 0x440) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device11_ReportGpuHaltX(ID3D12Device11* pDevice, D3D12XBOX_REPORT_GPU_HALT_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_ReportGpuHaltX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device11.ReportGpuHaltX (slot 132, offset 0x420)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device11_ValidateAccelerationStructureBuildDescCrc32X(ID3D12Device11* pDevice, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device11_ValidateAccelerationStructureBuildDescCrc32X, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device11.ValidateAccelerationStructureBuildDescCrc32X (slot 137, offset 0x448) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device1_CreatePipelineLibrary(ID3D12Device1* pDevice1, const void* pLibraryBlob, SIZE_T BlobLength, REFIID riid, void** ppPipelineLibrary) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device1_CreatePipelineLibrary, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device1.CreatePipelineLibrary (slot 83, offset 0x298) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device1_SetEventOnMultipleFenceCompletion(ID3D12Device1* pDevice1, ID3D12Fence* const* ppFences, const UINT64* pFenceValues, UINT NumFences, D3D12_MULTIPLE_FENCE_WAIT_FLAGS Flags, HANDLE hEvent) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device1_SetEventOnMultipleFenceCompletion, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device1.SetEventOnMultipleFenceCompletion (slot 84, offset 0x2a0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device1_SetResidencyPriority(ID3D12Device1* pDevice1, UINT NumObjects, ID3D12Pageable* const* ppObjects, const D3D12_RESIDENCY_PRIORITY* pPriorities) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device1_SetResidencyPriority, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device1.SetResidencyPriority (slot 85, offset 0x2a8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device2_CreatePipelineState(ID3D12Device2* pDevice2, const D3D12_PIPELINE_STATE_STREAM_DESC* pDesc, REFIID riid, void** ppPipelineState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device2_CreatePipelineState, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device2.CreatePipelineState (slot 86, offset 0x2b0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device3_EnqueueMakeResident(ID3D12Device3* pDevice3, D3D12_RESIDENCY_FLAGS Flags, UINT NumObjects, ID3D12Pageable*const* ppObjects, ID3D12Fence* pFenceToSignal, UINT64 FenceValueToSignal) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device3_EnqueueMakeResident, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device3.EnqueueMakeResident (slot 89, offset 0x2c8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device3_OpenExistingHeapFromFileMapping(ID3D12Device3* pDevice3, HANDLE hFileMapping, REFIID riid, void** ppvHeap) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device3_OpenExistingHeapFromFileMapping, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device3.OpenExistingHeapFromFileMapping (slot 88, offset 0x2c0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device4_CreateCommandList1(ID3D12Device4* pDevice4, UINT nodeMask, D3D12_COMMAND_LIST_TYPE type, D3D12_COMMAND_LIST_FLAGS flags, REFIID riid, void** ppCommandList) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_CreateCommandList1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device4.CreateCommandList1 (slot 90, offset 0x2d0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device4_CreateCommittedResource1(ID3D12Device4* pDevice4, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialResourceState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, ID3D12ProtectedResourceSession* pProtectedSession, REFIID riidResource, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_CreateCommittedResource1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device4.CreateCommittedResource1 (slot 92, offset 0x2e0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device4_CreateHeap1(ID3D12Device4* pDevice4, const D3D12_HEAP_DESC* pDesc, ID3D12ProtectedResourceSession* pProtectedSession, REFIID riid, void** ppvHeap) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_CreateHeap1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device4.CreateHeap1 (slot 93, offset 0x2e8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device4_CreateProtectedResourceSession(ID3D12Device4* pDevice4, const D3D12_PROTECTED_RESOURCE_SESSION_DESC* pDesc, REFIID riid, void** ppSession) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_CreateProtectedResourceSession, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device4.CreateProtectedResourceSession (slot 91, offset 0x2d8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device4_CreateReservedResource1(ID3D12Device4* pDevice4, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, ID3D12ProtectedResourceSession* pProtectedSession, REFIID riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_CreateReservedResource1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device4.CreateReservedResource1 (slot 94, offset 0x2f0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_stub_D3D12Device4_GetResourceAllocationInfo1(ID3D12Device4* pDevice4, UINT visibleMask, UINT numResourceDescs, const D3D12_RESOURCE_DESC* pResourceDescs, D3D12_RESOURCE_ALLOCATION_INFO1* pResourceAllocationInfo1) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device4_GetResourceAllocationInfo1, 1, 0) == 0)
        sk_stub_enter("D3D12Device4.GetResourceAllocationInfo1 (slot 95, offset 0x2f8)", sizeof(D3D12_RESOURCE_ALLOCATION_INFO) <= 8 && std::is_trivially_copyable<D3D12_RESOURCE_ALLOCATION_INFO>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12_RESOURCE_ALLOCATION_INFO>();
}

static D3D12_DRIVER_MATCHING_IDENTIFIER_STATUS D3DAPI sk_stub_D3D12Device5_CheckDriverMatchingIdentifier(ID3D12Device5* pDevice5, D3D12_SERIALIZED_DATA_TYPE SerializedDataType, const D3D12_SERIALIZED_DATA_DRIVER_MATCHING_IDENTIFIER* pIdentifierToCheck) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_CheckDriverMatchingIdentifier, 1, 0) == 0)
        sk_stub_enter("D3D12Device5.CheckDriverMatchingIdentifier (slot 103, offset 0x338)", sizeof(D3D12_DRIVER_MATCHING_IDENTIFIER_STATUS) <= 8 && std::is_trivially_copyable<D3D12_DRIVER_MATCHING_IDENTIFIER_STATUS>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12_DRIVER_MATCHING_IDENTIFIER_STATUS>();
}

static HRESULT D3DAPI sk_stub_D3D12Device5_CreateLifetimeTracker(ID3D12Device5* pDevice5, ID3D12LifetimeOwner* pOwner, REFIID riid, void** ppvTracker) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_CreateLifetimeTracker, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.CreateLifetimeTracker (slot 96, offset 0x300) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device5_CreateMetaCommand(ID3D12Device5* pDevice5, REFGUID CommandId, UINT NodeMask, const void* pCreationParametersData, SIZE_T CreationParametersDataSizeInBytes, REFIID riid, void** ppMetaCommand) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_CreateMetaCommand, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.CreateMetaCommand (slot 100, offset 0x320) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device5_CreateStateObject(ID3D12Device5* pDevice5, const D3D12_STATE_OBJECT_DESC* pDesc, REFIID riid, void** ppStateObject) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_CreateStateObject, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.CreateStateObject (slot 101, offset 0x328) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device5_EnumerateMetaCommandParameters(ID3D12Device5* pDevice5, REFGUID CommandId, D3D12_META_COMMAND_PARAMETER_STAGE Stage, UINT* pTotalStructureSizeInBytes, UINT* pParameterCount, D3D12_META_COMMAND_PARAMETER_DESC* pParameterDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_EnumerateMetaCommandParameters, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.EnumerateMetaCommandParameters (slot 99, offset 0x318) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device5_EnumerateMetaCommands(ID3D12Device5* pDevice5, UINT* pNumMetaCommands, D3D12_META_COMMAND_DESC* pDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_EnumerateMetaCommands, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.EnumerateMetaCommands (slot 98, offset 0x310) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device5_GetRaytracingAccelerationStructurePrebuildInfo(ID3D12Device5* pDevice5, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* pDesc, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* pInfo) {
    sk_stub_getter_unimplemented("D3D12Device5.GetRaytracingAccelerationStructurePrebuildInfo (slot 102, offset 0x330)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device5_RemoveDevice(ID3D12Device5* pDevice5) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_RemoveDevice, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device5.RemoveDevice (slot 97, offset 0x308)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device5_StoreDXRStateObjectDescX_DeprecatedUnused(ID3D12Device5*, const void*, void*) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device5_StoreDXRStateObjectDescX_DeprecatedUnused, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device5.StoreDXRStateObjectDescX_DeprecatedUnused (slot 104, offset 0x340) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device6_SetBackgroundProcessingMode(ID3D12Device6* pDevice, D3D12_BACKGROUND_PROCESSING_MODE Mode, D3D12_MEASUREMENTS_ACTION MeasurementsAction, HANDLE hEventToSignalUponCompletion, BOOL* pbFurtherMeasurementsDesired) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device6_SetBackgroundProcessingMode, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device6.SetBackgroundProcessingMode (slot 105, offset 0x348) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device7_AddToStateObject(ID3D12Device7* pDevice, const D3D12_STATE_OBJECT_DESC* pAddition, ID3D12StateObject* pStateObjectToGrowFrom, REFIID riid, void** ppNewStateObject) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device7_AddToStateObject, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device7.AddToStateObject (slot 106, offset 0x350) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device7_CreateProtectedResourceSession1(ID3D12Device7* pDevice, const D3D12_PROTECTED_RESOURCE_SESSION_DESC1* pDesc, REFIID riid, void** ppSession) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device7_CreateProtectedResourceSession1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device7.CreateProtectedResourceSession1 (slot 107, offset 0x358) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device8_AddBlobToGpuHangDumpX(ID3D12Device8* pDevice8, D3D12_GPU_VIRTUAL_ADDRESS Address, UINT SizeBytes, UINT64 Metadata) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_AddBlobToGpuHangDumpX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.AddBlobToGpuHangDumpX (slot 119, offset 0x3b8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device8_CreateCommittedResource2(ID3D12Device8* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC1* pDesc, D3D12_RESOURCE_STATES InitialResourceState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, ID3D12ProtectedResourceSession* pProtectedSession, REFIID riidResource, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_CreateCommittedResource2, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.CreateCommittedResource2 (slot 109, offset 0x368) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device8_CreateMinMipShaderResourceViewX(ID3D12Device8* pDevice, ID3D12Resource* pTargetedResource, const D3D12_RESOURCE_DESC* pTargetedResourceDesc, ID3D12Resource* pMinMipResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_CreateMinMipShaderResourceViewX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device8.CreateMinMipShaderResourceViewX (slot 113, offset 0x388)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device8_CreatePlacedResource1(ID3D12Device8* pDevice, ID3D12Heap* pHeap, UINT64 HeapOffset, const D3D12_RESOURCE_DESC1* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_CreatePlacedResource1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.CreatePlacedResource1 (slot 110, offset 0x370) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device8_CreateSamplerFeedbackUnorderedAccessViewX(ID3D12Device8* pDevice, ID3D12Resource* pTargetedResource, ID3D12Resource* pFeedbackResource, const D3D12_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_CreateSamplerFeedbackUnorderedAccessViewX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device8.CreateSamplerFeedbackUnorderedAccessViewX (slot 111, offset 0x378)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device8_DeserializeStateObjectX(ID3D12Device8* pDevice, const void* pSourceData, UINT sourceDataSize, ID3D12RootSignature* pRootSignature, UINT Flags, REFIID riid, void** ppStateObjectFromSerialized) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_DeserializeStateObjectX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.DeserializeStateObjectX (slot 115, offset 0x398) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device8_GetCopyableFootprints1(ID3D12Device8* pDevice, const D3D12_RESOURCE_DESC1* pResourceDesc, UINT FirstSubresource, UINT NumSubresources, UINT64 BaseOffset, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* pLayouts, UINT* pNumRows, UINT64* pRowSizeInBytes, UINT64* pTotalBytes) {
    sk_stub_getter_unimplemented("D3D12Device8.GetCopyableFootprints1 (slot 112, offset 0x380)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device8_GetRaytracingAccelerationStructurePrebuildInfoX(ID3D12Device8* pDevice8, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* pInputs, const D3D12XBOX_XDXR_STREAM_DESC* pExtraOptions, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* pInfo) {
    sk_stub_getter_unimplemented("D3D12Device8.GetRaytracingAccelerationStructurePrebuildInfoX (slot 116, offset 0x3a0)", __builtin_return_address(0));
}

static D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_stub_D3D12Device8_GetResourceAllocationInfo2(ID3D12Device8* pDevice, UINT visibleMask, UINT numResourceDescs, const D3D12_RESOURCE_DESC1* pResourceDescs, D3D12_RESOURCE_ALLOCATION_INFO1* pResourceAllocationInfo1) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_GetResourceAllocationInfo2, 1, 0) == 0)
        sk_stub_enter("D3D12Device8.GetResourceAllocationInfo2 (slot 108, offset 0x360)", sizeof(D3D12_RESOURCE_ALLOCATION_INFO) <= 8 && std::is_trivially_copyable<D3D12_RESOURCE_ALLOCATION_INFO>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12_RESOURCE_ALLOCATION_INFO>();
}

static UINT D3DAPI sk_stub_D3D12Device8_GetShaderResourceViewPRTLODIndexX(ID3D12Device8* pDevice8, D3D12_CPU_DESCRIPTOR_HANDLE Descriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_GetShaderResourceViewPRTLODIndexX, 1, 0) == 0)
        sk_stub_enter("D3D12Device8.GetShaderResourceViewPRTLODIndexX (slot 117, offset 0x3a8)", sizeof(UINT) <= 8 && std::is_trivially_copyable<UINT>::value, __builtin_return_address(0));
    return sk_stub_value<UINT>();
}

static HRESULT D3DAPI sk_stub_D3D12Device8_RegisterPagePool2X(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS PagePoolAddress, UINT PagePoolPageCount, D3D12XBOX_REGISTER_PAGE_POOL_FLAGS Flags, HANDLE* pPagePoolHandle) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_RegisterPagePool2X, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.RegisterPagePool2X (slot 120, offset 0x3c0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device8_SerializeStateObjectX(ID3D12Device8* pDevice, ID3D12StateObject* pStateObjectToSerialize, UINT Flags, IXDXRBlob** ppOutput) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_SerializeStateObjectX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.SerializeStateObjectX (slot 114, offset 0x390) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device8_SetCompileTimeShaderPdbPathX(ID3D12Device8* pDevice, const wchar_t* pShaderPdbPath) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_SetCompileTimeShaderPdbPathX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device8.SetCompileTimeShaderPdbPathX (slot 122, offset 0x3d0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device8_SetShaderRecompileCallbackX(ID3D12Device8* pDevice, D3D12XBOX_SHADER_RECOMPILE_CALLBACK pRecompileCallback) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_SetShaderRecompileCallbackX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device8.SetShaderRecompileCallbackX (slot 121, offset 0x3c8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device8_SetShaderResourceViewPRTLODIndexX(ID3D12Device8* pDevice8, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor, UINT Index) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_SetShaderResourceViewPRTLODIndexX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device8.SetShaderResourceViewPRTLODIndexX (slot 118, offset 0x3b0)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device8_XboxReserved1(ID3D12Device8* pDevice, D3D12XBOX_RESERVED1 Argument1) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device8_XboxReserved1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device8.XboxReserved1 (slot 123, offset 0x3d8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device9_CreateCommandQueue1(ID3D12Device9* pDevice, const D3D12_COMMAND_QUEUE_DESC* pDesc, const IID& CreatorID, const IID& riid, void** ppCommandQueue) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device9_CreateCommandQueue1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device9.CreateCommandQueue1 (slot 124, offset 0x3e0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device9_CreateShaderCacheSession(ID3D12Device9* pDevice, const D3D12_SHADER_CACHE_SESSION_DESC* pDesc, const IID& riid, void** ppvSession) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device9_CreateShaderCacheSession, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device9.CreateShaderCacheSession (slot 125, offset 0x3e8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device9_ShaderCacheControl(ID3D12Device9* pDevice, D3D12_SHADER_CACHE_KIND_FLAGS Kinds, D3D12_SHADER_CACHE_CONTROL_FLAGS Control) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device9_ShaderCacheControl, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device9.ShaderCacheControl (slot 126, offset 0x3f0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateComponentPlacedResourceX(ID3D12Device* pDevice, const D3D12XBOX_COMPONENT_PLACED_ADDRESSES* pComponentLocations, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateComponentPlacedResourceX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateComponentPlacedResourceX (slot 45, offset 0x168) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateComponentPlacedResourceX1(ID3D12Device* pDevice, const D3D12XBOX_COMPONENT_PLACED_ADDRESSES* pComponentLocations, const D3D12XBOX_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateComponentPlacedResourceX1, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateComponentPlacedResourceX1 (slot 77, offset 0x268) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateCounterSetX(ID3D12Device* pDevice, const D3D12XBOX_COUNTER_SET_DESC* pCounterSetDesc, REFIID riid, void** ppCounterSet) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateCounterSetX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateCounterSetX (slot 82, offset 0x290) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateDerivedComputePipelineStateX(ID3D12Device* pDevice, ID3D12PipelineState* pSrcPipelineState, UINT NumDescs, const D3D12XBOX_DERIVED_COMPUTE_STATE_DESC* pDescs, REFIID riid, void** ppDerivedPipelineState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateDerivedComputePipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateDerivedComputePipelineStateX (slot 63, offset 0x1f8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateDerivedGraphicsPipelineStateX(ID3D12Device* pDevice, ID3D12PipelineState* pSrcPipelineState, UINT NumDescs, const D3D12XBOX_DERIVED_GRAPHICS_STATE_DESC* pDescs, REFIID riid, void** ppDerivedPipelineState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateDerivedGraphicsPipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateDerivedGraphicsPipelineStateX (slot 55, offset 0x1b8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_CreatePlacedShaderResourceViewX(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12XBOX_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreatePlacedShaderResourceViewX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.CreatePlacedShaderResourceViewX (slot 46, offset 0x170)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device_CreatePlacedUnorderedAccessViewX(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreatePlacedUnorderedAccessViewX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.CreatePlacedUnorderedAccessViewX (slot 47, offset 0x178)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_CreateSharedHandle(ID3D12Device* pDevice, ID3D12DeviceChild* pObject, const SECURITY_ATTRIBUTES* pAttributes, DWORD Access, LPCWSTR Name, HANDLE* pHandle) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_CreateSharedHandle, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.CreateSharedHandle (slot 31, offset 0xf8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_DeserializeComputePipelineStateX(ID3D12Device* pDevice, const D3D12XBOX_DESERIALIZE_COMPUTE_PIPELINE_STATE* pDeserializeState, REFIID riid, void** ppPipelineState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_DeserializeComputePipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.DeserializeComputePipelineStateX (slot 67, offset 0x218) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_DeserializeGraphicsPipelineStateX(ID3D12Device* pDevice, const D3D12XBOX_DESERIALIZE_GRAPHICS_PIPELINE_STATE* pDeserializeState, REFIID riid, void** ppPipelineState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_DeserializeGraphicsPipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.DeserializeGraphicsPipelineStateX (slot 57, offset 0x1c8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_EnableManualGraphicsTLBInvalidationX(ID3D12Device* pDevice, BOOL Enabled) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_EnableManualGraphicsTLBInvalidationX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.EnableManualGraphicsTLBInvalidationX (slot 58, offset 0x1d0)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_Evict(ID3D12Device* pDevice, UINT NumObjects, ID3D12Pageable* const* ppObjects) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_Evict, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.Evict (slot 35, offset 0x118) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static D3D12XBOX_DEBUG_FLAGS D3DAPI sk_stub_D3D12Device_GetDebugFlagsX(ID3D12Device* pDevice) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_GetDebugFlagsX, 1, 0) == 0)
        sk_stub_enter("D3D12Device.GetDebugFlagsX (slot 53, offset 0x1a8)", sizeof(D3D12XBOX_DEBUG_FLAGS) <= 8 && std::is_trivially_copyable<D3D12XBOX_DEBUG_FLAGS>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12XBOX_DEBUG_FLAGS>();
}

static HRESULT D3DAPI sk_stub_D3D12Device_GetDefaultMSAAParametersX(ID3D12Device* pDevice, const DXGI_SAMPLE_DESC* pSampleDesc, D3D12XBOX_MSAA_SAMPLE_LOCATIONS* pSampleLocations, D3D12XBOX_MSAA_CENTROID_PRIORITIES* pCentroidPriorities, D3D12XBOX_MSAA_PARAMETERS* pMSAAParameters) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_GetDefaultMSAAParametersX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.GetDefaultMSAAParametersX (slot 59, offset 0x1d8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_GetGpuHardwareConfigurationX(ID3D12Device* pDevice, D3D12XBOX_GPU_HARDWARE_CONFIGURATION* pGpuHardwareConfiguration) {
    sk_stub_getter_unimplemented("D3D12Device.GetGpuHardwareConfigurationX (slot 68, offset 0x220)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12Device_GetResourceTiling(ID3D12Device* pDevice, ID3D12Resource* pTiledResource, UINT* pNumTilesForEntireResource, D3D12_PACKED_MIP_INFO* pPackedMipDesc, D3D12_TILE_SHAPE* pStandardTileShapeForNonPackedMips, UINT* pNumSubresourceTilings, UINT FirstSubresourceTilingToGet, D3D12_SUBRESOURCE_TILING* pSubresourceTilingsForNonPackedMips) {
    sk_stub_getter_unimplemented("D3D12Device.GetResourceTiling (slot 42, offset 0x150)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_MakeResident(ID3D12Device* pDevice, UINT NumObjects, ID3D12Pageable* const* ppObjects) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_MakeResident, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.MakeResident (slot 34, offset 0x110) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_OpenSharedHandle(ID3D12Device* pDevice, HANDLE NTHandle, REFIID riid, void** ppvObj) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_OpenSharedHandle, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.OpenSharedHandle (slot 32, offset 0x100) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_OpenSharedHandleByName(ID3D12Device* pDevice, LPCWSTR Name, DWORD Access, HANDLE* pNTHandle) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_OpenSharedHandleByName, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.OpenSharedHandleByName (slot 33, offset 0x108) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static UINT32 D3DAPI sk_stub_D3D12Device_RegisterCustomFenceLocationX(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS FenceGpuAddress, LPCWSTR pName) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_RegisterCustomFenceLocationX, 1, 0) == 0)
        sk_stub_enter("D3D12Device.RegisterCustomFenceLocationX (slot 64, offset 0x200)", sizeof(UINT32) <= 8 && std::is_trivially_copyable<UINT32>::value, __builtin_return_address(0));
    return sk_stub_value<UINT32>();
}

static void D3DAPI sk_stub_D3D12Device_ReportGpuHangX(ID3D12Device* pDevice, D3D12XBOX_REPORT_GPU_HANG_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_ReportGpuHangX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.ReportGpuHangX (slot 51, offset 0x198)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_SerializeComputePipelineStateX(ID3D12Device* pDevice, ID3D12PipelineState* pPipelineState, UINT Flags, D3D12XBOX_SERIALIZE_COMPUTE_PIPELINE_STATE* pSerializeState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SerializeComputePipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.SerializeComputePipelineStateX (slot 66, offset 0x210) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Device_SerializeGraphicsPipelineStateX(ID3D12Device* pDevice, ID3D12PipelineState* pPipelineState, UINT Flags, D3D12XBOX_SERIALIZE_GRAPHICS_PIPELINE_STATE* pSerializeState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SerializeGraphicsPipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.SerializeGraphicsPipelineStateX (slot 56, offset 0x1c0) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_SetDebugCallbackX(ID3D12Device* pDevice, D3D12XBOX_DEBUG_CALLBACK pCallback, void* pUserContext) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetDebugCallbackX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.SetDebugCallbackX (slot 54, offset 0x1b0)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_SetDebugErrorFilterX(ID3D12Device* pDevice, UINT ErrorIdentifier, D3D12XBOX_DEBUG_FILTER_FLAGS FilterFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetDebugErrorFilterX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.SetDebugErrorFilterX (slot 69, offset 0x228) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_SetDebugFlagsX(ID3D12Device* pDevice, D3D12XBOX_DEBUG_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetDebugFlagsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.SetDebugFlagsX (slot 52, offset 0x1a0)", __builtin_return_address(0));
}

static UINT64 D3DAPI sk_stub_D3D12Device_SetDriverHintX(ID3D12Device* pDevice, UINT64 Feature, UINT64 Value) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetDriverHintX, 1, 0) == 0)
        sk_stub_enter("D3D12Device.SetDriverHintX (slot 49, offset 0x188)", sizeof(UINT64) <= 8 && std::is_trivially_copyable<UINT64>::value, __builtin_return_address(0));
    return sk_stub_value<UINT64>();
}

static HRESULT D3DAPI sk_stub_D3D12Device_SetGpuMemoryPriorityX(ID3D12Device* pDevice, UINT Priority) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetGpuMemoryPriorityX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.SetGpuMemoryPriorityX (slot 72, offset 0x240) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_SetHangCallbacksX(ID3D12Device* pDevice, D3D12XBOX_HANGBEGINCALLBACK pBeginCallback, D3D12XBOX_HANGPRINTCALLBACK pPrintCallback, D3D12XBOX_HANGDUMPCALLBACK pDumpCallback) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetHangCallbacksX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.SetHangCallbacksX (slot 50, offset 0x190)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12Device_SetStablePowerState(ID3D12Device* pDevice, BOOL Enable) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_SetStablePowerState, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Device.SetStablePowerState (slot 40, offset 0x140) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12Device_UnregisterCustomFenceLocationX(ID3D12Device* pDevice, UINT32 Handle) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Device_UnregisterCustomFenceLocationX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Device.UnregisterCustomFenceLocationX (slot 65, offset 0x208)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_AtomicCopyBufferUINT(ID3D12GraphicsCommandList1* pCommandList, ID3D12Resource* pDstBuffer, UINT64 DstOffset, ID3D12Resource* pSrcBuffer, UINT64 SrcOffset, UINT Dependencies, ID3D12Resource* const* ppDependentResources, const D3D12_SUBRESOURCE_RANGE_UINT64* pDependentSubresourceRanges) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_AtomicCopyBufferUINT, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.AtomicCopyBufferUINT (slot 107, offset 0x358)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_AtomicCopyBufferUINT64(ID3D12GraphicsCommandList1* pCommandList, ID3D12Resource* pDstBuffer, UINT64 DstOffset, ID3D12Resource* pSrcBuffer, UINT64 SrcOffset, UINT Dependencies, ID3D12Resource* const* ppDependentResources, const D3D12_SUBRESOURCE_RANGE_UINT64* pDependentSubresourceRanges) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_AtomicCopyBufferUINT64, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.AtomicCopyBufferUINT64 (slot 108, offset 0x360)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_OMSetDepthBounds(ID3D12GraphicsCommandList1* pCommandList, FLOAT Min, FLOAT Max) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_OMSetDepthBounds, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.OMSetDepthBounds (slot 109, offset 0x368)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_ResolveSubresourceRegion(ID3D12GraphicsCommandList1* pCommandList, ID3D12Resource* pDstResource, UINT DstSubresource, UINT DstX, UINT DstY, ID3D12Resource* pSrcResource, UINT SrcSubresource, D3D12_RECT* pSrcRect, DXGI_FORMAT Format, D3D12_RESOLVE_MODE ResolveMode) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_ResolveSubresourceRegion, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.ResolveSubresourceRegion (slot 111, offset 0x378)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_SetSamplePositions(ID3D12GraphicsCommandList1* pCommandList, UINT NumSamplesPerPixel, UINT NumPixels, D3D12_SAMPLE_POSITION* pSamplePositions) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_SetSamplePositions, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.SetSamplePositions (slot 110, offset 0x370)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList1_SetViewInstanceMask(ID3D12GraphicsCommandList1* pCommandList, UINT Mask) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList1_SetViewInstanceMask, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList1.SetViewInstanceMask (slot 112, offset 0x380)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList3_SetProtectedResourceSession(ID3D12GraphicsCommandList3* pGraphicsCommandList3, ID3D12ProtectedResourceSession* pProtectedResourceSession) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList3_SetProtectedResourceSession, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList3.SetProtectedResourceSession (slot 114, offset 0x390)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_BeginRenderPass(ID3D12GraphicsCommandList4* pGraphicsCommandList4, UINT NumRenderTargets, const D3D12_RENDER_PASS_RENDER_TARGET_DESC* pRenderTargets, const D3D12_RENDER_PASS_DEPTH_STENCIL_DESC* pDepthStencil, D3D12_RENDER_PASS_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_BeginRenderPass, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.BeginRenderPass (slot 115, offset 0x398)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure(ID3D12GraphicsCommandList4* pGraphicsCommandList4, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc, UINT NumPostbuildInfoDescs, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* pPostbuildInfoDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.BuildRaytracingAccelerationStructure (slot 119, offset 0x3b8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructureFromCanonicalBVH(ID3D12GraphicsCommandList4* pGraphicsCommandList6, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc, const D3D12XBOX_RAYTRACING_CANONICAL_ACCELERATION_STRUCTURE_NODE* pRootNode, const D3D12XBOX_RAYTRACING_CANONICAL_ACCELERATION_STRUCTURE_NODE* pHierarchyNodes, UINT NumHierarchyNodes, const D3D12XBOX_RAYTRACING_CANONICAL_ACCELERATION_STRUCTURE_NODE* pLeafNodes, UINT NumLeafNodes, UINT NumPostbuildInfoDescs, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* pPostbuildInfoDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructureFromCanonicalBVH, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.BuildRaytracingAccelerationStructureFromCanonicalBVH (slot 125, offset 0x3e8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_CopyRaytracingAccelerationStructure(ID3D12GraphicsCommandList4* pGraphicsCommandList4, D3D12_GPU_VIRTUAL_ADDRESS DestAccelerationStructureData, D3D12_GPU_VIRTUAL_ADDRESS SourceAccelerationStructureData, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE Mode) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_CopyRaytracingAccelerationStructure, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.CopyRaytracingAccelerationStructure (slot 121, offset 0x3c8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_CpuValidateResultX(ID3D12GraphicsCommandList4* pGraphicsCommandList4, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_CpuValidateResultX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.CpuValidateResultX (slot 124, offset 0x3e0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_DispatchRays(ID3D12GraphicsCommandList4* pGraphicsCommandList4, const D3D12_DISPATCH_RAYS_DESC* pDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_DispatchRays, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.DispatchRays (slot 123, offset 0x3d8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_EmitRaytracingAccelerationStructurePostbuildInfo(ID3D12GraphicsCommandList4* pGraphicsCommandList4, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* pDesc, UINT NumSourceAccelerationStructures, const D3D12_GPU_VIRTUAL_ADDRESS* pSourceAccelerationStructureData) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_EmitRaytracingAccelerationStructurePostbuildInfo, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.EmitRaytracingAccelerationStructurePostbuildInfo (slot 120, offset 0x3c0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_EndRenderPass(ID3D12GraphicsCommandList4* pGraphicsCommandList4) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_EndRenderPass, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.EndRenderPass (slot 116, offset 0x3a0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_ExecuteMetaCommand(ID3D12GraphicsCommandList4* pGraphicsCommandList4, ID3D12MetaCommand* pMetaCommand, const void* pExecutionParametersData, SIZE_T ExecutionParametersDataSizeInBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_ExecuteMetaCommand, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.ExecuteMetaCommand (slot 118, offset 0x3b0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_InitializeMetaCommand(ID3D12GraphicsCommandList4* pGraphicsCommandList4, ID3D12MetaCommand* pMetaCommand, const void* pInitializationParametersData, SIZE_T InitializationParametersDataSizeInBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_InitializeMetaCommand, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.InitializeMetaCommand (slot 117, offset 0x3a8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList4_SetPipelineState1(ID3D12GraphicsCommandList4* pGraphicsCommandList4, ID3D12StateObject* pStateObject) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList4_SetPipelineState1, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList4.SetPipelineState1 (slot 122, offset 0x3d0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList5_RSSetShadingRate(ID3D12GraphicsCommandList5* pGraphicsCommandList5, D3D12_SHADING_RATE baseShadingRate, const D3D12_SHADING_RATE_COMBINER* combiners) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRate, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList5.RSSetShadingRate (slot 126, offset 0x3f0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList5_RSSetShadingRateImage(ID3D12GraphicsCommandList5* pGraphicsCommandList5, ID3D12Resource* shadingRateImage) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRateImage, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList5.RSSetShadingRateImage (slot 127, offset 0x3f8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList5_RSSetShadingRateX(ID3D12GraphicsCommandList5* pGraphicsCommandList5, const D3D12XBOX_SHADING_RATE_SETTINGS* shadingRateSettings) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList5_RSSetShadingRateX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList5.RSSetShadingRateX (slot 128, offset 0x400)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList6* pGraphicsCommandList6, UINT NumBuildDescs, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* pDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatched2X, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.BuildRaytracingAccelerationStructureBatched2X (slot 133, offset 0x428)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatchedX(ID3D12GraphicsCommandList6* pGraphicsCommandList6, UINT NumBuildDescs, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC* pDescs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatchedX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.BuildRaytracingAccelerationStructureBatchedX (slot 130, offset 0x410)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_DispatchMesh(ID3D12GraphicsCommandList6* pGraphicsCommandList6, UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_DispatchMesh, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.DispatchMesh (slot 129, offset 0x408)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_DispatchRaysX(ID3D12GraphicsCommandList6* pGraphicsCommandList4, const D3D12XBOX_DISPATCH_RAYS_DESC* pDesc) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_DispatchRaysX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.DispatchRaysX (slot 134, offset 0x430)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12GraphicsCommandList6_EnableLiveDebuggingX(ID3D12GraphicsCommandList6* pCommandList, D3D12XBOX_LIVE_DEBUGGING_PARAMETERS* pDebugParams) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_EnableLiveDebuggingX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12GraphicsCommandList6.EnableLiveDebuggingX (slot 144, offset 0x480) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_OMSetSampleMaskX(ID3D12GraphicsCommandList6* pCommandList, UINT64 QuadSampleMask) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_OMSetSampleMaskX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.OMSetSampleMaskX (slot 142, offset 0x470)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_PrefetchMemoryX(ID3D12GraphicsCommandList6* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS BaseAddress, UINT64 SizeBytes, D3D12XBOX_PREFETCH_MEMORY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_PrefetchMemoryX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.PrefetchMemoryX (slot 135, offset 0x438)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_PrefetchPipelineStateX(ID3D12GraphicsCommandList6* pCommandList, ID3D12PipelineState* pPipelineState, UINT64 ShaderPrefetchSizeBytes, D3D12XBOX_PREFETCH_PIPELINE_STATE_FLAGS PipelineStateFlags, D3D12XBOX_PREFETCH_MEMORY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_PrefetchPipelineStateX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.PrefetchPipelineStateX (slot 136, offset 0x440)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_SetComputeShaderLaunchParametersX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_COMPUTE_SHADER_LAUNCH_PARAMETERS* pLaunchParameters) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_SetComputeShaderLaunchParametersX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.SetComputeShaderLaunchParametersX (slot 145, offset 0x488)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_SetShaderScratchSpaceX(ID3D12GraphicsCommandList6* pCommandList, D3D12XBOX_SET_SHADER_SCRATCH_SPACE_FLAGS Flags, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 SizeBytes, UINT SizePerWaveInBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_SetShaderScratchSpaceX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.SetShaderScratchSpaceX (slot 141, offset 0x468)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_Write32BitValueBottomOfPipe2X(ID3D12GraphicsCommandList6* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_SYNC_FLAGS SyncFlags, D3D12XBOX_SYNC_CONTROL_FLAGS ControlFlags, D3D12XBOX_WRITE_VALUE_BOP_FLAGS WriteFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_Write32BitValueBottomOfPipe2X, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.Write32BitValueBottomOfPipe2X (slot 137, offset 0x448)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_Write64BitValueBottomOfPipe2X(ID3D12GraphicsCommandList6* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, D3D12XBOX_SYNC_FLAGS SyncFlags, D3D12XBOX_SYNC_CONTROL_FLAGS ControlFlags, D3D12XBOX_WRITE_VALUE_BOP_FLAGS WriteFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_Write64BitValueBottomOfPipe2X, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.Write64BitValueBottomOfPipe2X (slot 138, offset 0x450)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList6_WritePRTLODStatisticsX(ID3D12GraphicsCommandList6* pCommandList, const D3D12XBOX_PRT_LOD_REPORT_DESC* pReport) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList6_WritePRTLODStatisticsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList6.WritePRTLODStatisticsX (slot 143, offset 0x478)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList7_Barrier(ID3D12GraphicsCommandList7* pGraphicsCommandList, UINT32 NumBarrierGroups, const D3D12_BARRIER_GROUP* pBarrierGroups) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList7_Barrier, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList7.Barrier (slot 146, offset 0x490)", __builtin_return_address(0));
}

static void* D3DAPI sk_stub_D3D12GraphicsCommandList8_AllocateFromCommandAllocatorX(ID3D12GraphicsCommandList8* pGraphicsCommandList, UINT sizeBytes, UINT alignmentBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList8_AllocateFromCommandAllocatorX, 1, 0) == 0)
        sk_stub_enter("D3D12GraphicsCommandList8.AllocateFromCommandAllocatorX (slot 148, offset 0x4a0)", sizeof(void*) <= 8 && std::is_trivially_copyable<void*>::value, __builtin_return_address(0));
    return sk_stub_value<void*>();
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList8_OMSetFrontAndBackStencilRef(ID3D12GraphicsCommandList8* pGraphicsCommandList, UINT FrontStencilRef, UINT BackStencilRef) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList8_OMSetFrontAndBackStencilRef, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList8.OMSetFrontAndBackStencilRef (slot 147, offset 0x498)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12GraphicsCommandList8_RehydrateRaytracingAccelerationStructureBatchedX(ID3D12GraphicsCommandList8* pGraphicsCommandList, UINT NumInputs, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* Inputs) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList8_RehydrateRaytracingAccelerationStructureBatchedX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12GraphicsCommandList8.RehydrateRaytracingAccelerationStructureBatchedX (slot 149, offset 0x4a8) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static UINT D3DAPI sk_stub_D3D12GraphicsCommandList_CloseBundleX(ID3D12GraphicsCommandList* pCommandList, void** ppBundleBufferAddress, UINT BundleBufferMaxSize) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_CloseBundleX, 1, 0) == 0)
        sk_stub_enter("D3D12GraphicsCommandList.CloseBundleX (slot 94, offset 0x2f0)", sizeof(UINT) <= 8 && std::is_trivially_copyable<UINT>::value, __builtin_return_address(0));
    return sk_stub_value<UINT>();
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_CopyMemoryToMemoryX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, D3D12_GPU_VIRTUAL_ADDRESS Source, UINT64 SizeBytes, D3D12XBOX_COPY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_CopyMemoryToMemoryX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.CopyMemoryToMemoryX (slot 62, offset 0x1f0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_CopyTiles(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pTiledResource, const D3D12_TILED_RESOURCE_COORDINATE* pTileRegionStartCoordinate, const D3D12_TILE_REGION_SIZE* pTileRegionSize, ID3D12Resource* pBuffer, UINT64 BufferStartOffsetInBytes, D3D12_TILE_COPY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_CopyTiles, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.CopyTiles (slot 18, offset 0x90)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_DeferredPrimitiveBreakBatchX(ID3D12GraphicsCommandList* pCommandList) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_DeferredPrimitiveBreakBatchX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.DeferredPrimitiveBreakBatchX (slot 106, offset 0x350)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Deprecated_AdvancePredicationX() {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Deprecated_AdvancePredicationX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Deprecated_AdvancePredicationX (slot 88, offset 0x2c0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Deprecated_SetPredicationBufferX() {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Deprecated_SetPredicationBufferX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Deprecated_SetPredicationBufferX (slot 87, offset 0x2b8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_DrawIndexedX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS IndexBufferLocation, DXGI_FORMAT IndexFormat, UINT IndexCount, UINT IndexOffset) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_DrawIndexedX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.DrawIndexedX (slot 83, offset 0x298)", __builtin_return_address(0));
}

static UINT64 D3DAPI sk_stub_D3D12GraphicsCommandList_DriverHintX(ID3D12GraphicsCommandList* pCommandList, UINT64 feature, UINT64 value) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_DriverHintX, 1, 0) == 0)
        sk_stub_enter("D3D12GraphicsCommandList.DriverHintX (slot 101, offset 0x328)", sizeof(UINT64) <= 8 && std::is_trivially_copyable<UINT64>::value, __builtin_return_address(0));
    return sk_stub_value<UINT64>();
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_ExecuteCommandListsX(ID3D12GraphicsCommandList* pCommandList, UINT Count, ID3D12CommandList* const* ppCommandLists, UINT* const* ppPredicationBufferOffsets) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_ExecuteCommandListsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.ExecuteCommandListsX (slot 89, offset 0x2c8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_ExecuteIndirectBundleX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pBundle, UINT BundleOffset, UINT MaxSize, ID3D12Resource* pSizeBuffer, UINT SizeBufferOffset, UINT PredicationBufferOffset) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_ExecuteIndirectBundleX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.ExecuteIndirectBundleX (slot 76, offset 0x260)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_FillMemoryWith128BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 SizeBytes, UINT Value[4], D3D12XBOX_COPY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith128BitValueX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.FillMemoryWith128BitValueX (slot 65, offset 0x208)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_FillMemoryWith32BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 SizeBytes, UINT Value, D3D12XBOX_COPY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith32BitValueX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.FillMemoryWith32BitValueX (slot 63, offset 0x1f8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_FillMemoryWith64BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 SizeBytes, UINT64 Value, D3D12XBOX_COPY_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_FillMemoryWith64BitValueX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.FillMemoryWith64BitValueX (slot 64, offset 0x200)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_FlushPipelineX(ID3D12GraphicsCommandList* pCommandList, D3D12XBOX_FLUSH Flags, D3D12_GPU_VIRTUAL_ADDRESS BaseAddress, SIZE_T SizeInBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_FlushPipelineX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.FlushPipelineX (slot 69, offset 0x228)", __builtin_return_address(0));
}

static UINT D3DAPI sk_stub_D3D12GraphicsCommandList_GetExecutionCommandSizeX(ID3D12GraphicsCommandList* pList) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_GetExecutionCommandSizeX, 1, 0) == 0)
        sk_stub_enter("D3D12GraphicsCommandList.GetExecutionCommandSizeX (slot 93, offset 0x2e8)", sizeof(UINT) <= 8 && std::is_trivially_copyable<UINT>::value, __builtin_return_address(0));
    return sk_stub_value<UINT>();
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_InsertGpuMarker(ID3D12GraphicsCommandList* pCommandList, UINT8 opcode, const void* pData, UINT Size) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_InsertGpuMarker, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.InsertGpuMarker (slot 59, offset 0x1d8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_InsertTimingMarker(ID3D12GraphicsCommandList* pCommandList, UINT8 opcode) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_InsertTimingMarker, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.InsertTimingMarker (slot 60, offset 0x1e0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_KickoffX(ID3D12GraphicsCommandList* pCommandList) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_KickoffX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.KickoffX (slot 95, offset 0x2f8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_NopX(ID3D12GraphicsCommandList* pCommandList, UINT SizeBytes) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_NopX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.NopX (slot 84, offset 0x2a0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_RSSetDepthBiasX(ID3D12GraphicsCommandList* pCommandList, INT DepthBias, FLOAT DepthBiasClamp, FLOAT SlopeScaledDepthBias, BOOL DepthClipEnable) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_RSSetDepthBiasX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.RSSetDepthBiasX (slot 96, offset 0x300)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_RSSetMSAAParametersX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_MSAA_SAMPLE_LOCATIONS* pSampleLocations, const D3D12XBOX_MSAA_CENTROID_PRIORITIES* pCentroidPriorities, const D3D12XBOX_MSAA_PARAMETERS* pMSAAParameters) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_RSSetMSAAParametersX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.RSSetMSAAParametersX (slot 82, offset 0x290)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_ReadGDSX(ID3D12GraphicsCommandList* pDeviceContext, UINT OffsetDwords, UINT NumDwords, D3D12_GPU_VIRTUAL_ADDRESS pValues, D3D12XBOX_GDS_OPERATION Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_ReadGDSX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.ReadGDSX (slot 79, offset 0x278)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SampleCountersX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDestinationBuffer, UINT64 AlignedDestinationBufferOffset) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SampleCountersX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SampleCountersX (slot 103, offset 0x338)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetComputeShaderLimitsX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_COMPUTE_SHADER_LIMITS_DESC* pShaderLimits) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetComputeShaderLimitsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetComputeShaderLimitsX (slot 98, offset 0x310)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetDeferredPrimitiveBatchBinningX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_DPBB_STATE* pBinningState) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetDeferredPrimitiveBatchBinningX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetDeferredPrimitiveBatchBinningX (slot 105, offset 0x348)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetGraphicsShaderLimitsX(ID3D12GraphicsCommandList* pCommandList, BOOL PixelShaderEnabled, BOOL TessellationEnabled, BOOL GeometryShaderEnabled, BOOL GeometryShaderOnChip, BOOL PrimitiveShaderEnabled, const D3D12XBOX_GRAPHICS_SHADER_LIMITS_DESC* pShaderLimits) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetGraphicsShaderLimitsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetGraphicsShaderLimitsX (slot 97, offset 0x308)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetHiStencilControlX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_HISTENCIL_CONTROL* pControl) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetHiStencilControlX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetHiStencilControlX (slot 68, offset 0x220)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetHiStencilStateX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pResource, const D3D12XBOX_HISTENCIL_CONTROL* pControl) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetHiStencilStateX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetHiStencilStateX (slot 81, offset 0x288)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetOcclusionQueryControlX(ID3D12GraphicsCommandList* pCommandList, const D3D12XBOX_OCCLUSION_QUERY_CONTROL* pControl) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetOcclusionQueryControlX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetOcclusionQueryControlX (slot 66, offset 0x210)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetPerfectOcclusionQueriesX(ID3D12GraphicsCommandList* pCommandList, BOOL PerfectOcclusionQueries) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetPerfectOcclusionQueriesX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetPerfectOcclusionQueriesX (slot 67, offset 0x218)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetPixelShaderDepthForceZOrderX(ID3D12GraphicsCommandList* pCommandList, BOOL ForceOrder) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetPixelShaderDepthForceZOrderX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetPixelShaderDepthForceZOrderX (slot 75, offset 0x258)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetResourceCompressionStateX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pResource, D3D12XBOX_COMPRESSION_STATE_FLAGS CompressionStateFlags, D3D12_RESOURCE_STATES PreserveFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetResourceCompressionStateX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetResourceCompressionStateX (slot 99, offset 0x318)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_SetupOrderedAppendCounterX(ID3D12GraphicsCommandList* pCommandList, UINT CounterIndex, UINT RingBufferAvailableSpace, UINT GdsAddressOfTheCounterDwords, D3D12XBOX_ORDERED_APPEND_SHADER_STAGE ShaderStage, UINT Enable, UINT ReservedSetTo0) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_SetupOrderedAppendCounterX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.SetupOrderedAppendCounterX (slot 77, offset 0x268)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_StartCountersX(ID3D12GraphicsCommandList* pCommandList, ID3D12XboxCounterSet* pCounterSet) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_StartCountersX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.StartCountersX (slot 102, offset 0x330)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_StopCountersX(ID3D12GraphicsCommandList* pCommandList) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_StopCountersX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.StopCountersX (slot 104, offset 0x340)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Wait32BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Address, D3D12_COMPARISON_FUNC ComparisonFunction, UINT ReferenceValue, UINT MaskValue, D3D12XBOX_WAIT_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Wait32BitValueX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Wait32BitValueX (slot 73, offset 0x248)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Wait64BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Address, D3D12_COMPARISON_FUNC ComparisonFunction, UINT64 ReferenceValue, D3D12XBOX_WAIT_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Wait64BitValueX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Wait64BitValueX (slot 74, offset 0x250)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Write32BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueBottomOfPipeX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Write32BitValueBottomOfPipeX (slot 71, offset 0x238)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Write32BitValueBottomOfShaderX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_SHADER_STAGE ShaderStage) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueBottomOfShaderX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Write32BitValueBottomOfShaderX (slot 92, offset 0x2e0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Write32BitValueTopOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_WRITE_VALUE_TOP_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Write32BitValueTopOfPipeX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Write32BitValueTopOfPipeX (slot 90, offset 0x2d0)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Write64BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Write64BitValueBottomOfPipeX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Write64BitValueBottomOfPipeX (slot 72, offset 0x240)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_Write64BitValueTopOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, D3D12XBOX_WRITE_VALUE_TOP_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_Write64BitValueTopOfPipeX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.Write64BitValueTopOfPipeX (slot 91, offset 0x2d8)", __builtin_return_address(0));
}

static void D3DAPI sk_stub_D3D12GraphicsCommandList_WriteGDSX(ID3D12GraphicsCommandList* pDeviceContext, UINT OffsetDwords, UINT NumDwords, const UINT* pValues, D3D12XBOX_GDS_OPERATION Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12GraphicsCommandList_WriteGDSX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12GraphicsCommandList.WriteGDSX (slot 78, offset 0x270)", __builtin_return_address(0));
}

static HRESULT D3DAPI sk_stub_D3D12PipelineState_GetComputeDesc(ID3D12PipelineState* pPipelineState, D3D12_COMPUTE_PIPELINE_STATE_DESC*pDesc, D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_DESC*pExtDescs, UINT extDescsCount) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12PipelineState_GetComputeDesc, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12PipelineState.GetComputeDesc (slot 10, offset 0x50) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12PipelineState_GetGraphicsDesc(ID3D12PipelineState*pPipelineState, D3D12_GRAPHICS_PIPELINE_STATE_DESC*pDesc, D3D12XBOX_EXTENDED_GRAPHICS_PIPELINE_STATE_DESC*pExtDescs, UINT extDescsCount, D3D12_SO_DECLARATION_ENTRY (&soEntries)[D3D12_SO_BUFFER_SLOT_COUNT], D3D12_INPUT_ELEMENT_DESC (&inputLayoutElements)[D3D12_STANDARD_VERTEX_ELEMENT_COUNT]) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12PipelineState_GetGraphicsDesc, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12PipelineState.GetGraphicsDesc (slot 9, offset 0x48) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12PipelineState_GetInformationX(ID3D12PipelineState* pPipelineState, D3D12XBOX_PIPELINE_STATE_INFORMATION_TYPE info, UINT64 extraOptions, ID3DBlob**ppBlob) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12PipelineState_GetInformationX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12PipelineState.GetInformationX (slot 11, offset 0x58) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12PipelineState_PatchShadersX(ID3D12PipelineState* pPipelineState, const void* pVS, const void* pPS, const void* pES, const void* pGS, const void* pLS, const void* pHS, const void* pFS, const void* pCS) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12PipelineState_PatchShadersX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12PipelineState.PatchShadersX (slot 13, offset 0x68) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12PipelineState_SetOptionX(ID3D12PipelineState* pPipelineState, D3D12XBOX_PIPELINE_STATE_OPTION_TYPE type, UINT64 extraFlags, UINT optionSize, const void* pOptionData) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12PipelineState_SetOptionX, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12PipelineState.SetOptionX (slot 12, offset 0x60) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static HRESULT D3DAPI sk_stub_D3D12Resource_GetHeapProperties(ID3D12Resource* pResource, D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS* pHeapFlags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Resource_GetHeapProperties, 1, 0) == 0)
        sk_stub_log("unimplemented slot: D3D12Resource.GetHeapProperties (slot 14, offset 0x70) -> E_NOTIMPL", __builtin_return_address(0));
    return E_NOTIMPL;
}

static D3D12_RESOURCE_DESC D3DAPI sk_stub_D3D12Resource_GetPlacementDescX(ID3D12Resource* pResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Resource_GetPlacementDescX, 1, 0) == 0)
        sk_stub_enter("D3D12Resource.GetPlacementDescX (slot 15, offset 0x78)", sizeof(D3D12_RESOURCE_DESC) <= 8 && std::is_trivially_copyable<D3D12_RESOURCE_DESC>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12_RESOURCE_DESC>();
}

static D3D12XBOX_RESOURCE_VALIDATION_FLAGS D3DAPI sk_stub_D3D12Resource_GetValidationFlagsX(ID3D12Resource* pResource) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Resource_GetValidationFlagsX, 1, 0) == 0)
        sk_stub_enter("D3D12Resource.GetValidationFlagsX (slot 16, offset 0x80)", sizeof(D3D12XBOX_RESOURCE_VALIDATION_FLAGS) <= 8 && std::is_trivially_copyable<D3D12XBOX_RESOURCE_VALIDATION_FLAGS>::value, __builtin_return_address(0));
    return sk_stub_value<D3D12XBOX_RESOURCE_VALIDATION_FLAGS>();
}

static void D3DAPI sk_stub_D3D12Resource_SetValidationFlagsX(ID3D12Resource* pResource, D3D12XBOX_RESOURCE_VALIDATION_FLAGS Flags) {
    if (InterlockedCompareExchange(&sk_stub_logged_D3D12Resource_SetValidationFlagsX, 1, 0) == 0)
        sk_stub_log("unimplemented command slot ignored: D3D12Resource.SetValidationFlagsX (slot 17, offset 0x88)", __builtin_return_address(0));
}

}
static_assert(std::is_trivially_copyable<D3D12_CPU_DESCRIPTOR_HANDLE>::value && std::is_trivially_copyable<D3D12_GPU_DESCRIPTOR_HANDLE>::value && std::is_trivially_copyable<LUID>::value, "rax-return types must stay trivially copyable");
const D3D12CommandQueue_Function_Table sk_queue_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_queue_QueryInterface,
                        .AddRef = sk_queue_AddRef,
                        .Release = sk_queue_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .UpdateTileMappings = sk_stub_D3D12CommandQueue_UpdateTileMappings,
        .CopyTileMappings = sk_stub_D3D12CommandQueue_CopyTileMappings,
        .ExecuteCommandLists = sk_queue_ExecuteCommandLists,
        .SetMarker = sk_stub_D3D12CommandQueue_SetMarker,
        .BeginEvent = sk_stub_D3D12CommandQueue_BeginEvent,
        .EndEvent = sk_stub_D3D12CommandQueue_EndEvent,
        .InsertGpuMarker = sk_stub_D3D12CommandQueue_InsertGpuMarker,
        .InsertTimingMarker = sk_stub_D3D12CommandQueue_InsertTimingMarker,
        .Signal = sk_queue_Signal,
        .Wait = sk_queue_Wait,
        .GetTimestampFrequency = sk_queue_GetTimestampFrequency,
        .GetClockCalibration = sk_stub_D3D12CommandQueue_GetClockCalibration,
        .PIXGpuCaptureNextFrame = sk_stub_D3D12CommandQueue_PIXGpuCaptureNextFrame,
        .PIXGpuBeginCapture = sk_stub_D3D12CommandQueue_PIXGpuBeginCapture,
        .PIXGpuEndCapture = sk_stub_D3D12CommandQueue_PIXGpuEndCapture,
        .SuspendX = sk_queue_SuspendX,
        .ResumeX = sk_queue_ResumeX,
        .SignalX = sk_stub_D3D12CommandQueue_SignalX,
        .InvalidateGraphicsTLBX = sk_stub_D3D12CommandQueue_InvalidateGraphicsTLBX,
        .KickoffX = sk_stub_D3D12CommandQueue_KickoffX,
        .GetDesc = sk_queue_GetDesc,
        .CopyPageMappingsX = sk_stub_D3D12CommandQueue_CopyPageMappingsX,
        .ClearPageMappingsX = sk_stub_D3D12CommandQueue_ClearPageMappingsX,
        .CopyPageMappingsBatchX = sk_stub_D3D12CommandQueue_CopyPageMappingsBatchX,
        .PresentX = sk_queue_PresentX,
        .SetHDRToneMapperX = sk_stub_D3D12CommandQueue_SetHDRToneMapperX,
        .Signal2X = sk_stub_D3D12CommandQueue_Signal2X,
        .ExecuteCommandLists2X = sk_stub_D3D12CommandQueue_ExecuteCommandLists2X,
        .EnableLiveDebuggingX = sk_stub_D3D12CommandQueue_EnableLiveDebuggingX,
        .WaitX = sk_stub_D3D12CommandQueue_WaitX,
    };

const D3D12CommandAllocator_Function_Table sk_allocator_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_queue_QueryInterface,
                        .AddRef = sk_queue_AddRef,
                        .Release = sk_queue_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .Reset = sk_allocator_Reset,
        .SetAllocatorCallbackX = sk_stub_D3D12CommandAllocator_SetAllocatorCallbackX,
    };

const D3D12DescriptorHeap_Function_Table sk_heap_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_heap_QueryInterface,
                        .AddRef = sk_heap_AddRef,
                        .Release = sk_heap_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .GetDesc = sk_heap_GetDesc,
        .GetCPUDescriptorHandleForHeapStart = sk_heap_GetCPUDescriptorHandleForHeapStart,
        .GetGPUDescriptorHandleForHeapStart = sk_heap_GetGPUDescriptorHandleForHeapStart,
        .GetSamplerBorderColorTableX = sk_stub_D3D12DescriptorHeap_GetSamplerBorderColorTableX,
    };

const D3D12Resource_Function_Table sk_resource_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_resource_QueryInterface,
                        .AddRef = sk_resource_AddRef,
                        .Release = sk_resource_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .Map = sk_resource_Map,
        .Unmap = sk_resource_Unmap,
        .GetDesc = sk_resource_GetDesc,
        .GetGPUVirtualAddress = sk_resource_GetGPUVirtualAddress,
        .WriteToSubresource = sk_resource_WriteToSubresource,
        .ReadFromSubresource = sk_resource_ReadFromSubresource,
        .GetHeapProperties = sk_stub_D3D12Resource_GetHeapProperties,
        .GetPlacementDescX = sk_stub_D3D12Resource_GetPlacementDescX,
        .GetValidationFlagsX = sk_stub_D3D12Resource_GetValidationFlagsX,
        .SetValidationFlagsX = sk_stub_D3D12Resource_SetValidationFlagsX,
    };

const D3D12Device11_Function_Table sk_device11_table =
    {
        .Device10 = {
            .Device9 = {
                .ParentFunction = {
                    .DeviceFunction = {
                        .DeviceFunction = {
                            .DeviceFunction = {
                                .DeviceFunction = {
                                    .DeviceFunction = {
                                        .DeviceFunction = {
                                            .DeviceFunction = {
                                                .DeviceFunction = {
                                                    .ObjectFunction = {
                                                        .UnknownFunction = {
                                                            .QueryInterface = sk_device_QueryInterface,
                                                            .AddRef = sk_device_AddRef,
                                                            .Release = sk_device_Release,
                                                        },
                                                        .GetPrivateData = sk_object_GetPrivateData,
                                                        .SetPrivateData = sk_object_SetPrivateData,
                                                        .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                                                        .SetName = sk_object_SetName,
                                                    },
                                                    .GetNodeCount = sk_device_GetNodeCount,
                                                    .CreateCommandQueue = sk_device_CreateCommandQueue,
                                                    .CreateCommandAllocator = sk_device_CreateCommandAllocator,
                                                    .CreateGraphicsPipelineState = sk_device_CreateGraphicsPipelineState,
                                                    .CreateComputePipelineState = sk_device_CreateComputePipelineState,
                                                    .CreateCommandList = sk_device_CreateCommandList,
                                                    .CheckFeatureSupport = sk_device_CheckFeatureSupport,
                                                    .CreateDescriptorHeap = sk_device_CreateDescriptorHeap,
                                                    .GetDescriptorHandleIncrementSize = sk_device_GetDescriptorHandleIncrementSize,
                                                    .CreateRootSignature = sk_device_CreateRootSignature,
                                                    .CreateConstantBufferView = sk_device_CreateConstantBufferView,
                                                    .CreateShaderResourceView = sk_device_CreateShaderResourceView,
                                                    .CreateUnorderedAccessView = sk_device_CreateUnorderedAccessView,
                                                    .CreateRenderTargetView = sk_device_CreateRenderTargetView,
                                                    .CreateDepthStencilView = sk_device_CreateDepthStencilView,
                                                    .CreateSampler = sk_device_CreateSampler,
                                                    .CopyDescriptors = sk_device_CopyDescriptors,
                                                    .CopyDescriptorsSimple = sk_device_CopyDescriptorsSimple,
                                                    .GetResourceAllocationInfo = sk_device_GetResourceAllocationInfo,
                                                    .GetCustomHeapProperties = sk_device_GetCustomHeapProperties,
                                                    .CreateCommittedResource = sk_device_CreateCommittedResource,
                                                    .CreateHeap = sk_device_CreateHeap,
                                                    .CreatePlacedResource = sk_device_CreatePlacedResource,
                                                    .CreateReservedResource = sk_device_CreateReservedResource,
                                                    .CreateSharedHandle = sk_stub_D3D12Device_CreateSharedHandle,
                                                    .OpenSharedHandle = sk_stub_D3D12Device_OpenSharedHandle,
                                                    .OpenSharedHandleByName = sk_stub_D3D12Device_OpenSharedHandleByName,
                                                    .MakeResident = sk_stub_D3D12Device_MakeResident,
                                                    .Evict = sk_stub_D3D12Device_Evict,
                                                    .CreateFence = sk_device_CreateFence,
                                                    .GetDeviceRemovedReason = sk_device_GetDeviceRemovedReason,
                                                    .GetCopyableFootprints = sk_device_GetCopyableFootprints,
                                                    .CreateQueryHeap = sk_device_CreateQueryHeap,
                                                    .SetStablePowerState = sk_stub_D3D12Device_SetStablePowerState,
                                                    .CreateCommandSignature = sk_device_CreateCommandSignature,
                                                    .GetResourceTiling = sk_stub_D3D12Device_GetResourceTiling,
                                                    .GetAdapterLuid = sk_device_GetAdapterLuid,
                                                    .CreatePlacedResourceX = sk_device_CreatePlacedResourceX,
                                                    .CreateComponentPlacedResourceX = sk_stub_D3D12Device_CreateComponentPlacedResourceX,
                                                    .CreatePlacedShaderResourceViewX = sk_stub_D3D12Device_CreatePlacedShaderResourceViewX,
                                                    .CreatePlacedUnorderedAccessViewX = sk_stub_D3D12Device_CreatePlacedUnorderedAccessViewX,
                                                    .CreateCommandQueueX = sk_device_CreateCommandQueueX,
                                                    .SetDriverHintX = sk_stub_D3D12Device_SetDriverHintX,
                                                    .SetHangCallbacksX = sk_stub_D3D12Device_SetHangCallbacksX,
                                                    .ReportGpuHangX = sk_stub_D3D12Device_ReportGpuHangX,
                                                    .SetDebugFlagsX = sk_stub_D3D12Device_SetDebugFlagsX,
                                                    .GetDebugFlagsX = sk_stub_D3D12Device_GetDebugFlagsX,
                                                    .SetDebugCallbackX = sk_stub_D3D12Device_SetDebugCallbackX,
                                                    .CreateDerivedGraphicsPipelineStateX = sk_stub_D3D12Device_CreateDerivedGraphicsPipelineStateX,
                                                    .SerializeGraphicsPipelineStateX = sk_stub_D3D12Device_SerializeGraphicsPipelineStateX,
                                                    .DeserializeGraphicsPipelineStateX = sk_stub_D3D12Device_DeserializeGraphicsPipelineStateX,
                                                    .EnableManualGraphicsTLBInvalidationX = sk_stub_D3D12Device_EnableManualGraphicsTLBInvalidationX,
                                                    .GetDefaultMSAAParametersX = sk_stub_D3D12Device_GetDefaultMSAAParametersX,
                                                    .CreateGraphicsPipelineStateX = sk_device_CreateGraphicsPipelineStateX,
                                                    .CreateSamplerX = sk_device_CreateSamplerX,
                                                    .CreateComputePipelineStateX = sk_device_CreateComputePipelineStateX,
                                                    .CreateDerivedComputePipelineStateX = sk_stub_D3D12Device_CreateDerivedComputePipelineStateX,
                                                    .RegisterCustomFenceLocationX = sk_stub_D3D12Device_RegisterCustomFenceLocationX,
                                                    .UnregisterCustomFenceLocationX = sk_stub_D3D12Device_UnregisterCustomFenceLocationX,
                                                    .SerializeComputePipelineStateX = sk_stub_D3D12Device_SerializeComputePipelineStateX,
                                                    .DeserializeComputePipelineStateX = sk_stub_D3D12Device_DeserializeComputePipelineStateX,
                                                    .GetGpuHardwareConfigurationX = sk_stub_D3D12Device_GetGpuHardwareConfigurationX,
                                                    .SetDebugErrorFilterX = sk_stub_D3D12Device_SetDebugErrorFilterX,
                                                    .CreatePlacedRawShaderResourceViewX = sk_device_CreatePlacedRawShaderResourceViewX,
                                                    .CreatePlacedRawUnorderedAccessViewX = sk_device_CreatePlacedRawUnorderedAccessViewX,
                                                    .SetGpuMemoryPriorityX = sk_stub_D3D12Device_SetGpuMemoryPriorityX,
                                                    .CreateCommandListX = sk_device_CreateCommandListX,
                                                    .RegisterPagePoolX = sk_device_RegisterPagePoolX,
                                                    .UnregisterPagePoolX = sk_device_UnregisterPagePoolX,
                                                    .CreateCommittedResourceX = sk_device_CreateCommittedResourceX,
                                                    .CreateComponentPlacedResourceX1 = sk_stub_D3D12Device_CreateComponentPlacedResourceX1,
                                                    .SetFrameIntervalX = sk_device_SetFrameIntervalX,
                                                    .ScheduleFrameEventX = sk_device_ScheduleFrameEventX,
                                                    .WaitFrameEventX = sk_device_WaitFrameEventX,
                                                    .GetFrameStatisticsX = sk_device_GetFrameStatisticsX,
                                                    .CreateCounterSetX = sk_stub_D3D12Device_CreateCounterSetX,
                                                },
                                                .CreatePipelineLibrary = sk_stub_D3D12Device1_CreatePipelineLibrary,
                                                .SetEventOnMultipleFenceCompletion = sk_stub_D3D12Device1_SetEventOnMultipleFenceCompletion,
                                                .SetResidencyPriority = sk_stub_D3D12Device1_SetResidencyPriority,
                                            },
                                            .CreatePipelineState = sk_stub_D3D12Device2_CreatePipelineState,
                                        },
                                        .OpenExistingHeapFromAddress = sk_device_OpenExistingHeapFromAddress,
                                        .OpenExistingHeapFromFileMapping = sk_stub_D3D12Device3_OpenExistingHeapFromFileMapping,
                                        .EnqueueMakeResident = sk_stub_D3D12Device3_EnqueueMakeResident,
                                    },
                                    .CreateCommandList1 = sk_stub_D3D12Device4_CreateCommandList1,
                                    .CreateProtectedResourceSession = sk_stub_D3D12Device4_CreateProtectedResourceSession,
                                    .CreateCommittedResource1 = sk_stub_D3D12Device4_CreateCommittedResource1,
                                    .CreateHeap1 = sk_stub_D3D12Device4_CreateHeap1,
                                    .CreateReservedResource1 = sk_stub_D3D12Device4_CreateReservedResource1,
                                    .GetResourceAllocationInfo1 = sk_stub_D3D12Device4_GetResourceAllocationInfo1,
                                },
                                .CreateLifetimeTracker = sk_stub_D3D12Device5_CreateLifetimeTracker,
                                .RemoveDevice = sk_stub_D3D12Device5_RemoveDevice,
                                .EnumerateMetaCommands = sk_stub_D3D12Device5_EnumerateMetaCommands,
                                .EnumerateMetaCommandParameters = sk_stub_D3D12Device5_EnumerateMetaCommandParameters,
                                .CreateMetaCommand = sk_stub_D3D12Device5_CreateMetaCommand,
                                .CreateStateObject = sk_stub_D3D12Device5_CreateStateObject,
                                .GetRaytracingAccelerationStructurePrebuildInfo = sk_stub_D3D12Device5_GetRaytracingAccelerationStructurePrebuildInfo,
                                .CheckDriverMatchingIdentifier = sk_stub_D3D12Device5_CheckDriverMatchingIdentifier,
                                .StoreDXRStateObjectDescX_DeprecatedUnused = sk_stub_D3D12Device5_StoreDXRStateObjectDescX_DeprecatedUnused,
                            },
                            .SetBackgroundProcessingMode = sk_stub_D3D12Device6_SetBackgroundProcessingMode,
                        },
                        .AddToStateObject = sk_stub_D3D12Device7_AddToStateObject,
                        .CreateProtectedResourceSession1 = sk_stub_D3D12Device7_CreateProtectedResourceSession1,
                    },
                    .GetResourceAllocationInfo2 = sk_stub_D3D12Device8_GetResourceAllocationInfo2,
                    .CreateCommittedResource2 = sk_stub_D3D12Device8_CreateCommittedResource2,
                    .CreatePlacedResource1 = sk_stub_D3D12Device8_CreatePlacedResource1,
                    .CreateSamplerFeedbackUnorderedAccessViewX = sk_stub_D3D12Device8_CreateSamplerFeedbackUnorderedAccessViewX,
                    .GetCopyableFootprints1 = sk_stub_D3D12Device8_GetCopyableFootprints1,
                    .CreateMinMipShaderResourceViewX = sk_stub_D3D12Device8_CreateMinMipShaderResourceViewX,
                    .SerializeStateObjectX = sk_stub_D3D12Device8_SerializeStateObjectX,
                    .DeserializeStateObjectX = sk_stub_D3D12Device8_DeserializeStateObjectX,
                    .GetRaytracingAccelerationStructurePrebuildInfoX = sk_stub_D3D12Device8_GetRaytracingAccelerationStructurePrebuildInfoX,
                    .GetShaderResourceViewPRTLODIndexX = sk_stub_D3D12Device8_GetShaderResourceViewPRTLODIndexX,
                    .SetShaderResourceViewPRTLODIndexX = sk_stub_D3D12Device8_SetShaderResourceViewPRTLODIndexX,
                    .AddBlobToGpuHangDumpX = sk_stub_D3D12Device8_AddBlobToGpuHangDumpX,
                    .RegisterPagePool2X = sk_stub_D3D12Device8_RegisterPagePool2X,
                    .SetShaderRecompileCallbackX = sk_stub_D3D12Device8_SetShaderRecompileCallbackX,
                    .SetCompileTimeShaderPdbPathX = sk_stub_D3D12Device8_SetCompileTimeShaderPdbPathX,
                    .XboxReserved1 = sk_stub_D3D12Device8_XboxReserved1,
                },
                .CreateCommandQueue1 = sk_stub_D3D12Device9_CreateCommandQueue1,
                .CreateShaderCacheSession = sk_stub_D3D12Device9_CreateShaderCacheSession,
                .ShaderCacheControl = sk_stub_D3D12Device9_ShaderCacheControl,
            },
            .CreateCommittedResource3 = sk_device_CreateCommittedResource3,
            .CreatePlacedResource2 = sk_stub_D3D12Device10_CreatePlacedResource2,
            .CreateReservedResource2 = sk_stub_D3D12Device10_CreateReservedResource2,
        },
        .CreateSampler2 = sk_stub_D3D12Device11_CreateSampler2,
        .EnableLiveDebuggingX = sk_stub_D3D12Device11_EnableLiveDebuggingX,
        .ReportGpuHaltX = sk_stub_D3D12Device11_ReportGpuHaltX,
        .CreatePlacedResourceX1 = sk_device_CreatePlacedResourceX1,
        .CreateComponentPlacedResourceX2 = sk_stub_D3D12Device11_CreateComponentPlacedResourceX2,
        .IsLiveDebugServerActiveX = sk_stub_D3D12Device11_IsLiveDebugServerActiveX,
        .RehydrateRaytracingAccelerationStructureX = sk_stub_D3D12Device11_RehydrateRaytracingAccelerationStructureX,
        .ValidateAccelerationStructureBuildDescCrc32X = sk_stub_D3D12Device11_ValidateAccelerationStructureBuildDescCrc32X,
        .QueryBVHStatsCPUX = sk_stub_D3D12Device11_QueryBVHStatsCPUX,
    };

const D3D12GraphicsCommandList8_Function_Table sk_list8_table =
    {
        .CmdList7 = {
            .ParentFunction = {
                .CommandListFunction = {
                    .CommandListFunction = {
                        .CommandListFunction = {
                            .CommandListFunction = {
                                .CommandListFunction = {
                                    .CommandListFunction = {
                                        .CommandListFunction = {
                                            .DeviceChildFunction = {
                                                .ObjectFunction = {
                                                    .UnknownFunction = {
                                                        .QueryInterface = sk_list_QueryInterface,
                                                        .AddRef = sk_list_AddRef,
                                                        .Release = sk_list_Release,
                                                    },
                                                    .GetPrivateData = sk_object_GetPrivateData,
                                                    .SetPrivateData = sk_object_SetPrivateData,
                                                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                                                    .SetName = sk_object_SetName,
                                                },
                                                .GetDevice = sk_child_GetDevice,
                                            },
                                            .GetType = sk_list_GetType,
                                        },
                                        .Close = sk_list_Close,
                                        .Reset = sk_list_Reset,
                                        .ClearState = sk_list_ClearState,
                                        .DrawInstanced = sk_list_DrawInstanced,
                                        .DrawIndexedInstanced = sk_list_DrawIndexedInstanced,
                                        .Dispatch = sk_list_Dispatch,
                                        .CopyBufferRegion = sk_list_CopyBufferRegion,
                                        .CopyTextureRegion = sk_list_CopyTextureRegion,
                                        .CopyResource = sk_list_CopyResource,
                                        .CopyTiles = sk_stub_D3D12GraphicsCommandList_CopyTiles,
                                        .ResolveSubresource = sk_list_ResolveSubresource,
                                        .IASetPrimitiveTopology = sk_list_IASetPrimitiveTopology,
                                        .RSSetViewports = sk_list_RSSetViewports,
                                        .RSSetScissorRects = sk_list_RSSetScissorRects,
                                        .OMSetBlendFactor = sk_list_OMSetBlendFactor,
                                        .OMSetStencilRef = sk_list_OMSetStencilRef,
                                        .SetPipelineState = sk_list_SetPipelineState,
                                        .ResourceBarrier = sk_list_ResourceBarrier,
                                        .ExecuteBundle = sk_list_ExecuteBundle,
                                        .BeginQuery = sk_list_BeginQuery,
                                        .EndQuery = sk_list_EndQuery,
                                        .ResolveQueryData = sk_list_ResolveQueryData,
                                        .SetPredication = sk_list_SetPredication,
                                        .SetDescriptorHeaps = sk_list_SetDescriptorHeaps,
                                        .SetComputeRootSignature = sk_list_SetComputeRootSignature,
                                        .SetGraphicsRootSignature = sk_list_SetGraphicsRootSignature,
                                        .SetComputeRootDescriptorTable = sk_list_SetComputeRootDescriptorTable,
                                        .SetGraphicsRootDescriptorTable = sk_list_SetGraphicsRootDescriptorTable,
                                        .SetComputeRoot32BitConstant = sk_list_SetComputeRoot32BitConstant,
                                        .SetGraphicsRoot32BitConstant = sk_list_SetGraphicsRoot32BitConstant,
                                        .SetComputeRoot32BitConstants = sk_list_SetComputeRoot32BitConstants,
                                        .SetGraphicsRoot32BitConstants = sk_list_SetGraphicsRoot32BitConstants,
                                        .SetComputeRootConstantBufferView = sk_list_SetComputeRootConstantBufferView,
                                        .SetGraphicsRootConstantBufferView = sk_list_SetGraphicsRootConstantBufferView,
                                        .SetComputeRootShaderResourceView = sk_list_SetComputeRootShaderResourceView,
                                        .SetGraphicsRootShaderResourceView = sk_list_SetGraphicsRootShaderResourceView,
                                        .SetComputeRootUnorderedAccessView = sk_list_SetComputeRootUnorderedAccessView,
                                        .SetGraphicsRootUnorderedAccessView = sk_list_SetGraphicsRootUnorderedAccessView,
                                        .IASetIndexBuffer = sk_list_IASetIndexBuffer,
                                        .IASetVertexBuffers = sk_list_IASetVertexBuffers,
                                        .SOSetTargets = sk_list_SOSetTargets,
                                        .OMSetRenderTargets = sk_list_OMSetRenderTargets,
                                        .ClearDepthStencilView = sk_list_ClearDepthStencilView,
                                        .ClearRenderTargetView = sk_list_ClearRenderTargetView,
                                        .ClearUnorderedAccessViewUint = sk_list_ClearUnorderedAccessViewUint,
                                        .ClearUnorderedAccessViewFloat = sk_list_ClearUnorderedAccessViewFloat,
                                        .DiscardResource = sk_list_DiscardResource,
                                        .SetMarker = sk_list_SetMarker,
                                        .BeginEvent = sk_list_BeginEvent,
                                        .EndEvent = sk_list_EndEvent,
                                        .InsertGpuMarker = sk_stub_D3D12GraphicsCommandList_InsertGpuMarker,
                                        .InsertTimingMarker = sk_stub_D3D12GraphicsCommandList_InsertTimingMarker,
                                        .ExecuteIndirect = sk_list_ExecuteIndirect,
                                        .CopyMemoryToMemoryX = sk_stub_D3D12GraphicsCommandList_CopyMemoryToMemoryX,
                                        .FillMemoryWith32BitValueX = sk_stub_D3D12GraphicsCommandList_FillMemoryWith32BitValueX,
                                        .FillMemoryWith64BitValueX = sk_stub_D3D12GraphicsCommandList_FillMemoryWith64BitValueX,
                                        .FillMemoryWith128BitValueX = sk_stub_D3D12GraphicsCommandList_FillMemoryWith128BitValueX,
                                        .SetOcclusionQueryControlX = sk_stub_D3D12GraphicsCommandList_SetOcclusionQueryControlX,
                                        .SetPerfectOcclusionQueriesX = sk_stub_D3D12GraphicsCommandList_SetPerfectOcclusionQueriesX,
                                        .SetHiStencilControlX = sk_stub_D3D12GraphicsCommandList_SetHiStencilControlX,
                                        .FlushPipelineX = sk_stub_D3D12GraphicsCommandList_FlushPipelineX,
                                        .OMSetDepthBoundsX = sk_list_OMSetDepthBoundsX,
                                        .Write32BitValueBottomOfPipeX = sk_stub_D3D12GraphicsCommandList_Write32BitValueBottomOfPipeX,
                                        .Write64BitValueBottomOfPipeX = sk_stub_D3D12GraphicsCommandList_Write64BitValueBottomOfPipeX,
                                        .Wait32BitValueX = sk_stub_D3D12GraphicsCommandList_Wait32BitValueX,
                                        .Wait64BitValueX = sk_stub_D3D12GraphicsCommandList_Wait64BitValueX,
                                        .SetPixelShaderDepthForceZOrderX = sk_stub_D3D12GraphicsCommandList_SetPixelShaderDepthForceZOrderX,
                                        .ExecuteIndirectBundleX = sk_stub_D3D12GraphicsCommandList_ExecuteIndirectBundleX,
                                        .SetupOrderedAppendCounterX = sk_stub_D3D12GraphicsCommandList_SetupOrderedAppendCounterX,
                                        .WriteGDSX = sk_stub_D3D12GraphicsCommandList_WriteGDSX,
                                        .ReadGDSX = sk_stub_D3D12GraphicsCommandList_ReadGDSX,
                                        .DispatchX = sk_list_DispatchX,
                                        .SetHiStencilStateX = sk_stub_D3D12GraphicsCommandList_SetHiStencilStateX,
                                        .RSSetMSAAParametersX = sk_stub_D3D12GraphicsCommandList_RSSetMSAAParametersX,
                                        .DrawIndexedX = sk_stub_D3D12GraphicsCommandList_DrawIndexedX,
                                        .NopX = sk_stub_D3D12GraphicsCommandList_NopX,
                                        .CopyTextureRegionX = sk_list_CopyTextureRegionX,
                                        .CopyResourceX = sk_list_CopyResourceX,
                                        .Deprecated_SetPredicationBufferX = sk_stub_D3D12GraphicsCommandList_Deprecated_SetPredicationBufferX,
                                        .Deprecated_AdvancePredicationX = sk_stub_D3D12GraphicsCommandList_Deprecated_AdvancePredicationX,
                                        .ExecuteCommandListsX = sk_stub_D3D12GraphicsCommandList_ExecuteCommandListsX,
                                        .Write32BitValueTopOfPipeX = sk_stub_D3D12GraphicsCommandList_Write32BitValueTopOfPipeX,
                                        .Write64BitValueTopOfPipeX = sk_stub_D3D12GraphicsCommandList_Write64BitValueTopOfPipeX,
                                        .Write32BitValueBottomOfShaderX = sk_stub_D3D12GraphicsCommandList_Write32BitValueBottomOfShaderX,
                                        .GetExecutionCommandSizeX = sk_stub_D3D12GraphicsCommandList_GetExecutionCommandSizeX,
                                        .CloseBundleX = sk_stub_D3D12GraphicsCommandList_CloseBundleX,
                                        .KickoffX = sk_stub_D3D12GraphicsCommandList_KickoffX,
                                        .RSSetDepthBiasX = sk_stub_D3D12GraphicsCommandList_RSSetDepthBiasX,
                                        .SetGraphicsShaderLimitsX = sk_stub_D3D12GraphicsCommandList_SetGraphicsShaderLimitsX,
                                        .SetComputeShaderLimitsX = sk_stub_D3D12GraphicsCommandList_SetComputeShaderLimitsX,
                                        .SetResourceCompressionStateX = sk_stub_D3D12GraphicsCommandList_SetResourceCompressionStateX,
                                        .DispatchMeshX = sk_list_DispatchMeshX,
                                        .DriverHintX = sk_stub_D3D12GraphicsCommandList_DriverHintX,
                                        .StartCountersX = sk_stub_D3D12GraphicsCommandList_StartCountersX,
                                        .SampleCountersX = sk_stub_D3D12GraphicsCommandList_SampleCountersX,
                                        .StopCountersX = sk_stub_D3D12GraphicsCommandList_StopCountersX,
                                        .SetDeferredPrimitiveBatchBinningX = sk_stub_D3D12GraphicsCommandList_SetDeferredPrimitiveBatchBinningX,
                                        .DeferredPrimitiveBreakBatchX = sk_stub_D3D12GraphicsCommandList_DeferredPrimitiveBreakBatchX,
                                    },
                                    .AtomicCopyBufferUINT = sk_stub_D3D12GraphicsCommandList1_AtomicCopyBufferUINT,
                                    .AtomicCopyBufferUINT64 = sk_stub_D3D12GraphicsCommandList1_AtomicCopyBufferUINT64,
                                    .OMSetDepthBounds = sk_stub_D3D12GraphicsCommandList1_OMSetDepthBounds,
                                    .SetSamplePositions = sk_stub_D3D12GraphicsCommandList1_SetSamplePositions,
                                    .ResolveSubresourceRegion = sk_stub_D3D12GraphicsCommandList1_ResolveSubresourceRegion,
                                    .SetViewInstanceMask = sk_stub_D3D12GraphicsCommandList1_SetViewInstanceMask,
                                },
                                .WriteBufferImmediate = sk_list_WriteBufferImmediate,
                            },
                            .SetProtectedResourceSession = sk_stub_D3D12GraphicsCommandList3_SetProtectedResourceSession,
                        },
                        .BeginRenderPass = sk_stub_D3D12GraphicsCommandList4_BeginRenderPass,
                        .EndRenderPass = sk_stub_D3D12GraphicsCommandList4_EndRenderPass,
                        .InitializeMetaCommand = sk_stub_D3D12GraphicsCommandList4_InitializeMetaCommand,
                        .ExecuteMetaCommand = sk_stub_D3D12GraphicsCommandList4_ExecuteMetaCommand,
                        .BuildRaytracingAccelerationStructure = sk_stub_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure,
                        .EmitRaytracingAccelerationStructurePostbuildInfo = sk_stub_D3D12GraphicsCommandList4_EmitRaytracingAccelerationStructurePostbuildInfo,
                        .CopyRaytracingAccelerationStructure = sk_stub_D3D12GraphicsCommandList4_CopyRaytracingAccelerationStructure,
                        .SetPipelineState1 = sk_stub_D3D12GraphicsCommandList4_SetPipelineState1,
                        .DispatchRays = sk_stub_D3D12GraphicsCommandList4_DispatchRays,
                        .CpuValidateResultX = sk_stub_D3D12GraphicsCommandList4_CpuValidateResultX,
                        .BuildRaytracingAccelerationStructureFromCanonicalBVH = sk_stub_D3D12GraphicsCommandList4_BuildRaytracingAccelerationStructureFromCanonicalBVH,
                    },
                    .RSSetShadingRate = sk_stub_D3D12GraphicsCommandList5_RSSetShadingRate,
                    .RSSetShadingRateImage = sk_stub_D3D12GraphicsCommandList5_RSSetShadingRateImage,
                    .RSSetShadingRateX = sk_stub_D3D12GraphicsCommandList5_RSSetShadingRateX,
                },
                .DispatchMesh = sk_stub_D3D12GraphicsCommandList6_DispatchMesh,
                .BuildRaytracingAccelerationStructureBatchedX = sk_stub_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatchedX,
                .SyncTopOfPipeX = sk_list_SyncTopOfPipeX,
                .SyncBottomOfPipeX = sk_list_SyncBottomOfPipeX,
                .BuildRaytracingAccelerationStructureBatched2X = sk_stub_D3D12GraphicsCommandList6_BuildRaytracingAccelerationStructureBatched2X,
                .DispatchRaysX = sk_stub_D3D12GraphicsCommandList6_DispatchRaysX,
                .PrefetchMemoryX = sk_stub_D3D12GraphicsCommandList6_PrefetchMemoryX,
                .PrefetchPipelineStateX = sk_stub_D3D12GraphicsCommandList6_PrefetchPipelineStateX,
                .Write32BitValueBottomOfPipe2X = sk_stub_D3D12GraphicsCommandList6_Write32BitValueBottomOfPipe2X,
                .Write64BitValueBottomOfPipe2X = sk_stub_D3D12GraphicsCommandList6_Write64BitValueBottomOfPipe2X,
                .ResetX = sk_list_ResetX,
                .ResourceBarrierX = sk_list_ResourceBarrierX,
                .SetShaderScratchSpaceX = sk_stub_D3D12GraphicsCommandList6_SetShaderScratchSpaceX,
                .OMSetSampleMaskX = sk_stub_D3D12GraphicsCommandList6_OMSetSampleMaskX,
                .WritePRTLODStatisticsX = sk_stub_D3D12GraphicsCommandList6_WritePRTLODStatisticsX,
                .EnableLiveDebuggingX = sk_stub_D3D12GraphicsCommandList6_EnableLiveDebuggingX,
                .SetComputeShaderLaunchParametersX = sk_stub_D3D12GraphicsCommandList6_SetComputeShaderLaunchParametersX,
            },
            .Barrier = sk_stub_D3D12GraphicsCommandList7_Barrier,
        },
        .OMSetFrontAndBackStencilRef = sk_stub_D3D12GraphicsCommandList8_OMSetFrontAndBackStencilRef,
        .AllocateFromCommandAllocatorX = sk_stub_D3D12GraphicsCommandList8_AllocateFromCommandAllocatorX,
        .RehydrateRaytracingAccelerationStructureBatchedX = sk_stub_D3D12GraphicsCommandList8_RehydrateRaytracingAccelerationStructureBatchedX,
    };

const D3D12RootSignature_Function_Table sk_rootsig_table =
    {
        .DeviceChildFunction = {
            .ObjectFunction = {
                .UnknownFunction = {
                    .QueryInterface = sk_rootsig_QueryInterface,
                    .AddRef = sk_rootsig_AddRef,
                    .Release = sk_rootsig_Release,
                },
                .GetPrivateData = sk_object_GetPrivateData,
                .SetPrivateData = sk_object_SetPrivateData,
                .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                .SetName = sk_object_SetName,
            },
            .GetDevice = sk_child_GetDevice,
        },
        .GetComputeDescriptorX = sk_rootsig_GetComputeDescriptorX,
    };

const D3D12Fence_Function_Table sk_fence_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_fence_QueryInterface,
                        .AddRef = sk_fence_AddRef,
                        .Release = sk_fence_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .GetCompletedValue = sk_fence_GetCompletedValue,
        .SetEventOnCompletion = sk_fence_SetEventOnCompletion,
        .Signal = sk_fence_Signal,
    };

const D3D12Heap_Function_Table sk_d3d12_heap_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_d3d12heap_QueryInterface,
                        .AddRef = sk_d3d12heap_AddRef,
                        .Release = sk_d3d12heap_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .GetDesc = sk_d3d12heap_GetDesc,
    };

const D3D12QueryHeap_Function_Table sk_queryheap_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_queryheap_QueryInterface,
                        .AddRef = sk_queryheap_AddRef,
                        .Release = sk_queryheap_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
    };

const D3D12CommandSignature_Function_Table sk_cmdsig_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_cmdsig_QueryInterface,
                        .AddRef = sk_cmdsig_AddRef,
                        .Release = sk_cmdsig_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
    };

const D3D12PipelineState_Function_Table sk_pso_table =
    {
        .PageableFunction = {
            .DeviceChildFunction = {
                .ObjectFunction = {
                    .UnknownFunction = {
                        .QueryInterface = sk_pso_QueryInterface,
                        .AddRef = sk_pso_AddRef,
                        .Release = sk_pso_Release,
                    },
                    .GetPrivateData = sk_object_GetPrivateData,
                    .SetPrivateData = sk_object_SetPrivateData,
                    .SetPrivateDataInterface = sk_object_SetPrivateDataInterface,
                    .SetName = sk_object_SetName,
                },
                .GetDevice = sk_child_GetDevice,
            },
        },
        .GetCachedBlob = sk_pso_GetCachedBlob,
        .GetGraphicsDesc = sk_stub_D3D12PipelineState_GetGraphicsDesc,
        .GetComputeDesc = sk_stub_D3D12PipelineState_GetComputeDesc,
        .GetInformationX = sk_stub_D3D12PipelineState_GetInformationX,
        .SetOptionX = sk_stub_D3D12PipelineState_SetOptionX,
        .PatchShadersX = sk_stub_D3D12PipelineState_PatchShadersX,
    };

