#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);

enum
{
    SK_FMT_R16_TYPELESS = 53,
    SK_FMT_R16_FLOAT = 54,
    SK_FMT_D16_UNORM = 55
};

#ifndef SK_TEST_FLAGS
#define SK_TEST_FLAGS 0x80300006
#endif

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("T5: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("T5: ok %s\n", #cond); } while (0)

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    HMODULE xg = LoadLibraryA("xg_xs.dll");
    if (!shim || !xmem || !xg)
    {
        printf("T5: FAIL load shim=%p xmem=%p xg=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem), static_cast<void*>(xg));
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    CHECK(create_device && vm_fn);
    if (!create_device || !vm_fn)
        return 1;

    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    CHECK(SUCCEEDED(vm_fn(&vm)));

    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    ID3D12Device11* dev = nullptr;
    const HRESULT dev_hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    printf("T5: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(dev));
    CHECK(SUCCEEDED(dev_hr) && dev);
    if (!dev)
        return 1;

    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = 768;
    desc.Height = 768;
    desc.DepthOrArraySize = 6;
    desc.MipLevels = 1;
    desc.Format = static_cast<DXGI_FORMAT>(SK_FMT_R16_TYPELESS);
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(SK_TEST_FLAGS);

    const D3D12_RESOURCE_ALLOCATION_INFO info = dev->GetResourceAllocationInfo(0, 1, &desc);
    printf("T5: allocation fmt=53 flags=0x%x 768x768x6 size=0x%llx alignment=0x%llx\n", (unsigned)desc.Flags,
        (unsigned long long)info.SizeInBytes, (unsigned long long)info.Alignment);
    CHECK(info.SizeInBytes != 0xffffffffffffffffull);
    CHECK(info.SizeInBytes == 0x6c0000ull);
    CHECK(info.Alignment == 0x10000ull);

    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = D3D12_HEAP_TYPE_DEFAULT;
    ID3D12Resource* res = nullptr;
    const HRESULT hr = dev->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&res));
    printf("T5: CreateCommittedResource fmt=53 hr=0x%08lx res=%p\n", (unsigned long)hr, static_cast<void*>(res));
    CHECK(SUCCEEDED(hr) && res);
    if (!res)
    {
        printf("T5: failures=%d\n", sk_failures);
        return 1;
    }

    const D3D12_RESOURCE_DESC seen = res->GetDesc();
    printf("T5: GetDesc dim=%d fmt=%u %llux%u d=%u flags=0x%x\n", (int)seen.Dimension, (unsigned)seen.Format,
        (unsigned long long)seen.Width, (unsigned)seen.Height, (unsigned)seen.DepthOrArraySize, (unsigned)seen.Flags);
    CHECK(static_cast<UINT>(seen.Format) == SK_FMT_R16_TYPELESS);
    CHECK(seen.Width == 768 && seen.Height == 768 && seen.DepthOrArraySize == 6);

    D3D12_DESCRIPTOR_HEAP_DESC hd;
    memset(&hd, 0, sizeof(hd));
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    hd.NumDescriptors = 1;
    ID3D12DescriptorHeap* dsv_heap = nullptr;
    if (SUCCEEDED(dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&dsv_heap))) && dsv_heap)
    {
        D3D12_DEPTH_STENCIL_VIEW_DESC dsv;
        memset(&dsv, 0, sizeof(dsv));
        dsv.Format = static_cast<DXGI_FORMAT>(SK_FMT_D16_UNORM);
        dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
        dsv.Texture2DArray.MipSlice = 0;
        dsv.Texture2DArray.FirstArraySlice = 0;
        dsv.Texture2DArray.ArraySize = 6;
        const D3D12_CPU_DESCRIPTOR_HANDLE handle = dsv_heap->GetCPUDescriptorHandleForHeapStart();
        dev->CreateDepthStencilView(res, &dsv, handle);
        printf("T5: CreateDepthStencilView fmt=55 array=6 called\n");
    }

    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    ID3D12DescriptorHeap* uav_heap = nullptr;
    if (SUCCEEDED(dev->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&uav_heap))) && uav_heap)
    {
        D3D12_UNORDERED_ACCESS_VIEW_DESC uav;
        memset(&uav, 0, sizeof(uav));
        uav.Format = static_cast<DXGI_FORMAT>(SK_FMT_R16_FLOAT);
        uav.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uav.Texture2DArray.MipSlice = 0;
        uav.Texture2DArray.FirstArraySlice = 0;
        uav.Texture2DArray.ArraySize = 6;
        const D3D12_CPU_DESCRIPTOR_HANDLE handle = uav_heap->GetCPUDescriptorHandleForHeapStart();
        dev->CreateUnorderedAccessView(res, nullptr, &uav, handle);
        printf("T5: CreateUnorderedAccessView fmt=54 array=6 called\n");
    }

    res->Release();
    printf("T5: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
