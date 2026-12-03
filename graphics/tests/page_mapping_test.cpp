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
    static HMODULE xmem;
    if (!xmem)
    {
        xmem = GetModuleHandleA("xmem.dll");
        if (!xmem)
            xmem = LoadLibraryA("xmem.dll");
    }
    return xmem;
}

static DWORDLONG sk_caller_rva(void* address)
{
    return 0;
}

#include "page_mapping.inc"

enum
{
    P9_PAGE = 0x10000,
    P9_POOL_PAGES = 8,
    P9_SPAN_MB = 32768,
    P9_PLACEHOLDER = 0x20402000,
    P9_MAPPABLE = 0x20
};

typedef PVOID(WINAPI* P9_VALLOC)(PVOID, SIZE_T, DWORD, ULONGLONG, DWORD);
typedef BOOL(WINAPI* P9_ALLOC)(ULONGLONG, PULONG_PTR, PULONG_PTR);
typedef PVOID(WINAPI* P9_MAP)(PVOID, ULONG_PTR, PULONG_PTR);
typedef ULONG_PTR(WINAPI* P9_PFN)(PVOID);

static P9_ALLOC p9_alloc;
static P9_MAP p9_map;
static P9_VALLOC p9_valloc;
static ULONG_PTR p9_pool_pfn[P9_POOL_PAGES];
static uint8_t* p9_pool;

static uint8_t* p9_span()
{
    return static_cast<uint8_t*>(p9_valloc(nullptr, (SIZE_T)P9_SPAN_MB << 20, P9_PLACEHOLDER, P9_MAPPABLE, 0x4));
}

static bool p9_map_pool()
{
    ULONG_PTR n = P9_POOL_PAGES;
    if (!p9_alloc(0, &n, p9_pool_pfn) || n != P9_POOL_PAGES)
        return false;
    if (p9_map(p9_pool, P9_POOL_PAGES, p9_pool_pfn) != p9_pool)
        return false;
    for (int i = 0; i < P9_POOL_PAGES; ++i)
        memset(p9_pool + (SIZE_T)i * P9_PAGE, 0x10 + i, P9_PAGE);
    return true;
}

static bool p9_is_pool_page(const void* at, int index)
{
    return memcmp(at, p9_pool + (SIZE_T)index * P9_PAGE, P9_PAGE) == 0;
}

static bool p9_reserved(const void* at)
{
    MEMORY_BASIC_INFORMATION info;
    memset(&info, 0, sizeof(info));
    return VirtualQuery(at, &info, sizeof(info)) == sizeof(info) && info.State == MEM_RESERVE;
}

static D3D12XBOX_PAGE_MAPPING_RANGE p9_range(UINT type, UINT start, UINT pages)
{
    D3D12XBOX_PAGE_MAPPING_RANGE range;
    range.RangeType = static_cast<D3D12XBOX_PAGE_MAPPING_RANGE_TYPE>(type);
    range.StartPageIndexInPool = start;
    range.PageCount = pages;
    return range;
}

static HRESULT p9_copy(uint8_t* dest, UINT range_count, const D3D12XBOX_PAGE_MAPPING_RANGE* ranges)
{
    return sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), range_count, ranges,
        reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE);
}

int main()
{
    SetEnvironmentVariableA("XMEM_KIT_ALIAS", "mirror");
    HMODULE xmem = sk_xmem_module();
    p9_valloc = xmem ? reinterpret_cast<P9_VALLOC>(GetProcAddress(xmem, "XMemVirtualAlloc")) : nullptr;
    p9_alloc = xmem ? reinterpret_cast<P9_ALLOC>(GetProcAddress(xmem, "XMemAllocatePhysicalPages")) : nullptr;
    p9_map = xmem ? reinterpret_cast<P9_MAP>(GetProcAddress(xmem, "XMemMapPhysicalPages")) : nullptr;
    P9_PFN poa = xmem ? reinterpret_cast<P9_PFN>(GetProcAddress(xmem, "xmem_kit_page_of_address")) : nullptr;
    if (!p9_valloc || !p9_alloc || !p9_map || !poa)
    {
        printf("P9: FAIL xmem.dll exports missing (run from build/run with xmem.dll)\n");
        return 2;
    }
    p9_pool = p9_span();
    if (!p9_pool || !p9_map_pool())
    {
        printf("P9: FAIL pool setup\n");
        return 2;
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 3, 2);
        P9_CHECK(p9_copy(dest, 1, &range) == S_OK);
        P9_CHECK(p9_is_pool_page(dest, 3));
        P9_CHECK(p9_is_pool_page(dest + P9_PAGE, 3));
        P9_CHECK(poa(dest) == p9_pool_pfn[3]);
        P9_CHECK(poa(p9_pool + 3 * P9_PAGE) == p9_pool_pfn[3]);
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 1, 3);
        P9_CHECK(p9_copy(dest + 8 * P9_PAGE, 1, &range) == S_OK);
        P9_CHECK(p9_is_pool_page(dest + 8 * P9_PAGE, 1));
        P9_CHECK(p9_is_pool_page(dest + 9 * P9_PAGE, 2));
        P9_CHECK(p9_is_pool_page(dest + 10 * P9_PAGE, 3));
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE ranges[2];
        ranges[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE, 0, 2);
        ranges[1] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 4, 1);
        P9_CHECK(p9_copy(dest + 16 * P9_PAGE, 2, ranges) == S_OK);
        P9_CHECK(p9_reserved(dest + 16 * P9_PAGE));
        P9_CHECK(p9_reserved(dest + 17 * P9_PAGE));
        P9_CHECK(p9_is_pool_page(dest + 18 * P9_PAGE, 4));
    }

    {
        uint8_t* first = p9_span();
        uint8_t* second = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE r0[2];
        r0[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 0, 2);
        r0[1] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE, 0, 1);
        D3D12XBOX_PAGE_MAPPING_RANGE r1[1];
        r1[0] = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 6, 2);
        D3D12XBOX_PAGE_MAPPING_BATCH batches[2];
        batches[0].DestinationAddress = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(first);
        batches[0].RangeCount = 2;
        batches[0].pRanges = r0;
        batches[1].DestinationAddress = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(second);
        batches[1].RangeCount = 1;
        batches[1].pRanges = r1;
        P9_CHECK(sk_queue_CopyPageMappingsBatchX(nullptr, 2, batches,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_NONE) == S_OK);
        P9_CHECK(p9_is_pool_page(first, 0));
        P9_CHECK(p9_is_pool_page(first + P9_PAGE, 1));
        P9_CHECK(p9_is_pool_page(second, 6));
        P9_CHECK(p9_is_pool_page(second + P9_PAGE, 6));
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 2, 1);
        P9_CHECK(p9_copy(dest, 1, &range) == S_OK && poa(dest) == p9_pool_pfn[2]);
        D3D12XBOX_PAGE_MAPPING_RANGE null_range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES, 0, 1);
        P9_CHECK(p9_copy(dest, 1, &null_range) == S_OK);
        P9_CHECK(poa(dest) == 0);
        P9_CHECK(p9_reserved(dest));
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 0, 1);
        P9_CHECK(sk_queue_CopyPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1, &range,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES) == E_NOTIMPL);
        D3D12XBOX_PAGE_MAPPING_BATCH batch;
        batch.DestinationAddress = reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest);
        batch.RangeCount = 1;
        batch.pRanges = &range;
        P9_CHECK(sk_queue_CopyPageMappingsBatchX(nullptr, 1, &batch,
            reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(p9_pool), P9_POOL_PAGES, D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES) == E_NOTIMPL);
        P9_CHECK(sk_queue_ClearPageMappingsX(nullptr, reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(dest), 1,
            D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES) == E_NOTIMPL);
    }

    {
        uint8_t* dest = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE seed = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 5, 1);
        P9_CHECK(p9_copy(dest + 48 * P9_PAGE, 1, &seed) == S_OK);
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 6, 4);
        P9_CHECK(p9_copy(dest + 48 * P9_PAGE, 1, &range) == E_INVALIDARG);
        P9_CHECK(p9_is_pool_page(dest + 48 * P9_PAGE, 5));
    }

    {
        uint8_t* copied = p9_span();
        uint8_t* control = p9_span();
        uint8_t* target = p9_span();
        D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX, 0, 1);
        P9_CHECK(p9_copy(copied + 64 * 1024 * 1024, 1, &range) == S_OK);
        ULONG_PTR n = 1;
        ULONG_PTR pfn;
        P9_CHECK(p9_alloc(0, &n, &pfn) && n == 1);
        P9_CHECK(p9_map(control + 64 * 1024 * 1024, 1, &pfn) == control + 64 * 1024 * 1024);
        ULONG_PTR other[2];
        ULONG_PTR m = 2;
        P9_CHECK(p9_alloc(0, &m, other) && m == 2);
        errno_t copied_errno = 0;
        SetLastError(0);
        PVOID copied_next = p9_map(copied, 2, other);
        const DWORD copied_err = GetLastError();
        ULONG_PTR other2[2];
        ULONG_PTR m2 = 2;
        P9_CHECK(p9_alloc(0, &m2, other2) && m2 == 2);
        SetLastError(0);
        PVOID control_next = p9_map(control, 2, other2);
        const DWORD control_err = GetLastError();
        printf("P9 survival: copied=%p err=%lu control=%p err=%lu\n", copied_next, copied_err, control_next, control_err);
        P9_CHECK((copied_next == nullptr) == (control_next == nullptr));
        P9_CHECK(copied_err == control_err);
        (void)copied_errno;
        (void)target;
    }

    {
        uint8_t* dest = p9_span();
        static ULONG_PTR bench_pfn[1024];
        ULONG_PTR bn = 1024;
        if (!dest || !p9_alloc(0, &bn, bench_pfn) || bn != 1024)
        {
            printf("P9: FAIL bench setup\n");
            ++p9_failures;
        }
        else
        {
            D3D12XBOX_PAGE_MAPPING_RANGE range = p9_range(D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES, 0, 8);
            P9_CHECK(p9_copy(dest, 1, &range) == S_OK);
            LARGE_INTEGER f, a, b;
            QueryPerformanceFrequency(&f);
            QueryPerformanceCounter(&a);
            const HRESULT hr = p9_copy(dest + 1024 * P9_PAGE, 1, &range);
            QueryPerformanceCounter(&b);
            const double us = ((double)(b.QuadPart - a.QuadPart) * 1000000.0) / (double)f.QuadPart;
            printf("P9 bench: INCREMENTING 8 pages us_per_page=%.2f total_us=%.0f hr=0x%08lx\n", us / 8.0, us, (unsigned long)hr);
            P9_CHECK(hr == S_OK || hr == 0x800701e7);
        }
    }

    printf("P9 RESULT: %s (%d failures)\n", p9_failures ? "FAIL" : "ALL PASSED", p9_failures);
    return p9_failures ? 1 : 0;
}
