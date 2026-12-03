#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

enum
{
    SK_VA_SHIFT_GRANULE_BITS = 16,
    SK_VA_SHIFT_GRANULE = 1 << SK_VA_SHIFT_GRANULE_BITS,
    SK_VA_SHIFT_PAGE_MAX = 1u << 20,
    SK_VA_SHIFT_WINDOW_MAX = 64
};

enum
{
    SK_VA_SHIFT_UNKNOWN = 0,
    SK_VA_SHIFT_ABSENT = 1,
    SK_VA_SHIFT_MAPPED = 2
};

static const uint64_t SK_VA_SHIFT_PAGE_UNKNOWN = 0;
static const uint64_t SK_VA_SHIFT_PAGE_ABSENT = ~(uint64_t)0;

struct sk_va_shift_window
{
    uint64_t base;
    uint64_t size;
};

static uint64_t* sk_va_shift_page;
static volatile long sk_va_shift_epoch;
static struct sk_va_shift_window sk_va_shift_windows[SK_VA_SHIFT_WINDOW_MAX];
static int sk_va_shift_window_count;
static void* (*sk_va_shift_alloc)(size_t);
static void (*sk_va_shift_emit)(const char*);

static void sk_va_shift_log(const char* fmt, ...)
{
    char line[320];
    va_list args;
    if (!sk_va_shift_emit)
        return;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    sk_va_shift_emit(line);
}

static void sk_va_shift_set_log(void (*emit)(const char*))
{
    sk_va_shift_emit = emit;
}

static void sk_va_shift_set_alloc(void* (*alloc)(size_t))
{
    sk_va_shift_alloc = alloc;
}

static void sk_va_shift_enter(void)
{
    __atomic_fetch_add(&sk_va_shift_epoch, 1, __ATOMIC_RELEASE);
}

static void sk_va_shift_leave(void)
{
    __atomic_fetch_add(&sk_va_shift_epoch, 1, __ATOMIC_RELEASE);
}

static bool sk_va_shift_ensure(void)
{
    if (sk_va_shift_page)
        return true;
    uint64_t* fresh = sk_va_shift_alloc ? (uint64_t*)sk_va_shift_alloc((size_t)SK_VA_SHIFT_PAGE_MAX * sizeof(uint64_t))
                                        : (uint64_t*)calloc((size_t)SK_VA_SHIFT_PAGE_MAX, sizeof(uint64_t));
    if (!fresh)
    {
        sk_va_shift_log("va shift: the %u page table could not be allocated; the cover search serves every address",
            (unsigned)SK_VA_SHIFT_PAGE_MAX);
        return false;
    }
    sk_va_shift_log("va shift: table of %u pages, granule 0x%x, %llu bytes, window [0, 0x%llx)",
        (unsigned)SK_VA_SHIFT_PAGE_MAX, (unsigned)SK_VA_SHIFT_GRANULE,
        (unsigned long long)((uint64_t)SK_VA_SHIFT_PAGE_MAX * sizeof(uint64_t)),
        (unsigned long long)((uint64_t)SK_VA_SHIFT_PAGE_MAX << SK_VA_SHIFT_GRANULE_BITS));
    sk_va_shift_enter();
    __atomic_store_n(&sk_va_shift_page, fresh, __ATOMIC_RELAXED);
    sk_va_shift_leave();
    return true;
}

static int sk_va_shift_window_begin(uint64_t base, uint64_t size)
{
    for (int i = 0; i < sk_va_shift_window_count; ++i)
    {
        if (sk_va_shift_windows[i].base == base && sk_va_shift_windows[i].size == size)
            return 0;
    }
    if (sk_va_shift_window_count >= SK_VA_SHIFT_WINDOW_MAX)
    {
        sk_va_shift_log("va shift: %d windows tracked, not marking 0x%llx+0x%llx absent; the cover search serves it",
            (int)SK_VA_SHIFT_WINDOW_MAX, (unsigned long long)base, (unsigned long long)size);
        return -1;
    }
    sk_va_shift_windows[sk_va_shift_window_count].base = base;
    sk_va_shift_windows[sk_va_shift_window_count].size = size;
    ++sk_va_shift_window_count;
    return 1;
}

static void sk_va_shift_window_drop(uint64_t base, uint64_t size)
{
    for (int i = 0; i < sk_va_shift_window_count; ++i)
    {
        if (sk_va_shift_windows[i].base != base || sk_va_shift_windows[i].size != size)
            continue;
        sk_va_shift_windows[i] = sk_va_shift_windows[sk_va_shift_window_count - 1];
        --sk_va_shift_window_count;
        return;
    }
}

static bool sk_va_shift_in_window(uint64_t base, uint64_t bytes)
{
    const uint64_t end = base + bytes;
    if (end < base)
        return false;
    for (int i = 0; i < sk_va_shift_window_count; ++i)
    {
        const struct sk_va_shift_window* w = &sk_va_shift_windows[i];
        if (base >= w->base && base - w->base < w->size && end <= w->base + w->size)
            return true;
    }
    return false;
}

static int sk_va_shift_publish(uint64_t base, uint64_t bytes, uint64_t pc_va, uint64_t window_base, uint64_t window_size)
{
    if (!pc_va || !bytes || !window_size || (base & (SK_VA_SHIFT_GRANULE - 1)))
        return 0;
    const uint64_t window_end = window_base + window_size;
    if (window_end < window_base || base < window_base || base >= window_end)
        return 0;
    uint64_t end = base + bytes;
    if (end > window_end || end < base)
        end = window_end;
    if (end <= base)
        return 0;
    const uint64_t win_lo = window_base >> SK_VA_SHIFT_GRANULE_BITS;
    const uint64_t win_hi = (window_end + SK_VA_SHIFT_GRANULE - 1) >> SK_VA_SHIFT_GRANULE_BITS;
    const uint64_t page_lo = base >> SK_VA_SHIFT_GRANULE_BITS;
    const uint64_t page_hi = (end - 1) >> SK_VA_SHIFT_GRANULE_BITS;
    if (win_hi <= win_lo || win_hi > SK_VA_SHIFT_PAGE_MAX || !sk_va_shift_ensure())
        return 0;
    const int window = sk_va_shift_window_begin(window_base, window_size);
    if (window < 0)
        return 0;
    uint64_t* pages = __atomic_load_n(&sk_va_shift_page, __ATOMIC_RELAXED);
    sk_va_shift_enter();
    __atomic_thread_fence(__ATOMIC_RELEASE);
    if (window > 0)
    {
        for (uint64_t p = win_lo; p < win_hi; ++p)
            __atomic_store_n(&pages[p], SK_VA_SHIFT_PAGE_ABSENT, __ATOMIC_RELAXED);
    }
    for (uint64_t p = page_lo; p <= page_hi; ++p)
        __atomic_store_n(&pages[p], pc_va + ((p << SK_VA_SHIFT_GRANULE_BITS) - base), __ATOMIC_RELAXED);
    sk_va_shift_leave();
    return window > 0 ? 2 : 1;
}

static void sk_va_shift_withdraw(uint64_t base, uint64_t bytes)
{
    if (!bytes || !sk_va_shift_page)
        return;
    uint64_t end = base + bytes;
    if (end < base)
        end = ~(uint64_t)0;
    const uint64_t mark = sk_va_shift_in_window(base, bytes) ? SK_VA_SHIFT_PAGE_ABSENT : SK_VA_SHIFT_PAGE_UNKNOWN;
    const uint64_t page_lo = base >> SK_VA_SHIFT_GRANULE_BITS;
    const uint64_t page_hi = (end - 1) >> SK_VA_SHIFT_GRANULE_BITS;
    uint64_t* pages = __atomic_load_n(&sk_va_shift_page, __ATOMIC_RELAXED);
    sk_va_shift_enter();
    __atomic_thread_fence(__ATOMIC_RELEASE);
    for (uint64_t p = page_lo; p <= page_hi && p < SK_VA_SHIFT_PAGE_MAX; ++p)
        __atomic_store_n(&pages[p], mark, __ATOMIC_RELAXED);
    sk_va_shift_leave();
}

typedef int (*sk_va_shift_live_fn)(uint64_t base, uint64_t end, void* context);
typedef void (*sk_va_shift_drop_fn)(uint64_t base, uint64_t bytes, void* context);

static void sk_va_shift_withdraw_unshared(uint64_t base, uint64_t bytes, sk_va_shift_live_fn live, sk_va_shift_drop_fn drop, void* context)
{
    if (!bytes || !live || !drop)
        return;
    const uint64_t end = base + bytes;
    if (end < base)
        return;
    uint64_t run = 0;
    int open = 0;
    for (uint64_t p = base; p < end;)
    {
        const uint64_t granule_end = ((p >> SK_VA_SHIFT_GRANULE_BITS) + 1) << SK_VA_SHIFT_GRANULE_BITS;
        const uint64_t stop = granule_end < end ? granule_end : end;
        if (live(p, stop, context))
        {
            if (open)
            {
                drop(run, p - run, context);
                open = 0;
            }
        }
        else if (!open)
        {
            run = p;
            open = 1;
        }
        p = stop;
    }
    if (open)
        drop(run, end - run, context);
}

static void sk_va_shift_withdraw_window(uint64_t base, uint64_t size)
{
    if (!size || !sk_va_shift_page)
        return;
    sk_va_shift_window_drop(base, size);
    const uint64_t end = base + size;
    if (end <= base)
        return;
    const uint64_t page_lo = base >> SK_VA_SHIFT_GRANULE_BITS;
    const uint64_t page_hi = (end - 1) >> SK_VA_SHIFT_GRANULE_BITS;
    uint64_t* pages = __atomic_load_n(&sk_va_shift_page, __ATOMIC_RELAXED);
    sk_va_shift_enter();
    __atomic_thread_fence(__ATOMIC_RELEASE);
    for (uint64_t p = page_lo; p <= page_hi && p < SK_VA_SHIFT_PAGE_MAX; ++p)
        __atomic_store_n(&pages[p], SK_VA_SHIFT_PAGE_UNKNOWN, __ATOMIC_RELAXED);
    sk_va_shift_leave();
}

static int sk_va_shift_read(uint64_t address, uint64_t* pc)
{
    const uint64_t page = address >> SK_VA_SHIFT_GRANULE_BITS;
    if (page >= SK_VA_SHIFT_PAGE_MAX)
        return SK_VA_SHIFT_UNKNOWN;
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        uint64_t* pages = __atomic_load_n(&sk_va_shift_page, __ATOMIC_RELAXED);
        if (!pages)
            return SK_VA_SHIFT_UNKNOWN;
        const long epoch = __atomic_load_n(&sk_va_shift_epoch, __ATOMIC_ACQUIRE);
        if (epoch & 1)
            continue;
        const uint64_t slot = __atomic_load_n(&pages[page], __ATOMIC_RELAXED);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (__atomic_load_n(&sk_va_shift_epoch, __ATOMIC_ACQUIRE) != epoch)
            continue;
        if (slot == SK_VA_SHIFT_PAGE_UNKNOWN)
            return SK_VA_SHIFT_UNKNOWN;
        if (slot == SK_VA_SHIFT_PAGE_ABSENT)
            return SK_VA_SHIFT_ABSENT;
        (*pc) = slot + (address & (SK_VA_SHIFT_GRANULE - 1));
        return SK_VA_SHIFT_MAPPED;
    }
    return SK_VA_SHIFT_UNKNOWN;
}
