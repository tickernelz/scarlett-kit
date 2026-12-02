#ifndef SK_PERF_COUNTERS_INC
#define SK_PERF_COUNTERS_INC

enum
{
    SK_PERF_LIST_SLOTS = 150,
    SK_PERF_VIEW_SLOTS = 7,
    SK_PERF_THREADS_MAX = 16,
    SK_PERF_CALLERS_MAX = 8,
    SK_PERF_TRANSLATE_SAMPLE = 64,
    SK_PERF_INDIRECT_SAMPLE = 32,
    SK_PERF_RING_SAMPLE = 16,
};

enum sk_perf_view
{
    SK_PERF_VIEW_CBV = 0,
    SK_PERF_VIEW_SRV,
    SK_PERF_VIEW_UAV,
    SK_PERF_VIEW_RTV,
    SK_PERF_VIEW_DSV,
    SK_PERF_VIEW_COPY,
    SK_PERF_VIEW_PLACED,
};

enum sk_perf_bvh
{
    SK_PERF_BVH_BUILD = 0,
    SK_PERF_BVH_BUILD_CANONICAL,
    SK_PERF_BVH_BUILD_BATCHED,
    SK_PERF_BVH_BUILD_BATCHED2,
    SK_PERF_BVH_COPY,
    SK_PERF_BVH_REHYDRATE,
    SK_PERF_BVH_REHYDRATE_BATCHED,
    SK_PERF_BVH_SLOTS,
};

struct sk_perf_thread
{
    DWORD tid;
    uint64_t translate_calls;
    uint64_t translate_ticks;
    uint64_t translate_sampled;
    uint64_t view_calls[SK_PERF_VIEW_SLOTS];
    uint64_t list_calls[SK_PERF_LIST_SLOTS];
    uint64_t list_ext[SK_PERF_LIST_SLOTS];
    uint64_t list_putter_nonzero;
    uint64_t indirect_calls;
    uint64_t indirect_max_commands;
    uint64_t indirect_ticks;
    uint64_t indirect_sampled;
    uint64_t bvh_calls[SK_PERF_BVH_SLOTS];
    uint64_t bvh_descs[SK_PERF_BVH_SLOTS];
    uint64_t draws;
    uint64_t dispatches;
    uint64_t present_calls;
    uint64_t present_ok;
    uint64_t present_fail;
    uint64_t frame_stats_calls;
    uint64_t frame_stats_ok;
    uint64_t present_call_to_return_ns_x1000;
};

struct sk_perf_frame_stats
{
    volatile LONG64 present_calls;
    volatile LONG64 present_ok;
    volatile LONG64 present_fail;
    volatile LONG64 frame_stats_calls;
    volatile LONG64 frame_stats_ok;
    volatile LONG64 last_present_call_ticks;
    volatile LONG64 last_present_return_ticks;
};

static sk_perf_frame_stats sk_perf_frame_stats_state;

struct sk_perf_caller
{
    volatile LONG64 rva;
    volatile LONG64 calls;
};

static sk_perf_thread sk_perf_threads[SK_PERF_THREADS_MAX];
static volatile LONG sk_perf_thread_count;
static sk_perf_caller sk_perf_callers[SK_PERF_VIEW_SLOTS][SK_PERF_CALLERS_MAX];
static volatile LONG64 sk_perf_ticks_freq;
static volatile LONG64 sk_perf_frames;
static volatile LONG sk_perf_emit_emitting;
static int sk_perf_state = -1;
static int sk_perf_on;
static LARGE_INTEGER sk_perf_window;
static uint64_t sk_perf_last_frames;
static uint64_t sk_perf_last_translate_calls;
static uint64_t sk_perf_last_translate_ticks;
static uint64_t sk_perf_last_view_calls[SK_PERF_VIEW_SLOTS];
static uint64_t sk_perf_last_list_calls;
static uint64_t sk_perf_last_list_ext_calls;
static uint64_t sk_perf_last_list_putter;
static uint64_t sk_perf_last_indirect_calls;
static uint64_t sk_perf_last_indirect_ticks;
static uint64_t sk_perf_last_draws;
static uint64_t sk_perf_last_dispatches;
static uint64_t sk_perf_last_ring_tables;
static uint64_t sk_perf_last_ring_descs;
static uint64_t sk_perf_last_ring_ticks;
static uint64_t sk_perf_last_bvh_calls;
static uint64_t sk_perf_last_bvh_descs;

static bool sk_perf_enabled(void)
{
    if (sk_perf_state < 0)
    {
        char text[24];
        const DWORD n = GetEnvironmentVariableA("SK_PERF", text, sizeof(text));
        sk_perf_on = !(n == 1 && text[0] == '0');
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        sk_perf_ticks_freq = f.QuadPart;
        sk_perf_state = 1;
    }
    return sk_perf_on != 0;
}

static double sk_perf_ms(uint64_t ticks)
{
    return sk_perf_ticks_freq ? (double)ticks * 1000.0 / (double)sk_perf_ticks_freq : 0.0;
}

static volatile LONG sk_perf_recent_tid;
static sk_perf_thread* sk_perf_recent_block;

static sk_perf_thread* sk_perf_self(void)
{
    const LONG tid = (LONG)GetCurrentThreadId();
    if (tid == sk_perf_recent_tid && sk_perf_recent_block)
        return sk_perf_recent_block;
    const LONG count = sk_perf_thread_count;
    for (LONG i = 0; i < count && i < SK_PERF_THREADS_MAX; ++i)
    {
        if ((LONG)sk_perf_threads[i].tid == tid)
        {
            sk_perf_recent_block = &sk_perf_threads[i];
            sk_perf_recent_tid = tid;
            return sk_perf_recent_block;
}
    }
    for (LONG i = 0; i < SK_PERF_THREADS_MAX; ++i)
    {
        if (sk_perf_threads[i].tid == 0 && InterlockedCompareExchange(&sk_perf_threads[i].tid, (LONG)tid, 0) == 0)
        {
            InterlockedIncrement(&sk_perf_thread_count);
            sk_perf_recent_block = &sk_perf_threads[i];
            sk_perf_recent_tid = tid;
            return sk_perf_recent_block;
        }
    }
    return &sk_perf_threads[0];
}

static void sk_perf_thread_reset(void)
{
    memset(&sk_perf_threads, 0, sizeof(sk_perf_threads));
    sk_perf_thread_count = 0;
}

static void sk_perf_view_call(int slot, void* return_address)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    ++t->view_calls[slot];
    const DWORDLONG rva = sk_caller_rva(return_address);
    if (!rva)
        return;
    for (int i = 0; i < SK_PERF_CALLERS_MAX; ++i)
    {
        const LONG64 seen = sk_perf_callers[slot][i].rva;
        if (seen == (LONG64)rva)
        {
            InterlockedIncrement64(&sk_perf_callers[slot][i].calls);
            return;
        }
        if (seen == 0 && InterlockedCompareExchange64(&sk_perf_callers[slot][i].rva, (LONG64)rva, 0) == 0)
        {
            InterlockedIncrement64(&sk_perf_callers[slot][i].calls);
            return;
        }
    }
}

static void sk_perf_translate_begin(uint64_t* start)
{
    *start = 0;
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    ++t->translate_calls;
    if ((t->translate_calls & (SK_PERF_TRANSLATE_SAMPLE - 1)) == 0)
    {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        *start = (uint64_t)c.QuadPart;
    }
}

static void sk_perf_translate_end(uint64_t start)
{
    if (!start)
        return;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    sk_perf_thread* t = sk_perf_self();
    t->translate_ticks += (uint64_t)c.QuadPart - start;
    ++t->translate_sampled;
}

static void sk_perf_list_slot(int slot, int ext, const void* list)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    ++t->list_calls[slot];
    if (ext)
        ++t->list_ext[slot];
    if (list && static_cast<const ID3D12GraphicsCommandList8*>(list)->m_Putter.m_pCurrent)
        ++t->list_putter_nonzero;
}

static void sk_perf_draw(void)
{
    if (!sk_perf_enabled())
        return;
    ++sk_perf_self()->draws;
}

static void sk_perf_dispatch(void)
{
    if (!sk_perf_enabled())
        return;
    ++sk_perf_self()->dispatches;
}

static void sk_perf_indirect_begin(UINT max_commands, uint64_t* start)
{
    *start = 0;
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    ++t->indirect_calls;
    if (max_commands > t->indirect_max_commands)
        t->indirect_max_commands = max_commands;
    if ((t->indirect_calls & (SK_PERF_INDIRECT_SAMPLE - 1)) == 0)
    {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        *start = (uint64_t)c.QuadPart;
        ++t->indirect_sampled;
    }
}

static void sk_perf_indirect_end(uint64_t start)
{
    if (!start)
        return;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    sk_perf_self()->indirect_ticks += (uint64_t)c.QuadPart - start;
}

#define SK_PERF_LIST_SLOT(slot, ext, list) sk_perf_list_slot(slot, ext, list)

static void sk_perf_bvh_call(int slot, uint32_t structures, uint32_t descs)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    t->bvh_calls[slot] += structures ? structures : 1;
    t->bvh_descs[slot] += descs;
}

extern "C" {
static void sk_perf_ring_read(uint64_t* tables, uint64_t* descriptors, uint64_t* skipped, uint64_t* ticks);
static uint64_t sk_perf_arena_unseen(uint64_t* total_pages);
}

struct sk_perf_totals
{
    uint64_t translate_calls;
    uint64_t translate_ticks;
    uint64_t translate_sampled;
    uint64_t view_calls[SK_PERF_VIEW_SLOTS];
    uint64_t list_calls;
    uint64_t list_ext_calls;
    uint64_t list_putter_nonzero;
    uint64_t indirect_calls;
    uint64_t indirect_max_commands;
    uint64_t indirect_ticks;
    uint64_t indirect_sampled;
    uint64_t bvh_calls;
    uint64_t bvh_descs;
    uint64_t bvh_kind[SK_PERF_BVH_SLOTS];
    uint64_t draws;
    uint64_t dispatches;
    uint64_t present_calls;
    uint64_t present_ok;
    uint64_t present_fail;
    uint64_t frame_stats_calls;
    uint64_t frame_stats_ok;
    uint64_t present_call_to_return_ns_x1000;
};

static void sk_perf_sum(struct sk_perf_totals* out)
{
    memset(out, 0, sizeof(*out));
    const LONG count = sk_perf_thread_count;
    for (LONG i = 0; i < count && i < SK_PERF_THREADS_MAX; ++i)
    {
        const sk_perf_thread* t = &sk_perf_threads[i];
        out->translate_calls += t->translate_calls;
        out->translate_ticks += t->translate_ticks;
        out->translate_sampled += t->translate_sampled;
        for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
            out->view_calls[v] += t->view_calls[v];
        for (int s = 0; s < SK_PERF_LIST_SLOTS; ++s)
        {
            out->list_calls += t->list_calls[s];
            out->list_ext_calls += t->list_ext[s];
        }
        out->list_putter_nonzero += t->list_putter_nonzero;
        out->indirect_calls += t->indirect_calls;
        if (t->indirect_max_commands > out->indirect_max_commands)
            out->indirect_max_commands = t->indirect_max_commands;
        out->indirect_ticks += t->indirect_ticks;
        out->indirect_sampled += t->indirect_sampled;
        for (int b = 0; b < SK_PERF_BVH_SLOTS; ++b)
        {
            out->bvh_calls += t->bvh_calls[b];
            out->bvh_descs += t->bvh_descs[b];
            out->bvh_kind[b] += t->bvh_calls[b];
        }
        out->draws += t->draws;
        out->dispatches += t->dispatches;
    }
    out->present_calls = (uint64_t)sk_perf_frame_stats_state.present_calls;
    out->present_ok = (uint64_t)sk_perf_frame_stats_state.present_ok;
    out->present_fail = (uint64_t)sk_perf_frame_stats_state.present_fail;
    out->frame_stats_calls = (uint64_t)sk_perf_frame_stats_state.frame_stats_calls;
    out->frame_stats_ok = (uint64_t)sk_perf_frame_stats_state.frame_stats_ok;
    if (sk_perf_frame_stats_state.last_present_call_ticks && sk_perf_frame_stats_state.last_present_return_ticks)
        out->present_call_to_return_ns_x1000 = (uint64_t)((sk_perf_frame_stats_state.last_present_return_ticks - sk_perf_frame_stats_state.last_present_call_ticks) * 100000000ull / sk_perf_ticks_freq);
}

static int sk_perf_append_caller(char* out, size_t cap, int slot)
{
    uint64_t best = 0;
    uint64_t best_calls = 0;
    for (int i = 0; i < SK_PERF_CALLERS_MAX; ++i)
    {
        const uint64_t c = (uint64_t)sk_perf_callers[slot][i].calls;
        if (c > best_calls)
        {
            best_calls = c;
            best = (uint64_t)sk_perf_callers[slot][i].rva;
        }
    }
    if (!best_calls)
        return 0;
    return _snprintf_s(out, cap, _TRUNCATE, ";%d=0x%llx/%llu", slot, (unsigned long long)best, (unsigned long long)best_calls);
}

static void sk_perf_present_call(void)
{
    InterlockedIncrement64(&sk_perf_frame_stats_state.present_calls);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    InterlockedExchange64(&sk_perf_frame_stats_state.last_present_call_ticks, c.QuadPart);
}

static void sk_perf_present_result(HRESULT hr)
{
    if (SUCCEEDED(hr))
        InterlockedIncrement64(&sk_perf_frame_stats_state.present_ok);
    else
        InterlockedIncrement64(&sk_perf_frame_stats_state.present_fail);
}

static void sk_perf_present_return(void)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    InterlockedExchange64(&sk_perf_frame_stats_state.last_present_return_ticks, c.QuadPart);
}

static void sk_perf_frame_stats_call(int ok)
{
    InterlockedIncrement64(&sk_perf_frame_stats_state.frame_stats_calls);
    if (ok)
        InterlockedIncrement64(&sk_perf_frame_stats_state.frame_stats_ok);
}

static void sk_perf_frame_tick(void)
{
    if (!sk_perf_enabled())
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    ++sk_perf_frames;
    if (sk_perf_window.QuadPart == 0)
    {
        sk_perf_window = now;
        return;
    }
    const uint64_t elapsed_ms = (uint64_t)((now.QuadPart - sk_perf_window.QuadPart) * 1000 / sk_perf_ticks_freq);
    if (elapsed_ms < 1000)
        return;
    if (InterlockedCompareExchange(&sk_perf_emit_emitting, 1, 0) != 0)
        return;
    sk_perf_window = now;

    struct sk_perf_totals totals;
    sk_perf_sum(&totals);
    uint64_t ring_tables = 0, ring_descs = 0, ring_skipped = 0, ring_ticks = 0;
    sk_perf_ring_read(&ring_tables, &ring_descs, &ring_skipped, &ring_ticks);
    uint64_t arena_pages = 0;
    const uint64_t arena_changed = sk_perf_arena_unseen(&arena_pages);

    const uint64_t frames = (uint64_t)InterlockedCompareExchange64(&sk_perf_frames, 0, 0);
    const uint64_t d_frames = frames - sk_perf_last_frames;
    const uint64_t d_translate_calls = totals.translate_calls - sk_perf_last_translate_calls;
    const uint64_t d_translate_ticks = totals.translate_ticks - sk_perf_last_translate_ticks;
    const uint64_t d_list_calls = totals.list_calls - sk_perf_last_list_calls;
    const uint64_t d_list_ext_calls = totals.list_ext_calls - sk_perf_last_list_ext_calls;
    const uint64_t d_list_putter = totals.list_putter_nonzero - sk_perf_last_list_putter;
    const uint64_t d_indirect = totals.indirect_calls - sk_perf_last_indirect_calls;
    const uint64_t d_indirect_ticks = totals.indirect_ticks - sk_perf_last_indirect_ticks;
    const uint64_t d_draws = totals.draws - sk_perf_last_draws;
    const uint64_t d_dispatches = totals.dispatches - sk_perf_last_dispatches;
    const uint64_t d_ring_tables = ring_tables - sk_perf_last_ring_tables;
    const uint64_t d_ring_descs = ring_descs - sk_perf_last_ring_descs;
    const uint64_t d_ring_ticks = ring_ticks - sk_perf_last_ring_ticks;
    const uint64_t d_bvh_calls = totals.bvh_calls - sk_perf_last_bvh_calls;
    const uint64_t d_bvh_descs = totals.bvh_descs - sk_perf_last_bvh_descs;
    uint64_t d_view[SK_PERF_VIEW_SLOTS];
    for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
        d_view[v] = totals.view_calls[v] - sk_perf_last_view_calls[v];

    const double translate_ns = totals.translate_sampled
        ? (double)totals.translate_ticks * 1e9 / (double)sk_perf_ticks_freq / (double)totals.translate_sampled
        : 0.0;
    const double translate_ms = sk_perf_ms(d_translate_ticks) * SK_PERF_TRANSLATE_SAMPLE;
    const double indirect_ms = sk_perf_ms(d_indirect_ticks) * SK_PERF_INDIRECT_SAMPLE;

    char line[1536];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "perf interval_ms=%llu frames=%llu draw=%llu dispatch=%llu list_calls=%llu list_ext_calls=%llu list_putter_nonzero=%llu "
        "indirect=%llu indirect_max_cmds=%llu indirect_ms=%.3f "
        "view_cbv=%llu view_srv=%llu view_uav=%llu view_rtv=%llu view_dsv=%llu view_copy=%llu view_placed=%llu "
        "translate=%llu translate_ns_per_call=%.1f translate_ms=%.3f translate_lock_wait=0 "
        "ring_tables=%llu ring_descs=%llu ring_skipped=%llu ring_ms=%.3f "
        "arena_unseen_pages=%llu arena_pages=%llu "
        "bvh_calls=%llu bvh_descs=%llu bvh_kind=%llu/%llu/%llu/%llu/%llu/%llu/%llu "
        "present=%llu ok=%llu fail=%llu present_call_to_return_ms=%.4f frame_stats=%llu ok=%llu",
        (unsigned long long)elapsed_ms, (unsigned long long)d_frames,
        (unsigned long long)d_draws, (unsigned long long)d_dispatches, (unsigned long long)d_list_calls,
        (unsigned long long)d_list_ext_calls, (unsigned long long)d_list_putter,
        (unsigned long long)d_indirect, (unsigned long long)totals.indirect_max_commands, indirect_ms,
        (unsigned long long)d_view[SK_PERF_VIEW_CBV], (unsigned long long)d_view[SK_PERF_VIEW_SRV],
        (unsigned long long)d_view[SK_PERF_VIEW_UAV], (unsigned long long)d_view[SK_PERF_VIEW_RTV],
        (unsigned long long)d_view[SK_PERF_VIEW_DSV], (unsigned long long)d_view[SK_PERF_VIEW_COPY],
        (unsigned long long)d_view[SK_PERF_VIEW_PLACED],
        (unsigned long long)d_translate_calls, translate_ns, translate_ms,
        (unsigned long long)d_ring_tables, (unsigned long long)d_ring_descs, (unsigned long long)ring_skipped, sk_perf_ms(d_ring_ticks),
        (unsigned long long)arena_changed, (unsigned long long)arena_pages,
        (unsigned long long)d_bvh_calls, (unsigned long long)d_bvh_descs,
        (unsigned long long)totals.present_calls, (unsigned long long)totals.present_ok, (unsigned long long)totals.present_fail,
        (double)totals.present_call_to_return_ns_x1000 / 100000000.0,
        (unsigned long long)totals.frame_stats_calls, (unsigned long long)totals.frame_stats_ok,
        (unsigned long long)totals.bvh_kind[SK_PERF_BVH_BUILD], (unsigned long long)totals.bvh_kind[SK_PERF_BVH_BUILD_CANONICAL],
        (unsigned long long)totals.bvh_kind[SK_PERF_BVH_BUILD_BATCHED], (unsigned long long)totals.bvh_kind[SK_PERF_BVH_BUILD_BATCHED2],
        (unsigned long long)totals.bvh_kind[SK_PERF_BVH_COPY], (unsigned long long)totals.bvh_kind[SK_PERF_BVH_REHYDRATE],
        (unsigned long long)totals.bvh_kind[SK_PERF_BVH_REHYDRATE_BATCHED]);
    if (n > 0)
    {
        size_t used = strlen(line);
        for (int v = 0; v < SK_PERF_VIEW_SLOTS && used + 48 < sizeof(line); ++v)
        {
            const int m = sk_perf_append_caller(line + used, sizeof(line) - used, v);
            if (m > 0)
                used += (size_t)m;
        }
        line[used] = 0;
        sk_xbox_log(line);
    }
    sk_perf_last_frames = frames;
    sk_perf_last_translate_calls = totals.translate_calls;
    sk_perf_last_translate_ticks = totals.translate_ticks;
    for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
        sk_perf_last_view_calls[v] = totals.view_calls[v];
    sk_perf_last_list_calls = totals.list_calls;
    sk_perf_last_list_ext_calls = totals.list_ext_calls;
    sk_perf_last_list_putter = totals.list_putter_nonzero;
    sk_perf_last_indirect_calls = totals.indirect_calls;
    sk_perf_last_indirect_ticks = totals.indirect_ticks;
    sk_perf_last_draws = totals.draws;
    sk_perf_last_dispatches = totals.dispatches;
    sk_perf_last_ring_tables = ring_tables;
    sk_perf_last_ring_descs = ring_descs;
    sk_perf_last_ring_ticks = ring_ticks;
    sk_perf_last_bvh_calls = totals.bvh_calls;
    sk_perf_last_bvh_descs = totals.bvh_descs;
    InterlockedExchange(&sk_perf_emit_emitting, 0);
}

#endif
