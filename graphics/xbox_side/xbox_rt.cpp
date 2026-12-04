#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"
#include "../neutral/neutral.h"
#include "../neutral/neutral_api.h"
#include "xbox_objects.h"

extern void sk_xbox_log(const char* message);
extern sk_pc_api* sk_xbox_api(void);

static_assert(sizeof(D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS) == SK_LAYOUT_RT_INPUTS, "Xbox RT inputs layout equals the PC layout the neutral API carries");
static_assert(sizeof(D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC) == SK_LAYOUT_RT_BUILD_DESC, "Xbox RT build desc layout equals the PC layout");
static_assert(sizeof(D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO) == SK_LAYOUT_RT_PREBUILD_INFO, "Xbox RT prebuild info layout equals the PC layout");
static_assert(sizeof(D3D12_RAYTRACING_GEOMETRY_DESC) == SK_LAYOUT_RT_GEOMETRY_DESC, "Xbox RT geometry desc layout equals the PC layout");
static_assert(sizeof(D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC) == SK_LAYOUT_RT_POSTBUILD_INFO_DESC, "Xbox RT postbuild info desc layout equals the PC layout");
static_assert(sizeof(D3D12_RAYTRACING_INSTANCE_DESC) == 64, "Xbox RT instance desc layout");
static_assert(sizeof(D3D12XBOX_XDXR_STREAM_DESC) == SK_LAYOUT_RT_STREAM_DESC, "Xbox RT stream desc layout");
static_assert(sizeof(D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS1) == 16, "the XDXR stream walk steps whole 16-byte subobjects");
static_assert(sizeof(D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS2) == 16, "the XDXR stream walk steps whole 16-byte subobjects");
static_assert(sizeof(D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS3) == 16, "the XDXR stream walk steps whole 16-byte subobjects");

namespace {

constexpr UINT kDehydrateFlag = 0x40000000u;
constexpr UINT kKnownBuildFlags = 0x3fu;
constexpr SIZE_T kSubobjectBytes = 16;
const UINT kOfflineStatisticsType = 0x10u;

struct rt_counters
{
    volatile LONG64 prebuild_calls;
    volatile LONG64 prebuild_answered;
    volatile LONG64 prebuild_refused;
    volatile LONG64 builds;
    volatile LONG64 blas;
    volatile LONG64 tlas;
    volatile LONG64 geometries;
    volatile LONG64 triangles;
    volatile LONG64 aabbs;
    volatile LONG64 instances;
    volatile LONG64 build_refused;
    volatile LONG64 copy_calls;
    volatile LONG64 copy_refused;
    volatile LONG64 postbuild_calls;
    volatile LONG64 arena_builds;
    volatile LONG64 zero_size_prebuilds;
};

rt_counters g_rt;
PVOID g_refused[16];

void refuse_once(const char* reason)
{
    const PVOID key = const_cast<char*>(reason);
    for (int i = 0; i < 16; ++i)
    {
        const PVOID seen = g_refused[i];
        if (seen == key)
            return;
        if (!seen && InterlockedCompareExchangePointer(&g_refused[i], key, nullptr) == nullptr)
        {
            char line[400];
            if (_snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit rt: refusing an Xbox input the PC device cannot represent: %s (logged once)", reason) > 0)
                sk_xbox_log(line);
            return;
        }
    }
}

bool stream_maps(const D3D12XBOX_XDXR_STREAM_DESC* stream, UINT* instance_override, const char** why)
{
    *instance_override = 0;
    *why = nullptr;
    if (!stream || stream->SizeInBytes == 0)
        return true;
    if (!stream->pXdxrStreamDesc)
    {
        *why = "XDXR stream carries bytes but no pointer";
        return false;
    }
    if (stream->SizeInBytes % kSubobjectBytes)
    {
        *why = "XDXR stream is not a whole number of 16-byte subobjects";
        return false;
    }
    const unsigned char* base = static_cast<const unsigned char*>(stream->pXdxrStreamDesc);
    const SIZE_T count = stream->SizeInBytes / kSubobjectBytes;
    for (SIZE_T i = 0; i < count; ++i)
    {
        const unsigned char* block = base + i * kSubobjectBytes;
        UINT type = 0;
        memcpy(&type, block, sizeof(type));
        switch (type)
        {
        case D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_SUBOBJECT_TYPE_PARAMS1:
        {
            D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS1 defaults;
            D3D12XboxMakeDefault_D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS1(&defaults);
            if (memcmp(block, &defaults, kSubobjectBytes) != 0)
            {
                *why = "XDXR PARAMS1 carries non-default box or treelet tuning";
                return false;
            }
        }
        break;
        case D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_SUBOBJECT_TYPE_PARAMS2:
        {
            D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS2 got;
            D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS2 defaults;
            memcpy(&got, block, kSubobjectBytes);
            D3D12XboxMakeDefault_D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS2(&defaults);
            if (got.TriangleSplitFactor != defaults.TriangleSplitFactor || got.OfflineBuilderOptionsNumThreads != defaults.OfflineBuilderOptionsNumThreads
                || got.KDOPTesselationFactorN != defaults.KDOPTesselationFactorN || got.DisableTLASOptimization1 != defaults.DisableTLASOptimization1
                || got.EnableAutomaticBLASRotation != defaults.EnableAutomaticBLASRotation)
            {
                *why = "XDXR PARAMS2 carries non-default builder tuning";
                return false;
            }
            *instance_override = got.NumberOfElementsAllocated;
        }
        break;
        case D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_SUBOBJECT_TYPE_PARAMS3:
        {
            D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_PARAMS3 got;
            memcpy(&got, block, kSubobjectBytes);
            if (got.NumExtraElementsForInstanceSplitting != 0xFFFFFFFFu || got.InstanceSplit16Fraction != -1.0f || got.IsolateSARatio != 0.0f)
            {
                *why = "XDXR PARAMS3 asks for instance splitting";
                return false;
            }
        }
        break;
        default:
            *why = "XDXR stream subobject type the kit does not know";
            return false;
        }
    }
    return true;
}

const char* inputs_refusal(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs)
{
    if (inputs.Type != D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL && inputs.Type != D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL)
        return "acceleration structure type is neither TOP_LEVEL nor BOTTOM_LEVEL";
    if (inputs.Flags & kDehydrateFlag)
        return "DEHYDRATE build flag has no PC equivalent";
    if (inputs.Flags & ~kKnownBuildFlags)
        return "build flag outside the PC set";
    if (inputs.NumDescs == 0)
        return "NumDescs is zero";
    if (inputs.DescsLayout != D3D12_ELEMENTS_LAYOUT_ARRAY && inputs.DescsLayout != D3D12_ELEMENTS_LAYOUT_ARRAY_OF_POINTERS)
        return "DescsLayout is neither ARRAY nor ARRAY_OF_POINTERS";
    if (inputs.Type == D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL && !inputs.pGeometryDescs)
        return "BLAS without geometry descs";
    return nullptr;
}

SIZE_T count_geometry(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs, LONG64* aabbs)
{
    *aabbs = 0;
    if (inputs.Type != D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL || !inputs.pGeometryDescs)
        return 0;
    SIZE_T triangles = 0;
    for (UINT i = 0; i < inputs.NumDescs; ++i)
    {
        const D3D12_RAYTRACING_GEOMETRY_DESC* geometry = inputs.DescsLayout == D3D12_ELEMENTS_LAYOUT_ARRAY_OF_POINTERS
            ? inputs.ppGeometryDescs[i]
            : inputs.pGeometryDescs + i;
        if (!geometry)
            continue;
        if (geometry->Type == D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES)
            triangles += geometry->Triangles.IndexCount ? geometry->Triangles.IndexCount / 3 : geometry->Triangles.VertexCount / 3;
        else if (geometry->Type == D3D12_RAYTRACING_GEOMETRY_TYPE_PROCEDURAL_PRIMITIVE_AABBS)
            *aabbs += static_cast<LONG64>(geometry->AABBs.AABBCount);
    }
    return triangles;
}

void log_build(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC& desc)
{
    const bool tlas = desc.Inputs.Type == D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    LONG64 aabbs = 0;
    const SIZE_T triangles = count_geometry(desc.Inputs, &aabbs);
    InterlockedExchangeAdd64(&g_rt.geometries, tlas ? 0 : static_cast<LONG64>(desc.Inputs.NumDescs));
    InterlockedExchangeAdd64(&g_rt.triangles, static_cast<LONG64>(triangles));
    InterlockedExchangeAdd64(&g_rt.aabbs, aabbs);
    InterlockedExchangeAdd64(&g_rt.instances, tlas ? static_cast<LONG64>(desc.Inputs.NumDescs) : 0);
    InterlockedIncrement64(tlas ? &g_rt.tlas : &g_rt.blas);
    const LONG64 index = InterlockedIncrement64(&g_rt.builds);
    if (index > 16 && (index % 64) != 0)
        return;
    char line[400];
    if (_snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit rt: build #%lld %s descs=%u layout=%u flags=0x%x triangles=%llu aabbs=%lld instances=%llu dst=0x%llx scratch=0x%llx",
            static_cast<long long>(index), tlas ? "TLAS" : "BLAS", desc.Inputs.NumDescs, static_cast<unsigned>(desc.Inputs.DescsLayout), static_cast<unsigned>(desc.Inputs.Flags),
            static_cast<unsigned long long>(triangles), static_cast<long long>(aabbs), static_cast<unsigned long long>(tlas ? desc.Inputs.NumDescs : 0),
            static_cast<unsigned long long>(desc.DestAccelerationStructureData), static_cast<unsigned long long>(desc.ScratchAccelerationStructureData)) > 0)
        sk_xbox_log(line);
}

HRESULT build_one(sk_pc_object* pc_list, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC& desc, const D3D12XBOX_XDXR_STREAM_DESC* stream,
    UINT postbuild_count, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* postbuild)
{
    if (!pc_list || !sk_xbox_api())
        return E_FAIL;
    UINT instance_override = 0;
    const char* why = nullptr;
    if (!stream_maps(stream, &instance_override, &why))
    {
        InterlockedIncrement64(&g_rt.build_refused);
        refuse_once(why);
        return S_FALSE;
    }
    if (postbuild && postbuild_count)
    {
        for (UINT i = 0; i < postbuild_count; ++i)
        {
            if (static_cast<UINT>(postbuild[i].InfoType) == kOfflineStatisticsType)
            {
                InterlockedIncrement64(&g_rt.build_refused);
                refuse_once("OFFLINE_STATISTICS postbuild info has no PC equivalent");
                return S_FALSE;
            }
        }
    }
    const char* input_why = inputs_refusal(desc.Inputs);
    if (input_why)
    {
        InterlockedIncrement64(&g_rt.build_refused);
        refuse_once(input_why);
        return S_FALSE;
    }
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC pc_desc;
    memcpy(&pc_desc, &desc, sizeof(pc_desc));
    log_build(pc_desc);
    return static_cast<HRESULT>(sk_xbox_api()->list_rt_build(pc_list, &pc_desc, postbuild_count, postbuild));
}

sk_pc_object* pc_of(void* xbox_object)
{
    return xbox_object ? sk_wrap_of(xbox_object)->pc : nullptr;
}

HRESULT prebuild(sk_pc_object* pc_device, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs, const D3D12XBOX_XDXR_STREAM_DESC* stream,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info)
{
    if (!info)
        return E_POINTER;
    memset(info, 0, sizeof(*info));
    InterlockedIncrement64(&g_rt.prebuild_calls);
    if (!pc_device || !inputs || !sk_xbox_api())
    {
        InterlockedIncrement64(&g_rt.prebuild_refused);
        refuse_once("prebuild asked without a PC device or inputs");
        return E_FAIL;
    }
    UINT instance_override = 0;
    const char* why = nullptr;
    if (!stream_maps(stream, &instance_override, &why))
    {
        InterlockedIncrement64(&g_rt.prebuild_refused);
        refuse_once(why);
        return S_FALSE;
    }
    const char* input_why = inputs_refusal(*inputs);
    if (input_why)
    {
        InterlockedIncrement64(&g_rt.prebuild_refused);
        refuse_once(input_why);
        return S_FALSE;
    }
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS pc_inputs;
    memcpy(&pc_inputs, inputs, sizeof(pc_inputs));
    HRESULT hr = static_cast<HRESULT>(sk_xbox_api()->device_rt_prebuild_info(pc_device, &pc_inputs, instance_override, info));
    if (FAILED(hr) || (!info->ResultDataMaxSizeInBytes && !info->ScratchDataSizeInBytes))
    {
        memset(info, 0, sizeof(*info));
        InterlockedIncrement64(&g_rt.zero_size_prebuilds);
        refuse_once("the PC device answered the prebuild info with zero sizes");
        return FAILED(hr) ? hr : S_FALSE;
    }
    InterlockedIncrement64(&g_rt.prebuild_answered);
    if (g_rt.prebuild_answered <= 16)
    {
        char line[400];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit rt: prebuild #%lld %s descs=%u flags=0x%x result=%llu scratch=%llu update=%llu",
                static_cast<long long>(g_rt.prebuild_answered), pc_inputs.Type == D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL ? "TLAS" : "BLAS",
                pc_inputs.NumDescs, static_cast<unsigned>(pc_inputs.Flags), static_cast<unsigned long long>(info->ResultDataMaxSizeInBytes),
                static_cast<unsigned long long>(info->ScratchDataSizeInBytes), static_cast<unsigned long long>(info->UpdateScratchDataSizeInBytes)) > 0)
            sk_xbox_log(line);
    }
    return S_OK;
}

}

extern "C" {

HRESULT D3DAPI sk_rt_prebuild_info(void* xbox_device, const void* xbox_inputs, const void* xbox_stream, void* out_info)
{
    return prebuild(pc_of(xbox_device), static_cast<const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS*>(xbox_inputs),
        static_cast<const D3D12XBOX_XDXR_STREAM_DESC*>(xbox_stream), static_cast<D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO*>(out_info));
}

HRESULT D3DAPI sk_rt_build_batched(void* xbox_list, unsigned count, const void* xbox_descs)
{
    if (!count || !xbox_descs)
        return E_POINTER;
    sk_pc_object* pc_list = pc_of(xbox_list);
    const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* descs = static_cast<const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2*>(xbox_descs);
    unsigned built = 0;
    unsigned refused = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        const HRESULT hr = build_one(pc_list, descs[i].Desc, &descs[i].ExtraOptions, descs[i].NumPostbuildInfoDescs, descs[i].pPostbuildInfoDescs);
        if (hr == S_OK)
            ++built;
        else
            ++refused;
    }
    if (refused)
    {
        char line[300];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit rt: batched build of %u descs ran %u and refused %u (see the refusal lines above)", count, built, refused) > 0)
            sk_xbox_log(line);
        return refused == count ? S_FALSE : S_OK;
    }
    return S_OK;
}

HRESULT D3DAPI sk_rt_copy_as(void* xbox_list, unsigned long long dst, unsigned long long src, unsigned mode)
{
    InterlockedIncrement64(&g_rt.copy_calls);
    if (mode > D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_DESERIALIZE)
    {
        InterlockedIncrement64(&g_rt.copy_refused);
        refuse_once("copy mode is an Xbox-only compress/serialize variant");
        return S_FALSE;
    }
    sk_pc_object* pc_list = pc_of(xbox_list);
    if (!pc_list || !sk_xbox_api())
        return E_FAIL;
    return static_cast<HRESULT>(sk_xbox_api()->list_rt_copy(pc_list, dst, src, mode));
}

void D3DAPI sk_rt_stats(void* out)
{
    if (!out)
        return;
    uint64_t* values = static_cast<uint64_t*>(out);
    values[0] = static_cast<uint64_t>(g_rt.prebuild_calls);
    values[1] = static_cast<uint64_t>(g_rt.prebuild_answered);
    values[2] = static_cast<uint64_t>(g_rt.prebuild_refused);
    values[3] = static_cast<uint64_t>(g_rt.builds);
    values[4] = static_cast<uint64_t>(g_rt.blas);
    values[5] = static_cast<uint64_t>(g_rt.tlas);
    values[6] = static_cast<uint64_t>(g_rt.geometries);
    values[7] = static_cast<uint64_t>(g_rt.triangles);
    values[8] = static_cast<uint64_t>(g_rt.aabbs);
    values[9] = static_cast<uint64_t>(g_rt.instances);
    values[10] = static_cast<uint64_t>(g_rt.build_refused);
    values[11] = static_cast<uint64_t>(g_rt.copy_calls);
    values[12] = static_cast<uint64_t>(g_rt.copy_refused);
    values[13] = static_cast<uint64_t>(g_rt.postbuild_calls);
    values[14] = static_cast<uint64_t>(g_rt.zero_size_prebuilds);
    values[15] = 0;
}

void D3DAPI sk_device_rt_prebuild(ID3D12Device5* pDevice, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* pDesc, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* pInfo)
{
    prebuild(pc_of(pDevice), pDesc, nullptr, pInfo);
}

void D3DAPI sk_device_rt_prebuild_x(ID3D12Device8* pDevice, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* pInputs, const D3D12XBOX_XDXR_STREAM_DESC* pExtraOptions,
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* pInfo)
{
    prebuild(pc_of(pDevice), pInputs, pExtraOptions, pInfo);
}

void D3DAPI sk_list_rt_build(ID3D12GraphicsCommandList4* pCommandList, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* pDesc,
    UINT NumPostbuildInfoDescs, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* pPostbuildInfoDescs)
{
    if (!pDesc)
        return;
    build_one(pc_of(pCommandList), *pDesc, nullptr, NumPostbuildInfoDescs, pPostbuildInfoDescs);
}

void D3DAPI sk_list_rt_build_batched(ID3D12GraphicsCommandList6* pCommandList, UINT NumBuildDescs, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC* pDescs)
{
    if (!NumBuildDescs || !pDescs)
        return;
    sk_pc_object* pc_list = pc_of(pCommandList);
    for (UINT i = 0; i < NumBuildDescs; ++i)
        build_one(pc_list, pDescs[i].Desc, nullptr, pDescs[i].NumPostbuildInfoDescs, pDescs[i].pPostbuildInfoDescs);
}

void D3DAPI sk_list_rt_build_batched2(ID3D12GraphicsCommandList6* pCommandList, UINT NumBuildDescs, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* pDescs)
{
    if (!NumBuildDescs || !pDescs)
        return;
    sk_pc_object* pc_list = pc_of(pCommandList);
    for (UINT i = 0; i < NumBuildDescs; ++i)
        build_one(pc_list, pDescs[i].Desc, &pDescs[i].ExtraOptions, pDescs[i].NumPostbuildInfoDescs, pDescs[i].pPostbuildInfoDescs);
}

void D3DAPI sk_list_rt_copy(ID3D12GraphicsCommandList4* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS DestAccelerationStructureData,
    D3D12_GPU_VIRTUAL_ADDRESS SourceAccelerationStructureData, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE Mode)
{
    InterlockedIncrement64(&g_rt.copy_calls);
    if (static_cast<unsigned>(Mode) > D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_DESERIALIZE)
    {
        InterlockedIncrement64(&g_rt.copy_refused);
        refuse_once("copy mode is an Xbox-only compress/serialize variant");
        return;
    }
    sk_pc_object* pc_list = pc_of(pCommandList);
    if (!pc_list || !sk_xbox_api())
        return;
    sk_xbox_api()->list_rt_copy(pc_list, DestAccelerationStructureData, SourceAccelerationStructureData, static_cast<unsigned>(Mode));
}

void D3DAPI sk_list_rt_emit_postbuild(ID3D12GraphicsCommandList4* pCommandList, const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* pDesc,
    UINT NumSourceAccelerationStructures, const D3D12_GPU_VIRTUAL_ADDRESS* pSourceAccelerationStructureData)
{
    InterlockedIncrement64(&g_rt.postbuild_calls);
    if (!pDesc || !NumSourceAccelerationStructures || !pSourceAccelerationStructureData)
        return;
    if (static_cast<UINT>(pDesc->InfoType) == kOfflineStatisticsType)
    {
        refuse_once("OFFLINE_STATISTICS postbuild info has no PC equivalent");
        return;
    }
    sk_pc_object* pc_list = pc_of(pCommandList);
    if (!pc_list || !sk_xbox_api())
        return;
    sk_xbox_api()->list_rt_emit_postbuild(pc_list, pDesc, NumSourceAccelerationStructures, pSourceAccelerationStructureData);
}

}
