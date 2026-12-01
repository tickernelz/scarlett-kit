#ifndef SK_ALLOC_COUNTER_H
#define SK_ALLOC_COUNTER_H

#include <stddef.h>

typedef struct sk_alloc_counter
{
    volatile long long calls;
    volatile long long bytes;
} sk_alloc_counter;

static inline void sk_alloc_counter_add(sk_alloc_counter *counter, size_t bytes)
{
    __atomic_add_fetch(&counter->calls, 1, __ATOMIC_RELAXED);
    __atomic_add_fetch(&counter->bytes, (long long)bytes, __ATOMIC_RELAXED);
}

static inline long long sk_alloc_counter_calls(const sk_alloc_counter *counter)
{
    return __atomic_load_n(&counter->calls, __ATOMIC_RELAXED);
}

static inline long long sk_alloc_counter_bytes(const sk_alloc_counter *counter)
{
    return __atomic_load_n(&counter->bytes, __ATOMIC_RELAXED);
}

static inline double sk_alloc_per_frame(long long calls, unsigned long long frames)
{
    return frames ? (double)calls / (double)frames : 0.0;
}

#ifdef __cplusplus
inline sk_alloc_counter sk_gfx_alloc;
#endif

#endif
