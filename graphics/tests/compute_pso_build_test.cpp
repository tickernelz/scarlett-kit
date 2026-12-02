#define INITGUID
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d3d12.h"
#include "../neutral/neutral_api.h"

static bool read_file(const char* path, unsigned char** data, size_t* size)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0)
    {
        fclose(f);
        return false;
    }
    unsigned char* buf = (unsigned char*)malloc((size_t)n);
    const size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n)
    {
        free(buf);
        return false;
    }
    *data = buf;
    *size = (size_t)n;
    return true;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        printf("usage: compute_pso_build_test <rs.blob> <shader.dxil> <numthreads x,y,z>\n");
        return 2;
    }
    unsigned char* rs_blob = nullptr;
    size_t rs_size = 0;
    unsigned char* dxil = nullptr;
    size_t dxil_size = 0;
    if (!read_file(argv[1], &rs_blob, &rs_size) || !read_file(argv[2], &dxil, &dxil_size))
    {
        printf("read failed\n");
        return 2;
    }
    UINT threads[3] = {0, 0, 0};
    sscanf(argv[3], "%u,%u,%u", &threads[0], &threads[1], &threads[2]);

    sk_pc_api* api = sk_pc_api_get();
    sk_pc_object* dev = nullptr;
    if (FAILED(api->create_device(&dev)) || !dev)
    {
        printf("create_device failed\n");
        return 2;
    }
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(dev);
    ID3D12RootSignature* rs = nullptr;
    HRESULT hr = device->CreateRootSignature(0, rs_blob, rs_size, IID_ID3D12RootSignature, reinterpret_cast<void**>(&rs));
    printf("CreateRootSignature hr=0x%08lx rs=%p bytes=%zu\n", (unsigned long)hr, rs, rs_size);
    if (FAILED(hr))
        return 1;
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.pRootSignature = rs;
    desc.CS.pShaderBytecode = dxil;
    desc.CS.BytecodeLength = dxil_size;
    desc.NodeMask = 1;
    ID3D12PipelineState* pso = nullptr;
    hr = device->CreateComputePipelineState(&desc, IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso));
    printf("CreateComputePipelineState hr=0x%08lx pso=%p dxil=%zu threads=%u,%u,%u\n", (unsigned long)hr, pso, dxil_size,
        threads[0], threads[1], threads[2]);
    if (pso)
        pso->Release();
    rs->Release();
    api->object_release(dev);
    return SUCCEEDED(hr) ? 0 : 1;
}
