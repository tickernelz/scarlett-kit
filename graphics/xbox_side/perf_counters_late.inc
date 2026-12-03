#ifndef SK_PERF_COUNTERS_LATE_INC
#define SK_PERF_COUNTERS_LATE_INC

static uint32_t sk_perf_arena_entry_cursor;
static uint32_t sk_perf_arena_page_cursor;
static uint64_t sk_perf_arena_sweep_pages;
static uint64_t sk_perf_arena_sweep_changed;
static uint64_t sk_perf_arena_done_pages;
static uint64_t sk_perf_arena_done_changed;

static void sk_perf_arena_step(uint64_t* checked, uint64_t* changed, uint64_t* covered)
{
    *checked = 0;
    uint32_t budget = SK_PERF_ARENA_PAGES_PER_TICK;
    while (budget)
    {
        if (sk_perf_arena_entry_cursor >= sk_arena_map_high)
        {
            sk_perf_arena_done_pages = sk_perf_arena_sweep_pages;
            sk_perf_arena_done_changed = sk_perf_arena_sweep_changed;
            sk_perf_arena_sweep_pages = 0;
            sk_perf_arena_sweep_changed = 0;
            sk_perf_arena_entry_cursor = 0;
            sk_perf_arena_page_cursor = 0;
            break;
        }
        const sk_arena_map_entry* e = &sk_arena_map[sk_perf_arena_entry_cursor];
        if (!e->active || !e->page_words || sk_perf_arena_page_cursor >= e->page_words)
        {
            ++sk_perf_arena_entry_cursor;
            sk_perf_arena_page_cursor = 0;
            continue;
        }
        const unsigned char* page = reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(sk_perf_arena_page_cursor) * SK_WRITE_WATCH_PAGE;
        ++sk_perf_arena_sweep_pages;
        if (sk_page_fold(page, SK_WRITE_WATCH_PAGE) != e->baseline[sk_perf_arena_page_cursor])
            ++sk_perf_arena_sweep_changed;
        ++sk_perf_arena_page_cursor;
        ++*checked;
        --budget;
    }
    *changed = sk_perf_arena_done_changed;
    *covered = sk_perf_arena_done_pages;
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
