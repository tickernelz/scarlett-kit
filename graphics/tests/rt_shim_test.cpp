#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm_config)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef ULONGLONG(*sk_pfn_u64)(void);
typedef HRESULT(*sk_pfn_rt_prebuild)(void* device, const void* inputs, const void* stream, void* out_info);
typedef void (*sk_pfn_rt_stats)(void* out_16_u64);

static int sk_failures;
#define CHECK(cond) do { if (!(cond)) { printf("RT: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

enum
{
    STAT_PREBUILD_CALLS,
    STAT_PREBUILD_ANSWERED,
    STAT_PREBUILD_REFUSED,
    STAT_BUILDS,
    STAT_BLAS,
    STAT_TLAS,
    STAT_GEOMETRIES,
    STAT_TRIANGLES,
    STAT_AABBS,
    STAT_INSTANCES,
    STAT_BUILD_REFUSED,
    STAT_COPY_CALLS,
    STAT_COPY_REFUSED,
    STAT_POSTBUILD_CALLS,
    STAT_ZERO_PREBUILD,
    STAT_RESERVED,
};

static D3D12_HEAP_PROPERTIES heap_properties(D3D12_HEAP_TYPE type)
{
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = type;
    return hp;
}

static D3D12_RESOURCE_DESC buffer_desc(UINT64 bytes, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = flags;
    return desc;
}

static ID3D12Resource* make_buffer(ID3D12Device11* dev, UINT64 bytes, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state, D3D12_HEAP_TYPE heap)
{
    D3D12_HEAP_PROPERTIES hp = heap_properties(heap);
    D3D12_RESOURCE_DESC desc = buffer_desc(bytes, flags);
    ID3D12Resource* res = nullptr;
    const HRESULT hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&res));
    printf("RT: CreateCommittedResource(bytes=%llu flags=0x%x state=0x%x heap=%u) hr=0x%08lx res=%p\n",
        (unsigned long long)bytes, (unsigned)flags, (unsigned)state, (unsigned)heap, (unsigned long)hr, (void*)res);
    CHECK(SUCCEEDED(hr) && res);
    return res;
}

static bool write_upload(ID3D12Resource* res, const void* data, UINT64 bytes)
{
    void* mapped = nullptr;
    D3D12_RANGE read_range = { 0, 0 };
    if (FAILED(res->Map(0, &read_range, &mapped)) || !mapped)
        return false;
    memcpy(mapped, data, (size_t)bytes);
    res->Unmap(0, nullptr);
    return true;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    if (!shim)
    {
        printf("RT: FAIL LoadLibraryA(d3d12_xs.dll) err=%lu\n", GetLastError());
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm_config vm_config = reinterpret_cast<sk_pfn_vm_config>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    sk_pfn_rt_prebuild rt_prebuild = reinterpret_cast<sk_pfn_rt_prebuild>(GetProcAddress(shim, "sk_rt_prebuild_info"));
    sk_pfn_rt_stats rt_stats = reinterpret_cast<sk_pfn_rt_stats>(GetProcAddress(shim, "sk_rt_stats"));
    CHECK(create_device != nullptr);
    CHECK(vm_config != nullptr);
    if (!create_device || !vm_config)
        return 1;

    HMODULE xmem = LoadLibraryA("xmem.dll");
    CHECK(xmem != nullptr);
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    const HRESULT hr_vm = vm_config(&vm);
    printf("RT: D3D12ConfigureVirtualMemoryX hr=0x%08lx range=0x%llx..0x%llx\n", (unsigned long)hr_vm,
        (unsigned long long)vm.MinimumValidGraphicsAddress, (unsigned long long)vm.MaximumValidGraphicsAddress);
    CHECK(SUCCEEDED(hr_vm));

    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    ID3D12Device11* dev = nullptr;
    const HRESULT hr_device = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    printf("RT: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)hr_device, (void*)dev);
    CHECK(SUCCEEDED(hr_device) && dev);
    if (!dev)
        return 1;

    D3D12_COMMAND_QUEUE_DESC queue_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    ID3D12CommandQueue* queue = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommandQueue(&queue_desc, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue))) && queue);
    ID3D12CommandAllocator* alloc = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc))) && alloc);
    D3D12XBOX_COMMAND_LIST_DESC list_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    ID3D12GraphicsCommandList6* list = nullptr;
    CHECK(SUCCEEDED(dev->CreateCommandListX(&list_desc, alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list))) && list);
    if (!queue || !alloc || !list)
        return 1;

    const float vertices[9] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
    ID3D12Resource* vertex_buffer = make_buffer(dev, sizeof(vertices), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
    if (!vertex_buffer)
        return 1;
    CHECK(write_upload(vertex_buffer, vertices, sizeof(vertices)));

    D3D12_RAYTRACING_GEOMETRY_DESC geometry;
    memset(&geometry, 0, sizeof(geometry));
    geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
    geometry.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
    geometry.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
    geometry.Triangles.VertexCount = 3;
    geometry.Triangles.VertexBuffer.StartAddress = vertex_buffer->GetGPUVirtualAddress();
    geometry.Triangles.VertexBuffer.StrideInBytes = 12;

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS blas_inputs;
    memset(&blas_inputs, 0, sizeof(blas_inputs));
    blas_inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    blas_inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
    blas_inputs.NumDescs = 1;
    blas_inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
    blas_inputs.pGeometryDescs = &geometry;

    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO blas_info;
    memset(&blas_info, 0, sizeof(blas_info));
    dev->GetRaytracingAccelerationStructurePrebuildInfo(&blas_inputs, &blas_info);
    printf("RT: BLAS prebuild result=%llu scratch=%llu update=%llu\n", (unsigned long long)blas_info.ResultDataMaxSizeInBytes,
        (unsigned long long)blas_info.ScratchDataSizeInBytes, (unsigned long long)blas_info.UpdateScratchDataSizeInBytes);
    CHECK(blas_info.ResultDataMaxSizeInBytes > 0 && blas_info.ScratchDataSizeInBytes > 0);
    if (!blas_info.ResultDataMaxSizeInBytes)
        return 1;

    ID3D12Resource* blas = make_buffer(dev, blas_info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE,
        D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_HEAP_TYPE_DEFAULT);
    ID3D12Resource* blas_scratch = make_buffer(dev, blas_info.ScratchDataSizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
        D3D12_RESOURCE_STATE_COMMON, D3D12_HEAP_TYPE_DEFAULT);
    if (!blas || !blas_scratch)
        return 1;

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC blas_desc;
    memset(&blas_desc, 0, sizeof(blas_desc));
    blas_desc.DestAccelerationStructureData = blas->GetGPUVirtualAddress();
    blas_desc.Inputs = blas_inputs;
    blas_desc.ScratchAccelerationStructureData = blas_scratch->GetGPUVirtualAddress();
    list->BuildRaytracingAccelerationStructure(&blas_desc, 0, nullptr);

    D3D12_RAYTRACING_INSTANCE_DESC instance;
    memset(&instance, 0, sizeof(instance));
    instance.Transform[0][0] = 1.0f;
    instance.Transform[1][1] = 1.0f;
    instance.Transform[2][2] = 1.0f;
    instance.InstanceID = 0;
    instance.InstanceMask = 0xFF;
    instance.Flags = D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE;
    instance.AccelerationStructure = blas->GetGPUVirtualAddress();
    ID3D12Resource* instances = make_buffer(dev, sizeof(instance), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
    if (!instances)
        return 1;
    CHECK(write_upload(instances, &instance, sizeof(instance)));

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS tlas_inputs;
    memset(&tlas_inputs, 0, sizeof(tlas_inputs));
    tlas_inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tlas_inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
    tlas_inputs.NumDescs = 1;
    tlas_inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
    tlas_inputs.InstanceDescs = instances->GetGPUVirtualAddress();

    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO tlas_info;
    memset(&tlas_info, 0, sizeof(tlas_info));
    dev->GetRaytracingAccelerationStructurePrebuildInfo(&tlas_inputs, &tlas_info);
    printf("RT: TLAS prebuild result=%llu scratch=%llu\n", (unsigned long long)tlas_info.ResultDataMaxSizeInBytes, (unsigned long long)tlas_info.ScratchDataSizeInBytes);
    CHECK(tlas_info.ResultDataMaxSizeInBytes > 0 && tlas_info.ScratchDataSizeInBytes > 0);
    if (!tlas_info.ResultDataMaxSizeInBytes)
        return 1;

    ID3D12Resource* tlas = make_buffer(dev, tlas_info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE,
        D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_HEAP_TYPE_DEFAULT);
    ID3D12Resource* tlas_scratch = make_buffer(dev, tlas_info.ScratchDataSizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
        D3D12_RESOURCE_STATE_COMMON, D3D12_HEAP_TYPE_DEFAULT);
    if (!tlas || !tlas_scratch)
        return 1;

    D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2 batch;
    memset(&batch, 0, sizeof(batch));
    batch.Desc.DestAccelerationStructureData = tlas->GetGPUVirtualAddress();
    batch.Desc.Inputs = tlas_inputs;
    batch.Desc.ScratchAccelerationStructureData = tlas_scratch->GetGPUVirtualAddress();
    batch.ExtraOptions.SizeInBytes = 0;
    batch.ExtraOptions.pXdxrStreamDesc = nullptr;
    list->BuildRaytracingAccelerationStructureBatched2X(1, &batch);

    D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2 refused;
    memset(&refused, 0, sizeof(refused));
    refused.Desc = batch.Desc;
    refused.Desc.Inputs.Flags = static_cast<D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAGS>(
        refused.Desc.Inputs.Flags | D3D12XBOX_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_DEHYDRATE);
    list->BuildRaytracingAccelerationStructureBatched2X(1, &refused);

    unsigned long long counters[16];
    memset(counters, 0, sizeof(counters));
    if (rt_stats)
        rt_stats(counters);
    printf("RT: stats before submit: prebuild=%llu answered=%llu refused=%llu builds=%llu blas=%llu tlas=%llu triangles=%llu instances=%llu build_refused=%llu\n",
        counters[STAT_PREBUILD_CALLS], counters[STAT_PREBUILD_ANSWERED], counters[STAT_PREBUILD_REFUSED], counters[STAT_BUILDS],
        counters[STAT_BLAS], counters[STAT_TLAS], counters[STAT_TRIANGLES], counters[STAT_INSTANCES], counters[STAT_BUILD_REFUSED]);
    CHECK(counters[STAT_BUILDS] >= 2);
    CHECK(counters[STAT_BLAS] >= 1);
    CHECK(counters[STAT_TLAS] >= 1);
    CHECK(counters[STAT_BUILD_REFUSED] == 1);

    const HRESULT hr_close = list->Close();
    printf("RT: Close hr=0x%08lx\n", (unsigned long)hr_close);
    CHECK(SUCCEEDED(hr_close));
    ID3D12CommandList* lists[1] = { list };
    queue->ExecuteCommandLists(1, lists);
    ID3D12Fence* fence = nullptr;
    CHECK(SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence))) && fence);
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(SUCCEEDED(queue->Signal(fence, 1)));
    CHECK(SUCCEEDED(fence->SetEventOnCompletion(1, event)));
    CHECK(WaitForSingleObject(event, 60000) == WAIT_OBJECT_0);
    CloseHandle(event);
    printf("RT: GPU finished the build command list\n");

    if (rt_prebuild)
    {
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS bad;
        memset(&bad, 0, sizeof(bad));
        bad.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
        bad.NumDescs = 0;
        bad.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO bad_info;
        memset(&bad_info, 0xcd, sizeof(bad_info));
        const long hr_bad = rt_prebuild(dev, &bad, nullptr, &bad_info);
        printf("RT: prebuild of a zero-desc TLAS hr=0x%08lx result=%llu (expect S_FALSE and zeros)\n", (unsigned long)hr_bad,
            (unsigned long long)bad_info.ResultDataMaxSizeInBytes);
        CHECK(hr_bad != 0 && bad_info.ResultDataMaxSizeInBytes == 0 && bad_info.ScratchDataSizeInBytes == 0);
    }
    else
    {
        printf("RT: FAIL the shim exports no sk_rt_prebuild_info\n");
        ++sk_failures;
    }


    HMODULE bvh = LoadLibraryA("XboxBvhBuilder.dll");
    printf("RT: XboxBvhBuilder.dll loaded=%d\n", bvh != nullptr);
    CHECK(bvh != nullptr);
    if (bvh)
    {
        typedef void (*sk_pfn_bvh_ctor)(void* self, ID3D12Device11* device, bool flag);
        typedef void (*sk_pfn_bvh_dtor)(void* self);
        typedef void (*sk_pfn_bvh_prebuild)(void* self, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs,
            const D3D12XBOX_XDXR_STREAM_DESC* stream, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info);
        typedef void (*sk_pfn_bvh_batched2)(void* self, ID3D12GraphicsCommandList6* list, UINT32 count,
            const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* descs);
        sk_pfn_bvh_ctor ctor = reinterpret_cast<sk_pfn_bvh_ctor>(GetProcAddress(bvh, "??0XboxBvhBuilder@@QEAA@PEAUID3D12Device11@@_N@Z"));
        sk_pfn_bvh_dtor dtor = reinterpret_cast<sk_pfn_bvh_dtor>(GetProcAddress(bvh, "??1XboxBvhBuilder@@QEAA@XZ"));
        sk_pfn_bvh_prebuild prebuild = reinterpret_cast<sk_pfn_bvh_prebuild>(GetProcAddress(bvh,
            "?GetRaytracingAccelerationStructurePrebuildInfo@XboxBvhBuilder@@QEAAXPEBUD3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS@@PEBUD3D12XBOX_XDXR_STREAM_DESC@@PEAUD3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO@@@Z"));
        sk_pfn_bvh_batched2 batched2 = reinterpret_cast<sk_pfn_bvh_batched2>(GetProcAddress(bvh,
            "?BuildRaytracingAccelerationStructureBatched2X@XboxBvhBuilder@@QEAAXPEAUID3D12GraphicsCommandList6@@IPEBUD3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2@@@Z"));
        printf("RT: XboxBvhBuilder exports ctor=%p dtor=%p prebuild=%p build=%p\n", (void*)ctor, (void*)dtor, (void*)prebuild, (void*)batched2);
        CHECK(ctor && dtor && prebuild && batched2);
        if (ctor && dtor && prebuild && batched2)
        {
            unsigned long long storage[8];
            memset(storage, 0, sizeof(storage));
            ctor(storage, dev, false);
            D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO dll_info;
            memset(&dll_info, 0xcd, sizeof(dll_info));
            prebuild(storage, &blas_inputs, nullptr, &dll_info);
            printf("RT: XboxBvhBuilder prebuild via dll result=%llu scratch=%llu (expect the PC numbers)\n",
                (unsigned long long)dll_info.ResultDataMaxSizeInBytes, (unsigned long long)dll_info.ScratchDataSizeInBytes);
            CHECK(dll_info.ResultDataMaxSizeInBytes == blas_info.ResultDataMaxSizeInBytes);
            CHECK(dll_info.ScratchDataSizeInBytes == blas_info.ScratchDataSizeInBytes);
            if (dll_info.ResultDataMaxSizeInBytes == blas_info.ResultDataMaxSizeInBytes && blas_info.ResultDataMaxSizeInBytes)
            {
                unsigned long long before[16];
                unsigned long long after[16];
                memset(before, 0, sizeof(before));
                memset(after, 0, sizeof(after));
                if (rt_stats)
                    rt_stats(before);
                batched2(storage, list, 1, &batch);
                if (rt_stats)
                    rt_stats(after);
                printf("RT: XboxBvhBuilder build via dll moved builds %llu -> %llu, blas %llu -> %llu\n",
                    before[STAT_BUILDS], after[STAT_BUILDS], before[STAT_BLAS], after[STAT_BLAS]);
                CHECK(after[STAT_BUILDS] == before[STAT_BUILDS] + 1);
            }
            dtor(storage);
        }
    }
    memset(counters, 0, sizeof(counters));
    if (rt_stats)
        rt_stats(counters);
    printf("RT: stats final: builds=%llu blas=%llu tlas=%llu geometries=%llu triangles=%llu instances=%llu build_refused=%llu copy_calls=%llu\n",
        counters[STAT_BUILDS], counters[STAT_BLAS], counters[STAT_TLAS], counters[STAT_GEOMETRIES], counters[STAT_TRIANGLES],
        counters[STAT_INSTANCES], counters[STAT_BUILD_REFUSED], counters[STAT_COPY_CALLS]);

    printf("RT: %s (%d failures)\n", sk_failures ? "FAILED" : "PASSED", sk_failures);
    return sk_failures ? 1 : 0;
}
