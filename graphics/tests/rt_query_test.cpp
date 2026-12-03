#define COM_NO_WINDOWS_H
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#define __in_ecount_opt(x)
#include "d3d12.h"

typedef HRESULT(APIENTRY* sk_pfn_create_device)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT(APIENTRY* sk_pfn_serialize_rs)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3D10Blob**, ID3D10Blob**);

static const GUID iid_device = { 0x189819f1, 0x1db6, 0x4b57, { 0xbe, 0x54, 0x18, 0x21, 0x33, 0x9b, 0x85, 0xf7 } };
static const GUID iid_device5 = { 0x8b4f173b, 0x2fea, 0x4b80, { 0x8f, 0x58, 0x43, 0x07, 0x19, 0x1a, 0xb9, 0x5d } };
static const GUID iid_queue = { 0x0ec870a6, 0x5d7e, 0x4c22, { 0x8c, 0xfc, 0x5b, 0xaa, 0xe0, 0x76, 0x16, 0xed } };
static const GUID iid_allocator = { 0x6102dee4, 0xaf59, 0x4b09, { 0xb9, 0x99, 0xb4, 0x4d, 0x73, 0xf0, 0x9b, 0x24 } };
static const GUID iid_list4 = { 0x8754318e, 0xd3a9, 0x4541, { 0x98, 0xcf, 0x64, 0x5b, 0x50, 0xdc, 0x48, 0x74 } };
static const GUID iid_resource = { 0x696442be, 0xa72e, 0x4059, { 0xbc, 0x79, 0x5b, 0x5c, 0x98, 0x04, 0x0f, 0xad } };
static const GUID iid_rootsig = { 0xc54a6b66, 0x72df, 0x4ee8, { 0x8b, 0xe5, 0xa9, 0x46, 0xa1, 0x42, 0x92, 0x14 } };
static const GUID iid_pso = { 0x765a30f3, 0xf624, 0x4c6f, { 0xa8, 0x28, 0xac, 0xe9, 0x48, 0x62, 0x24, 0x45 } };
static const GUID iid_heap = { 0x8efb471d, 0x616c, 0x4f49, { 0x90, 0xf7, 0x12, 0x7b, 0xb7, 0x63, 0xfa, 0x51 } };
static const GUID iid_fence = { 0x0a753dcf, 0xc4d8, 0x4b91, { 0xad, 0xf6, 0xbe, 0x5a, 0x60, 0xd9, 0x5a, 0x76 } };

static int sk_failures;
#define CHECK(cond) do { if (!(cond)) { printf("RQ: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

static void* read_file(const char* path, size_t* bytes)
{
    FILE* f = nullptr;
    fopen_s(&f, path, "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    void* data = malloc(size > 0 ? (size_t)size : 1);
    if (!data || fread(data, 1, (size_t)size, f) != (size_t)size)
    {
        free(data);
        fclose(f);
        return nullptr;
    }
    fclose(f);
    *bytes = (size_t)size;
    return data;
}

static D3D12_HEAP_PROPERTIES heap_of(D3D12_HEAP_TYPE type)
{
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = type;
    return hp;
}

static D3D12_RESOURCE_DESC buf_desc(UINT64 bytes, D3D12_RESOURCE_FLAGS flags)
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

static ID3D12Resource* make_buffer(ID3D12Device* dev, UINT64 bytes, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state, D3D12_HEAP_TYPE heap)
{
    D3D12_HEAP_PROPERTIES hp = heap_of(heap);
    D3D12_RESOURCE_DESC desc = buf_desc(bytes, flags);
    ID3D12Resource* res = nullptr;
    const HRESULT hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, iid_resource, reinterpret_cast<void**>(&res));
    if (FAILED(hr) || !res)
        printf("RQ: FAIL CreateCommittedResource(bytes=%llu flags=0x%x heap=%u) hr=0x%08lx\n", (unsigned long long)bytes, (unsigned)flags, (unsigned)heap, (unsigned long)hr);
    return res;
}

static bool write_upload(ID3D12Resource* res, const void* data, size_t bytes)
{
    void* mapped = nullptr;
    D3D12_RANGE read_range = { 0, 0 };
    if (FAILED(res->Map(0, &read_range, &mapped)) || !mapped)
        return false;
    memcpy(mapped, data, bytes);
    res->Unmap(0, nullptr);
    return true;
}

static void barrier(ID3D12GraphicsCommandList4* list, ID3D12Resource* res, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER b;
    memset(&b, 0, sizeof(b));
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = res;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = before;
    b.Transition.StateAfter = after;
    list->ResourceBarrier(1, &b);
}

int main(int argc, char** argv)
{
    const char* shader_path = argc > 1 ? argv[1] : "rt_query.dxil";
    size_t shader_bytes = 0;
    void* shader = read_file(shader_path, &shader_bytes);
    printf("RQ: shader %s bytes=%zu\n", shader_path, shader_bytes);
    CHECK(shader != nullptr && shader_bytes > 0);
    if (!shader)
        return 1;

    HMODULE mod = LoadLibraryA("d3d12.dll");
    CHECK(mod != nullptr);
    if (!mod)
        return 1;
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(mod, "D3D12CreateDevice"));
    sk_pfn_serialize_rs serialize_rs = reinterpret_cast<sk_pfn_serialize_rs>(GetProcAddress(mod, "D3D12SerializeVersionedRootSignature"));
    CHECK(create_device != nullptr && serialize_rs != nullptr);
    if (!create_device || !serialize_rs)
        return 1;

    ID3D12Device* dev = nullptr;
    HRESULT hr = create_device(nullptr, D3D_FEATURE_LEVEL_11_0, iid_device, reinterpret_cast<void**>(&dev));
    printf("RQ: D3D12CreateDevice hr=0x%08lx dev=%p\n", (unsigned long)hr, (void*)dev);
    CHECK(SUCCEEDED(hr) && dev);
    if (!dev)
        return 1;
    ID3D12Device5* dev5 = nullptr;
    hr = dev->QueryInterface(iid_device5, reinterpret_cast<void**>(&dev5));
    printf("RQ: QueryInterface(ID3D12Device5) hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr) && dev5);
    if (!dev5)
        return 1;

    D3D12_COMMAND_QUEUE_DESC queue_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    ID3D12CommandQueue* queue = nullptr;
    hr = dev->CreateCommandQueue(&queue_desc, iid_queue, reinterpret_cast<void**>(&queue));
    ID3D12CommandAllocator* alloc = nullptr;
    HRESULT hr_alloc = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, iid_allocator, reinterpret_cast<void**>(&alloc));
    ID3D12GraphicsCommandList4* list = nullptr;
    HRESULT hr_list = SUCCEEDED(hr_alloc) ? dev->CreateCommandList(1, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, iid_list4, reinterpret_cast<void**>(&list)) : hr_alloc;
    printf("RQ: queue hr=0x%08lx alloc hr=0x%08lx list hr=0x%08lx\n", (unsigned long)hr, (unsigned long)hr_alloc, (unsigned long)hr_list);
    CHECK(SUCCEEDED(hr) && queue);
    CHECK(SUCCEEDED(hr_alloc) && alloc);
    CHECK(SUCCEEDED(hr_list) && list);
    if (!queue || !alloc || !list)
        return 1;

    const float vertices[9] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
    ID3D12Resource* vertex_buffer = make_buffer(dev, sizeof(vertices), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
    CHECK(vertex_buffer && write_upload(vertex_buffer, vertices, sizeof(vertices)));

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
    dev5->GetRaytracingAccelerationStructurePrebuildInfo(&blas_inputs, &blas_info);
    printf("RQ: BLAS prebuild result=%llu scratch=%llu\n", (unsigned long long)blas_info.ResultDataMaxSizeInBytes, (unsigned long long)blas_info.ScratchDataSizeInBytes);
    CHECK(blas_info.ResultDataMaxSizeInBytes > 0 && blas_info.ScratchDataSizeInBytes > 0);
    if (!blas_info.ResultDataMaxSizeInBytes)
        return 1;

    ID3D12Resource* blas = make_buffer(dev, blas_info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
        D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_HEAP_TYPE_DEFAULT);
    ID3D12Resource* blas_scratch = make_buffer(dev, blas_info.ScratchDataSizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON, D3D12_HEAP_TYPE_DEFAULT);
    CHECK(blas && blas_scratch);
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
    instance.InstanceID = 7;
    instance.InstanceMask = 0xFF;
    instance.Flags = D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE;
    instance.AccelerationStructure = blas->GetGPUVirtualAddress();
    ID3D12Resource* instances = make_buffer(dev, sizeof(instance), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
    CHECK(instances && write_upload(instances, &instance, sizeof(instance)));

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS tlas_inputs;
    memset(&tlas_inputs, 0, sizeof(tlas_inputs));
    tlas_inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tlas_inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
    tlas_inputs.NumDescs = 1;
    tlas_inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
    tlas_inputs.InstanceDescs = instances->GetGPUVirtualAddress();
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO tlas_info;
    memset(&tlas_info, 0, sizeof(tlas_info));
    dev5->GetRaytracingAccelerationStructurePrebuildInfo(&tlas_inputs, &tlas_info);
    printf("RQ: TLAS prebuild result=%llu scratch=%llu\n", (unsigned long long)tlas_info.ResultDataMaxSizeInBytes, (unsigned long long)tlas_info.ScratchDataSizeInBytes);
    CHECK(tlas_info.ResultDataMaxSizeInBytes > 0 && tlas_info.ScratchDataSizeInBytes > 0);
    if (!tlas_info.ResultDataMaxSizeInBytes)
        return 1;

    ID3D12Resource* tlas = make_buffer(dev, tlas_info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
        D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_HEAP_TYPE_DEFAULT);
    ID3D12Resource* tlas_scratch = make_buffer(dev, tlas_info.ScratchDataSizeInBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON, D3D12_HEAP_TYPE_DEFAULT);
    CHECK(tlas && tlas_scratch);
    if (!tlas || !tlas_scratch)
        return 1;

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC tlas_desc;
    memset(&tlas_desc, 0, sizeof(tlas_desc));
    tlas_desc.DestAccelerationStructureData = tlas->GetGPUVirtualAddress();
    tlas_desc.Inputs = tlas_inputs;
    tlas_desc.ScratchAccelerationStructureData = tlas_scratch->GetGPUVirtualAddress();
    list->BuildRaytracingAccelerationStructure(&tlas_desc, 0, nullptr);

    ID3D12Resource* output = make_buffer(dev, 16, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_HEAP_TYPE_DEFAULT);
    ID3D12Resource* readback = make_buffer(dev, 16, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_HEAP_TYPE_READBACK);
    CHECK(output && readback);
    if (!output || !readback)
        return 1;

    D3D12_DESCRIPTOR_RANGE range;
    memset(&range, 0, sizeof(range));
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 2;
    range.BaseShaderRegister = 0;
    range.RegisterSpace = 0;
    range.OffsetInDescriptorsFromTableStart = 0;
    D3D12_ROOT_PARAMETER params[2];
    memset(params, 0, sizeof(params));
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[0].DescriptorTable.NumDescriptorRanges = 1;
    params[0].DescriptorTable.pDescriptorRanges = &range;
    params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    params[1].Descriptor.ShaderRegister = 0;
    params[1].Descriptor.RegisterSpace = 0;
    params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC rs_desc;
    memset(&rs_desc, 0, sizeof(rs_desc));
    rs_desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
    rs_desc.Desc_1_0.NumParameters = 2;
    rs_desc.Desc_1_0.pParameters = params;
    rs_desc.Desc_1_0.NumStaticSamplers = 0;
    rs_desc.Desc_1_0.pStaticSamplers = nullptr;
    rs_desc.Desc_1_0.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    ID3D10Blob* signature = nullptr;
    ID3D10Blob* error_blob = nullptr;
    hr = serialize_rs(&rs_desc, &signature, &error_blob);
    printf("RQ: D3D12SerializeVersionedRootSignature hr=0x%08lx blob=%p\n", (unsigned long)hr, signature ? signature->GetBufferPointer() : nullptr);
    if (error_blob)
        printf("RQ: root signature error: %s\n", static_cast<const char*>(error_blob->GetBufferPointer()));
    CHECK(SUCCEEDED(hr) && signature);
    if (!signature)
        return 1;
    ID3D12RootSignature* root_signature = nullptr;
    hr = dev->CreateRootSignature(1, signature->GetBufferPointer(), signature->GetBufferSize(), iid_rootsig, reinterpret_cast<void**>(&root_signature));
    printf("RQ: CreateRootSignature hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr) && root_signature);

    D3D12_COMPUTE_PIPELINE_STATE_DESC pso_desc;
    memset(&pso_desc, 0, sizeof(pso_desc));
    pso_desc.pRootSignature = root_signature;
    pso_desc.CS.pShaderBytecode = shader;
    pso_desc.CS.BytecodeLength = shader_bytes;
    pso_desc.NodeMask = 1;
    ID3D12PipelineState* pso = nullptr;
    hr = dev->CreateComputePipelineState(&pso_desc, iid_pso, reinterpret_cast<void**>(&pso));
    printf("RQ: CreateComputePipelineState hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr) && pso);
    if (!pso)
        return 1;

    D3D12_DESCRIPTOR_HEAP_DESC heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap_desc.NumDescriptors = 2;
    heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    heap_desc.NodeMask = 1;
    ID3D12DescriptorHeap* heap = nullptr;
    hr = dev->CreateDescriptorHeap(&heap_desc, iid_heap, reinterpret_cast<void**>(&heap));
    printf("RQ: CreateDescriptorHeap(SRV/UAV x2) hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr) && heap);
    if (!heap)
        return 1;

    const UINT increment = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE cpu;
    memset(&cpu, 0, sizeof(cpu));
    heap->GetCPUDescriptorHandleForHeapStart(&cpu);
    D3D12_GPU_DESCRIPTOR_HANDLE gpu;
    memset(&gpu, 0, sizeof(gpu));
    heap->GetGPUDescriptorHandleForHeapStart(&gpu);
    D3D12_SHADER_RESOURCE_VIEW_DESC tlas_srv;
    memset(&tlas_srv, 0, sizeof(tlas_srv));
    tlas_srv.Format = DXGI_FORMAT_UNKNOWN;
    tlas_srv.ViewDimension = D3D12_SRV_DIMENSION_RAYTRACING_ACCELERATION_STRUCTURE;
    tlas_srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    tlas_srv.RaytracingAccelerationStructure.Location = tlas->GetGPUVirtualAddress();
    dev->CreateShaderResourceView(nullptr, &tlas_srv, cpu);

    D3D12_SHADER_RESOURCE_VIEW_DESC vertex_srv;
    memset(&vertex_srv, 0, sizeof(vertex_srv));
    vertex_srv.Format = DXGI_FORMAT_UNKNOWN;
    vertex_srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    vertex_srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    vertex_srv.Buffer.FirstElement = 0;
    vertex_srv.Buffer.NumElements = 3;
    vertex_srv.Buffer.StructureByteStride = 12;
    vertex_srv.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    D3D12_CPU_DESCRIPTOR_HANDLE vertex_handle = cpu;
    vertex_handle.ptr += increment;
    dev->CreateShaderResourceView(vertex_buffer, &vertex_srv, vertex_handle);
    printf("RQ: created the TLAS SRV and the vertex structured SRV\n");

    barrier(list, tlas, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    ID3D12DescriptorHeap* heaps[1] = { heap };
    list->SetDescriptorHeaps(1, heaps);
    list->SetComputeRootSignature(root_signature);
    list->SetPipelineState(pso);
    list->SetComputeRootDescriptorTable(0, gpu);
    list->SetComputeRootUnorderedAccessView(1, output->GetGPUVirtualAddress());
    list->Dispatch(1, 1, 1);
    barrier(list, output, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    list->CopyBufferRegion(readback, 0, output, 0, 16);

    hr = list->Close();
    printf("RQ: Close hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    ID3D12CommandList* lists[1] = { list };
    queue->ExecuteCommandLists(1, lists);
    ID3D12Fence* fence = nullptr;
    CHECK(SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, iid_fence, reinterpret_cast<void**>(&fence))) && fence);
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(SUCCEEDED(queue->Signal(fence, 1)));
    CHECK(SUCCEEDED(fence->SetEventOnCompletion(1, event)));
    const DWORD waited = WaitForSingleObject(event, 60000);
    CloseHandle(event);
    printf("RQ: fence wait=%lu\n", (unsigned long)waited);
    CHECK(waited == WAIT_OBJECT_0);

    void* mapped = nullptr;
    D3D12_RANGE read_range = { 0, 16 };
    hr = readback->Map(0, &read_range, &mapped);
    CHECK(SUCCEEDED(hr) && mapped);
    if (mapped)
    {
        float result[4];
        memcpy(result, mapped, sizeof(result));
        D3D12_RANGE written = { 0, 0 };
        readback->Unmap(0, &written);
        printf("RQ: hit=%.4f bary=%.4f committed=%.0f instance=%u\n", result[0], result[1], result[2], (unsigned)result[3]);
        CHECK(result[2] == 1.0f);
        CHECK(result[0] > 0.9f && result[0] < 1.1f);
        CHECK(result[1] > 0.0f && result[1] < 1.0f);
        CHECK(result[3] == 7.0f);
    }

    printf("RQ: %s (%d failures)\n", sk_failures ? "FAILED" : "PASSED", sk_failures);
    return sk_failures ? 1 : 0;
}
