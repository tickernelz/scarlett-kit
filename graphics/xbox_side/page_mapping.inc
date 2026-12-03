#ifndef SK_PAGE_MAPPING_INC
#define SK_PAGE_MAPPING_INC

enum { SK_PAGE_MAPPING_TRACE_CALLS = 8, SK_PAGE_MAPPING_TRACE_BATCHES = 8 };

static volatile LONG sk_page_mapping_copy_calls;
static volatile LONG sk_page_mapping_clear_calls;
static volatile LONG sk_page_mapping_batch_calls;
static volatile LONG64 sk_page_mapping_type_pages[4];
static volatile LONG sk_page_mapping_alias_ok;
static volatile LONG sk_page_mapping_copies;
static volatile LONG sk_page_mapping_committed;
static volatile LONG sk_page_mapping_verified;
static volatile LONG sk_page_mapping_mismatched;
static volatile LONG sk_page_mapping_unmapped;
static volatile LONG sk_page_mapping_failed;

typedef PVOID(WINAPI* sk_pfn_map_pages)(PVOID, ULONG_PTR, PULONG_PTR);
typedef ULONG_PTR(WINAPI* sk_pfn_page_of_address)(PVOID);
typedef SIZE_T(WINAPI* sk_pfn_page_size)(VOID);
typedef PVOID(WINAPI* sk_pfn_virtual_alloc2)(HANDLE, PVOID, SIZE_T, ULONG, ULONG, MEM_EXTENDED_PARAMETER*, ULONG);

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

static void* sk_page_mapping_export(const char* name)
{
    HMODULE xmem = sk_xmem_module();
    return xmem ? reinterpret_cast<void*>(GetProcAddress(xmem, name)) : nullptr;
}

static sk_pfn_map_pages sk_page_mapping_map_fn()
{
    static sk_pfn_map_pages fn;
    if (!fn)
        fn = reinterpret_cast<sk_pfn_map_pages>(sk_page_mapping_export("XMemMapPhysicalPages"));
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

static void sk_page_mapping_log_dest(const char* where, uint64_t address)
{
    static volatile LONG logged;
    if (InterlockedIncrement(&logged) > 6)
        return;
    MEMORY_BASIC_INFORMATION info;
    memset(&info, 0, sizeof(info));
    const SIZE_T got = VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof(info));
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%s dest=0x%llx query=%llu base=0x%llx region=0x%llx state=0x%lx protect=0x%lx type=0x%lx err=0x%lx",
        where, (unsigned long long)address, (unsigned long long)got,
        (unsigned long long)(got ? reinterpret_cast<uint64_t>(info.AllocationBase) : 0),
        (unsigned long long)(got ? static_cast<uint64_t>(info.RegionSize) : 0),
        (unsigned long)info.State, (unsigned long)info.Protect, (unsigned long)info.Type, (unsigned long)GetLastError());
    if (n > 0)
        sk_xbox_log(line);
}

static bool sk_page_mapping_writable(uint64_t address)
{
    MEMORY_BASIC_INFORMATION info;
    memset(&info, 0, sizeof(info));
    if (VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof(info)) != sizeof(info))
        return false;
    if (info.State != MEM_COMMIT)
        return false;
    if (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))
        return false;
    return true;
}

static sk_pfn_virtual_alloc2 sk_page_mapping_alloc2_fn()
{
    static sk_pfn_virtual_alloc2 fn;
    if (!fn)
    {
        HMODULE kb = GetModuleHandleA("kernelbase.dll");
        if (!kb)
            kb = GetModuleHandleA("kernel32.dll");
        if (kb)
            fn = reinterpret_cast<sk_pfn_virtual_alloc2>(GetProcAddress(kb, "VirtualAlloc2"));
    }
    return fn;
}

static HRESULT sk_page_mapping_commit(uint64_t destination, uint64_t bytes)
{
    void* at = reinterpret_cast<void*>(static_cast<uintptr_t>(destination));
    if (VirtualAlloc(at, static_cast<SIZE_T>(bytes), MEM_COMMIT, PAGE_READWRITE))
    {
        InterlockedIncrement(&sk_page_mapping_committed);
        return S_OK;
    }
    const DWORD direct = GetLastError();
    sk_pfn_virtual_alloc2 alloc2 = sk_page_mapping_alloc2_fn();
    if (!alloc2 || direct != ERROR_INVALID_ADDRESS)
        return HRESULT_FROM_WIN32(direct);
    if (!VirtualFree(at, static_cast<SIZE_T>(bytes), MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER))
        return HRESULT_FROM_WIN32(GetLastError());
    void* placed = alloc2(GetCurrentProcess(), at, static_cast<SIZE_T>(bytes),
        MEM_RESERVE | MEM_COMMIT | MEM_REPLACE_PLACEHOLDER, PAGE_READWRITE, nullptr, 0);
    if (!placed)
    {
        const DWORD split = GetLastError();
        sk_page_mapping_log_dest("CopyPageMappingsX: placeholder replace failed", destination);
        return HRESULT_FROM_WIN32(split);
    }
    InterlockedIncrement(&sk_page_mapping_committed);
    return S_OK;
}

static HRESULT sk_page_mapping_place(uint64_t destination, uint64_t source, ULONG_PTR pool_pfn)
{
    const uint64_t page_size = sk_page_mapping_page_size();
    sk_pfn_map_pages map = sk_page_mapping_map_fn();
    if (map && pool_pfn)
    {
        ULONG_PTR pfn = pool_pfn;
        if (map(reinterpret_cast<void*>(static_cast<uintptr_t>(destination)), 1, &pfn))
        {
            InterlockedIncrement(&sk_page_mapping_alias_ok);
            return S_OK;
        }
        static volatile LONG reported;
        if (InterlockedIncrement(&reported) <= 4)
        {
            char line[256];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CopyPageMappingsX: alias refused dest=0x%llx pfn=0x%llx err=0x%lx",
                (unsigned long long)destination, (unsigned long long)pool_pfn, (unsigned long)GetLastError());
            if (n > 0)
                sk_xbox_log(line);
        }
    }
    if (!sk_page_mapping_writable(destination))
    {
        const HRESULT hr = sk_page_mapping_commit(destination, page_size);
        if (FAILED(hr))
        {
            sk_page_mapping_log_dest("CopyPageMappingsX: destination not committed", destination);
            return hr;
        }
    }
    memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(destination)),
           reinterpret_cast<const void*>(static_cast<uintptr_t>(source)), static_cast<size_t>(page_size));
    if (memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(destination)),
               reinterpret_cast<const void*>(static_cast<uintptr_t>(source)), static_cast<size_t>(page_size)) == 0)
    {
        InterlockedIncrement(&sk_page_mapping_verified);
    }
    else
    {
        InterlockedIncrement(&sk_page_mapping_mismatched);
        char line[192];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CopyPageMappingsX: readback mismatch dest=0x%llx",
            (unsigned long long)destination);
        if (n > 0)
            sk_xbox_log(line);
    }
    InterlockedIncrement(&sk_page_mapping_copies);
    return S_OK;
}

static HRESULT sk_page_mapping_clear_page(uint64_t destination)
{
    sk_pfn_map_pages map = sk_page_mapping_map_fn();
    if (map && map(reinterpret_cast<void*>(static_cast<uintptr_t>(destination)), 1, nullptr))
        InterlockedIncrement(&sk_page_mapping_unmapped);
    return S_OK;
}

static void sk_page_mapping_log_counts(const char* api)
{
    char line[288];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "%s result: alias=%ld copies=%ld committed=%ld verified=%ld mismatched=%ld unmapped=%ld failed=%ld",
        api, InterlockedCompareExchange(&sk_page_mapping_alias_ok, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_copies, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_committed, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_verified, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_mismatched, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_unmapped, 0, 0),
        InterlockedCompareExchange(&sk_page_mapping_failed, 0, 0));
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_page_mapping_count_ranges(UINT range_count, const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges, LONG64* typed)
{
    if (!p_ranges)
        return;
    for (UINT i = 0; i < range_count; ++i)
    {
        const UINT type = static_cast<UINT>(p_ranges[i].RangeType);
        if (type < 4)
            typed[type] += p_ranges[i].PageCount;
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

static void sk_page_mapping_trace(const char* api, LONG call, D3D12_GPU_VIRTUAL_ADDRESS destination,
    UINT batch_count, const D3D12XBOX_PAGE_MAPPING_BATCH* p_batches, UINT range_count,
    const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges, D3D12_GPU_VIRTUAL_ADDRESS pool, UINT pool_pages,
    UINT flags, void* return_address)
{
    LONG64 typed[4] = { 0, 0, 0, 0 };
    sk_page_mapping_count_ranges(range_count, p_ranges, typed);
    if (p_batches)
    {
        for (UINT b = 0; b < batch_count; ++b)
            sk_page_mapping_count_ranges(p_batches[b].RangeCount, p_batches[b].pRanges, typed);
    }
    for (int i = 0; i < 4; ++i)
        InterlockedAdd64(&sk_page_mapping_type_pages[i], typed[i]);
    char line[512];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "%s call #%ld dest=0x%llx batches=%u pool=0x%llx pool_pages=%u pages incr=%lld const=%lld null=%lld skip=%lld flags=0x%x [caller rva 0x%llx]",
        api, call, (unsigned long long)destination, batch_count, (unsigned long long)pool, pool_pages,
        (long long)typed[0], (long long)typed[1], (long long)typed[2], (long long)typed[3], flags,
        (unsigned long long)sk_caller_rva(return_address));
    if (n > 0)
        sk_xbox_log(line);
    if (call > SK_PAGE_MAPPING_TRACE_CALLS)
        return;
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

static HRESULT sk_page_mapping_apply_ranges(D3D12_GPU_VIRTUAL_ADDRESS destination, UINT range_count,
    const D3D12XBOX_PAGE_MAPPING_RANGE* p_ranges, D3D12_GPU_VIRTUAL_ADDRESS pool, UINT pool_pages)
{
    const uint64_t page_size = sk_page_mapping_page_size();
    sk_pfn_page_of_address page_of = sk_page_mapping_page_fn();
    uint64_t cursor = destination;
    for (UINT r = 0; r < range_count; ++r)
    {
        const D3D12XBOX_PAGE_MAPPING_RANGE& range = p_ranges[r];
        const UINT type = static_cast<UINT>(range.RangeType);
        for (UINT page = 0; page < range.PageCount; ++page, cursor += page_size)
        {
            HRESULT hr = S_OK;
            if (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_NULL_PAGES)
            {
                hr = sk_page_mapping_clear_page(cursor);
            }
            else if (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_SKIP_RANGE)
            {
                continue;
            }
            else if (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES ||
                     type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_CONSTANT_PAGE_INDEX)
            {
                const uint64_t index = static_cast<uint64_t>(range.StartPageIndexInPool) +
                    (type == D3D12XBOX_PAGE_MAPPING_RANGE_TYPE_INCREMENTING_PAGE_INDICES ? page : 0);
                const uint64_t source = static_cast<uint64_t>(pool) + index * page_size;
                const ULONG_PTR pool_pfn = page_of ? page_of(reinterpret_cast<void*>(static_cast<uintptr_t>(source))) : 0;
                if (!pool || index >= pool_pages || (!pool_pfn && !sk_page_mapping_writable(source)))
                {
                    char line[288];
                    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                        "CopyPageMappingsX: pool page %llu (pfn=0x%llx) outside the %u pool pages or not committed, E_INVALIDARG",
                        (unsigned long long)index, (unsigned long long)pool_pfn, pool_pages);
                    if (n > 0)
                        sk_xbox_log(line);
                    InterlockedIncrement(&sk_page_mapping_failed);
                    return E_INVALIDARG;
                }
                static volatile LONG logged;
                if (InterlockedIncrement(&logged) == 1)
                {
                    char line[288];
                    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                        "CopyPageMappingsX: pool page %llu source=0x%llx token=0x%llx writable=%d",
                        (unsigned long long)index, (unsigned long long)source, (unsigned long long)pool_pfn,
                        sk_page_mapping_writable(source) ? 1 : 0);
                    if (n > 0)
                        sk_xbox_log(line);
                }
                hr = sk_page_mapping_place(cursor, source, pool_pfn);
            }
            else
            {
                sk_xbox_log("CopyPageMappingsX: unknown range type, E_INVALIDARG");
                InterlockedIncrement(&sk_page_mapping_failed);
                return E_INVALIDARG;
            }
            if (FAILED(hr))
            {
                char line[192];
                int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CopyPageMappingsX: page 0x%llx failed hr=0x%08lx",
                    (unsigned long long)cursor, (unsigned long)hr);
                if (n > 0)
                    sk_xbox_log(line);
                InterlockedIncrement(&sk_page_mapping_failed);
                return hr;
            }
        }
    }
    return S_OK;
}

HRESULT D3DAPI sk_queue_CopyPageMappingsX(ID3D12CommandQueue* pQueue,
    D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT RangeCount,
    const D3D12XBOX_PAGE_MAPPING_RANGE* pRanges, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress,
    UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_copy_calls);
    sk_page_mapping_trace("CopyPageMappingsX", call, DestinationAddress, 1, nullptr, RangeCount, pRanges,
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
    sk_page_mapping_log_counts("CopyPageMappingsX");
    return hr;
}

HRESULT D3DAPI sk_queue_ClearPageMappingsX(ID3D12CommandQueue* pQueue,
    D3D12_GPU_VIRTUAL_ADDRESS DestinationAddress, UINT PageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_clear_calls);
    const uint64_t page_size = sk_page_mapping_page_size();
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ClearPageMappingsX call #%ld dest=0x%llx pages=%u flags=0x%x [caller rva 0x%llx]",
        call, (unsigned long long)DestinationAddress, PageCount, static_cast<UINT>(Flags), (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    if (n > 0)
        sk_xbox_log(line);
#ifdef SK_PAGE_MAPPING_STUB
    return E_NOTIMPL;
#endif
    HRESULT result = S_OK;
    uint64_t cursor = DestinationAddress;
    for (UINT page = 0; page < PageCount; ++page, cursor += page_size)
    {
        const HRESULT hr = sk_page_mapping_clear_page(cursor);
        if (FAILED(hr) && SUCCEEDED(result))
            result = hr;
    }
    sk_page_mapping_log_counts("ClearPageMappingsX");
    return result;
}

HRESULT D3DAPI sk_queue_CopyPageMappingsBatchX(ID3D12CommandQueue* pQueue, UINT BatchCount,
    const D3D12XBOX_PAGE_MAPPING_BATCH* pBatches, D3D12_GPU_VIRTUAL_ADDRESS SourcePagePoolAddress,
    UINT SourcePagePoolPageCount, D3D12XBOX_PAGE_MAPPING_FLAGS Flags)
{
    const LONG call = InterlockedIncrement(&sk_page_mapping_batch_calls);
    UINT range_count = 0;
    if (pBatches)
    {
        for (UINT b = 0; b < BatchCount; ++b)
            range_count += pBatches[b].RangeCount;
    }
    sk_page_mapping_trace("CopyPageMappingsBatchX", call, 0, BatchCount, pBatches, range_count, nullptr,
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
    sk_page_mapping_log_counts("CopyPageMappingsBatchX");
    return result;
}

#endif
