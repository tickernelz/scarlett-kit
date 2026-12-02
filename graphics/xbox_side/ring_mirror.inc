#ifndef SK_RING_MIRROR_INC
#define SK_RING_MIRROR_INC

enum
{
    SK_RING_SLOT_BYTES = 32,
    SK_RING_PC_BYTES = 64,
    SK_RING_WINDOW_SLOTS = 1 << 17,
    SK_RING_MIRROR_RESERVE_DESCRIPTORS = SK_RING_WINDOW_SLOTS,
    SK_RING_SLOT_MAX = 1 << 21,
    SK_RING_BITMAP_WORDS = SK_RING_WINDOW_SLOTS / 64
};

struct sk_ring_mirror
{
    volatile LONG64 words[SK_RING_BITMAP_WORDS];
    uint64_t heap_gpu0;
    uint64_t heap_cpu0;
    uint64_t heap_count;
    uint64_t window_start;
    LONG window_ready;
};

static void sk_ring_mirror_init(sk_ring_mirror* m)
{
    memset(m, 0, sizeof(*m));
}

static void sk_ring_mirror_bind(sk_ring_mirror* m, uint64_t gpu0, uint64_t cpu0, uint64_t count)
{
    m->heap_gpu0 = gpu0;
    m->heap_cpu0 = cpu0;
    m->heap_count = count;
}

static bool sk_ring_mirror_marked(const sk_ring_mirror* m, uint32_t window_slot)
{
    const LONG64 word = InterlockedCompareExchange64(const_cast<volatile LONG64*>(&m->words[window_slot / 64]), 0, 0);
    return ((word >> (window_slot % 64)) & 1) != 0;
}

static void sk_ring_mirror_mark(sk_ring_mirror* m, uint32_t window_slot)
{
    InterlockedOr64(&m->words[window_slot / 64], static_cast<LONG64>(1) << (window_slot % 64));
}

static uint64_t sk_ring_mirror_handle(const sk_ring_mirror* m, uint32_t window_slot)
{
    return m->heap_gpu0 + (m->heap_count + window_slot) * SK_RING_PC_BYTES;
}

static bool sk_ring_mirror_translate(const sk_ring_mirror* m, uint64_t handle, uint64_t* out)
{
    if (!m->heap_gpu0 || !m->window_ready || handle < m->heap_gpu0)
        return false;
    const uint64_t offset = handle - m->heap_gpu0;
    if (offset % SK_RING_SLOT_BYTES)
        return false;
    const uint64_t slot = offset / SK_RING_SLOT_BYTES;
    if (slot >= m->heap_count * 2)
        return false;
    const uint64_t window_slot = slot - m->window_start;
    if (window_slot >= SK_RING_WINDOW_SLOTS || !sk_ring_mirror_marked(m, static_cast<uint32_t>(window_slot)))
        return false;
    *out = sk_ring_mirror_handle(m, static_cast<uint32_t>(window_slot));
    return true;
}

#endif
