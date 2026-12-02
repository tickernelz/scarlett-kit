#define INITGUID
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d3dcommon.h"
#include "d3d12.h"

static const int EXTENT = 64;

struct rect
{
    int x0, y0, x1, y1;
    int corner;
};

static const rect RECTS[] = {{8, 8, 24, 24, 0}, {40, 8, 56, 24, 1}, {24, 40, 40, 56, 2}};

static bool read_file(const char* path, void** data, size_t* size)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    void* buf = n > 0 ? malloc((size_t)n) : nullptr;
    const bool ok = buf && fread(buf, 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    if (!ok)
    {
        free(buf);
        return false;
    }
    *data = buf;
    *size = (size_t)n;
    return true;
}

static float ndc_x(int px)
{
    return (float)px / (EXTENT / 2) - 1.0f;
}

static float ndc_y(int py)
{
    return 1.0f - (float)py / (EXTENT / 2);
}

static void rect_vertices(const rect& r, float* out)
{
    const float a[2] = {ndc_x(r.x0), ndc_y(r.y0)};
    const float b[2] = {ndc_x(r.x1), ndc_y(r.y0)};
    const float c[2] = {ndc_x(r.x0), ndc_y(r.y1)};
    const float* order[3][3] = {{a, b, c}, {b, a, c}, {b, c, a}};
    for (int v = 0; v < 3; ++v)
    {
        out[2 * v] = order[r.corner][v][0];
        out[2 * v + 1] = order[r.corner][v][1];
    }
}

static ID3D12Resource* make_buffer(ID3D12Device* device, D3D12_HEAP_TYPE type, UINT64 bytes, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = type;
    D3D12_RESOURCE_DESC rd = {};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = bytes;
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* r = nullptr;
    return SUCCEEDED(device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, state, nullptr, IID_ID3D12Resource, (void**)&r)) ? r : nullptr;
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 4 && !(argc == 5 && strcmp(argv[4], "cull-back") == 0))
    {
        printf("usage: rect_gs_test <vs.dxil> <ps.dxil> <gs.dxil | -> [cull-back]\n");
        return 2;
    }
    const bool cull_back = argc == 5;
    void* code[3] = {};
    size_t bytes[3] = {};
    const bool with_gs = strcmp(argv[3], "-") != 0;
    for (int i = 0; i < (with_gs ? 3 : 2); ++i)
        if (!read_file(argv[1 + i], &code[i], &bytes[i]))
        {
            printf("RG: cannot read %s\n", argv[1 + i]);
            return 2;
        }
    ID3D12Device* device = nullptr;
    if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_ID3D12Device, (void**)&device)))
    {
        printf("RG: D3D12CreateDevice failed\n");
        return 2;
    }
    D3D12_ROOT_SIGNATURE_DESC rs = {0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    ID3DBlob* rs_blob = nullptr;
    ID3D12RootSignature* root = nullptr;
    if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &rs_blob, nullptr))
        || FAILED(device->CreateRootSignature(0, rs_blob->GetBufferPointer(), rs_blob->GetBufferSize(), IID_ID3D12RootSignature, (void**)&root)))
    {
        printf("RG: root signature failed\n");
        return 2;
    }
    D3D12_INPUT_ELEMENT_DESC input = {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.pRootSignature = root;
    pd.VS = {code[0], bytes[0]};
    pd.PS = {code[1], bytes[1]};
    if (with_gs)
        pd.GS = {code[2], bytes[2]};
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = cull_back ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable = TRUE;
    pd.InputLayout = {&input, 1};
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1;
    pd.RTVFormats[0] = DXGI_FORMAT_R32G32B32A32_FLOAT;
    pd.SampleDesc.Count = 1;
    ID3D12PipelineState* pso = nullptr;
    HRESULT hr = device->CreateGraphicsPipelineState(&pd, IID_ID3D12PipelineState, (void**)&pso);
    if (FAILED(hr))
    {
        printf("RG: CreateGraphicsPipelineState hr=0x%08lx\n", (unsigned long)hr);
        return 2;
    }
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td = {};
    td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = EXTENT;
    td.Height = EXTENT;
    td.DepthOrArraySize = 1;
    td.MipLevels = 1;
    td.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    td.SampleDesc.Count = 1;
    td.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    ID3D12Resource* target = nullptr;
    device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_ID3D12Resource, (void**)&target);
    D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
    ID3D12DescriptorHeap* heap = nullptr;
    device->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, (void**)&heap);
    D3D12_CPU_DESCRIPTOR_HANDLE rtv;
    heap->GetCPUDescriptorHandleForHeapStart(&rtv);
    device->CreateRenderTargetView(target, nullptr, rtv);

    const UINT row_pitch = EXTENT * 16;
    ID3D12Resource* vertices = make_buffer(device, D3D12_HEAP_TYPE_UPLOAD, sizeof(float) * 18, D3D12_RESOURCE_STATE_GENERIC_READ);
    ID3D12Resource* readback = make_buffer(device, D3D12_HEAP_TYPE_READBACK, (UINT64)row_pitch * EXTENT, D3D12_RESOURCE_STATE_COPY_DEST);
    if (!target || !heap || !vertices || !readback)
    {
        printf("RG: resource creation failed\n");
        return 2;
    }
    float* mapped = nullptr;
    vertices->Map(0, nullptr, (void**)&mapped);
    for (int r = 0; r < 3; ++r)
        rect_vertices(RECTS[r], mapped + 6 * r);
    vertices->Unmap(0, nullptr);

    D3D12_COMMAND_QUEUE_DESC qd = {D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0};
    ID3D12CommandQueue* queue = nullptr;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    device->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, (void**)&queue);
    device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, (void**)&alloc);
    device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, pso, IID_ID3D12GraphicsCommandList, (void**)&list);
    device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, (void**)&fence);

    const float clear[4] = {0, 0, 0, 0};
    list->ClearRenderTargetView(rtv, clear, 0, nullptr);
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    D3D12_VIEWPORT vp = {0, 0, (float)EXTENT, (float)EXTENT, 0, 1};
    D3D12_RECT sc = {0, 0, EXTENT, EXTENT};
    list->RSSetViewports(1, &vp);
    list->RSSetScissorRects(1, &sc);
    list->SetGraphicsRootSignature(root);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D12_VERTEX_BUFFER_VIEW vb = {vertices->GetGPUVirtualAddress(), sizeof(float) * 18, sizeof(float) * 2};
    list->IASetVertexBuffers(0, 1, &vb);
    list->DrawInstanced(9, 1, 0, 0);
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = target;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    list->ResourceBarrier(1, &barrier);
    D3D12_TEXTURE_COPY_LOCATION dst = {};
    dst.pResource = readback;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint.Footprint = {DXGI_FORMAT_R32G32B32A32_FLOAT, EXTENT, EXTENT, 1, row_pitch};
    D3D12_TEXTURE_COPY_LOCATION src = {};
    src.pResource = target;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    list->Close();
    ID3D12CommandList* lists[1] = {list};
    queue->ExecuteCommandLists(1, lists);
    HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    queue->Signal(fence, 1);
    fence->SetEventOnCompletion(1, event);
    if (WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
    {
        printf("RG: GPU did not finish\n");
        return 2;
    }

    const unsigned char* pixels = nullptr;
    readback->Map(0, nullptr, (void**)&pixels);
    int failures = 0;
    int outside = 0;
    for (int r = 0; r < 3; ++r)
    {
        const rect& q = RECTS[r];
        int covered = 0;
        float worst = 0;
        for (int y = q.y0; y < q.y1; ++y)
            for (int x = q.x0; x < q.x1; ++x)
            {
                const float* p = (const float*)(pixels + (size_t)y * row_pitch + (size_t)x * 16);
                if (p[3] != 1.0f)
                    continue;
                ++covered;
                const float ex = ((x + 0.5f) / (EXTENT / 2) - 1.0f) * 0.5f + 0.5f;
                const float ey = (1.0f - (y + 0.5f) / (EXTENT / 2)) * 0.5f + 0.5f;
                const float err = fmaxf(fabsf(p[0] - ex), fabsf(p[1] - ey));
                worst = err > worst ? err : worst;
            }
        float v[6];
        rect_vertices(q, v);
        const float winding = (v[2] - v[0]) * (v[5] - v[1]) - (v[3] - v[1]) * (v[4] - v[0]);
        const bool front = winding < 0;
        const int want = cull_back && !front ? 0 : (q.x1 - q.x0) * (q.y1 - q.y0);
        const bool ok = covered == want && worst < 1e-3f;
        printf("RG: %s rect %d corner=v%d front=%d covered=%d/%d worst_attribute_error=%.6f\n", ok ? "ok  " : "FAIL", r, q.corner, front ? 1 : 0, covered, want, worst);
        failures += ok ? 0 : 1;
    }
    for (int y = 0; y < EXTENT; ++y)
        for (int x = 0; x < EXTENT; ++x)
        {
            bool inside = false;
            for (const rect& q : RECTS)
                inside = inside || (x >= q.x0 && x < q.x1 && y >= q.y0 && y < q.y1);
            const float* p = (const float*)(pixels + (size_t)y * row_pitch + (size_t)x * 16);
            if (!inside && p[3] != 0.0f)
                ++outside;
        }
    printf("RG: %s pixels covered outside the rects=%d\n", outside ? "FAIL" : "ok  ", outside);
    failures += outside ? 1 : 0;
    printf("RG: %s with_gs=%d cull_back=%d failures=%d\n", failures ? "FAIL" : "PASS", with_gs ? 1 : 0, cull_back ? 1 : 0, failures);
    return failures ? 1 : 0;
}
