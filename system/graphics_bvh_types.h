#pragma once
#include <stdint.h>

extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char* outputString);

typedef unsigned __int64 UINT64;
typedef unsigned int UINT32;
typedef long HRESULT;

#define E_NOTIMPL ((HRESULT)0x80004001L)

typedef struct ID3D12Device11 ID3D12Device11;
typedef struct ID3D12GraphicsCommandList4 ID3D12GraphicsCommandList4;
typedef struct ID3D12GraphicsCommandList6 ID3D12GraphicsCommandList6;
typedef struct ID3D12GraphicsCommandList8 ID3D12GraphicsCommandList8;

typedef enum D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE {
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_CLONE = 0,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_COMPACT = 1,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_VISUALIZATION = 2,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_SERIALIZE = 3,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_DESERIALIZE = 4
} D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE;

typedef struct D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO {
    UINT64 ResultDataMaxSizeInBytes;
    UINT64 ScratchDataSizeInBytes;
    UINT64 UpdateScratchDataSizeInBytes;
} D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO;

typedef struct D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS;
typedef struct D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC;
typedef struct D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2 D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2;
typedef struct D3D12XBOX_XDXR_STREAM_DESC D3D12XBOX_XDXR_STREAM_DESC;

#define SCARLETT_KIT_UNSUPPORTED(component) OutputDebugStringA("scarlett-kit: " component " is not implemented on PC\n")

class XboxBvhBuilder {
public:
    XboxBvhBuilder(ID3D12Device11* device, bool driverOnly);
    ~XboxBvhBuilder();
    void BuildRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList6* list, UINT32 count, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* descs);
    void CopyRaytracingAccelerationStructure(ID3D12GraphicsCommandList4* list, UINT64 dst, UINT64 src, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE mode);
    void GetRaytracingAccelerationStructurePrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs, const D3D12XBOX_XDXR_STREAM_DESC* stream, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info);
    HRESULT RehydrateRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList8* list, UINT32 count, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* descs, const UINT64* memory);
    void Set64BitMortonCodes(bool enabled);
private:
    ID3D12Device11* device;
    bool morton64;
    [[maybe_unused]] unsigned char reserved[15];
};

static_assert(sizeof(XboxBvhBuilder) == 24, "the title allocates one 24-byte builder object");
