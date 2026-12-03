#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

static int p9_failures;

#define P9_CHECK(cond) do { if (!(cond)) { printf("P9: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++p9_failures; } else printf("P9: ok %s\n", #cond); } while (0)

void sk_xbox_log(const char* message)
{
    printf("P9 log: %s\n", message);
}

static HMODULE sk_xmem_module()
{
    return nullptr;
}

static DWORDLONG sk_caller_rva(void* address)
{
    return 0;
}

#include "page_mapping.inc"

enum { P9_PAGE = 0x10000, P9_POOL_PAGES = 8, P9_DEST_PAGES = 8 };

static uint8_t* p9_pool;

static void p9_fill_pool()
{
    for (int i = 0; i < P9_POOL_PAGES; ++i)
        memset(p9_pool + i * P9_PAGE, 0x10 + i, P9_PAGE);
}

static bool p9_is_pool_page(const void* at, int index)
{
    return memcmp(at, p9_pool + index * P9_PAGE, P9_PAGE) == 0;
}

static bool p9_all_bytes(const void* at, uint8_t value)
{
    const uint8_t* bytes = static_cast<const uint8_t*>(at);
    for (int i = 0; i < P9_PAGE; ++i)
        if (bytes[i] != value)
            return false;
    return true;
}

static uint8_t* p9_commit(int pages)
{
    return static_cast<uint8_t*>(VirtualAlloc(nullptr, static_cast<SIZE_T>(pages) * P9_PAGE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
}

static D3D12XBOX_PAGE_MAPPING_RANGE p9_range(UINT type, UINT start, UINT pages)
{
    D3D12XBOX_PAGE_MAPPING_RANGE range;
    range.RangeType = static_cast<D3D12XBOX_PAGE_MAPPING_RANGE_TYPE>(type);
    range.StartPageIndexInPool = start;
    range.PageCount = pages;
    return range;
}

int main()
{
    p9_pool = p9_commit(P9_POOL_PAGES);
    uint8_t* dest = p9_commit(P9_DEST_PAGES);
    uint8_t* reserved = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4 * P9_PAGE, MEM_RESERVE, PAGE_NOACCESS));
    if (!p9_pool || !dest || !reserved)
    {
        printf("P9: FAIL allocation\n");
        return 2;
    }
    p9_fill_pool();

    {
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 3, 2);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        P9_CHECK(p9_is_pool_page(dest, 3));
        P9_CHECK(p9_is_pool_page(dest + P9_PAGE, 3));
    }

    {
        memset(dest, 0, P9_DEST_PAGES * P9_PAGE);
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 1, 3);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        P9_CHECK(p9_is_pool_page(dest, 1));
        P9_CHECK(p9_is_pool_page(dest + P9_PAGE, 2));
        P9_CHECK(p9_is_pool_page(dest + 2 * P9_PAGE, 3));
    }

    {
        memset(dest, 0xAB, P9_DEST_PAGES * P9_PAGE);
        D3D12XBOX_PAGE_MAPPING_RANGE ranges[2];
        ranges[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE, 0, 1);
        ranges[1] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 4, 1);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 2, ranges,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        P9_CHECK(p9_all_bytes(dest, 0xAB));
        P9_CHECK(p9_is_pool_page(dest + P9_PAGE, 4));
    }

    {
        memset(dest, 0xCD, P9_DEST_PAGES * P9_PAGE);
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES, 0, 1);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        P9_CHECK(p9_all_bytes(dest, 0xCD));
    }

    {
        memset(dest, 0, P9_DEST_PAGES * P9_PAGE);
        D3D12XBOX_PAGE_MAPPING_RANGE first[2];
        first[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 0, 2);
        first[1] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE, 0, 1);
        D3D12XBOX_PAGE_MAPPING_RANGE second[1];
        second[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 6, 2);
        D3D12XBOX_PAGE_MAPPING_BATCH batches[2];
        batches[0].DestinationAddress = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest);
        batches[0].RangeCount = 2;
        batches[0].pRanges = first;
        batches[1].DestinationAddress = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest + 3 * P9_PAGE);
        batches[1].RangeCount = 1;
        batches[1].pRanges = second;
        const HRESULT hr = sk_queue_CopyPageMappingsBatchX(nullptr, 2, batches,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        P9_CHECK(p9_is_pool_page(dest, 0));
        P9_CHECK(p9_is_pool_page(dest + P9_PAGE, 1));
        P9_CHECK(p9_all_bytes(dest + 2 * P9_PAGE, 0));
        P9_CHECK(p9_is_pool_page(dest + 3 * P9_PAGE, 6));
        P9_CHECK(p9_is_pool_page(dest + 4 * P9_PAGE, 6));
    }

    {
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 5, 1);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(reserved), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
        MEMORY_BASIC_INFORMATION info;
        memset(&info, 0, sizeof(info));
        const bool committed_ok = VirtualQuery(reserved, &info, sizeof(info)) == sizeof(info) && info.State == MEM_COMMIT;
        P9_CHECK(committed_ok);
        if (committed_ok)
            P9_CHECK(p9_is_pool_page(reserved, 5));
    }

    {
        typedef PVOID(WINAPI* P9_ALLOC2)(HANDLE, PVOID, SIZE_T, ULONG, ULONG, MEM_EXTENDED_PARAMETER*, ULONG);
        HMODULE kernelbase = GetModuleHandleA("kernelbase.dll");
        P9_ALLOC2 alloc2 = kernelbase ? reinterpret_cast<P9_ALLOC2>(GetProcAddress(kernelbase, "VirtualAlloc2")) : nullptr;
        uint8_t* placeholder = alloc2 ? static_cast<uint8_t*>(alloc2(GetCurrentProcess(), nullptr, 4 * P9_PAGE,
            MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS, nullptr, 0)) : nullptr;
        if (!placeholder)
        {
            printf("P9: FAIL placeholder allocation\n");
            ++p9_failures;
        }
        else
        {
            D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 7, 1);
            const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(placeholder), 1, &range,
                reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
            P9_CHECK(hr == S_OK);
            MEMORY_BASIC_INFORMATION info;
            memset(&info, 0, sizeof(info));
            const bool committed_ok = VirtualQuery(placeholder, &info, sizeof(info)) == sizeof(info) && info.State == MEM_COMMIT;
            P9_CHECK(committed_ok);
            if (committed_ok)
            {
                P9_CHECK(p9_is_pool_page(placeholder, 7));
                MEMORY_BASIC_INFORMATION tail;
                memset(&tail, 0, sizeof(tail));
                P9_CHECK(VirtualQuery(placeholder + 3 * P9_PAGE, &tail, sizeof(tail)) == sizeof(tail) && tail.State == MEM_RESERVE);
            }
        }
    }

    {
        const HRESULT hr = sk_queue_ClearPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 2, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == S_OK);
    }

    {
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 6, 4);
        const HRESULT hr = sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
        P9_CHECK(hr == E_INVALIDARG);
    }

    printf("P9 RESULT: %s (%d failures)\n", p9_failures ? "FAIL" : "ALL PASSED", p9_failures);
    return p9_failures ? 1 : 0;
}
