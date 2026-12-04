static uint64_t sk_arena_base(void)
{
    typedef ULONGLONG(*sk_pfn)(void);
    static sk_pfn fn;
    if (!fn)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_arena_base"));
    }
    return fn ? fn() : 0;
}

static uint64_t sk_arena_size(void)
{
    typedef ULONGLONG(*sk_pfn)(void);
    static sk_pfn fn;
    if (!fn)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_arena_size"));
    }
    return fn ? fn() : 0;
}

static uint64_t sk_copy_bytes(void)
{
    typedef BOOL(WINAPI* sk_pfn)(uint64_t*);
    static sk_pfn fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_copy_bytes"));
        resolved = true;
    }
    uint64_t total = 0;
    return fn && fn(&total) ? total : 0;
}

static bool sk_probe_copy_stats(void)
{
    static int state = -1;
    if (state < 0)
        state = GetEnvironmentVariableA("SK_PROBE_COPY_STATS", nullptr, 0) > 0 ? 1 : 0;
    return state != 0;
}

struct sk_kit_window
{
    uint64_t base;
    uint64_t size;
    uint32_t index;
};

enum { SK_WINDOW_MAX = 64 };

struct sk_window_heap
{
    uint64_t base;
    uint64_t size;
    sk_pc_object* device;
    sk_pc_object* heap;
    bool gpu_alias;
    bool tried;
    bool probing;
    uint32_t gen;
    uint32_t unproven;
};

static sk_window_heap sk_window_heaps[SK_WINDOW_MAX];
static LONG sk_window_heaps_peak;

typedef BOOL(WINAPI* sk_pfn_window_of)(uint64_t, sk_kit_window*);
typedef uint32_t(WINAPI* sk_pfn_window_count)(void);
typedef BOOL(WINAPI* sk_pfn_window_at)(uint32_t, sk_kit_window*);
typedef BOOL(WINAPI* sk_pfn_window_adopt)(uint64_t, uint64_t);

static bool sk_window_adopt(uint64_t base, uint64_t size)
{
    static sk_pfn_window_adopt fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn_window_adopt>(GetProcAddress(xmem, "xmem_kit_window_adopt"));
        resolved = true;
    }
    return fn ? fn(base, size) != FALSE : false;
}

struct sk_kit_span
{
    uint64_t base;
    uint64_t size;
    uint32_t protection;
    uint32_t mappable;
    uint32_t in_arena;
    uint32_t placeholder;
};

static_assert(sizeof(sk_kit_span) == 32, "xmem span info layout");

typedef BOOL(WINAPI* sk_pfn_span_of)(uint64_t, sk_kit_span*);

static bool sk_span_of(uint64_t address, sk_kit_span* out)
{
    static sk_pfn_span_of fn;
    static bool resolved;
    memset(out, 0, sizeof(*out));
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn_span_of>(GetProcAddress(xmem, "xmem_kit_span_of"));
        resolved = true;
    }
    return fn ? fn(address, out) != FALSE : false;
}

static sk_pfn_window_of sk_window_of_fn(void)
{
    static sk_pfn_window_of fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn_window_of>(GetProcAddress(xmem, "xmem_kit_window_of"));
        resolved = true;
    }
    return fn;
}

static bool sk_window_of(uint64_t address, sk_kit_window* out)
{
    memset(out, 0, sizeof(*out));
    sk_pfn_window_of fn = sk_window_of_fn();
    if (fn)
        return fn(address, out) != FALSE;
    const uint64_t base = sk_arena_base();
    const uint64_t size = sk_arena_size();
    if (!base || !size || address < base || address >= base + size)
        return false;
    out->base = base;
    out->size = size;
    out->index = 0;
    return true;
}

struct sk_region_view
{
    uint64_t base;
    uint64_t size;
    uint32_t state;
    uint32_t type;
    uint32_t loc_state;
    uint32_t loc_type;
};

static bool sk_allocation_extent(uint64_t address, uint64_t* base, uint64_t* bytes)
{
    MEMORY_BASIC_INFORMATION mbi;
    memset(&mbi, 0, sizeof(mbi));
    if (!VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)) || !mbi.AllocationBase)
        return false;
    *base = reinterpret_cast<uint64_t>(mbi.AllocationBase);
    uint64_t end = *base;
    uint64_t at = *base;
    for (;;)
    {
        MEMORY_BASIC_INFORMATION part;
        memset(&part, 0, sizeof(part));
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &part, sizeof(part)))
            break;
        if (reinterpret_cast<uint64_t>(part.AllocationBase) != *base || part.State != MEM_COMMIT)
            break;
        end = at + static_cast<uint64_t>(part.RegionSize);
        at = end;
    }
    *bytes = end - *base;
    return *bytes != 0;
}

static bool sk_region_of(uint64_t address, sk_region_view* out)
{
    MEMORY_BASIC_INFORMATION mbi;
    memset(out, 0, sizeof(*out));
    memset(&mbi, 0, sizeof(mbi));
    if (!VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)))
        return false;
    out->base = reinterpret_cast<uint64_t>(mbi.AllocationBase);
    out->size = static_cast<uint64_t>(mbi.RegionSize);
    out->state = mbi.State;
    out->type = mbi.Type;
    out->loc_state = mbi.State;
    out->loc_type = mbi.Type;
    return true;
}

typedef uint32_t(WINAPI* sk_pfn_adopted_count)(void);
static uint32_t sk_window_adopted_count(void);
typedef BOOL(WINAPI* sk_pfn_adopt_stats)(uint32_t*, uint32_t*, uint32_t*, uint32_t*);
typedef BOOL(WINAPI* sk_pfn_release_watch)(void(WINAPI*)(uint64_t, uint64_t));

struct sk_adopt_stats
{
    uint32_t live;
    uint32_t regions;
    uint32_t windows;
    uint32_t released;
};

static sk_adopt_stats sk_adopt_counters(void)
{
    static sk_pfn_adopt_stats fn;
    static bool resolved;
    sk_adopt_stats out;
    memset(&out, 0, sizeof(out));
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn_adopt_stats>(GetProcAddress(xmem, "xmem_kit_window_adopt_stats"));
        resolved = true;
    }
    if (!fn || !fn(&out.live, &out.regions, &out.windows, &out.released))
        out.live = sk_window_adopted_count();
    return out;
}

static uint32_t sk_window_adopted_count(void)
{
    static sk_pfn_adopted_count fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = sk_xmem_module();
        if (xmem)
            fn = reinterpret_cast<sk_pfn_adopted_count>(GetProcAddress(xmem, "xmem_kit_window_adopted_count"));
        resolved = true;
    }
    return fn ? fn() : 0;
}

static bool sk_window_claim(uint64_t address, sk_kit_window* window, sk_region_view* region, const char** reason, bool* adopted)
{
    (*adopted) = false;
    if (sk_window_of(address, window))
        return true;
    memset(window, 0, sizeof(*window));
    memset(region, 0, sizeof(*region));
    sk_region_view at;
    if (!sk_region_of(address, &at))
    {
        (*reason) = "VirtualQuery(address) failed";
        return false;
    }
    if (!at.base || !sk_region_of(at.base, region))
    {
        (*reason) = "no readable AllocationBase for the location";
        return false;
    }
    region->loc_state = at.loc_state;
    region->loc_type = at.loc_type;
    if (region->state != MEM_COMMIT)
    {
        (*reason) = "the AllocationBase is not MEM_COMMIT";
        return false;
    }
    if (region->type != MEM_PRIVATE)
    {
        (*reason) = "the AllocationBase is not MEM_PRIVATE";
        return false;
    }
    uint64_t extent_base = 0;
    uint64_t extent_bytes = 0;
    if (!sk_allocation_extent(address, &extent_base, &extent_bytes) || extent_base != region->base)
    {
        (*reason) = "no committed allocation extent for the location";
        return false;
    }
    region->size = extent_bytes;
    if (address < region->base || address >= region->base + region->size)
    {
        (*reason) = "the location is outside the committed region of its AllocationBase";
        return false;
    }
    if (!sk_window_adopt(region->base, region->size))
    {
        (*reason) = "xmem_kit_window_adopt refused the region";
        return false;
    }
    if (!sk_window_of(address, window))
    {
        (*reason) = "xmem adopted the region but reports no window at the location";
        return false;
    }
    (*adopted) = true;
    return true;
}

static volatile LONG sk_x1_refusals;

static void sk_x1_refuse_note(const char* reason, uint64_t location, const D3D12_RESOURCE_DESC* desc, const sk_region_view* region, uint32_t window, void* caller)
{
    const LONG n = InterlockedIncrement(&sk_x1_refusals);
    if (n > 8 && (n % 64) != 0)
        return;
    const sk_adopt_stats stats = sk_adopt_counters();
    char line[640];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreatePlacedResourceX1 refused #%ld: reason=%s location=0x%llx dim=%u width=0x%llx height=%u region base=0x%llx size=0x%llx state=0x%lx type=0x%lx loc_state=0x%lx loc_type=0x%lx window=%u adopt live=%u regions=%u windows=%u released=%u [caller rva 0x%llx]",
        (long)n, reason, (unsigned long long)location, (unsigned)desc->Dimension, (unsigned long long)desc->Width, (unsigned)desc->Height,
        (unsigned long long)region->base, (unsigned long long)region->size, (unsigned long)region->state, (unsigned long)region->type,
        (unsigned long)region->loc_state, (unsigned long)region->loc_type, (unsigned)window,
        stats.live, stats.regions, stats.windows, stats.released,
        (unsigned long long)sk_caller_rva(caller));
    if (len > 0)
        sk_xbox_log(line);
}

static DWORD sk_probe_env_ms(const char* name, DWORD fallback)
{
    char text[24];
    const DWORD n = GetEnvironmentVariableA(name, text, sizeof(text));
    if (!n || n >= sizeof(text))
        return fallback;
    char* end = nullptr;
    const unsigned long value = strtoul(text, &end, 10);
    if (!end || *end != 0 || value == 0)
        return fallback;
    return (DWORD)value;
}

static DWORD sk_probe_wait_budget_ms(void)
{
    return sk_probe_env_ms("SK_ARENA_PROBE_MS", 60000);
}

static bool sk_probe_wait(HANDLE ev, DWORD budget_ms, DWORD* waited_ms)
{
    const DWORD start = GetTickCount();
    const bool done = WaitForSingleObject(ev, budget_ms) == WAIT_OBJECT_0;
    (*waited_ms) = GetTickCount() - start;
    return done;
}

static sk_hresult sk_arena_alias_probe(sk_pc_object* device, sk_pc_object* arena_heap, uint64_t base, uint64_t probe_offset, DWORD* waited_ms)
{
    (*waited_ms) = 0;
    const UINT probe_bytes = 4096;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = probe_bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    D3D12_HEAP_PROPERTIES rb_props;
    memset(&rb_props, 0, sizeof(rb_props));
    rb_props.Type = D3D12_HEAP_TYPE_READBACK;
    sk_pc_command_queue_desc qd;
    memset(&qd, 0, sizeof(qd));
    sk_pc_object* arena_res = nullptr;
    sk_pc_object* readback = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* queue = nullptr;
    sk_pc_object* fence = nullptr;
    HANDLE ev = nullptr;
    sk_hresult result = E_FAIL;
    HRESULT hr = S_OK;
    UINT saved[probe_bytes / 4];
    UINT pattern[probe_bytes / 4];
    volatile UINT* cpu = reinterpret_cast<volatile UINT*>(base + probe_offset);
    for (UINT i = 0; i < probe_bytes / 4; ++i)
    {
        saved[i] = cpu[i];
        pattern[i] = 0x3C5A0000u ^ (i * 2654435761u);
    }
    for (;;)
    {
        hr = sk_api->device_create_placed_resource(device, arena_heap, probe_offset, &desc, 0, D3D12_RESOURCE_STATE_COPY_SOURCE, 1, nullptr, &arena_res);
        if (FAILED(hr))
            break;
        if (FAILED(sk_api->device_create_committed_resource(device, &rb_props, &desc, 0, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &readback)))
            break;
        if (FAILED(sk_api->device_create_command_queue(device, &qd, &queue)))
            break;
        if (FAILED(sk_api->device_create_command_allocator(device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc)))
            break;
        if (FAILED(sk_api->device_create_command_list(device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list)))
            break;
        if (FAILED(sk_api->device_create_fence(device, 0, 0, &fence)))
            break;
        ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!ev || FAILED(sk_api->fence_set_event_on_completion(fence, 1, ev)))
            break;
        for (UINT i = 0; i < probe_bytes / 4; ++i)
            cpu[i] = pattern[i];
        sk_api->list_copy_buffer_region(list, readback, 0, arena_res, 0, probe_bytes);
        if (FAILED(sk_api->list_close(list)))
            break;
        sk_api->queue_execute_command_lists(queue, 1, &list);
        if (FAILED(sk_api->queue_signal(queue, fence, 1)))
            break;
        if (!sk_probe_wait(ev, sk_probe_wait_budget_ms(), waited_ms) && sk_api->fence_get_completed_value(fence) < 1)
        {
            const uint64_t fence_value = sk_api->fence_get_completed_value(fence);
            char line[260];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "arena readback probe: the GPU did not finish reading the arena within %lu ms; fence=%llu (0 means the queue never reached the signal, 1 means the completion event was missed); the window stays unproven, the next call re-probes it",
                (unsigned long)sk_probe_wait_budget_ms(), (unsigned long long)fence_value);
            if (n > 0)
                sk_xbox_log(line);
            for (UINT i = 0; i < probe_bytes / 4; ++i)
                if (cpu[i] == pattern[i])
                    cpu[i] = saved[i];
            return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        }
        void* out = nullptr;
        if (FAILED(sk_api->resource_map(readback, &out, nullptr)) || !out)
            break;
        result = memcmp(out, pattern, probe_bytes) == 0 ? S_OK : E_FAIL;
        if (FAILED(result))
            hr = E_FAIL;
        sk_api->resource_unmap(readback, nullptr);
        break;
    }
    for (UINT i = 0; i < probe_bytes / 4; ++i)
        if (cpu[i] == pattern[i])
            cpu[i] = saved[i];
    if (ev)
        CloseHandle(ev);
    if (fence)
        sk_api->object_release(fence);
    if (list)
        sk_api->object_release(list);
    if (alloc)
        sk_api->object_release(alloc);
    if (queue)
        sk_api->object_release(queue);
    if (readback)
        sk_api->object_release(readback);
    if (arena_res)
        sk_api->object_release(arena_res);
    if (FAILED(result))
    {
        char line[200];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena readback probe failed: last hr=0x%08lx probe_offset=0x%llx placed=%d readback=%d", (unsigned long)hr,
            (unsigned long long)probe_offset, arena_res ? 0 : 1, readback ? 0 : 1);
        if (n > 0)
            sk_xbox_log(line);
    }
    return result;
}

static SRWLOCK sk_window_table_lock = SRWLOCK_INIT;
static CONDITION_VARIABLE sk_window_probe_cv = CONDITION_VARIABLE_INIT;
static bool sk_window_table_ready;

static void sk_window_table_enter(void)
{
    AcquireSRWLockExclusive(&sk_window_table_lock);
    if (!sk_window_table_ready)
    {
        memset(sk_window_heaps, 0, sizeof(sk_window_heaps));
        sk_window_table_ready = true;
    }
}

static void sk_window_watch_arm(void);

static sk_pc_object* sk_window_heap_open(sk_pc_object* device, const sk_kit_window* window, sk_hresult* probe_result)
{
    (*probe_result) = E_FAIL;
    if (!device || !window)
        return nullptr;
    sk_radv_identity_window_setup(window->base, window->size);
    sk_window_table_enter();
    sk_window_heap* slot = nullptr;
    for (int i = 0; i < SK_WINDOW_MAX; ++i)
    {
        if (sk_window_heaps[i].tried && sk_window_heaps[i].base == window->base && sk_window_heaps[i].device == device)
        {
            slot = &sk_window_heaps[i];
            break;
        }
    }
    sk_pc_object* heap = nullptr;
    sk_hresult result = E_FAIL;
    bool start_probe = false;
    if (!slot)
    {
        for (int i = 0; i < SK_WINDOW_MAX; ++i)
        {
            if (sk_window_heaps[i].base == window->base && sk_window_heaps[i].device == device)
            {
                slot = &sk_window_heaps[i];
                break;
            }
        }
    }
    if (!slot)
    {
        for (int i = 0; i < SK_WINDOW_MAX; ++i)
        {
            if (!sk_window_heaps[i].tried && !sk_window_heaps[i].probing)
            {
                slot = &sk_window_heaps[i];
                break;
            }
        }
        if (slot)
        {
            LONG used = 0;
            for (int i = 0; i < SK_WINDOW_MAX; ++i)
                used += (sk_window_heaps[i].base || sk_window_heaps[i].tried || sk_window_heaps[i].probing) ? 1 : 0;
            ++used;
            if (used > sk_window_heaps_peak)
                sk_window_heaps_peak = used;
            if ((used & (used - 1)) == 0)
            {
                char grow[200];
                const int gn = _snprintf_s(grow, sizeof(grow), _TRUNCATE, "window heap: in use %ld peak %ld of %d", (long)used, (long)sk_window_heaps_peak, (int)SK_WINDOW_MAX);
                if (gn > 0)
                    sk_xbox_log(grow);
            }
        }
    }
    if (!slot)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        char line[240];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "window heap: the device window table is full (%d entries, peak %ld), refusing to open another", (int)SK_WINDOW_MAX, (long)sk_window_heaps_peak);
        if (n > 0)
            sk_xbox_log(line);
        return nullptr;
    }
    if (slot->tried)
    {
        result = slot->gpu_alias ? S_OK : E_FAIL;
        heap = slot->gpu_alias ? slot->heap : nullptr;
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        (*probe_result) = result;
        return heap;
    }
    uint32_t claim_gen = 0;
    if (!slot->probing)
    {
        slot->base = window->base;
        slot->size = window->size;
        slot->device = device;
        slot->heap = nullptr;
        slot->gpu_alias = false;
        slot->probing = true;
        slot->gen += 1;
        claim_gen = slot->gen;
        start_probe = true;
    }
    if (!start_probe)
    {
        const uint32_t gen = slot->gen;
        const DWORD wait_budget_ms = sk_probe_wait_budget_ms() + 5000;
        LARGE_INTEGER start;
        LARGE_INTEGER freq;
        QueryPerformanceCounter(&start);
        QueryPerformanceFrequency(&freq);
        for (;;)
        {
            if (!slot->probing || slot->gen != gen)
                break;
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            const int64_t elapsed_ms = freq.QuadPart > 0 ? (int64_t)((now.QuadPart - start.QuadPart) * 1000 / freq.QuadPart) : wait_budget_ms;
            if (elapsed_ms >= wait_budget_ms)
                break;
            const DWORD left = (DWORD)(wait_budget_ms - (DWORD)elapsed_ms);
            if (!SleepConditionVariableSRW(&sk_window_probe_cv, &sk_window_table_lock, left, 0))
                break;
        }
        const bool budget_exhausted = slot->probing && slot->gen == gen;
        if (slot->tried && slot->gen == gen && slot->base == window->base && slot->device == device)
        {
            result = slot->gpu_alias ? S_OK : E_FAIL;
            heap = slot->gpu_alias ? slot->heap : nullptr;
        }
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (budget_exhausted)
        {
            char line[220];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "window heap: the waiter spent its %lu ms budget on window base=0x%llx size=0x%llx, the arena readback probe has not published, this caller receives E_FAIL",
                (unsigned long)wait_budget_ms, (unsigned long long)window->base, (unsigned long long)window->size);
            if (n > 0)
                sk_xbox_log(line);
        }
        (*probe_result) = result;
        return heap;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    sk_window_watch_arm();
    {
        sk_pc_object* probe_heap = nullptr;
        DWORD waited_ms = 0;
        const HRESULT hr = sk_api->device_open_existing_heap_from_address(device, reinterpret_cast<const void*>(window->base), &probe_heap);
        HRESULT probe_hr = E_FAIL;
        if (SUCCEEDED(hr) && probe_heap)
            probe_hr = sk_arena_alias_probe(device, probe_heap, window->base, window->size >= 65536 ? window->size - 65536 : 0, &waited_ms);
        const bool alias = SUCCEEDED(probe_hr);
        const bool unproven = probe_hr == HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        bool published = false;
        sk_window_table_enter();
        if (slot->probing && slot->gen == claim_gen && slot->base == window->base && slot->device == device)
        {
            slot->heap = probe_heap;
            slot->gpu_alias = alias;
            slot->tried = !unproven;
            slot->probing = false;
            if (unproven)
            {
                probe_heap = nullptr;
                slot->heap = nullptr;
                slot->unproven += 1;
                if (slot->unproven >= 3)
                {
                    slot->tried = true;
                    slot->gpu_alias = false;
                }
            }
            heap = alias ? slot->heap : nullptr;
            result = alias ? S_OK : E_FAIL;
            published = true;
        }
        WakeAllConditionVariable(&sk_window_probe_cv);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (!published && probe_heap)
            sk_api->object_release(probe_heap);
        if (alias)
        {
            char line[200];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "window heap %u: base=0x%llx size=0x%llx open hr=0x%08lx gpu_alias=%d", window->index,
                (unsigned long long)window->base, (unsigned long long)window->size, (unsigned long)hr, 1);
            if (n > 0)
                sk_xbox_log(line);
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena readback probe: GPU read of the xmem arena verified once for window %u after %lu ms (CPU pattern == GPU readback, probe at the last 64 KiB-aligned offset)", window->index, (unsigned long)waited_ms);
            if (n > 0)
                sk_xbox_log(line);
        }
        else if (unproven)
        {
            char line[260];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena readback probe: window %u is still unproven after the wait budget; this call receives E_FAIL and the next call re-probes it, no negative verdict is published", window->index);
            if (n > 0)
                sk_xbox_log(line);
        }
        else
        {
            char line[260];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena readback probe: the GPU does not read xmem window %u; heap open hr=0x%08lx heap=%p alias_probe=0, CreatePlacedResourceX/X1 returns E_FAIL, no silent staging copy", window->index, (unsigned long)hr, probe_heap);
            if (n > 0)
                sk_xbox_log(line);
        }
    }
    (*probe_result) = result;
    return heap;
}

static void WINAPI sk_window_released_note(uint64_t base, uint64_t size)
{
    AcquireSRWLockExclusive(&sk_window_table_lock);
    for (int i = 0; i < SK_WINDOW_MAX; ++i)
    {
        if ((!sk_window_heaps[i].tried && !sk_window_heaps[i].probing) || sk_window_heaps[i].base != base)
            continue;
        sk_pc_object* heap = sk_window_heaps[i].heap;
        const uint32_t gen = sk_window_heaps[i].gen + 1;
        memset(&sk_window_heaps[i], 0, sizeof(sk_window_heaps[i]));
        sk_window_heaps[i].gen = gen;
        sk_va_shift_withdraw_window(base, size);
        WakeAllConditionVariable(&sk_window_probe_cv);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (heap)
            sk_api->object_release(heap);
        char line[220];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "window released: base=0x%llx size=0x%llx device heap dropped", (unsigned long long)base, (unsigned long long)size);
        if (n > 0)
            sk_xbox_log(line);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_window_watch_arm(void)
{
    static volatile LONG armed;
    if (InterlockedCompareExchange(&armed, 1, 0) != 0)
        return;
    HMODULE xmem = sk_xmem_module();
    sk_pfn_release_watch fn = xmem ? reinterpret_cast<sk_pfn_release_watch>(GetProcAddress(xmem, "xmem_kit_window_release_watch")) : nullptr;
    if (!fn || !fn(sk_window_released_note))
    {
        InterlockedExchange(&armed, 0);
        sk_xbox_log("window watch: xmem_kit_window_release_watch refused, the device keeps a heap for a released window");
        return;
    }
    sk_xbox_log("window watch: xmem_kit_window_release_watch armed, a released window drops its device heap");
}

sk_pc_object* sk_arena_open(sk_pc_object* device)
{
    sk_kit_window window;
    if (!sk_window_of(sk_arena_base(), &window))
        return nullptr;
    sk_hresult probe = E_FAIL;
    return sk_window_heap_open(device, &window, &probe);
}

static sk_pc_object* sk_arena_open_for(sk_pc_object* device, uint64_t address, uint64_t* offset)
{
    sk_kit_window window;
    if (!sk_window_of(address, &window) || address < window.base || address >= window.base + window.size)
        return nullptr;
    sk_hresult probe = E_FAIL;
    sk_pc_object* heap = sk_window_heap_open(device, &window, &probe);
    if (!heap)
        return nullptr;
    (*offset) = address - window.base;
    return heap;
}

enum { SK_DESCRIPTOR_HEAPS_MAX = 8 };

struct sk_descriptor_heap
{
    bool active;
    uint64_t arena_base;
    uint64_t arena_count;
    uint64_t pc_cpu0;
    uint64_t pc_gpu0;
};

static sk_descriptor_heap sk_descriptor_heaps[SK_DESCRIPTOR_HEAPS_MAX];

enum { SK_CBV_SRV_UAV_INCREMENT = 64, SK_DESCRIPTOR_BLOCK_ATTRIBUTES = 0x04800004 };

static void* sk_xmem_alloc(size_t bytes, uint64_t attributes)
{
    HMODULE xmem = sk_xmem_module();
    typedef void*(WINAPI* sk_pfn_alloc)(size_t, uint64_t);
    sk_pfn_alloc alloc = xmem ? reinterpret_cast<sk_pfn_alloc>(GetProcAddress(xmem, "XMemAlloc")) : nullptr;
    return alloc ? alloc(bytes, attributes) : nullptr;
}

static void sk_xmem_free(void* address, uint64_t attributes)
{
    HMODULE xmem = sk_xmem_module();
    typedef void(WINAPI* sk_pfn_free)(void*, uint64_t);
    sk_pfn_free free_fn = xmem ? reinterpret_cast<sk_pfn_free>(GetProcAddress(xmem, "XMemFree")) : nullptr;
    if (free_fn && address)
        free_fn(address, attributes);
}

static bool sk_arena_block_valid(uint64_t base, uint64_t bytes)
{
    sk_kit_window window;
    if (!base || !bytes || !sk_window_of(base, &window))
        return false;
    return base >= window.base && base + bytes <= window.base + window.size;
}

static void sk_descriptor_map_publish_locked(void);

static HRESULT sk_register_two_sided_heap(sk_wrap* w, sk_pc_object* heap, uint32_t count, void** ppv_heap)
{
    const uint64_t bytes = static_cast<uint64_t>(count) * SK_CBV_SRV_UAV_INCREMENT;
    void* block_alloc = sk_xmem_alloc(static_cast<size_t>(bytes), SK_DESCRIPTOR_BLOCK_ATTRIBUTES);
    const uint64_t block = reinterpret_cast<uint64_t>(block_alloc);
    if (block_alloc && !sk_arena_block_valid(block, bytes))
    {
        sk_xmem_free(block_alloc, SK_DESCRIPTOR_BLOCK_ATTRIBUTES);
        block_alloc = nullptr;
    }
    if (!block_alloc)
    {
        char line[260];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateDescriptorHeap: XMemAlloc(bytes=0x%llx, 0x04800004) gave no block inside an active xmem window, E_FAIL (no guessed address)",
            (unsigned long long)bytes);
        if (n > 0)
            sk_xbox_log(line);
        sk_api->object_release(heap);
        (*ppv_heap) = nullptr;
        return E_FAIL;
    }
    sk_window_table_enter();
    sk_descriptor_heap* slot = nullptr;
    for (int i = 0; i < SK_DESCRIPTOR_HEAPS_MAX; ++i)
    {
        if (!sk_descriptor_heaps[i].active)
        {
            slot = &sk_descriptor_heaps[i];
            break;
        }
    }
    if (slot)
    {
        const sk_cpu_descriptor_handle cpu0 = sk_api->heap_get_cpu_start(heap);
        const sk_gpu_descriptor_handle gpu0 = sk_api->heap_get_gpu_start(heap);
        slot->active = true;
        slot->arena_base = block;
        slot->arena_count = count;
        slot->pc_cpu0 = cpu0.ptr;
        slot->pc_gpu0 = gpu0.ptr;
        w->arena_base = block;
        w->arena_count = count;
        sk_descriptor_map_publish_locked();
        char line[300];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "descriptor heap two-sided: arena_base=0x%llx count=%u increment=%d pc_cpu0=0x%llx pc_gpu0=0x%llx (CPU handle = arena, GPU handle = pc_gpu0)",
            (unsigned long long)block, count, SK_CBV_SRV_UAV_INCREMENT, (unsigned long long)cpu0.ptr, (unsigned long long)gpu0.ptr);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    if (!slot)
    {
        sk_xbox_log("CreateDescriptorHeap: more than 8 two-sided descriptor heaps, E_FAIL");
        sk_api->object_release(heap);
        (*ppv_heap) = nullptr;
        return E_FAIL;
    }
    return S_OK;
}

static sk_descriptor_lookup sk_descriptor_map;

static void sk_descriptor_map_publish_locked(void)
{
    sk_descriptor_span spans[SK_DESCRIPTOR_HEAPS_MAX];
    uint32_t count = 0;
    for (int i = 0; i < SK_DESCRIPTOR_HEAPS_MAX; ++i)
    {
        const sk_descriptor_heap& h = sk_descriptor_heaps[i];
        if (!h.active)
            continue;
        sk_descriptor_span* s = &spans[count++];
        s->arena_base = h.arena_base;
        s->arena_end = h.arena_base + h.arena_count * SK_CBV_SRV_UAV_INCREMENT;
        s->pc_cpu0 = h.pc_cpu0;
        s->pc_gpu0 = h.pc_gpu0;
    }
    sk_descriptor_lookup_publish(&sk_descriptor_map, spans, count);
}

sk_cpu_descriptor_handle sk_translate_cpu_handle(sk_cpu_descriptor_handle handle)
{
    uint64_t perf_start = 0;
    sk_perf_thread* perf_thread = sk_perf_translate_begin(&perf_start);
    handle.ptr = sk_descriptor_lookup_translate(&sk_descriptor_map, handle.ptr);
    sk_perf_translate_end(perf_thread, perf_start);
    return handle;
}


static void sk_arena_map_register(uint64_t base, uint64_t bytes, sk_pc_object* pc, bool display_plane);

static sk_pc_object* sk_materialize_copy_pc(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* desc);

HRESULT D3DAPI sk_device_CreatePlacedResourceX(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS ResourceLocation, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_kit_window window;
    if (!sk_window_of(ResourceLocation, &window))
    {
        SK_LOG_ONCE("CreatePlacedResourceX: ResourceLocation is not inside an active xmem window, E_FAIL (no silent staging copy)");
        return E_FAIL;
    }
    uint64_t offset = 0;
    sk_pc_object* arena_heap = sk_arena_open_for(sk_pc_of(pDevice), ResourceLocation, &offset);
    if (!arena_heap)
    {
        SK_LOG_ONCE("CreatePlacedResourceX: the xmem window holding ResourceLocation is not GPU-visible, E_FAIL (no silent staging copy)");
        return E_FAIL;
    }
    sk_pc_object* resource = nullptr;
    hr = sk_api->device_create_placed_resource(sk_pc_of(pDevice), arena_heap, offset, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, 1, pOptimizedClearValue, &resource);
    if (FAILED(hr))
    {
        char line[200];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePlacedResourceX: CreatePlacedResource on the window heap failed hr=0x%08lx offset=0x%llx (64 KiB aligned: %d; the arena heap only accepts buffers)",
            (unsigned long)hr, (unsigned long long)offset, (offset % 65536) == 0 ? 1 : 0);
        if (n > 0)
            sk_xbox_log(line);
        if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pDesc->SampleDesc.Count <= 1)
        {
            D3D12_HEAP_PROPERTIES tex_props;
            memset(&tex_props, 0, sizeof(tex_props));
            tex_props.Type = D3D12_HEAP_TYPE_DEFAULT;
            sk_pc_object* tex = nullptr;
            const HRESULT tex_hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &tex_props, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &tex);
            char tex_line[288];
            const int tex_n = _snprintf_s(tex_line, sizeof(tex_line), _TRUNCATE, "CreatePlacedResourceX1: texture on a device heap instead of the window heap dim=%u fmt=%u %llux%u samples=%u create hr=0x%08lx [caller rva 0x%llx]",
                (unsigned)pDesc->Dimension, (unsigned)pDesc->Format, (unsigned long long)pDesc->Width, (unsigned)pDesc->Height, (unsigned)pDesc->SampleDesc.Count, (unsigned long)tex_hr,
                (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
            if (tex_n > 0)
                sk_xbox_log(tex_line);
            if (SUCCEEDED(tex_hr) && tex)
            {
                (*ppvResource) = reinterpret_cast<void*>(tex);
                return S_OK;
            }
            return tex_hr;
        }
        if (pDesc->SampleDesc.Count > 1)
        {
            D3D12_HEAP_PROPERTIES msaa_props;
            memset(&msaa_props, 0, sizeof(msaa_props));
            msaa_props.Type = D3D12_HEAP_TYPE_DEFAULT;
            sk_pc_object* msaa = nullptr;
            hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &msaa_props, pDesc, (UINT)pDesc->Flags, (UINT)D3D12_RESOURCE_STATE_COMMON, nullptr, &msaa);
            if (SUCCEEDED(hr) && msaa)
            {
                char msaa_line[240];
                int msaa_n = _snprintf_s(msaa_line, sizeof(msaa_line), _TRUNCATE, "MSAA placed resource: device resource without upload (samples=%u, guest bytes are a location token, contents come from GPU work)", (unsigned)pDesc->SampleDesc.Count);
                if (msaa_n > 0)
                    sk_xbox_log(msaa_line);
                sk_arena_map_register(ResourceLocation, pDesc->Width * pDesc->Height * pDesc->DepthOrArraySize * (uint64_t)pDesc->SampleDesc.Count * 16u, msaa, false);
                hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, msaa, ppvResource);
                if (SUCCEEDED(hr))
                {
                    sk_wrap* msaa_wrap = sk_wrap_of(*ppvResource);
                    msaa_wrap->xs_flags = (UINT)pDesc->Flags;
                    msaa_wrap->guest_format = (uint32_t)pDesc->Format;
                    msaa_wrap->arena_address = ResourceLocation;
                }
                return hr;
            }
        }
        if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER)
        {
            sk_pc_object* copied = sk_materialize_copy_pc(pDevice, ResourceLocation, pDesc);
            if (copied)
            {
                hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, copied, ppvResource);
                if (SUCCEEDED(hr))
                {
                    sk_wrap* w = sk_wrap_of(*ppvResource);
                    w->xs_flags = (UINT)pDesc->Flags;
                    w->guest_format = (uint32_t)pDesc->Format;
                    w->arena_address = ResourceLocation;
                }
                return hr;
            }
        }
        return hr;
    }
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvResource);
        w->xs_flags = (UINT)pDesc->Flags;
        w->guest_format = (uint32_t)pDesc->Format;
        w->arena_address = ResourceLocation;
        const uint64_t map_bytes = pDesc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER ? pDesc->Width : pDesc->Width * pDesc->Height * pDesc->DepthOrArraySize * 16u;
        sk_arena_map_register(ResourceLocation, map_bytes, sk_pc_of(static_cast<IGraphicsUnknown*>(*ppvResource)), false);
        char line[260];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "placed resource mapped: arena=0x%llx bytes=0x%llx dim=%d -> pc resource=%p", (unsigned long long)ResourceLocation, (unsigned long long)map_bytes,
            (int)pDesc->Dimension, static_cast<void*>(sk_pc_of(static_cast<IGraphicsUnknown*>(*ppvResource))));
        if (n > 0)
            sk_xbox_log(line);
    }
    return hr;
}

static_assert(D3D12_BARRIER_LAYOUT_COMMON == 0, "GDK D3D12_BARRIER_LAYOUT_COMMON");
static_assert(D3D12_BARRIER_LAYOUT_GENERIC_READ == 1, "GDK D3D12_BARRIER_LAYOUT_GENERIC_READ");
static_assert(D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS == 3, "GDK D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS");
static_assert(D3D12_BARRIER_LAYOUT_SHADER_RESOURCE == 6, "GDK D3D12_BARRIER_LAYOUT_SHADER_RESOURCE");
static_assert(D3D12_BARRIER_LAYOUT_COPY_SOURCE == 7 && D3D12_BARRIER_LAYOUT_COPY_DEST == 8, "GDK D3D12_BARRIER_LAYOUT_COPY_*");
static_assert(D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == 30, "GDK D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON");
static_assert(D3D12_BARRIER_LAYOUT_PRESENT == 31, "GDK D3D12_BARRIER_LAYOUT_PRESENT is not the PC value 0");
static_assert(D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE == 32, "GDK D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE");

enum { SK_ARENA_MAP_CEILING = 4096, SK_PLACE_GRANULE = 0x10000 };

enum { SK_WRITE_WATCH_PAGE = 0x10000, SK_WRITE_WATCH_PAGES_MAX = 512 };

enum sk_binding_producer
{
    SK_PRODUCER_UNKNOWN = 0,
    SK_PRODUCER_PLACED = 1,
    SK_PRODUCER_COMMITTED = 2,
    SK_PRODUCER_DISPLAY = 3,
    SK_PRODUCER_EXTERNAL = 4
};

enum sk_binding_path
{
    SK_PATH_UNRESOLVED = 0,
    SK_PATH_ZERO_COPY = 1,
    SK_PATH_DEVICE_COPY = 2
};

struct sk_arena_map_entry
{
    bool active;
    uint64_t base;
    uint64_t bytes;
    sk_pc_object* pc;
    bool display_plane;
    uint32_t producer;
    uint32_t path;
    uint64_t span_base;
    uint64_t span_bytes;
    uint32_t span_protection;
    bool span_mappable;
    bool span_in_arena;
    bool span_placeholder;
    uint32_t format;
    uint32_t dimension;
    uint32_t layout;
    uint32_t flags;
    uint32_t samples;
    uint64_t width;
    uint32_t height;
    uint32_t depth_or_array;
    uint32_t mip_levels;
    uint64_t copy_bytes;
    uint32_t uses;
    uint64_t unfilled_dest;
    bool unfilled_copy_reported;
    bool unfilled_bind_reported;
    bool cache_dirty;
    uint32_t page_words;
    uint32_t baseline[SK_WRITE_WATCH_PAGES_MAX];
};

static uint32_t sk_page_fold(const unsigned char* page, size_t bytes)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < bytes; i += 64)
    {
        h ^= page[i];
        h *= 16777619u;
    }
    return h;
}

static void sk_write_watch_baseline(sk_arena_map_entry* e)
{
    const uint32_t pages = static_cast<uint32_t>((e->bytes + SK_WRITE_WATCH_PAGE - 1) / SK_WRITE_WATCH_PAGE);
    const uint32_t cap = SK_WRITE_WATCH_PAGES_MAX;
    e->page_words = pages < cap ? pages : cap;
    for (uint32_t i = 0; i < e->page_words; ++i)
        e->baseline[i] = sk_page_fold(reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(i) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE);
}

static void sk_write_watch_report(const sk_arena_map_entry* e, const char* when)
{
    uint32_t changed = 0;
    uint32_t first = 0xffffffffu;
    for (uint32_t i = 0; i < e->page_words; ++i)
    {
        if (sk_page_fold(reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(i) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE) != e->baseline[i])
        {
            if (first == 0xffffffffu)
                first = i;
            ++changed;
        }
    }
    char line[260];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "write-watch (fold) %s: arena=0x%llx cpu_written_pages=%u/%u first_page_index=%u (page=64 KiB; GPU cannot write this block, so any change is a CPU write)",
        when, (unsigned long long)e->base, changed, e->page_words, first == 0xffffffffu ? 0u : first);
    if (n > 0)
        sk_xbox_log(line);
}

static volatile LONG sk_mat_buffer_ok;
static volatile LONG sk_mat_texture_ok;
static volatile LONG sk_mat_texture_fail;

#include "arena_map_store.h"

static sk_arena_map_entry* sk_arena_map;
static sk_arena_store sk_arena_map_store;
static unsigned sk_arena_map_cap;
static LONG sk_arena_map_used;
static LONG sk_arena_map_peak;
static unsigned sk_arena_map_high;
static volatile LONG sk_arena_map_logged_miss;
static volatile LONG sk_page_cover_count;
