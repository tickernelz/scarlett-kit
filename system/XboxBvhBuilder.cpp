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

void XboxBvhBuilder::GetRaytracingAccelerationStructurePrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs, const D3D12XBOX_XDXR_STREAM_DESC* stream, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info)
{
    (void)inputs; (void)stream;
    if (info) {
        info->ResultDataMaxSizeInBytes = 0;
        info->ScratchDataSizeInBytes = 0;
        info->UpdateScratchDataSizeInBytes = 0;
    }
    SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::GetRaytracingAccelerationStructurePrebuildInfo");
}

HRESULT XboxBvhBuilder::RehydrateRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList8* list, UINT32 count, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* descs, const UINT64* memory)
{
    (void)list; (void)count; (void)descs; (void)memory;
    SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::RehydrateRaytracingAccelerationStructureBatched2X");
    return E_NOTIMPL;
}
