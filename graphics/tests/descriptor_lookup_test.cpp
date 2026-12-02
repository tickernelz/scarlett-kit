#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../xbox_side/descriptor_lookup.h"

struct sk_locked
{
    SRWLOCK lock;
    sk_descriptor_span spans[SK_DESCRIPTOR_SPAN_MAX];
    uint32_t count;
};

static void sk_locked_init(sk_locked* l)
{
    memset(l, 0, sizeof(*l));
    InitializeSRWLock(&l->lock);
}

static void sk_locked_publish(sk_locked* l, const sk_descriptor_span* spans, uint32_t count)
{
    AcquireSRWLockExclusive(&l->lock);
    l->count = count > SK_DESCRIPTOR_SPAN_MAX ? SK_DESCRIPTOR_SPAN_MAX : count;
    memcpy(l->spans, spans, sizeof(sk_descriptor_span) * l->count);
    ReleaseSRWLockExclusive(&l->lock);
}

static uint64_t sk_locked_translate(sk_locked* l, uint64_t ptr)
{
    if (!ptr)
        return ptr;
    AcquireSRWLockExclusive(&l->lock);
    uint64_t out = ptr;
    for (uint32_t i = 0; i < l->count; ++i)
    {
        if (ptr >= l->spans[i].arena_base && ptr < l->spans[i].arena_end)
        {
            out = l->spans[i].pc_cpu0 + (ptr - l->spans[i].arena_base);
            break;
        }
    }
    ReleaseSRWLockExclusive(&l->lock);
    return out;
}

enum { SK_SPAN_BYTES = 0x10000 };

static const uint64_t sk_a_base = 0x100000000ull;
static const uint64_t sk_a_pc = 0x2000000000ull;
static const uint64_t sk_b_base = 0x100002000ull;
static const uint64_t sk_b_pc = 0x2100000000ull;

static void sk_set_a(sk_descriptor_span* s)
{
    s[0].arena_base = sk_a_base;
    s[0].arena_end = sk_a_base + SK_SPAN_BYTES;
    s[0].pc_cpu0 = sk_a_pc;
    s[0].pc_gpu0 = 0x300000000ull;
    s[1].arena_base = 0x400000000ull;
    s[1].arena_end = 0x400000000ull + SK_SPAN_BYTES;
    s[1].pc_cpu0 = 0x500000000ull;
    s[1].pc_gpu0 = 0x600000000ull;
}

static void sk_set_b(sk_descriptor_span* s)
{
    s[0].arena_base = sk_b_base;
    s[0].arena_end = sk_b_base + SK_SPAN_BYTES;
    s[0].pc_cpu0 = sk_b_pc;
    s[0].pc_gpu0 = 0x310000000ull;
    s[1].arena_base = 0x400001000ull;
    s[1].arena_end = 0x400001000ull + SK_SPAN_BYTES;
    s[1].pc_cpu0 = 0x510000000ull;
    s[1].pc_gpu0 = 0x610000000ull;
}

static uint64_t sk_expect_a(uint64_t ptr)
{
    if (ptr >= sk_a_base && ptr < sk_a_base + SK_SPAN_BYTES)
        return sk_a_pc + (ptr - sk_a_base);
    if (ptr >= 0x400000000ull && ptr < 0x400000000ull + SK_SPAN_BYTES)
        return 0x500000000ull + (ptr - 0x400000000ull);
    return ptr;
}

static uint64_t sk_expect_b(uint64_t ptr)
{
    if (ptr >= sk_b_base && ptr < sk_b_base + SK_SPAN_BYTES)
        return sk_b_pc + (ptr - sk_b_base);
    if (ptr >= 0x400001000ull && ptr < 0x400001000ull + SK_SPAN_BYTES)
        return 0x510000000ull + (ptr - 0x400001000ull);
    return ptr;
}

static sk_descriptor_lookup g_lookup;
static sk_locked g_locked;
static volatile LONG g_stop;
static volatile LONG g_bad;
static volatile LONG g_probes;

static uint64_t sk_probe(uint32_t i)
{
    return 0x100002000ull + (uint64_t)(i & 0x7ffu) * 0x10ull;
}

static DWORD WINAPI sk_reader(void*)
{
    const sk_descriptor_lookup* l = &g_lookup;
    while (!InterlockedCompareExchange(&g_stop, 0, 0))
    {
        for (uint32_t i = 0; i < 0x800; ++i)
        {
            const uint64_t p = sk_probe(i);
            const uint64_t got = sk_descriptor_lookup_translate(l, p);
            if (got != sk_expect_a(p) && got != sk_expect_b(p))
                InterlockedIncrement(&g_bad);
        }
        InterlockedIncrement(&g_probes);
    }
    return 0;
}

static DWORD WINAPI sk_writer(void* arg)
{
    const LONG publishes = static_cast<LONG>(reinterpret_cast<intptr_t>(arg));
    sk_descriptor_span a[2];
    sk_descriptor_span b[2];
    sk_set_a(a);
    sk_set_b(b);
    for (LONG i = 0; i < publishes; ++i)
    {
        const sk_descriptor_span* set = (i & 1) ? b : a;
        sk_descriptor_lookup_publish(&g_lookup, set, 2);
        sk_locked_publish(&g_locked, set, 2);
        if ((i & 0x3ff) == 0)
            Sleep(0);
    }
    InterlockedExchange(&g_stop, 1);
    return 0;
}

static DWORD WINAPI sk_broken_writer(void*)
{
    sk_descriptor_span a[2];
    sk_descriptor_span b[2];
    sk_set_a(a);
    sk_set_b(b);
    for (LONG i = 0; i < 200000; ++i)
    {
        const sk_descriptor_span* set = (i & 1) ? b : a;
        sk_descriptor_span* live = g_lookup.live;
        if (!live)
            continue;
        live[0].arena_base = set[0].arena_base;
        live[0].arena_end = set[0].arena_end;
        live[0].pc_cpu0 = set[0].pc_cpu0;
        live[0].pc_gpu0 = set[0].pc_gpu0;
        live[1] = set[1];
        Sleep(0);
    }
    InterlockedExchange(&g_stop, 1);
    return 0;
}

static int sk_compare(uint32_t rounds)
{
    sk_descriptor_span a[2];
    sk_descriptor_span b[2];
    sk_set_a(a);
    sk_set_b(b);
    int failures = 0;
    uint64_t seed = 0x243f6a8885a308d3ull;
    for (uint32_t r = 0; r < rounds; ++r)
    {
        const sk_descriptor_span* set = (r & 1) ? b : a;
        sk_descriptor_lookup_publish(&g_lookup, set, 2);
        sk_locked_publish(&g_locked, set, 2);
        for (int i = 0; i < 4096; ++i)
        {
            seed = seed * 6364136223846793005ull + 1442695040888963407ull;
            uint64_t ptr = seed & 0x7fffffffull;
            if ((seed >> 60) & 1)
                ptr = set[seed & 1].arena_base + ((seed >> 12) & 0x7fffull);
            const uint64_t want = sk_locked_translate(&g_locked, ptr);
            const uint64_t got = sk_descriptor_lookup_translate(&g_lookup, ptr);
            if (want != got)
            {
                printf("DL: FAIL compare ptr=0x%llx want=0x%llx got=0x%llx\n", (unsigned long long)ptr, (unsigned long long)want, (unsigned long long)got);
                ++failures;
                if (failures > 4)
                    return failures;
            }
        }
    }
    return failures;
}

static double sk_now_ns(void)
{
    LARGE_INTEGER f;
    LARGE_INTEGER c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1e9 / (double)f.QuadPart;
}

static int sk_bench(uint32_t calls)
{
    sk_descriptor_span a[2];
    sk_set_a(a);
    sk_descriptor_lookup_publish(&g_lookup, a, 2);
    sk_locked_publish(&g_locked, a, 2);
    volatile uint64_t sink = 0;
    uint64_t seed = 0x9e3779b97f4a7c15ull;
    double t0 = sk_now_ns();
    for (uint32_t i = 0; i < calls; ++i)
    {
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        const uint64_t ptr = a[seed & 1].arena_base + ((seed >> 20) & 0x7ffull) * 64ull;
        sink ^= sk_locked_translate(&g_locked, ptr);
    }
    double t1 = sk_now_ns();
    for (uint32_t i = 0; i < calls; ++i)
    {
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        const uint64_t ptr = a[seed & 1].arena_base + ((seed >> 20) & 0x7ffull) * 64ull;
        sink ^= sk_descriptor_lookup_translate(&g_lookup, ptr);
    }
    double t2 = sk_now_ns();
    const double locked_ns = (t1 - t0) / (double)calls;
    const double free_ns = (t2 - t1) / (double)calls;
    printf("DL: bench calls=%u locked=%.1f ns/call lockfree=%.1f ns/call speedup=%.1fx\n", calls, locked_ns, free_ns, locked_ns / (free_ns > 0 ? free_ns : 1e-9));
    if (sink == 0)
        printf("DL: sink empty\n");
    return 0;
}

int main(int argc, char** argv)
{
    const char* mode = argc > 1 ? argv[1] : "--stress";
    if (strcmp(mode, "--bench") == 0)
        return sk_bench(argc > 2 ? (uint32_t)atoi(argv[2]) : 20000000u);
    if (strcmp(mode, "--compare") == 0)
    {
        const int failures = sk_compare(2000);
        printf("DL: compare failures=%d\n", failures);
        return failures ? 1 : 0;
    }
    const bool negative = strcmp(mode, "--negative") == 0;
    g_lookup.live = nullptr;
    sk_locked_init(&g_locked);
    {
        sk_descriptor_span a[2];
        sk_set_a(a);
        sk_descriptor_lookup_publish(&g_lookup, a, 2);
        sk_locked_publish(&g_locked, a, 2);
    }
    HANDLE readers[3];
    for (int i = 0; i < 3; ++i)
        readers[i] = CreateThread(nullptr, 0, sk_reader, nullptr, 0, nullptr);
    HANDLE writer = CreateThread(nullptr, 0, negative ? sk_broken_writer : sk_writer, reinterpret_cast<void*>(negative ? 0 : 200000), 0, nullptr);
    if (writer)
        WaitForSingleObject(writer, 60000);
    InterlockedExchange(&g_stop, 1);
    if (writer)
        WaitForSingleObject(writer, 5000);
    for (int i = 0; i < 3; ++i)
    {
        if (readers[i])
            WaitForSingleObject(readers[i], 5000);
    }
    const LONG bad = InterlockedCompareExchange(&g_bad, 0, 0);
    const LONG probes = InterlockedCompareExchange(&g_probes, 0, 0);
    printf("DL: mode=%s probes=%ld torn_reads=%ld\n", negative ? "negative" : "stress", probes, bad);
    return negative ? (bad > 0 ? 0 : 1) : (bad == 0 && probes > 0 ? 0 : 1);
}
