#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../xbox_side/ring_mirror.inc"

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("RM: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("RM: ok %s\n", #cond); } while (0)

enum { SK_DESC_BYTES = 64, SK_SOURCE_COUNT = 4, SK_GAME_DESCRIPTORS = 131072, SK_MIRROR_SLOTS = 1 << 18 };

static const uint64_t sk_arena = 0x7fff0000ull;
static const uint64_t sk_pc_cpu0 = 0x7f1430ebf040ull;
static const uint64_t sk_pc_gpu0 = 0x300000000ull;

struct sk_worker_arg
{
    sk_ring_mirror* m;
    uint64_t gpu0;
    uint64_t cpu0;
    uint64_t count;
    uint32_t* offsets;
    uint8_t* sources;
    uint32_t count_sources;
    uint32_t rounds;
};

static void sk_fill_slot(uint8_t* slot, uint32_t sequence)
{
    for (uint32_t i = 0; i < SK_DESC_BYTES; i += 8)
        memcpy(slot + i, &sequence, 4);
}

static bool sk_slot_equals(const uint8_t* got, uint32_t sequence)
{
    for (uint32_t i = 0; i < SK_DESC_BYTES; i += 8)
    {
        uint32_t word = 0;
        memcpy(&word, got + i, 4);
        if (word != sequence)
            return false;
    }
    return true;
}

static bool sk_table_writable(sk_ring_mirror* m, const uint32_t* offsets, const uint8_t* sources, uint32_t count)
{
    if (!sources)
        return false;
    for (uint32_t i = 0; i < count; ++i)
    {
        const uint32_t slot = offsets[i] / SK_RING_SLOT_BYTES;
        if (slot >= SK_GAME_DESCRIPTORS * 2)
            return false;
        if (slot < m->base_slot || slot - m->base_slot >= SK_RING_WINDOW_SLOTS)
            return false;
    }
    return true;
}

static uint32_t sk_write_table(sk_ring_mirror* m, const uint32_t* offsets, const uint8_t* sources, uint32_t count)
{
    if (!sk_table_writable(m, offsets, sources, count))
    {
        if (count)
        {
            uint32_t min_slot = offsets[0] / SK_RING_SLOT_BYTES;
            uint32_t max_slot = min_slot;
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t slot = offsets[i] / SK_RING_SLOT_BYTES;
                if (slot < min_slot)
                    min_slot = slot;
                if (slot > max_slot)
                    max_slot = slot;
            }
            sk_ring_mirror_clear_range(m, min_slot - m->base_slot, max_slot - m->base_slot);
        }
        return 0;
    }
    for (uint32_t i = 0; i < count; ++i)
    {
        const uint32_t window_slot = offsets[i] / SK_RING_SLOT_BYTES - m->base_slot;
        memcpy(reinterpret_cast<void*>(m->heap_cpu0 + (m->heap_count + window_slot) * SK_RING_PC_BYTES), sources + i * SK_DESC_BYTES, SK_RING_PC_BYTES);
        sk_ring_mirror_mark(m, window_slot);
    }
    return count;
}

static double sk_now_us(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000000.0 / (double)f.QuadPart;
}

static int sk_bench(uint32_t descriptors)
{
    uint8_t* arena = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)descriptors * SK_DESC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    uint8_t* heap = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)(SK_GAME_DESCRIPTORS + SK_MIRROR_SLOTS) * SK_RING_PC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    uint8_t* offsets_buf = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)descriptors * sizeof(uint32_t), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!arena || !heap || !offsets_buf)
        return 2;
    uint32_t* offsets = reinterpret_cast<uint32_t*>(offsets_buf);
    for (uint32_t i = 0; i < descriptors; ++i)
    {
        offsets[i] = i * SK_RING_SLOT_BYTES;
        sk_fill_slot(arena + (size_t)i * SK_DESC_BYTES, i);
    }
    sk_ring_mirror m;
    sk_ring_mirror_bind(&m, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);

    const uint32_t rounds = 20;
    uint32_t written = 0;
    const double start = sk_now_us();
    for (uint32_t r = 0; r < rounds; ++r)
        written += sk_write_table(&m, offsets, arena, descriptors);
    const double elapsed = sk_now_us() - start;
    uint32_t hits = 0;
    uint64_t sink = 0;
    const double start_lookup = sk_now_us();
    for (uint32_t r = 0; r < rounds; ++r)
    {
        for (uint32_t i = 0; i < descriptors; ++i)
        {
            uint64_t out = 0;
            if (sk_ring_mirror_translate(&m, sk_pc_gpu0 + offsets[i], &out))
            {
                ++hits;
                sink += out;
            }
        }
    }
    const double elapsed_lookup = sk_now_us() - start_lookup;
    (void)sink;
    const uint32_t expected = descriptors * rounds;
    printf("RM: bench descriptors=%u rounds=%u write_us=%.1f ns_per_descriptor=%.2f lookup_ns=%.2f hits=%u written=%u\n",
        descriptors, rounds, elapsed, elapsed * 1000.0 / ((double)descriptors * rounds),
        elapsed_lookup * 1000.0 / ((double)descriptors * rounds), hits, written);
    if (written != expected || hits != expected)
    {
        printf("RM: FAIL bench incomplete written=%u hits=%u expected=%u\n", written, hits, expected);
        ++sk_failures;
    }
    return sk_failures ? 1 : 0;
}

static DWORD WINAPI sk_worker(void* raw)
{
    sk_worker_arg* a = static_cast<sk_worker_arg*>(raw);
    for (uint32_t r = 0; r < a->rounds; ++r)
        sk_write_table(a->m, a->offsets, a->sources, a->count_sources);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc > 2 && strcmp(argv[1], "--bench") == 0)
        return sk_bench((uint32_t)strtoul(argv[2], nullptr, 10));
    if (argc > 2 && strcmp(argv[1], "--benchmark") == 0)
    {
        static sk_ring_mirror m;
            sk_ring_mirror_bind(&m, sk_pc_gpu0, 0x100000000ull, SK_GAME_DESCRIPTORS, 0, sk_arena);
        const uint32_t n = (uint32_t)strtoul(argv[2], nullptr, 10);
        const double a0 = sk_now_us();
        for (uint32_t i = 0; i < n; ++i)
            sk_ring_mirror_mark(&m, i % SK_RING_WINDOW_SLOTS);
        const double a1 = sk_now_us();
        uint8_t* heap = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)(SK_GAME_DESCRIPTORS + SK_RING_WINDOW_SLOTS) * SK_RING_PC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        memset(heap, 0, (size_t)(SK_GAME_DESCRIPTORS + SK_RING_WINDOW_SLOTS) * SK_RING_PC_BYTES);
        const double b0 = sk_now_us();
        for (uint32_t i = 0; i < n; ++i)
            memcpy(heap + (size_t)(SK_GAME_DESCRIPTORS + i) * SK_RING_PC_BYTES, heap, SK_RING_PC_BYTES);
        const double b1 = sk_now_us();
        printf("RM: benchmark n=%u mark_us=%.1f memcpy_us=%.1f\n", n, a1 - a0, b1 - b0);
        return 0;
    }

    uint8_t* arena = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    uint8_t* heap = static_cast<uint8_t*>(VirtualAlloc(nullptr, (size_t)(SK_GAME_DESCRIPTORS + SK_RING_WINDOW_SLOTS) * SK_RING_PC_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!arena || !heap)
        return 2;
    uint8_t sources[SK_SOURCE_COUNT * SK_DESC_BYTES];
    for (uint32_t i = 0; i < SK_SOURCE_COUNT; ++i)
        sk_fill_slot(sources + i * SK_DESC_BYTES, 0x1000 + i);
    sk_ring_mirror m;
    sk_ring_mirror_bind(&m, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);

    const uint32_t ring_slot = 0x2000 / SK_RING_SLOT_BYTES;
    uint32_t handle_offsets[SK_SOURCE_COUNT] = { 0, SK_RING_SLOT_BYTES, 2 * SK_RING_SLOT_BYTES, 3 * SK_RING_SLOT_BYTES };
    for (uint32_t i = 0; i < SK_SOURCE_COUNT; ++i)
        handle_offsets[i] += static_cast<uint32_t>(0x2000);

    const uint32_t written = sk_write_table(&m, handle_offsets, sources, SK_SOURCE_COUNT);
    CHECK(written == SK_SOURCE_COUNT);
    for (uint32_t i = 0; i < SK_SOURCE_COUNT; ++i)
    {
        CHECK(sk_slot_equals(heap + (size_t)(SK_GAME_DESCRIPTORS + ring_slot + i) * SK_DESC_BYTES, 0x1000 + i));
        uint64_t out = 0;
        CHECK(sk_ring_mirror_translate(&m, sk_pc_gpu0 + handle_offsets[i], &out));
        CHECK(out == sk_pc_gpu0 + (SK_GAME_DESCRIPTORS + ring_slot + i) * SK_RING_PC_BYTES);
        CHECK((out - sk_pc_gpu0) / SK_RING_PC_BYTES == SK_GAME_DESCRIPTORS + ring_slot + i);
    }
    CHECK(m.base_slot == 0);

    uint64_t out = 0;
    CHECK(!sk_ring_mirror_translate(&m, sk_pc_gpu0 + 0x2000 + 4 * SK_RING_SLOT_BYTES, &out));
    CHECK(!sk_ring_mirror_translate(&m, sk_pc_gpu0 + 0x2000 - SK_RING_SLOT_BYTES, &out));
    CHECK(!sk_ring_mirror_translate(&m, sk_pc_gpu0 + 0x2000 + SK_RING_SLOT_BYTES / 2, &out));
    CHECK(!sk_ring_mirror_translate(&m, sk_pc_gpu0 + (SK_GAME_DESCRIPTORS + SK_RING_WINDOW_SLOTS) * SK_RING_PC_BYTES, &out));

    sk_ring_mirror unwritten;
    sk_ring_mirror_bind(&unwritten, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);
    CHECK(!sk_ring_mirror_translate(&unwritten, sk_pc_gpu0 + 0x2000, &out));

    uint8_t console_layout[SK_SOURCE_COUNT * SK_RING_SLOT_BYTES];
    memset(console_layout, 0, sizeof(console_layout));
    for (uint32_t i = 0; i < SK_SOURCE_COUNT; ++i)
        memcpy(console_layout + i * SK_RING_SLOT_BYTES, sources + i * SK_DESC_BYTES, SK_RING_SLOT_BYTES);
    CHECK(memcmp(console_layout, heap + (size_t)(SK_GAME_DESCRIPTORS + ring_slot) * SK_DESC_BYTES, sizeof(console_layout)) != 0);

    const uint32_t straddle_window = SK_RING_WINDOW_SLOTS;
    uint32_t straddle_offsets[2] = { straddle_window * SK_RING_SLOT_BYTES - SK_RING_SLOT_BYTES, straddle_window * SK_RING_SLOT_BYTES };
    uint8_t straddle_sources[2 * SK_DESC_BYTES];
    sk_fill_slot(straddle_sources, 0xAA);
    sk_fill_slot(straddle_sources + SK_DESC_BYTES, 0xBB);
    sk_ring_mirror fresh;
    sk_ring_mirror_bind(&fresh, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);
    CHECK(sk_write_table(&fresh, straddle_offsets, straddle_sources, 2) == 0);
    uint64_t straddle_out = 0;
    CHECK(!sk_ring_mirror_translate(&fresh, sk_pc_gpu0 + straddle_offsets[0], &straddle_out));
    CHECK(!sk_ring_mirror_translate(&fresh, sk_pc_gpu0 + straddle_offsets[1], &straddle_out));

    sk_ring_mirror bad;
    sk_ring_mirror_bind(&bad, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);
    uint32_t bad_offsets[2] = { 0x40000, 0x40000 + SK_RING_SLOT_BYTES };
    CHECK(sk_write_table(&bad, bad_offsets, nullptr, 2) == 0);
    CHECK(!sk_ring_mirror_translate(&bad, sk_pc_gpu0 + bad_offsets[0], &out));
    CHECK(!sk_ring_mirror_translate(&bad, sk_pc_gpu0 + bad_offsets[1], &out));

    sk_ring_mirror shared;
    sk_ring_mirror_bind(&shared, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, 0, sk_arena);
    sk_worker_arg args[4];
    HANDLE threads[4] = {};
    uint32_t shared_offsets[SK_SOURCE_COUNT];
    memcpy(shared_offsets, handle_offsets, sizeof(handle_offsets));
    for (uint32_t i = 0; i < 4; ++i)
    {
        args[i] = {&shared, sk_pc_gpu0, reinterpret_cast<uint64_t>(heap), SK_GAME_DESCRIPTORS, shared_offsets, sources, SK_SOURCE_COUNT, 2000};
        threads[i] = CreateThread(nullptr, 0, sk_worker, &args[i], 0, nullptr);
    }
    WaitForMultipleObjects(4, threads, TRUE, INFINITE);
    for (uint32_t i = 0; i < 4; ++i) CloseHandle(threads[i]);
    for (uint32_t i = 0; i < SK_SOURCE_COUNT; ++i)
    {
        CHECK(sk_slot_equals(heap + (size_t)(SK_GAME_DESCRIPTORS + ring_slot + i) * SK_DESC_BYTES, 0x1000 + i));
        uint64_t translated = 0;
        CHECK(sk_ring_mirror_translate(&shared, sk_pc_gpu0 + shared_offsets[i], &translated));
        CHECK(translated == sk_pc_gpu0 + (SK_GAME_DESCRIPTORS + ring_slot + i) * SK_RING_PC_BYTES);
    }

    printf("RM: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
