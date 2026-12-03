#include "graphics_bvh_types.h"

XboxBvhBuilder::XboxBvhBuilder(ID3D12Device11* device, bool)
    : device(device), morton64(false), reserved{}
{
}

XboxBvhBuilder::~XboxBvhBuilder()
{
    device = nullptr;
    morton64 = false;
}

void XboxBvhBuilder::Set64BitMortonCodes(bool enabled)
{
    morton64 = enabled;
}

void XboxBvhBuilder::BuildRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList6* list, UINT32 count, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* descs)
{
    (void)list; (void)count; (void)descs;
    SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::BuildRaytracingAccelerationStructureBatched2X");
}

void XboxBvhBuilder::CopyRaytracingAccelerationStructure(ID3D12GraphicsCommandList4* list, UINT64 dst, UINT64 src, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE mode)
{
    (void)list; (void)dst; (void)src; (void)mode;
    SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::CopyRaytracingAccelerationStructure");
}

namespace {
constexpr unsigned long long kPrebuildUpperBound = 32ull * 1024ull * 1024ull;
}

void XboxBvhBuilder::GetRaytracingAccelerationStructurePrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs, const D3D12XBOX_XDXR_STREAM_DESC* stream, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info)
{
    (void)inputs; (void)stream;
    if (!info)
        return;
    info->ResultDataMaxSizeInBytes = kPrebuildUpperBound;
    info->ScratchDataSizeInBytes = kPrebuildUpperBound;
    info->UpdateScratchDataSizeInBytes = kPrebuildUpperBound;
    OutputDebugStringA("scarlett-kit: XboxBvhBuilder prebuild info answered with the fixed 32 MiB upper bound (the build path is still a stub)\n");
}

HRESULT XboxBvhBuilder::RehydrateRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList8* list, UINT32 count, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* descs, const UINT64* memory)
{
    (void)list; (void)count; (void)descs; (void)memory;
    SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::RehydrateRaytracingAccelerationStructureBatched2X");
    return E_NOTIMPL;
}
