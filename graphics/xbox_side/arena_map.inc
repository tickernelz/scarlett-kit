struct sk_cover
{
    uint64_t base;
    uint64_t end;
    uint64_t pc_va;
    uint64_t covered_to;
    sk_pc_object* pc;
    uint32_t users;
};

enum { SK_COVER_MAX = 4096, SK_COVER_HINTS = 512, SK_COVER_HINT_PROBES = 16 };

enum sk_cover_result
{
    SK_COVER_TAKEN = 0,
    SK_COVER_REFUSED_MISMATCH,
    SK_COVER_REFUSED_FULL,
    SK_COVER_REFUSED_COVERED
};

static sk_cover sk_covers[SK_COVER_MAX];
static uint32_t sk_cover_count;
static volatile LONG sk_cover_epoch;

struct sk_cover_hint
{
    uint64_t base;
    uint64_t end;
    uint64_t pc_va;
};

static sk_cover_hint sk_cover_hints[SK_COVER_HINTS];
static volatile uint64_t sk_cover_low;
static volatile uint64_t sk_cover_high;

static void sk_cover_bounds_locked(void)
{
    sk_cover_low = sk_cover_count ? sk_covers[0].base : 0;
    uint64_t high = 0;
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].end > high)
            high = sk_covers[i].end;
        sk_covers[i].covered_to = high;
    }
    sk_cover_high = high;
}

static void sk_cover_hint_put_locked(const sk_cover* cover)
{
    uint64_t pages = (cover->end - cover->base) >> 16;
    if (pages > 16)
        pages = 1;
    for (uint64_t page = 0; page < pages; ++page)
    {
        const uint64_t base = cover->base + (page << 16);
        const uint64_t end = (cover->end - base) > (1ULL << 16) ? base + (1ULL << 16) : cover->end;
        uint32_t slot = static_cast<uint32_t>((base >> 16) & (SK_COVER_HINTS - 1));
        for (uint32_t probe = 0; probe < SK_COVER_HINT_PROBES; ++probe)
        {
            sk_cover_hint* hint = &sk_cover_hints[slot];
            if (!hint->end || hint->base == base)
            {
                hint->base = base;
                hint->end = end;
                hint->pc_va = cover->pc_va + (page << 16);
                break;
            }
            slot = (slot + 1) & (SK_COVER_HINTS - 1);
        }
    }
}

static void sk_cover_hints_rebuild_locked(void)
{
    memset(sk_cover_hints, 0, sizeof(sk_cover_hints));
    for (uint32_t i = 0; i < sk_cover_count; ++i)
        sk_cover_hint_put_locked(&sk_covers[i]);
    sk_cover_bounds_locked();
}

static void sk_cover_write_begin(void)
{
    InterlockedIncrement(&sk_cover_epoch);
}

static void sk_cover_write_end(void)
{
    InterlockedIncrement(&sk_cover_epoch);
}

static int sk_cover_index_locked(uint64_t base)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base == base)
            return static_cast<int>(i);
        if (sk_covers[i].base > base)
            break;
    }
    return -1;
}

static int sk_cover_containing_locked(uint64_t base, uint64_t bytes)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base > base)
            break;
        if (base >= sk_covers[i].base && base + bytes <= sk_covers[i].end)
            return static_cast<int>(i);
    }
    return -1;
}

static int sk_cover_overlapping_locked(uint64_t base, uint64_t bytes)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base >= base + bytes)
            break;
        if (sk_covers[i].end > base)
            return static_cast<int>(i);
    }
    return -1;
}

static bool sk_cover_mapping_mismatch_locked(uint64_t base, uint64_t bytes, uint64_t pc_va)
{
    const uint64_t delta = pc_va - base;
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base >= base + bytes)
            break;
        if (sk_covers[i].end <= base)
            continue;
        if (sk_covers[i].pc_va - sk_covers[i].base != delta)
            return true;
    }
    return false;
}

static sk_cover* sk_cover_add_locked(uint64_t base, uint64_t bytes, sk_pc_object* pc, uint64_t pc_va)
{
    if (sk_cover_count >= SK_COVER_MAX)
        return nullptr;
    uint32_t at = 0;
    while (at < sk_cover_count && sk_covers[at].base < base)
        ++at;
    memmove(&sk_covers[at + 1], &sk_covers[at], (sk_cover_count - at) * sizeof(sk_cover));
    sk_cover* cover = &sk_covers[at];
    memset(cover, 0, sizeof(*cover));
    cover->base = base;
    cover->end = base + bytes;
    cover->pc_va = pc_va;
    cover->pc = pc;
    cover->users = 1;
    ++sk_cover_count;
    return cover;
}

static void sk_cover_remove_locked(uint32_t at)
{
    memmove(&sk_covers[at], &sk_covers[at + 1], (sk_cover_count - at - 1) * sizeof(sk_cover));
    --sk_cover_count;
    memset(&sk_covers[sk_cover_count], 0, sizeof(sk_cover));
}

enum sk_cover_lookup
{
    SK_COVER_LOOKUP_FOUND,
    SK_COVER_LOOKUP_ABSENT,
    SK_COVER_LOOKUP_RETRY
};

static sk_cover_lookup sk_cover_find_read(uint64_t address, uint64_t* pc, uint64_t* base)
{
    const LONG epoch = sk_cover_epoch;
    if (epoch & 1)
        return SK_COVER_LOOKUP_RETRY;
    const uint64_t low = sk_cover_low;
    const uint64_t high = sk_cover_high;
    if (address < low || address >= high)
        return epoch == sk_cover_epoch ? SK_COVER_LOOKUP_ABSENT : SK_COVER_LOOKUP_RETRY;
    uint64_t hint_pc = 0;
    uint64_t hint_base = 0;
    uint32_t hint = static_cast<uint32_t>((address >> 16) & (SK_COVER_HINTS - 1));
    for (uint32_t probe = 0; probe < SK_COVER_HINT_PROBES; ++probe)
    {
        const sk_cover_hint* h = &sk_cover_hints[hint];
        if (!h->end)
            break;
        if (address >= h->base && address < h->end)
        {
            hint_pc = h->pc_va + (address - h->base);
            hint_base = h->base;
            break;
        }
        hint = (hint + 1) & (SK_COVER_HINTS - 1);
    }
    if (hint_pc)
    {
        if (epoch != sk_cover_epoch)
            return SK_COVER_LOOKUP_RETRY;
        *pc = hint_pc;
        *base = hint_base;
        return SK_COVER_LOOKUP_FOUND;
    }
    uint32_t lo = 0;
    uint32_t hi = sk_cover_count;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2;
        if (sk_covers[mid].base <= address)
            lo = mid + 1;
        else
            hi = mid;
    }
    uint64_t found = 0;
    uint64_t found_base = 0;
    for (uint32_t i = lo; i-- > 0;)
    {
        if (sk_covers[i].covered_to <= address)
            break;
        if (address >= sk_covers[i].base && address < sk_covers[i].end)
        {
            found = sk_covers[i].pc_va + (address - sk_covers[i].base);
            found_base = sk_covers[i].base;
            break;
        }
    }
    if (epoch != sk_cover_epoch)
        return SK_COVER_LOOKUP_RETRY;
    if (!found)
        return SK_COVER_LOOKUP_ABSENT;
    *pc = found;
    *base = found_base;
    return SK_COVER_LOOKUP_FOUND;
}

static sk_arena_map_entry* sk_arena_map_find_exact_locked(uint64_t base)
{
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        if (sk_arena_map[i].active && sk_arena_map[i].base == base)
            return &sk_arena_map[i];
    }
    return nullptr;
}

static void sk_arena_map_apply_span_locked(sk_arena_map_entry* entry, const sk_kit_span* span)
{
    entry->span_base = span->base;
    entry->span_bytes = span->size;
    entry->span_protection = span->protection;
    entry->span_mappable = span->mappable != 0;
    entry->span_in_arena = span->in_arena != 0;
    entry->span_placeholder = span->placeholder != 0;
}

static void sk_arena_map_fill_desc(sk_arena_map_entry* entry, const D3D12_RESOURCE_DESC& desc)
{
    entry->format = (uint32_t)desc.Format;
    entry->dimension = (uint32_t)desc.Dimension;
    entry->layout = (uint32_t)desc.Layout;
    entry->flags = (uint32_t)desc.Flags;
    entry->samples = desc.SampleDesc.Count;
    entry->width = desc.Width;
    entry->height = desc.Height;
    entry->depth_or_array = desc.DepthOrArraySize;
    entry->mip_levels = desc.MipLevels;
}

static void sk_arena_map_describe(uint64_t base, const D3D12_RESOURCE_DESC* desc, uint32_t producer, uint32_t path)
{
    if (!desc)
        return;
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(base))
    {
        sk_arena_map_fill_desc(entry, *desc);
        entry->producer = producer;
        entry->path = path;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static bool sk_arena_map_grow_locked(void)
{
    if (sk_arena_map_used < (LONG)sk_arena_map_cap)
        return true;
    unsigned next = sk_arena_map_cap ? sk_arena_map_cap * 2 : (unsigned)SK_ARENA_MAP_INITIAL;
    if (next > SK_ARENA_MAP_CEILING)
        next = SK_ARENA_MAP_CEILING;
    if (next <= sk_arena_map_cap)
        return false;
    sk_arena_map_entry* fresh = static_cast<sk_arena_map_entry*>(VirtualAlloc(nullptr, next * sizeof(sk_arena_map_entry), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!fresh)
        return false;
    if (sk_arena_map && sk_arena_map_cap)
        memcpy(fresh, sk_arena_map, sk_arena_map_cap * sizeof(sk_arena_map_entry));
    if (sk_arena_map)
        VirtualFree(sk_arena_map, 0, MEM_RELEASE);
    sk_arena_map = fresh;
    sk_arena_map_cap = next;
    char line[200];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena map: capacity %u entries, in use %ld", sk_arena_map_cap, (long)sk_arena_map_used);
    if (n > 0)
        sk_xbox_log(line);
    return true;
}

static void sk_arena_map_note_used_locked(void)
{
    ++sk_arena_map_used;
    if (sk_arena_map_used <= sk_arena_map_peak)
        return;
    sk_arena_map_peak = sk_arena_map_used;
    if ((sk_arena_map_used & (sk_arena_map_used - 1)) != 0)
        return;
    char line[200];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "arena map: in use %ld peak %ld of %u", (long)sk_arena_map_used, (long)sk_arena_map_peak, sk_arena_map_cap);
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_arena_map_register(uint64_t base, uint64_t bytes, sk_pc_object* pc, bool display_plane)
{
    sk_kit_span span;
    const bool has_span = sk_span_of(base, &span);
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(base))
    {
        entry->bytes = bytes;
        entry->pc = pc;
        entry->display_plane = display_plane;
        if (entry->producer == SK_PRODUCER_UNKNOWN)
            entry->producer = display_plane ? SK_PRODUCER_DISPLAY : SK_PRODUCER_PLACED;
        if (entry->path == SK_PATH_UNRESOLVED)
            entry->path = display_plane ? SK_PATH_DEVICE_COPY : SK_PATH_ZERO_COPY;
        if (has_span)
            sk_arena_map_apply_span_locked(entry, &span);
        entry->cache_dirty = true;
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    sk_arena_map_grow_locked();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        if (sk_arena_map[i].active)
            continue;
        sk_arena_map_entry* entry = &sk_arena_map[i];
        memset(entry, 0, sizeof(*entry));
        entry->active = true;
        entry->base = base;
        entry->bytes = bytes;
        entry->pc = pc;
        entry->display_plane = display_plane;
        entry->producer = display_plane ? SK_PRODUCER_DISPLAY : SK_PRODUCER_PLACED;
        entry->path = display_plane ? SK_PATH_DEVICE_COPY : SK_PATH_ZERO_COPY;
        entry->cache_dirty = true;
        if (has_span)
            sk_arena_map_apply_span_locked(entry, &span);
        sk_arena_map_note_used_locked();
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    char full_line[220];
    const int full_n = _snprintf_s(full_line, sizeof(full_line), _TRUNCATE, "arena map: full, an arena block could not be mapped to its PC resource (in use %ld peak %ld of %d)",
        (long)sk_arena_map_used, (long)sk_arena_map_peak, sk_arena_map_cap);
    if (full_n > 0)
        sk_xbox_log(full_line);
}

static void* sk_va_shift_alloc_table(size_t bytes)
{
    return VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

static void sk_va_shift_configure(void)
{
    static bool done;
    if (done)
        return;
    done = true;
    sk_va_shift_set_log(sk_xbox_log);
    sk_va_shift_set_alloc(sk_va_shift_alloc_table);
}

static int sk_va_shift_window_of(uint64_t base, uint64_t* window_base, uint64_t* window_size)
{
    sk_kit_window window;
    if (!sk_window_of(base, &window) || !window.size || base < window.base || base >= window.base + window.size)
        return 0;
    (*window_base) = window.base;
    (*window_size) = window.size;
    return 1;
}

static uint64_t sk_cover_place(uint64_t base, uint64_t bytes, sk_pc_object* pc, uint32_t* aliases, int* refusal)
{
    sk_va_shift_configure();
    uint64_t shift_base = 0;
    uint64_t shift_size = 0;
    const bool shiftable = sk_va_shift_window_of(base, &shift_base, &shift_size) != 0;
    sk_window_table_enter();
    const uint64_t pc_va = sk_api->resource_get_gpu_virtual_address(pc);
    if (sk_cover_mapping_mismatch_locked(base, bytes, pc_va))
    {
        if (refusal)
            (*refusal) = SK_COVER_REFUSED_MISMATCH;
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return 0;
    }
    sk_radv_identity_note_cover(base, pc_va);
    const int at = sk_cover_index_locked(base);
    uint32_t overlapped = 0;
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base >= base + bytes)
            break;
        if (sk_covers[i].base != base && sk_covers[i].end > base)
            ++overlapped;
    }
    if (aliases)
        (*aliases) = overlapped;
    uint64_t placed = 0;
    if (at < 0)
    {
        sk_api->object_add_ref(pc);
        sk_cover_write_begin();
        const sk_cover* cover = sk_cover_add_locked(base, bytes, pc, pc_va);
        if (cover)
            sk_cover_hint_put_locked(cover);
        else if (refusal)
            (*refusal) = SK_COVER_REFUSED_FULL;
        sk_cover_bounds_locked();
        sk_cover_write_end();
        if (cover)
            placed = cover->base;
    }
    else if (sk_covers[at].end - sk_covers[at].base < bytes)
    {
        sk_cover* live = &sk_covers[at];
        sk_pc_object* old = live->pc;
        sk_api->object_add_ref(pc);
        sk_cover_write_begin();
        live->end = base + bytes;
        live->pc_va = pc_va;
        live->pc = pc;
        ++live->users;
        sk_cover_hint_put_locked(live);
        sk_cover_bounds_locked();
        sk_cover_write_end();
        placed = live->base;
        if (shiftable)
            sk_va_shift_publish(live->base, live->end - live->base, live->pc_va, shift_base, shift_size);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (old)
            sk_api->object_release(old);
        return placed;
    }
    if (placed)
    {
        InterlockedIncrement(&sk_page_cover_count);
        if (shiftable)
        {
            const int published = sk_va_shift_publish(base, bytes, pc_va, shift_base, shift_size);
            if (published == 2)
            {
                char line[200];
                const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                    "va shift: window 0x%llx+0x%llx now indexed at granule 0x%x, first cover page 0x%llx pc=0x%llx",
                    (unsigned long long)shift_base, (unsigned long long)shift_size, (unsigned)SK_VA_SHIFT_GRANULE,
                    (unsigned long long)base, (unsigned long long)pc_va);
                if (n > 0)
                    sk_xbox_log(line);
            }
        }
    }
    if (!placed && at >= 0 && refusal)
        (*refusal) = SK_COVER_REFUSED_COVERED;
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return placed;
}

static uint64_t sk_cover_reuse(uint64_t base, uint64_t bytes, sk_pc_object** pc, uint64_t* cover_bytes)
{
    sk_window_table_enter();
    const int at = sk_cover_containing_locked(base, bytes);
    uint64_t reused = 0;
    if (at >= 0)
    {
        sk_api->object_add_ref(sk_covers[at].pc);
        ++sk_covers[at].users;
        reused = sk_covers[at].base;
        *pc = sk_covers[at].pc;
        if (cover_bytes)
            *cover_bytes = sk_covers[at].end - sk_covers[at].base;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return reused;
}

static sk_pc_object* sk_cover_pc_for(uint64_t address, uint64_t* base)
{
    sk_pc_object* pc = nullptr;
    uint64_t cover_base = 0;
    sk_window_table_enter();
    const int at = sk_cover_containing_locked(address, 1);
    if (at >= 0)
    {
        pc = sk_covers[at].pc;
        cover_base = sk_covers[at].base;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    *base = cover_base;
    return pc;
}

struct sk_cover_live_cursor
{
    uint32_t at;
};

static int sk_cover_granule_shared(uint64_t base, uint64_t end, void* context)
{
    sk_cover_live_cursor* cursor = static_cast<sk_cover_live_cursor*>(context);
    while (cursor->at < sk_cover_count && sk_covers[cursor->at].end <= base)
        ++cursor->at;
    return cursor->at < sk_cover_count && sk_covers[cursor->at].base < end;
}

static void sk_cover_drop_released(uint64_t base, uint64_t bytes, void* context)
{
    (void)context;
    sk_va_shift_withdraw(base, bytes);
}

static void sk_arena_map_drop_range(uint64_t base, uint64_t end)
{
    sk_pc_object* dropped[32];
    uint32_t n = 0;
    sk_window_table_enter();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        sk_arena_map_entry* e = &sk_arena_map[i];
        if (!e->active || e->base < base || e->base >= end)
            continue;
        if (e->pc && n < 32)
            dropped[n++] = e->pc;
        e->active = false;
        if (sk_arena_map_used)
            --sk_arena_map_used;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    for (uint32_t i = 0; i < n; ++i)
        sk_api->object_release(dropped[i]);
}

static void sk_arena_page_release_entry(void* target)
{
    const uint64_t base = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(target));
    sk_window_table_enter();
    const int at = sk_cover_index_locked(base);
    if (at < 0)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    sk_cover* cover = &sk_covers[at];
    if (cover->users)
        --cover->users;
    if (!cover->users && cover->pc)
    {
        sk_pc_object* pc = cover->pc;
        const uint64_t cover_base = cover->base;
        const uint64_t cover_bytes = cover->end - cover->base;
        sk_cover_write_begin();
        sk_cover_remove_locked(static_cast<uint32_t>(at));
        sk_cover_hints_rebuild_locked();
        sk_cover_write_end();
        sk_cover_live_cursor cursor = { 0 };
        sk_va_shift_withdraw_unshared(cover_base, cover_bytes, sk_cover_granule_shared, sk_cover_drop_released, &cursor);
        InterlockedDecrement(&sk_page_cover_count);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        sk_arena_map_drop_range(cover_base, cover_base + cover_bytes);
        if (pc)
            sk_api->object_release(pc);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_observe_external(uint64_t location, uint64_t extent, const D3D12_RESOURCE_DESC* desc)
{
    sk_kit_span span;
    const bool has_span = sk_span_of(location, &span);
    bool created = false;
    sk_window_table_enter();
    sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location);
    if (!entry)
    {
        sk_arena_map_grow_locked();
        for (unsigned i = 0; i < sk_arena_map_cap; ++i)
        {
            if (!sk_arena_map[i].active)
            {
                entry = &sk_arena_map[i];
                memset(entry, 0, sizeof(*entry));
                entry->active = true;
                entry->base = location;
                created = true;
                sk_arena_map_note_used_locked();
                break;
            }
        }
    }
    if (!entry)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        char ext_line[240];
        const int ext_n = _snprintf_s(ext_line, sizeof(ext_line), _TRUNCATE, "external binding registry: full, an out-of-arena location could not be classified (in use %ld peak %ld of %u)",
            (long)sk_arena_map_used, (long)sk_arena_map_peak, sk_arena_map_cap);
        if (ext_n > 0)
            sk_xbox_log(ext_line);
        return;
    }
    if (extent > entry->bytes)
        entry->bytes = extent;
    if (has_span)
        sk_arena_map_apply_span_locked(entry, &span);
    if (desc)
        sk_arena_map_fill_desc(entry, *desc);
    if (entry->producer == SK_PRODUCER_UNKNOWN)
        entry->producer = SK_PRODUCER_EXTERNAL;
    if (!entry->pc)
        entry->path = SK_PATH_UNRESOLVED;
    entry->cache_dirty = true;
    ++entry->uses;
    const uint64_t span_base = entry->span_base;
    const uint64_t span_bytes = entry->span_bytes;
    const uint32_t format = entry->format;
    const uint32_t dimension = entry->dimension;
    const uint32_t layout = entry->layout;
    const uint64_t bytes = entry->bytes;
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    if (created)
    {
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "external binding: location=0x%llx extent=0x%llx span=0x%llx+0x%llx in_arena=%d mappable=%d fmt=%u dim=%u layout=%u path=unresolved",
            (unsigned long long)location, (unsigned long long)bytes, (unsigned long long)span_base, (unsigned long long)span_bytes,
            has_span && span.in_arena ? 1 : 0, has_span && span.mappable ? 1 : 0, format, dimension, layout);
        if (n > 0)
            sk_xbox_log(line);
    }
}

static void sk_arena_map_note_desc(uint64_t location, const D3D12_RESOURCE_DESC* desc)
{
    if (!desc)
        return;
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        sk_arena_map_fill_desc(entry, *desc);
        ++entry->uses;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_mark_unfilled(uint64_t location, uint64_t dest)
{
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        if (entry->unfilled_dest != dest)
        {
            entry->unfilled_dest = dest;
            entry->unfilled_copy_reported = false;
            entry->unfilled_bind_reported = false;
        }
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_report_unfilled_copy(uint64_t dest, uint32_t count, uint32_t increment, const char* when)
{
    if (!dest || !count || !increment)
        return;
    const uint64_t bytes = static_cast<uint64_t>(count) * increment;
    const uint64_t end = bytes > UINT64_MAX - dest ? UINT64_MAX : dest + bytes;
    sk_window_table_enter();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        sk_arena_map_entry* entry = &sk_arena_map[i];
        if (!entry->active || entry->pc || !entry->unfilled_dest || entry->unfilled_copy_reported)
            continue;
        if (entry->unfilled_dest < dest || entry->unfilled_dest >= end)
            continue;
        entry->unfilled_copy_reported = true;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "unfilled descriptor used: %s copies dest=0x%llx from an unresolved external binding location=0x%llx extent=0x%llx; the descriptor was not written",
            when, (unsigned long long)entry->unfilled_dest, (unsigned long long)entry->base, (unsigned long long)entry->bytes);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_report_unfilled_bind(const char* when)
{
    sk_window_table_enter();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        sk_arena_map_entry* entry = &sk_arena_map[i];
        if (!entry->active || entry->pc || !entry->unfilled_dest || entry->unfilled_bind_reported)
            continue;
        entry->unfilled_bind_reported = true;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "unfilled descriptor used: %s reached draw/dispatch/present with dest=0x%llx from an unresolved external binding location=0x%llx extent=0x%llx; the descriptor was not written",
            when, (unsigned long long)entry->unfilled_dest, (unsigned long long)entry->base, (unsigned long long)entry->bytes);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_write_watch_report_all(const char* when)
{
    sk_window_table_enter();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        sk_arena_map_entry* e = &sk_arena_map[i];
        if (e->pc && e->display_plane && e->page_words)
            sk_write_watch_report(e, when);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static sk_arena_map_entry* sk_arena_map_lookup(uint64_t address)
{
    sk_window_table_enter();
    for (unsigned i = 0; i < sk_arena_map_cap; ++i)
    {
        sk_arena_map_entry* e = &sk_arena_map[i];
        if (e->active && e->pc && address >= e->base && address < e->base + e->bytes)
        {
            ReleaseSRWLockExclusive(&sk_window_table_lock);
            return e;
        }
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return nullptr;
}

static void sk_arena_map_note_copy(uint64_t location, uint64_t bytes)
{
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        entry->copy_bytes += bytes;
        entry->cache_dirty = false;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static bool sk_range_committed(uint64_t base, uint64_t bytes)
{
    if (!base || !bytes || bytes > UINT64_MAX - base)
        return false;
    uint64_t at = base;
    const uint64_t end = base + bytes;
    while (at < end)
    {
        MEMORY_BASIC_INFORMATION mbi;
        memset(&mbi, 0, sizeof(mbi));
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT || !mbi.RegionSize)
            return false;
        const uint64_t next = reinterpret_cast<uint64_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= at)
            return false;
        at = next;
    }
    return true;
}

struct sk_xg_computer;

struct sk_xg_computer_vtable
{
    ULONG (__cdecl *add_ref)(sk_xg_computer*);
    ULONG (__cdecl *release)(sk_xg_computer*);
    void* get_layout;
    UINT64 (__cdecl *bytes)(sk_xg_computer*);
    UINT64 (__cdecl *alignment)(sk_xg_computer*);
    void* mip_offset;
    void* offset;
    void* coordinate;
    void* copy_into;
    HRESULT (__cdecl *copy_from)(sk_xg_computer*, void*, UINT32, UINT32, UINT32, const void*, UINT32, UINT32);
};

struct sk_xg_computer
{
    const sk_xg_computer_vtable* vtable;
};

typedef HRESULT (__cdecl *sk_pfn_xg_create_texture_computer)(const void*, sk_xg_computer**);

static sk_pfn_xg_create_texture_computer sk_xg_create_texture_computer_fn(void)
{
    static sk_pfn_xg_create_texture_computer fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xg = GetModuleHandleA("xg_xs.dll");
        if (xg)
            fn = reinterpret_cast<sk_pfn_xg_create_texture_computer>(GetProcAddress(xg, "XGCreateTextureComputer"));
        resolved = true;
    }
    return fn;
}

static bool sk_xg_guest_allocation(const D3D12_RESOURCE_DESC* desc, uint64_t* size, uint64_t* alignment)
{
    if (!sk_xg_guest_desc(desc))
        return false;
    sk_pfn_xg_create_texture_computer create_xg = sk_xg_create_texture_computer_fn();
    if (!create_xg)
        return false;
    sk_xg_computer* computer = nullptr;
    if (FAILED(create_xg(desc, &computer)) || !computer || !computer->vtable)
        return false;
    *size = computer->vtable->bytes(computer);
    *alignment = computer->vtable->alignment(computer);
    computer->vtable->release(computer);
    return *size != 0;
}

static bool sk_copy_external_to_dest(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* src_desc, sk_pc_object* dest, bool dest_in_copy_dest, uint64_t* copied_out, uint64_t* guest_bytes_out)
{
    (*copied_out) = 0;
    (*guest_bytes_out) = 0;
    const bool is_buffer = src_desc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER;
    if (!is_buffer && sk_xg_guest_desc(src_desc))
    {
        sk_xbox_log("external copy: GDKX depth/stencil planes differ from the PC depth image, the guest bytes are not copied");
        return false;
    }
    if (src_desc->SampleDesc.Count > 1)
    {
        sk_xbox_log("external copy: MSAA source cannot be materialised into a single-sample copy yet");
        return false;
    }
    sk_xg_computer* computer = nullptr;
    uint64_t guest_bytes = src_desc->Width;
    if (!is_buffer)
    {
        sk_pfn_xg_create_texture_computer create_xg = sk_xg_create_texture_computer_fn();
        if (!create_xg)
        {
            sk_xbox_log("external copy: XGCreateTextureComputer is not available, no copy");
            return false;
        }
        if (FAILED(create_xg(src_desc, &computer)) || !computer)
        {
            sk_xbox_log("external copy: XGCreateTextureComputer failed for this desc, no copy");
            return false;
        }
        guest_bytes = computer->vtable->bytes(computer);
    }
    (*guest_bytes_out) = guest_bytes;
    const bool range_ok = guest_bytes && sk_range_committed(location, guest_bytes);
    if (!range_ok)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: the guest range is not fully committed, no copy");
        return false;
    }
    const UINT mips = src_desc->MipLevels ? src_desc->MipLevels : 1;
    const UINT64 slice_count = src_desc->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1 : (src_desc->DepthOrArraySize ? src_desc->DepthOrArraySize : 1);
    const UINT64 subresource_count64 = is_buffer ? 1 : slice_count * mips;
    if (subresource_count64 > 512)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: too many subresources for the stack footprint table, no copy");
        return false;
    }
    const UINT num_subresources = static_cast<UINT>(subresource_count64);
    D3D12_RESOURCE_DESC pc_desc = *src_desc;
    pc_desc.Alignment = 0;
    pc_desc.SampleDesc.Count = 1;
    pc_desc.Layout = is_buffer ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layouts[512];
    UINT rows[512] = {};
    UINT64 row_sizes[512] = {};
    UINT64 total_upload_bytes = guest_bytes;
    if (!is_buffer)
        sk_api->device_get_copyable_footprints(sk_pc_of(pDevice), &pc_desc, 0, num_subresources, 0, layouts, rows, row_sizes, &total_upload_bytes);
    if (!total_upload_bytes || total_upload_bytes == UINT64_MAX)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: the PC device gives no upload footprint for this desc, no copy");
        return false;
    }
    D3D12_HEAP_PROPERTIES upload_props;
    memset(&upload_props, 0, sizeof(upload_props));
    upload_props.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC upload_desc;
    memset(&upload_desc, 0, sizeof(upload_desc));
    upload_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    upload_desc.Width = total_upload_bytes;
    upload_desc.Height = 1;
    upload_desc.DepthOrArraySize = 1;
    upload_desc.MipLevels = 1;
    upload_desc.SampleDesc.Count = 1;
    upload_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    sk_pc_object* upload = nullptr;
    sk_pc_object* queue = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* fence = nullptr;
    HANDLE event = nullptr;
    bool ok = false;
    bool leak_gpu_objects = false;
    uint64_t copied = 0;
    for (;;)
    {
        if (FAILED(sk_api->device_create_committed_resource(sk_pc_of(pDevice), &upload_props, &upload_desc, 0, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, &upload)))
            break;
        void* mapped = nullptr;
        if (FAILED(sk_api->resource_map(upload, &mapped, nullptr)) || !mapped)
            break;
        bool copy_ok = true;
        if (is_buffer)
        {
            memcpy(mapped, reinterpret_cast<const void*>(location), static_cast<size_t>(guest_bytes));
            copied = guest_bytes;
        }
        else
        {
            for (UINT i = 0; i < num_subresources; ++i)
            {
                const UINT mip = mips ? i % mips : 0;
                const UINT mip_height = src_desc->Height >> mip ? src_desc->Height >> mip : 1;
                const UINT32 slice_pitch = static_cast<UINT32>(static_cast<uint64_t>(layouts[i].Footprint.RowPitch) * mip_height);
                void* linear = static_cast<unsigned char*>(mapped) + layouts[i].Offset;
                if (FAILED(computer->vtable->copy_from(computer, linear, 0, i, 0, reinterpret_cast<const void*>(location), layouts[i].Footprint.RowPitch, slice_pitch)))
                {
                    copy_ok = false;
                    break;
                }
                copied += row_sizes[i] * rows[i];
            }
        }
        sk_api->resource_unmap(upload, nullptr);
        if (!copy_ok)
            break;
        sk_pc_command_queue_desc queue_desc;
        memset(&queue_desc, 0, sizeof(queue_desc));
        if (FAILED(sk_api->device_create_command_queue(sk_pc_of(pDevice), &queue_desc, &queue)))
            break;
        if (FAILED(sk_api->device_create_command_allocator(sk_pc_of(pDevice), SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc)))
            break;
        if (FAILED(sk_api->device_create_command_list(sk_pc_of(pDevice), 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list)))
            break;
        if (FAILED(sk_api->device_create_fence(sk_pc_of(pDevice), 0, 0, &fence)))
            break;
        if (!is_buffer && !dest_in_copy_dest)
        {
            D3D12_RESOURCE_BARRIER barrier;
            memset(&barrier, 0, sizeof(barrier));
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(dest);
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_GENERIC_READ;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
            sk_api->list_resource_barrier(list, 1, &barrier);
        }
        if (is_buffer)
        {
            sk_api->list_copy_buffer_region(list, dest, 0, upload, 0, guest_bytes);
        }
        else
        {
            for (UINT i = 0; i < num_subresources; ++i)
            {
                D3D12_TEXTURE_COPY_LOCATION dst;
                D3D12_TEXTURE_COPY_LOCATION src;
                memset(&dst, 0, sizeof(dst));
                memset(&src, 0, sizeof(src));
                dst.pResource = reinterpret_cast<ID3D12Resource*>(dest);
                dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                dst.SubresourceIndex = i;
                src.pResource = reinterpret_cast<ID3D12Resource*>(upload);
                src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                src.PlacedFootprint = layouts[i];
                sk_api->list_copy_texture_region(list, &dst, 0, 0, 0, &src, nullptr);
            }
            D3D12_RESOURCE_BARRIER barrier;
            memset(&barrier, 0, sizeof(barrier));
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(dest);
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
            sk_api->list_resource_barrier(list, 1, &barrier);
        }
        if (FAILED(sk_api->list_close(list)))
            break;
        sk_api->queue_execute_command_lists(queue, 1, &list);
        if (FAILED(sk_api->queue_signal(queue, fence, 1)))
            break;
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event || FAILED(sk_api->fence_set_event_on_completion(fence, 1, event)))
        {
            leak_gpu_objects = true;
            break;
        }
        if (WaitForSingleObject(event, 30000) != WAIT_OBJECT_0)
        {
            sk_xbox_log("external copy: the GPU copy did not finish within 30 s; keeping the command objects alive");
            leak_gpu_objects = true;
            break;
        }
        ok = true;
        break;
    }
    if (event)
        CloseHandle(event);
    if (!leak_gpu_objects)
    {
        if (fence)
            sk_api->object_release(fence);
        if (list)
            sk_api->object_release(list);
        if (alloc)
            sk_api->object_release(alloc);
        if (queue)
            sk_api->object_release(queue);
        if (upload)
            sk_api->object_release(upload);
    }
    if (computer)
        computer->vtable->release(computer);
    if (ok)
        (*copied_out) = copied;
    return ok;
}
