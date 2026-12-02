#define SK_RING_LOG(msg) sk_xbox_log(msg)
#include "ring_hook.inc"
#include "ring_mirror.inc"

static sk_ring_hook sk_ring_gfx_hook;
static sk_ring_hook sk_ring_compute_hook;
static sk_ring_mirror sk_ring_mirror_state;
static volatile LONG sk_ring_ready;
static volatile LONG sk_ring_stats_ready;
static LONG sk_ring_stats_on;
static volatile LONG sk_ring_mirror_tables;
static volatile LONG sk_ring_mirror_descriptors;
static volatile LONG sk_ring_mirror_skipped;
static volatile LONG sk_ring_mirror_foreign;
static volatile LONG sk_ring_calls;
static volatile LONG sk_ring_records;
static volatile LONG sk_ring_table_calls;
static volatile LONG sk_ring_table_hits;
static volatile LONG sk_ring_min_slot = 0x7fffffffL;
static volatile LONG sk_ring_max_slot;
static volatile LONG64 sk_ring_ticks;
static volatile LONG64 sk_ring_samples;

static bool sk_ring_env_enabled(const char* name)
{
    const DWORD n = GetEnvironmentVariableA(name, nullptr, 0);
    if (!n)
        return true;
    char value[8];
    if (GetEnvironmentVariableA(name, value, sizeof(value)) == 0)
        return true;
    return value[0] != '0';
}

static bool sk_ring_stats_enabled(void)
{
    if (__atomic_load_n(&sk_ring_stats_ready, __ATOMIC_ACQUIRE))
        return sk_ring_stats_on != 0;
    sk_ring_stats_on = sk_ring_env_enabled("SK_RING_STATS") ? 1 : 0;
    __atomic_store_n(&sk_ring_stats_ready, 1, __ATOMIC_RELEASE);
    return sk_ring_stats_on != 0;
}

static void sk_ring_note_extent(uint32_t slot)
{
    LONG value = __atomic_load_n(&sk_ring_min_slot, __ATOMIC_RELAXED);
    while (static_cast<uint32_t>(value) > slot)
    {
        if (InterlockedCompareExchange(&sk_ring_min_slot, static_cast<LONG>(slot), value) == value)
            break;
        value = __atomic_load_n(&sk_ring_min_slot, __ATOMIC_RELAXED);
    }
    value = __atomic_load_n(&sk_ring_max_slot, __ATOMIC_RELAXED);
    while (static_cast<uint32_t>(value) < slot)
    {
        if (InterlockedCompareExchange(&sk_ring_max_slot, static_cast<LONG>(slot), value) == value)
            break;
        value = __atomic_load_n(&sk_ring_max_slot, __ATOMIC_RELAXED);
    }
}

static void sk_ring_log_ready(const sk_descriptor_span* span)
{
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "ring mirror: bound heap gpu0=0x%llx cpu0=0x%llx descriptors=%llu window_slots=%d base_slot=%u", (unsigned long long)span->pc_gpu0,
        (unsigned long long)span->pc_cpu0, (unsigned long long)((span->arena_end - span->arena_base) / SK_RING_PC_BYTES),
        (int)SK_RING_WINDOW_SLOTS, (unsigned)sk_ring_mirror_state.base_slot);
    if (n > 0)
        sk_xbox_log(line);
}

static bool sk_ring_mirror_setup(const sk_descriptor_span* span, uint32_t first_slot)
{
    const LONG state = __atomic_load_n(&sk_ring_ready, __ATOMIC_ACQUIRE);
    if (state == 1)
        return sk_ring_mirror_state.heap_gpu0 == span->pc_gpu0;
    if (InterlockedCompareExchange(&sk_ring_ready, 2, 0) != 0)
        return __atomic_load_n(&sk_ring_ready, __ATOMIC_ACQUIRE) == 1;
    if (!sk_ring_pc_device)
    {
        static volatile LONG logged_no_device;
        if (!InterlockedExchange(&logged_no_device, 1))
            sk_xbox_log("ring mirror: no PC device was seen before the first fill, not mirrored");
        InterlockedExchange(&sk_ring_ready, 0);
        return false;
    }
    const uint64_t count = (span->arena_end - span->arena_base) / SK_RING_PC_BYTES;
    const uint32_t base = first_slot > SK_RING_WINDOW_SLOTS / 2u ? first_slot - SK_RING_WINDOW_SLOTS / 2u : 0u;
    sk_ring_mirror_bind(&sk_ring_mirror_state, span->pc_gpu0, span->pc_cpu0, count, base, span->arena_base);
    __atomic_store_n(&sk_ring_ready, 1, __ATOMIC_RELEASE);
    sk_ring_log_ready(span);
    return true;
}

bool sk_ring_table_handle(uint64_t handle, uint64_t* translated)
{
    if (!translated)
        return false;
    if (sk_ring_mirror_translate(&sk_ring_mirror_state, handle, translated))
    {
        if (sk_ring_stats_enabled())
            InterlockedIncrement(&sk_ring_table_hits);
        return true;
    }
    if (sk_ring_stats_enabled())
        InterlockedIncrement(&sk_ring_table_calls);
    return false;
}

struct sk_ring_probe_context
{
    uint64_t handle_base;
    uint64_t descriptor_count;
    const sk_descriptor_span* span;
    const uint8_t* dest;
    uint32_t section_counts[3];
    uint32_t logged;
    uint32_t records;
    uint32_t bad_source;
    uint32_t min_slot;
    uint32_t max_slot;
    uint32_t out_of_window;
};

static void sk_ring_probe_tally(uint32_t section, uint32_t cursor, uint32_t entry, uint32_t offset, uint64_t source, void* raw)
{
    (void)cursor;
    (void)entry;
    (void)offset;
    (void)source;
    sk_ring_probe_context* c = static_cast<sk_ring_probe_context*>(raw);
    if (section < 3)
        c->section_counts[section] += 1;
    ++c->records;
}

static void sk_ring_probe_fill(uint32_t section, uint32_t cursor, uint32_t entry, uint32_t offset, uint64_t source, void* raw)
{
    (void)cursor;
    (void)entry;
    sk_ring_probe_context* c = static_cast<sk_ring_probe_context*>(raw);
    if (section < 3)
        c->section_counts[section] += 1;
    const uint64_t slot = (c->handle_base + offset - c->span->pc_gpu0) / SK_RING_SLOT_BYTES;
    if (static_cast<uint32_t>(slot) > c->max_slot)
        c->max_slot = static_cast<uint32_t>(slot);
    const uint32_t window_slot = sk_ring_mirror_window(&sk_ring_mirror_state, static_cast<uint32_t>(slot));
    if (source < c->span->arena_base || source + SK_RING_PC_BYTES > c->span->arena_end
        || slot >= c->descriptor_count * 2 || window_slot >= SK_RING_WINDOW_SLOTS)
    {
        ++c->bad_source;
        if (window_slot >= SK_RING_WINDOW_SLOTS)
            ++c->out_of_window;
        return;
    }
    memcpy(reinterpret_cast<void*>(c->span->pc_cpu0 + (c->descriptor_count + window_slot) * SK_RING_PC_BYTES),
        reinterpret_cast<const void*>(source), SK_RING_PC_BYTES);
    ++c->records;
}

static void sk_ring_perf_end(bool timed, LARGE_INTEGER start)
{
    if (!timed)
        return;
    LARGE_INTEGER end;
    QueryPerformanceCounter(&end);
    InterlockedAdd64(&sk_ring_ticks, end.QuadPart - start.QuadPart);
    InterlockedIncrement64(&sk_ring_samples);
}

static void sk_ring_after_fill(sk_ring_hook* hook, const char* name, void* base, void* table, void* dest)
{
    reinterpret_cast<void(*)(void*, void*, void*)>(hook->trampoline)(base, table, dest);
    const LONG call = InterlockedIncrement(&sk_ring_calls);
    const bool perf_timed = sk_perf_enabled() && ((call & (SK_PERF_RING_SAMPLE - 1)) == 0);
    LARGE_INTEGER perf_start;
    if (perf_timed)
        QueryPerformanceCounter(&perf_start);
    const bool verbose = call <= 3;
    sk_ring_probe_context context;
    memset(&context, 0, sizeof(context));
    context.dest = static_cast<const uint8_t*>(dest);
    context.logged = verbose ? 0 : 5;
    const sk_descriptor_span* span = sk_descriptor_lookup_span_of(&sk_descriptor_map, reinterpret_cast<uint64_t>(dest));
    if (!span)
    {
        sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_tally, &context);
        sk_ring_perf_end(perf_timed, perf_start);
        return;
    }
    context.span = span;
    context.descriptor_count = (span->arena_end - span->arena_base) / SK_RING_PC_BYTES;
    context.handle_base = span->pc_gpu0 + (reinterpret_cast<uint64_t>(dest) - span->arena_base);
    const uint32_t first_slot = static_cast<uint32_t>((context.handle_base - span->pc_gpu0) / SK_RING_SLOT_BYTES);
    context.min_slot = first_slot;
    context.max_slot = first_slot;
    if (!sk_ring_mirror_setup(span, first_slot))
    {
        sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_tally, &context);
        sk_ring_perf_end(perf_timed, perf_start);
        return;
    }
    const uint32_t records = sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_fill, &context);
    if (context.records || context.bad_source)
        sk_ring_note_extent(context.max_slot);
    const bool writable = records > 0 && context.records == records && context.bad_source == 0 && context.out_of_window == 0;
    if (writable)
    {
        sk_ring_mirror_mark_range(&sk_ring_mirror_state,
            sk_ring_mirror_window(&sk_ring_mirror_state, context.min_slot),
            sk_ring_mirror_window(&sk_ring_mirror_state, context.max_slot));
        if (sk_ring_stats_enabled())
        {
            InterlockedAdd(&sk_ring_mirror_descriptors, (LONG)records);
            InterlockedIncrement(&sk_ring_mirror_tables);
        }
    }
    else
    {
        sk_ring_mirror_clear_range(&sk_ring_mirror_state,
                sk_ring_mirror_window(&sk_ring_mirror_state, context.min_slot),
                sk_ring_mirror_window(&sk_ring_mirror_state, context.max_slot));
        if (sk_ring_stats_enabled())
            InterlockedAdd(&sk_ring_mirror_skipped, (LONG)records);
    }
    InterlockedAdd(&sk_ring_records, (LONG)records);
    sk_ring_perf_end(perf_timed, perf_start);
    if (verbose || (call & 0xFFF) == 0)
    {
        char line[280];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "ring fill %s: call=%ld dest=0x%llx counts=%u/%u/%u records=%u handle=0x%llx mirrored=%u extent=%lu..%lu tables=%ld descriptors=%ld skipped=%ld", name, call,
            (unsigned long long)reinterpret_cast<uint64_t>(dest), context.section_counts[0], context.section_counts[1],
            context.section_counts[2], records, (unsigned long long)context.handle_base, writable ? 1 : 0,
            (unsigned long)__atomic_load_n(&sk_ring_min_slot, __ATOMIC_RELAXED),
            (unsigned long)__atomic_load_n(&sk_ring_max_slot, __ATOMIC_RELAXED),
            (long)InterlockedCompareExchange(&sk_ring_mirror_tables, 0, 0),
            (long)InterlockedCompareExchange(&sk_ring_mirror_descriptors, 0, 0),
            (long)InterlockedCompareExchange(&sk_ring_mirror_skipped, 0, 0));
        if (n > 0)
            sk_xbox_log(line);
    }
}

static void sk_ring_filler_gfx(void* base, void* table, void* dest)
{
    sk_ring_after_fill(&sk_ring_gfx_hook, "graphics", base, table, dest);
}

static void sk_ring_filler_compute(void* base, void* table, void* dest)
{
    sk_ring_after_fill(&sk_ring_compute_hook, "compute", base, table, dest);
}

extern "C" void sk_ring_install(void)
{
    static volatile LONG once;
    if (InterlockedCompareExchange(&once, 1, 0) != 0)
        return;
    if (!sk_ring_env_enabled("SK_RING"))
    {
        sk_xbox_log("ring hook: SK_RING=0, the two ring fillers are not patched");
        return;
    }
    const uint64_t image = reinterpret_cast<uint64_t>(GetModuleHandleA(nullptr));
    const sk_ring_target gfx = { 0x4d9efc0u, 0x12780u, 0x4d9efd0u };
    const sk_ring_target compute = { 0x4eec8d0u, 0x12300u, 0x4eec8e0u };
    if (!sk_ring_image_covers(image, gfx.rva_entry) || !sk_ring_image_covers(image, compute.rva_entry))
    {
        sk_xbox_log("ring hook: the host module is not the game exe, the ring fillers are not patched");
        return;
    }
    const bool gfx_ok = sk_ring_hook_install(image, &gfx, reinterpret_cast<void*>(&sk_ring_filler_gfx), &sk_ring_gfx_hook);
    const bool compute_ok = sk_ring_hook_install(image, &compute, reinterpret_cast<void*>(&sk_ring_filler_compute), &sk_ring_compute_hook);
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ring hook: image=0x%llx graphics=%d compute=%d trampolines=0x%llx/0x%llx",
        (unsigned long long)image, gfx_ok ? 1 : 0, compute_ok ? 1 : 0,
        (unsigned long long)reinterpret_cast<uint64_t>(sk_ring_gfx_hook.trampoline),
        (unsigned long long)reinterpret_cast<uint64_t>(sk_ring_compute_hook.trampoline));
    if (n > 0)
        sk_xbox_log(line);
}
