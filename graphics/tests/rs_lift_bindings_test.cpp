#define INITGUID
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d3d12.h"
#include "../neutral/neutral_api.h"

static sk_pc_api* api;
static sk_pc_object* dev;
static unsigned char* dxil;
static size_t dxil_size;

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

static sk_pc_object* serialize(const D3D12_ROOT_PARAMETER1* params, UINT count)
{
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    desc.Desc_1_1.NumParameters = count;
    desc.Desc_1_1.pParameters = params;
    sk_pc_object* blob = nullptr;
    sk_pc_object* err = nullptr;
    const sk_hresult hr = api->serialize_versioned_root_signature(&desc, &blob, &err);
    if (err)
        api->object_release(err);
    return FAILED(hr) ? nullptr : blob;
}

static HRESULT compute_pso(ID3D12RootSignature* rs)
{
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.pRootSignature = rs;
    desc.CS.pShaderBytecode = dxil;
    desc.CS.BytecodeLength = dxil_size;
    sk_pc_object* pso = nullptr;
    const HRESULT hr = api->device_create_compute_pipeline_state(dev, &desc, &pso);
    if (pso)
        api->object_release(pso);
    return hr;
}

static bool run_case(const char* name, const D3D12_ROOT_PARAMETER1* params, UINT count, bool through_kit, bool expect_ok, uint32_t expect_lift_params)
{
    sk_pc_object* blob = serialize(params, count);
    if (!blob)
    {
        printf("case %s serialize failed FAIL\n", name);
        return false;
    }
    sk_pc_object* rs = nullptr;
    HRESULT rs_hr;
    uint32_t lift_params = 0;
    if (through_kit)
        rs_hr = api->device_create_root_signature(dev, 0, api->blob_get_buffer(blob), api->blob_get_size(blob), &rs, &lift_params);
    else
        rs_hr = reinterpret_cast<ID3D12Device*>(dev)->CreateRootSignature(0, api->blob_get_buffer(blob), api->blob_get_size(blob),
                                                                          IID_ID3D12RootSignature, reinterpret_cast<void**>(&rs));
    api->object_release(blob);
    HRESULT pso_hr = E_FAIL;
    if (SUCCEEDED(rs_hr) && rs)
    {
        pso_hr = compute_pso(reinterpret_cast<ID3D12RootSignature*>(rs));
        api->object_release(rs);
    }
    const bool pass = SUCCEEDED(rs_hr) && (SUCCEEDED(pso_hr) == expect_ok) && lift_params == expect_lift_params;
    printf("case %s path=%s rs_hr=0x%08lx pso_hr=0x%08lx expect=%s lift_params=%u expect_lift_params=%u %s\n", name, through_kit ? "kit" : "raw",
           (unsigned long)rs_hr, (unsigned long)pso_hr, expect_ok ? "S_OK" : "refused", lift_params, expect_lift_params, pass ? "PASS" : "FAIL");
    return pass;
}

int main(int argc, char** argv)
{
    if (argc < 2 || !read_file(argv[1], &dxil, &dxil_size))
    {
        printf("usage: rs_lift_bindings_test <cs.dxil>\n");
        return 2;
    }
    api = sk_pc_api_get();
    if (FAILED(api->create_device(&dev)) || !dev)
    {
        printf("create_device failed\n");
        return 2;
    }

    D3D12_ROOT_PARAMETER1 constants;
    memset(&constants, 0, sizeof(constants));
    constants.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    constants.Constants.Num32BitValues = 4;
    constants.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    static const D3D12_DESCRIPTOR_RANGE1 srv_t0 = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE,
                                                   D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND};
    static const D3D12_DESCRIPTOR_RANGE1 srv_t0_uav_u0[2] = {
        {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND},
        {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND}};
    D3D12_ROOT_PARAMETER1 srv_table;
    memset(&srv_table, 0, sizeof(srv_table));
    srv_table.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    srv_table.DescriptorTable.NumDescriptorRanges = 1;
    srv_table.DescriptorTable.pDescriptorRanges = &srv_t0;
    srv_table.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_ROOT_PARAMETER1 both_table = srv_table;
    both_table.DescriptorTable.NumDescriptorRanges = 2;
    both_table.DescriptorTable.pDescriptorRanges = srv_t0_uav_u0;
    D3D12_ROOT_PARAMETER1 root_uav;
    memset(&root_uav, 0, sizeof(root_uav));
    root_uav.ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    root_uav.Descriptor.ShaderRegister = 0;
    root_uav.Descriptor.RegisterSpace = 0;
    root_uav.Descriptor.Flags = D3D12_ROOT_DESCRIPTOR_FLAG_DATA_VOLATILE;
    root_uav.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    const D3D12_ROOT_PARAMETER1 game[1] = {constants};
    const D3D12_ROOT_PARAMETER1 game_srv[2] = {constants, srv_table};
    const D3D12_ROOT_PARAMETER1 game_uav[2] = {constants, root_uav};
    const D3D12_ROOT_PARAMETER1 game_both[2] = {constants, both_table};

    bool ok = true;
    ok &= run_case("no_lift_bindings", game, 1, false, false, 0);
    ok &= run_case("srv_t0_only", game_srv, 2, false, false, 0);
    ok &= run_case("no_lift_bindings", game, 1, true, true, 2);
    ok &= run_case("srv_t0_only", game_srv, 2, true, true, 3);
    ok &= run_case("root_uav_u0_only", game_uav, 2, true, true, 3);
    ok &= run_case("srv_t0_and_uav_u0", game_both, 2, true, true, 0);
    printf("RESULT %s\n", ok ? "PASS" : "FAIL");
    api->object_release(dev);
    free(dxil);
    return ok ? 0 : 1;
}
