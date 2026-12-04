#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef ULONGLONG(WINAPI* sk_pfn_u64)(void);
typedef PVOID(WINAPI* sk_pfn_valloc)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
typedef BOOL(WINAPI* sk_pfn_alloc_pages)(ULONGLONG, PULONG_PTR, PULONG_PTR);
typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("PROBE: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PROBE: ok %s\n", #cond); } while (0)

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    HMODULE xmem = LoadLibraryA("xmem.dll");
    if (!shim || !xmem)
    {
        printf("PROBE: FAIL load shim=%p xmem=%p\n", static_cast<void*>(shim), static_cast<void*>(xmem));
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm vm_fn = reinterpret_cast<sk_pfn_vm>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    sk_pfn_u64 page_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_page_size"));
    sk_pfn_valloc xvalloc = reinterpret_cast<sk_pfn_valloc>(GetProcAddress(xmem, "XMemVirtualAlloc"));
    sk_pfn_alloc_pages xalloc_pages = reinterpret_cast<sk_pfn_alloc_pages>(GetProcAddress(xmem, "XMemAllocatePhysicalPages"));
    sk_pfn_map_pages xmap_pages = reinterpret_cast<sk_pfn_map_pages>(GetProcAddress(xmem, "XMemMapPhysicalPages"));
    CHECK(create_device && vm_fn && page_size && xvalloc && xalloc_pages && xmap_pages);
    if (!create_device || !vm_fn || !page_size || !xvalloc || !xalloc_pages || !xmap_pages)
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
    printf("PROBE: D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)dev_hr, static_cast<void*>(dev));
    CHECK(SUCCEEDED(dev_hr) && dev);
    if (!dev)
        return 1;

    const ULONGLONG pg = page_size();
    const SIZE_T span = 0x240000;
    PVOID mapped = xvalloc(nullptr, span, 0x42000, 0x4, 0x1);
    CHECK(mapped != nullptr);
    if (!mapped)
        return 1;
    CHECK(xvalloc(mapped, span, 0x20406000, 0x27, 0x4) == mapped);
    ULONG_PTR count = span / pg;
    ULONG_PTR pfn[0x24] = { 0 };
    CHECK(xalloc_pages(0, &count, pfn) && count == span / pg);
    CHECK(xmap_pages(mapped, count, pfn) == mapped);

    const UINT64 location = static_cast<UINT64>(reinterpret_cast<ULONG_PTR>(mapped)) + 0x8000;
    D3D12_RESOURCE_DESC1 desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = 0x20000;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    SetEnvironmentVariableA("SK_ARENA_PROBE_MS", "1");
    SetEnvironmentVariableA("SK_ARENA_PROBE_SLICE_MS", "1");
    ID3D12Resource* first = nullptr;
    HRESULT hr = dev->CreatePlacedResourceX1(location, &desc, D3D12_BARRIER_LAYOUT_UNDEFINED, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&first));
    printf("PROBE: short-budget call hr=0x%08lx res=%p\n", (unsigned long)hr, static_cast<void*>(first));
    CHECK(FAILED(hr) && first == nullptr);
    if (first)
        first->Release();

    SetEnvironmentVariableA("SK_ARENA_PROBE_MS", "60000");
    SetEnvironmentVariableA("SK_ARENA_PROBE_SLICE_MS", "5000");
    ID3D12Resource* second = nullptr;
    hr = dev->CreatePlacedResourceX1(location, &desc, D3D12_BARRIER_LAYOUT_UNDEFINED, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&second));
    printf("PROBE: retry call hr=0x%08lx res=%p\n", (unsigned long)hr, static_cast<void*>(second));
    CHECK(SUCCEEDED(hr) && second != nullptr);
    if (second)
    {
        CHECK(second->GetGPUVirtualAddress() == location);
        second->Release();
    }

    printf("PROBE: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
