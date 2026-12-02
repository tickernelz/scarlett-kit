#define SK_RING_LOG(msg) sk_xbox_log(msg)
#include "ring_hook.inc"
#include "ring_mirror.inc"

enum
{
    SK_RING_HEAP_TYPE_CBV_SRV_UAV = 0,
    SK_RING_HEAP_FLAG_SHADER_VISIBLE = 1
};

static sk_ring_hook sk_ring_gfx_hook;
static sk_ring_hook sk_ring_compute_hook;
static sk_ring_mirror sk_ring_mirror_state;
static volatile LONG sk_ring_ready;
static volatile LONG sk_ring_mirror_tables;
static volatile LONG sk_ring_mirror_descriptors;
static volatile LONG sk_ring_mirror_skipped;
static volatile LONG sk_ring_mirror_foreign;
static volatile LONG sk_ring_mirror_logged;
static volatile LONG sk_ring_calls;
static volatile LONG sk_ring_records;
static volatile LONG sk_ring_table_calls;
static volatile LONG sk_ring_table_hits;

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

static void sk_ring_log_ready(const sk_descriptor_span* span)
{
    if (InterlockedCompareExchange(&sk_ring_mirror_logged, 1, 0) != 0)
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "ring mirror: bound heap gpu0=0x%llx cpu0=0x%llx descriptors=%llu window_slots=%d origin=0x%llx", (unsigned long long)span->pc_gpu0,
        (unsigned long long)span->pc_cpu0, (unsigned long long)((span->arena_end - span->arena_base) / SK_RING_PC_BYTES),
        (int)SK_RING_WINDOW_SLOTS, (unsigned long long)span->pc_gpu0);
    if (n > 0)
        sk_xbox_log(line);
}

static bool sk_ring_mirror_setup(const sk_descriptor_span* span)
{
    if (InterlockedCompareExchange(&sk_ring_ready, 1, 0) != 0)
        return sk_ring_mirror_state.heap_gpu0 == span->pc_gpu0;
    if (!sk_ring_pc_device)
    {
        sk_xbox_log("ring mirror: no PC device was seen before the first fill, not mirrored");
        return false;
    }
    const uint64_t count = (span->arena_end - span->arena_base) / SK_RING_PC_BYTES;
    sk_ring_mirror_init(&sk_ring_mirror_state);
    sk_ring_mirror_bind(&sk_ring_mirror_state, span->pc_gpu0, span->pc_cpu0, count);
    sk_ring_log_ready(span);
    return true;
}

bool sk_ring_table_handle(uint64_t handle, uint64_t* translated)
{
    if (!translated)
        return false;
    const LONG call = InterlockedIncrement(&sk_ring_table_calls);
    if (sk_ring_mirror_translate(&sk_ring_mirror_state, handle, translated))
    {
        InterlockedIncrement(&sk_ring_table_hits);
        return true;
    }
    if ((call & 0x3FFF) == 0)
    {
        char line[224];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ring table: calls=%ld hits=%ld tables=%ld descriptors=%ld skipped=%ld",
            call, InterlockedCompareExchange(&sk_ring_table_hits, 0, 0), InterlockedCompareExchange(&sk_ring_mirror_tables, 0, 0),
            InterlockedCompareExchange(&sk_ring_mirror_descriptors, 0, 0), InterlockedCompareExchange(&sk_ring_mirror_skipped, 0, 0));
        if (n > 0)
            sk_xbox_log(line);
    }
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
};

static void sk_ring_probe_count(uint32_t section, uint32_t cursor, uint32_t entry, uint32_t offset, uint64_t source, void* raw)
{
    sk_ring_probe_context* c = static_cast<sk_ring_probe_context*>(raw);
    if (section < 3)
        c->section_counts[section] += 1;
    if (!sk_descriptor_lookup_span_of(&sk_descriptor_map, source))
    {
        ++c->bad_source;
        return;
    }
    const uint64_t handle = c->handle_base + offset;
    const uint64_t slot = (handle - c->span->pc_gpu0) / SK_RING_SLOT_BYTES;
    if (slot >= c->descriptor_count * 2)
    {
        ++c->bad_source;
        return;
    }
    if (!c->records)
    {
        c->min_slot = static_cast<uint32_t>(slot);
        c->max_slot = static_cast<uint32_t>(slot);
    }
    else
    {
        c->min_slot = slot < c->min_slot ? static_cast<uint32_t>(slot) : c->min_slot;
        c->max_slot = slot > c->max_slot ? static_cast<uint32_t>(slot) : c->max_slot;
    }
    ++c->records;
}

static void sk_ring_probe_write(uint32_t section, uint32_t cursor, uint32_t entry, uint32_t offset, uint64_t source, void* raw)
{
    sk_ring_probe_context* c = static_cast<sk_ring_probe_context*>(raw);
    const uint64_t handle = c->handle_base + offset;
    const uint64_t slot = (handle - c->span->pc_gpu0) / SK_RING_SLOT_BYTES;
    const uint32_t window_slot = static_cast<uint32_t>(slot - sk_ring_mirror_state.window_start);
    memcpy(reinterpret_cast<void*>(c->span->pc_cpu0 + (c->descriptor_count + window_slot) * SK_RING_PC_BYTES),
        reinterpret_cast<const void*>(source), SK_RING_PC_BYTES);
    sk_ring_mirror_mark(&sk_ring_mirror_state, window_slot);
}

static void sk_ring_after_fill(sk_ring_hook* hook, const char* name, void* base, void* table, void* dest)
{
    reinterpret_cast<void(*)(void*, void*, void*)>(hook->trampoline)(base, table, dest);
    const LONG call = InterlockedIncrement(&sk_ring_calls);
    const bool verbose = call <= 3;
    sk_ring_probe_context context;
    memset(&context, 0, sizeof(context));
    context.dest = static_cast<const uint8_t*>(dest);
    context.logged = verbose ? 0 : 5;
    const sk_descriptor_span* span = sk_descriptor_lookup_span_of(&sk_descriptor_map, reinterpret_cast<uint64_t>(dest));
    if (!span)
    {
        sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_count, &context);
        if ((call & 0xFFF) == 0)
        {
            char line[224];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ring fill %s: calls=%ld records=%ld skipped=%ld", name, call,
                InterlockedCompareExchange(&sk_ring_records, 0, 0), InterlockedCompareExchange(&sk_ring_mirror_skipped, 0, 0));
            if (n > 0)
                sk_xbox_log(line);
        }
        return;
    }
    context.span = span;
    if (!sk_ring_mirror_setup(span))
    {
        sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_count, &context);
        InterlockedAdd(&sk_ring_records, (LONG)context.records);
        InterlockedAdd(&sk_ring_mirror_skipped, (LONG)context.bad_source);
        return;
    }
    context.descriptor_count = (span->arena_end - span->arena_base) / SK_RING_PC_BYTES;
    context.handle_base = span->pc_gpu0 + (reinterpret_cast<uint64_t>(dest) - span->arena_base);
    const uint32_t records = sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_count, &context);
    const uint32_t window_start = context.records ? context.min_slot - context.min_slot % SK_RING_WINDOW_SLOTS : 0;
    const bool writable = context.records == records && context.bad_source == 0
        && (uint64_t)(context.max_slot - window_start) < SK_RING_WINDOW_SLOTS;
    if (writable)
    {
        sk_ring_mirror_state.window_start = window_start;
        InterlockedExchange(&sk_ring_mirror_state.window_ready, 1);
        sk_ring_walk(static_cast<const uint8_t*>(base), static_cast<const uint8_t*>(table), sk_ring_probe_write, &context);
        InterlockedAdd(&sk_ring_mirror_descriptors, (LONG)records);
        InterlockedIncrement(&sk_ring_mirror_tables);
    }
    else
    {
        InterlockedAdd(&sk_ring_mirror_skipped, (LONG)records);
        InterlockedAdd(&sk_ring_mirror_foreign, (LONG)(records - context.records));
        if ((call & 0x3FF) == 0)
        {
            char line[256];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "ring fill %s: call=%ld not mirrored records=%u valid=%u window=%u foreign=%ld", name, call, records,
                context.records, context.max_slot - window_start, InterlockedCompareExchange(&sk_ring_mirror_foreign, 0, 0));
            if (n > 0)
                sk_xbox_log(line);
        }
    }
    InterlockedAdd(&sk_ring_records, (LONG)records);
    if (verbose)
    {
        char line[256];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "ring fill %s: call=%ld dest=0x%llx counts=%u/%u/%u records=%u handle=0x%llx mirrored=%u", name, call,
            (unsigned long long)reinterpret_cast<uint64_t>(dest), context.section_counts[0], context.section_counts[1],
            context.section_counts[2], records, (unsigned long long)context.handle_base, writable ? 1 : 0);
        if (n > 0)
            sk_xbox_log(line);
    }
    else if ((call & 0xFFF) == 0)
    {
        char line[256];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ring fill %s: calls=%ld records=%ld skipped=%ld",
            name, call, InterlockedCompareExchange(&sk_ring_records, 0, 0), InterlockedCompareExchange(&sk_ring_mirror_skipped, 0, 0));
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
