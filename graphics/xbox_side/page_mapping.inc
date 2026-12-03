#ifndef SK_PAGE_MAPPING_INC
#define SK_PAGE_MAPPING_INC

enum { SK_PAGE_MAPPING_TRACE_CALLS = 8, SK_PAGE_MAPPING_VERIFY_PAGES = 8, SK_PAGE_MAPPING_TRACE_BATCHES = 8 };

static volatile LONG sk_page_mapping_copy_calls;
static volatile LONG sk_page_mapping_clear_calls;
static volatile LONG sk_page_mapping_batch_calls;
static volatile LONG64 sk_page_mapping_type_pages[4];
static volatile LONG64 sk_page_mapping_mapped;
static volatile LONG64 sk_page_mapping_unmapped;
static volatile LONG64 sk_page_mapping_verified;
static volatile LONG64 sk_page_mapping_mismatched;
static volatile LONG64 sk_page_mapping_failed;
static volatile LONG64 sk_page_mapping_verified_budget = SK_PAGE_MAPPING_VERIFY_PAGES;

typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);
typedef BOOL(WINAPI* sk_pfn_unmap_pages)(PVOID, ULONG_PTR);
typedef ULONG_PTR(WINAPI* sk_pfn_page_of_address)(PVOID);
typedef SIZE_T(WINAPI* sk_pfn_page_size)(VOID);

static void* sk_page_mapping_export(const char* name)
{
    HMODULE xmem = sk_xmem_module();
    return xmem ? reinterpret_cast<void*>(GetProcAddress(xmem, name)) : nullptr;
}

static sk_pfn_map_pages sk_page_mapping_map_fn()
{
    static sk_pfn_map_pages fn;
    if (!fn)
        fn = reinterpret_cast<sk_pfn_map_pages>(sk_page_mapping_export("xmem_kit_place_pages"));
    return fn;
}

static sk_pfn_unmap_pages sk_page_mapping_unmap_fn()
{
    static sk_pfn_unmap_pages fn;
    if (!fn)
        fn = reinterpret_cast<sk_pfn_unmap_pages>(sk_page_mapping_export("xmem_kit_unplace_pages"));
    return fn;
}

static sk_pfn_page_of_address sk_page_mapping_page_fn()
{
    static sk_pfn_page_of_address fn;
    if (!fn)
        fn = reinterpret_cast<sk_pfn_page_of_address>(sk_page_mapping_export("xmem_kit_page_of_address"));
    return fn;
}

static uint64_t sk_page_mapping_page_size()
{
    static uint64_t size;
    if (!size)
    {
        sk_pfn_page_size fn = reinterpret_cast<sk_pfn_page_size>(sk_page_mapping_export("xmem_kit_page_size"));
        size = fn ? static_cast<uint64_t>(fn()) : 0;
        if (!size)
            size = 0x10000;
    }
    return size;
}

static const char* sk_page_mapping_type_name(UINT type)
{
    switch (type)
    {
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES: return "INCREMENTING";
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX: return "CONSTANT";
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES: return "NULL";
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE: return "SKIP";
        default: return "UNKNOWN";
    }
}

static bool sk_page_mapping_range_valid(const D3D12XBOX_PAGE_MAPPING_RANGE& range, UINT pool_pages)
{
    switch (static_cast<UINT>(range.RangeType))
    {
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES:
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE:
            return true;
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES:
            return static_cast<uint64_t>(range.StartPageIndexInPool) + range.PageCount <= pool_pages;
        case D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX:
            return range.PageCount == 0 || static_cast<uint64_t>(range.StartPageIndexInPool) < pool_pages;
        default:
            return false;
    }
}

static void sk_page_mapping_log_ranges(const char* where, UINT range_count, const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges)
{
    if (!p_ranges)
        return;
    for (UINT r = 0; r < range_count; ++r)
    {
        char line[256];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "  %s range %u/%u type=%s start=%u pages=%u", where, r, range_count,
            sk_page_mapping_type_name(p_ranges[r].RangeType), p_ranges[r].StartPageIndexInPool, p_ranges[r].PageCount);
        if (n > 0)
            sk_xbox_log(line);
    }
}

static void sk_page_mapping_log_once(const char* api, LONG call, D3D12_GPU_VIRTUAL_ADDRESS destination,
    UINT batch_count, const D3D12XBOX_PAGE_MAPPING_BATCH* p_batches, UINT range_count,
    const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges, D3D12_GPU_VIRTUAL_ADDRESS pool, UINT pool_pages,
    UINT flags, void* return_address)
{
    LONG64 typed[4] = { 0, 0, 0, 0 };
    if (p_ranges)
        for (UINT i = 0; i < range_count; ++i)
        {
            const UINT type = static_cast<UINT>(p_ranges[i].RangeType);
            if (type < 4)
                typed[type] += p_ranges[i].PageCount;
        }
    if (p_batches)
        for (UINT b = 0; b < batch_count; ++b)
            if (p_batches[b].pRanges)
                for (UINT i = 0; i < p_batches[b].RangeCount; ++i)
                {
                    const UINT type = static_cast<UINT>(p_batches[b].pRanges[i].RangeType);
                    if (type < 4)
                        typed[type] += p_batches[b].pRanges[i].PageCount;
                }
    for (int i = 0; i < 4; ++i)
        InterlockedAdd64(&sk_page_mapping_type_pages[i], typed[i]);
    if (call > SK_PAGE_MAPPING_TRACE_CALLS)
        return;
    char line[512];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "%s call #%ld dest=0x%llx batches=%u pool=0x%llx pool_pages=%u pages incr=%lld const=%lld null=%lld skip=%lld flags=0x%x [caller rva 0x%llx]",
        api, call, (unsigned long long)destination, batch_count, (unsigned long long)pool, pool_pages,
        (long long)typed[0], (long long)typed[1], (long long)typed[2], (long long)typed[3], flags,
        (unsigned long long)sk_caller_rva(return_address));
    if (n > 0)
        sk_xbox_log(line);
    if (!p_batches)
    {
        sk_page_mapping_log_ranges("dest", range_count, p_ranges);
        return;
    }
    for (UINT b = 0; b < batch_count && b < SK_PAGE_MAPPING_TRACE_BATCHES; ++b)
    {
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "  batch %u/%u dest=0x%llx ranges=%u", b, batch_count,
            (unsigned long long)p_batches[b].DestinationAddress, p_batches[b].RangeCount);
        if (n > 0)
            sk_xbox_log(line);
        char where[32];
        _snprintf_s(where, sizeof(where), _TRUNCATE, "batch%u", b);
        sk_page_mapping_log_ranges(where, p_batches[b].RangeCount, p_batches[b].pRanges);
    }
}

static void sk_page_mapping_counts(const char* api, LONG call)
{
    char line[288];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "%s result: mapped=%lld unmapped=%lld verified=%lld mismatched=%lld failed=%lld",
        api, (long long)InterlockedCompareExchange64(&sk_page_mapping_mapped, 0, 0),
        (long long)InterlockedCompareExchange64(&sk_page_mapping_unmapped, 0, 0),
        (long long)InterlockedCompareExchange64(&sk_page_mapping_verified, 0, 0),
        (long long)InterlockedCompareExchange64(&sk_page_mapping_mismatched, 0, 0),
        (long long)InterlockedCompareExchange64(&sk_page_mapping_failed, 0, 0));
    if (n > 0 && call <= SK_PAGE_MAPPING_TRACE_CALLS)
        sk_xbox_log(line);
}

static void sk_page_mapping_verify(uint64_t destination, uint64_t source)
{
    if (InterlockedDecrement64(&sk_page_mapping_verified_budget) < 0)
        return;
    const size_t page_size = static_cast<size_t>(sk_page_mapping_page_size());
    if (memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(destination)),
               reinterpret_cast<const void*>(static_cast<uintptr_t>(source)), page_size) == 0)
    {
        InterlockedIncrement64(&sk_page_mapping_verified);
        return;
    }
    InterlockedIncrement64(&sk_page_mapping_mismatched);
    char line[192];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CopyPageMappingsX: readback mismatch dest=0x%llx",
        (unsigned long long)destination);
    if (n > 0)
        sk_xbox_log(line);
}

static HRESULT sk_page_mapping_map_run(uint64_t destination, ULONG_PTR count, ULONG_PTR* pfns)
{
    sk_pfn_map_pages map = sk_page_mapping_map_fn();
    if (!map)
        return E_NOTIMPL;
    if (!map(reinterpret_cast<void*>(static_cast<uintptr_t>(destination)), count, pfns))
    {
        const HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
        char line[384];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "CopyPageMappingsX: map failed dest=0x%llx pages=%llu hr=0x%08lx",
            (unsigned long long)destination, (unsigned long long)count, (unsigned long)hr);
        if (n > 0)
            sk_xbox_log(line);
        static volatile LONG detailed;
        if (InterlockedIncrement(&detailed) <= 3)
        {
            MEMORY_BASIC_INFORMATION info;
            sk_kit_span span;
            memset(&info, 0, sizeof(info));
            VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(destination)), &info, sizeof(info));
            const bool known = sk_span_of(destination, &span);
            n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "CopyPageMappingsX: dest state=0x%lx type=0x%lx protect=0x%lx region=0x%llx span=%d base=0x%llx size=0x%llx mappable=%u in_arena=%u placeholder=%u",
                (unsigned long)info.State, (unsigned long)info.Type, (unsigned long)info.Protect,
                (unsigned long long)info.RegionSize, known ? 1 : 0,
                (unsigned long long)span.base, (unsigned long long)span.size, span.mappable, span.in_arena, span.placeholder);
            if (n > 0)
                sk_xbox_log(line);
        }
        InterlockedIncrement64(&sk_page_mapping_failed);
        return hr;
    }
    InterlockedAdd64(&sk_page_mapping_mapped, (LONG64)count);
    return S_OK;
}

static HRESULT sk_page_mapping_unmap_run(uint64_t destination, ULONG_PTR count)
{
    sk_pfn_unmap_pages unmap = sk_page_mapping_unmap_fn();
    if (!unmap)
        return E_NOTIMPL;
    if (!unmap(reinterpret_cast<void*>(static_cast<uintptr_t>(destination)), count))
    {
        const DWORD err = GetLastError();
        if (err == ERROR_INVALID_ADDRESS)
            return S_OK;
        InterlockedIncrement64(&sk_page_mapping_failed);
        return HRESULT_FROM_WIN32(err);
    }
    InterlockedAdd64(&sk_page_mapping_unmapped, (LONG64)count);
    return S_OK;
}

static HRESULT sk_page_mapping_unmap_page(uint64_t destination)
{
    return sk_page_mapping_unmap_run(destination, 1);
}

static HRESULT sk_page_mapping_apply_ranges(D3D12_GPU_VIRTUAL_ADDRESS destination, UINT range_count,
    const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges, D3D12_GPU_VIRTUAL_ADDRESS pool, UINT pool_pages)
{
    const uint64_t page_size = sk_page_mapping_page_size();
    sk_pfn_page_of_address page_of = sk_page_mapping_page_fn();
    if (!p_ranges)
        return E_INVALIDARG;
    for (UINT r = 0; r < range_count; ++r)
    {
        if (!sk_page_mapping_range_valid(p_ranges[r], pool_pages))
        {
            sk_xbox_log("CopyPageMappingsX: a range is outside the pool or has an unknown type, E_INVALIDARG");
            InterlockedIncrement64(&sk_page_mapping_failed);
            return E_INVALIDARG;
        }
        const UINT type = static_cast<UINT>(p_ranges[r].RangeType);
        if (type != D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES && type != D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE &&
            (!pool || !page_of))
        {
            sk_xbox_log("CopyPageMappingsX: no xmem page resolver for a pool range, E_NOTIMPL");
            InterlockedIncrement64(&sk_page_mapping_failed);
            return E_NOTIMPL;
        }
    }
    uint64_t cursor = destination;
    for (UINT r = 0; r < range_count; ++r)
    {
        const D3D12XBOX_PAGE_MAPPING_RANGE& range = p_ranges[r];
        const UINT type = static_cast<UINT>(range.RangeType);
        if (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE)
        {
            cursor += static_cast<uint64_t>(range.PageCount) * page_size;
            continue;
        }
        if (!range.PageCount)
            continue;
        if (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES)
        {
            const HRESULT hr = sk_page_mapping_unmap_run(cursor, range.PageCount);
            if (FAILED(hr))
                return hr;
        }
        else
        {
            ULONG_PTR* pfns = static_cast<ULONG_PTR*>(HeapAlloc(GetProcessHeap(), 0, sizeof(ULONG_PTR) * range.PageCount));
            if (!pfns)
            {
                sk_xbox_log("CopyPageMappingsX: no heap for the page table, E_OUTOFMEMORY");
                InterlockedIncrement64(&sk_page_mapping_failed);
                return E_OUTOFMEMORY;
            }
            for (UINT i = 0; i < range.PageCount; ++i)
            {
                const UINT at = type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX ? range.StartPageIndexInPool : range.StartPageIndexInPool + i;
                const uint64_t source = static_cast<uint64_t>(pool) + static_cast<uint64_t>(at) * page_size;
                pfns[i] = page_of(reinterpret_cast<void*>(static_cast<uintptr_t>(source)));
                if (!pfns[i])
                {
                    HeapFree(GetProcessHeap(), 0, pfns);
                    sk_xbox_log("CopyPageMappingsX: a pool page has no xmem token, E_INVALIDARG");
                    InterlockedIncrement64(&sk_page_mapping_failed);
                    return E_INVALIDARG;
                }
            }
            const HRESULT hr = sk_page_mapping_map_run(cursor, range.PageCount, pfns);
            HeapFree(GetProcessHeap(), 0, pfns);
            if (FAILED(hr))
                return hr;
            for (UINT i = 0; i < range.PageCount; ++i)
            {
                if (InterlockedCompareExchange64(&sk_page_mapping_verified_budget, 0, 0) <= 0)
                    break;
                const UINT at = type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX ? range.StartPageIndexInPool : range.StartPageIndexInPool + i;
                sk_page_mapping_verify(cursor + static_cast<uint64_t>(i) * page_size,
                    static_cast<uint64_t>(pool) + static_cast<uint64_t>(at) * page_size);
            }
        }
        cursor += static_cast<uint64_t>(range.PageCount) * page_size;
    }
    return S_OK;
}

HRESULT D3DAPI sk_queue_CopyPageMappingsX(ID3D12CommandQueue* pQueue,
    D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT RangeCount,
    const D3D12XBOX_PAGE_MAPPING_RANGE* pRanges, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress,
    UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_copy_calls);
    sk_page_mapping_log_once("CopyPageMappingsX", call, DestinationAddress, 1, nullptr, RangeCount, pRanges,
        SourcePagePoolAddress, SourcePagePoolPageCount, static_cast<UINT>(Flags), __builtin_return_address(0));
    if (!RangeCount)
        return S_OK;
    if (!pRanges)
        return E_INVALIDARG;
    if (static_cast<UINT>(Flags) & D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES)
    {
        sk_xbox_log("CopyPageMappingsX: 2 MB pages are not modelled, E_NOTIMPL");
        return E_NOTIMPL;
    }
#ifdef SK_PAGE_MAPPING_STUB
    return E_NOTIMPL;
#endif
    const HRESULT hr = sk_page_mapping_apply_ranges(DestinationAddress, RangeCount, pRanges,
        SourcePagePoolAddress, SourcePagePoolPageCount);
    sk_page_mapping_counts("CopyPageMappingsX", call);
    return hr;
}

HRESULT D3DAPI sk_queue_ClearPageMappingsX(ID3D12CommandQueue* pQueue,
    D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT PageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_clear_calls);
    if (call <= SK_PAGE_MAPPING_TRACE_CALLS)
    {
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ClearPageMappingsX call #%ld dest=0x%llx pages=%u flags=0x%x [caller rva 0x%llx]",
            call, (unsigned long long)DestinationAddress, PageCount, static_cast<UINT>(Flags), (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (n > 0)
            sk_xbox_log(line);
    }
    if (!PageCount)
        return S_OK;
    if (static_cast<UINT>(Flags) & D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES)
    {
        sk_xbox_log("ClearPageMappingsX: 2 MB pages are not modelled, E_NOTIMPL");
        return E_NOTIMPL;
    }
#ifdef SK_PAGE_MAPPING_STUB
    return E_NOTIMPL;
#endif
    const uint64_t page_size = sk_page_mapping_page_size();
    HRESULT result = S_OK;
    uint64_t cursor = DestinationAddress;
    for (UINT page = 0; page < PageCount; ++page, cursor += page_size)
    {
        const HRESULT hr = sk_page_mapping_unmap_page(cursor);
        if (FAILED(hr) && SUCCEEDED(result))
            result = hr;
    }
    sk_page_mapping_counts("ClearPageMappingsX", call);
    return result;
}

HRESULT D3DAPI sk_queue_CopyPageMappingsBatchX(ID3D12CommandQueue* pQueue, UINT BatchCount,
    const D3D12XBOX_PAGE_MAPPING_BATCH* pBatches, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress,
    UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_batch_calls);
    sk_page_mapping_log_once("CopyPageMappingsBatchX", call, 0, BatchCount, pBatches, 0, nullptr,
        SourcePagePoolAddress, SourcePagePoolPageCount, static_cast<UINT>(Flags), __builtin_return_address(0));
    if (!BatchCount)
        return S_OK;
    if (!pBatches)
        return E_INVALIDARG;
    if (static_cast<UINT>(Flags) & D3D12XBOX_PAGE_MAPPING_FLAG_2MB_PAGES)
    {
        sk_xbox_log("CopyPageMappingsBatchX: 2 MB pages are not modelled, E_NOTIMPL");
        return E_NOTIMPL;
    }
    for (UINT b = 0; b < BatchCount; ++b)
    {
        if (!pBatches[b].RangeCount || !pBatches[b].pRanges)
            continue;
        for (UINT r = 0; r < pBatches[b].RangeCount; ++r)
            if (!sk_page_mapping_range_valid(pBatches[b].pRanges[r], SourcePagePoolPageCount))
            {
                sk_xbox_log("CopyPageMappingsBatchX: a range is outside the pool or has an unknown type, E_INVALIDARG");
                InterlockedIncrement64(&sk_page_mapping_failed);
                return E_INVALIDARG;
            }
    }
#ifdef SK_PAGE_MAPPING_STUB
    return E_NOTIMPL;
#endif
    HRESULT result = S_OK;
    for (UINT b = 0; b < BatchCount; ++b)
    {
        const D3D12XBOX_PAGE_MAPPING_BATCH& batch = pBatches[b];
        if (!batch.RangeCount || !batch.pRanges)
            continue;
        const HRESULT hr = sk_page_mapping_apply_ranges(batch.DestinationAddress, batch.RangeCount, batch.pRanges,
            SourcePagePoolAddress, SourcePagePoolPageCount);
        if (FAILED(hr) && SUCCEEDED(result))
            result = hr;
    }
    sk_page_mapping_counts("CopyPageMappingsBatchX", call);
    return result;
}

#endif
