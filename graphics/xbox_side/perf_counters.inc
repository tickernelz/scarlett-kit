#ifndef SK_PERF_COUNTERS_INC
#define SK_PERF_COUNTERS_INC

#include <intrin.h>

enum
{
    SK_PERF_LIST_SLOTS = 150,
    SK_PERF_VIEW_SLOTS = 7,
    SK_PERF_THREADS_MAX = 64,
    SK_PERF_CALLERS_MAX = 8,
    SK_PERF_TRANSLATE_SAMPLE = 256,
    SK_PERF_INDIRECT_SAMPLE = 32,
    SK_PERF_RING_SAMPLE = 16,
    SK_PERF_ARENA_PAGES_PER_TICK = 64,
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
    volatile LONG tid;
    bool shared;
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
    uint64_t caller_address[SK_PERF_VIEW_SLOTS];
    uint64_t caller_rva[SK_PERF_VIEW_SLOTS];
    int32_t caller_index[SK_PERF_VIEW_SLOTS];
    uint64_t caller_calls[SK_PERF_VIEW_SLOTS][SK_PERF_CALLERS_MAX];
};

struct sk_perf_frame_stats
{
    volatile LONG64 present_calls;
    volatile LONG64 present_ok;
    volatile LONG64 present_fail;
    volatile LONG64 frame_stats_calls;
    volatile LONG64 frame_stats_ok;
    volatile LONG64 present_duration_ticks;
    volatile LONG64 present_duration_max_ticks;
    volatile LONG64 present_duration_samples;
};

static sk_perf_frame_stats sk_perf_frame_stats_state;

struct sk_perf_caller
{
    volatile LONG64 rva;
};

static sk_perf_thread sk_perf_threads[SK_PERF_THREADS_MAX];
static DWORD sk_perf_tls_index = TLS_OUT_OF_INDEXES;
static sk_perf_thread sk_perf_overflow;
static sk_perf_thread sk_perf_retired;
static DWORD sk_perf_fls_index = FLS_OUT_OF_INDEXES;
static VOID NTAPI sk_perf_fls_callback(PVOID value);
static void sk_perf_max(sk_perf_thread* t, uint64_t* field, uint64_t value);
static volatile LONG64 sk_perf_caller_drops[SK_PERF_VIEW_SLOTS];
static sk_perf_caller sk_perf_callers[SK_PERF_VIEW_SLOTS][SK_PERF_CALLERS_MAX];
static volatile LONG64 sk_perf_ticks_freq;
static volatile LONG64 sk_perf_frames;
static volatile LONG sk_perf_emit_emitting;
static SRWLOCK sk_perf_init_lock = SRWLOCK_INIT;
static SRWLOCK sk_perf_sum_lock = SRWLOCK_INIT;
static volatile LONG sk_perf_state = -1;
static int sk_perf_arena_on;
static uint64_t sk_perf_last_emit_ticks;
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
static uint64_t sk_perf_last_bvh_kind[SK_PERF_BVH_SLOTS];
static uint64_t sk_perf_last_present_calls;
static uint64_t sk_perf_last_present_ok;
static uint64_t sk_perf_last_present_fail;
static uint64_t sk_perf_last_frame_stats_calls;
static uint64_t sk_perf_last_frame_stats_ok;
static uint64_t sk_perf_last_ring_skipped;
static uint64_t sk_perf_last_ring_calls;
static uint64_t sk_perf_last_ring_samples;
static uint64_t sk_perf_last_caller_drops;
static uint64_t sk_perf_last_translate_sampled;
static uint64_t sk_perf_last_caller_calls[SK_PERF_VIEW_SLOTS][SK_PERF_CALLERS_MAX];

static __attribute__((always_inline)) inline bool sk_perf_enabled(void)
{
    if (sk_perf_state >= 0)
        return sk_perf_state != 0;
    AcquireSRWLockExclusive(&sk_perf_init_lock);
    if (sk_perf_state < 0)
    {
        char text[24];
        const DWORD n = GetEnvironmentVariableA("SK_PERF", text, sizeof(text));
        int on = !(n == 1 && text[0] == '0');
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        sk_perf_ticks_freq = f.QuadPart;
        if (on && sk_perf_tls_index == TLS_OUT_OF_INDEXES)
        {
            sk_perf_tls_index = TlsAlloc();
            if (sk_perf_tls_index == TLS_OUT_OF_INDEXES)
                on = 0;
            else
                sk_perf_overflow.shared = true;
            if (sk_perf_fls_index == FLS_OUT_OF_INDEXES)
                sk_perf_fls_index = FlsAlloc(sk_perf_fls_callback);
        }
        char arena[8];
        const DWORD arena_len = GetEnvironmentVariableA("SK_PERF_ARENA", arena, sizeof(arena));
        sk_perf_arena_on = (arena_len > 0 && !(arena_len == 1 && arena[0] == '0')) ? 1 : 0;
        sk_perf_state = on;
    }
    ReleaseSRWLockExclusive(&sk_perf_init_lock);
    return sk_perf_state != 0;
}

static double sk_perf_ms(uint64_t ticks)
{
    return sk_perf_ticks_freq ? (double)ticks * 1000.0 / (double)sk_perf_ticks_freq : 0.0;
}

static __attribute__((always_inline)) inline uint64_t sk_perf_add(sk_perf_thread* t, uint64_t* field, uint64_t n)
{
    if (t->shared)
        return (uint64_t)InterlockedAdd64(reinterpret_cast<volatile LONG64*>(field), (LONG64)n);
    *field += n;
    return *field;
}

static void sk_perf_fold(sk_perf_thread* dst, const sk_perf_thread* src)
{
    sk_perf_add(dst, &dst->translate_calls, src->translate_calls);
    sk_perf_add(dst, &dst->translate_ticks, src->translate_ticks);
    sk_perf_add(dst, &dst->translate_sampled, src->translate_sampled);
    for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
    {
        sk_perf_add(dst, &dst->view_calls[v], src->view_calls[v]);
        for (int c = 0; c < SK_PERF_CALLERS_MAX; ++c)
            sk_perf_add(dst, &dst->caller_calls[v][c], src->caller_calls[v][c]);
    }
    for (int slot = 0; slot < SK_PERF_LIST_SLOTS; ++slot)
    {
        sk_perf_add(dst, &dst->list_calls[slot], src->list_calls[slot]);
        sk_perf_add(dst, &dst->list_ext[slot], src->list_ext[slot]);
    }
    sk_perf_add(dst, &dst->list_putter_nonzero, src->list_putter_nonzero);
    sk_perf_add(dst, &dst->indirect_calls, src->indirect_calls);
    sk_perf_max(dst, &dst->indirect_max_commands, src->indirect_max_commands);
    sk_perf_add(dst, &dst->indirect_ticks, src->indirect_ticks);
    sk_perf_add(dst, &dst->indirect_sampled, src->indirect_sampled);
    for (int b = 0; b < SK_PERF_BVH_SLOTS; ++b)
    {
        sk_perf_add(dst, &dst->bvh_calls[b], src->bvh_calls[b]);
        sk_perf_add(dst, &dst->bvh_descs[b], src->bvh_descs[b]);
    }
    sk_perf_add(dst, &dst->draws, src->draws);
    sk_perf_add(dst, &dst->dispatches, src->dispatches);
}

static VOID NTAPI sk_perf_fls_callback(PVOID value)
{
    sk_perf_thread* t = static_cast<sk_perf_thread*>(value);
    if (!t || t == &sk_perf_overflow)
        return;
    AcquireSRWLockExclusive(&sk_perf_sum_lock);
    sk_perf_fold(&sk_perf_retired, t);
    memset(reinterpret_cast<unsigned char*>(t) + sizeof(t->tid), 0, sizeof(*t) - sizeof(t->tid));
    InterlockedExchange(&t->tid, 0);
    ReleaseSRWLockExclusive(&sk_perf_sum_lock);
}

static sk_perf_thread* sk_perf_claim(void)
{
    const LONG tid = (LONG)GetCurrentThreadId();
    for (LONG i = 0; i < SK_PERF_THREADS_MAX; ++i)
    {
        if (InterlockedCompareExchange(&sk_perf_threads[i].tid, tid, 0) == 0)
        {
            for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
                sk_perf_threads[i].caller_index[v] = -1;
            return &sk_perf_threads[i];
        }
    }
    return &sk_perf_overflow;
}

static __attribute__((always_inline)) inline sk_perf_thread* sk_perf_self(void)
{
    sk_perf_thread* t = sk_perf_tls_index < 64
        ? reinterpret_cast<sk_perf_thread*>(__readgsqword(0x1480 + (unsigned long)sk_perf_tls_index * sizeof(void*)))
        : static_cast<sk_perf_thread*>(TlsGetValue(sk_perf_tls_index));
    if (t)
        return t;
    t = sk_perf_claim();
    TlsSetValue(sk_perf_tls_index, t);
    if (sk_perf_fls_index != FLS_OUT_OF_INDEXES)
        FlsSetValue(sk_perf_fls_index, t);
    return t;
}

static void sk_perf_thread_reset(void)
{
    if (sk_perf_tls_index != TLS_OUT_OF_INDEXES)
        TlsSetValue(sk_perf_tls_index, nullptr);
    memset(sk_perf_threads, 0, sizeof(sk_perf_threads));
    memset(&sk_perf_overflow, 0, sizeof(sk_perf_overflow));
    sk_perf_overflow.shared = true;
    memset(&sk_perf_retired, 0, sizeof(sk_perf_retired));
    sk_perf_retired.shared = true;
    memset(sk_perf_callers, 0, sizeof(sk_perf_callers));
    memset(sk_perf_last_caller_calls, 0, sizeof(sk_perf_last_caller_calls));
    memset(const_cast<LONG64*>(sk_perf_caller_drops), 0, sizeof(sk_perf_caller_drops));
}

static void sk_perf_max(sk_perf_thread* t, uint64_t* field, uint64_t value)
{
    if (!t->shared)
    {
        if (value > *field)
            *field = value;
        return;
    }
    volatile LONG64* atomic_field = reinterpret_cast<volatile LONG64*>(field);
    LONG64 current = *atomic_field;
    while ((uint64_t)current < value)
    {
        const LONG64 seen = InterlockedCompareExchange64(atomic_field, (LONG64)value, current);
        if (seen == current)
            return;
        current = seen;
    }
}

static void sk_perf_view_call(int slot, void* return_address)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    sk_perf_add(t, &t->view_calls[slot], 1);
    const uint64_t address = (uint64_t)reinterpret_cast<uintptr_t>(return_address);
    if (!t->shared && t->caller_address[slot] == address && t->caller_index[slot] >= 0)
    {
        if (t->caller_rva[slot])
            sk_perf_add(t, &t->caller_calls[slot][t->caller_index[slot]], 1);
        return;
    }
    uint64_t rva = 0;
    if (!t->shared && t->caller_address[slot] == address)
    {
        rva = t->caller_rva[slot];
    }
    else
    {
        rva = (uint64_t)sk_caller_rva(return_address);
        if (!t->shared)
        {
            t->caller_address[slot] = address;
            t->caller_rva[slot] = rva;
            t->caller_index[slot] = -1;
        }
    }
    if (!rva)
        return;
    for (int i = 0; i < SK_PERF_CALLERS_MAX; ++i)
    {
        const LONG64 seen = sk_perf_callers[slot][i].rva;
        if (seen == (LONG64)rva)
        {
            if (!t->shared)
                t->caller_index[slot] = i;
            sk_perf_add(t, &t->caller_calls[slot][i], 1);
            return;
        }
        if (seen == 0 && InterlockedCompareExchange64(&sk_perf_callers[slot][i].rva, (LONG64)rva, 0) == 0)
        {
            if (!t->shared)
                t->caller_index[slot] = i;
            sk_perf_add(t, &t->caller_calls[slot][i], 1);
            return;
        }
    }
    InterlockedIncrement64(&sk_perf_caller_drops[slot]);
}

static __attribute__((always_inline)) inline sk_perf_thread* sk_perf_translate_begin(uint64_t* start)
{
    *start = 0;
    if (!sk_perf_enabled())
        return nullptr;
    sk_perf_thread* t = sk_perf_self();
    const uint64_t calls = sk_perf_add(t, &t->translate_calls, 1);
    if ((calls & (SK_PERF_TRANSLATE_SAMPLE - 1)) == 0)
    {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        *start = (uint64_t)c.QuadPart;
    }
    return t;
}

static __attribute__((always_inline)) inline void sk_perf_translate_end(sk_perf_thread* t, uint64_t start)
{
    if (!t || !start)
        return;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    sk_perf_add(t, &t->translate_ticks, (uint64_t)c.QuadPart - start);
    sk_perf_add(t, &t->translate_sampled, 1);
}

static __attribute__((always_inline)) inline void sk_perf_list_slot(int slot, int ext, const void* list)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    sk_perf_add(t, &t->list_calls[slot], 1);
    if (ext)
        sk_perf_add(t, &t->list_ext[slot], 1);
    if (slot == 12 || slot == 13 || slot == 83)
        sk_perf_add(t, &t->draws, 1);
    else if (slot == 14 || slot == 80 || slot == 100 || slot == 123 || slot == 129 || slot == 134)
        sk_perf_add(t, &t->dispatches, 1);
    if (list && static_cast<const ID3D12GraphicsCommandList8*>(list)->m_Putter.m_pCurrent)
        sk_perf_add(t, &t->list_putter_nonzero, 1);
}

static __attribute__((always_inline)) inline sk_perf_thread* sk_perf_indirect_begin(UINT max_commands, uint64_t* start)
{
    *start = 0;
    if (!sk_perf_enabled())
        return nullptr;
    sk_perf_thread* t = sk_perf_self();
    const uint64_t calls = sk_perf_add(t, &t->indirect_calls, 1);
    sk_perf_max(t, &t->indirect_max_commands, max_commands);
    if ((calls & (SK_PERF_INDIRECT_SAMPLE - 1)) == 0)
    {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        *start = (uint64_t)c.QuadPart;
        sk_perf_add(t, &t->indirect_sampled, 1);
    }
    return t;
}

static __attribute__((always_inline)) inline void sk_perf_indirect_end(sk_perf_thread* t, uint64_t start)
{
    if (!t || !start)
        return;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    sk_perf_add(t, &t->indirect_ticks, (uint64_t)c.QuadPart - start);
}

#define SK_PERF_LIST_SLOT(slot, ext, list) sk_perf_list_slot(slot, ext, list)

static void sk_perf_bvh_call(int slot, uint32_t structures, uint32_t descs)
{
    if (!sk_perf_enabled())
        return;
    sk_perf_thread* t = sk_perf_self();
    sk_perf_add(t, &t->bvh_calls[slot], structures ? structures : 1);
    sk_perf_add(t, &t->bvh_descs[slot], descs);
}

extern "C" {
static void sk_perf_ring_read(uint64_t* tables, uint64_t* descriptors, uint64_t* skipped, uint64_t* ticks);
static uint64_t sk_perf_ring_calls(void);
static uint64_t sk_perf_ring_samples(void);
static void sk_perf_arena_step(uint64_t* checked, uint64_t* changed, uint64_t* covered);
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
    uint64_t caller_drops;
};

static void sk_perf_sum(struct sk_perf_totals* out)
{
    memset(out, 0, sizeof(*out));
    AcquireSRWLockShared(&sk_perf_sum_lock);
    const sk_perf_thread* blocks[SK_PERF_THREADS_MAX + 2];
    int block_count = 0;
    for (LONG i = 0; i < SK_PERF_THREADS_MAX; ++i)
    {
        if (sk_perf_threads[i].tid != 0)
            blocks[block_count++] = &sk_perf_threads[i];
    }
    blocks[block_count++] = &sk_perf_overflow;
    blocks[block_count++] = &sk_perf_retired;
    for (int block = 0; block < block_count; ++block)
    {
        const sk_perf_thread* t = blocks[block];
        out->translate_calls += t->translate_calls;
        out->translate_ticks += t->translate_ticks;
        out->translate_sampled += t->translate_sampled;
        for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
            out->view_calls[v] += t->view_calls[v];
        for (int slot = 0; slot < SK_PERF_LIST_SLOTS; ++slot)
        {
            out->list_calls += t->list_calls[slot];
            out->list_ext_calls += t->list_ext[slot];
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
    for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
        out->caller_drops += (uint64_t)sk_perf_caller_drops[v];
    out->present_calls = (uint64_t)sk_perf_frame_stats_state.present_calls;
    out->present_ok = (uint64_t)sk_perf_frame_stats_state.present_ok;
    out->present_fail = (uint64_t)sk_perf_frame_stats_state.present_fail;
    out->frame_stats_calls = (uint64_t)sk_perf_frame_stats_state.frame_stats_calls;
    out->frame_stats_ok = (uint64_t)sk_perf_frame_stats_state.frame_stats_ok;
    ReleaseSRWLockShared(&sk_perf_sum_lock);
}

static int sk_perf_append_caller(char* out, size_t cap, int slot)
{
    uint64_t best = 0;
    uint64_t best_calls = 0;
    for (int i = 0; i < SK_PERF_CALLERS_MAX; ++i)
    {
        uint64_t total_calls = 0;
        for (LONG block = 0; block < SK_PERF_THREADS_MAX; ++block)
        {
            if (sk_perf_threads[block].tid != 0)
                total_calls += sk_perf_threads[block].caller_calls[slot][i];
        }
        total_calls += sk_perf_overflow.caller_calls[slot][i];
        total_calls += sk_perf_retired.caller_calls[slot][i];
        const uint64_t calls = total_calls > sk_perf_last_caller_calls[slot][i] ? total_calls - sk_perf_last_caller_calls[slot][i] : 0;
        sk_perf_last_caller_calls[slot][i] = total_calls;
        if (calls > best_calls)
        {
            best_calls = calls;
            best = (uint64_t)sk_perf_callers[slot][i].rva;
        }
    }
    if (!best_calls)
        return 0;
    return _snprintf_s(out, cap, _TRUNCATE, ";%d=0x%llx/%llu", slot, (unsigned long long)best, (unsigned long long)best_calls);
}

static void sk_perf_emit_line(const char* text)
{
    char wrapped[1664];
    const int n = _snprintf_s(wrapped, sizeof(wrapped), _TRUNCATE, "scarlett-kit d3d12_xs: %s\n", text);
    if (n > 0)
    {
        const DWORD len = (DWORD)strlen(wrapped);
        HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
        DWORD written = 0;
        if (err && err != INVALID_HANDLE_VALUE && WriteFile(err, wrapped, len, &written, nullptr) && written == len)
            return;
    }
    sk_xbox_log(text);
}

static uint64_t sk_perf_present_call(void)
{
    if (!sk_perf_enabled())
        return 0;
    InterlockedIncrement64(&sk_perf_frame_stats_state.present_calls);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (uint64_t)c.QuadPart;
}

static void sk_perf_present_finish(uint64_t call, HRESULT hr)
{
    if (!sk_perf_enabled())
        return;
    if (SUCCEEDED(hr))
        InterlockedIncrement64(&sk_perf_frame_stats_state.present_ok);
    else
        InterlockedIncrement64(&sk_perf_frame_stats_state.present_fail);
    if (!call)
        return;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    if (c.QuadPart < (LONGLONG)call)
        return;
    const uint64_t duration = (uint64_t)(c.QuadPart - call);
    InterlockedAdd64(&sk_perf_frame_stats_state.present_duration_ticks, (LONG64)duration);
    LONG64 current = sk_perf_frame_stats_state.present_duration_max_ticks;
    while ((uint64_t)current < duration)
    {
        const LONG64 seen = InterlockedCompareExchange64(&sk_perf_frame_stats_state.present_duration_max_ticks, (LONG64)duration, current);
        if (seen == current)
            break;
        current = seen;
    }
    InterlockedIncrement64(&sk_perf_frame_stats_state.present_duration_samples);
}

static void sk_perf_frame_stats_call(int ok)
{
    if (!sk_perf_enabled())
        return;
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
    const uint64_t ring_calls = sk_perf_ring_calls();
    const uint64_t ring_samples = sk_perf_ring_samples();
    const uint64_t present_duration_ticks = (uint64_t)InterlockedExchange64(&sk_perf_frame_stats_state.present_duration_ticks, 0);
    const uint64_t present_duration_max_ticks = (uint64_t)InterlockedExchange64(&sk_perf_frame_stats_state.present_duration_max_ticks, 0);
    const uint64_t present_duration_samples = (uint64_t)InterlockedExchange64(&sk_perf_frame_stats_state.present_duration_samples, 0);
    uint64_t arena_checked = 0, arena_changed = 0, arena_pages = 0;
    if (sk_perf_arena_on)
        sk_perf_arena_step(&arena_checked, &arena_changed, &arena_pages);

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
    const uint64_t d_ring_skipped = ring_skipped - sk_perf_last_ring_skipped;
    const uint64_t d_ring_calls = ring_calls - sk_perf_last_ring_calls;
    const uint64_t d_ring_samples = ring_samples - sk_perf_last_ring_samples;
    const uint64_t d_bvh_calls = totals.bvh_calls - sk_perf_last_bvh_calls;
    const uint64_t d_bvh_descs = totals.bvh_descs - sk_perf_last_bvh_descs;
    uint64_t d_bvh_kind[SK_PERF_BVH_SLOTS];
    for (int b = 0; b < SK_PERF_BVH_SLOTS; ++b)
        d_bvh_kind[b] = totals.bvh_kind[b] - sk_perf_last_bvh_kind[b];
    const uint64_t d_present_calls = totals.present_calls - sk_perf_last_present_calls;
    const uint64_t d_present_ok = totals.present_ok - sk_perf_last_present_ok;
    const uint64_t d_present_fail = totals.present_fail - sk_perf_last_present_fail;
    const uint64_t d_frame_stats_calls = totals.frame_stats_calls - sk_perf_last_frame_stats_calls;
    const uint64_t d_frame_stats_ok = totals.frame_stats_ok - sk_perf_last_frame_stats_ok;
    const uint64_t d_caller_drops = totals.caller_drops - sk_perf_last_caller_drops;
    uint64_t d_view[SK_PERF_VIEW_SLOTS];
    for (int v = 0; v < SK_PERF_VIEW_SLOTS; ++v)
        d_view[v] = totals.view_calls[v] - sk_perf_last_view_calls[v];

    const uint64_t d_translate_sampled = totals.translate_sampled - sk_perf_last_translate_sampled;
    const double translate_ns = d_translate_sampled
        ? (double)d_translate_ticks * 1e9 / (double)sk_perf_ticks_freq / (double)d_translate_sampled
        : 0.0;
    const double translate_ms = sk_perf_ms(d_translate_ticks) * SK_PERF_TRANSLATE_SAMPLE;
    const double indirect_ms = sk_perf_ms(d_indirect_ticks) * SK_PERF_INDIRECT_SAMPLE;
    const double ring_ms = d_ring_samples && sk_perf_ticks_freq ? (double)d_ring_ticks * 1000.0 / (double)sk_perf_ticks_freq / (double)d_ring_samples * (double)d_ring_calls : 0.0;
    const double present_ms_avg = present_duration_samples ? sk_perf_ms(present_duration_ticks) / (double)present_duration_samples : 0.0;
    const double present_ms_max = sk_perf_ms(present_duration_max_ticks);

    char line[1536];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "perf interval_ms=%llu frames=%llu draw=%llu dispatch=%llu list_calls=%llu list_ext_calls=%llu list_putter_nonzero=%llu "
        "indirect=%llu indirect_max_cmds_total=%llu indirect_ms=%.3f "
        "view_cbv=%llu view_srv=%llu view_uav=%llu view_rtv=%llu view_dsv=%llu view_copy=%llu view_placed=%llu caller_drops=%llu "
        "translate=%llu translate_ns_per_call=%.1f translate_ms=%.3f "
        "ring_tables=%llu ring_descs=%llu ring_skipped=%llu ring_ms=%.3f "
        "arena_guard=%d arena_checked=%llu arena_unseen_pages=%llu arena_pages=%llu emit_us_prev=%.1f "
        "bvh_calls=%llu bvh_descs=%llu bvh_kind=%llu/%llu/%llu/%llu/%llu/%llu/%llu "
        "present=%llu ok=%llu fail=%llu present_ms_avg=%.4f present_ms_max=%.4f frame_stats=%llu ok=%llu",
        (unsigned long long)elapsed_ms, (unsigned long long)d_frames,
        (unsigned long long)d_draws, (unsigned long long)d_dispatches, (unsigned long long)d_list_calls,
        (unsigned long long)d_list_ext_calls, (unsigned long long)d_list_putter,
        (unsigned long long)d_indirect, (unsigned long long)totals.indirect_max_commands, indirect_ms,
        (unsigned long long)d_view[SK_PERF_VIEW_CBV], (unsigned long long)d_view[SK_PERF_VIEW_SRV],
        (unsigned long long)d_view[SK_PERF_VIEW_UAV], (unsigned long long)d_view[SK_PERF_VIEW_RTV],
        (unsigned long long)d_view[SK_PERF_VIEW_DSV], (unsigned long long)d_view[SK_PERF_VIEW_COPY],
        (unsigned long long)d_view[SK_PERF_VIEW_PLACED], (unsigned long long)d_caller_drops,
        (unsigned long long)d_translate_calls, translate_ns, translate_ms,
        (unsigned long long)d_ring_tables, (unsigned long long)d_ring_descs, (unsigned long long)d_ring_skipped, ring_ms,
        sk_perf_arena_on, (unsigned long long)arena_checked, (unsigned long long)arena_changed, (unsigned long long)arena_pages,
        sk_perf_ms(sk_perf_last_emit_ticks) * 1000.0,
        (unsigned long long)d_bvh_calls, (unsigned long long)d_bvh_descs,
        (unsigned long long)d_bvh_kind[SK_PERF_BVH_BUILD], (unsigned long long)d_bvh_kind[SK_PERF_BVH_BUILD_CANONICAL],
        (unsigned long long)d_bvh_kind[SK_PERF_BVH_BUILD_BATCHED], (unsigned long long)d_bvh_kind[SK_PERF_BVH_BUILD_BATCHED2],
        (unsigned long long)d_bvh_kind[SK_PERF_BVH_COPY], (unsigned long long)d_bvh_kind[SK_PERF_BVH_REHYDRATE],
        (unsigned long long)d_bvh_kind[SK_PERF_BVH_REHYDRATE_BATCHED],
        (unsigned long long)d_present_calls, (unsigned long long)d_present_ok, (unsigned long long)d_present_fail,
        present_ms_avg, present_ms_max,
        (unsigned long long)d_frame_stats_calls, (unsigned long long)d_frame_stats_ok);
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
        sk_perf_emit_line(line);
    }
    sk_perf_last_frames = frames;
    sk_perf_last_translate_calls = totals.translate_calls;
    sk_perf_last_translate_ticks = totals.translate_ticks;
    sk_perf_last_translate_sampled = totals.translate_sampled;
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
    for (int b = 0; b < SK_PERF_BVH_SLOTS; ++b)
        sk_perf_last_bvh_kind[b] = totals.bvh_kind[b];
    sk_perf_last_present_calls = totals.present_calls;
    sk_perf_last_present_ok = totals.present_ok;
    sk_perf_last_present_fail = totals.present_fail;
    sk_perf_last_frame_stats_calls = totals.frame_stats_calls;
    sk_perf_last_frame_stats_ok = totals.frame_stats_ok;
    sk_perf_last_ring_skipped = ring_skipped;
    sk_perf_last_ring_calls = ring_calls;
    sk_perf_last_ring_samples = ring_samples;
    sk_perf_last_caller_drops = totals.caller_drops;
    LARGE_INTEGER emit_end;
    QueryPerformanceCounter(&emit_end);
    sk_perf_last_emit_ticks = (uint64_t)(emit_end.QuadPart - now.QuadPart);
    InterlockedExchange(&sk_perf_emit_emitting, 0);
}

#endif
