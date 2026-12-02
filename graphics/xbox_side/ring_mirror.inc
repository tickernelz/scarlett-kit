#ifndef SK_RING_MIRROR_INC
#define SK_RING_MIRROR_INC

enum
{
    SK_RING_SLOT_BYTES = 32,
    SK_RING_PC_BYTES = 64,
    SK_RING_WINDOW_SLOTS = 1 << 17,
    SK_RING_MIRROR_RESERVE_DESCRIPTORS = SK_RING_WINDOW_SLOTS,
    SK_RING_BITMAP_WORDS = SK_RING_WINDOW_SLOTS / 64
};

struct sk_ring_mirror
{
    volatile LONG64 words[SK_RING_BITMAP_WORDS];
    uint64_t heap_gpu0;
    uint64_t heap_cpu0;
    uint64_t heap_count;
    uint64_t arena_base;
    uint32_t base_slot;
    LONG bound;
};

static void sk_ring_mirror_bind(sk_ring_mirror* m, uint64_t gpu0, uint64_t cpu0, uint64_t count, uint32_t base_slot, uint64_t arena_base)
{
    memset(m, 0, sizeof(*m));
    m->heap_gpu0 = gpu0;
    m->heap_cpu0 = cpu0;
    m->heap_count = count;
    m->base_slot = base_slot;
    m->arena_base = arena_base;
    __atomic_store_n(&m->bound, 1, __ATOMIC_RELEASE);
}

static uint32_t sk_ring_mirror_window(const sk_ring_mirror* m, uint32_t slot)
{
    return slot - m->base_slot;
}

static bool sk_ring_mirror_marked(const sk_ring_mirror* m, uint32_t window_slot)
{
    if (window_slot >= SK_RING_WINDOW_SLOTS)
        return false;
    const LONG64 word = __atomic_load_n(&m->words[window_slot / 64], __ATOMIC_ACQUIRE);
    return ((word >> (window_slot % 64)) & 1) != 0;
}

static void sk_ring_mirror_mark(sk_ring_mirror* m, uint32_t window_slot)
{
    if (window_slot >= SK_RING_WINDOW_SLOTS)
        return;
    InterlockedOr64(&m->words[window_slot / 64], static_cast<LONG64>(1) << (window_slot % 64));
}

static void sk_ring_mirror_mark_range(sk_ring_mirror* m, uint32_t first, uint32_t last)
{
    if (first >= SK_RING_WINDOW_SLOTS)
        return;
    const uint32_t last_window = last < SK_RING_WINDOW_SLOTS ? last : SK_RING_WINDOW_SLOTS - 1;
    if (first > last_window)
        return;
    const uint32_t first_word = first / 64;
    const uint32_t last_word = last_window / 64;
    for (uint32_t w = first_word; w <= last_word; ++w)
    {
        LONG64 mask = ~static_cast<LONG64>(0);
        if (w == first_word)
            mask &= ~static_cast<LONG64>(0) << (first % 64);
        if (w == last_word && (last_window % 64) != 63)
            mask &= (static_cast<LONG64>(1) << ((last_window % 64) + 1)) - 1;
        InterlockedOr64(&m->words[w], mask);
    }
}

static void sk_ring_mirror_clear(sk_ring_mirror* m, uint32_t window_slot)
{
    if (window_slot >= SK_RING_WINDOW_SLOTS)
        return;
    InterlockedAnd64(&m->words[window_slot / 64], ~(static_cast<LONG64>(1) << (window_slot % 64)));
}

static void sk_ring_mirror_clear_range(sk_ring_mirror* m, uint32_t first, uint32_t last)
{
    const uint32_t last_window = last < SK_RING_WINDOW_SLOTS ? last : SK_RING_WINDOW_SLOTS - 1;
    if (first > last_window)
        return;
    for (uint32_t i = first; i <= last_window; ++i)
        sk_ring_mirror_clear(m, i);
}

static uint64_t sk_ring_mirror_handle(const sk_ring_mirror* m, uint32_t window_slot)
{
    return m->heap_gpu0 + (m->heap_count + window_slot) * SK_RING_PC_BYTES;
}

static bool sk_ring_mirror_translate(const sk_ring_mirror* m, uint64_t handle, uint64_t* out)
{
    if (!__atomic_load_n(const_cast<LONG*>(&m->bound), __ATOMIC_ACQUIRE) || !m->heap_gpu0)
        return false;
    uint64_t offset;
    if (handle >= m->heap_gpu0 && handle < m->heap_gpu0 + m->heap_count * SK_RING_PC_BYTES)
        offset = handle - m->heap_gpu0;
    else if (handle >= m->arena_base && handle < m->arena_base + m->heap_count * SK_RING_PC_BYTES)
        offset = handle - m->arena_base;
    else
        return false;
    if (offset % SK_RING_SLOT_BYTES)
        return false;
    const uint64_t slot = offset / SK_RING_SLOT_BYTES;
    if (slot < m->base_slot || slot - m->base_slot >= SK_RING_WINDOW_SLOTS)
        return false;
    const uint32_t window_slot = static_cast<uint32_t>(slot - m->base_slot);
    if (!sk_ring_mirror_marked(m, window_slot))
        return false;
    *out = sk_ring_mirror_handle(m, window_slot);
    return true;
}

#endif
