#ifndef SK_DESCRIPTOR_LOOKUP_H
#define SK_DESCRIPTOR_LOOKUP_H

#include <windows.h>
#include <stdint.h>

struct sk_descriptor_span
{
    uint64_t arena_base;
    uint64_t arena_end;
    uint64_t pc_cpu0;
    uint64_t pc_gpu0;
};

enum { SK_DESCRIPTOR_SPAN_MAX = 8 };

struct sk_descriptor_lookup
{
    sk_descriptor_span* live;
};

static void sk_descriptor_lookup_publish(sk_descriptor_lookup* l, const sk_descriptor_span* spans, uint32_t count)
{
    const uint32_t n = count > SK_DESCRIPTOR_SPAN_MAX ? SK_DESCRIPTOR_SPAN_MAX : count;
    sk_descriptor_span* next = static_cast<sk_descriptor_span*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_descriptor_span) * SK_DESCRIPTOR_SPAN_MAX));
    if (!next)
        return;
    for (uint32_t i = 0; i < n; ++i)
        next[i] = spans[i];
    memset(next + n, 0, sizeof(sk_descriptor_span) * (SK_DESCRIPTOR_SPAN_MAX - n));
    InterlockedExchangePointer(reinterpret_cast<PVOID volatile*>(&l->live), next);
}

static sk_descriptor_span* sk_descriptor_lookup_live(const sk_descriptor_lookup* l)
{
    return static_cast<sk_descriptor_span*>(__atomic_load_n(&const_cast<sk_descriptor_lookup*>(l)->live, __ATOMIC_ACQUIRE));
}

static const sk_descriptor_span* sk_descriptor_lookup_span_of(const sk_descriptor_lookup* l, uint64_t ptr)
{
    if (!ptr)
        return nullptr;
    sk_descriptor_span* live = sk_descriptor_lookup_live(l);
    if (!live)
        return nullptr;
    for (uint32_t i = 0; i < SK_DESCRIPTOR_SPAN_MAX; ++i)
    {
        const sk_descriptor_span* s = &live[i];
        if (!s->arena_base)
            break;
        if (ptr >= s->arena_base && ptr < s->arena_end)
            return s;
    }
    return nullptr;
}

static uint64_t sk_descriptor_lookup_translate(const sk_descriptor_lookup* l, uint64_t ptr)
{
    const sk_descriptor_span* s = sk_descriptor_lookup_span_of(l, ptr);
    if (!s)
        return ptr;
    return s->pc_cpu0 + (ptr - s->arena_base);
}

#endif
