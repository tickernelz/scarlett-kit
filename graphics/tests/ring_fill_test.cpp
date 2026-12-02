#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include "../xbox_side/descriptor_lookup.h"
#include "../xbox_side/ring_mirror.inc"

static int sk_failures;
static int sk_log_lines;

void sk_xbox_log(const char* line)
{
    printf("RF: log %s\n", line);
    ++sk_log_lines;
}

typedef void* sk_pc_object;
struct sk_descriptor_span;
typedef void* sk_pc_api;

static sk_descriptor_lookup sk_descriptor_map;
static sk_pc_object* sk_ring_pc_device;
static volatile LONG sk_ring_pc_device_set;

#include "../xbox_side/ring_probe.inc"

#define CHECK(cond) do { if (!(cond)) { printf("RF: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("RF: ok %s\n", #cond); } while (0)

enum
{
    SK_HEAP_DESCRIPTORS = 131072,
    SK_VIEW_TABLE_WORDS = 4096,
    SK_TABLE_BYTES = 4096
};

static uint64_t sk_arena;
static const uint64_t sk_gpu0 = 0x300000000ull;
static uint8_t* sk_heap;
static uint8_t* sk_arena_bytes;

static void sk_noop(void*, void*, void*) {}

static void sk_fill_desc(uint8_t* desc, uint32_t sequence)
{
    for (uint32_t i = 0; i < 64; i += 8)
        memcpy(desc + i, &sequence, 4);
}

static bool sk_desc_equals(const uint8_t* desc, uint32_t sequence)
{
    for (uint32_t i = 0; i < 64; i += 8)
    {
        uint32_t word = 0;
        memcpy(&word, desc + i, 4);
        if (word != sequence)
            return false;
    }
    return true;
}

struct sk_view
{
    uint8_t record[0x40];
};

struct sk_stage
{
    uint8_t* ring_base;
    uint8_t* table_bytes;
    sk_view* views;
};

static sk_stage sk_main_stage;

static void sk_set_source(sk_stage* s, uint32_t section, uint32_t index, uint64_t source)
{
    static const uint32_t offsets[3] = { 0x40, 0x39c0, 0x540 };
    static const uint32_t fields[3] = { 0x18, 0x18, 0x38 };
    uint64_t* views = reinterpret_cast<uint64_t*>(s->ring_base + offsets[section]);
    views[index] = reinterpret_cast<uint64_t>(&s->views[index]);
    memcpy(&s->views[index].record[fields[section]], &source, 8);
}

static uint64_t sk_source_at(uint32_t descriptor, uint32_t sequence)
{
    sk_fill_desc(sk_arena_bytes + (size_t)descriptor * SK_RING_PC_BYTES, sequence);
    return reinterpret_cast<uint64_t>(sk_arena_bytes) + descriptor * SK_RING_PC_BYTES;
}

static void sk_run_table(sk_stage* s, uint32_t section, uint32_t index, uint32_t ring_slot, uint64_t source, uint32_t entries, uint32_t first_offset_slots)
{
    static const uint32_t counts[3] = { 0x0b, 0x0d, 0x0f };
    memset(s->table_bytes, 0, SK_TABLE_BYTES);
    uint32_t* slots = reinterpret_cast<uint32_t*>(s->table_bytes + 0x18);
    for (uint32_t i = 0; i < entries; ++i)
        slots[i] = (index + i) | (((first_offset_slots + i) * SK_RING_SLOT_BYTES) << 11);
    s->table_bytes[counts[section]] = static_cast<uint8_t>(entries);
    for (uint32_t i = 0; i < entries; ++i)
        sk_set_source(s, section, index + i, source);
    sk_ring_hook hook;
    memset(&hook, 0, sizeof(hook));
    hook.trampoline = reinterpret_cast<void*>(&sk_noop);
    hook.installed = true;
    sk_ring_after_fill(&hook, "graphics", s->ring_base, s->table_bytes,
        reinterpret_cast<void*>(sk_arena + ring_slot * SK_RING_SLOT_BYTES));
}

static bool sk_stage_init(sk_stage* s)
{
    s->ring_base = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    s->table_bytes = static_cast<uint8_t*>(VirtualAlloc(nullptr, SK_TABLE_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    s->views = static_cast<sk_view*>(VirtualAlloc(nullptr, SK_VIEW_TABLE_WORDS * sizeof(sk_view), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!s->ring_base || !s->table_bytes || !s->views)
        return false;
    memset(s->views, 0, SK_VIEW_TABLE_WORDS * sizeof(sk_view));
    return true;
}

static DWORD WINAPI sk_thread(void* raw)
{
    uint32_t which = (uint32_t)(size_t)raw;
    sk_stage s;
    memset(&s, 0, sizeof(s));
    if (!sk_stage_init(&s))
        return 0;
    for (int i = 0; i < 2000; ++i)
    {
        if (which == 0)
            sk_run_table(&s, 0, 10, 100, sk_source_at(40, 0xAA), 2, 0);
        else
            sk_run_table(&s, 0, 20, 131172, sk_source_at(41, 0xBB), 2, 0);
    }
    return 0;
}

struct sk_bench_arg
{
    uint32_t threads;
    uint32_t tables;
};

static DWORD WINAPI sk_bench_thread(void* raw)
{
    sk_bench_arg* a = static_cast<sk_bench_arg*>(raw);
    const uint32_t which = a->tables & 0xffffu;
    const uint32_t tables = a->tables >> 16;
    sk_stage s;
    memset(&s, 0, sizeof(s));
    if (!sk_stage_init(&s))
        return 0;
    const uint32_t base = which * 16000;
    sk_ring_hook hook;
    memset(&hook, 0, sizeof(hook));
    hook.trampoline = reinterpret_cast<void*>(&sk_noop);
    hook.installed = true;
    static const uint32_t counts[3] = { 0x0b, 0x0d, 0x0f };
    uint32_t* slots = reinterpret_cast<uint32_t*>(s.table_bytes + 0x18);
    for (uint32_t i = 0; i < 10; ++i)
    {
        slots[i] = (10 + i) | ((i * SK_RING_SLOT_BYTES) << 11);
        sk_set_source(&s, 0, 10 + i, sk_source_at(40, 0xAA));
    }
    s.table_bytes[counts[0]] = 10;
    for (uint32_t t = 0; t < tables; ++t)
    {
        sk_ring_after_fill(&hook, "graphics", s.ring_base, s.table_bytes,
            reinterpret_cast<void*>(sk_arena + (base + t * 10) * SK_RING_SLOT_BYTES));
        uint64_t out = 0;
        sk_ring_table_handle(sk_gpu0 + (base + t * 10) * SK_RING_SLOT_BYTES, &out);
    }
    return 0;
}

static double sk_now_us(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000000.0 / (double)f.QuadPart;
}

static void sk_run_bench(uint32_t threads, uint32_t total_tables)
{
    sk_bench_arg args[8];
    HANDLE handles[8] = {};
    const double start = sk_now_us();
    for (uint32_t w = 0; w < threads; ++w)
    {
        args[w].threads = threads;
        args[w].tables = ((total_tables / threads) << 16) | w;
        handles[w] = CreateThread(nullptr, 0, sk_bench_thread, &args[w], 0, nullptr);
    }
    WaitForMultipleObjects(threads, handles, TRUE, INFINITE);
    for (uint32_t w = 0; w < threads; ++w) CloseHandle(handles[w]);
    const double elapsed = sk_now_us() - start;
    printf("RF: bench threads=%u tables=%u elapsed_ms=%.2f us_per_table=%.3f\n", threads, total_tables, elapsed / 1000.0, elapsed / total_tables);
}

int main(int argc, char** argv)
{
    const bool bench = argc > 1 && strcmp(argv[1], "--bench") == 0;
    const bool window_case = argc > 1 && strcmp(argv[1], "--window") == 0;
    sk_heap = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)(SK_HEAP_DESCRIPTORS + SK_RING_WINDOW_SLOTS) * SK_RING_PC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    sk_arena_bytes = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)SK_HEAP_DESCRIPTORS * SK_RING_PC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (sk_heap && sk_arena_bytes)
        sk_arena = reinterpret_cast<uint64_t>(sk_arena_bytes);
    if (!sk_heap || !sk_arena_bytes)
        return 2;
    if (!sk_heap || !sk_stage_init(&sk_main_stage))
        return 2;

    sk_descriptor_span span;
    memset(&span, 0, sizeof(span));
    span.arena_base = sk_arena;
    span.arena_end = sk_arena + (uint64_t)SK_HEAP_DESCRIPTORS * SK_RING_PC_BYTES;
    span.pc_cpu0 = reinterpret_cast<uint64_t>(sk_heap);
    span.pc_gpu0 = sk_gpu0;
    sk_descriptor_lookup_publish(&sk_descriptor_map, &span, 1);
    sk_ring_pc_device = reinterpret_cast<sk_pc_object*>(0xdeadbeefull);

    if (window_case)
    {
        const uint32_t near_boundary = SK_RING_WINDOW_SLOTS - 22;
        sk_run_table(&sk_main_stage, 0, 10, near_boundary, sk_source_at(40, 0xAA), 30, 0);
        uint64_t boundary_out = 0;
        CHECK(sk_ring_table_handle(sk_gpu0 + near_boundary * SK_RING_SLOT_BYTES, &boundary_out));
        CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + near_boundary - sk_ring_mirror_state.base_slot + 29) * SK_RING_PC_BYTES, 0xAA));
        printf("RF: failures=%d log_lines=%d\n", sk_failures, sk_log_lines);
        return sk_failures ? 1 : 0;
    }

    sk_run_table(&sk_main_stage, 0, 10, 100, sk_source_at(40, 0xAA), 2, 0);
    uint64_t out = 0;
    CHECK(sk_ring_table_handle(sk_gpu0 + 100 * SK_RING_SLOT_BYTES, &out));
    CHECK((out - sk_gpu0) / SK_RING_PC_BYTES == SK_HEAP_DESCRIPTORS + 100);
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 100) * SK_RING_PC_BYTES, 0xAA));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 101) * SK_RING_PC_BYTES, 0xAA));

    sk_run_table(&sk_main_stage, 0, 20, 131172, sk_source_at(41, 0xBB), 2, 0);
    CHECK(!sk_ring_table_handle(sk_gpu0 + 131172 * SK_RING_SLOT_BYTES, &out));

    CHECK(sk_ring_table_handle(sk_gpu0 + 100 * SK_RING_SLOT_BYTES, &out));
    CHECK(sk_ring_mirror_marked(&sk_ring_mirror_state, 100));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 100) * SK_RING_PC_BYTES, 0xAA));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 101) * SK_RING_PC_BYTES, 0xAA));

    sk_run_table(&sk_main_stage, 0, 30, 100, 0x927c901ull, 2, 0);
    CHECK(!sk_ring_table_handle(sk_gpu0 + 100 * SK_RING_SLOT_BYTES, &out));

    sk_run_table(&sk_main_stage, 0, 40, 500, sk_source_at(40, 0xAA), 2, 1);
    CHECK(sk_ring_table_handle(sk_gpu0 + 500 * SK_RING_SLOT_BYTES, &out));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 501) * SK_RING_PC_BYTES, 0xAA));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 502) * SK_RING_PC_BYTES, 0xAA));

    sk_run_table(&sk_main_stage, 0, 50, 500, 0x927c901ull, 2, 1);
    CHECK(!sk_ring_table_handle(sk_gpu0 + 500 * SK_RING_SLOT_BYTES, &out));
    CHECK(!sk_ring_mirror_marked(&sk_ring_mirror_state, 500));
    CHECK(!sk_ring_mirror_marked(&sk_ring_mirror_state, 501));
    CHECK(!sk_ring_mirror_marked(&sk_ring_mirror_state, 502));

    sk_run_table(&sk_main_stage, 0, 60, 900, sk_source_at(40, 0xAA), 2, 1);
    CHECK(sk_ring_table_handle(sk_gpu0 + 900 * SK_RING_SLOT_BYTES, &out));
    CHECK(sk_ring_mirror_marked(&sk_ring_mirror_state, 900));
    CHECK(sk_ring_mirror_marked(&sk_ring_mirror_state, 901));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 901) * SK_RING_PC_BYTES, 0xAA));

    sk_run_table(&sk_main_stage, 0, 65, 700, sk_source_at(41, 0xBB), 2, 0);
    CHECK(sk_ring_table_handle(sk_gpu0 + 700 * SK_RING_SLOT_BYTES, &out));
    CHECK(sk_ring_mirror_marked(&sk_ring_mirror_state, 700));
    sk_run_table(&sk_main_stage, 0, 70, 700, sk_source_at(40, 0xAA), 0, 0);
    CHECK(!sk_ring_table_handle(sk_gpu0 + 700 * SK_RING_SLOT_BYTES, &out));
    CHECK(!sk_ring_mirror_marked(&sk_ring_mirror_state, 700));

    HANDLE a = CreateThread(nullptr, 0, sk_thread, (void*)(size_t)0, 0, nullptr);
    HANDLE b = CreateThread(nullptr, 0, sk_thread, (void*)(size_t)1, 0, nullptr);
    HANDLE list[2] = {a, b};
    WaitForMultipleObjects(2, list, TRUE, INFINITE);
    CloseHandle(a);
    CloseHandle(b);
    CHECK(sk_ring_table_handle(sk_gpu0 + 100 * SK_RING_SLOT_BYTES, &out));
    CHECK(sk_desc_equals(sk_heap + (size_t)(SK_HEAP_DESCRIPTORS + 100) * SK_RING_PC_BYTES, 0xAA));

    if (bench)
    {
        sk_run_bench(1, 5700);
        sk_run_bench(4, 5700);
        sk_run_bench(8, 5700);
    }

    printf("RF: failures=%d log_lines=%d\n", sk_failures, sk_log_lines);
    return sk_failures ? 1 : 0;
}
