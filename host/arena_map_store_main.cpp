#include <cstdio>
#include <cstring>
#include <chrono>

#include "shim.h"

#include "../../graphics/xbox_side/arena_map_store.h"

static int checks;
static int failures;

static void check(bool ok, const char *name)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
}

struct entry
{
    unsigned long long words[8];
};

static entry *legacy_array;
static unsigned legacy_cap;

static bool legacy_grow(unsigned next)
{
    if (next <= legacy_cap)
        return true;
    entry *fresh = static_cast<entry *>(VirtualAlloc(nullptr, (size_t)next * sizeof(entry), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!fresh)
        return false;
    if (legacy_array && legacy_cap)
        std::memcpy(fresh, legacy_array, (size_t)legacy_cap * sizeof(entry));
    if (legacy_array)
        VirtualFree(legacy_array, 0, MEM_RELEASE);
    legacy_array = fresh;
    legacy_cap = next;
    return true;
}

int main()
{
    sk_arena_store store = { nullptr, 0, 1024, sizeof(entry) };
    check(sk_arena_store_open(&store, 128), "store: the first open succeeds");
    unsigned long long *entry0 = static_cast<unsigned long long *>(store.base);
    entry0[0] = 0x1122334455667788ull;
    check(sk_arena_store_open(&store, 256) && store.base == entry0, "store: a later open keeps the entry address");
    check(sk_arena_store_open(&store, 1024) && store.base == entry0, "store: the ceiling open keeps the entry address");
    check(entry0[0] == 0x1122334455667788ull, "store: the entry content survives every open");
    check(store.cap == 1024, "store: the published capacity is the ceiling");
    check(!sk_arena_store_open(&store, 2048), "store: a request past the ceiling is refused");

    check(legacy_grow(128), "legacy control: the first allocate succeeds");
    entry *old0 = legacy_array;
    check(legacy_grow(256) && legacy_grow(1024), "legacy control: the reallocating grow succeeds");
    check(legacy_array != old0, "legacy control: the address moves, which is the defect this store removes");
    if (legacy_array)
        VirtualFree(legacy_array, 0, MEM_RELEASE);

    {
        const unsigned wide = 4096, bounded = 1061, lookups = 20000;
        const size_t stride = 2200;
        unsigned char *probe = static_cast<unsigned char *>(VirtualAlloc(nullptr, (size_t)wide * stride, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (probe)
        {
            for (unsigned i = 0; i < wide; ++i)
                *reinterpret_cast<unsigned long long *>(probe + (size_t)i * stride) = i;
            double ns_wide = 0.0, ns_bounded = 0.0;
            for (int pass = 0; pass < 3; ++pass)
            {
                auto t0 = std::chrono::steady_clock::now();
                volatile unsigned long long sink = 0;
                for (unsigned l = 0; l < lookups; ++l)
                    for (unsigned i = 0; i < wide; ++i)
                        if (*reinterpret_cast<unsigned long long *>(probe + (size_t)i * stride) == 0xffffffffu) { sink += i; break; }
                auto t1 = std::chrono::steady_clock::now();
                for (unsigned l = 0; l < lookups; ++l)
                    for (unsigned i = 0; i < bounded; ++i)
                        if (*reinterpret_cast<unsigned long long *>(probe + (size_t)i * stride) == 0xffffffffu) { sink += i; break; }
                auto t2 = std::chrono::steady_clock::now();
                (void)sink;
                ns_wide = std::chrono::duration<double, std::nano>(t1 - t0).count() / lookups;
                ns_bounded = std::chrono::duration<double, std::nano>(t2 - t1).count() / lookups;
                if (pass == 2)
                    std::printf("scan cost per lookup at a 2200 B stride: cap=4096 %.1f ns, high-water=1061 %.1f ns\n", ns_wide, ns_bounded);
            }
            check(ns_bounded < ns_wide, "bound: a scan over the high-water mark costs less than a scan over the ceiling");
            VirtualFree(probe, 0, MEM_RELEASE);
        }
    }

    std::printf("arena-map-store-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
