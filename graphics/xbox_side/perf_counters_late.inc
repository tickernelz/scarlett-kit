#ifndef SK_PERF_COUNTERS_LATE_INC
#define SK_PERF_COUNTERS_LATE_INC

static uint64_t sk_perf_arena_unseen(uint64_t* total_pages)
{
    *total_pages = 0;
    uint64_t changed = 0;
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        const sk_arena_map_entry* e = &sk_arena_map[i];
        if (!e->active || !e->page_words)
            continue;
        for (uint32_t p = 0; p < e->page_words; ++p)
        {
            ++*total_pages;
            if (sk_page_fold(reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(p) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE) != e->baseline[p])
                ++changed;
        }
    }
    return changed;
}

static void sk_perf_ring_read(uint64_t* tables, uint64_t* descriptors, uint64_t* skipped, uint64_t* ticks)
{
    *tables = (uint64_t)InterlockedCompareExchange(&sk_ring_mirror_tables, 0, 0);
    *descriptors = (uint64_t)InterlockedCompareExchange(&sk_ring_mirror_descriptors, 0, 0);
    *skipped = (uint64_t)InterlockedCompareExchange(&sk_ring_mirror_skipped, 0, 0);
    *ticks = (uint64_t)InterlockedCompareExchange64(&sk_ring_ticks, 0, 0);
}

static uint64_t sk_perf_ring_calls(void)
{
    return (uint64_t)InterlockedCompareExchange(&sk_ring_calls, 0, 0);
}

static uint64_t sk_perf_ring_samples(void)
{
    return (uint64_t)InterlockedCompareExchange64(&sk_ring_samples, 0, 0);
}

#endif
