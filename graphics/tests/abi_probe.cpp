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

int main()
{
    sk_pc_api* api = sk_pc_api_get();
    sk_pc_object* dev = nullptr;
    HRESULT hr = api->create_device(&dev);
    printf("pc create_device hr=0x%08lx max_version=%u\n", (unsigned long)hr, dev ? api->device_max_version(dev) : 0);
    if (FAILED(hr))
        return 1;
    sk_pc_descriptor_heap_desc hd;
    memset(&hd, 0, sizeof(hd));
    hd.Type = 2;
    hd.NumDescriptors = 3;
    sk_pc_object* heap = nullptr;
    hr = api->device_create_descriptor_heap(dev, &hd, &heap);
    printf("pc create heap hr=0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr))
        return 1;
    sk_cpu_descriptor_handle via_api = api->heap_get_cpu_start(heap);
    D3D12_CPU_DESCRIPTOR_HANDLE direct;
    memset(&direct, 0, sizeof(direct));
    reinterpret_cast<ID3D12DescriptorHeap*>(heap)->GetCPUDescriptorHandleForHeapStart(&direct);
    printf("hidden-pointer direct=0x%llx shim=0x%llx match=%d\n", (unsigned long long)direct.ptr, (unsigned long long)via_api.ptr, direct.ptr == via_api.ptr);
    sk_pc_descriptor_heap_desc back;
    memset(&back, 0xcc, sizeof(back));
    api->heap_get_desc(heap, &back);
    printf("heap desc type=%u num=%u\n", back.Type, back.NumDescriptors);
    uint8_t luid[8];
    api->device_get_adapter_luid(dev, luid);
    printf("adapter luid nonzero=%d\n", luid[0] != 0 || luid[7] != 0);
    int ok = direct.ptr == via_api.ptr && back.NumDescriptors == 3 && api->object_release(heap) == 0;
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC bd;
    memset(&bd, 0, sizeof(bd));
    bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bd.Width = 4096;
    bd.Height = 1;
    bd.DepthOrArraySize = 1;
    bd.MipLevels = 1;
    bd.SampleDesc.Count = 1;
    bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    sk_pc_object* upload = nullptr;
    sk_pc_object* readback = nullptr;
    hr = api->device_create_committed_resource(dev, &hp, &bd, 0, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, &upload);
    printf("pc upload hr=0x%08lx\n", (unsigned long)hr);
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    hr = api->device_create_committed_resource(dev, &hp, &bd, 0, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &readback);
    printf("pc readback hr=0x%08lx\n", (unsigned long)hr);
    sk_pc_object* queue = nullptr;
    sk_pc_command_queue_desc qd;
    memset(&qd, 0, sizeof(qd));
    hr = api->device_create_command_queue(dev, &qd, &queue);
    sk_pc_object* alloc = nullptr;
    hr = api->device_create_command_allocator(dev, SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc);
    sk_pc_object* list = nullptr;
    hr = api->device_create_command_list(dev, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list);
    UINT pattern[1024];
    for (UINT i = 0; i < 1024; ++i)
        pattern[i] = 0xA5000000u | i;
    void* mapped = nullptr;
    hr = api->resource_map(upload, &mapped, nullptr);
    printf("pc map upload hr=0x%08lx mapped=%p\n", (unsigned long)hr, mapped);
    if (mapped)
        memcpy(mapped, pattern, sizeof(pattern));
    api->resource_unmap(upload, nullptr);
    api->list_copy_buffer_region(list, readback, 0, upload, 0, sizeof(pattern));
    hr = api->list_close(list);
    api->queue_execute_command_lists(queue, 1, &list);
    hr = api->command_queue_wait_idle(queue, dev);
    printf("pc wait idle hr=0x%08lx\n", (unsigned long)hr);
    void* out = nullptr;
    hr = api->resource_map(readback, &out, nullptr);
    int same = out && memcmp(out, pattern, sizeof(pattern)) == 0;
    printf("pc direct copy readback identical=%d first=0x%08x hr=0x%08lx\n", same, out ? ((UINT*)out)[0] : 0u, (unsigned long)hr);
    if (out)
        api->resource_unmap(readback, nullptr);
    ok = ok && same;
    HMODULE xmem = LoadLibraryA("xmem.dll");
    printf("pc: xmem.dll=%p\n", (void*)xmem);
    if (xmem)
    {
        typedef ULONGLONG(WINAPI* sk_pfn_u64)(void);
        sk_pfn_u64 arena_base = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_base"));
        sk_pfn_u64 arena_size = reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_size"));
        uint64_t base = arena_base ? arena_base() : 0;
        uint64_t size = arena_size ? arena_size() : 0;
        printf("pc: arena base=0x%llx size=%llu\n", (unsigned long long)base, (unsigned long long)size);
        sk_pc_object* arena_heap = nullptr;
        hr = api->device_open_existing_heap_from_address(dev, reinterpret_cast<const void*>(base), &arena_heap);
        printf("pc: OpenExistingHeapFromAddress(arena) hr=0x%08lx\n", (unsigned long)hr);
        if (SUCCEEDED(hr))
        {
            sk_pc_object* arena_res = nullptr;
            D3D12_RESOURCE_DESC ad = bd;
            ad.Width = 65536;
            hr = api->device_create_placed_resource(dev, arena_heap, 0, &ad, 0, D3D12_RESOURCE_STATE_COPY_SOURCE, 1, nullptr, &arena_res);
            printf("pc: CreatePlacedResource(arena, COPY_SOURCE) hr=0x%08lx res=%p\n", (unsigned long)hr, arena_res);
            if (arena_res)
                printf("pc: arena resource GetGPUVirtualAddress=0x%llx (arena base 0x%llx)\n", (unsigned long long)reinterpret_cast<ID3D12Resource*>(arena_res)->GetGPUVirtualAddress(), (unsigned long long)base);
            if (arena_res)
            {
                void* arena_mapped = nullptr;
                hr = api->resource_map(arena_res, &arena_mapped, nullptr);
                printf("pc: arena resource Map hr=0x%08lx mapped=%p (arena base 0x%llx)\n", (unsigned long)hr, arena_mapped, (unsigned long long)base);
                if (arena_mapped)
                {
                    UINT* p = static_cast<UINT*>(arena_mapped);
                    for (UINT i = 0; i < 16384; ++i)
                        p[i] = 0x5A000000u | i;
                    int alias = true;
                    for (UINT i = 0; i < 16384; ++i)
                        alias = alias && reinterpret_cast<const UINT*>(base)[i] == (0x5A000000u | i);
                    printf("pc: arena alias check (write via Map, read via arena address): identical=%d\n", alias);
                }
                api->object_release(arena_res);
            }
            api->object_release(arena_heap);
        }
    }
    api->object_release(upload);
    api->object_release(readback);
    {
        D3D12_HEAP_PROPERTIES default_hp;
        memset(&default_hp, 0, sizeof(default_hp));
        default_hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC fd = bd;
        fd.Flags = D3D12_RESOURCE_FLAG_NONE;
        sk_pc_object* mapped = nullptr;
        const uint32_t xs_rtas = 0x80u | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | 0x10000u;
        hr = api->device_create_committed_resource(dev, &default_hp, &fd, xs_rtas, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, &mapped);
        uint32_t reached = 0xDEADu;
        if (SUCCEEDED(hr) && mapped)
        {
            D3D12_RESOURCE_DESC got;
            memset(&got, 0, sizeof(got));
            reinterpret_cast<ID3D12Resource*>(mapped)->GetDesc(&got);
            reached = static_cast<uint32_t>(got.Flags);
        }
        const uint32_t expected = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE;
        printf("pc: XS flags 0x%08x reached the PC as 0x%08x (expected 0x%08x) hr=0x%08lx\n", xs_rtas, reached, expected, (unsigned long)hr);
        ok = ok && reached == expected;
        if (mapped)
            api->object_release(mapped);
    }
    {
        sk_pc_descriptor_heap_desc hd2;
        memset(&hd2, 0, sizeof(hd2));
        hd2.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        hd2.NumDescriptors = 64;
        sk_pc_object* big_heap = nullptr;
        hr = api->device_create_descriptor_heap(dev, &hd2, &big_heap);
        sk_cpu_descriptor_handle base = api->heap_get_cpu_start(big_heap);
        D3D12_CPU_DESCRIPTOR_HANDLE starts[24];
        uint32_t sizes[24];
        for (uint32_t i = 0; i < 24; ++i)
        {
            starts[i].ptr = base.ptr;
            sizes[i] = 1;
        }
        api->device_copy_descriptors(dev, 24, reinterpret_cast<const sk_cpu_descriptor_handle*>(starts), sizes, 1, reinterpret_cast<const sk_cpu_descriptor_handle*>(starts), sizes, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        printf("pc: CopyDescriptors with 24 dest ranges forwarded without the 16-range limit\n");
        if (big_heap)
            api->object_release(big_heap);
    }
    api->object_release(queue);
    api->object_release(alloc);
    api->object_release(dev);
    printf("abi_probe: %s\n", ok ? "match" : "MISMATCH");
    return ok ? 0 : 1;
}
