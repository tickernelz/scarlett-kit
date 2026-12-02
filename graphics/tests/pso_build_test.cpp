#define INITGUID
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d3dcommon.h"
#include "d3d12.h"
#include "../neutral/neutral_api.h"
#include "../pc_side/sk_pso.h"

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


static const uint32_t sk_payload_at[] = {8, 8, 8, 8, 8, 8, 8, 8, 4, 4, 4, 4, 8, 4, 4, 4, 4, 4, 4, 8, 4, 4, 8, 8, 8};
static const uint32_t sk_payload_bytes[] = {8, 16, 16, 16, 16, 16, 16, 32, 328, 4, 44, 52, 16, 4, 4, 36, 4, 8, 4, 16, 4, 56, 24, 16, 16};

static void drop_subobject(unsigned char* stream, size_t* size, uint32_t skip)
{
    size_t off = 0;
    while (off + 4 <= *size)
    {
        uint32_t type = 0;
        memcpy(&type, stream + off, 4);
        if (type > 24)
            return;
        const size_t end = (off + sk_payload_at[type] + sk_payload_bytes[type] + 7u) & ~(size_t)7u;
        if (type == skip)
        {
            memmove(stream + off, stream + end, *size - end);
            *size -= (end - off);
            continue;
        }
        off = end;
    }
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        printf("usage: pso_build_test <console_stream.bin> <root_signature.blob|-> <vs.dxil> <ps.dxil>\n");
        return 2;
    }
    unsigned char* console = nullptr;
    size_t console_size = 0;
    unsigned char* rs_blob = nullptr;
    size_t rs_size = 0;
    unsigned char* vs_code = nullptr;
    size_t vs_size = 0;
    unsigned char* ps_code = nullptr;
    size_t ps_size = 0;
    if (!read_file(argv[1], &console, &console_size) || !read_file(argv[3], &vs_code, &vs_size) ||
        !read_file(argv[4], &ps_code, &ps_size))
    {
        printf("read failed\n");
        return 2;
    }
    if (getenv("SK_SKIP_TYPE"))
        drop_subobject(console, &console_size, (uint32_t)atoi(getenv("SK_SKIP_TYPE")));

    sk_pc_api* api = sk_pc_api_get();
    sk_pc_object* dev = nullptr;
    if (FAILED(api->create_device(&dev)) || !dev)
    {
        printf("create_device failed\n");
        return 2;
    }
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(dev);

    if (strcmp(argv[2], "-") != 0 && !read_file(argv[2], &rs_blob, &rs_size))
    {
        printf("read failed\n");
        return 2;
    }
    if (!rs_blob || rs_size == 0)
    {
        static D3D12_DESCRIPTOR_RANGE ranges[2];
        memset(ranges, 0, sizeof(ranges));
        ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        ranges[0].NumDescriptors = 24;
        ranges[0].BaseShaderRegister = 0;
        ranges[0].OffsetInDescriptorsFromTableStart = 0;
        ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
        ranges[1].NumDescriptors = 8;
        ranges[1].BaseShaderRegister = 0;
        ranges[1].OffsetInDescriptorsFromTableStart = 24;
        static D3D12_STATIC_SAMPLER_DESC samplers[4];
        memset(samplers, 0, sizeof(samplers));
        for (int i = 0; i < 4; ++i)
        {
            samplers[i].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            samplers[i].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            samplers[i].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            samplers[i].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            samplers[i].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
            samplers[i].MaxAnisotropy = 1;
            samplers[i].ShaderRegister = (UINT)i;
            samplers[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        static D3D12_ROOT_PARAMETER params[9];
        memset(params, 0, sizeof(params));
        for (int i = 0; i < 8; ++i)
        {
            params[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
            params[i].Descriptor.ShaderRegister = (UINT)i;
            params[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        params[8].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[8].DescriptorTable.NumDescriptorRanges = 2;
        params[8].DescriptorTable.pDescriptorRanges = ranges;
        params[8].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        D3D12_ROOT_SIGNATURE_DESC minimal;
        memset(&minimal, 0, sizeof(minimal));
        minimal.NumParameters = 9;
        minimal.pParameters = params;
        minimal.NumStaticSamplers = 4;
        minimal.pStaticSamplers = samplers;
        minimal.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        D3D12_VERSIONED_ROOT_SIGNATURE_DESC versioned;
        memset(&versioned, 0, sizeof(versioned));
        versioned.Version = D3D_ROOT_SIGNATURE_VERSION_1_0;
        versioned.Desc_1_0 = minimal;
        HMODULE d3d12 = GetModuleHandleA("d3d12.dll");
        typedef HRESULT(WINAPI* ser_fn)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3D10Blob**, ID3D10Blob**);
        ser_fn ser = (ser_fn)(void*)GetProcAddress(d3d12, "D3D12SerializeVersionedRootSignature");
        ID3D10Blob* blob = nullptr;
        ID3D10Blob* err = nullptr;
        const HRESULT hs = ser ? ser(&versioned, &blob, &err) : E_FAIL;
        if (err)
            err->Release();
        if (FAILED(hs) || !blob)
        {
            printf("serialize of the synthetic root signature failed hr=0x%08lx\n", (unsigned long)hs);
            return 2;
        }
        rs_blob = (unsigned char*)malloc(blob->GetBufferSize());
        memcpy(rs_blob, blob->GetBufferPointer(), blob->GetBufferSize());
        rs_size = blob->GetBufferSize();
        blob->Release();
        printf("root signature: synthetic 9-parameter desc, 2 ranges, 4 samplers (%zu bytes, host test only)\n", rs_size);
    }

    ID3D12RootSignature* rs = nullptr;
    HRESULT hr = device->CreateRootSignature(0, rs_blob, rs_size, IID_ID3D12RootSignature, (void**)&rs);
    printf("root signature hr=0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr))
        return 2;

    sk_pso_resolvers resolvers;
    memset(&resolvers, 0, sizeof(resolvers));
    resolvers.root_signature = rs;
    resolvers.vs = vs_code;
    resolvers.vs_bytes = (uint32_t)vs_size;
    resolvers.ps = ps_code;
    resolvers.ps_bytes = (uint32_t)ps_size;
    unsigned char translated[SK_PSO_OUT_CAPACITY];
    size_t translated_len = 0;
    sk_pso_report report;
    const bool complete = sk_pso_translate(console, console_size, &resolvers, translated, sizeof(translated), &translated_len, &report);
    printf("translate complete=%d in=0x%x out=0x%zx kept=%u replaced=%u dropped=%u blocked=%u\n", complete ? 1 : 0,
        report.in_bytes, translated_len, report.kept, report.replaced, report.dropped, report.blocked);
    if (!complete)
    {
        printf("translation blocked: %s\n", report.first_block);
        return 1;
    }

    sk_pc_object* pso = nullptr;
    const HRESULT ch = api->device_create_pipeline_state_stream(dev, translated, translated_len, &pso);
    printf("device_create_pipeline_state_stream hr=0x%08lx pso=%p\n", (unsigned long)ch, (void*)pso);
    if (pso)
        api->object_release(pso);
    rs->Release();
    api->object_release(dev);
    free(console);
    free(rs_blob);
    free(vs_code);
    free(ps_code);
    return SUCCEEDED(ch) ? 0 : 1;
}
