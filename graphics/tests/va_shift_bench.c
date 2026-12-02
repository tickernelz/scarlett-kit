#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../xbox_side/arena_shift.inc"

enum { OLD_MAX = 4096, OLD_HINTS = 512, OLD_HINT_PROBES = 16 };

struct old_cover { uint64_t base, end, pc_va; };
struct old_hint { uint64_t base, end, pc_va; };
static struct old_cover old_covers[OLD_MAX];
static uint32_t old_count;
static struct old_hint old_hints[OLD_HINTS];
static uint64_t old_low, old_high;

static void old_rebuild(void)
{
    memset(old_hints, 0, sizeof(old_hints));
    for (uint32_t i = 0; i < old_count; ++i)
    {
        const struct old_cover* c = &old_covers[i];
        const uint64_t base = c->base;
        uint32_t slot = (uint32_t)((base >> 16) & (OLD_HINTS - 1));
        for (uint32_t probe = 0; probe < OLD_HINT_PROBES; ++probe)
        {
            struct old_hint* h = &old_hints[slot];
            if (!h->end || h->base == base)
            {
                h->base = base;
                h->end = c->end;
                h->pc_va = c->pc_va;
                break;
            }
            slot = (slot + 1) & (OLD_HINTS - 1);
        }
    }
    old_low = old_count ? old_covers[0].base : 0;
    old_high = 0;
    for (uint32_t i = 0; i < old_count; ++i)
        if (old_covers[i].end > old_high) old_high = old_covers[i].end;
}

__attribute__((noinline)) static uint64_t old_lookup(uint64_t address)
{
    if (address < old_low || address >= old_high)
        return address;
    uint32_t hint = (uint32_t)((address >> 16) & (OLD_HINTS - 1));
    for (uint32_t probe = 0; probe < OLD_HINT_PROBES; ++probe)
    {
        const struct old_hint* h = &old_hints[hint];
        if (!h->end) break;
        if (address >= h->base && address < h->end) return h->pc_va + (address - h->base);
        hint = (hint + 1) & (OLD_HINTS - 1);
    }
    uint32_t lo = 0, hi = old_count;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2;
        if (old_covers[mid].base <= address) lo = mid + 1; else hi = mid;
    }
    for (uint32_t i = lo; i-- > 0 && (lo - i) <= 8;)
    {
        if (address >= old_covers[i].base && address < old_covers[i].end)
            return old_covers[i].pc_va + (address - old_covers[i].base);
    }
    return address;
}

__attribute__((noinline)) static uint64_t new_lookup(uint64_t address)
{
    uint64_t pc = 0;
    const int state = sk_va_shift_read(address, &pc);
    if (state == SK_VA_SHIFT_MAPPED) return pc;
    return address;
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint64_t rng = 0x9e3779b97f4a7c15ull;
static uint64_t next_random(void)
{
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return rng;
}

enum { SAMPLES = 50000, REPS = 200 };

static double bench(int which, const uint64_t* addresses, int count)
{
    uint64_t sink = 0;
    double best = 0.0;
    for (int rep = 0; rep < REPS; ++rep)
    {
        const uint64_t t0 = now_ns();
        if (which == 0)
            for (int i = 0; i < count; ++i) sink += old_lookup(addresses[i]);
        else
            for (int i = 0; i < count; ++i) sink += new_lookup(addresses[i]);
        const uint64_t t1 = now_ns();
        const double ns = (double)(t1 - t0) / (double)count;
        if (rep == 0 || ns < best) best = ns;
    }
    if (sink == 0x1234567890abcdefull) printf(" ");
    return best;
}

int main(void)
{
    sk_va_shift_set_log(0);
    enum { WINDOW_BASE = 0x7fff0000u, WINDOW_SIZE = 0x80000000u };
    const uint64_t pc_delta = 0x770000000000ull;
    for (uint32_t i = 0; i < OLD_MAX; ++i)
    {
        old_covers[i].base = WINDOW_BASE + (uint64_t)i * 0x20000;
        old_covers[i].end = old_covers[i].base + 0x10000;
        old_covers[i].pc_va = old_covers[i].base + pc_delta;
        sk_va_shift_publish(old_covers[i].base, 0x10000, old_covers[i].pc_va, WINDOW_BASE, WINDOW_SIZE);
    }
    old_count = OLD_MAX;
    old_rebuild();

    static uint64_t covered[SAMPLES], absent[SAMPLES], mixed[SAMPLES], outside[SAMPLES];
    for (int i = 0; i < SAMPLES; ++i)
    {
        const uint32_t c = (uint32_t)(next_random() % OLD_MAX);
        covered[i] = old_covers[c].base + (next_random() & 0xfff8);
        absent[i] = WINDOW_BASE + (next_random() % (WINDOW_SIZE / 0x10000)) * 0x10000 + (next_random() & 0x3f);
        mixed[i] = (i % 10 == 0) ? absent[i] : covered[i];
        outside[i] = 0x100000000ull + (next_random() % 0x100000000ull);
    }

    int bad = 0;
    for (int i = 0; i < SAMPLES; ++i)
        if (old_lookup(covered[i]) != new_lookup(covered[i])) ++bad;
    printf("equiv covered mismatches=%d samples=%d\n", bad, SAMPLES);
    bad = 0;
    for (int i = 0; i < SAMPLES; ++i)
        if (old_lookup(absent[i]) != new_lookup(absent[i])) ++bad;
    printf("equiv absent mismatches=%d samples=%d\n", bad, SAMPLES);
    bad = 0;
    for (int i = 0; i < SAMPLES; ++i)
        if (old_lookup(mixed[i]) != new_lookup(mixed[i])) ++bad;
    printf("equiv mixed mismatches=%d samples=%d\n", bad, SAMPLES);

    const char* names[4] = { "covered(hint)", "absent(in-window)", "mixed 90/10", "in-table UNKNOWN" };
    uint64_t* sets[4] = { covered, absent, mixed, outside };
    for (int s = 0; s < 4; ++s)
    {
        const double o = bench(0, sets[s], SAMPLES);
        const double n = bench(1, sets[s], SAMPLES);
        printf("%-20s old=%7.2f ns/address new=%6.2f ns/address speedup=%5.1fx\n", names[s], o, n, n > 0 ? o / n : 0.0);
    }
    printf("table bytes=%llu\n", (unsigned long long)SK_VA_SHIFT_PAGE_MAX * sizeof(uint64_t));
    return 0;
}
