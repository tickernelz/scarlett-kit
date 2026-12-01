#include <windows.h>
#include <ole2.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define COM_NO_WINDOWS_H
#include "d3dcommon.h"
#include "dxgitype.h"
#include "dxgiformat.h"
#include "dxgicommon.h"
#include "d3d12.h"
#include "../neutral/neutral_api.h"

static const uint32_t FLAGS_DS_UAV = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
static const uint32_t FLAGS_RT_DS = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

static D3D12_RESOURCE_DESC colour_desc(uint32_t flags)
{
    D3D12_RESOURCE_DESC d;
    memset(&d, 0, sizeof(d));
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Width = 64;
    d.Height = 64;
    d.DepthOrArraySize = 1;
    d.MipLevels = 1;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    d.Flags = static_cast<D3D12_RESOURCE_FLAGS>(flags);
    return d;
}

static D3D12_RESOURCE_DESC depth_desc(uint32_t flags)
{
    D3D12_RESOURCE_DESC d = colour_desc(flags);
    d.Format = DXGI_FORMAT_D32_FLOAT;
    return d;
}

int main()
{
    sk_pc_api* api = sk_pc_api_get();
    sk_pc_object* dev = nullptr;
    HRESULT hr = api->create_device(&dev);
    printf("create_device hr=0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr) || !dev)
        return 2;
    int failures = 0;
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC dd = depth_desc(FLAGS_DS_UAV);
    sk_pc_object* r0 = nullptr;
    hr = api->device_create_committed_resource(dev, &hp, &dd, FLAGS_DS_UAV, D3D12_RESOURCE_STATE_COMMON, nullptr, &r0);
    printf("committed depth DS+UAV hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
    failures += FAILED(hr);
    if (r0)
        api->object_release(r0);

    D3D12_RESOURCE_DESC rd = colour_desc(FLAGS_RT_DS);
    sk_pc_object* r1 = nullptr;
    hr = api->device_create_committed_resource(dev, &hp, &rd, FLAGS_RT_DS, D3D12_RESOURCE_STATE_COMMON, nullptr, &r1);
    printf("committed colour RT+DS hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
    failures += FAILED(hr);
    if (r1)
        api->object_release(r1);

    uint64_t info[2] = { 0, 0 };
    api->device_get_resource_allocation_info(dev, 1, 1, &dd, info);
    D3D12_HEAP_DESC hdesc;
    memset(&hdesc, 0, sizeof(hdesc));
    hdesc.SizeInBytes = (info[0] >= (1u << 20) && info[0] <= (256u << 20)) ? info[0] : (16u << 20);
    hdesc.Alignment = info[1] <= 65536 ? static_cast<UINT64>(info[1]) : 0;
    hdesc.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    sk_pc_object* heap = nullptr;
    hr = api->device_create_heap(dev, &hdesc, &heap);
    printf("create_heap size=0x%llx align=0x%llx hr=0x%08lx\n", (unsigned long long)hdesc.SizeInBytes, (unsigned long long)hdesc.Alignment, (unsigned long)hr);
    if (SUCCEEDED(hr) && heap)
    {
        sk_pc_object* r2 = nullptr;
        hr = api->device_create_placed_resource(dev, heap, 0, &dd, FLAGS_DS_UAV, D3D12_RESOURCE_STATE_COMMON, 0, nullptr, &r2);
        printf("placed depth DS+UAV hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
        failures += FAILED(hr);
        if (r2)
            api->object_release(r2);
    }
    else
        failures++;

    D3D12_RESOURCE_DESC1 dd1;
    memset(&dd1, 0, sizeof(dd1));
    dd1.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    dd1.Width = 64;
    dd1.Height = 64;
    dd1.DepthOrArraySize = 1;
    dd1.MipLevels = 1;
    dd1.Format = DXGI_FORMAT_D32_FLOAT;
    dd1.SampleDesc.Count = 1;
    dd1.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    dd1.Flags = static_cast<D3D12_RESOURCE_FLAGS>(FLAGS_DS_UAV);
    sk_pc_object* r3 = nullptr;
    hr = api->device_create_committed_resource3(dev, &hp, 0, &dd1, FLAGS_DS_UAV, D3D12_RESOURCE_STATE_COMMON, nullptr, &r3);
    printf("committed3 depth DS+UAV hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
    failures += FAILED(hr);
    if (r3)
        api->object_release(r3);

    if (heap)
    {
        sk_pc_object* r4 = nullptr;
        hr = api->device_create_placed_resource1(dev, heap, 0, &dd1, FLAGS_DS_UAV, D3D12_RESOURCE_STATE_COMMON, nullptr, &r4);
        printf("placed1 depth DS+UAV hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
        failures += FAILED(hr);
        if (r4)
            api->object_release(r4);
    }
    else
        failures++;

    sk_pc_object* r5 = nullptr;
    hr = api->device_create_reserved_resource(dev, &dd, FLAGS_DS_UAV, D3D12_RESOURCE_STATE_COMMON, nullptr, &r5);
    printf("reserved depth DS+UAV hr=0x%08lx %s\n", (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "REJECTED");
    failures += FAILED(hr);
    if (r5)
        api->object_release(r5);
    if (heap)
        api->object_release(heap);
    api->object_release(dev);
    printf("RESULT: %s (%d path(s) rejected)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
